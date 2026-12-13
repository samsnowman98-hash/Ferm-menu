#pragma once

#include <Geode/Geode.hpp>
#include <algorithm>
#include <cmath>
#include <functional>

using namespace geode::prelude;

class ModState {
public:
    bool speedhackEnabled = false;
    float speedhackValue = 1.000f;
    bool speedhackOnlyGame = true;
    bool speedhackMusic = true;
    bool showSpeedhackButton = true;
    bool rotateFixEnabled = true;

    // Не сохраняется — текущее состояние открытого меню
    bool menuOpen = false;

    std::function<void()> onStateChanged;

    static ModState& get() {
        static ModState instance;
        return instance;
    }

    void load() {
        auto* mod = Mod::get();
        speedhackEnabled = mod->getSavedValue<bool>("sh_enabled", false);
        speedhackValue = std::clamp(mod->getSavedValue<float>("sh_value", 1.000f), 0.001f, 10.000f);
        speedhackOnlyGame = mod->getSavedValue<bool>("sh_only_game", true);
        speedhackMusic = mod->getSavedValue<bool>("sh_music", true);
        showSpeedhackButton = mod->getSavedValue<bool>("sh_btn", true);
        rotateFixEnabled = mod->getSavedValue<bool>("rotate_fix", true);
    }

    void save() const {
        auto* mod = Mod::get();
        mod->setSavedValue("sh_enabled", speedhackEnabled);
        mod->setSavedValue("sh_value", speedhackValue);
        mod->setSavedValue("sh_only_game", speedhackOnlyGame);
        mod->setSavedValue("sh_music", speedhackMusic);
        mod->setSavedValue("sh_btn", showSpeedhackButton);
        mod->setSavedValue("rotate_fix", rotateFixEnabled);
    }

    void notify() {
        save();
        if (onStateChanged) {
            onStateChanged();
        }
    }

    void setSpeedhackEnabled(bool value) {
        speedhackEnabled = value;
        notify();
    }

    void setSpeedhackValue(float value) {
        value = std::clamp(value, 0.001f, 10.000f);
        speedhackValue = std::round(value * 1000.0f) / 1000.0f;
        notify();
    }

    void setSpeedhackOnlyGame(bool value) {
        speedhackOnlyGame = value;
        notify();
    }

    void setSpeedhackMusic(bool value) {
        speedhackMusic = value;
        notify();
    }

    void setShowSpeedhackButton(bool value) {
        showSpeedhackButton = value;
        notify();
    }

    void setRotateFixEnabled(bool value) {
        rotateFixEnabled = value;
        notify();
    }
};
