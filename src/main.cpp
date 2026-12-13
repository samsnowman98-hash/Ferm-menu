#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "state/ModState.hpp"
#include "ui/OverlayController.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
    ModState::get().load();
}

class $modify(FermInitMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        OverlayController::get();
        return true;
    }
};
