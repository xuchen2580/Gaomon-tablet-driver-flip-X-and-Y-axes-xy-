# 项目简介 / Project Introduction

## 中文简介

Gaomon Axis Invert 是一个社区维护、非官方的 Windows 开源增强补丁，为
GaomonTablet 数位板驱动补充独立的 X 轴和 Y 轴反转功能。补丁不会全局反转
物理鼠标，而是直接修改 Gaomon 当前数位板设备的 ScreenMapArea 映射区间。
该映射由 TabletDriver 在 Windows Ink、Wintab、鼠标模式和各个软件之前执行，
所以驱动窗口最小化、绘画软件切到后台时仍然有效。两个开关直接显示在
Gaomon 原有的“数位笔 > 高级设置”界面。项目不包含 Gaomon 官方安装程序、
EXE 或专有 DLL，使用前需要先安装官方驱动，并提供安装、卸载和原厂文件恢复。

**AI 说明：** 本项目在代码分析、功能实现、测试辅助、文档编写和打包过程中
使用了 OpenAI Codex（AI）辅助。AI 辅助输出经过运行测试和人工整理，但项目
并非 Gaomon 官方产品，也未经过独立安全审计；使用者应自行审查源码并评估风险。

## English Introduction

Gaomon Axis Invert is a community-maintained, unofficial open-source
enhancement for the Windows GaomonTablet driver. It provides independent X-axis
and Y-axis inversion without globally modifying the physical mouse. It changes
the current device's ScreenMapArea mapping fields inside Gaomon TabletDriver,
before Windows Ink, Wintab, mouse mode, and applications receive the
coordinates. The correction therefore remains active when the driver window is
minimized. Both controls appear directly inside Gaomon's existing
**Pen Settings > Advanced Settings** dialog. The project does not include or
redistribute Gaomon's proprietary installer, EXEs, or DLLs. An official Gaomon
driver installation is required, and install, uninstall, and original-file
restoration scripts are included.

**AI disclosure:** OpenAI Codex (AI) was used to assist with code analysis,
implementation, testing support, documentation, and packaging. AI-assisted
output was exercised and manually organized by the project authors. This is not
an official Gaomon product and has not undergone an independent security audit.
Users should review the source and evaluate the risks before use.

## 建议的 GitHub 简介 / Suggested GitHub Description

**中文：**

> 非官方 Gaomon 数位板 X/Y 轴反转开源增强，直接使用 Gaomon 自己的工作区域设备映射，开关集成在驱动高级设置中。本项目使用 AI 辅助开发。

**English:**

> Unofficial open-source X/Y axis inversion for the Gaomon Windows tablet driver, implemented through Gaomon's own device-mapping layer with switches integrated into Advanced Settings. Developed with AI assistance.

## 简短标签 / Suggested Topics

`gaomon` `graphics-tablet` `tablet-driver` `wintab` `windows-ink` `axis-invert` `open-source` `ai-assisted`
