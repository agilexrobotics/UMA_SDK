"""Apply decoded :class:`~tego_sdk.protocol.messages.StatusMessage` to :class:`TegoState` (aligned with TegoBase::UpdateTegoState)."""

from __future__ import annotations

import math
import struct
from typing import TYPE_CHECKING

from protocol.messages import MtStatusMsgType, StatusMessage

if TYPE_CHECKING:
    from .state import TegoState


def _add_count(count: int, loop_len: int) -> int:
    return (count + 1) % loop_len


def _i16_lo_hi(lo: int, hi: int) -> int:
    """Interpret ``lo`` as low byte and ``hi`` as high byte (little-endian int16)."""
    v = (lo & 0xFF) | ((hi & 0xFF) << 8)
    if v >= 0x8000:
        v -= 0x10000
    return v


def _u16_lo_hi(lo: int, hi: int) -> int:
    """Same layout as :func:`_i16_lo_hi` but unsigned (for trigger)."""
    return (lo & 0xFF) | ((hi & 0xFF) << 8)


def update_tego_state(status_msg: StatusMessage, state: TegoState) -> None:
    """Update ``state`` in place from a decoded status message."""
    mt = status_msg.msg_type

    if mt == MtStatusMsgType.MtSensorStatusMsg:
        assert status_msg.mt_sensor is not None
        msg = status_msg.mt_sensor
        raw = msg.raw
        hh, hl, lh, ll = raw[0], raw[1], raw[2], raw[3]
        angle_rad = struct.unpack("<f", bytes([ll, lh, hl, hh]))[0]
        sid = msg.sensor_id
        if not 0 <= sid < len(state.mt_sensor_states):
            return
        state.mt_sensor_get[sid] = _add_count(state.mt_sensor_get[sid], state.loop_len)
        st = state.mt_sensor_states[sid]
        st.angle_rad = angle_rad
        st.angle_deg = angle_rad * 180.0 / math.pi

    elif mt == MtStatusMsgType.MtResetFeedbackMsg:
        assert status_msg.reset_feedback is not None
        msg = status_msg.reset_feedback
        raw = msg.raw
        sid = msg.sensor_id
        if not 0 <= sid < len(state.reset_feedback_states):
            return
        state.reset_feedback_get[sid] = _add_count(state.reset_feedback_get[sid], state.loop_len)
        rf = state.reset_feedback_states[sid]
        rf.reset_mode_feedback = raw[0]
        rf.success = raw[1] == 0xAA

    elif mt == MtStatusMsgType.HandleDataMsg:
        assert status_msg.handle_data is not None
        raw = status_msg.handle_data.raw
        state.handle_status_get = _add_count(state.handle_status_get, state.loop_len)
        hs = state.handle_state
        # Wire: [x_high, x_low, y_high, y_low, tr_high, tr_low, ...]; value = low | (high<<8)
        hs.x = _i16_lo_hi(raw[1], raw[0])
        hs.y = _i16_lo_hi(raw[3], raw[2])
        hs.trigger = _u16_lo_hi(raw[5], raw[4])

    elif mt == MtStatusMsgType.HandleCalibrationStatusMsg:
        assert status_msg.handle_calibration is not None
        raw = status_msg.handle_calibration.raw
        state.handle_calibration_get = _add_count(state.handle_calibration_get, state.loop_len)
        cal = state.handle_calibration_state
        cal.x = raw[0]
        cal.y = raw[1]
        cal.trigger = raw[2]
        cal.all = raw[3]

    elif mt == MtStatusMsgType.ImuLinearAccelerationMsg:
        assert status_msg.imu_linear_acceleration is not None
        raw = status_msg.imu_linear_acceleration.raw
        state.imu_linear_acceleration_get = _add_count(state.imu_linear_acceleration_get, state.loop_len)
        im = state.imu_linear_acceleration_state
        g = state.G
        im.x = _i16_lo_hi(raw[0], raw[1]) / 1000.0 * g
        im.y = _i16_lo_hi(raw[2], raw[3]) / 1000.0 * g
        im.z = _i16_lo_hi(raw[4], raw[5]) / 1000.0 * g

    elif mt == MtStatusMsgType.ImuAngularVelocityMsg:
        assert status_msg.imu_angular_velocity is not None
        raw = status_msg.imu_angular_velocity.raw
        state.imu_angular_velocity_get = _add_count(state.imu_angular_velocity_get, state.loop_len)
        im = state.imu_angular_velocity_state
        scale = math.pi / 180.0 / 10.0
        im.x = _i16_lo_hi(raw[0], raw[1]) * scale
        im.y = _i16_lo_hi(raw[2], raw[3]) * scale
        im.z = _i16_lo_hi(raw[4], raw[5]) * scale

    elif mt == MtStatusMsgType.ImuOrientationMsg:
        assert status_msg.imu_orientation is not None
        raw = status_msg.imu_orientation.raw
        state.imu_orientation_get = _add_count(state.imu_orientation_get, state.loop_len)
        im = state.imu_orientation_state
        im.w = _i16_lo_hi(raw[0], raw[1]) / 10000.0
        im.x = _i16_lo_hi(raw[2], raw[3]) / 10000.0
        im.y = _i16_lo_hi(raw[4], raw[5]) / 10000.0
        im.z = _i16_lo_hi(raw[6], raw[7]) / 10000.0

    elif mt == MtStatusMsgType.KeyEventMsg:
        assert status_msg.key_event is not None
        raw = status_msg.key_event.raw
        key_id, click_type = raw[0], raw[1]
        state.key_event_get = _add_count(state.key_event_get, state.loop_len)
        state.key_event_state.key_id = key_id
        state.key_event_state.click_type = click_type
        if key_id == 0x01:
            state.key1_get = _add_count(state.key1_get, state.loop_len)
            state.key1_click_type = click_type
        elif key_id == 0x02:
            state.key2_get = _add_count(state.key2_get, state.loop_len)
            state.key2_click_type = click_type

