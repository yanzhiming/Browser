#pragma once

// 统一日志接口（阶段 0 用轻量实现，后续可替换为 GLib Logging 而不改调用方）
// 线程安全；不在 GTK 主线程做文件 I/O。

#include <string_view>

namespace jumbotron::common {

enum class LogLevel { kDebug, kInfo, kWarning, kError };

void log_message(LogLevel level, std::string_view domain, std::string_view message);

inline void log_debug(std::string_view domain, std::string_view msg) {
    log_message(LogLevel::kDebug, domain, msg);
}
inline void log_info(std::string_view domain, std::string_view msg) {
    log_message(LogLevel::kInfo, domain, msg);
}
inline void log_warning(std::string_view domain, std::string_view msg) {
    log_message(LogLevel::kWarning, domain, msg);
}
inline void log_error(std::string_view domain, std::string_view msg) {
    log_message(LogLevel::kError, domain, msg);
}

}  // namespace jumbotron::common
