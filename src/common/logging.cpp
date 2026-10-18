#include "logging.hpp"

#include <cstdio>
#include <mutex>

namespace jumbotron::common {
namespace {

const char* level_name(LogLevel level) {
    switch (level) {
        case LogLevel::kDebug: return "DEBUG";
        case LogLevel::kInfo: return "INFO";
        case LogLevel::kWarning: return "WARN";
        case LogLevel::kError: return "ERROR";
    }
    return "LOG";
}

std::mutex& log_mutex() {
    static std::mutex m;
    return m;
}

}  // namespace

void log_message(LogLevel level, std::string_view domain, std::string_view message) {
    std::lock_guard lock(log_mutex());
    std::fprintf(stderr, "[jumbotron-browser][%s][%.*s] %.*s\n", level_name(level),
                 static_cast<int>(domain.size()), domain.data(),
                 static_cast<int>(message.size()), message.data());
}

}  // namespace jumbotron::common
