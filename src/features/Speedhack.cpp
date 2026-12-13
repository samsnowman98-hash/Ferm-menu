#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <algorithm>
#include "../state/ModState.hpp"

using namespace geode::prelude;

namespace {
    void updateAudioPitch(float speed, bool syncMusic) {
        auto* audio = FMODAudioEngine::sharedEngine();
        if (!audio || !audio->m_backgroundMusicChannel) return;

        float targetPitch = syncMusic ? std::clamp(speed, 0.05f, 10.0f) : 1.0f;
        audio->m_backgroundMusicChannel->setPitch(targetPitch);
    }

    bool shouldApplySpeedhack(ModState const& state) {
        if (!state.speedhackEnabled) return false;

        // На открытое Ferm Menu спидхак никогда не действует
        if (state.menuOpen) return false;

        if (state.speedhackOnlyGame) {
            auto* scene = CCDirector::sharedDirector()->getRunningScene();
            bool inTransition = typeinfo_cast<CCTransitionScene*>(scene) != nullptr;
            auto* pl = PlayLayer::get();
            bool inGameplay = (pl != nullptr) && !pl->m_isPaused && !pl->m_hasCompletedLevel && !inTransition;
            return inGameplay;
        }

        return true;
    }
}

class $modify(FermSpeedhackScheduler, CCScheduler) {
    void update(float dt) {
        static bool s_wasApplied = false;
        auto& state = ModState::get();

        if (shouldApplySpeedhack(state)) {
            s_wasApplied = true;
            float speed = state.speedhackValue;
            updateAudioPitch(speed, state.speedhackMusic);
            CCScheduler::update(dt * speed);
        } else {
            if (s_wasApplied) {
                updateAudioPitch(1.0f, true);
                s_wasApplied = false;
            }
            CCScheduler::update(dt);
        }
    }
};
