#include "main-window.hpp"

#include <glib/gi18n.h>

#include <utility>

#include "../common/logging.hpp"

namespace jumbotron::ui {
namespace {

constexpr std::string_view kDomain = "ui";

// 把 UI 更新调度回 GTK 主线程的通用小工具
template <typename Fn>
void post_to_main(Fn&& fn) {
    auto* closure = new Fn(std::forward<Fn>(fn));
    g_idle_add(
        [](gpointer data) -> gboolean {
            auto* f = static_cast<Fn*>(data);
            (*f)();
            delete f;
            return G_SOURCE_REMOVE;
        },
        closure);
}

GtkWidget* make_nav_button(const char* icon_name, const char* tooltip) {
    auto* button = GTK_BUTTON(gtk_button_new_from_icon_name(icon_name));
    gtk_widget_set_tooltip_text(GTK_WIDGET(button), tooltip);
    gtk_widget_add_css_class(GTK_WIDGET(button), "flat");
    return button;
}

}  // namespace

// ---- UiEngineObserver：引擎回调 → GTK 主线程 -------------------------------

void UiEngineObserver::on_address_changed(const std::string& url) {
    post_to_main([this, url] { gtk_entry_set_text(address_entry_, url.c_str()); });
}

void UiEngineObserver::on_title_changed(const std::string& title) {
    post_to_main([this, title] {
        if (window_ != nullptr) {
            adw_window_set_title(window_, title.c_str());
            if (placeholder_ != nullptr) {
                gtk_label_set_text(placeholder_, title.c_str());
            }
        }
    });
}

void UiEngineObserver::on_loading_state_changed(bool loading) {
    post_to_main([this, loading] {
        if (reload_button_ != nullptr) {
            gtk_button_set_icon_name(reload_button_, loading ? "process-stop-symbolic"
                                                             : "view-refresh-symbolic");
        }
    });
}

void UiEngineObserver::on_load_progress(int percent) {
    post_to_main([percent] {
        common::log_debug(kDomain, std::string("load progress: ") + std::to_string(percent));
    });
}

void UiEngineObserver::on_navigation_failed(const std::string& url, const std::string& description) {
    // 方案 3.2：加载失败给出简洁提示；阶段 1 再实现独立错误页
    post_to_main([this, url, description] {
        const std::string text = _("Failed to load: ") + url + "\n" + description;
        if (placeholder_ != nullptr) gtk_label_set_text(placeholder_, text.c_str());
        common::log_warning(kDomain, text);
    });
}

// ---- MainWindow ------------------------------------------------------------

std::unique_ptr<MainWindow> MainWindow::create(GtkApplication* app, engine::BrowserEngine& engine) {
    auto self = std::unique_ptr<MainWindow>(new MainWindow());
    self->engine_ = &engine;

    self->window_ = ADW_WINDOW(adw_window_new());
    gtk_window_set_application(GTK_WINDOW(self->window_), app);
    gtk_window_set_default_size(GTK_WINDOW(self->window_), 1100, 760);

    // 导航区：后退 / 前进 / 刷新 + 地址栏
    self->back_button_ = make_nav_button("go-previous-symbolic", _("Back"));
    self->forward_button_ = make_nav_button("go-next-symbolic", _("Forward"));
    self->reload_button_ = make_nav_button("view-refresh-symbolic", _("Reload"));

    self->address_entry_ = GTK_ENTRY(gtk_entry_new());
    gtk_entry_set_placeholder_text(self->address_entry_, _("Search or enter address"));
    gtk_widget_set_hexpand(GTK_WIDGET(self->address_entry_), true);

    auto* nav_box = GTK_BOX(gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6));
    gtk_box_append(nav_box, GTK_WIDGET(self->back_button_));
    gtk_box_append(nav_box, GTK_WIDGET(self->forward_button_));
    gtk_box_append(nav_box, GTK_WIDGET(self->reload_button_));
    gtk_box_append(nav_box, GTK_WIDGET(self->address_entry_));

    auto* nav_clamp = adw_clamp_new();
    adw_clamp_set_child(ADW_CLAMP(nav_clamp), GTK_WIDGET(nav_box));
    adw_clamp_set_maximum_size(ADW_CLAMP(nav_clamp), 800);
    gtk_widget_set_margin_start(GTK_WIDGET(nav_clamp), 8);
    gtk_widget_set_margin_end(GTK_WIDGET(nav_clamp), 8);
    gtk_widget_set_margin_top(GTK_WIDGET(nav_clamp), 4);
    gtk_widget_set_margin_bottom(GTK_WIDGET(nav_clamp), 4);

    auto* nav_bar = GTK_WIDGET(nav_clamp);  // 导航区直接作为 top bar，后续加入菜单按钮时再包 AdwHeaderBar

    // 网页区占位（阶段 0）：路线 A 落地后替换为帧呈现控件
    self->placeholder_ = GTK_LABEL(gtk_label_new(_("Web content area (engine not attached)")));
    gtk_widget_set_valign(GTK_WIDGET(self->placeholder_), GTK_ALIGN_CENTER);
    gtk_widget_set_halign(GTK_WIDGET(self->placeholder_), GTK_ALIGN_CENTER);
    gtk_widget_add_css_class(GTK_WIDGET(self->placeholder_), "dimmed");

    auto* toolbar_view = adw_toolbar_view_new();
    adw_toolbar_view_add_top_bar(ADW_TOOLBAR_VIEW(toolbar_view), GTK_WIDGET(nav_bar));
    adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(toolbar_view),
                                 GTK_WIDGET(self->placeholder_));
    adw_window_set_content(self->window_, GTK_WIDGET(toolbar_view));

    // 信号连接
    g_signal_connect(self->address_entry_, "activate", G_CALLBACK(MainWindow::on_entry_activate), self.get());
    g_signal_connect(self->back_button_, "clicked", G_CALLBACK(MainWindow::on_back_clicked), self.get());
    g_signal_connect(self->forward_button_, "clicked", G_CALLBACK(MainWindow::on_forward_clicked), self.get());
    g_signal_connect(self->reload_button_, "clicked", G_CALLBACK(MainWindow::on_reload_clicked), self.get());

    self->install_shortcuts(GTK_WIDGET(self->window_));

    // 引擎观察者：随窗口生命周期绑定/解除
    self->observer_ = std::make_unique<UiEngineObserver>(self.get());
    engine.set_observer(self->observer_.get());

    common::log_info(kDomain, "main window created");
    return self;
}

MainWindow::~MainWindow() {
    if (engine_ != nullptr) engine_->set_observer(nullptr);
}

void MainWindow::on_entry_activate(GtkEntry* entry, gpointer user_data) {
    auto* self = static_cast<MainWindow*>(user_data);
    const gchar* raw = gtk_entry_get_text(entry);
    // 地址栏解析与搜索构造独立实现（方案 3.2），不直接拼接不受控 URL
    if (const auto resolved = common::resolve_address_bar_input(raw, "https://duckduckgo.com/?q={searchTerms}");
        resolved.has_value()) {
        self->engine_->navigate(resolved->url);
    }
}

void MainWindow::on_back_clicked(GtkButton*, gpointer user_data) {
    static_cast<MainWindow*>(user_data)->engine_->go_back();
}

void MainWindow::on_forward_clicked(GtkButton*, gpointer user_data) {
    static_cast<MainWindow*>(user_data)->engine_->go_forward();
}

void MainWindow::on_reload_clicked(GtkButton*, gpointer user_data) {
    static_cast<MainWindow*>(user_data)->engine_->reload();
}

namespace {

void action_focus_address(GtkWidget*, const char*, GVariant*, gpointer user_data) {
    auto* self = static_cast<MainWindow*>(user_data);
    gtk_widget_grab_focus(GTK_WIDGET(self->address_entry_));
}

void action_reload(GtkWidget*, const char*, GVariant*, gpointer user_data) {
    static_cast<MainWindow*>(user_data)->engine_->reload();
}

void action_back(GtkWidget*, const char*, GVariant*, gpointer user_data) {
    static_cast<MainWindow*>(user_data)->engine_->go_back();
}

void action_forward(GtkWidget*, const char*, GVariant*, gpointer user_data) {
    static_cast<MainWindow*>(user_data)->engine_->go_forward();
}

}  // namespace

void MainWindow::install_shortcuts(GtkWidget* widget) {
    struct Shortcut {
        const char* accel;
        void (*callback)(GtkWidget*, const char*, GVariant*, gpointer);
    };
    // 方案 3.3 基础快捷键（标签页相关动作在阶段 1 的 TabManager 落地后接入）
    const Shortcut shortcuts[] = {
        {"<Ctrl>L", action_focus_address},
        {"<Ctrl>R", action_reload},
        {"<Alt>Left", action_back},
        {"<Alt>Right", action_forward},
    };

    auto* controller = gtk_shortcut_controller_new();
    gtk_shortcut_controller_set_scope(GTK_SHORTCUT_CONTROLLER(controller), GTK_SHORTCUT_SCOPE_LOCAL);

    for (const auto& sc : shortcuts) {
        GtkShortcutAction* action = gtk_callback_action_new(sc.callback, this, nullptr);
        auto* shortcut = gtk_shortcut_new(gtk_shortcut_trigger_parse_string(sc.accel), action);
        gtk_shortcut_controller_add_shortcut(GTK_SHORTCUT_CONTROLLER(controller), shortcut);
    }
    gtk_widget_add_controller(widget, GTK_EVENT_CONTROLLER(controller));
}

}  // namespace jumbotron::ui
