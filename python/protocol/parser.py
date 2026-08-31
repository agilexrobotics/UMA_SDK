"""Decode SocketCAN frames using the same DLC rules as the C++ parser."""

from __future__ import annotations

from .can_ids import (
    CAN_MSG_HANDLE_CALIBRATION_STATUS_ID,
    CAN_MSG_HANDLE_DATA_ID,
    CAN_MSG_IMU_ANGULAR_VELOCITY_ID,
    CAN_MSG_IMU_LINEAR_ACCELERATION_ID,
    CAN_MSG_IMU_ORIENTATION_ID,
    CAN_MSG_KEY_EVENT_ID,
    CAN_MSG_MT_SENSOR1_DATA_ID,
    MT_SENSOR_DATA_IDS,
    RESET_FEEDBACK_IDS,
)
from .messages import (
    HandleCalibrationStatusPayload,
    HandleDataPayload,
    ImuOrientationPayload,
    ImuVectorPayload,
    KeyEventPayload,
    MtSensorStatusPayload,
    MtStatusMsgType,
    ResetFeedbackPayload,
    StatusMessage,
)

_REQUIRED_DLC = {
    **{arbitration_id: 4 for arbitration_id in MT_SENSOR_DATA_IDS},
    **{arbitration_id: 2 for arbitration_id in RESET_FEEDBACK_IDS},
    CAN_MSG_HANDLE_DATA_ID: 6,
    CAN_MSG_HANDLE_CALIBRATION_STATUS_ID: 4,
    CAN_MSG_KEY_EVENT_ID: 2,
    CAN_MSG_IMU_LINEAR_ACCELERATION_ID: 6,
    CAN_MSG_IMU_ANGULAR_VELOCITY_ID: 6,
    CAN_MSG_IMU_ORIENTATION_ID: 8,
}


def required_dlc_for_status(arbitration_id: int) -> int:
    """Return the minimum DLC accepted by the C++ status parser, or zero."""
    return _REQUIRED_DLC.get(int(arbitration_id), 0)


def _none_status() -> StatusMessage:
    return StatusMessage(MtStatusMsgType.MtStatusNone)


def decode_status_from_can(arbitration_id: int, data: bytes) -> StatusMessage:
    """Parse a CAN frame into a status message.

    The C parser rejects frames with DLC greater than 8 or below the
    message-specific minimum. Valid payloads are padded to eight bytes
    because the C message structs store an eight-byte raw buffer.
    """
    raw_data = bytes(data)
    required_dlc = required_dlc_for_status(arbitration_id)
    if len(raw_data) > 8 or required_dlc == 0 or len(raw_data) < required_dlc:
        return _none_status()
    payload = raw_data.ljust(8, b"\x00")

    if arbitration_id in MT_SENSOR_DATA_IDS:
        sid = arbitration_id - CAN_MSG_MT_SENSOR1_DATA_ID
        return StatusMessage(
            MtStatusMsgType.MtSensorStatusMsg,
            mt_sensor=MtSensorStatusPayload(sensor_id=sid, raw=payload),
        )

    if arbitration_id in RESET_FEEDBACK_IDS:
        sid = arbitration_id - RESET_FEEDBACK_IDS[0]
        return StatusMessage(
            MtStatusMsgType.MtResetFeedbackMsg,
            reset_feedback=ResetFeedbackPayload(sensor_id=sid, raw=payload),
        )

    if arbitration_id == CAN_MSG_HANDLE_DATA_ID:
        return StatusMessage(MtStatusMsgType.HandleDataMsg, handle_data=HandleDataPayload(raw=payload))
    if arbitration_id == CAN_MSG_HANDLE_CALIBRATION_STATUS_ID:
        return StatusMessage(
            MtStatusMsgType.HandleCalibrationStatusMsg,
            handle_calibration=HandleCalibrationStatusPayload(raw=payload),
        )
    if arbitration_id == CAN_MSG_IMU_LINEAR_ACCELERATION_ID:
        return StatusMessage(
            MtStatusMsgType.ImuLinearAccelerationMsg,
            imu_linear_acceleration=ImuVectorPayload(raw=payload),
        )
    if arbitration_id == CAN_MSG_IMU_ANGULAR_VELOCITY_ID:
        return StatusMessage(
            MtStatusMsgType.ImuAngularVelocityMsg,
            imu_angular_velocity=ImuVectorPayload(raw=payload),
        )
    if arbitration_id == CAN_MSG_IMU_ORIENTATION_ID:
        return StatusMessage(
            MtStatusMsgType.ImuOrientationMsg,
            imu_orientation=ImuOrientationPayload(raw=payload),
        )
    if arbitration_id == CAN_MSG_KEY_EVENT_ID:
        return StatusMessage(MtStatusMsgType.KeyEventMsg, key_event=KeyEventPayload(raw=payload))

    return _none_status()
