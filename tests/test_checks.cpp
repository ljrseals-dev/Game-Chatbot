#include "narrative/checks.hpp"
#include "narrative/types.hpp"

#include <cassert>
#include <iostream>

using namespace narrative;

static void test_function_check() {
    RoleCard r;
    r.id = "r1";
    r.function = RoleFunction::Protagonist;
    r.verb = "drive";
    auto result = check_function({&r, 1});
    assert(result.passed);
    std::cout << "test_function_check PASS\n";
}

static void test_curriculum_requires_five() {
    std::vector<EnemyCard> few;
    for (int i = 0; i < 3; ++i) {
        EnemyCard e;
        e.id = "e" + std::to_string(i);
        e.lesson = "lesson" + std::to_string(i);
        e.telegraph = "t";
        e.fair_play.min_reaction_window_frames = 12;
        few.push_back(e);
    }
    auto result = check_curriculum(few);
    assert(!result.passed);
    std::cout << "test_curriculum_requires_five PASS\n";
}

static void test_fair_play_ceiling() {
    EnemyCard e;
    e.id = "bad";
    e.lesson = "x";
    e.telegraph = "t";
    e.fair_play.max_screen_coverage = 0.55f;
    e.fair_play.min_reaction_window_frames = 12;
    auto result = check_fair_play({&e, 1});
    assert(!result.passed);
    std::cout << "test_fair_play_ceiling PASS\n";
}

static void test_ending_rejects_mood() {
    PlotCard p;
    p.ending_contract = "The player feels closure";
    auto result = check_ending(p);
    assert(!result.passed);
    std::cout << "test_ending_rejects_mood PASS\n";
}

static void test_originality_blocks_ip() {
    std::vector<std::string> nouns = {"The Interceptor", "Wick"};
    auto result = check_originality(nouns);
    assert(!result.passed);
    std::cout << "test_originality_blocks_ip PASS\n";
}

int main() {
    test_function_check();
    test_curriculum_requires_five();
    test_fair_play_ceiling();
    test_ending_rejects_mood();
    test_originality_blocks_ip();
    std::cout << "All narrative checks tests passed.\n";
    return 0;
}
