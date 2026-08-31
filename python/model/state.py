"""Aggregated Tego state (aligned with controller command types TegoState)."""

from __future__ import annotations

from dataclasses import dataclass, field


@dataclass
class MtSensorState:
    angle_deg: float = 0.0
    angle_rad: float = 0.0
    voltage_x: float = 0.0
    voltage_y: float = 0.0


@dataclass
class ResetFeedbackState:
    reset_mode_feedback: int = 0
    success: bool = False


@dataclass
class HandleState:
    x: int = 0
    y: int = 0
    trigger: int = 0


@dataclass
class HandleCalibrationState:
    x: int = 0
    y: int = 0
    trigger: int = 0
    all: int = 0


@dataclass
class ImuLinearAccelerationState:
    x: float = 0.0
    y: float = 0.0
    z: float = 0.0


@dataclass
class ImuAngularVelocityState:
    x: float = 0.0
    y: float = 0.0
    z: float = 0.0


@dataclass
class ImuOrientationState:
    w: float = 1.0
    x: float = 0.0
    y: float = 0.0
    z: float = 0.0


@dataclass
class KeyEventState:
    key_id: int = 0
    click_type: int = 0



def _sensor_list():
    return [MtSensorState() for _ in range(7)]


def _reset_fb_list():
    return [ResetFeedbackState() for _ in range(7)]


@dataclass
class TegoState:
    mt_sensor_states: list[MtSensorState] = field(default_factory=_sensor_list)
    reset_feedback_states: list[ResetFeedbackState] = field(default_factory=_reset_fb_list)
    handle_state: HandleState = field(default_factory=HandleState)
    handle_calibration_state: HandleCalibrationState = field(default_factory=HandleCalibrationState)
    imu_linear_acceleration_state: ImuLinearAccelerationState = field(
        default_factory=ImuLinearAccelerationState
    )
    imu_angular_velocity_state: ImuAngularVelocityState = field(
        default_factory=ImuAngularVelocityState
    )
    imu_orientation_state: ImuOrientationState = field(default_factory=ImuOrientationState)
    key_event_state: KeyEventState = field(default_factory=KeyEventState)

    loop_len: int = 10000
    mt_sensor_get: list[int] = field(default_factory=lambda: [0] * 7)
    reset_feedback_get: list[int] = field(default_factory=lambda: [0] * 7)
    handle_status_get: int = 0
    handle_calibration_get: int = 0
    key_event_get: int = 0
    key1_get: int = 0
    key2_get: int = 0
    key1_click_type: int = 0
    key2_click_type: int = 0
    imu_linear_acceleration_get: int = 0
    imu_angular_velocity_get: int = 0
    imu_orientation_get: int = 0
    G: float = 9.80665

