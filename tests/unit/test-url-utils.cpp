// url-utils 单元测试（轻量断言，无外部依赖）

#include "../../src/common/url-utils.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int g_failures = 0;

void expect(bool condition, const std::string& what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << "\n";
        ++g_failures;
    }
}

using jumbotron::common::ResolvedInput;
using jumbotron::common::resolve_address_bar_input;
using jumbotron::common::has_supported_scheme;
using jumbotron::common::looks_like_host;
using jumbotron::common::build_search_url;
using jumbotron::common::percent_encode_query;

constexpr std::string_view kSearchTemplate = "https://duckduckgo.com/?q={searchTerms}";

void test_has_supported_scheme() {
    expect(has_supported_scheme("https://example.com"), "https scheme recognized");
    expect(has_supported_scheme("HTTP://EXAMPLE.COM"), "scheme match is case-insensitive");
    expect(has_supported_scheme("file:///home/user/doc.html"), "file scheme recognized");
    expect(has_supported_scheme("about:blank"), "about scheme recognized");
    expect(!has_supported_scheme("javascript:alert(1)"), "javascript scheme NOT supported");
    expect(!has_supported_scheme("example.com"), "bare host has no scheme");
}

void test_looks_like_host() {
    expect(looks_like_host("example.com"), "domain with dot");
    expect(looks_like_host("localhost"), "localhost");
    expect(looks_like_host("192.168.1.1"), "ipv4 literal");
    expect(!looks_like_host("hello world"), "spaces are not a host");
    expect(!looks_like_host(".com"), "leading dot rejected");
    expect(!looks_like_host(""), "empty rejected");
}

void test_resolve_url_like_input() {
    auto r = resolve_address_bar_input("  https://example.com/path  ", kSearchTemplate);
    expect(r.has_value(), "url input resolves");
    expect(r->kind == ResolvedInput::Kind::kUrl, "trimmed url is kUrl");
    expect(r->url == "https://example.com/path", "url trimmed correctly");
}

void test_resolve_bare_host_gets_https() {
    auto r = resolve_address_bar_input("example.com", kSearchTemplate);
    expect(r.has_value(), "bare host resolves");
    expect(r->kind == ResolvedInput::Kind::kUrl, "bare host is kUrl");
    expect(r->url == "https://example.com", "bare host gets https prefix");
}

void test_resolve_search_fallback() {
    auto r = resolve_address_bar_input("linux browser 2026", kSearchTemplate);
    expect(r.has_value(), "text input resolves");
    expect(r->kind == ResolvedInput::Kind::kSearch, "text input is kSearch");
    expect(r->url == "https://duckduckgo.com/?q=linux%20browser%202026", "search url built");
}

void test_resolve_unicode_query() {
    auto r = resolve_address_bar_input("GNOME 浏览器", kSearchTemplate);
    expect(r.has_value(), "unicode input resolves");
    // UTF-8 字节被百分号编码，不含原始多字节字符
    expect(r->url.find("GNOME%") != std::string::npos, "unicode query percent-encoded");
}

void test_percent_encode() {
    expect(percent_encode_query("a b~c-d") == "a%20b~c-d", "unreserved chars preserved");
    expect(percent_encode_query("100%") == "100%25", "percent itself encoded");
}

void test_build_search_url() {
    expect(!build_search_url("q", "https://x.com/?q=").has_value(),
           "template without placeholder rejected");
    auto url = build_search_url("q", kSearchTemplate);
    expect(url.has_value() && *url == "https://duckduckgo.com/?q=q", "template substitution");
}

void test_empty_input() {
    expect(!resolve_address_bar_input("", kSearchTemplate).has_value(), "empty rejected");
    expect(!resolve_address_bar_input("   ", kSearchTemplate).has_value(), "blank rejected");
}

}  // namespace

int main() {
    test_has_supported_scheme();
    test_looks_like_host();
    test_resolve_url_like_input();
    test_resolve_bare_host_gets_https();
    test_resolve_search_fallback();
    test_resolve_unicode_query();
    test_percent_encode();
    test_build_search_url();
    test_empty_input();

    if (g_failures != 0) {
        std::cerr << g_failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "test-url-utils: all checks passed\n";
    return EXIT_SUCCESS;
}
