# 架构概览

完整设计基线见《Jumbotron Browser 项目方案 v2》（`docs/project-plan-v2.md`）；本文是工程侧摘要。

## 分层

```
┌─────────────────────────────────────────────┐
│           GTK4 + libadwaita UI              │  src/ui
├─────────────────────────────────────────────┤
│              Browser Core                   │  src/core（阶段 1 起充实）
├─────────────────────────────────────────────┤
│          Browser Engine Adapter             │  src/engine/browser-engine.hpp
├─────────────────────────────────────────────┤
│   CEF（OSR 首选 / XWayland 窗口兜底）        │  src/engine/cef（ADR-0001 定案后实现）
├─────────────────────────────────────────────┤
│   Wayland / X11 / GPU / 文件系统            │  src/platform
└─────────────────────────────────────────────┘
```

硬约束：

1. `common`、`engine` 不依赖任何 GUI 库；CEF 类型不得泄漏出 `src/engine/`。
2. 引擎事件回调由 UI 侧调度到 GTK 主线程（`ui::UiEngineObserver`）。
3. 不在 GTK 主线程执行磁盘 I/O 或阻塞任务。

## 集成路线（ADR-0001，阶段 0 待定案）

- 路线 A（首选）：CEF OSR + GTK4 帧呈现（GPU 共享纹理优先，CPU 拷贝降级）。
- 路线 B（过渡兜底）：CEF 窗口模式 + XWayland 窗口几何跟随。
- 概念边界：本选型只基于"CEF 传统窗口模式的 GTK3/X11 嵌入方式不可直接套用于 GTK4"；
  不意味着 CEF 不支持 Wayland 或 GTK4 无法与 Chromium 协同。

## 模块现状（阶段 0）

| 模块 | 内容 | 依赖 |
| --- | --- | --- |
| `jumbotron_common` | url-utils（地址栏解析/搜索构造）、logging | 无 |
| `jumbotron_engine` | BrowserEngine 接口、StubEngine | common |
| `jumbotron_ui` | MainWindow（导航区/占位网页区/快捷键）、UiEngineObserver | engine + GTK4 + libadwaita |
| `jumbotron-browser` 可执行 | app/main.cpp 入口 | ui |

## 已知限制（如实呈现）

- 官方 CEF 二进制默认不含 H.264/AAC 专有编解码器；第一版策略见方案 5.6
  （接受限制并文档化 + 提供自行构建指南，专有编解码器分发需授权评估）。
- Stub 引擎仅用于 UI 开发，严禁进入正式发布产物。
