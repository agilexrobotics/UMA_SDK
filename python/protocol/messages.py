"""Decoded CAN status message types (aligned with the CAN protocol definitions)."""

from __future__ import annotations

from dataclasses import dataclass
from enum import IntEnum
from typing import Optional


class MtStatusMsgType(IntEnum):
    MtStatusNone = 0x00
    MtSensorStatusMsg = 0x01
    MtResetFeedbackMsg = 0x02
    HandleDataMsg = 0x03
    HandleCalibrationStatusMsg = 0x04
    ImuLinearAccelerationMsg = 0x05
    ImuAngularVelocityMsg = 0x06
    ImuOrientationMsg = 0x07
    KeyEventMsg = 0x08


@dataclass
class MtSensorStatusPayload:
    sensor_id: int
    raw: bytes  # 8 bytes: payload + reserved (wire layout)


@dataclass
class ResetFeedbackPayload:
    sensor_id: int
    raw: bytes  # 8 bytes into data.raw


@dataclass
class HandleDataPayload:
    raw: bytes


@dataclass
class HandleCalibrationStatusPayload:
    raw: bytes


@dataclass
class ImuVectorPayload:
    raw: bytes


@dataclass
class ImuOrientationPayload:
    raw: bytes


@dataclass
class KeyEventPayload:
    raw: bytes  # 2 bytes: [key_id, click_type]


@dataclass
class StatusMessage:
    msg_type: MtStatusMsgType
    mt_sensor: Optional[MtSensorStatusPayload] = None
    reset_feedback: Optional[ResetFeedbackPayload] = None
    handle_data: Optional[HandleDataPayload] = None
    handle_calibration: Optional[HandleCalibrationStatusPayload] = None
    imu_linear_acceleration: Optional[ImuVectorPayload] = None
    imu_angular_velocity: Optional[ImuVectorPayload] = None
    imu_orientation: Optional[ImuOrientationPayload] = None
    key_event: Optional[KeyEventPayload] = None
