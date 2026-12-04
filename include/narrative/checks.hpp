#pragma once

#include "narrative/types.hpp"

#include <span>
#include <string_view>
#include <vector>

namespace narrative {

// Runs the mandatory ten checks against a set of cards for one title.
// Returns a fully filled GenerationReport.checks array.
[[nodiscard]] std::array<CheckResult, 10> run_all_checks(
    std::span<const RoleCard> roles,
    std::span<const EnemyCard> enemies,
    const PlotCard* plot,               // may be nullptr if only roles/enemies
    std::string_view forbidden_tone,
    std::span<const std::string> established_facts);

// Individual checks (exposed for unit tests)
[[nodiscard]] CheckResult check_function(std::span<const RoleCard> roles);
[[nodiscard]] CheckResult check_uniqueness(std::span<const RoleCard> roles);
[[nodiscard]] CheckResult check_curriculum(std::span<const EnemyCard> enemies);
[[nodiscard]] CheckResult check_telegraph(std::span<const EnemyCard> enemies);
[[nodiscard]] CheckResult check_fair_play(std::span<const EnemyCard> enemies);
[[nodiscard]] CheckResult check_rungs(const PlotCard& plot);
[[nodiscard]] CheckResult check_ending(const PlotCard& plot);
[[nodiscard]] CheckResult check_tone(std::string_view text, std::string_view forbidden);
[[nodiscard]] CheckResult check_canon(std::span<const std::string> new_facts,
                                      std::span<const std::string> established);
[[nodiscard]] CheckResult check_originality(std::span<const std::string> proper_nouns);

} // namespace narrative
