"""Internal handle-pose estimator. Callers serialize access with the state lock."""

from __future__ import annotations

from copy import deepcopy
import math
from typing import Optional

from model.handle_pose import HandlePose, HandlePoseConfig, Quaternion, Vector3


def _mul(a: Quaternion, b: Quaternion) -> Quaternion:
    aw, ax, ay, az = a
    bw, bx, by, bz = b
    return (
        aw*bw - ax*bx - ay*by - az*bz,
        aw*bx + ax*bw + ay*bz - az*by,
        aw*by - ax*bz + ay*bw + az*bx,
        aw*bz + ax*by - ay*bx + az*bw,
    )


def _conj(q: Quaternion) -> Quaternion:
    return q[0], -q[1], -q[2], -q[3]


def _rotate(q: Quaternion, v: Vector3) -> Vector3:
    _, x, y, z = _mul(_mul(q, (0.0, *v)), _conj(q))
    return x, y, z


def _from_rpy(roll: float, pitch: float, yaw: float) -> Quaternion:
    # Same rotation order as UMA_Control's ToTransform: Rz * Ry * Rx.
    qx = (math.cos(roll / 2), math.sin(roll / 2), 0.0, 0.0)
    qy = (math.cos(pitch / 2), 0.0, math.sin(pitch / 2), 0.0)
    qz = (math.cos(yaw / 2), 0.0, 0.0, math.sin(yaw / 2))
    return _mul(_mul(qz, qy), qx)


def _normalize(q: Quaternion) -> Optional[Quaternion]:
    norm = math.hypot(*q)
    if not math.isfinite(norm) or norm <= 1e-6:
        return None
    w, x, y, z = q
    return w / norm, x / norm, y / norm, z / norm


class HandlePoseTracker:
    def __init__(self) -> None:
        self._config = HandlePoseConfig()
        self._angles = [0.0, 0.0, 0.0]
        self._valid = [False, False, False]
        self._imu: Optional[Quaternion] = None
        self._reference: Optional[tuple[Vector3, Quaternion]] = None

    def set_config(self, config: HandlePoseConfig) -> None:
        config = deepcopy(config)
        if len(config.segments) != 4 or any(len(s) != 6 for s in config.segments):
            raise ValueError("Handle pose requires four segments, each with six values")
        if len(config.base_to_imu_rpy_deg) != 3 or len(config.imu_zero_rpy) != 3:
            raise ValueError("Handle pose RPY parameters must have three values")
        if not all(math.isfinite(v) for s in config.segments for v in s) or not all(
            math.isfinite(v) for v in (
                *config.base_to_imu_rpy_deg, *config.imu_zero_rpy, config.world_to_base_y,
                config.gripper_length, config.angle2_offset,
            )
        ):
            raise ValueError("Handle pose configuration must be finite")
        self._config = config
        self.reset_reference()

    def reset_reference(self) -> None:
        self._valid[:] = [False, False, False]
        self._imu = None
        self._reference = None

    def update_encoder(self, sensor_id: int, angle: float) -> None:
        if not 1 <= sensor_id <= 3:
            return
        i = sensor_id - 1
        self._valid[i] = math.isfinite(angle)
        if self._valid[i]:
            self._angles[i] = angle
        self._capture_reference()

    def update_imu(self, orientation: Quaternion) -> None:
        self._imu = _normalize(orientation)
        self._capture_reference()

    def _capture_reference(self) -> None:
        if self._reference is None and self._imu is not None and all(self._valid):
            a, b, c = self._angles
            self._reference = ((a, b, c), self._imu)

    def get_pose(self) -> Optional[HandlePose]:
        if self._reference is None or self._imu is None or not all(self._valid):
            return None

        config = self._config
        reference_angles, reference_imu = self._reference
        k = -1 if config.angle_reverse else 1
        segments = [list(s) for s in config.segments]
        segments[0][5] -= self._angles[0] - reference_angles[0]
        segments[1][4] -= k * (self._angles[1] - reference_angles[1])
        segments[2][5] += -k * (self._angles[2] - reference_angles[2]) + config.angle2_offset
        segments[3][2] *= k

        px, py, pz = 0.0, config.world_to_base_y, 0.0
        chain_q = _from_rpy(0.0, 0.0, math.pi if config.base_reverse else 0.0)
        for x, y, z, roll, pitch, yaw in segments:
            dx, dy, dz = _rotate(chain_q, (x, y, z))
            px, py, pz = px + dx, py + dy, pz + dz
            chain_q = _mul(chain_q, _from_rpy(roll, pitch, yaw))

        roll, pitch, yaw = config.base_to_imu_rpy_deg
        imu_to_base = _conj(_from_rpy(math.radians(roll), math.radians(pitch), math.radians(yaw)))
        q_ref = _mul(reference_imu, imu_to_base)
        q_now = _mul(self._imu, imu_to_base)
        relative = _mul(_conj(q_ref), q_now)
        if config.imu_reverse:
            # A half-turn about Z reverses roll and pitch without Euler singularities.
            w, x, y, z = relative
            orientation = _normalize((w, -x, -y, z))
        else:
            orientation = _normalize(_mul(_from_rpy(*config.imu_zero_rpy), relative))
        if orientation is None:
            return None

        # Keep the FK wrist position and apply the tip offset in the IMU orientation.
        dx, dy, dz = _rotate(orientation, (config.gripper_length, 0.0, 0.0))
        position = (px + dx, py + dy, pz + dz)
        return HandlePose(position, orientation) if all(map(math.isfinite, position)) else None
