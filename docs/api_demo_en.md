# UMA_SDK API Examples

[中文](api_demo.md)

> Each example includes standalone C++ and Python versions and does not require ROS 2. Read-only examples send no commands. The indicator light and encoder reset examples send CAN control frames.

## Table of Contents

- [Connect and Disconnect](#connect-and-disconnect)
- [Read Handle State](#read-handle-state)
  - [Read an Encoder Angle](#read-an-encoder-angle)
  - [Read the Joystick and Trigger](#read-the-joystick-and-trigger)
  - [Read IMU Orientation](#read-imu-orientation)
  - [Read the Handle Tip Pose](#read-the-handle-tip-pose)
  - [Read Side Button Events](#read-side-button-events)
- [Control the Indicator Light](#control-the-indicator-light)
- [Reset Encoders](#reset-encoders)
- [Build and Run](#build-and-run)

## Connect and Disconnect

### Open a CAN Interface — `Connect()` / `UmaBase.open()`

**Description:** Open the local SocketCAN interface and start the SDK background threads.

**C++ signatures:**

```cpp
void Connect(std::string dev_name, int32_t baud_rate = 0);
bool IsConnected() const;
void Disconnect();
```

**Parameters:**

| Name | Type | Description |
| --- | --- | --- |
| `dev_name` | `std::string` | CAN interface name, such as `"can0"`. |
| `baud_rate` | `int32_t` | Reserved. This argument does not configure the SocketCAN bitrate. |

**Return value:** `Connect()` returns no value. Use `IsConnected()` to check whether the local CAN interface is open. A result of `true` does not mean that the SDK has received data from the teaching handle.

Call `Disconnect()` when you no longer need the device. In the examples below, the `UmaBase` destructor closes the connection when `main()` returns.

**Python:** `UmaBase.open(channel)` opens the specified interface using SocketCAN by default and returns a connected `UmaBase` instance. It raises an exception if the interface cannot be opened. The examples use `with` to call `disconnect()` automatically on exit.

---

## Read Handle State

### Read a State Snapshot — `GetUmaState()` / `get_uma_state()`

**Description:** Read the latest state cached by the SDK without waiting for a new CAN frame.

**Signatures:**

```cpp
UmaState GetUmaState();
```

```python
def get_uma_state(self) -> UmaState: ...
```

**Return value:** A `UmaState` snapshot containing encoder, handle input, IMU, and other data. Each group has a separate receive counter you can check to see whether the corresponding CAN frames have arrived.

### Read an Encoder Angle

**Example:** Wait up to about one second for encoder data at CAN ID `0x201`, then print the angle in degrees. Check the receive counter first so the initial value of `0` is not mistaken for a measurement.

Encoder CAN IDs `0x200` through `0x206` map to array indices `0` through `6`. This example uses index `1` because the UMA configuration shown here reports encoder data at `0x201`, `0x202`, and `0x203` only. For other configurations, set `index` according to the CAN ID your device reports.

**C++:**

```cpp
#include <uma_sdk/base.hpp>

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    umacore::UmaBase device;
    device.Connect("can0");
    if (!device.IsConnected()) {
        std::cerr << "Cannot open can0\n";
        return 1;
    }

    constexpr int index = 1;  // CAN ID 0x201
    for (int i = 0; i < 100; ++i) {
        const auto state = device.GetUmaState();
        if (state.mt_sensor_get[index] != 0) {
            std::cout << state.mt_sensor_states[index].angle_deg << " deg\n";
            return 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    std::cerr << "No data from encoder index " << index << '\n';
    return 2;
}
```

**Python:**

```python
import time
from uma_sdk import UmaBase

index = 1  # CAN ID 0x201
with UmaBase.open("can0") as device:
    for _ in range(100):
        state = device.get_uma_state()
        if state.mt_sensor_get[index]:
            print(f"{state.mt_sensor_states[index].angle_deg} deg")
            break
        time.sleep(0.01)
    else:
        raise SystemExit(f"No data from encoder index {index}")
```

### Read the Joystick and Trigger

**Example:** Check `handle_status_get` to wait for the first handle data frame, then print the raw joystick X/Y and trigger values from `handle_state`. Run the example with the joystick deflected or the trigger held, then run it again with the controls released to compare the readings.

**C++:**

```cpp
#include <uma_sdk/base.hpp>

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    umacore::UmaBase device;
    device.Connect("can0");
    if (!device.IsConnected()) {
        std::cerr << "Cannot open can0\n";
        return 1;
    }

    for (int i = 0; i < 100; ++i) {
        const auto state = device.GetUmaState();
        if (state.handle_status_get != 0) {
            const auto& handle = state.handle_state;
            std::cout << "x=" << handle.x << " y=" << handle.y
                      << " trigger=" << handle.trigger << '\n';
            return 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    std::cerr << "No joystick or trigger data\n";
    return 2;
}
```

**Python:**

```python
import time
from uma_sdk import UmaBase

with UmaBase.open("can0") as device:
    for _ in range(100):
        state = device.get_uma_state()
        if state.handle_status_get:
            handle = state.handle_state
            print(f"x={handle.x} y={handle.y} trigger={handle.trigger}")
            break
        time.sleep(0.01)
    else:
        raise SystemExit("No joystick or trigger data")
```

### Read IMU Orientation

**Example:** Check `imu_orientation_get` to wait for orientation data, then print the quaternion in `w, x, y, z` order.

**C++:**

```cpp
#include <uma_sdk/base.hpp>

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    umacore::UmaBase device;
    device.Connect("can0");
    if (!device.IsConnected()) {
        std::cerr << "Cannot open can0\n";
        return 1;
    }

    for (int i = 0; i < 100; ++i) {
        const auto state = device.GetUmaState();
        if (state.imu_orientation_get != 0) {
            const auto& q = state.imu_orientation_state;
            std::cout << "w=" << q.w << " x=" << q.x
                      << " y=" << q.y << " z=" << q.z << '\n';
            return 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    std::cerr << "No IMU orientation data\n";
    return 2;
}
```

**Python:**

```python
import time
from uma_sdk import UmaBase

with UmaBase.open("can0") as device:
    for _ in range(100):
        state = device.get_uma_state()
        if state.imu_orientation_get:
            q = state.imu_orientation_state
            print(f"w={q.w} x={q.x} y={q.y} z={q.z}")
            break
        time.sleep(0.01)
    else:
        raise SystemExit("No IMU orientation data")
```

### Read the Handle Tip Pose

**Description:** The SDK computes the handle tip pose from encoder indices `1`, `2`, and `3` and the IMU quaternion. `position` is XYZ in metres in the handle model frame, without teleoperation scaling. `orientation` is a `(w, x, y, z)` quaternion. The pose is not an absolute position from an external tracking system.

**Signatures:**

```cpp
bool GetHandlePose(HandlePose& pose);
void SetHandlePoseConfig(const HandlePoseConfig& config);
void ResetHandlePoseReference();
```

```python
def get_handle_pose(self) -> Optional[HandlePose]: ...
def set_handle_pose_config(self, config: HandlePoseConfig) -> None: ...
def reset_handle_pose_reference(self) -> None: ...
```

**Return value:** In C++, the method returns `true` and writes to `pose` on success. If the pose is not ready, it returns `false` and leaves `pose` unchanged. In Python, it returns a `HandlePose` or `None`. After connecting, changing the configuration, or resetting the reference, the SDK waits for fresh readings from all three encoders and a valid IMU quaternion, then captures a software reference automatically. Keep the handle still while it captures the reference. Resetting the reference does not send a hardware zeroing command, and the XYZ coordinates of the reference pose are not necessarily zero.

**Parameters:** By default, `HandlePoseConfig` uses `UMA_Control`'s handle link geometry and IMU mounting correction, with no lateral base offset or tip extension. For the standard right-side `UMA_Control` configuration, set `angle_reverse` to `true` in C++ or `True` in Python. To specify a base offset, tip length, or mounting correction, adjust fields such as `world_to_base_y`, `gripper_length`, or `base_to_imu_rpy_deg`. See the [C++ type](../c++/include/uma_sdk/handle_pose.hpp) and [Python type](../python/model/handle_pose.py) for all fields.

**Example:** Wait for a valid tip pose, then print it. The result uses the latest valid CAN samples. The API does not guarantee that sensor samples are synchronized and does not check for data timeouts.

**C++:**

```cpp
#include <uma_sdk/base.hpp>

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    umacore::UmaBase device;
    device.Connect("can0");
    if (!device.IsConnected()) {
        std::cerr << "Cannot open can0\n";
        return 1;
    }

    umacore::HandlePose pose;
    for (int i = 0; i < 100; ++i) {
        if (device.GetHandlePose(pose)) {
            std::cout << "xyz (m):";
            for (double x : pose.position) std::cout << ' ' << x;
            std::cout << "\nwxyz:";
            for (double q : pose.orientation) std::cout << ' ' << q;
            std::cout << '\n';
            return 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    std::cerr << "No handle pose; check encoder and IMU data\n";
    return 2;
}
```

**Python:**

```python
import time
from uma_sdk import UmaBase

with UmaBase.open("can0") as device:
    for _ in range(100):
        pose = device.get_handle_pose()
        if pose is not None:
            print("xyz (m):", pose.position)
            print("wxyz:", pose.orientation)
            break
        time.sleep(0.01)
    else:
        raise SystemExit("No handle pose; check encoder and IMU data")
```

### Read Side Button Events

**Example:** You can trigger multiple events using the side buttons on the handle. Each time the example detects a new event, it prints the button ID (`key_id`) and action type (`click_type`) and restarts the five-second idle timer. It exits after five seconds without a new event and reports `No key event` if none was received. `key_event_state` is a snapshot, not a queue: if several events arrive between reads, only the latest is available.

| Button | Action | `key_id` | `click_type` |
| --- | --- | --- | --- |
| Left-side button | Short press | `1` | `1` |
| Left-side button | Quick double-click | `1` | `2` |
| Left-side button | Long press | `1` | `3` |
| Left-side button | Release after a long press | `1` | `4` |
| Right-side button | Short press | `2` | `1` |
| Right-side button | Quick double-click | `2` | `2` |
| Right-side button | Long press | `2` | `3` |
| Right-side button | Release after a long press | `2` | `4` |

**C++:**

```cpp
#include <uma_sdk/base.hpp>

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    umacore::UmaBase device;
    device.Connect("can0");
    if (!device.IsConnected()) {
        std::cerr << "Cannot open can0\n";
        return 1;
    }

    const auto idle_timeout = std::chrono::seconds(5);
    int last_event_count = device.GetUmaState().key_event_get;
    bool received_event = false;

    std::cout << "Press a handle button..." << std::endl;
    auto deadline = std::chrono::steady_clock::now() + idle_timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto state = device.GetUmaState();
        if (state.key_event_get != last_event_count) {
            last_event_count = state.key_event_get;
            received_event = true;
            deadline = std::chrono::steady_clock::now() + idle_timeout;
            const auto& event = state.key_event_state;
            std::cout << "key=" << static_cast<int>(event.key_id)
                      << " click=" << static_cast<int>(event.click_type) << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    if (!received_event) {
        std::cerr << "No key event\n";
        return 2;
    }
    return 0;
}
```

**Python:**

```python
import time
from uma_sdk import UmaBase

with UmaBase.open("can0") as device:
    idle_timeout = 5.0
    last_event_count = device.get_uma_state().key_event_get
    received_event = False

    print("Press a handle button...", flush=True)
    deadline = time.monotonic() + idle_timeout
    while time.monotonic() < deadline:
        state = device.get_uma_state()
        if state.key_event_get != last_event_count:
            last_event_count = state.key_event_get
            received_event = True
            deadline = time.monotonic() + idle_timeout
            event = state.key_event_state
            print(f"key={event.key_id} click={event.click_type}", flush=True)
        time.sleep(0.01)

    if not received_event:
        raise SystemExit("No key event")
```

---

## Control the Indicator Light

### Set the Indicator Light Color — `SetHandleLightCommand()` / `set_handle_light_command()`

**Description:** Queue a color change command for the SDK background thread to send. Before running the example, stop any other program that sends commands to the same handle, such as a ROS bridge.

**Signatures:**

```cpp
void SetHandleLightCommand(HandleLightControlCmd cmd);
```

```python
def set_handle_light_command(self, cmd: HandleLightControlCmd) -> None: ...
```

**Parameters:**

| Name | Type | Description |
| --- | --- | --- |
| `cmd` | `HandleLightControlCmd` | Indicator light command. Set `color_id` using `HandleLightControlCmd::ColorId` in C++ or `LightColorId` in Python. |

**Available colors (6):**

| Color | Enum member | ID |
| --- | --- | --- |
| Red | `RED` | `0x01` |
| Blue | `BLUE` | `0x02` |
| Yellow | `YELLOW` | `0x03` |
| Green | `GREEN` | `0x04` |
| White | `WHITE` | `0x05` |
| Orange | `ORANGE` | `0x06` |

**Return value:** `void` in C++ and `None` in Python. The return value does not confirm that the light changed color.

**Example:** The examples use green. To select another color, replace `GREEN` with a member from the table above. The examples pause briefly to give the background thread time to send the command. Check the light on the handle to confirm the change.

**C++:**

```cpp
#include <uma_sdk/base.hpp>

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    umacore::UmaBase device;
    device.Connect("can0");
    if (!device.IsConnected()) {
        std::cerr << "Cannot open can0\n";
        return 1;
    }

    using Light = umacore::HandleLightControlCmd;
    device.SetHandleLightCommand(Light{Light::ColorId::GREEN});
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    return 0;
}
```

**Python:**

```python
import time
from uma_sdk import HandleLightControlCmd, LightColorId, UmaBase

with UmaBase.open("can0") as device:
    cmd = HandleLightControlCmd(color_id=LightColorId.GREEN)
    device.set_handle_light_command(cmd)
    time.sleep(0.1)
```

---

## Reset Encoders

### Request an Encoder Reset — `SetResetCommand()` / `set_reset_command()`

**Description:** Queue an encoder reset request for the SDK background thread to send over CAN (ID `0x100`). The request cannot target an individual encoder. It does not zero the IMU or reset the SDK's handle tip pose reference.

> **Caution:** This is a hardware operation. Do not put it in the startup routine of a read-only program. Before setting the encoder zero, stop teleoperation and other control programs, place the handle in the device's specified zero position, and keep it still.

**Signatures:**

```cpp
void SetResetCommand(MtResetCmd cmd);
```

```python
def set_reset_command(self, cmd: MtResetCmd) -> None: ...
```

**Parameters:** `cmd` is an `MtResetCmd`. Use `MtResetCmd::ResetMode` in C++ and `ResetMode` in Python.

| `reset_mode` | ID | Purpose |
| --- | --- | --- |
| `ZERO` | `0x01` | Request encoder zeroing (the default mode). |
| `FACTORY` | `0x02` | Request that the encoders restore factory settings. |

**Return value:** `void` in C++ and `None` in Python. To confirm the result, compare `reset_feedback_get[i]` before and after the call to check for new feedback, then check `reset_mode_feedback` and `success` for that channel.

**Example:** Type `ZERO` to confirm and send one zeroing request. The example checks only encoder index `1` (data ID `0x201`, feedback ID `0x111`). Feedback for that channel does not confirm the result for other channels. If no matching feedback arrives within about two seconds, the outcome is unknown. Do not resend automatically. If you continue to compute the handle tip pose after zeroing, capture a new pose reference.

**C++:**

```cpp
#include <uma_sdk/base.hpp>

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

int main() {
    std::cout << "Type ZERO to set the encoder zero: ";
    std::string confirm;
    if (!(std::cin >> confirm) || confirm != "ZERO") return 0;

    umacore::UmaBase device;
    device.Connect("can0");
    if (!device.IsConnected()) {
        std::cerr << "Cannot open can0\n";
        return 1;
    }

    using Reset = umacore::MtResetCmd;
    constexpr auto mode = Reset::ResetMode::ZERO;
    constexpr int index = 1;
    const int before = device.GetUmaState().reset_feedback_get[index];
    device.SetResetCommand(Reset{mode});

    for (int i = 0; i < 200; ++i) {
        const auto state = device.GetUmaState();
        const auto& feedback = state.reset_feedback_states[index];
        if (state.reset_feedback_get[index] != before &&
            feedback.reset_mode_feedback == static_cast<int>(mode)) {
            std::cout << "Encoder index " << index << ": "
                      << (feedback.success ? "success" : "failed") << '\n';
            return feedback.success ? 0 : 2;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    std::cerr << "No matching reset feedback for encoder index " << index << '\n';
    return 3;
}
```

**Python:**

```python
import time
from uma_sdk import MtResetCmd, ResetMode, UmaBase

if input("Type ZERO to set the encoder zero: ").strip() != "ZERO":
    raise SystemExit("Cancelled")

index = 1
mode = ResetMode.ZERO
with UmaBase.open("can0") as device:
    before = device.get_uma_state().reset_feedback_get[index]
    device.set_reset_command(MtResetCmd(reset_mode=mode))

    for _ in range(200):
        state = device.get_uma_state()
        feedback = state.reset_feedback_states[index]
        if state.reset_feedback_get[index] != before and feedback.reset_mode_feedback == int(mode):
            print(f"Encoder index {index}: {'success' if feedback.success else 'failed'}")
            if not feedback.success:
                raise SystemExit(2)
            break
        time.sleep(0.01)
    else:
        raise SystemExit(f"No matching reset feedback for encoder index {index}")
```

---

## Build and Run

Follow the [README](../README.md#english) to configure SocketCAN. If the handle is connected to a different CAN interface, replace `can0` in the examples with that interface name.

### C++

Build the C++ SDK as described in the README. Save a C++ example as `main.cpp` and create the following `CMakeLists.txt` in the same directory:

```cmake
cmake_minimum_required(VERSION 3.13)
project(api_demo LANGUAGES CXX)
find_package(uma_sdk CONFIG REQUIRED)
add_executable(api_demo main.cpp)
target_link_libraries(api_demo PRIVATE uma_sdk::uma_sdk)
```

Run the following in the example directory. Replace the first line with the path to your SDK installation’s setup script:

```bash
source /path/to/UMA_SDK/install/setup.bash
cmake -S . -B build
cmake --build build
./build/api_demo
```

### Python

Install the SDK in an activated Python 3.9 or newer virtual environment. You do not need to build the C++ SDK:

```bash
python -m pip install -e /path/to/UMA_SDK/python
```

Save a Python example as `main.py` and run it from the same environment:

```bash
python main.py
```
