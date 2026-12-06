#include <Geode/binding/FLAlertLayer.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>

using namespace geode::prelude;

struct $modify(EditorPauseLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriority("EditorPauseLayer::keyDown", Priority::Late);
    }

    void customSetup() {
        EditorPauseLayer::customSetup();

        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), "unpause-level"),
            [this](Keybind const& id, bool down, bool repeat, double timestamp) {
                // fix for spacebar crash on mac (robtop use after free)
                auto ref = Ref(this);
                if (!repeat && down) {
                    this->onResume(nullptr);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );
    }

    void keyDown(enumKeyCodes key, double timestamp) {
        if (key == enumKeyCodes::KEY_Escape) {
            EditorPauseLayer::keyDown(key, timestamp);
        }
    }
};

struct $modify(EditorUI) {
    static void onModify(auto& self) {
        (void)self.setHookPriority("EditorUI::keyDown", Priority::Late);
        (void)self.setHookPriority("EditorUI::keyUp", Priority::Late);
    }

    static inline int platformButton() {
        return 1;
    }

    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel))
            return false;

        Loader::get()->queueInMainThread([this, lel, self = Ref(this)] {
            // handled in uilayer now
            /*this->defineKeybind("jump-p1", [lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode == PlaybackMode::Playing) {
                    lel->queueButton(platformButton(), down, false, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            this->defineKeybind("jump-p2", [lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode == PlaybackMode::Playing) {
                    lel->queueButton(platformButton(), down, true, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });*/
            this->defineKeybind("move-left-p1", [lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode == PlaybackMode::Playing) {
                    lel->queueButton(static_cast<int>(PlayerButton::Left), down, false, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            this->defineKeybind("move-right-p1", [lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode == PlaybackMode::Playing) {
                    lel->queueButton(static_cast<int>(PlayerButton::Right), down, false, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            this->defineKeybind("move-left-p2", [lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode == PlaybackMode::Playing) {
                    lel->queueButton(static_cast<int>(PlayerButton::Left), down, true, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            this->defineKeybind("move-right-p2", [lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode == PlaybackMode::Playing) {
                    lel->queueButton(static_cast<int>(PlayerButton::Right), down, true, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            this->defineKeybind("build-mode", [this](double timestamp) {
                this->ckPress(m_buildModeBtn);
            });
            this->defineKeybind("edit-mode", [this](double timestamp) {
                this->ckPress(m_editModeBtn);
            });
            this->defineKeybind("delete-mode", [this](double timestamp) {
                this->ckPress(m_deleteModeBtn);
            });
            this->defineKeybind("rotate-ccw", [this](bool repeat, double timestamp) {
                this->transformObjectCall(EditCommand::RotateCCW);
            });
            this->defineKeybind("rotate-cw", [this](bool repeat, double timestamp) {
                this->transformObjectCall(EditCommand::RotateCW);
            });
            this->defineKeybind("flip-x", [this](bool repeat, double timestamp) {
                this->transformObjectCall(EditCommand::FlipX);
            });
            this->defineKeybind("flip-y", [this](bool repeat, double timestamp) {
                this->transformObjectCall(EditCommand::FlipY);
            });
            this->defineKeybind("delete", [this](double timestamp) {
                this->onDeleteSelected(nullptr);
            });
            this->defineKeybind("undo", [this](bool repeat, double timestamp) {
                this->undoLastAction(nullptr);
            });
            this->defineKeybind("redo", [this](bool repeat, double timestamp) {
                this->redoLastAction(nullptr);
            });
            this->defineKeybind("deselect-all", [this](double timestamp) {
                this->onDeselectAll(nullptr);
            });
            this->defineKeybind("copy", [this](double timestamp) {
                this->onCopy(nullptr);
            });
            this->defineKeybind("paste", [this](bool repeat, double timestamp) {
                this->onPaste(nullptr);
            });
            this->defineKeybind("copy-paste", [this](bool repeat, double timestamp) {
                this->onDuplicate(nullptr);
            });
            this->defineKeybind("toggle-rotate", [this](double timestamp) {
                this->ckPress(m_rotateBtn);
            });
            this->defineKeybind("toggle-transform", [this](double timestamp) {
                this->passThroughKeyDown(KEY_T, timestamp, KeyboardModifier::Control);
            });
            this->defineKeybind("toggle-free-move", [this](double timestamp) {
                this->ckPress(m_freeMoveBtn);
            });
            this->defineKeybind("toggle-swipe", [this](double timestamp) {
                this->ckPress(m_swipeBtn);
            });
            this->defineKeybind("toggle-snap", [this](double timestamp) {
                this->ckPress(m_snapBtn);
            });
            this->defineKeybind("playtest", [this, lel](double timestamp) {
                if (lel->m_playbackMode == PlaybackMode::Playing) {
                    this->onStopPlaytest(nullptr);
                }
                else {
                    this->onPlaytest(nullptr);
                }
            });
            this->defineKeybind("playback-music", [this](double timestamp) {
                // RobTop broke this in 2.2, which makes it trigger the playtest keybind
                // this->passThroughKeyDown(KEY_Enter, KeyboardModifier::Control);
                EditorUI::onPlayback(nullptr);
            });
            this->defineKeybind("prev-build-tab", [this](bool repeat, double timestamp) {
                // not passthrough because this is different from vanilla
                if (!m_tabsArray || m_tabsArray->count() == 0) return;
                auto t = m_selectedTab - 1;
                if (t < 0) {
                    t = m_tabsArray->count() - 1;
                }
                this->selectBuildTab(t);
            });
            this->defineKeybind("next-build-tab", [this](bool repeat, double timestamp) {
                // not passthrough because this is different from vanilla
                if (!m_tabsArray || m_tabsArray->count() == 0) return;
                auto t = m_selectedTab + 1;
                if (t > static_cast<int>(m_tabsArray->count() - 1)) {
                    t = 0;
                }
                this->selectBuildTab(t);
            });
            this->defineKeybind("next-layer", [this](bool repeat, double timestamp) {
                this->ckPress(m_layerNextBtn);
            });
            this->defineKeybind("prev-layer", [this](bool repeat, double timestamp) {
                this->ckPress(m_layerPrevBtn);
            });
            this->defineKeybind("scroll-up", [this](bool repeat, double timestamp) {
                this->moveGamelayer({ .0f, 10.f });
            });
            this->defineKeybind("scroll-down", [this](bool repeat, double timestamp) {
                this->moveGamelayer({ .0f, -10.f });
            });
            this->defineKeybind("zoom-in", [this](bool repeat, double timestamp) {
                this->zoomIn(nullptr);
            });
            this->defineKeybind("zoom-out", [this](bool repeat, double timestamp) {
                this->zoomOut(nullptr);
            });
            this->defineKeybind("move-obj-left", [this](bool repeat, double timestamp) {
                this->moveObjectCall(EditCommand::Left);
            });
            this->defineKeybind("move-obj-right", [this](bool repeat, double timestamp) {
                this->moveObjectCall(EditCommand::Right);
            });
            this->defineKeybind("move-obj-up", [this](bool repeat, double timestamp) {
                this->moveObjectCall(EditCommand::Up);
            });
            this->defineKeybind("move-obj-down", [this](bool repeat, double timestamp) {
                this->moveObjectCall(EditCommand::Down);
            });
            this->defineKeybind("move-obj-left-small", [this](bool repeat, double timestamp) {
                this->moveObjectCall(EditCommand::SmallLeft);
            });
            this->defineKeybind("move-obj-right-small", [this](bool repeat, double timestamp) {
                this->moveObjectCall(EditCommand::SmallRight);
            });
            this->defineKeybind("move-obj-up-small", [this](bool repeat, double timestamp) {
                this->moveObjectCall(EditCommand::SmallUp);
            });
            this->defineKeybind("move-obj-down-small", [this](bool repeat, double timestamp) {
                this->moveObjectCall(EditCommand::SmallDown);
            });
            this->defineKeybind("lock-preview", [this](double timestamp) {
                this->passThroughKeyDown(KEY_F1, timestamp);
            });
            this->defineKeybind("unlock-preview", [this](double timestamp) {
                this->passThroughKeyDown(KEY_F2, timestamp);
            });
            this->defineKeybind("toggle-preview-mode", [this](double timestamp) {
                this->passThroughKeyDown(KEY_F3, timestamp);
            });
            this->defineKeybind("toggle-particle-icons", [this](double timestamp) {
                this->passThroughKeyDown(KEY_F4, timestamp);
            });
            this->defineKeybind("toggle-editor-hitboxes", [this](double timestamp) {
                this->passThroughKeyDown(KEY_F5, timestamp);
            });
            this->defineKeybind("toggle-hide-invisible", [this](double timestamp) {
                this->passThroughKeyDown(KEY_F6, timestamp);
            });
            this->defineKeybind("toggle-link-controls", [this](double timestamp) {
                this->passThroughKeyDown(KEY_F7, timestamp);
            });
            this->defineKeybind("toggle-trace-in", [this](double timestamp) {
                this->passThroughKeyDown(KEY_F8, timestamp);
            });
            this->defineKeybind("toggle-trace-out", [this](double timestamp) {
                this->passThroughKeyDown(KEY_F9, timestamp);
            });
            for (size_t i = 0; i < 10; i += 1) {
                auto key = static_cast<enumKeyCodes>(KEY_Zero + i);
                this->defineKeybind(fmt::format("save-editor-position-{}", i), [this, key](double timestamp) {
                    this->passThroughKeyDown(key, timestamp, KeyboardModifier::Control);
                });
                this->defineKeybind(fmt::format("load-editor-position-{}", i), [this, key](double timestamp) {
                    this->passThroughKeyDown(key, timestamp, KeyboardModifier::Alt);
                });
            }
            this->defineKeybind("pan-editor", [this, lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode != PlaybackMode::Playing) {
                    s_allowPassThrough = true;
                    if (down) {
                        this->keyDown(KEY_Space, timestamp);
                    } else {
                        this->keyUp(KEY_Space, timestamp);
                    }
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
         });

        return true;
    }

    void transformObjectCall(EditCommand p0) {
        return EditorUI::transformObjectCall(p0);
    }

    void moveObjectCall(EditCommand p0) {
        return EditorUI::moveObjectCall(p0);
    }

    // popups are frequently in use, and we don't want keybinds to interfere with them
    bool isTopLevel() {
        if (CCIMEDispatcher::sharedDispatcher()->hasDelegate()) return false;

        // if a popup or the editor pause menu is open on top, the editor is not the top level
        if (auto scene = CCScene::get()) {
            if (scene->getChildByType<FLAlertLayer>(0)) return false;
            if (scene->getChildByType<EditorPauseLayer>(0)) return false;
        }

        return true;
    }

    void defineKeybind(std::string id, CopyableFunction<bool(bool, bool, double)> callback) {
        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), std::move(id)),
            [callback = std::move(callback), this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                if (!isTopLevel()) return false;
                return callback(down, repeat, timestamp);
            }
        );
    }

    void defineKeybind(std::string id, CopyableFunction<void(bool, double)> callback) {
        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), std::move(id)),
            [callback = std::move(callback), this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                if (down) {
                    if (!isTopLevel()) return ListenerResult::Propagate;

                    callback(repeat, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );
    }

    void defineKeybind(std::string id, CopyableFunction<void(double)> callback) {
        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), std::move(id)),
            [callback = std::move(callback), this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                if (!repeat && down) {
                    if (!isTopLevel()) return ListenerResult::Propagate;

                    callback(timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );
    }

    static inline bool s_allowPassThrough = false;

    // presses a toolbar button the same way a tap would (does nothing if missing or disabled)
    void ckPress(CCMenuItemSpriteExtra* btn) {
        if (btn && btn->isEnabled()) {
            btn->activate();
        }
    }

    void passThroughKeyDown(enumKeyCodes key, double timestamp, KeyboardModifier modifiers = KeyboardModifier::None) {
        static bool s_busy = false;
        auto d = CCKeyboardDispatcher::get();
        if (!d || s_busy) return;
        s_busy = true;
        s_allowPassThrough = true;
        auto alt = d->m_bAltPressed;
        auto shift = d->m_bShiftPressed;
        auto ctrl = d->m_bControlPressed;
        auto cmd = d->m_bCommandPressed;
        d->m_bAltPressed = modifiers & KeyboardModifier::Alt;
        d->m_bShiftPressed = modifiers & KeyboardModifier::Shift;
        d->m_bControlPressed = modifiers & KeyboardModifier::Control;
        d->m_bCommandPressed = modifiers & KeyboardModifier::Super;
        this->keyDown(key, timestamp);
        d->m_bAltPressed = alt;
        d->m_bShiftPressed = shift;
        d->m_bControlPressed = ctrl;
        d->m_bCommandPressed = cmd;
        s_allowPassThrough = false;
        s_busy = false;
    }

    void keyDown(enumKeyCodes key, double timestamp) {
        if (key == enumKeyCodes::KEY_Escape) {
            EditorUI::keyDown(key, timestamp);
        }
        else if (s_allowPassThrough) {
            s_allowPassThrough = false;
            EditorUI::keyDown(key, timestamp);
        }
    }
    void keyUp(enumKeyCodes key, double timestamp) {
        if (s_allowPassThrough) {
            s_allowPassThrough = false;
            EditorUI::keyUp(key, timestamp);
        }
    }
};
