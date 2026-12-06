// Minimal dependency-free tests. Exit code 0 = all passed.
#include <cstdio>

#include "anticheat/anticheat.h"

using std::chrono::milliseconds;
static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL line %d: %s\n", __LINE__, #cond); ++failures; } } while (0)

int main() {
    AntiCheat ac;

    ac.start();  // human-like: 250-450 ms reactions
    auto t = Clock::now();
    for (int ms : {250, 310, 450}) { ac.onSpawn(t); ac.onClick(t + milliseconds(ms), 0, 0, true); }
    Report human = ac.report();
    CHECK(!human.suspicious);
    CHECK(human.avgReactionMs > 300 && human.avgReactionMs < 340);

    ac.start();  // bot-like: near-instant hit
    ac.onSpawn(t); ac.onClick(t + milliseconds(30), 0, 0, true);
    Report bot = ac.report();
    CHECK(bot.suspicious);
    CHECK(bot.flags.size() == 1);

    ac.start();  // state must reset between rounds, and misses must not count as reactions
    ac.onSpawn(t); ac.onClick(t + milliseconds(5), 0, 0, false);
    CHECK(!ac.report().suspicious);

    std::printf(failures ? "%d test(s) failed\n" : "all tests passed\n", failures);
    return failures ? 1 : 0;
}
