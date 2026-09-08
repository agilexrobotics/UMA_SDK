# tego_sdk

[English](#english) | [中文](#中文)

`tego_sdk` implements the six-axis teaching-handle CAN protocol with a C++
SocketCAN SDK and a pure Python SDK. ROS 2 integration and arm teleoperation
are provided by
[`tego_control`](https://github.com/agilexrobotics/tego_control).

<a id="english"></a>
## English

<details>
<summary><strong>Requirements and SocketCAN</strong></summary>

```text
tego_sdk/
├── c++/
│   ├── include/tego_sdk/  # Public C++ headers
│   └── src/              # SocketCAN I/O and protocol implementation
└── python/
    ├── tego_sdk.py       # Public Python imports
    ├── core/             # Connection and command loop
    ├── model/            # State and command types
    └── protocol/         # CAN frame encoding / decoding
```

- Linux with SocketCAN; USB-CAN adapters commonly use the `gs_usb` module
- C++11 compiler, CMake and colcon for the C++ SDK
- Python 3.9 or newer and `python-can >= 4.0` for the Python SDK

Configure the system bitrate before connecting:

```bash
sudo ip link set can0 down
sudo ip link set can0 type can bitrate 1000000
sudo ip link set can0 up
ip -details link show can0
```

Replace `can0` with the interface connected to the handle. Stop any process
using it before changing its bitrate. The `baud_rate` argument to C++
`Connect()` does not configure the system bitrate.

For multiple USB-CAN adapters, use the discovery and naming scripts in
[`tego_control`](https://github.com/agilexrobotics/tego_control). Do not run an
SDK command example and a ROS bridge against the same handle simultaneously.

</details>

<details>
<summary><strong>C++ SDK</strong></summary>

```bash
cd /path/to/tego_sdk
colcon build --base-paths c++ --symlink-install
source install/setup.bash
```

The C++ SDK is a plain CMake package. With `tego_control`, place both
repositories under the workspace's `src/`, install its ROS dependencies, and
build them together:

```bash
cd /path/to/workspace
source /opt/ros/humble/setup.bash
colcon build \
  --base-paths src/tego_control src/tego_sdk \
  --symlink-install \
  --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3 -DBUILD_TESTING=OFF
source install/setup.bash
```

Headers are installed under `include/tego_sdk/`; link the exported target in
your application's `CMakeLists.txt`:

```cmake
find_package(tego_sdk CONFIG REQUIRED)
add_executable(read_handle main.cpp)
target_link_libraries(read_handle PRIVATE tego_sdk::tego_sdk)
```

Minimal `main.cpp`:

```cpp
#include <tego_sdk/base.hpp>

int main() {
    tegocore::TegoBase device;
    device.Connect("can0");
    if (!device.IsConnected()) {
        return 1;
    }
    const auto state = device.GetTegoState();
    (void)state;
    device.Disconnect();
    return 0;
}
```

`IsConnected()` reports the local CAN connection, not device readiness.
`GetTegoState()` returns the latest snapshot; immediately after connecting,
fields may still hold their initial values. Poll the relevant receive counters
(such as `mt_sensor_get`) before using a sensor reading.

</details>

<details>
<summary><strong>Python SDK</strong></summary>

Install in an activated Conda environment or venv. This is a pure Python
implementation and does not require compiling the C++ SDK.

```bash
cd /path/to/tego_sdk/python
python -m pip install -e .
python -c "import can, tego_sdk; print('Python SDK OK')"
```

```python
import time
from tego_sdk import TegoBase

with TegoBase.open("can0") as device:
    deadline = time.monotonic() + 1.0
    while time.monotonic() < deadline:
        state = device.get_tego_state()
        if state.mt_sensor_get[0] > 0:
            print(state.mt_sensor_states[0].angle_deg)
            break
        time.sleep(0.01)
    else:
        raise TimeoutError("No encoder 0 data received within 1 s")
```

</details>

<details>
<summary><strong>API reference</strong></summary>

| C++ | Python | Purpose |
| --- | --- | --- |
| `Connect()` / `Disconnect()` | `connect()` / `disconnect()` | Open / close CAN and background threads |
| `IsConnected()` | `is_connected()` | Local connection state |
| `GetTegoState()` | `get_tego_state()` | Aggregated encoder, handle, IMU and button state |
| `SetResetCommand()` | `set_reset_command()` | Encoder reset / calibration request |
| `SetHandleMotorCommand()` | `set_handle_motor_command()` | Handle motor command |
| `SetHandleLightCommand()` | `set_handle_light_command()` | Indicator light command |
| `SetChangeEncoderIdCommand()` | `set_change_encoder_id_command()` | Change encoder ID |
| `SetEncoder*Command()` | `set_encoder_*_command()` | Encoder bitrate, mode, return period and zero |

Types and command fields are defined in
[`types.hpp`](c++/include/tego_sdk/types.hpp),
[`model/state.py`](python/model/state.py) and
[`model/commands.py`](python/model/commands.py). Match command values to the
connected hardware; inspect feedback to confirm completion.

For an intentional zero reset, use `MtResetCmd` with `ResetMode.ZERO` in
Python. The read example above sends no reset command. Install `'.[dev]'`
instead of `.` when you also need the optional pytest dependency.

</details>

<details>
<summary><strong>ROS 2 integration</strong></summary>

This repository does not provide a ROS node. The `tego_ros` package in
`tego_control` reads the SDK, publishes ROS 2 topics and services, and forwards
teleoperation commands. Applications that only use ROS interfaces do not need
to call this SDK directly. Choose `backend:=cpp` or `backend:=python` in its
demo launches. The Python bridge needs this Python SDK installed in the same
environment as the bridge; the C++ bridge links the C++ library.

</details>

<a id="中文"></a>
## 中文

<details>
<summary><strong>环境与 SocketCAN</strong></summary>

```text
tego_sdk/
├── c++/
│   ├── include/tego_sdk/  # C++ 公共头文件
│   └── src/              # SocketCAN 收发与协议实现
└── python/
    ├── tego_sdk.py       # Python 公共导入入口
    ├── core/             # 连接与命令循环
    ├── model/            # 状态与命令类型
    └── protocol/         # CAN 帧编解码
```

- Linux + SocketCAN；USB-CAN 通常使用 `gs_usb` 内核模块
- C++11 编译器、CMake 和 colcon，用于 C++ SDK
- Python >= 3.9 和 `python-can >= 4.0`，用于 Python SDK

连接前先配置系统 bitrate：

```bash
sudo ip link set can0 down
sudo ip link set can0 type can bitrate 1000000
sudo ip link set can0 up
ip -details link show can0
```

将 `can0` 替换为示教器所在接口，修改 bitrate 前先停止使用该接口的程序。
C++ `Connect()` 的 `baud_rate` 参数不会替代系统的 SocketCAN bitrate 配置。

多 USB-CAN 设备可使用
[`tego_control`](https://github.com/agilexrobotics/tego_control) 的查找和命名脚本。
不要对同一示教器同时运行 SDK 控制示例和 ROS bridge。

</details>

<details>
<summary><strong>C++ SDK</strong></summary>

```bash
cd /path/to/tego_sdk
colcon build --base-paths c++ --symlink-install
source install/setup.bash
```

C++ SDK 是普通 CMake package。集成 `tego_control` 时，将两个仓库放在工作空间
的 `src/` 下，按其 README 安装 ROS 依赖，再统一构建：

```bash
cd /path/to/workspace
source /opt/ros/humble/setup.bash
colcon build \
  --base-paths src/tego_control src/tego_sdk \
  --symlink-install \
  --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3 -DBUILD_TESTING=OFF
source install/setup.bash
```

头文件安装到 `include/tego_sdk/`。应用的 `CMakeLists.txt` 链接导出的 target：

```cmake
find_package(tego_sdk CONFIG REQUIRED)
add_executable(read_handle main.cpp)
target_link_libraries(read_handle PRIVATE tego_sdk::tego_sdk)
```

最小 `main.cpp`：

```cpp
#include <tego_sdk/base.hpp>

int main() {
    tegocore::TegoBase device;
    device.Connect("can0");
    if (!device.IsConnected()) {
        return 1;
    }
    const tegocore::TegoState state = device.GetTegoState();
    (void)state;
    device.Disconnect();
    return 0;
}
```

`IsConnected()` 表示本地 CAN 已连接，不代表设备数据就绪。`GetTegoState()` 返回
最近的状态快照，刚连接时字段可能仍为初始值。使用传感器读数前，检查对应的
接收计数，例如 `mt_sensor_get`。

</details>

<details>
<summary><strong>Python SDK</strong></summary>

在已激活的 Conda 环境或 venv 中安装。这是纯 Python 实现，无需先编译 C++ SDK。

```bash
cd /path/to/tego_sdk/python
python -m pip install -e .
python -c "import can, tego_sdk; print('Python SDK OK')"
```

```python
import time
from tego_sdk import TegoBase

with TegoBase.open("can0") as device:
    deadline = time.monotonic() + 1.0
    while time.monotonic() < deadline:
        state = device.get_tego_state()
        if state.mt_sensor_get[0] > 0:
            print(state.mt_sensor_states[0].angle_deg)
            break
        time.sleep(0.01)
    else:
        raise TimeoutError("No encoder 0 data received within 1 s")
```

</details>

<details>
<summary><strong>主要接口</strong></summary>

| C++ | Python | 用途 |
| --- | --- | --- |
| `Connect()` / `Disconnect()` | `connect()` / `disconnect()` | 打开/关闭 CAN 和后台线程 |
| `IsConnected()` | `is_connected()` | 本地连接状态 |
| `GetTegoState()` | `get_tego_state()` | 聚合编码器、手柄、IMU 和按键状态 |
| `SetResetCommand()` | `set_reset_command()` | 请求编码器复位/校准 |
| `SetHandleMotorCommand()` | `set_handle_motor_command()` | 手柄电机控制 |
| `SetHandleLightCommand()` | `set_handle_light_command()` | 指示灯控制 |
| `SetChangeEncoderIdCommand()` | `set_change_encoder_id_command()` | 修改编码器 ID |
| `SetEncoder*Command()` | `set_encoder_*_command()` | 编码器 bitrate、模式、回传周期和零位 |

类型和命令字段见 [`types.hpp`](c++/include/tego_sdk/types.hpp)、
[`model/state.py`](python/model/state.py) 和
[`model/commands.py`](python/model/commands.py)。命令值按硬件配置填写，下发后通过
反馈确认是否完成。

需要置零时，Python 使用 `MtResetCmd` 配合 `ResetMode.ZERO`。上面的读取示例不
发送复位命令。开发时将安装命令中的 `.` 改为 `'.[dev]'`，可额外安装 pytest。

</details>

<details>
<summary><strong>与 ROS 2 的关系</strong></summary>

本仓库不提供 ROS node。`tego_control` 中的 `tego_ros` package 负责读取 SDK、发布
ROS 2 topic/service，并转发遥操命令。应用只使用 ROS 接口时，不需要直接调用这里的
SDK API。Demo launch 用 `backend:=cpp` 或 `backend:=python` 选择 bridge；
Python bridge 的 SDK 应安装在运行 bridge 的同一环境中，C++ bridge 则链接 C++ 库。

</details>
