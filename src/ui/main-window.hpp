#pragma once

// 主窗口（方案 3.1）：HeaderBar 区 + 导航区 + 网页区。
// 阶段 0 网页区为占位（StubEngine），OSR 帧呈现控件将在路线 A 落地后接入。

#include <adwaita.h>

#include <memory>

#include "../engine/browser-engine.hpp"

namespace jumbotron::ui {

class UiEngineObserver;

class MainWindow {
public:
    // 创建窗口并绑定引擎；engine 生命周期归调用方所有。
    static std::unique_ptr<MainWindow> create(GtkApplication* app, engine::BrowserEngine& engine);

    AdwWindow* gtk_window() const { return window_; }

    ~MainWindow();

private:
    MainWindow() = default;

    static void on_entry_activate(GtkEntry* entry, gpointer user_data);
    static void on_back_clicked(GtkButton* button, gpointer user_data);
    static void on_forward_clicked(GtkButton* button, gpointer user_data);
    static void on_reload_clicked(GtkButton* button, gpointer user_data);

    void install_shortcuts(GtkWidget* widget);

    AdwWindow* window_ = nullptr;
    GtkEntry* address_entry_ = nullptr;
    GtkButton* back_button_ = nullptr;
    GtkButton* forward_button_ = nullptr;
    GtkButton* reload_button_ = nullptr;
    GtkLabel* placeholder_ = nullptr;

    engine::BrowserEngine* engine_ = nullptr;
    std::unique_ptr<UiEngineObserver> observer_;
};

// 引擎事件 → GTK 主线程桥（把 EngineObserver 回调调度到 GLib 主上下文）
class UiEngineObserver final : public engine::EngineObserver {
public:
    explicit UiEngineObserver(MainWindow* window) : window_(window) {}
    void on_address_changed(const std::string& url) override;
    void on_title_changed(const std::string& title) override;
    void on_loading_state_changed(bool loading) override;
    void on_load_progress(int percent) override;
    void on_navigation_failed(const std::string& url, const std::string& description) override;

private:
    MainWindow* window_;
};

}  // namespace jumbotron::ui
