// Jumbotron Browser 入口（方案 src/app/main.cpp）
// 阶段 0：最小 GTK4 + libadwaita 应用骨架，使用 StubEngine。

#include <adwaita.h>

#include <string>

#include "../common/logging.hpp"
#include "../engine/stub/stub-engine.hpp"
#include "../ui/main-window.hpp"

namespace {

constexpr std::string_view kDomain = "app";

void on_activate(GtkApplication* app, gpointer) {
    // 演示骨架：单窗口 + Stub 引擎，随应用进程存活；
    // 阶段 1 由 TabManager/SessionManager 接管窗口与标签页生命周期。
    static auto engine = std::make_unique<jumbotron::engine::StubEngine>();
    static auto window = jumbotron::ui::MainWindow::create(app, *engine);
    gtk_window_present(GTK_WINDOW(window->gtk_window()));
}

}  // namespace

int main(int argc, char** argv) {
    jumbotron::common::log_info(kDomain, "Jumbotron Browser starting (stage 0 skeleton)");

    auto* app = gtk_application_new("io.github.jumbotron.JumbotronBrowser", G_APPLICATION_NON_UNIQUE);
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), nullptr);

    const int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);

    jumbotron::common::log_info(kDomain, "Jumbotron Browser exited");
    return status;
}
