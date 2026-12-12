// Update check: blocking HTTP GETs against the GitHub REST API.
//
// Uses cpp20-http-client (xrepo package) instead of a platform HTTP stack, so the
// same code would work on every platform the library supports. The library reports
// failures by throwing, so this file is built with exceptions on (its own target,
// like hidpp_bridge) and hands plain values back to the UI.
#ifndef UPDATE_CHECK_H
#define UPDATE_CHECK_H

#include <string>
#include <string_view>

namespace update_check {

struct Result {
    bool ok{false};
    std::string version;  // "0.2.1", the tag without its leading v
    std::string url;      // page to open for this version, may be empty
    std::string source;   // "release" or "tag": where the version came from
    std::string error;    // human readable reason when ok is false
};

// Asks for the newest published release and for the newest tag, then reports
// whichever is higher: a repository can carry tags that were never published as a
// release, and the release API would answer with a stale version in that case.
// Blocking, with no way to cancel it, so the caller runs it on a worker thread.
Result fetch_newest(std::string_view release_url, std::string_view tags_url,
                    std::string_view tags_page);

// True when `candidate` is a newer dotted version than `current`
// ("0.10.0" > "0.9.9"; unparsable input is never newer).
bool is_newer(const std::string& candidate, const std::string& current);

} // namespace update_check

#endif // UPDATE_CHECK_H
