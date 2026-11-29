# Gaomon 数位板 X/Y 轴反转增强

这是一个面向 Windows 版 GaomonTablet 驱动的**第三方、非官方、开源增强补丁**。

它会在 Gaomon 原有的“数位笔 > 高级设置”弹窗顶部加入两个开关：

- `反转 X`
- `反转 Y`

反转使用 Gaomon 自己的工作区域映射字段执行，不再拦截软件、鼠标事件或
TabletDriver 用户态函数。因此它和驱动自带旋转属于同一层，驱动窗口最小化、
切换到其他软件或应用在后台运行时仍然有效。

> 本项目不是高漫/Gaomon 官方插件。
> 压缩包不包含 Gaomon 官方安装程序、EXE 或 DLL，使用前需要先安装官方驱动。

![高级设置中的 X/Y 反转开关](docs/images/advanced-settings.jpg)

## 项目简介 / Project Overview

### 中文

**Gaomon Axis Invert** 为 Gaomon Windows 数位板驱动补充独立的 X/Y 轴反转。
它直接修改 Gaomon 当前设备的 `ScreenMapAreaLeft`、`ScreenMapAreaTop`、
`ScreenMapAreaRight` 和 `ScreenMapAreaBottom` 映射字段，因此 Windows Ink、
Wintab、鼠标模式以及其他软件都会收到同一个已经修正的设备坐标。

项目没有独立的桌面图标、托盘图标或后台控制窗口，也不会替换 Wintab，不会
向其他程序注入 DLL。两个开关直接显示在 Gaomon 原有高级设置中。

**AI 参与说明：** 本项目的代码分析、实现、测试、文档和发布打包使用了
OpenAI Codex（AI）辅助完成。AI 辅助内容经过实际运行测试和人工整理，但
项目不是 Gaomon 官方产品，也未经过独立安全审计。请自行阅读源码、备份数据
并评估风险。

### English

**Gaomon Axis Invert** adds independent X- and Y-axis inversion to the Windows
Gaomon tablet driver. It changes Gaomon's own device `ScreenMapAreaLeft`,
`ScreenMapAreaTop`, `ScreenMapAreaRight`, and `ScreenMapAreaBottom` mapping
fields. Windows Ink, Wintab, mouse mode, and other applications therefore all
receive the same corrected device coordinates.

There is no separate desktop icon, tray icon, or background control window.
The project does not replace Wintab or inject DLLs into other applications.
Both switches appear inside Gaomon's existing Advanced Settings dialog.

**AI disclosure:** OpenAI Codex (AI) was used for code analysis, implementation,
testing, documentation, and packaging. AI-assisted output was run-tested and
manually organized, but this is not an official Gaomon product and has not
undergone an independent security audit. Users should review the source,
maintain backups, and evaluate the risks before use.

## 1. 功能特点

- `X`、`Y` 可以独立反转，也可以同时反转。
- 开关直接显示在 Gaomon 自己的“高级设置”中。
- 不修改物理鼠标。
- 不替换 Wintab、Windows Ink 或绘画软件组件。
- 不向其他应用注入 DLL。
- 没有额外桌面图标、托盘图标或控制窗口。
- Gaomon 驱动最小化或隐藏后仍然有效。
- 不依赖前台软件属于哪个进程。
- 与官方 `0°/90°/180°/270°` 旋转使用同一设备映射层，并保留已有旋转角度。
- 提供安装、卸载和原文件恢复。

## 2. 使用前确认

请确认：

1. 使用 Windows 10 或 Windows 11 64 位系统。
2. 已安装 GaomonTablet 官方驱动。
3. 驱动主版本为 `16.x`。已在 `16.0.0.218`、M5 V2 上测试。
4. 当前账户可以批准“以管理员身份运行”的 UAC 提示。

默认驱动目录：

```text
%APPDATA%\GaomonTablet
```

通常等价于：

```text
C:\Users\你的用户名\AppData\Roaming\GaomonTablet
```

## 3. 安装

1. 保存绘画软件中的作品并关闭绘画软件。
2. 将 ZIP 压缩包完整解压到一个普通文件夹。
3. 不要直接在 ZIP 预览窗口中运行。
4. 双击 `安装.cmd`。
5. Windows 弹出 UAC 提示时点击“是”。
6. 等待提示“安装完成”。
7. 安装程序会重新启动 Gaomon 驱动。

安装只替换驱动目录中的 `DuiLib.dll`，原来的官方文件会保存为
`DuiLib_original.dll`。同时会在驱动目录放置映射更新脚本
`AxisApply.ps1`。

如果从旧版应用钩子方案升级，安装程序还会：

- 恢复原版 `Inject.dll`。
- 恢复原版 32/64 位 Wintab。
- 停止并移除旧版后台代理和计划任务。
- 禁用旧版残留钩子，避免重复反转。

## 4. 打开反转开关

1. 按 `Ctrl + Alt + H` 打开 Gaomon 驱动。
2. 点击左侧“数位笔”图标。
3. 点击右下方“高级设置”。
4. 在弹窗顶部找到 `反转 X` 和 `反转 Y`。
5. 点击文字或开关即可切换。

选择建议：

- 上下方向反了：开启 `反转 Y`。
- 左右方向反了：开启 `反转 X`。
- 两个方向都反了：两个都开启。
- 方向正常：两个都关闭。

切换时 TabletDriver 会在后台自动重启一次，通常不到两秒；Gaomon 主窗口不会
退出。重启完成后设置立即生效。

## 5. 为什么后台仍然有效

旧版方案拦截应用层的 Windows Pointer、Wintab 或鼠标事件。不同软件可能使用
不同接口，驱动窗口切到后台后也可能切换到另一条路径，因此旧方案不可靠。

新版直接交换 Gaomon 设备映射区间：

```text
X 正常：Left 0.0  -> Right 1.0
X 反转：Left 1.0  -> Right 0.0

Y 正常：Top 0.0   -> Bottom 1.0
Y 反转：Top 1.0   -> Bottom 0.0
```

这些字段由 Gaomon TabletDriver 在设备坐标输出前应用，所以与驱动自带旋转
属于同一层，不受窗口前台/后台状态影响。

## 6. 卸载

1. 保存作品并关闭绘画软件。
2. 双击 `卸载.cmd`。
3. 在 UAC 提示中点击“是”。
4. 等待提示卸载完成。

卸载程序会：

- 将 X/Y 映射恢复为正常方向。
- 恢复原版 `DuiLib.dll`。
- 恢复由旧版本替换过的 `Inject.dll` 和 Wintab 文件。
- 停止并删除旧版后台任务。
- 删除本项目添加的映射更新脚本和旧版代理文件。

卸载不会删除 Gaomon 官方驱动。

## 7. 自定义驱动位置

如果驱动不在默认目录，在解压目录打开 PowerShell 并运行：

```powershell
.\install.ps1 -DriverPath "D:\你实际安装驱动的目录"
```

卸载：

```powershell
.\uninstall.ps1 -DriverPath "D:\你实际安装驱动的目录"
```

## 8. 常见问题

### 高级设置里没有 X/Y 开关

- 确认使用完整解压后的 `bin` 目录。
- 重新运行 `安装.cmd`。
- Gaomon 官方驱动升级后可能覆盖 `DuiLib.dll`，重新安装本增强即可。

### 点击开关后短暂断笔

这是正常现象。设备映射需要 TabletDriver 重新读取，后台会自动恢复。

### 设置后方向没有变化

- 确认只开启实际异常的方向。
- 在任务管理器中确认 `TabletDriver.exe` 正在运行。
- 关闭 Gaomon 驱动并重新打开，再到高级设置确认开关状态。
- 如果官方驱动改过配置格式，请提交驱动版本和 `EKeySetting.dt` 的结构信息。

### 物理鼠标会被反转吗

不会。项目只修改 Gaomon 当前数位板设备的映射区间。

### 杀毒软件提示未签名 DLL

`DuiLib.dll` 是自行编译的未签名代理。请只从可信发布页下载，并核对
`SHA256SUMS.txt`。不要运行来源不明的二次打包版本。

### Gaomon 驱动升级后失效

官方升级可能覆盖代理 DLL。重新运行 `install.ps1` 即可。

## 9. 源码结构

```text
GaomonAxisInvert-v0.4.0/
├─ bin/
│  └─ duilib_y_x86.dll      高级设置界面代理
├─ src/
│  ├─ common/               公共头文件
│  ├─ tools/                DuiLib 导出表生成工具
│  └─ ui/                   高级设置开关绘制与事件处理
├─ docs/images/             使用截图
├─ AxisApply.ps1            官方设备映射更新脚本
├─ install.ps1
├─ uninstall.ps1
├─ 安装.cmd
├─ 卸载.cmd
├─ SECURITY.md
├─ ARCHITECTURE.md
└─ LICENSE
```

## 10. 从源码构建

需要 Python 3.10+、`pefile` 和 `ziglang`：

```powershell
python -m pip install pefile ziglang
.\scripts\build.ps1
```

自定义驱动位置：

```powershell
.\scripts\build.ps1 -GaomonTabletPath "D:\GaomonTablet\GaomonTablet.exe"
```

## 11. 已知限制

- 这是对 Gaomon 16.x 用户配置字段的兼容实现。
- 官方驱动大幅修改 `EKeySetting.dt` 结构后，映射脚本可能需要更新。
- 项目不包含 Gaomon 官方文件，也不分发修改过的官方 EXE。
- 如果 Gaomon 官方程序在运行中重新保存整份设备配置，重新打开高级设置会让
  映射脚本再次同步开关状态。

## 12. 许可证

本项目使用 MIT License，详见 [LICENSE](LICENSE)。

Gaomon、高漫及相关商标归各自权利人所有。本项目与 Gaomon 官方无隶属关系。
