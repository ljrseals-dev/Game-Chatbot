#include "narrative/engine.hpp"

#include <algorithm>

namespace narrative {

NarrativeEngine::NarrativeEngine(CanonLedger ledger)
    : canon_(std::move(ledger))
{
}

bool NarrativeEngine::add_role(RoleCard card) {
    if (card.id.empty()) {
        return false;
    }
    auto it = std::find_if(roles_.begin(), roles_.end(),
                           [&](const RoleCard& r) { return r.id == card.id; });
    if (it != roles_.end()) {
        return false; // duplicate id
    }
    roles_.push_back(std::move(card));
    return true;
}

bool NarrativeEngine::add_enemy(EnemyCard card) {
    if (card.id.empty()) {
        return false;
    }
    auto it = std::find_if(enemies_.begin(), enemies_.end(),
                           [&](const EnemyCard& e) { return e.id == card.id; });
    if (it != enemies_.end()) {
        return false;
    }
    enemies_.push_back(std::move(card));
    return true;
}

void NarrativeEngine::set_plot(PlotCard plot) {
    plot_ = std::move(plot);
}

GenerationReport NarrativeEngine::generate_report(
    std::string_view forbidden_tone) const
{
    GenerationReport report;

    // Deliverables
    for (const auto& r : roles_) {
        report.deliverables.push_back("role:" + r.id);
    }
    for (const auto& e : enemies_) {
        report.deliverables.push_back("enemy:" + e.id);
    }
    if (plot_) {
        report.deliverables.push_back("plot:" + plot_->title);
    }

    // Checks
    report.checks = run_all_checks(
        roles_, enemies_,
        plot_ ? &*plot_ : nullptr,
        forbidden_tone,
        canon_.established);

    // Canon delta (placeholder – real generation would supply new facts)
    report.canon_delta = "### Canon ledger delta\n\n"
                         "(No new facts supplied by this skeleton generation.)\n";

    // Open threads – surface any that the engine knows about
    report.open_threads = canon_.open_threads;

    // What is still not written
    if (roles_.empty()) {
        report.still_not_written.push_back("Role set");
    }
    if (enemies_.size() < 5) {
        report.still_not_written.push_back("Full enemy curriculum (≥5 lessons)");
    }
    if (!plot_) {
        report.still_not_written.push_back("Five-rung plot + setpiece ladder");
    }

    return report;
}

} // namespace narrative
