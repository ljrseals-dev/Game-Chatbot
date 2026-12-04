#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace narrative {

// ---------------------------------------------------------------------------
// Seven role functions (closed set)
// ---------------------------------------------------------------------------
enum class RoleFunction : std::uint8_t {
    Protagonist,
    Antagonist,
    Rival,
    Ally,
    Handler,
    ObstaclePerson,
    WorldVoice
};

[[nodiscard]] constexpr std::string_view to_string(RoleFunction f) noexcept {
    switch (f) {
        case RoleFunction::Protagonist:     return "Protagonist";
        case RoleFunction::Antagonist:     return "Antagonist";
        case RoleFunction::Rival:           return "Rival";
        case RoleFunction::Ally:            return "Ally";
        case RoleFunction::Handler:         return "Handler";
        case RoleFunction::ObstaclePerson:  return "Obstacle-Person";
        case RoleFunction::WorldVoice:      return "World-Voice";
    }
    return "Unknown";
}

// ---------------------------------------------------------------------------
// Voice specification (for speaking roles)
// ---------------------------------------------------------------------------
struct VoiceSpec {
    std::string sentence_length_band;   // e.g. "3-9 words"
    std::string vocabulary_band;        // e.g. "road-sign imperative"
    std::string verbal_tic;             // one characteristic habit
    std::vector<std::string> never_says;
};

// ---------------------------------------------------------------------------
// Arc (three beats)
// ---------------------------------------------------------------------------
struct Arc {
    std::string start_state;
    std::string turning_state;
    std::string end_state;
};

// ---------------------------------------------------------------------------
// ROLE CARD
// ---------------------------------------------------------------------------
struct RoleCard {
    std::string id;
    std::string name;
    std::string epithet;
    RoleFunction function = RoleFunction::Protagonist;

    std::string want;
    std::string need;
    std::string wound;
    std::string lie;
    std::string verb;
    std::string cost;

    Arc arc;
    std::string mechanical_expression;

    std::optional<VoiceSpec> voice;   // only if the role speaks

    std::unordered_map<std::string, std::string> relationships; // role-id -> relation

    std::array<std::string, 3> visual_signature{}; // one must survive 32 px silhouette
    std::string audio_signature;

    std::vector<std::string> canon_locks;
    std::vector<std::string> contradiction_log; // empty on creation
};

// ---------------------------------------------------------------------------
// Five plot rungs
// ---------------------------------------------------------------------------
struct Rung {
    std::string goal;
    std::string obstacle;
    std::string introduced; // exactly one thing
    std::string tested;     // exactly one thing
};

struct PlotCard {
    std::string title;
    std::string logline;                // protagonist + verb + obstacle + stakes
    std::array<std::string, 3> tone_adjectives{};
    std::string forbidden_tone;

    std::array<Rung, 5> five_rungs{};   // Call, Deepening, Reversal, Cost, Resolution
    std::string loop_rule;

    std::array<std::string, 5> setpiece_ladder{}; // one mechanical novelty (verb) per rung
    std::string revelation_schedule;

    std::array<std::string, 2> themes{}; // exactly two questions
    std::string ending_contract;         // testable conditions only
    std::vector<std::string> canon_hooks;
};

// ---------------------------------------------------------------------------
// ENEMY CARD
// ---------------------------------------------------------------------------
struct FairPlayBudget {
    int max_simultaneous_count = 1;
    float max_screen_coverage = 0.25f;  // never exceed 0.40 at max tier
    int min_reaction_window_frames = 18;
};

struct EnemyCard {
    std::string id;
    std::string name;
    std::string family;
    std::string lesson;     // the player skill it teaches
    std::string verb;
    std::string telegraph;
    std::string counter;
    std::string failure_mode;

    std::string escalation_tiers;
    std::vector<std::string> combo_partners; // + new lesson the pair teaches

    FairPlayBudget fair_play;

    std::string silhouette;
    std::string palette;
    std::string audio_cue;
    std::string lore_line;  // one sentence of in-world fact, not mood

    std::vector<std::string> canon_locks;
};

// ---------------------------------------------------------------------------
// Check result
// ---------------------------------------------------------------------------
struct CheckResult {
    int index = 0;
    std::string name;
    bool passed = false;
    std::string reason;
};

struct GenerationReport {
    std::vector<std::string> deliverables;          // card ids produced
    std::array<CheckResult, 10> checks{};
    std::string canon_delta;                        // markdown block for WORLD_BIBLE
    std::vector<std::string> open_threads;
    std::vector<std::string> still_not_written;
};

} // namespace narrative
