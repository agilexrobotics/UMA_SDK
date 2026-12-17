# Changelog

本文件记录 UMA_SDK 的重要变更，格式遵循 [Keep a Changelog 1.1.0](https://keepachangelog.com/zh-CN/1.1.0/)。

## [Unreleased]

### Added

- C++ 和 Python SDK 支持直接获取手柄末端位姿：用编码器和 IMU 计算，无需 ROS 2；支持配置连杆模型与重置软件参考。

### Changed

- 项目更名为 UMA_SDK，更新仓库链接、安装路径和 UMA_Control 集成说明。
- **不兼容变更**：C++ 包名由 `tego_sdk` 改为 `uma_sdk`，头文件目录改为 `include/uma_sdk/`，CMake 导出目标改为 `uma_sdk::uma_sdk`。应用需更新 `find_package()`、头文件引用和链接目标。
- **不兼容变更**：C++ 命名空间由 `tegocore` 改为 `umacore`；`TegoBase`、`TegoState`、`TegoControlCmd` 分别改为 `UmaBase`、`UmaState`、`UmaControlCmd`；`GetTegoState()`、`SetTegoControlCommand()`、`UpdateTegoState()` 分别改为 `GetUmaState()`、`SetUmaControlCommand()`、`UpdateUmaState()`。
- **不兼容变更**：Python 安装包名由 `tego-sdk` 改为 `uma-sdk`，导入模块由 `tego_sdk` 改为 `uma_sdk`。公共类型改为 `UmaBase`、`UmaState`、`UmaControlCmd`；`get_tego_state()`、`set_tego_control_command()`、`update_tego_state()` 分别改为 `get_uma_state()`、`set_uma_control_command()`、`update_uma_state()`。应用需重新安装 SDK，并更新导入和调用。
- README 提供中英文内容，补充 SocketCAN 配置、CMake 链接示例和 C++、Python 接口表；说明本地 CAN 连接状态、设备数据就绪条件，以及 ROS 2 桥接节点所需的运行环境。

### Fixed

- 修复 Python 快速读取示例会触发编码器置零的问题；示例先等待编码器反馈，再输出角度，超过 1 秒未收到数据时抛出超时异常。

## [0.1.0] - 2026-09-04

### Added

- 提供面向六轴示教器 CAN 协议的 C++ SDK 和纯 Python SDK，支持 SocketCAN 通信、后台接收和周期命令发送。
- 提供 CAN 帧编解码与状态聚合，读取编码器、手柄、IMU、按键状态和接收计数。
- 提供编码器复位、手柄电机和指示灯控制命令。
- 提供 CMake 构建与导出目标、Python 安装入口，以及两种语言的快速使用示例。

### Changed

- C++ SDK 与 Python SDK 的版本号统一为 `0.1.0`。

[Unreleased]: https://github.com/agilexrobotics/UMA_SDK/compare/769177e86beb2d52444f5854750344e90b23d84b...HEAD
[0.1.0]: https://github.com/agilexrobotics/UMA_SDK/tree/769177e86beb2d52444f5854750344e90b23d84b
