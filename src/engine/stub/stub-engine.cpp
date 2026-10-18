#include "stub-engine.hpp"

#include "../../common/logging.hpp"

namespace jumbotron::engine {
namespace {
constexpr std::string_view kDomain = "stub-engine";
}

void StubEngine::set_observer(EngineObserver* observer) { observer_ = observer; }

void StubEngine::navigate(const std::string& url) {
    common::log_info(kDomain, std::string("navigate requested (stub): ") + url);
    can_back_ = true;
    can_forward_ = false;
    if (observer_ != nullptr) {
        observer_->on_address_changed(url);
        observer_->on_title_changed(url);  // Stub 无真实标题，直接回显 URL
        observer_->on_loading_state_changed(false);
        observer_->on_load_progress(100);
    }
}

void StubEngine::go_back() {
    if (observer_ != nullptr) observer_->on_address_changed("about:stub-back");
    can_forward_ = true;
    can_back_ = false;
}

void StubEngine::go_forward() {
    if (observer_ != nullptr) observer_->on_address_changed("about:stub-forward");
    can_back_ = true;
    can_forward_ = false;
}

void StubEngine::reload() { common::log_debug(kDomain, "reload (no-op)"); }
void StubEngine::stop() { common::log_debug(kDomain, "stop (no-op)"); }
bool StubEngine::can_go_back() const { return can_back_; }
bool StubEngine::can_go_forward() const { return can_forward_; }
void StubEngine::shutdown() { observer_ = nullptr; }

std::string StubEngine::diagnostics() const {
    return "engine=stub; cef=false; note=UI development build, not for release";
}

}  // namespace jumbotron::engine
