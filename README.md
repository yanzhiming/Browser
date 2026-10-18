# Jumbotron Browser

GNOME 原生极简 Chromium 浏览器（项目代号 **Jumbotron Browser**，方案文档曾用代号 Aurora Browser / WeBrowser）。

完整设计基线：[docs/project-plan-v2.md](docs/project-plan-v2.md)（项目方案 v2，含修订记录）。

- **界面**：GTK4 + libadwaita（原生 GNOME 体验，不用 HTML 模拟 UI）
- **内核**：Chromium（通过 CEF 集成，优先验证 OSR 离屏渲染路线）
- **显示环境**：优先保证原生 Wayland，X11/XWayland 兼容
- **目标架构**：x86_64、AArch64（ARM64）第一优先级；其他架构预留
- **语言/构建**：C++20 / CMake（Ninja 或 Unix Makefiles）

完整设计基线见 `docs/project-plan-v2.md`（项目方案 v2）与 `docs/adr/`（架构决策记录）；工程侧摘要见 `docs/` 其余文档。

## 当前状态：阶段 0 —— 技术可行性验证

本仓库目前是阶段 0 工程骨架：

- [x] CMake 工程与模块划分（common / engine / ui / app）
- [x] Browser Engine Adapter 适配层接口（`src/engine/browser-engine.hpp`）
- [x] Stub 引擎实现（不依赖 CEF，UI 层可先行开发与测试）
- [x] URL 解析与搜索请求构造（纯逻辑，含单元测试）
- [x] CEF 依赖清单（x86_64 / ARM64）与获取脚本（`scripts/fetch-cef.py`）
- [x] ADR-0001：CEF × GTK4 集成路线选型框架
- [ ] GTK4 最小窗口原型（需在装有 GTK4/libadwaita 的桌面环境构建）
- [ ] OSR 路线（A）与 XWayland 窗口路线（B）最小原型验证
- [ ] CEF 依赖获取与沙箱验证

> 注意：本容器环境无 GTK4/显示服务，UI 目标会在 CMake 配置时自动跳过；
> 完整构建需在 Fedora/Ubuntu 等 GNOME 桌面环境执行，见 `docs/build-guide.md`。

## 快速开始（开发者）

```bash
# 仅核心 + 测试（无 GUI 依赖的环境也能构建）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build

# 完整构建（需要 gtk4 / libadwaita 开发包）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target jumbotron-browser
```

获取 CEF 依赖（阶段 0 验证用）：

```bash
python3 scripts/fetch-cef.py --manifest third_party/cef/manifests/linux-x86_64.json --dest third_party/cef/dist
```

## 许可证

待定（候选 GPL-3.0-or-later）。在完成对 CEF/Chromium 及编解码器分发义务的
许可证审查前，本仓库不设置最终许可证条款，见 `docs/adr/` 后续 ADR。

## 数据目录

遵循 XDG Base Directory 规范：`~/.config/jumbotron-browser/`、`~/.local/share/jumbotron-browser/`、`~/.cache/jumbotron-browser/`。
