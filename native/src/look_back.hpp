// look_back.hpp - hides parts of the HUD while the player looks back (0.3.0).
//
// The game shows the rear view through a camera of its own: Game_Camera_SetForViewport makes it the first viewport's
// camera when the Look Back button goes down, and the camera before it when the button is let go. The two rear cameras
// are named pod_reverse and podoff_reverse.
// Every HUD element's template has a switch (tools/native/look_back.py): visible = not view_model_data.hud_rv_<part>.
// This file says which parts' leaves are on. A leaf is first written when its part is first hidden: with the option
// off nothing is ever written and the HUD is the game's own.
// Header-only and free of game or Windows headers: tests/test_look_back.cpp runs it on the host.
#pragma once

#include <array>
#include <cstddef>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace lb {

// keep in step with PARTS in tools/native/look_back.py; car and turbo are switches in the HUD elements of the addons
// Terminal Damage (Car Status) and Spool Up (turbo gauge)
enum Part { DIAL, TOWER, LAP, MAP, MFD, MIRROR, MSG, CAR, TURBO, PARTS };
constexpr std::array<const char *, PARTS> kLeaf = {
    "view_model_data.hud_rv_dial", "view_model_data.hud_rv_tower", "view_model_data.hud_rv_lap",
    "view_model_data.hud_rv_map",  "view_model_data.hud_rv_mfd",   "view_model_data.hud_rv_mirror",
    "view_model_data.hud_rv_msg",  "view_model_data.hud_rv_car",   "view_model_data.hud_rv_turbo"};

// The game knows a camera by the djb2 hash of its name in lower case.
constexpr uint32_t camera_hash(std::string_view name)
{
    uint32_t h = 5381;
    for (char c : name)
        h = h * 33 + uint8_t(c);
    return h;
}
// The onboard views switch to one of these while Look Back is held: the rear T-cam, the offset one, the wing's.
constexpr bool rear_camera(uint32_t hash)
{
    return hash == camera_hash("pod_reverse") || hash == camera_hash("podoff_reverse") || hash == camera_hash("wing_reverse");
}

// The chase views keep their camera and turn it with the free look: straight back is a yaw of pi. Back is within 45
// degrees of that. follows: the free look goes where the stick points, as in the chase views (the cockpit's only pans).
inline bool turned_back(bool follows, float yaw) { return follows && std::cos(yaw) < -0.707f; }

class Hider {
public:
    static constexpr double kRefresh = 2.0; // s: the game can rebuild its view model

    // rear: the rear camera is shown. on: the options, all false while the feature is off.
    // set(leaf, value) -> the write was queued. Returns the number of writes.
    template <class Set> int update(double now, bool rear, const std::array<bool, PARTS> &on, Set &&set)
    {
        const bool again = now - refreshed_ >= kRefresh || now < refreshed_;
        if (again)
            refreshed_ = now;
        int n = 0;
        for (size_t i = 0; i < PARTS; ++i) {
            const bool want = rear && on[i];
            if (!want && !used_[i])
                continue;
            if (want == sent_[i] && used_[i] && !again)
                continue;
            if (!set(kLeaf[i], want)) // not queued: next frame again
                continue;
            used_[i] = true;
            sent_[i] = want;
            ++n;
        }
        return n;
    }

private:
    std::array<bool, PARTS> used_{}, sent_{};
    double refreshed_ = 0;
};

} // namespace lb
