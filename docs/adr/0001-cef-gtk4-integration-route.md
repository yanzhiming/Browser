# ADR-0001：CEF × GTK4 集成路线选型

- 状态：Proposed（阶段 0 原型验证完成后定案为 Accepted）
- 日期：2026-10-18
- 关联：Jumbotron Browser 项目方案 v2 §2.1、§2.3、§13 阶段 0

## 背景与已确认决策

项目采用 GTK4 + libadwaita 界面、Chromium 内核（CEF 集成）、优先验证 CEF OSR、
优先保证原生 Wayland。

事实边界（务必精确）：CEF 传统 Linux 窗口模式基于 GTK3/X11 的窗口嵌入方式，
不能直接套用到 GTK4，也不能假定 CEF 可作为普通控件放入 GTK4 原生 Wayland 窗口
（GTK4 已移除 GtkSocket/Plug 类嵌入机制）。但这**不**意味着 CEF 完全不支持
Wayland 或 GTK4 完全不能与 Chromium 协同工作；CEF 的窗口集成方式与 Chromium 的
Ozone/Wayland 后端均在持续演进，其他可行性保持开放评估。

## 候选路线

### 路线 A：OSR + GTK4 合成（首选）

CEF 离屏渲染，帧经 GPU 共享纹理/DMA-BUF（首选）或 CPU 拷贝（降级）呈现到
GtkGLArea；键盘/鼠标/滚轮/IME 由应用层桥接。

- 优点：原生 Wayland 可用；UI 自由度最高；无 XWayland 依赖。
- 代价：事件桥接与 IME 工作量大；帧传递路径需优化与测量。

### 路线 B：CEF 窗口模式 + XWayland 窗口跟随（过渡兜底）

CEF 创建 X11 窗口，XReparentWindow 放入 GTK4 窗口层级并同步几何。

- 优点：实现快，事件/IME 由 X11/CEF 处理；无应用层拷贝开销。
- 代价：依赖 XWayland，几何同步易闪烁错位；长期是过渡形态。

## 决策规则（阶段 0 执行）

1. 路线 A 的 GPU 共享纹理路径可用 → 选 A。
2. 仅 CPU 路径可用且性能可接受（按方案 8.3 基准量化）→ 选 A，GPU 路径列为优化项。
3. 路线 A 存在无法接受的缺陷 → 临时用 B，并把迁移到 A 列入长期路线图，不得无限期停留。

## 验证清单（两路线 × Wayland/X11 会话）

网页加载、键盘、鼠标、滚轮、IME 中文输入、HiDPI 缩放、GPU 加速状态、resize、
焦点管理、崩溃与退出清理、多进程退出、沙箱可用性。

## 后果

- 选 A：`src/engine/compositor/` 落地（帧呈现 + 输入桥接）；基准测试增加
  "帧呈现开销"专项；安全文档纳入帧数据通道约束（方案 7.2-11）。
- 临时 B：compositor 由窗口几何同步模块替代；迁移任务入路线图。
- 两路线均不可行：重新评估替代嵌入方案（如自维护 Chromium/Ozone-Wayland 接入），
  不为坚持技术名称牺牲产品质量。
