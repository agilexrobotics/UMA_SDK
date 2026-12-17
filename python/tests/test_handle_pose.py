import math
import struct
import time
import unittest
from uuid import uuid4

import can

from uma_sdk import HandlePoseConfig, UmaBase


def encoder(sensor_id, angle):
    return 0x200 + sensor_id, struct.pack(">f", angle)


def imu(w, x, y, z):
    return 0x488, struct.pack("<hhhh", w, x, y, z)


class HandlePoseTest(unittest.TestCase):
    def setUp(self):
        self.channel = f"uma-pose-{uuid4()}"
        self.peer = can.Bus(interface="virtual", channel=self.channel)
        self.addCleanup(self.peer.shutdown)
        self.device = UmaBase.open(self.channel, interface="virtual")
        self.addCleanup(self.device.disconnect)

    def send(self, *frames):
        # The unused encoder 0 is a barrier; its counter advances after all frames
        # above it have been processed by the receiving thread.
        prev = self.device.get_uma_state().mt_sensor_get[0]
        for can_id, data in (*frames, encoder(0, 0.0)):
            self.peer.send(can.Message(arbitration_id=can_id, data=data, is_extended_id=False))
        deadline = time.monotonic() + 2.0
        while time.monotonic() < deadline:
            if self.device.get_uma_state().mt_sensor_get[0] != prev:
                return
            time.sleep(0.002)
        self.fail("Receive callback did not process the test frames")

    def assert_pose(self, xyz, wxyz, places=9):
        pose = self.device.get_handle_pose()
        self.assertIsNotNone(pose)
        for value, expected in zip(pose.position, xyz):
            self.assertAlmostEqual(value, expected, places=places)
        dot = sum(a * b for a, b in zip(pose.orientation, wxyz))
        self.assertAlmostEqual(abs(dot), 1.0, places=places)

    def test_reference_readiness_and_reset(self):
        segments = (
            (0.0, 0.0, 0.0, 0.0, 0.0, 0.0),
            (1.0, 0.0, 0.0, 0.0, 0.0, 0.0),
            (0.0, 0.0, 0.0, 0.0, 0.0, 0.0),
            (0.0, 0.0, 0.0, 0.0, 0.0, 0.0),
        )
        self.device.set_handle_pose_config(HandlePoseConfig(
            segments=segments, base_to_imu_rpy_deg=(0.0, 0.0, 0.0), gripper_length=0.25,
        ))
        self.send(encoder(1, 0), encoder(2, 0), encoder(3, 0), (0x188, bytes(6)))
        self.assertIsNone(self.device.get_handle_pose())  # acceleration is not orientation
        self.send(imu(0, 0, 0, 0))
        self.assertIsNone(self.device.get_handle_pose())

        self.send(imu(10000, 0, 0, 0))
        self.send(encoder(1, math.pi / 2), imu(7071, 0, 0, 7071))
        half = math.sqrt(0.5)
        # Check that the reference was latched before the first successful getter.
        self.assert_pose((0, -0.75, 0), (half, 0, 0, half), places=6)
        self.send(encoder(2, float("nan")))
        self.assertIsNone(self.device.get_handle_pose())
        self.send(encoder(2, 0))
        self.assert_pose((0, -0.75, 0), (half, 0, 0, half), places=6)

        self.device.reset_handle_pose_reference()
        self.send(encoder(1, 2), encoder(2, 2), imu(7071, 0, 0, 7071))
        self.assertIsNone(self.device.get_handle_pose())
        self.send(encoder(3, 2))
        self.assert_pose((1.25, 0, 0), (1, 0, 0, 0))
        self.assertIsNone(self.peer.recv(0.05))  # the pose API sends no CAN commands

    def test_matches_control_without_zoom(self):
        # Reference values from UMA_Control's unscaled model with normalized IMU input.
        self.device.set_handle_pose_config(HandlePoseConfig(
            angle_reverse=True, base_reverse=True, world_to_base_y=-0.15,
            gripper_length=0.14, angle2_offset=0.12, imu_zero_rpy=(0.05, -0.04, 0.08),
        ))
        self.send(encoder(1, 0.25), encoder(2, -0.5), encoder(3, 0.75), imu(9239, 0, 0, 3827))
        self.send(encoder(1, 0.625), encoder(2, -0.125), encoder(3, -0.25), imu(7071, 0, 7071, 0))
        self.assert_pose(
            (0.1995504847476101, -0.03298758180037781, 0.2029573049220764),
            (0.6212630606289592, 0.3466468411254304, 0.18551520178158423, 0.6778290986256326),
        )

    def test_reconnect_and_config_require_fresh_samples(self):
        self.send(encoder(1, 0), encoder(2, 0), encoder(3, 0), imu(10000, 0, 0, 0))
        self.assertIsNotNone(self.device.get_handle_pose())
        self.device.disconnect()
        self.assertIsNone(self.device.get_handle_pose())
        self.device.connect(self.channel, interface="virtual")
        self.send(encoder(1, 0), encoder(2, 0), imu(10000, 0, 0, 0))
        self.assertIsNone(self.device.get_handle_pose())
        self.send(encoder(3, 0))
        self.assertIsNotNone(self.device.get_handle_pose())
        with self.assertRaises(ValueError):
            self.device.set_handle_pose_config(HandlePoseConfig(world_to_base_y=math.nan))
        self.assertIsNotNone(self.device.get_handle_pose())
        self.device.set_handle_pose_config(HandlePoseConfig(world_to_base_y=0.15))
        self.assertIsNone(self.device.get_handle_pose())


if __name__ == "__main__":
    unittest.main()
