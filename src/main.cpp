#include "narrative/engine.hpp"
#include "narrative/types.hpp"

#include <iostream>
#include <string>
#include <string_view>
#include <utility>

using namespace narrative;

#ifdef NARRATIVE_HAS_IMPORTED_CARDS
namespace narrative_generated {
const char* artifact_id() noexcept;
const char* artifact_title() noexcept;
const char* source_sha256() noexcept;
const char* approved_by() noexcept;
void add_to(narrative::NarrativeEngine& engine);
}
#endif

// ---------------------------------------------------------------------------
// Hard-coded skeleton for Title #10 “The Overhead” so the CLI is demonstrable
// without any external LLM. Real use feeds cards from an agent or file.
// ---------------------------------------------------------------------------
static RoleCard make_wick() {
    RoleCard r;
    r.id = "role_wick";
    r.name = "Wick";
    r.epithet = "Courier of the remembering road";
    r.function = RoleFunction::Protagonist;
    r.want = "Deliver the package";
    r.need = "Treat the road as a text instead of an obstacle";
    r.wound = "Sole survivor of a pile-up the road still replays";
    r.lie = "If I drive fast enough I never have to see it";
    r.verb = "drive";
    r.cost = "Reading the road requires slowing down; slowing down is how the road catches you";
    r.arc = {"flees the memory", "forced to read a dense imprint", "delivers while accepting the replay"};
    r.mechanical_expression = "Courier vehicle whose primary skill is reading memory density of the road";
    r.visual_signature = {"low wide chassis", "single bright canopy highlight", "forward barrels"};
    r.audio_signature = "engine note that changes with road memory density";
    r.canon_locks = {"two hull states", "forward weapons only", "no dialogue from Wick"};
    return r;
}

static RoleCard make_dispatcher() {
    RoleCard r;
    r.id = "role_dispatcher";
    r.name = "The Dispatcher";
    r.epithet = "Voice of the Highway Region";
    r.function = RoleFunction::Handler;
    r.want = "Keep the courier on a readable route";
    r.need = "Never be wrong";
    r.wound = "Cannot express doubt";
    r.lie = "The road is fully knowable from the dispatch booth";
    r.verb = "tell";
    r.cost = "Player can never argue with the handler";
    r.arc = {"procedural briefing", "warnings intensify", "final route confirmation"};
    r.mechanical_expression = "Fork arrows and rendezvous dispatch are diegetic presence";
    r.voice = VoiceSpec{
        "3-9 words",
        "road-sign imperative, no articles",
        "never uses first-person pronoun",
        {"I", "you", "we", "feel", "think"}
    };
    r.visual_signature = {"radio icon", "static burst", "arrow glyph"};
    r.audio_signature = "clipped radio squelch";
    r.canon_locks = {"no first-person pronouns", "sentence length 3-9 words"};
    return r;
}

static RoleCard make_rig() {
    RoleCard r;
    r.id = "role_rig";
    r.name = "The Rig";
    r.epithet = "Fuel-and-arms tender";
    r.function = RoleFunction::Ally;
    r.want = "Reach the rendezvous";
    r.need = "Nothing – it is a function";
    r.wound = "None";
    r.lie = "The upgrade is free";
    r.verb = "deliver";
    r.cost = "Docking makes the player predictable for a measurable window";
    r.arc = {"appears ahead", "dock window opens", "drives off if missed"};
    r.mechanical_expression = "Fixed-distance-key spawn; rear dock zone with documented tolerance";
    r.visual_signature = {"boxy tender silhouette", "rear dock lights", "fuel hose glyph"};
    r.audio_signature = "low diesel idle that rises on approach";
    r.canon_locks = {"fixed distance keys", "one line of dialogue with one changing word"};
    return r;
}

static EnemyCard make_enemy(std::string id, std::string name, std::string lesson,
                            std::string telegraph, std::string counter,
                            std::string failure, float coverage = 0.20f) {
    EnemyCard e;
    e.id = std::move(id);
    e.name = std::move(name);
    e.family = "highway_memory";
    e.lesson = std::move(lesson);
    e.verb = "threaten";
    e.telegraph = std::move(telegraph);
    e.counter = std::move(counter);
    e.failure_mode = std::move(failure);
    e.escalation_tiers = "speed, count";
    e.fair_play = {3, coverage, 18};
    e.silhouette = "vehicle profile";
    e.palette = "chrome and road-grey";
    e.audio_cue = "engine approach";
    e.lore_line = "Ordinary traffic the road remembers and endlessly re-drives";
    e.canon_locks = {"never exceeds fair-play budget"};
    return e;
}

static PlotCard make_overhead_plot() {
    PlotCard p;
    p.title = "The Overhead";
    p.logline = "Wick must drive a package across a road that remembers every crash while the road itself tries to replay the one that made him";
    p.tone_adjectives = {"loud", "chrome", "propulsive"};
    p.forbidden_tone = "nostalgic";

    p.five_rungs[0] = {"cross the first stretch", "road cars", "steer and shoot", "survive a road car"};
    p.five_rungs[1] = {"choose a fork", "wrong branch is worse", "read arrows", "commit to a side"};
    p.five_rungs[2] = {"enter water section", "hull transforms", "vehicle choice is removed", "survive slower hull"};
    p.five_rungs[3] = {"meet the Rig", "missed dock", "upgrade is not guaranteed", "continue with thin arsenal"};
    p.five_rungs[4] = {"final stretch at max rank", "combined enemy patterns", "full toolkit under pressure", "1-credit clear possible"};

    p.loop_rule = "Rungs 1-5 repeat at higher rank; escalation is pressure, not story revelation";
    p.setpiece_ladder = {
        "introduce road cars",
        "introduce fork choice",
        "force hull transformation",
        "open and close the Rig dock window",
        "spawn the Pile-Up pattern"
    };
    p.revelation_schedule = "Player learns the road is actively replaying memory; dramatized by the Mirror car and the final Pile-Up geometry";
    p.themes = {
        "What do you do with a place that will not forget the crash that made you?",
        "Is speed a way to read the road, or a way to refuse to read it?"
    };
    p.ending_contract = "A 1-credit clear must be possible; every death must have a readable cause attributable to a misread telegraph";
    p.canon_hooks = {
        "Highway Region actively replays dense crash memories",
        "Slowing down is both the cost of reading and the way the road catches you"
    };
    return p;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--list-imported") {
#ifdef NARRATIVE_HAS_IMPORTED_CARDS
        CanonLedger imported_ledger;
        NarrativeEngine imported_engine(std::move(imported_ledger));
        narrative_generated::add_to(imported_engine);
        std::cout << "=== Imported narrative artifact ===\n";
        std::cout << "  id: " << narrative_generated::artifact_id() << "\n";
        std::cout << "  title: " << narrative_generated::artifact_title() << "\n";
        std::cout << "  source sha256: " << narrative_generated::source_sha256() << "\n";
        std::cout << "  approved by: " << narrative_generated::approved_by() << "\n";
        std::cout << "  roles: " << imported_engine.roles().size() << "\n";
        std::cout << "  enemies: " << imported_engine.enemies().size() << "\n";
        std::cout << "  plot: " << (imported_engine.plot() ? "present" : "absent") << "\n";
        return 0;
#else
        std::cerr << "--list-imported requires NARRATIVE_IMPORTED_SOURCE at CMake configure time\n";
        return 2;
#endif
    }
    if (argc != 1) {
        std::cerr << "usage: narrative-cli [--list-imported]\n";
        return 64;
    }

    CanonLedger ledger;
    // In a real run we would load canon/WORLD_BIBLE.md
    ledger.established = {
        "My World is a planet that remembers",
        "The Highway Region is the only road that remembers every crash"
    };
    ledger.open_threads = {
        "Do other regions’ imprints interact with the Highway?",
        "Is there a cost to permanently altering an imprint?"
    };

    NarrativeEngine engine(std::move(ledger));

    engine.add_role(make_wick());
    engine.add_role(make_dispatcher());
    engine.add_role(make_rig());

    engine.add_enemy(make_enemy("enemy_road_car", "Road Car",
        "Read lateral threats early",
        "Slow lateral drift into lane", "Steer or shoot",
        "Rear-ended by unseen traffic"));
    engine.add_enemy(make_enemy("enemy_armored", "Armored Car",
        "Not every threat can be removed",
        "Distinct plate silhouette, no drift", "Go around it",
        "Emptying guns while lane closes", 0.30f));
    engine.add_enemy(make_enemy("enemy_limo", "Limousine",
        "Commit early",
        "Length visible before arrival", "Commit early",
        "Trapped against shoulder"));
    engine.add_enemy(make_enemy("enemy_bikes", "Motorcycle Gang",
        "Crowd management",
        "Engine audio ramp before appear", "Oil or thread",
        "Panic-steer into group"));
    engine.add_enemy(make_enemy("enemy_heli", "Helicopter",
        "Behind is also a direction",
        "Rotor audio from rear + shadow", "Smoke or outrun",
        "Forgetting the rear", 0.25f));
    engine.add_enemy(make_enemy("enemy_boat", "Boat",
        "Hull mismatch is a threat",
        "Wake trail", "Oil or route discipline",
        "Trying to outrun in slower hull"));
    engine.add_enemy(make_enemy("enemy_mirror", "Mirror Car",
        "Your own verb, wrongly",
        "Appears in rear-view driving your last ten seconds", "Change path",
        "Collision with own past trajectory"));
    engine.add_enemy(make_enemy("enemy_toll", "Toll",
        "Stopping is a cost",
        "Barrier visible early, opens only on slow approach", "Slow deliberately",
        "Road catches you while waiting"));

    engine.set_plot(make_overhead_plot());

    GenerationReport report = engine.generate_report("nostalgic");

    // ---- Output contract (the five required sections) ----
    std::cout << "=== Deliverables ===\n";
    for (const auto& d : report.deliverables) {
        std::cout << "  - " << d << "\n";
    }

    std::cout << "\n=== Checks performed ===\n";
    for (const auto& c : report.checks) {
        std::cout << "  " << c.index << ". " << c.name
                  << " — " << (c.passed ? "PASS" : "FAIL")
                  << " — " << c.reason << "\n";
    }

    std::cout << "\n=== Canon ledger delta ===\n";
    std::cout << report.canon_delta;

    std::cout << "\n=== Open threads ===\n";
    for (const auto& t : report.open_threads) {
        std::cout << "  - " << t << "\n";
    }

    std::cout << "\n=== What is still not written ===\n";
    if (report.still_not_written.empty()) {
        std::cout << "  (nothing – skeleton is complete for Title #10)\n";
    } else {
        for (const auto& s : report.still_not_written) {
            std::cout << "  - " << s << "\n";
        }
    }

    return 0;
}
