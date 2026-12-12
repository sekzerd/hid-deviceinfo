#include "app/update_check.h"

#include <cpp20_http_client.hpp>

#include <cstdio>
#include <string>
#include <vector>

namespace update_check {
namespace {

struct Fetched {
    bool ok{false};
    int status{0};
    std::string body;
    std::string error;
};

// One blocking HTTPS GET through cpp20-http-client. Every failure mode the
// library reports ends up as text in `error` instead of an exception escaping
// this translation unit.
Fetched http_get(std::string_view url) {
    Fetched fetched;
    try {
        const http_client::Response response =
            http_client::get(url)
                .add_header(http_client::Header{.name = "User-Agent", .value = "hid-deviceinfo"})
                .add_header(http_client::Header{.name = "Accept",
                                                .value = "application/vnd.github+json"})
                .send();
        fetched.status = static_cast<int>(response.get_status_code());
        // The view points into the response, so copy it before the response dies.
        fetched.body = std::string(response.get_body_string());
        fetched.ok = true;
    } catch (http_client::errors::ConnectionFailed const& failure) {
        fetched.error = failure.what();
    } catch (http_client::errors::ResponseParsingFailed const& failure) {
        fetched.error = failure.what();
    } catch (...) {
        fetched.error = "HTTP request failed";
    }
    return fetched;
}

// Every string value of `key` in a JSON body. The GitHub replies are small and
// their tag names and URLs never contain escapes, so a scan is enough.
std::vector<std::string> json_strings(const std::string& json, const char* key) {
    std::vector<std::string> values;
    const std::string needle = std::string("\"") + key + "\"";
    std::size_t pos = 0;
    while ((pos = json.find(needle, pos)) != std::string::npos) {
        const std::size_t colon = json.find(':', pos + needle.size());
        if (colon == std::string::npos) {
            break;
        }
        const std::size_t open = json.find('"', colon);
        if (open == std::string::npos) {
            break;
        }
        const std::size_t close = json.find('"', open + 1);
        if (close == std::string::npos) {
            break;
        }
        values.push_back(json.substr(open + 1, close - open - 1));
        pos = close + 1;
    }
    return values;
}

std::string strip_v(std::string tag) {
    if (!tag.empty() && (tag.front() == 'v' || tag.front() == 'V')) {
        tag.erase(tag.begin());
    }
    return tag;
}

} // namespace

Result fetch_newest(std::string_view release_url, std::string_view tags_url,
                    std::string_view tags_page) {
    Result result;

    // Newest published release first: that is what "the version on GitHub" means
    // once releases are published by the tag workflow.
    const Fetched release = http_get(release_url);
    if (release.ok && release.status == 200) {
        const std::vector<std::string> tags = json_strings(release.body, "tag_name");
        if (!tags.empty()) {
            const std::string version = strip_v(tags.front());
            if (!version.empty()) {
                result.version = version;
                const std::vector<std::string> urls = json_strings(release.body, "html_url");
                if (!urls.empty()) {
                    result.url = urls.front();
                }
                result.source = "release";
                result.ok = true;
            }
        }
    }

    // Tags can exist without a release; prefer whichever version is higher so a
    // freshly pushed tag does not hide behind an older release.
    const Fetched tags = http_get(tags_url);
    if (tags.ok && tags.status == 200) {
        for (const std::string& name : json_strings(tags.body, "name")) {
            const std::string version = strip_v(name);
            if (version.empty()) {
                continue;
            }
            if (!result.ok || is_newer(version, result.version)) {
                result.version = version;
                result.url = std::string(tags_page);
                result.source = "tag";
                result.ok = true;
            }
        }
    }

    if (!result.ok) {
        if (!release.error.empty()) {
            result.error = release.error;
        } else if (release.status != 0) {
            char message[32];
            std::snprintf(message, sizeof(message), "HTTP %d", release.status);
            result.error = message;
        } else if (!tags.error.empty()) {
            result.error = tags.error;
        } else {
            result.error = "no release or tag found";
        }
    }
    return result;
}

bool is_newer(const std::string& candidate, const std::string& current) {
    const auto parse = [](const std::string& text) {
        std::vector<int> parts;
        int value = 0;
        bool any = false;
        for (const char c : text) {
            if (c >= '0' && c <= '9') {
                value = value * 10 + (c - '0');
                any = true;
            } else if (c == '.') {
                if (!any) {
                    return std::vector<int>{};
                }
                parts.push_back(value);
                value = 0;
                any = false;
            } else {
                return std::vector<int>{};
            }
        }
        if (!any) {
            return std::vector<int>{};
        }
        parts.push_back(value);
        return parts;
    };

    const std::vector<int> lhs = parse(candidate);
    const std::vector<int> rhs = parse(current);
    if (lhs.empty() || rhs.empty()) {
        return false;
    }
    const std::size_t count = lhs.size() > rhs.size() ? lhs.size() : rhs.size();
    for (std::size_t i = 0; i < count; ++i) {
        const int a = i < lhs.size() ? lhs[i] : 0;
        const int b = i < rhs.size() ? rhs[i] : 0;
        if (a != b) {
            return a > b;
        }
    }
    return false;
}

} // namespace update_check
