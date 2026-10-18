# third_party/cef

CEF（Chromium Embedded Framework）二进制依赖管理目录。

规则（方案 5.4 / 15.2）：

1. **禁止**把 CEF 二进制文件提交到 Git 仓库（`dist/` 已被 .gitignore 排除）。
2. 每个目标架构一份 manifest（`manifests/linux-x86_64.json`、`manifests/linux-aarch64.json`），
   记录平台、渠道、分发类型、版本与校验信息。
3. 二进制文件由 `scripts/fetch-cef.py` 按manifest 下载到 `dist/`，下载后必须校验 sha1。
4. 正式发布版本必须将 manifest 中的 `cef_version` 与 `sha1` 锁定为精确值；
   `latest` 仅允许用于开发验证。
5. `patches/` 只保存确实需要维护的 CEF 补丁；补丁必须附说明与上游 issue 链接。
6. RISC-V 等其他架构当前没有官方 CEF 构建，不得凭空添加 manifest 声称支持。

上游依赖现状（2026-10 核实）：官方构建服务（cef-builds.spotifycdn.com）提供
`linux64` 与 `linuxarm64` 分发包；官方二进制默认不含 H.264/AAC 专有编解码器
（方案 5.6），相关限制见 `docs/architecture.md`。
