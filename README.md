# MHGU 多怪物御龙

在 MHGU 中按 A 上背，使用摇杆移动，X／Y 攻击，ZR 冲撞，B 下马。撞向另一只可骑乘的大怪后可以接力御龙。本版将操作提示缩至 82%，放在骑乘槽与狩技栏之间。

[下载 v0.15.0-test15-Recomp](https://github.com/Akumi-xu/MHGU-Wyvern-Riding/releases/download/v0.15.0-test15-Recomp/MHGU_Wyvern_Riding_v0.15.0-test15-Recomp.zip) · [发布页](https://github.com/Akumi-xu/MHGU-Wyvern-Riding/releases/tag/v0.15.0-test15-Recomp)

## 安装与配置

在 Windows MHGU Recomp 0.18.1（Forge 2.0.0）的离线单人任务中验证。联机及其他平台尚未验证。

将 ZIP 解压到 Recomp 的 mods 下独立目录。升级可用新版 NRO 替换旧文件并保留已有 INI。卸载时移除该 MOD 目录。[中文 INI](rathian_ride.ini) 支持调整待骑乘时间、攻击、操控和镜头，修改后重启 Recomp。完整操作与怪物名单见[说明](说明.txt)。加载情况可在日志中查找 rathian-ride。

## 构建

准备 Python、requirements.txt 指定的 pyelftools，以及 ARM GNU Toolchain。已使用 xPack arm-none-eabi-gcc 15.2.1 验证。将编译器加入 PATH，或设置 ARM_CC 指向编译器，执行 python build.py。输出为 build/rathian_ride.nro。

插件复用 Recomp Forge API 与 MHGU 的原生动作、图层和音效。由 Akumi-xu 与 Codex 协作开发。
