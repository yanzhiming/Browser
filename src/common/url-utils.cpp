#include "url-utils.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace jumbotron::common {
namespace {

std::string trim(std::string_view s) {
    size_t b = 0;
    size_t e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return std::string(s.substr(b, e - b));
}

std::string to_lower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

constexpr std::string_view kSupportedSchemes[] = {"http://", "https://", "file://", "about:"};

bool iequals_prefix(std::string_view s, std::string_view prefix) {
    if (s.size() < prefix.size()) return false;
    return to_lower(s.substr(0, prefix.size())) == to_lower(prefix);
}

}  // namespace

bool has_supported_scheme(std::string_view input) {
    for (const auto scheme : kSupportedSchemes) {
        if (iequals_prefix(input, scheme)) return true;
    }
    return false;
}

bool looks_like_host(std::string_view input) {
    if (input.empty()) return false;
    if (input.find(' ') != std::string_view::npos) return false;
    if (iequals_prefix(input, "localhost")) return true;
    // 含点号且不以前导点开头（排除 "1.5 + 2.5" 这类算式被误判）
    const auto dot = input.find('.');
    return dot != std::string_view::npos && dot != 0 && dot + 1 < input.size();
}

std::string percent_encode_query(std::string_view text) {
    std::ostringstream out;
    out << std::hex << std::uppercase;
    for (const unsigned char c : text) {
        // 保留 RFC 3986 unreserved 字符；其余编码，保证任意 Unicode/输入法文本安全
        const bool unreserved = std::isalnum(c) != 0 || c == '-' || c == '_' || c == '.' || c == '~';
        if (unreserved) {
            out << static_cast<char>(c);
        } else {
            out << '%' << (static_cast<int>(c) >> 4) << (static_cast<int>(c) & 0xF);
        }
    }
    return out.str();
}

std::optional<std::string> build_search_url(std::string_view query, std::string_view search_template) {
    const auto pos = search_template.find("{searchTerms}");
    if (pos == std::string_view::npos) return std::nullopt;
    std::string url;
    url.reserve(search_template.size() + query.size());
    url.append(search_template.substr(0, pos));
    url.append(percent_encode_query(query));
    url.append(search_template.substr(pos + std::string_view("{searchTerms}").size()));
    return url;
}

std::optional<ResolvedInput> resolve_address_bar_input(std::string_view input,
                                                       std::string_view search_template) {
    const std::string trimmed = trim(input);
    if (trimmed.empty()) return std::nullopt;

    if (has_supported_scheme(trimmed)) {
        return ResolvedInput{ResolvedInput::Kind::kUrl, trimmed};
    }
    if (looks_like_host(trimmed)) {
        return ResolvedInput{ResolvedInput::Kind::kUrl, "https://" + trimmed};
    }
    auto search = build_search_url(trimmed, search_template);
    if (!search) return std::nullopt;
    return ResolvedInput{ResolvedInput::Kind::kSearch, *search};
}

}  // namespace jumbotron::common
