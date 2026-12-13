#pragma once

#include <Geode/Geode.hpp>
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>

using namespace geode::prelude;

class DraggableButton : public CCLayer {
protected:
    std::string m_saveKey;
    std::function<void()> m_callback;
    CCLayerGradient* m_bg = nullptr;
    CCLayerColor* m_border = nullptr;
    CCLabelBMFont* m_label = nullptr;

    CCPoint m_touchStart = {0.f, 0.f};
    CCPoint m_nodeStart = {0.f, 0.f};
    bool m_dragging = false;

    bool init(
        std::string const& text,
        CCSize const& size,
        std::string const& saveKey,
        CCPoint const& defaultPos,
        std::function<void()> callback
    ) {
        if (!CCLayer::init()) return false;

        m_saveKey = saveKey;
        m_callback = std::move(callback);

        this->ignoreAnchorPointForPosition(false);
        this->setAnchorPoint({0.5f, 0.5f});
        this->setContentSize(size);
        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-512);
        this->setTouchEnabled(true);

        m_border = CCLayerColor::create(ccc4(150, 158, 172, 235), size.width, size.height);
        m_border->ignoreAnchorPointForPosition(false);
        m_border->setAnchorPoint({0.5f, 0.5f});
        m_border->setPosition(size / 2);
        this->addChild(m_border);

        m_bg = CCLayerGradient::create(
            ccc4(248, 250, 252, 240),
            ccc4(204, 210, 220, 240),
            {0.2f, -1.0f}
        );
        m_bg->setContentSize({size.width - 3.f, size.height - 3.f});
        m_bg->ignoreAnchorPointForPosition(false);
        m_bg->setAnchorPoint({0.5f, 0.5f});
        m_bg->setPosition(size / 2);
        this->addChild(m_bg);

        m_label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        m_label->setColor(ccc3(42, 48, 58));
        m_label->setScale(std::min(0.45f, (size.width - 10.f) / std::max(m_label->getContentSize().width, 1.f)));
        m_label->setPosition(size / 2);
        this->addChild(m_label);

        auto* mod = Mod::get();
        float x = mod->getSavedValue<float>(m_saveKey + "_x", defaultPos.x);
        float y = mod->getSavedValue<float>(m_saveKey + "_y", defaultPos.y);
        this->setPosition(clampToScreen({x, y}));

        return true;
    }

    CCPoint clampToScreen(CCPoint pos) {
        auto win = CCDirector::sharedDirector()->getWinSize();
        float hw = m_obContentSize.width * 0.5f + 4.f;
        float hh = m_obContentSize.height * 0.5f + 4.f;
        pos.x = std::clamp(pos.x, hw, std::max(hw, win.width - hw));
        pos.y = std::clamp(pos.y, hh, std::max(hh, win.height - hh));
        return pos;
    }

public:
    static DraggableButton* create(
        std::string const& text,
        CCSize const& size,
        std::string const& saveKey,
        CCPoint const& defaultPos,
        std::function<void()> callback
    ) {
        auto* ret = new DraggableButton();
        if (ret && ret->init(text, size, saveKey, defaultPos, std::move(callback))) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void registerWithTouchDispatcher() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -512, true);
    }

    void setVisualActive(bool active) {
        if (!m_bg || !m_border || !m_label) return;
        if (active) {
            m_border->setColor(ccc3(95, 118, 148));
            m_bg->setStartColor(ccc3(226, 238, 252));
            m_bg->setEndColor(ccc3(178, 198, 224));
            m_label->setColor(ccc3(24, 42, 68));
        } else {
            m_border->setColor(ccc3(150, 158, 172));
            m_bg->setStartColor(ccc3(248, 250, 252));
            m_bg->setEndColor(ccc3(204, 210, 220));
            m_label->setColor(ccc3(42, 48, 58));
        }
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (!this->isVisible()) return false;
        CCPoint local = this->convertToNodeSpace(touch->getLocation());
        CCRect bounds(0.f, 0.f, m_obContentSize.width, m_obContentSize.height);
        if (!bounds.containsPoint(local)) return false;

        m_touchStart = touch->getLocation();
        m_nodeStart = this->getPosition();
        m_dragging = false;
        this->setScale(0.94f);
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        CCPoint delta = touch->getLocation() - m_touchStart;
        if (!m_dragging && std::hypot(delta.x, delta.y) > 7.0f) {
            m_dragging = true;
        }
        if (m_dragging) {
            this->setPosition(clampToScreen(m_nodeStart + delta));
        }
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        this->setScale(1.0f);
        if (m_dragging) {
            auto* mod = Mod::get();
            mod->setSavedValue(m_saveKey + "_x", this->getPositionX());
            mod->setSavedValue(m_saveKey + "_y", this->getPositionY());
        } else if (m_callback) {
            m_callback();
        }
        m_dragging = false;
    }

    void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
        this->setScale(1.0f);
        m_dragging = false;
    }
};
