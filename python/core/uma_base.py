"""High-level Uma client."""

from __future__ import annotations

import copy
import threading
import time
from typing import Any, Optional

import can

from model.commands import (
    UmaControlCmd,
    HandleLightControlCmd,
    HandleMotorControlCmd,
    MtResetCmd,
)
from model.handle_pose import HandlePose, HandlePoseConfig
from model.state import UmaState
from model.update import update_uma_state
from protocol.codec import (
    encode_handle_light_control,
    encode_handle_motor_control,
    encode_reset_control,
)
from protocol.parser import decode_status_from_can

from .handle_pose_tracker import HandlePoseTracker


class UmaBase:
    """SocketCAN client with a periodic command thread and merged RX state."""

    def __init__(self) -> None:
        self._bus: Optional[can.BusABC] = None
        self._notifier: Optional[can.Notifier] = None
        self._cmd_thread: Optional[threading.Thread] = None
        self._cmd_thread_started = False
        self._stop = threading.Event()

        self._uma_state = UmaState()
        self._state_lock = threading.Lock()
        self._pose_tracker = HandlePoseTracker()

        self._reset_cmd_mutex = threading.Lock()
        self._handle_motor_mutex = threading.Lock()
        self._handle_light_mutex = threading.Lock()
        self._uma_ctrl_mutex = threading.Lock()

        self._current_reset_cmd: Optional[MtResetCmd] = None
        self._current_handle_motor: Optional[HandleMotorControlCmd] = None
        self._current_handle_light: Optional[HandleLightControlCmd] = None
        self._current_uma_ctrl: Optional[UmaControlCmd] = None

        self._reset_ctrl_requested = False
        self._handle_motor_requested = False
        self._handle_light_requested = False
        self._uma_ctrl_requested = False

        self._cmd_thread_period_ms = 10
        self._can_connected = False

    def connect(
        self,
        channel: str,
        *,
        interface: str = "socketcan",
        **kwargs: Any,
    ) -> None:
        """Open a python-can bus (default: SocketCAN ``channel``, e.g. ``can0``)."""
        if self._bus is not None:
            raise RuntimeError("Already connected; call disconnect() first.")
        bus: Optional[can.BusABC] = None
        notifier: Optional[can.Notifier] = None
        try:
            bus = can.Bus(channel=channel, interface=interface, **kwargs)
            self.reset_handle_pose_reference()
            # Use a bounded receive wait so the old listener can stop before reconnecting.
            notifier = can.Notifier(bus, [self._on_can_message], timeout=0.1)
            self._bus = bus
            self._notifier = notifier
            self._can_connected = True
            self._start_cmd_thread()
        except Exception:
            if notifier is not None:
                notifier.stop()
            if bus is not None:
                bus.shutdown()
            self._bus = None
            self._notifier = None
            self._can_connected = False
            raise

    def disconnect(self) -> None:
        """Stop threads and close the bus."""
        self._stop.set()
        if self._notifier is not None:
            self._notifier.stop()
            self._notifier = None
        if self._cmd_thread is not None and self._cmd_thread.is_alive():
            self._cmd_thread.join(timeout=3.0)
        self._cmd_thread = None
        self._cmd_thread_started = False
        if self._bus is not None:
            self._bus.shutdown()
            self._bus = None
        self._can_connected = False
        self.reset_handle_pose_reference()
        self._stop.clear()

    def set_cmd_thread_period_ms(self, period_ms: int) -> None:
        self._cmd_thread_period_ms = max(1, int(period_ms))

    def set_reset_command(self, cmd: MtResetCmd) -> None:
        with self._reset_cmd_mutex:
            self._current_reset_cmd = cmd
            self._reset_ctrl_requested = True

    def set_handle_motor_command(self, cmd: HandleMotorControlCmd) -> None:
        with self._handle_motor_mutex:
            self._current_handle_motor = cmd
            self._handle_motor_requested = True

    def set_handle_light_command(self, cmd: HandleLightControlCmd) -> None:
        with self._handle_light_mutex:
            self._current_handle_light = cmd
            self._handle_light_requested = True

    def set_uma_control_command(self, cmd: UmaControlCmd) -> None:
        """Store encoder/Uma command for future TX (wire encoding not in C SDK; use :meth:`send_raw`)."""
        with self._uma_ctrl_mutex:
            self._current_uma_ctrl = cmd
            self._uma_ctrl_requested = True

    def set_change_encoder_id_command(self, cmd: UmaControlCmd) -> None:
        self.set_uma_control_command(cmd)

    def set_encoder_baud_rate_command(self, cmd: UmaControlCmd) -> None:
        self.set_uma_control_command(cmd)

    def set_encoder_mode_command(self, cmd: UmaControlCmd) -> None:
        self.set_uma_control_command(cmd)

    def set_encoder_return_time_command(self, cmd: UmaControlCmd) -> None:
        self.set_uma_control_command(cmd)

    def set_encoder_zero_command(self, cmd: UmaControlCmd) -> None:
        self.set_uma_control_command(cmd)

    def is_connected(self) -> bool:
        """Return whether the CAN transport is currently connected."""
        return self._can_connected

    def get_uma_state(self) -> UmaState:
        with self._state_lock:
            return copy.deepcopy(self._uma_state)

    def get_handle_pose(self) -> Optional[HandlePose]:
        """Return the unscaled model pose, or None until the required data arrive."""
        with self._state_lock:
            return self._pose_tracker.get_pose() if self._can_connected else None

    def set_handle_pose_config(self, config: HandlePoseConfig) -> None:
        """Set the geometry and wait for a new software reference from live data."""
        with self._state_lock:
            self._pose_tracker.set_config(config)

    def reset_handle_pose_reference(self) -> None:
        """Retake the software reference from new frames, without sending a command."""
        with self._state_lock:
            self._pose_tracker.reset_reference()

    def send_raw(self, arbitration_id: int, data: bytes, *, is_extended_id: bool = False) -> None:
        """Send a single CAN frame (for encoder commands or experiments)."""
        if not self._can_connected or self._bus is None:
            raise RuntimeError("Not connected.")

        arb = int(arbitration_id)
        max_id = 0x1FFFFFFF if is_extended_id else 0x7FF
        if arb < 0 or arb > max_id:
            kind = "extended CAN" if is_extended_id else "standard CAN"
            raise ValueError(f"{kind} arbitration ID must be in [0, 0x{max_id:X}]")

        payload = bytes(data)
        if len(payload) > 8:
            raise ValueError("CAN payload must be at most 8 bytes")

        msg = can.Message(
            arbitration_id=arb,
            data=payload,
            is_extended_id=is_extended_id,
        )
        self._bus.send(msg)

    def _start_cmd_thread(self) -> None:
        if self._cmd_thread_started:
            return
        self._stop.clear()
        self._cmd_thread = threading.Thread(target=self._control_loop, name="uma-cmd-loop", daemon=True)
        self._cmd_thread.start()
        self._cmd_thread_started = True

    def _on_can_message(self, msg: can.Message) -> None:
        if msg.is_error_frame:
            return
        status = decode_status_from_can(int(msg.arbitration_id), bytes(msg.data))
        if status.msg_type.value == 0:
            return
        with self._state_lock:
            update_uma_state(status, self._uma_state)
            if status.mt_sensor is not None:
                sensor_id = status.mt_sensor.sensor_id
                if 1 <= sensor_id <= 3:
                    self._pose_tracker.update_encoder(
                        sensor_id, self._uma_state.mt_sensor_states[sensor_id].angle_rad
                    )
            elif status.imu_orientation is not None:
                imu = self._uma_state.imu_orientation_state
                self._pose_tracker.update_imu((imu.w, imu.x, imu.y, imu.z))

    def _control_loop(self) -> None:
        while not self._stop.is_set():
            tic = time.perf_counter()
            if self._reset_ctrl_requested:
                self._send_reset_cmd()
            if self._handle_motor_requested:
                self._send_handle_motor_cmd()
            if self._handle_light_requested:
                self._send_handle_light_cmd()
            elapsed_ms = (time.perf_counter() - tic) * 1000.0
            sleep_ms = self._cmd_thread_period_ms - elapsed_ms
            if sleep_ms > 0:
                time.sleep(sleep_ms / 1000.0)

    def _send_reset_cmd(self) -> None:
        with self._reset_cmd_mutex:
            if self._current_reset_cmd is None:
                self._reset_ctrl_requested = False
                return
            mode = int(self._current_reset_cmd.reset_mode)
            self._reset_ctrl_requested = False
        if not self._can_connected or self._bus is None:
            return
        arb, payload = encode_reset_control(mode)
        self._bus.send(
            can.Message(arbitration_id=arb, data=payload, is_extended_id=False)
        )

    def _send_handle_motor_cmd(self) -> None:
        with self._handle_motor_mutex:
            if self._current_handle_motor is None:
                self._handle_motor_requested = False
                return
            mid = int(self._current_handle_motor.motor_mode)
            self._handle_motor_requested = False
        if not self._can_connected or self._bus is None:
            return
        arb, payload = encode_handle_motor_control(mid)
        self._bus.send(
            can.Message(arbitration_id=arb, data=payload, is_extended_id=False)
        )

    def _send_handle_light_cmd(self) -> None:
        with self._handle_light_mutex:
            if self._current_handle_light is None:
                self._handle_light_requested = False
                return
            cid = int(self._current_handle_light.color_id)
            self._handle_light_requested = False
        if not self._can_connected or self._bus is None:
            return
        arb, payload = encode_handle_light_control(cid)
        self._bus.send(
            can.Message(arbitration_id=arb, data=payload, is_extended_id=False)
        )

    def __enter__(self) -> UmaBase:
        return self

    def __exit__(self, *args: object) -> None:
        self.disconnect()

    @classmethod
    def open(cls, channel: str, **kwargs: Any) -> UmaBase:
        """Connect and return an instance for use with ``with``."""
        inst = cls()
        inst.connect(channel, **kwargs)
        return inst

UmaBase = UmaBase
