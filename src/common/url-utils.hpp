#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace jumbotron::common {

// 地址栏输入解析结果
struct ResolvedInput {
    enum class Kind {
        kUrl,      // 直接作为 URL 导航
        kSearch,   // 作为搜索请求构造导航 URL
    };

    Kind kind;
    std::string url;  // 最终导航地址（kSearch 时为已构造的搜索 URL）
};

// 对地址栏用户输入做规范化处理：
//   1. 去除首尾空白；
//   2. 已带受支持 scheme（http/https/file/about）的输入按 URL 处理；
//   3. 缺失 scheme 但形态像主机名/域名的输入补全 https://；
//   4. 其余输入按默认搜索引擎构造搜索 URL。
// 任何情况下不允许把用户输入拼接为非导航用途的字符串（安全要求 7.2-8）。
std::optional<ResolvedInput> resolve_address_bar_input(std::string_view input,
                                                       std::string_view search_template);

// 判断输入是否带受支持的协议 scheme
bool has_supported_scheme(std::string_view input);

// 判断输入是否“像”一个 URL 主机（启发式：无空白、含点号或为 localhost）
bool looks_like_host(std::string_view input);

// 用搜索模板构造搜索 URL；模板中须包含 {searchTerms} 占位符
std::optional<std::string> build_search_url(std::string_view query,
                                            std::string_view search_template);

// 对查询串做百分号编码（保守集合，适合 query 组件）
std::string percent_encode_query(std::string_view text);

}  // namespace jumbotron::common
