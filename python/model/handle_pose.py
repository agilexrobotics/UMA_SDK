"""Cartesian handle pose and its kinematic model configuration."""

from dataclasses import dataclass


Vector3 = tuple[float, float, float]
Quaternion = tuple[float, float, float, float]
Segment = tuple[float, float, float, float, float, float]


@dataclass(frozen=True)
class HandlePose:
    """Model-based XYZ position (metres) and orientation quaternion (w, x, y, z)."""

    position: Vector3
    orientation: Quaternion


@dataclass(frozen=True)
class HandlePoseConfig:
    """Unscaled UMA_Control bringup model; all angles are radians except *_deg."""

    # A segment is (x, y, z, roll, pitch, yaw); distances are in metres.
    segments: tuple[Segment, Segment, Segment, Segment] = (
        (0.0, 0.0, 0.0534, 0.0, 0.0, 0.0),
        (0.0, 0.0, 0.0, 1.5707963, 0.0, 3.1415926),
        (0.220, 0.0, 0.0, 0.0, 0.0, -1.5707963),
        (-0.04804, -0.19115, 0.05487, 1.5707963, 0.0, 0.0),
    )
    base_to_imu_rpy_deg: Vector3 = (93.0, 5.0, -6.0)
    imu_zero_rpy: Vector3 = (0.0, 0.0, 0.0)
    world_to_base_y: float = 0.0
    gripper_length: float = 0.0  # offset along the IMU-aligned tip's local +X
    angle2_offset: float = 0.0
    angle_reverse: bool = False  # True for the right side in standard UMA_Control bringup
    base_reverse: bool = False  # add pi to the base yaw
    imu_reverse: bool = False  # reverse relative IMU roll/pitch instead of applying imu_zero_rpy
