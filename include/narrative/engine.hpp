#pragma once

#include "narrative/types.hpp"
#include "narrative/canon.hpp"
#include "narrative/checks.hpp"

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace narrative {

// High-level façade that holds the current title’s cards and the shared canon.
class NarrativeEngine {
public:
    explicit NarrativeEngine(CanonLedger ledger);

    // Add cards. Returns false if a basic invariant is already violated
    // (e.g. duplicate id). Full checks are run later via generate_report().
    bool add_role(RoleCard card);
    bool add_enemy(EnemyCard card);
    void set_plot(PlotCard plot);

    // Run the ten checks, produce the five required report sections.
    [[nodiscard]] GenerationReport generate_report(
        std::string_view forbidden_tone) const;

    // Accessors
    [[nodiscard]] std::span<const RoleCard> roles() const noexcept { return roles_; }
    [[nodiscard]] std::span<const EnemyCard> enemies() const noexcept { return enemies_; }
    [[nodiscard]] const PlotCard* plot() const noexcept {
        return plot_ ? &*plot_ : nullptr;
    }
    [[nodiscard]] const CanonLedger& canon() const noexcept { return canon_; }

private:
    CanonLedger canon_;
    std::vector<RoleCard> roles_;
    std::vector<EnemyCard> enemies_;
    std::optional<PlotCard> plot_;
};

} // namespace narrative
