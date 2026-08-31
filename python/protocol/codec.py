"""Encode control frames (aligned with the CAN parser)."""

from __future__ import annotations

from .can_ids import (
    CAN_MSG_HANDLE_LIGHT_CONTROL_CMD_ID,
    CAN_MSG_HANDLE_MOTOR_CONTROL_CMD_ID,
    CAN_MSG_RESET_CONTROL_CMD_ID,
)


def encode_reset_control(reset_mode: int) -> tuple[int, bytes]:
    raw = bytearray(8)
    raw[0] = reset_mode & 0xFF
    return CAN_MSG_RESET_CONTROL_CMD_ID, bytes(raw)


def encode_handle_motor_control(command_id: int) -> tuple[int, bytes]:
    raw = bytearray(8)
    raw[0] = command_id & 0xFF
    return CAN_MSG_HANDLE_MOTOR_CONTROL_CMD_ID, bytes(raw)


def encode_handle_light_control(color_id: int, command_id: int = 0x01) -> tuple[int, bytes]:
    raw = bytearray(8)
    raw[0] = command_id & 0xFF
    raw[1] = color_id & 0xFF
    return CAN_MSG_HANDLE_LIGHT_CONTROL_CMD_ID, bytes(raw)
