# 单元测试（方案 11.1：优先覆盖不依赖图形界面的纯逻辑模块）
# 阶段 0 使用轻量断言框架（无外部依赖）；引入 GoogleTest 的决策见 docs/build-guide.md

add_executable(test-url-utils unit/test-url-utils.cpp)
target_link_libraries(test-url-utils PRIVATE jumbotron_common jumbotron-browser_warnings)
add_test(NAME url-utils COMMAND test-url-utils)

# 后续补充（阶段 1+）：
# - test-navigation-controller
# - test-tab-manager（标签页状态机，纯逻辑部分）
# - test-input-bridge（OSR 路线的事件坐标/修饰键换算）
