#include "narrative/canon.hpp"

#include <fstream>
#include <sstream>

namespace narrative {

bool CanonLedger::load_from_file(std::string_view path) {
    std::ifstream in{std::string(path)};
    if (!in) {
        return false;
    }

    CanonLedger tmp;
    enum class Section { None, Established, Implied, Forbidden, OpenThreads };
    Section current = Section::None;

    std::string line;
    while (std::getline(in, line)) {
        if (line.starts_with("## Established")) {
            current = Section::Established;
            continue;
        }
        if (line.starts_with("## Implied")) {
            current = Section::Implied;
            continue;
        }
        if (line.starts_with("## Forbidden")) {
            current = Section::Forbidden;
            continue;
        }
        if (line.starts_with("## Open Threads")) {
            current = Section::OpenThreads;
            continue;
        }
        if (line.starts_with("#") || line.empty()) {
            continue;
        }
        // strip leading "- "
        std::string_view v = line;
        if (v.starts_with("- ")) {
            v.remove_prefix(2);
        }
        if (v.empty()) {
            continue;
        }
        switch (current) {
            case Section::Established:  tmp.established.emplace_back(v); break;
            case Section::Implied:      tmp.implied.emplace_back(v); break;
            case Section::Forbidden:    tmp.forbidden.emplace_back(v); break;
            case Section::OpenThreads:  tmp.open_threads.emplace_back(v); break;
            default: break;
        }
    }

    *this = std::move(tmp);
    return true;
}

std::string CanonLedger::apply_delta(
    std::span<const std::string> new_established,
    std::span<const std::string> new_implied,
    std::span<const std::string> new_forbidden,
    std::span<const std::string> new_open_threads)
{
    std::ostringstream oss;
    oss << "### Canon ledger delta\n\n";

    if (!new_established.empty()) {
        oss << "#### New Established\n";
        for (const auto& f : new_established) {
            established.push_back(f);
            oss << "- " << f << "\n";
        }
        oss << "\n";
    }
    if (!new_implied.empty()) {
        oss << "#### New Implied\n";
        for (const auto& f : new_implied) {
            implied.push_back(f);
            oss << "- " << f << "\n";
        }
        oss << "\n";
    }
    if (!new_forbidden.empty()) {
        oss << "#### New Forbidden\n";
        for (const auto& f : new_forbidden) {
            forbidden.push_back(f);
            oss << "- " << f << "\n";
        }
        oss << "\n";
    }
    if (!new_open_threads.empty()) {
        oss << "#### New Open Threads\n";
        for (const auto& f : new_open_threads) {
            open_threads.push_back(f);
            oss << "- " << f << "\n";
        }
        oss << "\n";
    }

    return oss.str();
}

bool CanonLedger::contradicts(std::span<const std::string> candidates) const {
    for (const auto& c : candidates) {
        for (const auto& e : established) {
            if (c == e) {
                // exact match is not a contradiction
                continue;
            }
            // Future: more sophisticated contradiction detection
        }
    }
    return false;
}

} // namespace narrative
