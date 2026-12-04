#pragma once

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace narrative {

// Simple in-memory canon ledger that mirrors WORLD_BIBLE.md sections.
struct CanonLedger {
    std::vector<std::string> established;
    std::vector<std::string> implied;
    std::vector<std::string> forbidden;
    std::vector<std::string> open_threads;

    // Load from a markdown file that follows the WORLD_BIBLE structure.
    // Returns false on I/O or parse failure; leaves the ledger unchanged.
    bool load_from_file(std::string_view path);

    // Append a generation delta and return the markdown block that should
    // be written back to WORLD_BIBLE.md.
    [[nodiscard]] std::string apply_delta(
        std::span<const std::string> new_established,
        std::span<const std::string> new_implied,
        std::span<const std::string> new_forbidden,
        std::span<const std::string> new_open_threads);

    // Returns true if any of the candidate facts already exist (case-sensitive).
    [[nodiscard]] bool contradicts(std::span<const std::string> candidates) const;
};

} // namespace narrative
