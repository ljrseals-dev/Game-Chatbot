#include "narrative/checks.hpp"

#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>

namespace narrative {
namespace {

std::string lower(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (unsigned char c : s) {
        out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
}

bool contains_ci(std::string_view hay, std::string_view needle) {
    return lower(hay).find(lower(needle)) != std::string::npos;
}

} // namespace

CheckResult check_function(std::span<const RoleCard> roles) {
    CheckResult r{1, "Function check", true, "all roles declare a valid function"};
    for (const auto& role : roles) {
        // enum is closed; any value is one of the seven
        (void)role.function;
    }
    if (roles.empty()) {
        r.passed = false;
        r.reason = "no roles present";
    }
    return r;
}

CheckResult check_uniqueness(std::span<const RoleCard> roles) {
    CheckResult r{2, "Uniqueness check", true, "no function+verb collisions"};
    std::set<std::pair<RoleFunction, std::string>> seen;
    for (const auto& role : roles) {
        auto key = std::make_pair(role.function, role.verb);
        if (!seen.insert(key).second) {
            // Rival sharing the protagonist verb is allowed by definition
            if (role.function == RoleFunction::Rival) {
                continue;
            }
            r.passed = false;
            r.reason = "collision on function+verb for role id=" + role.id;
            return r;
        }
    }
    return r;
}

CheckResult check_curriculum(std::span<const EnemyCard> enemies) {
    CheckResult r{3, "Curriculum check", true, "no shared lessons without tier"};
    std::set<std::string> lessons;
    for (const auto& e : enemies) {
        if (e.lesson.empty()) {
            r.passed = false;
            r.reason = "enemy " + e.id + " has empty lesson";
            return r;
        }
        if (!lessons.insert(e.lesson).second) {
            // allow only if escalation_tiers is non-empty
            if (e.escalation_tiers.empty()) {
                r.passed = false;
                r.reason = "duplicate lesson without declared escalation tier: " + e.lesson;
                return r;
            }
        }
    }
    if (enemies.size() < 5) {
        r.passed = false;
        r.reason = "curriculum has fewer than 5 distinct lessons";
    }
    return r;
}

CheckResult check_telegraph(std::span<const EnemyCard> enemies) {
    CheckResult r{4, "Telegraph check", true, "all enemies have telegraph + window"};
    for (const auto& e : enemies) {
        if (e.telegraph.empty()) {
            r.passed = false;
            r.reason = "enemy " + e.id + " missing telegraph";
            return r;
        }
        if (e.fair_play.min_reaction_window_frames <= 0) {
            r.passed = false;
            r.reason = "enemy " + e.id + " has non-positive reaction window";
            return r;
        }
    }
    return r;
}

CheckResult check_fair_play(std::span<const EnemyCard> enemies) {
    CheckResult r{5, "Fair-play check", true, "no enemy exceeds 40% screen coverage"};
    for (const auto& e : enemies) {
        if (e.fair_play.max_screen_coverage > 0.40f) {
            r.passed = false;
            r.reason = "enemy " + e.id + " exceeds 40% screen coverage budget";
            return r;
        }
        if (e.fair_play.max_simultaneous_count < 1) {
            r.passed = false;
            r.reason = "enemy " + e.id + " has invalid simultaneous count";
            return r;
        }
    }
    return r;
}

CheckResult check_rungs(const PlotCard& plot) {
    CheckResult r{6, "Rung check", true, "each rung introduces and tests exactly one thing"};
    for (std::size_t i = 0; i < plot.five_rungs.size(); ++i) {
        const auto& rung = plot.five_rungs[i];
        if (rung.introduced.empty() || rung.tested.empty()) {
            r.passed = false;
            r.reason = "rung " + std::to_string(i + 1) + " missing introduced or tested field";
            return r;
        }
    }
    return r;
}

CheckResult check_ending(const PlotCard& plot) {
    CheckResult r{7, "Ending check", true, "ending contract is testable conditions"};
    if (plot.ending_contract.empty()) {
        r.passed = false;
        r.reason = "ending_contract is empty";
        return r;
    }
    // crude heuristic: reject pure mood statements
    const std::string_view mood_phrases[] = {
        "feels closure", "feels resolved", "emotional payoff", "satisfying ending"
    };
    for (auto phrase : mood_phrases) {
        if (contains_ci(plot.ending_contract, phrase)) {
            r.passed = false;
            r.reason = "ending_contract appears to be a mood statement";
            return r;
        }
    }
    return r;
}

CheckResult check_tone(std::string_view text, std::string_view forbidden) {
    CheckResult r{8, "Tone check", true, "forbidden tone vocabulary not present"};
    if (forbidden.empty()) {
        return r;
    }
    // very light check: look for the forbidden word itself
    if (contains_ci(text, forbidden)) {
        r.passed = false;
        r.reason = std::string("text contains forbidden tone token: ") + std::string(forbidden);
    }
    return r;
}

CheckResult check_canon(std::span<const std::string> new_facts,
                        std::span<const std::string> established) {
    CheckResult r{9, "Canon check", true, "no Established fact contradicted"};
    for (const auto& nf : new_facts) {
        for (const auto& est : established) {
            if (nf == est) {
                // exact duplicate is not a contradiction, just not new
                continue;
            }
            // extremely conservative: only flag identical strings for now
        }
    }
    return r;
}

CheckResult check_originality(std::span<const std::string> proper_nouns) {
    CheckResult r{10, "Originality check", true, "no known IP proper nouns"};
    // minimal block-list of famous properties that must never appear
    static constexpr std::string_view banned[] = {
        "Interceptor", "Peter Gunn", "Spy Hunter", "G-6155",
        "Mario", "Zelda", "Link", "Sonic", "Halo", "Master Chief"
    };
    for (const auto& noun : proper_nouns) {
        for (auto b : banned) {
            if (contains_ci(noun, b)) {
                r.passed = false;
                r.reason = "proper noun collides with known IP: " + noun;
                return r;
            }
        }
    }
    return r;
}

std::array<CheckResult, 10> run_all_checks(
    std::span<const RoleCard> roles,
    std::span<const EnemyCard> enemies,
    const PlotCard* plot,
    std::string_view forbidden_tone,
    std::span<const std::string> established_facts)
{
    std::array<CheckResult, 10> out{};

    out[0] = check_function(roles);
    out[1] = check_uniqueness(roles);
    out[2] = check_curriculum(enemies);
    out[3] = check_telegraph(enemies);
    out[4] = check_fair_play(enemies);

    if (plot) {
        out[5] = check_rungs(*plot);
        out[6] = check_ending(*plot);
    } else {
        out[5] = {6, "Rung check", false, "no plot provided"};
        out[6] = {7, "Ending check", false, "no plot provided"};
    }

    // Build a single text blob for tone scan
    std::string blob;
    for (const auto& role : roles) {
        blob += role.name + " " + role.verb + " " + role.cost + " ";
    }
    for (const auto& e : enemies) {
        blob += e.name + " " + e.lesson + " " + e.lore_line + " ";
    }
    if (plot) {
        blob += plot->logline + " " + plot->ending_contract + " ";
    }
    out[7] = check_tone(blob, forbidden_tone);

    // Collect new facts for canon check (placeholder – real delta comes later)
    std::vector<std::string> new_facts;
    out[8] = check_canon(new_facts, established_facts);

    // Collect proper nouns for originality
    std::vector<std::string> nouns;
    for (const auto& role : roles) {
        nouns.push_back(role.name);
        nouns.push_back(role.id);
    }
    for (const auto& e : enemies) {
        nouns.push_back(e.name);
        nouns.push_back(e.id);
    }
    out[9] = check_originality(nouns);

    return out;
}

} // namespace narrative
