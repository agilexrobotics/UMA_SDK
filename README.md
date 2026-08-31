# tego_sdk

`tego_sdk` 是面向六轴示教器手柄协议的底层 SDK，提供：

- C++ SocketCAN 通信和异步收发；
- CAN 帧编解码、状态聚合和控制命令；
- 纯 Python CAN SDK；

## 仓库结构

```text
tego_sdk/
├── c++/        # C++ SDK
├── python/     # Python SDK
└── README.md
```

## 环境要求

- Linux + SocketCAN；使用 USB-CAN 时需要 `gs_usb` 内核模块
- Python >= 3.9（Python SDK）
- Python SDK 依赖 `python-can >= 4.0`

## 构建 C++ SDK

C++ package 不是独立的纯 CMake 工程，构建前请 source ROS 环境：

```bash
source /opt/ros/humble/setup.bash
cd /path/to/tego_sdk
colcon build --base-paths c++ --symlink-install
source install/setup.bash
```

在集成工作区中，推荐从工作区根目录统一构建：

```bash
cd /path/to/workspace
source /opt/ros/humble/setup.bash
colcon build \
  --base-paths src/tego_control src/tego_sdk \
  --symlink-install
source install/setup.bash
```

C++ 头文件安装在 `include/tego_sdk/`，CMake target 导出为 `tego_sdk::tego_sdk`。

## C++ 快速使用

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

主要接口：

| 接口 | 说明 |
| --- | --- |
| `Connect(dev_name, baud_rate)` | 打开 SocketCAN 接口并启动异步接收线程；`baud_rate` 当前不负责配置系统 bitrate |
| `Disconnect()` | 停止命令线程并关闭接口 |
| `IsConnected()` | 返回当前 CAN 连接状态 |
| `GetTegoState()` | 返回最近聚合的编码器、手柄、IMU、按键状态 |
| `SetResetCommand()` | 请求编码器复位/校准 |
| `SetHandleMotorCommand()` | 请求手柄电机控制 |
| `SetHandleLightCommand()` | 请求指示灯控制 |
| `SetEncoder*Command()` | 请求编码器配置命令 |

主要数据类型位于 `c++/include/tego_sdk/types.hpp`：`TegoState`、`MtStatusMessage`、`MtSensorState` 和各类控制命令类型。

## Python SDK

Python SDK 不依赖 ROS 2，不包含 teleop、MoveIt、上位机或特定机械臂适配逻辑。

安装和测试：

```bash
cd python
python3 -m pip install -e '.[dev]'
python3 -m pytest -q
```

使用示例：

```python
from tego_sdk import MtResetCmd, ResetMode, TegoBase

with TegoBase.open("can0") as device:
    device.set_reset_command(MtResetCmd(ResetMode.ZERO))
    state = device.get_tego_state()
    print(state.mt_sensor_states[0].angle_deg)
```

## 与 ROS 2 的关系

`tego_sdk` 本身不提供 ROS node。集成 `tego_ros` package 负责：

1. 使用 C++ SDK 读取手柄状态；
2. 发布 ROS 2 topic 和 service；
3. 接收控制命令并转发到底层设备。
