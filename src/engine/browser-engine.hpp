#pragma once

// Browser Engine Adapter（方案 2.2）
//
// 业务层（core/ui）只允许依赖本接口，不允许让 CEF 类型扩散到适配层之外。
// 接口形状由 ADR-0001 选定的集成路线驱动；当前为阶段 0 最小集合，
// OSR 帧呈现（compositor）与输入桥接接口将在路线 A 落地时扩展，
// 不在本头文件中预先设计未验证的 API。

#include <cstdint>
#include <string>

namespace jumbotron::engine {

// 引擎事件回调：由引擎实现线程安全地调用 UI 层。
// 约定：UI 层收到回调后自行调度到 GTK 主线程（GLib idle/main context），
// 引擎侧不持有 GTK 类型。
class EngineObserver {
public:
    virtual ~EngineObserver() = default;

    virtual void on_address_changed(const std::string& url) = 0;
    virtual void on_title_changed(const std::string& title) = 0;
    virtual void on_loading_state_changed(bool loading) = 0;
    virtual void on_load_progress(int percent /*0..100, -1 = unknown*/) = 0;
    virtual void on_navigation_failed(const std::string& url, const std::string& description) = 0;
};

// 浏览器引擎抽象：单个“浏览器视图”（对应一个标签页）。
class BrowserEngine {
public:
    virtual ~BrowserEngine() = default;

    virtual void set_observer(EngineObserver* observer) = 0;

    // 导航与历史
    virtual void navigate(const std::string& url) = 0;
    virtual void go_back() = 0;
    virtual void go_forward() = 0;
    virtual void reload() = 0;
    virtual void stop() = 0;
    virtual bool can_go_back() const = 0;
    virtual bool can_go_forward() const = 0;

    // 生命周期：视图销毁前必须调用；实现不得在析构外遗留后台资源
    virtual void shutdown() = 0;

    // 诊断信息（GPU 状态、帧路径等，方案 5.5：硬件加速不可用时给出合理降级）
    [[nodiscard]] virtual std::string diagnostics() const = 0;
};

}  // namespace jumbotron::engine
