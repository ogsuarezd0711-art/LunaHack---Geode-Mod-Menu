#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <vector>
#include <string>
#include <cmath>

using namespace geode::prelude;

// ==========================================
// 1. GLOBAL SETTINGS & MOD STATE (LUNAHACK)
// ==========================================
bool g_noclip = false;
bool g_safeMode = false; // Manual Safe Mode ONLY (OFF by default, NO Auto Safe Mode!)
bool g_rainbow = false;
bool g_showLabels = true;
bool g_practiceMusic = true;
bool g_noMirror = false;

// Unlocks, Bypasses & Custom Rewards
bool g_unlockAllIcons = false;
bool g_bypasses = false;
int g_customOrbs = 0;
int g_customDiamonds = 0;

// Controls & Platformer
bool g_upArrowClick = true;
bool g_platformerSupport = true;

float g_speedhack = 1.0f;
float g_rainbowHue = 0.0f;

// Macro Bot State
struct MacroInput {
    int frame;
    int button; // 1 = Jump, 2 = Left, 3 = Right
    bool push;
    bool player1;
};
std::vector<MacroInput> g_macroInputs;
bool g_macroRecord = false;
bool g_macroPlay = false;
int g_currentFrame = 0;

// Globed Emoji Keybinds (1 to 6)
std::string g_globedEmojis[6] = { "🔥", "💀", "😭", "😎", "👑", "🤯" };
std::string g_activeEmotePopup = "";
float g_emoteTimer = 0.0f;

// Floating Circle Position
CCPoint g_floatingPos = { 45.f, 220.f };

// Rainbow Color Math
ccColor3B hueToRGB(float hue) {
    float x = 1.0f - std::abs(std::fmod(hue / 60.0f, 2.0f) - 1.0f);
    float r = 0, g = 0, b = 0;
    if (hue < 60) { r = 1; g = x; }
    else if (hue < 120) { r = x; g = 1; }
    else if (hue < 180) { g = 1; b = x; }
    else if (hue < 240) { g = x; b = 1; }
    else if (hue < 300) { r = x; b = 1; }
    else { r = 1; b = x; }
    return { (GLubyte)(r * 255), (GLubyte)(g * 255), (GLubyte)(b * 255) };
}

void triggerGlobedEmote(int slot) {
    if (slot < 0 || slot >= 6) return;
    g_activeEmotePopup = g_globedEmojis[slot];
    g_emoteTimer = 2.0f;
    Notification::create("Globed [" + std::to_string(slot + 1) + "]: " + g_globedEmojis[slot], NotificationIcon::Info)->show();
}

// ==========================================
// 2. TABBED LUNAHACK POPUP UI
// ==========================================
class LunaHackMenu : public geode::Popup {
protected:
    int m_currentTab = 0; // 0 = Hacks, 1 = Bypasses/Rewards, 2 = Macro/Plat, 3 = Keys/Globed
    CCNode* m_contentLayer = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;

    bool init() override {
        if (!Popup::init(420.f, 265.f)) return false;
        this->setTitle("LunaHack (iOS 2.209)");

        // --- 4 Navigation Tabs ---
        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({ m_size.width / 2, m_size.height - 45.f });

        auto tab1 = CCMenuItemSpriteExtra::create(ButtonSprite::create("Hacks", 65, true, "bigFont.fnt", "GJ_button_01.png", 22.f, 0.35f), this, menu_selector(LunaHackMenu::onTab0));
        auto tab2 = CCMenuItemSpriteExtra::create(ButtonSprite::create("Bypasses", 75, true, "bigFont.fnt", "GJ_button_04.png", 22.f, 0.35f), this, menu_selector(LunaHackMenu::onTab1));
        auto tab3 = CCMenuItemSpriteExtra::create(ButtonSprite::create("Macro/Plat", 80, true, "bigFont.fnt", "GJ_button_02.png", 22.f, 0.35f), this, menu_selector(LunaHackMenu::onTab2));
        auto tab4 = CCMenuItemSpriteExtra::create(ButtonSprite::create("Keys/Globed", 85, true, "bigFont.fnt", "GJ_button_05.png", 22.f, 0.35f), this, menu_selector(LunaHackMenu::onTab3));

        tab1->setPosition({ -145.f, 0.f });
        tab2->setPosition({ -50.f, 0.f });
        tab3->setPosition({ 50.f, 0.f });
        tab4->setPosition({ 150.f, 0.f });

        tabMenu->addChild(tab1);
        tabMenu->addChild(tab2);
        tabMenu->addChild(tab3);
        tabMenu->addChild(tab4);
        m_mainLayer->addChild(tabMenu);

        m_contentLayer = CCNode::create();
        m_mainLayer->addChild(m_contentLayer);

        this->refreshTab();
        return true;
    }

    void addToggle(CCMenu* menu, const char* name, bool state, SEL_MenuHandler callback, float xPos, float yPos) {
        auto toggler = CCMenuItemToggler::createWithStandardSprites(this, callback, 0.62f);
        toggler->toggle(state);
        toggler->setPosition({ xPos, yPos });

        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.34f);
        label->setAnchorPoint({ 0.f, 0.5f });
        label->setPosition({ xPos + 18.f, yPos });

        menu->addChild(toggler);
        menu->addChild(label);
    }

    void refreshTab() {
        m_contentLayer->removeAllChildren();
        auto menu = CCMenu::create();
        menu->setPosition({ m_size.width / 2, m_size.height / 2 - 15.f });
        m_contentLayer->addChild(menu);

        if (m_currentTab == 0) {
            // --- TAB 0: CORE HACKS & SAFE MODE ---
            addToggle(menu, "Noclip", g_noclip, menu_selector(LunaHackMenu::onNoclip), -180.f, 58.f);
            addToggle(menu, "Safe Mode (Manual)", g_safeMode, menu_selector(LunaHackMenu::onSafeMode), -180.f, 28.f);
            addToggle(menu, "Rainbow Icons", g_rainbow, menu_selector(LunaHackMenu::onRainbow), -180.f, -2.f);

            addToggle(menu, "HUD Labels", g_showLabels, menu_selector(LunaHackMenu::onLabels), 10.f, 58.f);
            addToggle(menu, "Practice Music", g_practiceMusic, menu_selector(LunaHackMenu::onPracticeMusic), 10.f, 28.f);
            addToggle(menu, "No Mirror Portal", g_noMirror, menu_selector(LunaHackMenu::onNoMirror), 10.f, -2.f);

            m_speedLabel = CCLabelBMFont::create(fmt::format("Speedhack: {:.2f}x", g_speedhack).c_str(), "bigFont.fnt");
            m_speedLabel->setScale(0.4f);
            m_speedLabel->setPosition({ 0.f, -55.f });

            auto slowBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("-0.25x", 60, true, "bigFont.fnt", "GJ_button_04.png", 22.f, 0.35f), this, menu_selector(LunaHackMenu::onSpeedDown));
            auto fastBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("+0.25x", 60, true, "bigFont.fnt", "GJ_button_04.png", 22.f, 0.35f), this, menu_selector(LunaHackMenu::onSpeedUp));
            slowBtn->setPosition({ -125.f, -55.f });
            fastBtn->setPosition({ 125.f, -55.f });

            menu->addChild(m_speedLabel);
            menu->addChild(slowBtn);
            menu->addChild(fastBtn);
        }
        else if (m_currentTab == 1) {
            // --- TAB 1: UNLOCKS, BYPASSES & CUSTOM REWARDS ---
            addToggle(menu, "Unlock All Icons & Colors", g_unlockAllIcons, menu_selector(LunaHackMenu::onUnlockIcons), -170.f, 58.f);
            addToggle(menu, "All Bypasses (Level/Vault/Shop)", g_bypasses, menu_selector(LunaHackMenu::onBypasses), -170.f, 28.f);

            // Custom Rewards Section
            auto rewardTitle = CCLabelBMFont::create("Custom Visual Rewards:", "goldFont.fnt");
            rewardTitle->setScale(0.48f);
            rewardTitle->setPosition({ 0.f, -5.f });
            menu->addChild(rewardTitle);

            auto orbBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("+1,000 Orbs", 100, true, "bigFont.fnt", "GJ_button_01.png", 22.f, 0.35f),
                this, menu_selector(LunaHackMenu::onAddOrbs)
            );
            orbBtn->setPosition({ -85.f, -38.f });

            auto diaBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("+500 Diamonds", 110, true, "bigFont.fnt", "GJ_button_02.png", 22.f, 0.35f),
                this, menu_selector(LunaHackMenu::onAddDiamonds)
            );
            diaBtn->setPosition({ 85.f, -38.f });

            auto rewardStatus = CCLabelBMFont::create(
                fmt::format("Added: {} Orbs | {} Diamonds", g_customOrbs, g_customDiamonds).c_str(),
                "chatFont.fnt"
            );
            rewardStatus->setScale(0.65f);
            rewardStatus->setPosition({ 0.f, -72.f });

            menu->addChild(orbBtn);
            menu->addChild(diaBtn);
            menu->addChild(rewardStatus);
        }
        else if (m_currentTab == 2) {
            // --- TAB 2: MACRO BOT & PLATFORMER ---
            addToggle(menu, "Record Macro", g_macroRecord, menu_selector(LunaHackMenu::onMacroRec), -155.f, 58.f);
            addToggle(menu, "Play Macro (Auto-Bot)", g_macroPlay, menu_selector(LunaHackMenu::onMacroPlay), -155.f, 28.f);
            addToggle(menu, "Platformer Support (L/R/Jump)", g_platformerSupport, menu_selector(LunaHackMenu::onPlatformer), -155.f, -2.f);

            auto countLabel = CCLabelBMFont::create(fmt::format("Saved Inputs: {}", g_macroInputs.size()).c_str(), "goldFont.fnt");
            countLabel->setScale(0.5f);
            countLabel->setPosition({ 0.f, -38.f });

            auto clearBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Clear Macro", 110, true, "bigFont.fnt", "GJ_button_06.png", 24.f, 0.38f), this, menu_selector(LunaHackMenu::onMacroClear));
            clearBtn->setPosition({ 0.f, -72.f });

            menu->addChild(countLabel);
            menu->addChild(clearBtn);
        }
        else if (m_currentTab == 3) {
            // --- TAB 3: KEYBINDS & GLOBED EMOJIS ---
            addToggle(menu, "Arrow Up = Click", g_upArrowClick, menu_selector(LunaHackMenu::onUpArrow), -155.f, 60.f);

            auto info = CCLabelBMFont::create("Globed Emoji Keybinds (Tap or Press 1-6):", "chatFont.fnt");
            info->setScale(0.62f);
            info->setPosition({ 0.f, 32.f });
            menu->addChild(info);

            for (int i = 0; i < 6; i++) {
                float x = (i < 3) ? -75.f : 75.f;
                float y = 5.f - ((i % 3) * 26.f);
                std::string text = fmt::format("{} = {}", i + 1, g_globedEmojis[i]);
                auto lbl = CCLabelBMFont::create(text.c_str(), "chatFont.fnt");
                lbl->setScale(0.75f);
auto btn = CCMenuItemSpriteExtra::create(lbl, this, menu_selector(LunaHackMenu::onTestEmote));
btn->setTag(i);
btn->setPosition({ x, y });
menu->addChild(btn);
}
}
}
// Tab Callbacks
void onTab0(CCObject*) { m_currentTab = 0; refreshTab(); }
void onTab1(CCObject*) { m_currentTab = 1; refreshTab(); }
void onTab2(CCObject*) { m_currentTab = 2; refreshTab(); }
void onTab3(CCObject*) { m_currentTab = 3; refreshTab(); }
// Hack Callbacks
void onNoclip(CCObject*) { g_noclip = !g_noclip; }
void onSafeMode(CCObject*) { g_safeMode = !g_safeMode; }
void onRainbow(CCObject*) { g_rainbow = !g_rainbow; }
void onLabels(CCObject*) { g_showLabels = !g_showLabels; }
void onPracticeMusic(CCObject*) { g_practiceMusic = !g_practiceMusic; }
void onNoMirror(CCObject*) { g_noMirror = !g_noMirror; }
void onUpArrow(CCObject*) { g_upArrowClick = !g_upArrowClick; }
void onPlatformer(CCObject*) { g_platformerSupport = !g_platformerSupport; }
// Unlocks & Custom Rewards Callbacks
void onUnlockIcons(CCObject*) {
g_unlockAllIcons = !g_unlockAllIcons;
Notification::create(g_unlockAllIcons ? "All Icons & Colors Unlocked!" : "Icon Unlock Disabled", NotificationIcon::Success)->show();
}
void onBypasses(CCObject*) {
g_bypasses = !g_bypasses;
Notification::create(g_bypasses ? "All Bypasses Active!" : "Bypasses Disabled", NotificationIcon::Success)->show();
}
void onAddOrbs(CCObject*) {
g_customOrbs += 1000;
if (auto stats = GameStatsManager::sharedState()) {
stats->incrementStat("14", 1000);
}
Notification::create("+1,000 Orbs Added!", NotificationIcon::Success)->show();
refreshTab();
}
void onAddDiamonds(CCObject*) {
g_customDiamonds += 500;
if (auto stats = GameStatsManager::sharedState()) {
stats->incrementStat("13", 500);
}
Notification::create("+500 Diamonds Added!", NotificationIcon::Success)->show();
refreshTab();
}
void onSpeedDown(CCObject*) { g_speedhack = std::max(0.25f, g_speedhack - 0.25f); CCDirector::sharedDirector()->getScheduler()->setTimeScale(g_speedhack); refreshTab(); }
void onSpeedUp(CCObject*) { g_speedhack = std::min(3.0f, g_speedhack + 0.25f); CCDirector::sharedDirector()->getScheduler()->setTimeScale(g_speedhack); refreshTab(); }
void onMacroRec(CCObject*) { g_macroRecord = !g_macroRecord; if (g_macroRecord) { g_macroPlay = false; g_macroInputs.clear(); } refreshTab(); }
void onMacroPlay(CCObject*) { g_macroPlay = !g_macroPlay; if (g_macroPlay) g_macroRecord = false; refreshTab(); }
void onMacroClear(CCObject*) { g_macroInputs.clear(); refreshTab(); }
void onTestEmote(CCObject* sender) { triggerGlobedEmote(sender->getTag()); }
public:
static LunaHackMenu* create() {
auto ret = new LunaHackMenu();
if (ret->init()) {
ret->autorelease();
return ret;
}
delete ret;
return nullptr;
}
};
// ==========================================
// 3. UNLOCK ALL ICONS & BYPASSES HOOKS
// ==========================================
class $modify(MyGameManager, GameManager) {
bool isIconUnlocked(int id, IconType type) {
if (g_unlockAllIcons) return true;
return GameManager::isIconUnlocked(id, type);
}
bool isColorUnlocked(int id, UnlockType type) {
if (g_unlockAllIcons) return true;
return GameManager::isColorUnlocked(id, type);
}
bool getUGV(const char* key) {
if (g_bypasses) return true;
return GameManager::getUGV(key);
}
};
// ==========================================
// 4. DRAGGABLE FLOATING CIRCLE BUTTON
// ==========================================
class FloatingModButton : public CCLayer {
protected:
CCSprite* m_circleSprite = nullptr;
bool m_isDragging = false;
CCPoint m_touchStart = { 0.f, 0.f };
public:
bool init() override {
if (!CCLayer::init()) return false;
this->setTouchEnabled(true);
this->setTouchMode(kCCTouchesOneByOne);
this->setTouchPriority(-500);
m_circleSprite = CircleButtonSprite::createWithSpriteFrameName(
"GJ_playBtn2_001.png", 1.f, CircleBaseColor::Green, CircleBaseSize::Medium
);
m_circleSprite->setScale(0.75f);
m_circleSprite->setOpacity(210);
m_circleSprite->setPosition(g_floatingPos);
this->addChild(m_circleSprite);
return true;
}
bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
CCPoint pos = touch->getLocation();
if (m_circleSprite->boundingBox().containsPoint(pos)) {
m_touchStart = pos;
m_isDragging = false;
return true;
}
return false;
}
void ccTouchMoved(CCTouch* touch, CCEvent*) override {
CCPoint pos = touch->getLocation();
if (pos.getDistance(m_touchStart) > 8.f) {
m_isDragging = true;
g_floatingPos = pos;
m_circleSprite->setPosition(g_floatingPos);
}
}
void ccTouchEnded(CCTouch*, CCEvent*) override {
if (!m_isDragging) {
LunaHackMenu::create()->show();
}
}
CREATE_FUNC(FloatingModButton);
};
// ==========================================
// 5. ATTACH FLOATING CIRCLE TO MENUS & LEVELS
// ==========================================
class $modify(MyMenuLayer, MenuLayer) {
bool init() {
if (!MenuLayer::init()) return false;
this->addChild(FloatingModButton::create(), 999);
return true;
}
};
// ==========================================
// 6. KEYBOARD KEYBINDS (ARROW UP & 1-6 EMOTES)
// ==========================================
class $modify(MyKeyboardDispatcher, CCKeyboardDispatcher) {
bool dispatchKeyboardMSG(enumKeyCodes key, bool isKeyDown, bool isKeyRepeat) {
if (isKeyDown && !isKeyRepeat) {
if (key >= KEY_One && key <= KEY_Six) {
triggerGlobedEmote(key - KEY_One);
}
}
if (g_upArrowClick && key == KEY_Up && !isKeyRepeat) {
if (auto playLayer = PlayLayer::get()) {
if (isKeyDown) playLayer->pushButton(1, true);
else playLayer->releaseButton(1, true);
}
}
return CCKeyboardDispatcher::dispatchKeyboardMSG(key, isKeyDown, isKeyRepeat);
}
};
// ==========================================
// 7. GAMEPLAY: SAFE MODE, LABELS, MACROS & HACKS
// ==========================================
class $modify(MyPlayLayer, PlayLayer) {
struct Fields {
CCLabelBMFont* hudLabel = nullptr;
CCLabelBMFont* emoteBubble = nullptr;
};
bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
g_currentFrame = 0;
this->addChild(FloatingModButton::create(), 999);
m_fields->hudLabel = CCLabelBMFont::create("", "chatFont.fnt");
m_fields->hudLabel->setAnchorPoint({ 0.f, 1.f });
m_fields->hudLabel->setPosition({ 10.f, CCDirector::sharedDirector()->getWinSize().height - 10.f });
m_fields->hudLabel->setScale(0.6f);
this->addChild(m_fields->hudLabel, 100);
m_fields->emoteBubble = CCLabelBMFont::create("", "chatFont.fnt");
m_fields->emoteBubble->setScale(1.1f);
this->addChild(m_fields->emoteBubble, 101);
return true;
}
void resetLevel() {
PlayLayer::resetLevel();
g_currentFrame = 0;
}
void levelComplete() {
if (g_safeMode) {
this->resetLevel();
return;
}
PlayLayer::levelComplete();
}
void destroyPlayer(PlayerObject* player, GameObject* object) {
if (g_noclip && object != m_anticheatSpike) return;
PlayLayer::destroyPlayer(player, object);
}
void toggleFlipped(bool p0, bool p1) {
if (g_noMirror) return;
PlayLayer::toggleFlipped(p0, p1);
}
void startMusic() {
if (g_practiceMusic && m_isPracticeMode) {
this->PlayLayer::startMusic();
return;
}
PlayLayer::startMusic();
}
void postUpdate(float dt) {
PlayLayer::postUpdate(dt);
g_currentFrame++;
if (g_macroPlay) {
for (const auto& input : g_macroInputs) {
if (input.frame == g_currentFrame) {
if (!g_platformerSupport && input.button != 1) continue;
if (input.push) this->pushButton(input.button, input.player1);
else this->releaseButton(input.button, input.player1);
}
}
}
if (g_rainbow) {
g_rainbowHue = std::fmod(g_rainbowHue + dt * 180.0f, 360.0f);
ccColor3B c1 = hueToRGB(g_rainbowHue);
ccColor3B c2 = hueToRGB(std::fmod(g_rainbowHue + 180.0f, 360.0f));
if (m_player1) { m_player1->setColor(c1); m_player1->setSecondColor(c2); }
if (m_player2) { m_player2->setColor(c2); m_player2->setSecondColor(c1); }
}
if (m_fields->hudLabel) {
m_fields->hudLabel->setVisible(g_showLabels);
if (g_showLabels) {
std::string modeText = m_level && m_level->isPlatformer() ? "Plat" : "Classic";
std::string safeText = g_safeMode ? " | SAFE" : "";
std::string status = fmt::format(
"LunaHack | {} | {:.2f}x | F:{}{} | {}",
modeText,
g_speedhack,
g_currentFrame,
safeText,
g_macroRecord ? "[REC]" : (g_macroPlay ? "[BOT]" : "Ready")
);
m_fields->hudLabel->setString(status.c_str());
}
}
if (m_fields->emoteBubble && m_player1) {
if (g_emoteTimer > 0.0f) {
g_emoteTimer -= dt;
m_fields->emoteBubble->setVisible(true);
m_fields->emoteBubble->setString(g_activeEmotePopup.c_str());
m_fields->emoteBubble->setPosition({ m_player1->getPositionX(), m_player1->getPositionY() + 35.f });
} else {
m_fields->emoteBubble->setVisible(false);
}
}
}
};
class $modify(MyBaseGameLayer, GJBaseGameLayer) {
void pushButton(int state, bool player1) {
if (g_macroRecord) {
if (g_platformerSupport || state == 1) {
g_macroInputs.push_back({ g_currentFrame, state, true, player1 });
}
}
GJBaseGameLayer::pushButton(state, player1);
}
void releaseButton(int state, bool player1) {
if (g_macroRecord) {
if (g_platformerSupport || state == 1) {
g_macroInputs.push_back({ g_currentFrame, state, false, player1 });
}
}
GJBaseGameLayer::releaseButton(state, player1);
}
};

