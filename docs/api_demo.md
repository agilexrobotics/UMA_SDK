# UMA_SDK API 使用示例

[English](api_demo_en.md)

> 每个示例都提供可独立运行的 C++ 和 Python 版本，不依赖 ROS 2。读取示例不发送控制命令；指示灯和编码器复位示例会发送 CAN 控制帧。

## 目录

- [连接与断开](#连接与断开)
- [读取示教器状态](#读取示教器状态)
  - [读取编码器角度](#读取编码器角度)
  - [读取摇杆和扳机](#读取摇杆和扳机)
  - [读取 IMU 姿态](#读取-imu-姿态)
  - [读取手柄末端位姿](#读取手柄末端位姿)
  - [读取按键事件](#读取按键事件)
- [控制指示灯](#控制指示灯)
- [编码器复位](#编码器复位)
- [编译与运行](#编译与运行)

## 连接与断开

### 打开 CAN 接口 — `Connect()` / `UmaBase.open()`

**说明：** 打开本地 SocketCAN 接口，并启动 SDK 的后台线程。

**C++ 函数定义：**

```cpp
void Connect(std::string dev_name, int32_t baud_rate = 0);
bool IsConnected() const;
void Disconnect();
```

**参数：**

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `dev_name` | `std::string` | CAN 接口名，例如 `"can0"`。 |
| `baud_rate` | `int32_t` | 保留参数，不会配置 SocketCAN 波特率。 |

**返回值：** `Connect()` 无返回值。通过 `IsConnected()` 判断本地 CAN 接口是否已打开；返回 `true` 不代表已收到示教器数据。

不再使用设备时，可调用 `Disconnect()`。下面的示例在 `main()` 返回时由 `UmaBase` 的析构函数自动关闭连接。

**Python：** `UmaBase.open(channel)` 默认通过 SocketCAN 打开指定接口，返回已连接的 `UmaBase`；打开失败会抛出异常。示例使用 `with`，离开代码块时会自动调用 `disconnect()`。

---

## 读取示教器状态

### 获取状态快照 — `GetUmaState()` / `get_uma_state()`

**说明：** 读取 SDK 当前保存的状态快照，不等待新的 CAN 帧。

**函数定义：**

```cpp
UmaState GetUmaState();
```

```python
def get_uma_state(self) -> UmaState: ...
```

**返回值：** `UmaState`，包含编码器、手柄输入和 IMU 等状态。各组数据有独立的接收计数，用来判断是否已经收到对应的 CAN 帧。

### 读取编码器角度

**使用示例：** 约 1 秒内收到 CAN ID `0x201` 的编码器数据，就打印角度（单位：度）。先检查对应的接收计数，避免把初始值 `0` 当成实测角度。

编码器 CAN ID `0x200`～`0x206` 对应数组下标 `0`～`6`。本例用下标 `1`，因为 UMA 只上报 `0x201`、`0x202`、`0x203` 三路编码器数据。其他配置可根据实际收到的 CAN ID 修改 `index`。

**C++：**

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

**Python：**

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

### 读取摇杆和扳机

**使用示例：** 通过 `handle_status_get` 等待第一帧手柄数据，再打印 `handle_state` 中的摇杆 X/Y 和扳机原始值。运行前可将摇杆拨到一侧或扣住扳机，再与松开时的读数对比。

**C++：**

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

**Python：**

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

### 读取 IMU 姿态

**使用示例：** 通过 `imu_orientation_get` 等待姿态数据，再按 `w, x, y, z` 的顺序打印四元数。

**C++：**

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

**Python：**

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

### 读取手柄末端位姿

**说明：** SDK 直接用编码器下标 `1`、`2`、`3` 和 IMU 四元数计算末端位姿。`position` 是手柄模型坐标系下未经过遥操缩放的 XYZ（米），`orientation` 是 `(w, x, y, z)` 四元数。它不是外部定位测得的绝对坐标。

**函数定义：**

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

**返回值：** C++ 成功时返回 `true`，并写入 `pose`；未就绪时返回 `false`，不修改 `pose`。Python 返回 `HandlePose` 或 `None`。连接、修改配置或重置后，SDK 会等三路编码器和有效 IMU 四元数都收到新数据，再自动记录软件参考。建议在记录参考时保持手柄静止。重置参考不会发送设备置零命令；参考姿态的 XYZ 不一定为零。

**参数：** `HandlePoseConfig` 默认使用 `UMA_Control` 的手柄连杆参数和 IMU 安装修正，不加底座侧向偏移或末端延伸。按 `UMA_Control` 标准右侧配置使用时，设置 `angle_reverse` 为 `true` / `True`。需要指定底座偏移、末端长度或安装修正时，可修改 `world_to_base_y`、`gripper_length`、`base_to_imu_rpy_deg` 等字段。具体字段见 [C++ 类型](../c++/include/uma_sdk/handle_pose.hpp) 和 [Python 类型](../python/model/handle_pose.py)。

**使用示例：** 等待末端位姿就绪，打印一帧。结果来自最新有效的 CAN 样本；这个接口本身不保证各传感器的采样时间同步，也不执行数据超时检测。

**C++：**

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

**Python：**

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

### 读取侧边按键事件
**使用示例：** 运行后可连续操作示教器侧边按键。每次检测到新事件，打印按键编号 `key_id` 和动作类型 `click_type`，并重新开始计时。连续 5 秒没有新事件就退出；如果始终没收到事件，则提示 `No key event`。`key_event_state` 是最新事件的快照，不是事件队列；两次读取之间若发生多个事件，只能读到最后一个。

| 按键 | 动作 | `key_id` | `click_type` |
| --- | --- | --- | --- |
| 左侧键 | 短按 | `1` | `1` |
| 左侧键 | 快速双击 | `1` | `2` |
| 左侧键 | 长按 | `1` | `3` |
| 左侧键 | 长按松开 | `1` | `4` |
| 右侧键 | 短按 | `2` | `1` |
| 右侧键 | 快速双击 | `2` | `2` |
| 右侧键 | 长按 | `2` | `3` |
| 右侧键 | 长按松开 | `2` | `4` |

**C++：**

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

**Python：**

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

## 控制指示灯

### 设置指示灯颜色 — `SetHandleLightCommand()` / `set_handle_light_command()`

**说明：** 提交变色命令，由 SDK 的后台线程发送。运行前请停止正在向同一示教器发命令的程序，例如 ROS bridge。

**函数定义：**

```cpp
void SetHandleLightCommand(HandleLightControlCmd cmd);
```

```python
def set_handle_light_command(self, cmd: HandleLightControlCmd) -> None: ...
```

**参数：**

| 名称 | 类型 | 说明 |
| --- | --- | --- |
| `cmd` | `HandleLightControlCmd` | 指示灯命令。`color_id` 在 C++ 中使用 `HandleLightControlCmd::ColorId`，在 Python 中使用 `LightColorId`。 |

**可用颜色（6 种）：**

| 颜色 | 枚举名 | 编号 |
| --- | --- | --- |
| 红色 | `RED` | `0x01` |
| 蓝色 | `BLUE` | `0x02` |
| 黄色 | `YELLOW` | `0x03` |
| 绿色 | `GREEN` | `0x04` |
| 白色 | `WHITE` | `0x05` |
| 橙色 | `ORANGE` | `0x06` |

**返回值：** C++ 为 `void`，Python 为 `None`，不能据此确认设备已变色。

**使用示例：** 下方以绿色为例。要切换其他颜色，把 `GREEN` 换成上表中的枚举名。提交命令后短暂停留，让后台线程有时间发送。请观察示教器灯色确认结果。

**C++：**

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

**Python：**

```python
import time
from uma_sdk import HandleLightControlCmd, LightColorId, UmaBase

with UmaBase.open("can0") as device:
    cmd = HandleLightControlCmd(color_id=LightColorId.GREEN)
    device.set_handle_light_command(cmd)
    time.sleep(0.1)
```

---

## 编码器复位

### 请求编码器复位 — `SetResetCommand()` / `set_reset_command()`

**说明：** 提交编码器复位请求，由 SDK 的后台线程通过 CAN（ID `0x100`）发送。请求不能指定单路编码器。这不是 IMU 置零，也不会重置 SDK 的末端位姿参考。

> **注意：** 这是硬件操作，不要把它放进只读程序的初始化流程。置零前先停止遥操和其他控制程序，按设备要求将示教器放在规定的零位并保持静止。

**函数定义：**

```cpp
void SetResetCommand(MtResetCmd cmd);
```

```python
def set_reset_command(self, cmd: MtResetCmd) -> None: ...
```

**参数：** `cmd` 为 `MtResetCmd`。C++ 使用 `MtResetCmd::ResetMode`，Python 使用 `ResetMode`。

| `reset_mode` | 编号 | 作用 |
| --- | --- | --- |
| `ZERO` | `0x01` | 请求编码器置零（默认模式）。 |
| `FACTORY` | `0x02` | 请求编码器恢复出厂设置。 |

**返回值：** C++ 为 `void`，Python 为 `None`。要确认执行结果，先比较调用前后的 `reset_feedback_get[i]` 判断是否收到新反馈，再检查对应反馈的 `reset_mode_feedback` 和 `success`。

**使用示例：** 手动输入 `ZERO` 确认后，发送一次置零请求。示例只检查编码器下标 `1`（数据 ID `0x201`，反馈 ID `0x111`），不代表其他通道也已成功。约 2 秒内未收到匹配的反馈时，结果未知，不要自动重发。如果置零后还要计算手柄末端位姿，请重新建立位姿参考。

**C++：**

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

**Python：**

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

## 编译与运行

先按 [README](../README.md#中文) 配置 SocketCAN。如果示教器接在别的 CAN 接口上，将示例中的 `can0` 换成实际接口名。

### C++

按 README 构建 C++ SDK。任选一个 C++ 示例保存为 `main.cpp`，在同一目录创建以下 `CMakeLists.txt`：

```cmake
cmake_minimum_required(VERSION 3.13)
project(api_demo LANGUAGES CXX)
find_package(uma_sdk CONFIG REQUIRED)
add_executable(api_demo main.cpp)
target_link_libraries(api_demo PRIVATE uma_sdk::uma_sdk)
```

在示例目录中执行（将第一行替换成实际的安装环境脚本路径）：

```bash
source /path/to/UMA_SDK/install/setup.bash
cmake -S . -B build
cmake --build build
./build/api_demo
```

### Python

在已激活的 Python 3.9 或更新版本的虚拟环境中安装 SDK，无需构建 C++ SDK：

```bash
python -m pip install -e /path/to/UMA_SDK/python
```

任选一个 Python 示例保存为 `main.py`，在同一环境中执行：

```bash
python main.py
```
