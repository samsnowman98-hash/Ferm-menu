#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/OverlayManager.hpp>
#include "../state/ModState.hpp"
#include "DraggableButton.hpp"
#include "ModMenuOverlay.hpp"

using namespace geode::prelude;

class OverlayController : public CCNode {
protected:
    DraggableButton* m_menuBtn = nullptr;
    DraggableButton* m_shBtn = nullptr;
    ModMenuOverlay* m_menuOverlay = nullptr;
    bool m_menuOpen = false;

    bool init() override {
        if (!CCNode::init()) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        m_menuBtn = DraggableButton::create(
            "FM",
            {36.f, 36.f},
            "menu_btn",
            {30.f, win.height - 46.f},
            [this]() { this->toggleMenu(); }
        );
        this->addChild(m_menuBtn, 10);

        m_shBtn = DraggableButton::create(
            "SH",
            {36.f, 28.f},
            "sh_btn",
            {30.f, win.height - 90.f},
            []() {
                auto& st = ModState::get();
                st.setSpeedhackEnabled(!st.speedhackEnabled);
            }
        );
        this->addChild(m_shBtn, 10);

        m_menuOverlay = ModMenuOverlay::create([this]() { this->setMenuOpen(false); });
        m_menuOverlay->setVisible(false);
        this->addChild(m_menuOverlay, 20);

        ModState::get().onStateChanged = [this]() {
            this->syncVisuals();
        };

        this->syncVisuals();
        this->scheduleUpdate();
        return true;
    }

public:
    static OverlayController* get() {
        static OverlayController* instance = nullptr;
        if (!instance) {
            instance = new OverlayController();
            if (instance && instance->init()) {
                instance->autorelease();
                OverlayManager::get()->addChild(instance, 1000);
            } else {
                CC_SAFE_DELETE(instance);
            }
        }
        return instance;
    }

    void setMenuOpen(bool open) {
        m_menuOpen = open;
        ModState::get().menuOpen = open;
        if (m_menuOverlay) {
            m_menuOverlay->setVisible(open);
            if (open) {
                m_menuOverlay->onShow();
            } else {
                m_menuOverlay->onHide();
            }
        }
    }

    void toggleMenu() {
        setMenuOpen(!m_menuOpen);
    }

    void syncVisuals() {
