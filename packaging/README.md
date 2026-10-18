# packaging/

发行包配置目录（阶段 4 落地）：

- `flatpak/` —— Flatpak 清单；验收须包含 Chromium 自身沙箱可用性验证结论。
- `rpm/`、`deb/` —— 原生包；尽量链接系统 GTK4/libadwaita，CEF 二进制按依赖策略管理。
- `appimage/` —— 后续评估。

注意：不能只打包主可执行文件；CEF 资源文件、子进程辅助程序与主程序版本一致性
必须校验（方案 13 阶段 4 验收标准）。
