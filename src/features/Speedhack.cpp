#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <algorithm>
#include "../state/ModState.hpp"

using namespace geode::prelude;

namespace {
    void updateAudioPitch(float speed, bool syncMusic) {
        auto* audio = FMODAudioEngine::sharedEngine();
        if (!audio) return;

        float targetPitch = syncMusic ? std::clamp(speed, 0.05f, 10.0f) : 1.0f;

        if (audio->m_backgroundMusicChannel) {
            audio->m_backgroundMusicChannel->setPitch(targetPitch);
        }
    }
}

class $modify(FermSpeedhackScheduler, CCScheduler) {
    void update(float dt) {
        auto& state = ModState::get();

        if (state.speedhackEnabled) {
            float speed = state.speedhackValue;
            updateAudioPitch(speed, state.speedhackMusic);
            CCScheduler::update(dt * speed);
        } else {
            static bool wasEnabled = false;
            if (wasEnabled) {
                updateAudioPitch(1.0f, true);
                wasEnabled = false;
            }
            CCScheduler::update(dt);
            return;
        }

        // Отмечаем, что спидхак был активен, чтобы вернуть pitch = 1.0 при выключении
        // (выполняется только когда speedhackEnabled == true)
        if (state.speedhackEnabled) {
            // Сброс pitch гарантирован выше при следующем кадре после выключения
            auto* audio = FMODAudioEngine::sharedEngine();
            if (audio && audio->m_backgroundMusicChannel && !state.speedhackMusic) {
                audio->m_backgroundMusicChannel->setPitch(1.0f);
            }
        }
    }
};
