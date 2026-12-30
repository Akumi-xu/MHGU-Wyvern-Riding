## [当前源码 / Current source · v1.0-Relink](relink/BUILD.md)

`rathian-ride` · [源码 / Code](relink/01_plugins/rathian_ride/src/rathian_ride.c) · [构建说明 / Build guide](relink/BUILD.md)

本次更新仅同步 Relink 正式版源码和构建资料。安装包与 Release 保持原样，下方既有下载对应各自标注的版本。构建所需的游戏资源、工具链和私有输入请在本地准备。

This update adds the current Relink source and build notes only. Existing packages and releases retain their listed versions. Supply the required game assets, toolchain and private inputs locally.

---

# MHGU 多怪物御龙 · Wyvern Riding

## 中文

收刀靠近待骑乘怪物后按 A 上背。左摇杆移动，右摇杆环顾，X/Y 攻击，ZR 冲撞，B 下马。绝技槽满后按 R+X。撞中可骑乘的大怪后可以接力御龙。

[下载 v0.18.17-test35-Recomp](https://github.com/Akumi-xu/MHGU-Wyvern-Riding/releases/download/v0.18.17-test35-Recomp/MHGU_Wyvern_Riding_v0.18.17-test35-Recomp.zip) · [发布说明](https://github.com/Akumi-xu/MHGU-Wyvern-Riding/releases/tag/v0.18.17-test35-Recomp)

本版核对了 60 个基础种及 24 个派生档案，修正其中 39 个基础种的移动入口或步态。低血量时仍用健康时的步态，普通推杆不会开启身体攻击判定。御龙期间坐骑受伤照常扣血，原版 AI 和受击硬直交由插件拦截，下马后 AI 恢复。

### 安装与配置

将 ZIP 解压到 Recomp 的 `mods` 下的独立目录。插件路径示例为 `mods/RathianRide/romfs/nativeNX/plugins/rathian_ride.nro`。升级时替换 NRO，保留已有 INI 和自行准备的音效库。卸载时移除该 MOD 目录。

本包默认使用 GU 自带的命中和撞墙音效。若已在本机准备可选的 `ride_audio.arc`，可放在同一 MOD 目录下的 `romfs/nativeNX/arc/forge/`。命中特效和震动随插件启用。

编辑插件旁的中文注释版 `rathian_ride.ini` 可调整御龙时间、待骑乘时间、冷却、攻击、奔跑和镜头。改完重启 Recomp。启动后可在日志中查找 `rathian-ride`。完整操作和怪物名单见[说明](说明.txt)。

### 兼容性与验证

在 Windows MHGU Recomp 0.18.1、Forge 2.0.0 的离线单人任务中验证。抽测了铠龙、蓝速龙王、大名盾蟹、桃毛兽王、爆锤龙、电龙与巨兽的满血和低血量移动。另验证了公开包使用 GU 音效时的撞墙反弹、撞怪伤害与自动下马。联机和其他平台待测。

### 构建

准备 Python 和 ARM GNU Toolchain。仓库使用 `requirements.txt` 锁定 Python 依赖，已用 xPack arm-none-eabi-gcc 15.2.1 验证。将编译器加入 PATH 或把 `ARM_CC` 指向编译器，安装依赖后运行 `python build.py`。输出为 `build/rathian_ride.nro`。

## English

Sheathe your weapon, approach a mount-ready monster, and press A to ride. Move with the left stick and look around with the right stick. Use X/Y to attack, ZR to charge, and B to dismount. Press R+X when the finisher gauge is full. A successful charge into an eligible monster can set up a mount relay.

[Download v0.18.17-test35-Recomp](https://github.com/Akumi-xu/MHGU-Wyvern-Riding/releases/download/v0.18.17-test35-Recomp/MHGU_Wyvern_Riding_v0.18.17-test35-Recomp.zip) · [Release notes](https://github.com/Akumi-xu/MHGU-Wyvern-Riding/releases/tag/v0.18.17-test35-Recomp)

This build reviews 60 base monsters and 24 variant records and updates the movement entry or gait for 39 base monsters. Low HP uses the same gait as full HP, and ordinary stick movement keeps body attack hitboxes inactive. Mounts still take damage. Stock AI and hit reactions are suppressed while you ride, and AI resumes after dismounting.

### Installation and configuration

Extract the ZIP into its own folder under Recomp’s `mods` directory. The plugin should be at `mods/RathianRide/romfs/nativeNX/plugins/rathian_ride.nro`. To update, replace the NRO and keep your INI and any locally prepared sound bank. To uninstall, remove the mod folder.

The package uses GU’s built-in hit and wall-impact sounds by default. If you already have an optional `ride_audio.arc` prepared locally, place it in `romfs/nativeNX/arc/forge/` under the same mod folder. Hit effects and rumble are provided by the plugin.

Edit the Chinese-commented `rathian_ride.ini` next to the plugin to adjust riding and mount-ready durations, cooldown, attacks, running, and the camera. Restart Recomp after editing. Look for `rathian-ride` in the log to confirm that the plugin loaded. The [included guide](说明.txt) lists the controls and supported monsters.

### Compatibility and verification

Validated in offline single-player hunts on Windows MHGU Recomp 0.18.1 with Forge 2.0.0. Full- and low-HP movement was sampled on Gravios, Velocidrome, Daimyo Hermitaur, Congalala, Uragaan, Astalos, and Gammoth. The public package’s GU sound path was checked during a wall rebound and a monster ram that dealt damage and dismounted the rider. Multiplayer and other platforms remain untested.

### Build

Install Python and the ARM GNU Toolchain. Python dependencies are pinned in `requirements.txt`. The build was validated with xPack arm-none-eabi-gcc 15.2.1. Add the compiler to PATH or set `ARM_CC` to its path, install the pinned dependencies, and run `python build.py`. The output is `build/rathian_ride.nro`.

## 致谢 · Credits

由 Akumi-xu 与 Codex 协作开发。感谢 Recomp 与 Forge 的开发者。Monster Hunter Generations Ultimate 与相关游戏资源属于 CAPCOM。

Developed by Akumi-xu with OpenAI Codex. Thanks to the Recomp and Forge developers. Monster Hunter Generations Ultimate and its game assets belong to CAPCOM.

