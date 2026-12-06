#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/FLAlertLayer.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/GJDropDownLayer.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/modify/UILayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/SimpleAxisLayout.hpp>
#include <Geode/utils/cocos.hpp>

using namespace geode::prelude;

static void addBindSprites(CCNodeRGBA* target, const char* action) {
    if (target == nullptr) return;
    target->removeAllChildren();

    auto bindContainer = CCNode::create();
    bool first = true;
    for (auto& bind : Mod::get()->getSettingValue<std::vector<Keybind>>(action)) {
        if (!first) {
            auto separator = CCLabelBMFont::create("/", "bigFont.fnt");
            separator->setScale(.8f);
            separator->setOpacity(target->getOpacity());
            bindContainer->addChild(separator);
        }
        first = false;
        auto label = bind.createNode();
        if (auto text = typeinfo_cast<CCLabelBMFont*>(label)) {
            text->setFntFile("bigFont.fnt");
        }
        label->setScale(.8f);
        if (auto rgba = typeinfo_cast<CCRGBAProtocol*>(label)) {
            rgba->setOpacity(target->getOpacity());
        }
        bindContainer->addChild(label);
    }
    bindContainer->setID("binds"_spr);
    bindContainer->setContentSize({
        target->getScaledContentWidth(), 40.f
    });
    bindContainer->setLayout(SimpleRowLayout::create()->setMainAxisScaling(AxisScaling::ScaleDown));
    bindContainer->setAnchorPoint({ .5f, .5f });
    bindContainer->setPosition(target->getContentWidth() / 2, -1.f);
    target->addChild(bindContainer);
}

struct $modify(PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), "unpause-level"),
            [this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                auto ref = Ref(this);

                if (repeat || !down) {
                    return ListenerResult::Propagate;
                }

                // Remove any popups (looking at you, confirm exit)
                CCScene* active = CCDirector::sharedDirector()->getRunningScene();
                if (auto alert = active->getChildByType<FLAlertLayer>(0)) {
                    return ListenerResult::Propagate;
                }
                this->onResume(nullptr);

                return ListenerResult::Stop;
            }
        );

        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), "exit-level"),
            [this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                auto ref = Ref(this);

                if (!repeat && down) {
                    this->onQuit(nullptr);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );

        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), "practice-level"),
            [this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                auto ref = Ref(this);

                if (!repeat && down) {
                    if(PlayLayer::get() && PlayLayer::get()->m_isPracticeMode) {
                        this->onNormalMode(nullptr);
                    } else {
                        this->onPracticeMode(nullptr);
                    }
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );
    }

    void keyDown(enumKeyCodes key, double timestamp) {
        if (key == enumKeyCodes::KEY_Escape) {
            PauseLayer::keyDown(key, timestamp);
        }
    }
};

struct $modify(UILayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriority("UILayer::keyDown", Priority::Late);
    }

    static inline int ckPlatformButton() {
        return 1;
    }

    bool ckIsPaused() {
        auto pl = PlayLayer::get();
        if (!this->ckIsCurrentPlayLayer() || !pl || !pl->getParent()) return true;
        return pl->getParent()->getChildByType<PauseLayer>(0) != nullptr
            || pl->getChildByType<GJDropDownLayer>(0) != nullptr;
    }

    bool ckIsEditorPlaytest() {
        auto lel = LevelEditorLayer::get();
        if (!lel) return false;
        return lel->m_playbackMode == PlaybackMode::Playing;
    }

    bool ckIsCurrentPlayLayer() {
        auto scene = CCScene::get();
        if (!scene) return false;
        auto playLayer = scene->getChildByType<PlayLayer>(0);
        return playLayer != nullptr && playLayer == PlayLayer::get() && playLayer->getChildByType<UILayer>(0) == this;
    }

    void ckPressKeyFallthrough(enumKeyCodes key, bool down, double timestamp) {
        auto dispatcher = CCDirector::get()->getKeyboardDispatcher();

        auto shift = dispatcher->getShiftKeyPressed();
        auto ctrl = dispatcher->getControlKeyPressed();
        auto alt = dispatcher->getAltKeyPressed();
        auto cmd = dispatcher->getCommandKeyPressed();

        ckPressKeyFallthrough(key, down, shift, ctrl, alt, cmd, timestamp);
    }

    void ckPressKeyFallthrough(enumKeyCodes key, bool down, bool shift, bool ctrl, bool alt, bool cmd, double timestamp) {
        // amazing hack
        if (this->ckIsPaused())
            return;

        // enable quick keys - this mildly diverts from vanilla behavior
        // because some keybinds are only supposed to work with that option enabled
        // however we do provide our own way to disable them
        // so requiring them both to be enabled just ended up confusing users
        auto GM = GameManager::sharedState();
        auto quickKeys = GM->getGameVariable("0163");
        GM->setGameVariable("0163", true);

        auto dispatcher = CCDirector::get()->getKeyboardDispatcher();

        auto oShift = dispatcher->getShiftKeyPressed();
        auto oCtrl = dispatcher->getControlKeyPressed();
        auto oAlt = dispatcher->getAltKeyPressed();
        auto oCmd = dispatcher->getCommandKeyPressed();

        dispatcher->updateModifierKeys(shift, ctrl, alt, cmd);

        allowKeyDownThrough = true;
        if (down) {
            this->keyDown(key, timestamp);
        } else {
            this->keyUp(key, timestamp);
        }
        allowKeyDownThrough = false;

        dispatcher->updateModifierKeys(oShift, oCtrl, oAlt, oCmd);

        //disable quick keys to restore previous state
        GM->setGameVariable("0163", quickKeys);
    }

    bool init(GJBaseGameLayer* layer) {
        if (!UILayer::init(layer))
            return false;

        // delay by a single frame
        geode::Loader::get()->queueInMainThread([this, self = Ref(this)] {

            this->ckDefineKeybind("jump-p1", [this](bool down, bool repeat, double timestamp) {
                if (repeat || (this->ckIsPaused() && !this->ckIsEditorPlaytest())) {
                    return ListenerResult::Propagate;
                }

                // commenting this out might technically be a cheat but ppl are haters
                /*if ((down && m_p1Jumping) || (!down && !m_p1Jumping)) {
                    return ListenerResult::Stop;
                }*/

                if (auto layer = GJBaseGameLayer::get()) {
                    layer->queueButton(1, down, false, timestamp);
                }
                if (down) {
                    m_p1Jumping = true;
                } else {
                    m_p1Jumping = false;
                }
                return ListenerResult::Stop;
            });
            this->ckDefineKeybind("jump-p2", [this](bool down, bool repeat, double timestamp) {
                if (repeat || (this->ckIsPaused() && !this->ckIsEditorPlaytest())) {
                    return ListenerResult::Propagate;
                }

                // commenting this out might technically be a cheat but ppl are haters
                /*if ((down && m_p2Jumping) || (!down && !m_p2Jumping)) {
                    return ListenerResult::Stop;
                }*/

                if (auto layer = GJBaseGameLayer::get()) {
                    layer->queueButton(1, down, true, timestamp);
                }
                if (down) {
                    m_p2Jumping = true;
                } else {
                    m_p2Jumping = false;
                }
                return ListenerResult::Stop;
            });

            // do not do anything in the editor
            if (!PlayLayer::get()) return;
            
            this->ckDefineKeybind("place-checkpoint", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->ckIsPaused()) {
                    return ListenerResult::Propagate;
                }
                // call the practice mode button action directly (fake key presses no longer reach it in 2.2091)
                if (down && PlayLayer::get() && PlayLayer::get()->m_isPracticeMode) {
                    this->onCheck(nullptr);
                }
                return ListenerResult::Stop;
            });
            this->ckDefineKeybind("delete-checkpoint", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->ckIsPaused()) {
                    return ListenerResult::Propagate;
                }
                if (down && PlayLayer::get() && PlayLayer::get()->m_isPracticeMode) {
                    this->onDeleteCheck(nullptr);
                }
                return ListenerResult::Stop;
            });
            this->ckDefineKeybind("pause-level", [this](bool down, bool repeat, double timestamp) {
                if (!repeat && down && this->ckIsCurrentPlayLayer() && !this->ckIsPaused()) {
                    PlayLayer::get()->pauseGame(true);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            this->ckDefineKeybind("restart-level", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->ckIsPaused() || !this->ckIsCurrentPlayLayer()) {
                    return ListenerResult::Propagate;
                }
                if (down) {
                    PlayLayer::get()->resetLevel();
                }
                return ListenerResult::Stop;
            });
            this->ckDefineKeybind("full-restart-level", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->ckIsPaused() || !this->ckIsCurrentPlayLayer()) {
                    return ListenerResult::Propagate;
                }
                if (down) {
                    PlayLayer::get()->fullReset();
                }
                return ListenerResult::Stop;
            });
            this->ckDefineKeybind("move-left-p1", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->ckIsPaused()) {
                    return ListenerResult::Propagate;
                }
                this->ckPressKeyFallthrough(KEY_A, down, timestamp);
                return ListenerResult::Stop;
            });
            this->ckDefineKeybind("move-right-p1", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->ckIsPaused()) {
                    return ListenerResult::Propagate;
                }
                this->ckPressKeyFallthrough(KEY_D, down, timestamp);
                return ListenerResult::Stop;
            });
            this->ckDefineKeybind("move-left-p2", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->ckIsPaused()) {
                    return ListenerResult::Propagate;
                }
                this->ckPressKeyFallthrough(KEY_Left, down, timestamp);
                return ListenerResult::Stop;
            });
            this->ckDefineKeybind("move-right-p2", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->ckIsPaused()) {
                    return ListenerResult::Propagate;
                }
                this->ckPressKeyFallthrough(KEY_Right, down, timestamp);
                return ListenerResult::Stop;
            });
            this->ckDefineKeybind("toggle-hitboxes", [this](bool down, bool repeat, double timestamp) {
                if (!repeat && down && this->ckIsCurrentPlayLayer() && !this->ckIsPaused()) {
                    // This assumes you have quick keys on
                    this->ckPressKeyFallthrough(KEY_P, down, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            // display practice mode button keybinds
            if (auto menu = this->getChildByID("checkpoint-menu")) {
                if (auto add = typeinfo_cast<CCMenuItemSpriteExtra*>(menu->getChildByID("add-checkpoint-button"))) {
                    addBindSprites(
                        typeinfo_cast<CCNodeRGBA*>(add->getNormalImage()),
                        "place-checkpoint"
                    );
                }
                if (auto rem = typeinfo_cast<CCMenuItemSpriteExtra*>(menu->getChildByID("remove-checkpoint-button"))) {
                    addBindSprites(
                        typeinfo_cast<CCNodeRGBA*>(rem->getNormalImage()),
                        "delete-checkpoint"
                    );
                }
            }
        });

        return true;
    }

    void ckDefineKeybind(std::string id, CopyableFunction<bool(bool, bool, double)> callback) {
        // adding the events to playlayer instead
        auto layer = GJBaseGameLayer::get();
        if (!layer) return;
        layer->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), std::move(id)),
            [callback = std::move(callback)](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                return callback(down, repeat, timestamp);
            }
        );
    }

    static inline bool allowKeyDownThrough = false;
    // handleKeypress is inline in 2.2091 and cannot be hooked, so block vanilla key presses in keyDown instead
    void keyDown(enumKeyCodes key, double timestamp) {
        if (key == enumKeyCodes::KEY_Escape || allowKeyDownThrough) {
            UILayer::keyDown(key, timestamp);
            allowKeyDownThrough = false;
        }
    }
};
