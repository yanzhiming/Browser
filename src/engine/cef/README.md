# src/engine/cef/

CEF 引擎实现预留目录（`cef-engine.cpp` / `cef-client.cpp` / `cef-runtime.cpp`）。

在 ADR-0001 完成集成路线选型并产出可用的 CEF 依赖之前，本目录不放置实现代码。
实现落地时必须遵守：

- CEF 类型不外泄出 `src/engine/`（适配层约束，方案 2.2）。
- 子进程辅助程序的启动方式严格遵循所选 CEF 版本官方接口（方案 7.1）。
- 默认不关闭 Chromium 沙箱；若某集成方式要求关闭沙箱才能工作，视为该功能未完成（方案 7.2）。

获取 CEF 依赖：`python3 scripts/fetch-cef.py --help`。
