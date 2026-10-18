# 构建指南

## 依赖

| 依赖 | 最低版本 | 用途 | 缺失时 |
| --- | --- | --- | --- |
| C++ 编译器 | GCC 11+ / Clang 14+ | 全部 | 无法构建 |
| CMake | 3.24 | 构建 | 无法构建 |
| Ninja（可选） | 1.11 | 构建后端 | 回退 Unix Makefiles |
| GTK4 | 4.10 | UI/app | UI 目标自动跳过 |
| libadwaita | 1.4 | UI/app | UI 目标自动跳过 |
| CEF | 见 third_party/cef/manifests | 真实内核 | StubEngine 兜底 |

安装（示例）：

```bash
# Fedora
sudo dnf install gtk4-devel libadwaita-devel clang ninja-build
# Ubuntu / Debian
sudo apt install libgtk-4-dev libadwaita-1-dev clang ninja-build
```

## 构建

```bash
# 推荐：preset
cmake --preset debug          # 或 debug-core（无 GUI 环境）/ release / relwithdebinfo
cmake --build --preset debug
ctest --preset debug

# 等价手写（无 Ninja 的环境自动用 Makefiles）
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug
ctest --test-dir build-debug
```

接入 CEF：

```bash
python3 scripts/fetch-cef.py --manifest third_party/cef/manifests/linux-x86_64.json --dest third_party/cef/dist
cmake --preset debug-cef
```

## 构建选项

| 选项 | 默认 | 说明 |
| --- | --- | --- |
| `JUMBOTRON_ENABLE_TESTS` | ON | 单元测试目标 |
| `JUMBOTRON_ENABLE_UI` | ON | GTK4 UI；依赖缺失自动跳过 |
| `JUMBOTRON_ENABLE_CEF` | OFF | CEF 引擎（需 `JUMBOTRON_CEF_ROOT`） |
| `JUMBOTRON_WARNINGS_AS_ERRORS` | OFF | CI 中建议开启 |
| `JUMBOTRON_ENABLE_NATIVE_OPT` | OFF | `-march=native`，仅限开发者本机，**禁止用于发布产物** |

## 注意事项

- 发布版本必须锁定 CEF 版本与 sha1（`fetch-cef.py` 结束时会打印待回写值）。
- 沙箱与子进程部署的验证属于发布门槛，见 `security.md`。
