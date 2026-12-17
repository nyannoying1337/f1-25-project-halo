// Host tests for src/look_back.hpp: which HUD parts are hidden, and what is written when.
// Build and run: tests/run_tests.sh.
#include "../src/look_back.hpp"

#include <cstdio>
#include <map>
#include <string>

static int g_fail = 0, g_pass = 0;
#define CHECK(cond)                                                                                                    \
    do {                                                                                                               \
        if (cond)                                                                                                      \
            ++g_pass;                                                                                                  \
        else {                                                                                                         \
            ++g_fail;                                                                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                \
        }                                                                                                              \
    } while (0)

int main()
{
    using namespace lb;
    // the hashes as the game had them on 1.0.145
    CHECK(camera_hash("podoff_reverse") == 0x42c8f09e && camera_hash("podoffset") == 0x75354a8f && camera_hash("cockpit") == 0xd2adcab2);
    CHECK(rear_camera(camera_hash("pod_reverse")) && rear_camera(0x42c8f09e));
    CHECK(rear_camera(0x4f6c0eb5) && rear_camera(0x6d30dce3)); // wing_reverse, pod_reverse
    CHECK(turned_back(true, 3.14159f) && turned_back(true, -3.14159f) && turned_back(true, 2.5f));
    CHECK(!turned_back(true, 0.f) && !turned_back(true, 1.5708f) && !turned_back(true, 4.7124f) && !turned_back(false, 3.14159f));
    CHECK(!rear_camera(0) && !rear_camera(0x75354a8f) && !rear_camera(0xd2adcab2) && !rear_camera(camera_hash("pod")));

    std::map<std::string, bool> hud;
    bool accept = true;
    auto set = [&](const char *leaf, bool v) {
        if (accept)
            hud[leaf] = v;
        return accept;
    };
    std::array<bool, PARTS> none{}, all{}, two{};
    all.fill(true);
    two[TOWER] = two[CAR] = true;

    Hider h;
    // off, or on and never looking back: the HUD is never touched, also not by the refresh
    for (double t = 0; t < 10; t += 0.5)
        CHECK(h.update(t, true, none, set) == 0 && h.update(t, false, all, set) == 0);
    CHECK(hud.empty());
    // looking back hides the chosen parts only, with one write each
    CHECK(h.update(10.1, true, two, set) == 2);
    CHECK(hud.size() == 2 && hud[kLeaf[TOWER]] && hud[kLeaf[CAR]]);
    CHECK(h.update(10.2, true, two, set) == 0);
    // looking forward shows them again
    CHECK(h.update(10.3, false, two, set) == 2);
    CHECK(!hud[kLeaf[TOWER]] && !hud[kLeaf[CAR]]);
    // a write the queue refuses is tried again: no part may stay hidden
    CHECK(h.update(10.4, true, two, set) == 2);
    accept = false;
    CHECK(h.update(10.5, false, two, set) == 0 && hud[kLeaf[TOWER]]);
    accept = true;
    CHECK(h.update(10.6, false, two, set) == 2 && !hud[kLeaf[TOWER]] && !hud[kLeaf[CAR]]);
    // the option is turned off while looking back
    CHECK(h.update(10.7, true, two, set) == 2 && hud[kLeaf[TOWER]]);
    CHECK(h.update(10.8, true, none, set) == 2 && !hud[kLeaf[TOWER]]);
    // the refresh writes what was ever used, and nothing else
    CHECK(h.update(13.0, false, all, set) == 2 && hud.size() == 2);
    CHECK(h.update(13.1, true, all, set) == PARTS && hud.size() == PARTS);

    std::printf("look back: %d checks ok, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
