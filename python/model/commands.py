"""Controller command types."""

from __future__ import annotations

from dataclasses import dataclass
from enum import IntEnum


class ResetMode(IntEnum):
    ZERO = 0x01
    FACTORY = 0x02


@dataclass
class MtResetCmd:
    reset_mode: ResetMode = ResetMode.ZERO


class MotorMode(IntEnum):
    START = 0x01
    STOP = 0x02


@dataclass
class HandleMotorControlCmd:
    motor_mode: MotorMode = MotorMode.STOP


class LightColorId(IntEnum):
    RED = 0x01
    BLUE = 0x02
    YELLOW = 0x03
    GREEN = 0x04
    WHITE = 0x05
    ORANGE = 0x06


@dataclass
class HandleLightControlCmd:
    color_id: LightColorId = LightColorId.RED


class BaudRate(IntEnum):
    BAUDRATE_100K = 0x04
    BAUDRATE_125K = 0x03
    BAUDRATE_250K = 0x02
    BAUDRATE_500K = 0x00
    BAUDRATE_1000K = 0x01


class EncoderMode(IntEnum):
    DEFAULT = 0x00
    AUTO_RETURN_ENCODER = 0xAA
    AUTO_RETURN_ANGULAR_VELOCITY_SIGNED = 0x02
    AUTO_RETURN_ANGULAR_VELOCITY_UNSIGNED = 0x07
    AUTO_RETURN_EXTEND_ENCODER = 0x18
    AUTO_RETURN_EXTEND_ANGULAR_VELOCITY_SIGNED = 0x12
    AUTO_RETURN_EXTEND_ANGULAR_VELOCITY_UNSIGNED = 0x17


@dataclass
class TegoControlCmd:
    """Encoder / Tego control fields (C ``union`` simplified). Wire encoding is not in the C SDK; use :meth:`tego_sdk.TegoBase.send_raw` if needed."""

    len: int = 0
    encoder_id: int = 0
    command_code: int = 0
    payload_u32: int = 0
    encoder_id_target: int = 0
    baud_rate: int = 0
    encoder_mode: EncoderMode = EncoderMode.DEFAULT
    encoder_return_time: int = 0

