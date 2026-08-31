# tego_sdk Python

`tego_sdk` 是 Tego 控制器的纯 Python CAN SDK。它只负责 SocketCAN 通信、CAN 协议编解码和设备状态聚合，不依赖 ROS 2，也不包含机械臂适配、teleop、MoveIt 或上位机逻辑。

## 目录结构

Python 源码采用扁平布局，`core/`、`model/` 和 `protocol/` 直接位于当前目录下，不再套一层同名的 `tego_sdk/` 文件夹：

```text
python/
├── tego_sdk.py  # 公共入口：from tego_sdk import ...
├── core/        # CAN 客户端
├── model/       # 状态和控制命令模型
├── protocol/    # CAN ID、编解码和解析
└── version.py
```

## 安装

```bash
cd src/tego_sdk/python
python3 -m pip install -e '.[dev]'
```

## 使用

```python
from tego_sdk import MtResetCmd, ResetMode, TegoBase

with TegoBase.open("can0") as tego:
    tego.set_reset_command(MtResetCmd(ResetMode.ZERO))
    state = tego.get_tego_state()
    print(state.mt_sensor_states[0].angle_deg)
```

底层模块也可以直接使用，例如 `from core import TegoBase`、`from model import TegoState` 和 `from protocol import StatusMessage`。`tego_sdk.py` 作为扁平布局下的公共聚合入口，不是一个同名 package 目录。

Python SDK 当前只提供 `Tego*` 公共命名，不保留迁移前的旧命名。

## 测试

```bash
cd src/tego_sdk/python
python3 -m pytest -q
```

测试仅覆盖 Python 协议、模型和传输边界，不替代 SocketCAN 硬件 smoke test。
