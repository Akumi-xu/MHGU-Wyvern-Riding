# rathian-ride 1.0 · Relink

[逻辑入口 / Gameplay source](01_plugins/rathian_ride/src/rathian_ride.c) · [运行入口 / Runtime adapter](01_plugins/_shared/runtime_batch/runtime.c) · [双端构建 / Windows and Android build](RUNTIME.md)

准备带 `arm-none-eabi-gcc` 的 ARM 工具链、pyelftools 和工作区的 `06_tools/check_relocations.py`。该外部检查器改编自 Forge PR #7，请自行提供。把默认 `rathian_ride.ini` 放在本机资源树 `nativeNX/plugins/`。桥接生成的清单版本为 1.0。内部 ARM 标识仅用于历史兼容。

Provide arm-none-eabi-gcc, pyelftools and the workspace relocation checker `06_tools/check_relocations.py` adapted from Forge PR #7. Place the supplied `rathian_ride.ini` in the local resource tree under `nativeNX/plugins/`. The Runtime manifest identifies version 1.0. The embedded ARM identifier is retained for compatibility.

本目录对应当前交付的运行模块。使用随附构建脚本前先准备 [外部依赖及专用暂存目录](RUNTIME.md)。本次仅同步源码，未发布安装包，也未重新验证游戏内行为。

This directory tracks the shipped runtime module. Prepare the [required inputs and isolated build directory](RUNTIME.md) before building. This source update publishes no package and adds no new in-game verification.
