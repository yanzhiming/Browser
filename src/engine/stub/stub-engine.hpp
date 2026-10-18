#pragma once

// Stub 引擎：不接入任何真实内核。
// 用途：在 CEF 集成路线选型（ADR-0001）完成前，让 UI 层、标签管理与
// 导航逻辑可以先开发、可测试。严禁在正式发布产物中启用。

#include "../browser-engine.hpp"

namespace jumbotron::engine {

class StubEngine final : public BrowserEngine {
public:
    void set_observer(EngineObserver* observer) override;
    void navigate(const std::string& url) override;
    void go_back() override;
    void go_forward() override;
    void reload() override;
    void stop() override;
    bool can_go_back() const override;
    bool can_go_forward() const override;
    void shutdown() override;
    [[nodiscard]] std::string diagnostics() const override;

private:
    EngineObserver* observer_ = nullptr;
    bool can_back_ = false;
    bool can_forward_ = false;
};

}  // namespace jumbotron::engine
