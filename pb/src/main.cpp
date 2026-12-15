// Predictive Input Buffer - recreated for Geode 6 / Geometry Dash 2.2091
//
// Features
//  1. Orb press buffer : a click made up to N frames BEFORE touching an orb
//                        is remembered and applied when the orb is touched.
//  2. Wave release buf : a very short wave tap (press+release within N frames)
//                        keeps the button pressed until N frames have passed,
//                        then the release is applied, so the tap is not lost.

#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

namespace {
    // GD runs at 240 physics steps per second by default => 4 steps per 60 FPS frame.
    constexpr int STEPS_PER_FRAME = 4;

    struct PlayerInput {
        bool hasPress = false;       // a jump click is "recent" and may still be used by an orb
        int pressStep = 0;           // step in which the click happened
        bool pendingRelease = false; // a wave release is being delayed
        int releaseStep = 0;         // step in which the delayed release is applied

        void reset() { *this = PlayerInput{}; }
    };

    PlayerInput g_input[2]; // [0] = player 1, [1] = player 2

    bool modEnabled() {
        return Mod::get()->getSettingValue<bool>("enabled");
    }
    int pressWindow() {
        return static_cast<int>(Mod::get()->getSettingValue<int64_t>("press-frames")) * STEPS_PER_FRAME;
    }
    int waveWindow() {
        return static_cast<int>(Mod::get()->getSettingValue<int64_t>("wave-frames")) * STEPS_PER_FRAME;
    }
    void resetAll() {
        g_input[0].reset();
        g_input[1].reset();
    }
}

class $modify(PBGameLayer, GJBaseGameLayer) {
    // Every click / release goes through here.
    void handleButton(bool down, int button, bool isPlayer1) {
        // Only the normal jump button, only inside a level (not the editor).
        if (!modEnabled() || button != 1 || !PlayLayer::get()) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }

        auto& in = g_input[isPlayer1 ? 0 : 1];
        PlayerObject* player = isPlayer1 ? m_player1 : m_player2;

        if (down) {
            in.hasPress = true;
            in.pressStep = m_currentStep;
            in.pendingRelease = false;
        }
        else {
            bool isWave = player && player->m_isDart;
            int held = m_currentStep - in.pressStep;

            if (isWave && in.hasPress &&
                Mod::get()->getSettingValue<bool>("wave-buffer") &&
                held < waveWindow()) {
                // Too short: postpone the release until the minimum hold has passed.
                in.pendingRelease = true;
                in.releaseStep = in.pressStep + waveWindow();
                return;
            }
            // Normal release: the click is no longer "recent" for orbs either.
            // (A normal orb click keeps its window, see playerTouchedRing.)
        }

        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    // Apply delayed wave releases before the physics of this tick runs.
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (modEnabled()) {
            for (int i = 0; i < 2; i++) {
                auto& in = g_input[i];
                if (in.pendingRelease && m_currentStep >= in.releaseStep) {
                    in.pendingRelease = false;
                    GJBaseGameLayer::handleButton(false, 1, i == 0);
                }
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }

    // Called when a player touches an orb.
    void playerTouchedRing(PlayerObject* player, RingObject* ring) {
        if (modEnabled() && PlayLayer::get() &&
            Mod::get()->getSettingValue<bool>("press-buffer") && player) {

            auto& in = g_input[player == m_player1 ? 0 : 1];
            int age = m_currentStep - in.pressStep;

            // Recent click that has not been spent on an orb yet -> arm the jump buffer
            // so the orb fires now, as if the click had happened this step.
            if (in.hasPress && age >= 0 && age <= pressWindow() &&
                !player->m_ringJumpedSincePress) {
                player->m_jumpBuffered = true;
            }
        }
        GJBaseGameLayer::playerTouchedRing(player, ring);
    }
};

// Clear all buffered state whenever the attempt restarts or the level is left.
class $modify(PBPlayLayer, PlayLayer) {
    void resetLevel() {
        resetAll();
        PlayLayer::resetLevel();
    }
    void onQuit() {
        resetAll();
        PlayLayer::onQuit();
    }
};
