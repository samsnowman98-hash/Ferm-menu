#pragma once

#include <Geode/Geode.hpp>
#include <cstdlib>
#include <cstdio>
#include <functional>
#include <string>
#include "../state/ModState.hpp"

using namespace geode::prelude;

class ModMenuOverlay : public CCLayer, public TextInputDelegate {
protected:
    enum class Tab { Speedhack = 0, Gameplay = 1, Bot = 2 };

    Tab m_currentTab = Tab::Speedhack;
    CCNode* m_panel = nullptr;
    CCNode* m_tabContents[3] = {nullptr, nullptr, nullptr};
    CCLayerGradient* m_tabBgs[3] = {nullptr, nullptr, nullptr};

    CCLabelBMFont* m_shToggleLabel = nullptr;
    CCLayerGradient* m_shToggleBg = nullptr;

    CCLabelBMFont* m_shOnlyGameLabel = nullptr;
    CCLayerGradient* m_shOnlyGameBg = nullptr;

    CCLabelBMFont* m_shMusicLabel = nullptr;
    CCLayerGradient* m_shMusicBg = nullptr;

    CCLabelBMFont* m_shBtnLabel = nullptr;
    CCLayerGradient* m_shBtnBg = nullptr;

    CCLabelBMFont* m_rotFixLabel = nullptr;
    CCLayerGradient* m_rotFixBg = nullptr;

    CCTextInputNode* m_speedInput = nullptr;
    CCNode* m_inputHitBox = nullptr;
    bool m_updatingInput = false;

    std::function<void()> m_onCollapse;

    static std::string formatSpeed(float value) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.3f", value);
        return std::string(buf);
    }

    CCMenuItemSpriteExtra* makePillButton(
        std::string const& text,
        CCSize const& size,
        SEL_MenuHandler selector,
        CCLayerGradient** outBg = nullptr,
        CCLabelBMFont** outLabel = nullptr
    ) {
        auto* container = CCNode::create();
        container->setContentSize(size);

        auto* border = CCLayerColor::create(ccc4(152, 160, 174, 255), size.width, size.height);
        border->ignoreAnchorPointForPosition(false);
        border->setAnchorPoint({0.5f, 0.5f});
        border->setPosition(size / 2);
        container->addChild(border);

        auto* bg = CCLayerGradient::create(
            ccc4(248, 250, 253, 255),
            ccc4(212, 218, 228, 255),
            {0.f, -1.f}
        );
        bg->setContentSize({size.width - 2.f, size.height - 2.f});
        bg->ignoreAnchorPointForPosition(false);
        bg->setAnchorPoint({0.5f, 0.5f});
        bg->setPosition(size / 2);
        container->addChild(bg);

        auto* lbl = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        lbl->setColor(ccc3(44, 50, 60));
        lbl->setScale(std::min(0.36f, (size.width - 10.f) / std::max(lbl->getContentSize().width, 1.f)));
        lbl->setPosition(size / 2);
        container->addChild(lbl);

        if (outBg) *outBg = bg;
        if (outLabel) *outLabel = lbl;

        return CCMenuItemSpriteExtra::create(container, this, selector);
    }

    void styleToggle(CCLayerGradient* bg, CCLabelBMFont* lbl, bool on) {
        if (!bg || !lbl) return;
        lbl->setString(on ? "ON" : "OFF");
        if (on) {
            bg->setStartColor(ccc3(212, 232, 252));
            bg->setEndColor(ccc3(164, 192, 224));
            lbl->setColor(ccc3(22, 46, 78));
        } else {
            bg->setStartColor(ccc3(244, 246, 249));
            bg->setEndColor(ccc3(214, 219, 228));
            lbl->setColor(ccc3(88, 96, 108));
        }
    }

    void addToggleRow(
        CCNode* parent,
        CCMenu* menu,
        float y,
        std::string const& title,
        SEL_MenuHandler selector,
        CCLayerGradient** outBg,
        CCLabelBMFont** outLabel
    ) {
        auto* card = CCLayerGradient::create(
            ccc4(250, 251, 253, 230),
            ccc4(232, 236, 242, 230),
            {0.f, -1.f}
        );
        card->setContentSize({308.f, 28.f});
        card->ignoreAnchorPointForPosition(false);
        card->setAnchorPoint({0.5f, 0.5f});
        card->setPosition({170.f, y});
        parent->addChild(card);

        auto* lbl = CCLabelBMFont::create(title.c_str(), "bigFont.fnt");
        lbl->setColor(ccc3(48, 54, 64));
        lbl->setAnchorPoint({0.f, 0.5f});
        lbl->setScale(0.35f);
        lbl->setPosition({26.f, y});
        parent->addChild(lbl);

        auto* btn = makePillButton("OFF", {54.f, 21.f}, selector, outBg, outLabel);
        btn->setPosition({288.f, y});
        menu->addChild(btn);
    }

    bool init(std::function<void()> onCollapse) {
        if (!CCLayer::init()) return false;

        m_onCollapse = std::move(onCollapse);
        auto win = CCDirector::sharedDirector()->getWinSize();

        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-500);
        this->setTouchEnabled(true);

        auto* dim = CCLayerColor::create(ccc4(18, 22, 28, 135), win.width, win.height);
        this->addChild(dim);

        const CCSize panelSize = {340.f, 268.f};
        m_panel = CCNode::create();
        m_panel->setContentSize(panelSize);
        m_panel->ignoreAnchorPointForPosition(false);
        m_panel->setAnchorPoint({0.5f, 0.5f});
        m_panel->setPosition(win / 2);
        this->addChild(m_panel);

        auto* outerBorder = CCLayerColor::create(ccc4(148, 156, 170, 255), panelSize.width + 4.f, panelSize.height + 4.f);
        outerBorder->ignoreAnchorPointForPosition(false);
        outerBorder->setAnchorPoint({0.5f, 0.5f});
        outerBorder->setPosition(panelSize / 2);
        m_panel->addChild(outerBorder);

        auto* bg = CCLayerGradient::create(
            ccc4(246, 248, 251, 255),
            ccc4(204, 210, 220, 255),
            {0.15f, -1.0f}
        );
        bg->setContentSize(panelSize);
        bg->ignoreAnchorPointForPosition(false);
        bg->setAnchorPoint({0.5f, 0.5f});
        bg->setPosition(panelSize / 2);
        m_panel->addChild(bg);

        auto* header = CCLayerGradient::create(
            ccc4(232, 236, 243, 255),
            ccc4(206, 212, 222, 255),
            {0.f, -1.f}
        );
        header->setContentSize({panelSize.width, 34.f});
        header->ignoreAnchorPointForPosition(false);
        header->setAnchorPoint({0.5f, 1.f});
        header->setPosition({panelSize.width / 2, panelSize.height});
        m_panel->addChild(header);

        auto* title = CCLabelBMFont::create("Ferm Menu", "bigFont.fnt");
        title->setColor(ccc3(38, 44, 54));
        title->setAnchorPoint({0.f, 0.5f});
        title->setScale(0.48f);
        title->setPosition({14.f, panelSize.height - 17.f});
        m_panel->addChild(title);

        auto* topMenu = CCMenu::create();
        topMenu->setPosition({0.f, 0.f});
        topMenu->setTouchPriority(-501);
        m_panel->addChild(topMenu, 5);

        auto* collapseBtn = makePillButton("-", {26.f, 22.f}, menu_selector(ModMenuOverlay::onCollapsePressed));
        collapseBtn->setPosition({panelSize.width - 22.f, panelSize.height - 17.f});
        topMenu->addChild(collapseBtn);

        const char* tabNames[3] = {"Speedhack", "Gameplay", "Bot"};
        for (int i = 0; i < 3; ++i) {
            auto* tabBtn = makePillButton(
                tabNames[i],
                {98.f, 24.f},
                menu_selector(ModMenuOverlay::onTabPressed),
                &m_tabBgs[i]
            );
            tabBtn->setTag(i);
            tabBtn->setPosition({66.f + i * 104.f, panelSize.height - 52.f});
            topMenu->addChild(tabBtn);

            m_tabContents[i] = CCNode::create();
            m_tabContents[i]->setContentSize(panelSize);
            m_panel->addChild(m_tabContents[i], 2);
        }

        buildSpeedhackTab();
        buildGameplayTab();
        buildBotTab();

        selectTab(Tab::Speedhack);
        refreshUI();

        return true;
    }

    void buildSpeedhackTab() {
        auto* root = m_tabContents[0];
        auto* menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setTouchPriority(-501);
        root->addChild(menu, 3);

        // 1. Вкл/выкл спидхак
        addToggleRow(root, menu, 180.f, "Speedhack", menu_selector(ModMenuOverlay::onToggleSpeedhack), &m_shToggleBg, &m_shToggleLabel);

        // 2. Поле ввода скорости
        auto* inputCard = CCLayerGradient::create(
            ccc4(250, 251, 253, 230),
            ccc4(232, 236, 242, 230),
            {0.f, -1.f}
        );
        inputCard->setContentSize({308.f, 32.f});
        inputCard->ignoreAnchorPointForPosition(false);
        inputCard->setAnchorPoint({0.5f, 0.5f});
        inputCard->setPosition({170.f, 144.f});
        root->addChild(inputCard);

        auto* speedLbl = CCLabelBMFont::create("Speed:", "bigFont.fnt");
        speedLbl->setColor(ccc3(48, 54, 64));
        speedLbl->setAnchorPoint({0.f, 0.5f});
        speedLbl->setScale(0.35f);
        speedLbl->setPosition({26.f, 144.f});
        root->addChild(speedLbl);

        auto* boxBorder = CCLayerColor::create(ccc4(150, 158, 172, 255), 86.f, 24.f);
        boxBorder->ignoreAnchorPointForPosition(false);
        boxBorder->setAnchorPoint({0.5f, 0.5f});
        boxBorder->setPosition({134.f, 144.f});
        root->addChild(boxBorder);
        m_inputHitBox = boxBorder;

        auto* boxBg = CCLayerColor::create(ccc4(255, 255, 255, 255), 84.f, 22.f);
        boxBg->ignoreAnchorPointForPosition(false);
        boxBg->setAnchorPoint({0.5f, 0.5f});
        boxBg->setPosition({134.f, 144.f});
        root->addChild(boxBg);

        m_speedInput = CCTextInputNode::create(80.f, 22.f, "1.000", "bigFont.fnt");
        m_speedInput->setPosition({134.f, 144.f});
        m_speedInput->setAllowedChars("0123456789.");
        m_speedInput->setMaxLabelLength(6);
        m_speedInput->setMaxLabelScale(0.42f);
        m_speedInput->setLabelPlaceholderColor(ccc3(150, 158, 170));
        m_speedInput->setDelegate(this);
        if (m_speedInput->m_textField) {
            m_speedInput->m_textField->setColor(ccc3(34, 40, 50));
        }
        root->addChild(m_speedInput, 4);

        const char* presets[3] = {"0.25", "0.50", "1.00"};
        const int presetTags[3] = {250, 500, 1000};
        for (int i = 0; i < 3; ++i) {
            auto* pBtn = makePillButton(presets[i], {38.f, 21.f}, menu_selector(ModMenuOverlay::onSpeedPreset));
            pBtn->setTag(presetTags[i]);
            pBtn->setPosition({206.f + i * 44.f, 144.f});
            menu->addChild(pBtn);
        }

        // 3. Only Game (только геймплей / вся GD)
        addToggleRow(root, menu, 108.f, "Only Game", menu_selector(ModMenuOverlay::onToggleOnlyGame), &m_shOnlyGameBg, &m_shOnlyGameLabel);

        // 4. Замедление музыки
        addToggleRow(root, menu, 72.f, "Music Pitch Sync", menu_selector(ModMenuOverlay::onToggleMusic), &m_shMusicBg, &m_shMusicLabel);

        // 5. Кнопка SH на экране
        addToggleRow(root, menu, 36.f, "On-Screen SH Button", menu_selector(ModMenuOverlay::onToggleSHButton), &m_shBtnBg, &m_shBtnLabel);
    }

    void buildGameplayTab() {
        auto* root = m_tabContents[1];
        auto* menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setTouchPriority(-501);
        root->addChild(menu, 3);

        addToggleRow(root, menu, 180.f, "Rotate Fix (Any TPS)", menu_selector(ModMenuOverlay::onToggleRotateFix), &m_rotFixBg, &m_rotFixLabel);

        auto* desc = CCLabelBMFont::create(
            "Smooth native-like rotation for\nWave, Ship, Cube and Ball at any TPS.",
            "chatFont.fnt"
        );
        desc->setColor(ccc3(68, 76, 88));
        desc->setAlignment(kCCTextAlignmentLeft);
        desc->setAnchorPoint({0.f, 1.f});
        desc->setScale(0.75f);
        desc->setPosition({24.f, 154.f});
        root->addChild(desc);
    }

    void buildBotTab() {
        auto* root = m_tabContents[2];

        auto* title = CCLabelBMFont::create("GD Bot", "bigFont.fnt");
        title->setColor(ccc3(52, 60, 72));
        title->setScale(0.5f);
        title->setPosition({170.f, 134.f});
        root->addChild(title);

        auto* sub = CCLabelBMFont::create("Coming soon in next update", "chatFont.fnt");
        sub->setColor(ccc3(96, 104, 118));
        sub->setScale(0.8f);
        sub->setPosition({170.f, 106.f});
        root->addChild(sub);
    }

    void selectTab(Tab tab) {
        m_currentTab = tab;
        if (m_speedInput && tab != Tab::Speedhack) {
            m_speedInput->onClickTrackNode(false);
        }
        for (int i = 0; i < 3; ++i) {
            bool active = (static_cast<int>(tab) == i);
            m_tabContents[i]->setVisible(active);
            if (m_tabBgs[i]) {
                if (active) {
                    m_tabBgs[i]->setStartColor(ccc3(255, 255, 255));
                    m_tabBgs[i]->setEndColor(ccc3(218, 228, 242));
                } else {
                    m_tabBgs[i]->setStartColor(ccc3(230, 234, 240));
                    m_tabBgs[i]->setEndColor(ccc3(198, 204, 214));
                }
            }
        }
    }

    void onCollapsePressed(CCObject*) {
        if (m_speedInput) m_speedInput->onClickTrackNode(false);
        if (m_onCollapse) m_onCollapse();
    }

    void onTabPressed(CCObject* sender) {
        selectTab(static_cast<Tab>(sender->getTag()));
    }

    void onToggleSpeedhack(CCObject*) {
        auto& st = ModState::get();
        st.setSpeedhackEnabled(!st.speedhackEnabled);
    }

    void onToggleOnlyGame(CCObject*) {
        auto& st = ModState::get();
        st.setSpeedhackOnlyGame(!st.speedhackOnlyGame);
    }

    void onToggleMusic(CCObject*) {
        auto& st = ModState::get();
        st.setSpeedhackMusic(!st.speedhackMusic);
    }

    void onToggleSHButton(CCObject*) {
        auto& st = ModState::get();
        st.setShowSpeedhackButton(!st.showSpeedhackButton);
    }

    void onToggleRotateFix(CCObject*) {
        auto& st = ModState::get();
        st.setRotateFixEnabled(!st.rotateFixEnabled);
    }

    void onSpeedPreset(CCObject* sender) {
        float val = static_cast<float>(sender->getTag()) / 1000.0f;
        ModState::get().setSpeedhackValue(val);
        syncInputText();
    }

    void syncInputText() {
        if (!m_speedInput) return;
        m_updatingInput = true;
        m_speedInput->setString(formatSpeed(ModState::get().speedhackValue));
        m_updatingInput = false;
    }

public:
    static ModMenuOverlay* create(std::function<void()> onCollapse) {
        auto* ret = new ModMenuOverlay();
        if (ret && ret->init(std::move(onCollapse))) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void registerWithTouchDispatcher() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -500, true);
    }

    void refreshUI() {
        auto& st = ModState::get();
        styleToggle(m_shToggleBg, m_shToggleLabel, st.speedhackEnabled);
        styleToggle(m_shOnlyGameBg, m_shOnlyGameLabel, st.speedhackOnlyGame);
        styleToggle(m_shMusicBg, m_shMusicLabel, st.speedhackMusic);
        styleToggle(m_shBtnBg, m_shBtnLabel, st.showSpeedhackButton);
        styleToggle(m_rotFixBg, m_rotFixLabel, st.rotateFixEnabled);

        if (m_speedInput && !m_updatingInput) {
            std::string cur = m_speedInput->getString();
            if (cur.empty()) {
                syncInputText();
            }
        }
    }

    void onShow() {
        syncInputText();
        refreshUI();
    }

    void onHide() {
        if (m_speedInput) {
            m_speedInput->onClickTrackNode(false);
        }
    }

    void textChanged(CCTextInputNode* input) override {
        if (m_updatingInput || !input) return;
        std::string str = input->getString();
        if (str.empty() || str == ".") return;

        char* endPtr = nullptr;
        float val = std::strtof(str.c_str(), &endPtr);
        if (endPtr != str.c_str() && val > 0.0f) {
            m_updatingInput = true;
            ModState::get().setSpeedhackValue(val);
            m_updatingInput = false;
        }
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (!this->isVisible()) return false;

        // Передаём фокус полю ввода скорости при клике по нему
        if (m_currentTab == Tab::Speedhack && m_speedInput && m_inputHitBox) {
            CCPoint local = m_inputHitBox->convertToNodeSpace(touch->getLocation());
            CCSize sz = m_inputHitBox->getContentSize();
            CCRect rect(0.f, 0.f, sz.width, sz.height);
            if (rect.containsPoint(local)) {
                m_speedInput->onClickTrackNode(true);
            } else {
                m_speedInput->onClickTrackNode(false);
            }
        }

        return true;
    }
};
