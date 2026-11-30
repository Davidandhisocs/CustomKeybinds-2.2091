#include <array>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/GameManager.hpp>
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

struct $modify(CustomEditorUI, EditorUI) {
    struct Fields {
        std::array<std::pair<CCPoint, float>, 10> savedPositions{};
        std::array<bool, 10> hasSavedPosition{};
    };

    static void onModify(auto& self) {
        (void)self.setHookPriority("EditorUI::keyDown", Priority::Replace);
        (void)self.setHookPriority("EditorUI::keyUp", Priority::Late);
    }

    static inline int platformButton() {
        return 1;
    }

    void toggleGameVarAndRefresh(const char* var) {
        auto gm = GameManager::sharedState();
        gm->toggleGameVariable(var);
        if (m_editorLayer) {
            m_editorLayer->updateOptions();
        }
        this->updateButtons();
    }

    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel))
            return false;

        Loader::get()->queueInMainThread([this, lel, self = Ref(this)] {
            if (!self->getParent() || !lel) return;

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

            // Modes (Build = 1, Edit = 2, Delete = 3)
            this->defineKeybind("build-mode", [this](double timestamp) {
                this->toggleMode(1);
            });
            this->defineKeybind("edit-mode", [this](double timestamp) {
                this->toggleMode(2);
            });
            this->defineKeybind("delete-mode", [this](double timestamp) {
                this->toggleMode(3);
            });

            // Rotate & Flip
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

            // Delete / Undo / Redo / Selection / Clipboard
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
                this->deselectAll();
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

            // Editor Control Toggles
            this->defineKeybind("toggle-rotate", [this](double timestamp) {
                this->toggleEnableRotate(nullptr);
            });
            this->defineKeybind("toggle-transform", [this](double timestamp) {
                this->activateTransformControl(nullptr);
            });
            this->defineKeybind("toggle-free-move", [this](double timestamp) {
                this->toggleFreeMove(nullptr);
            });
            this->defineKeybind("toggle-swipe", [this](double timestamp) {
                this->toggleSwipe(nullptr);
            });
            this->defineKeybind("toggle-snap", [this](double timestamp) {
                this->toggleSnap(nullptr);
            });

            // Playtest & Playback
            this->defineKeybind("playtest", [this](double timestamp) {
                this->onPlaytest(nullptr);
            });
            this->defineKeybind("playback-music", [this](double timestamp) {
                this->onPlayback(nullptr);
            });

            // Tabs & Layers
            this->defineKeybind("prev-build-tab", [this](bool repeat, double timestamp) {
                auto t = m_selectedTab - 1;
                if (t < 0) {
                    t = m_tabsArray->count() - 1;
                }
                this->selectBuildTab(t);
            });
            this->defineKeybind("next-build-tab", [this](bool repeat, double timestamp) {
                auto t = m_selectedTab + 1;
                if (t > static_cast<int>(m_tabsArray->count() - 1)) {
                    t = 0;
                }
                this->selectBuildTab(t);
            });
            this->defineKeybind("next-layer", [this](bool repeat, double timestamp) {
                this->onGroupUp(nullptr);
            });
            this->defineKeybind("prev-layer", [this](bool repeat, double timestamp) {
                this->onGroupDown(nullptr);
            });

            // Camera Scroll & Zoom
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

            // Object Nudge & Small Nudge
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

            // Preview & Editor View Toggles
            this->defineKeybind("lock-preview", [this](double timestamp) {
                this->onLockLayer(nullptr);
            });
            this->defineKeybind("unlock-preview", [this](double timestamp) {
                this->onUnlockAllLayers(nullptr);
            });
            this->defineKeybind("toggle-preview-mode", [this](double timestamp) {
                this->toggleGameVarAndRefresh("0036");
            });
            this->defineKeybind("toggle-particle-icons", [this](double timestamp) {
                this->toggleGameVarAndRefresh("0037");
            });
            this->defineKeybind("toggle-editor-hitboxes", [this](double timestamp) {
                this->toggleGameVarAndRefresh("0045");
            });
            this->defineKeybind("toggle-hide-invisible", [this](double timestamp) {
                this->toggleGameVarAndRefresh("0038");
            });
            this->defineKeybind("toggle-link-controls", [this](double timestamp) {
                this->toggleGameVarAndRefresh("0097");
            });
            this->defineKeybind("toggle-trace-in", [this](double timestamp) {
                this->toggleGameVarAndRefresh("0078");
            });
            this->defineKeybind("toggle-trace-out", [this](double timestamp) {
                this->toggleGameVarAndRefresh("0079");
            });

            // Save & Load Editor Positions 0-9
            for (size_t i = 0; i < 10; i += 1) {
                this->defineKeybind(fmt::format("save-editor-position-{}", i), [this, lel, i](double timestamp) {
                    if (lel && lel->m_objectLayer) {
                        m_fields->savedPositions[i] = {
                            lel->m_objectLayer->getPosition(),
                            lel->m_objectLayer->getScale()
                        };
                        m_fields->hasSavedPosition[i] = true;
                    }
                });
                this->defineKeybind(fmt::format("load-editor-position-{}", i), [this, lel, i](double timestamp) {
                    if (lel && lel->m_objectLayer && m_fields->hasSavedPosition[i]) {
                        auto [pos, scale] = m_fields->savedPositions[i];
                        lel->m_objectLayer->setScale(scale);
                        lel->m_objectLayer->setPosition(pos);
                        this->updateSlider();
                    }
                });
            }

            // Pan Editor While Swiping
            this->defineKeybind("pan-editor", [this, lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel && lel->m_playbackMode != PlaybackMode::Playing) {
                    m_spaceKeyPressed = down;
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

    bool isTopLevel() {
        if (CCIMEDispatcher::sharedDispatcher()->hasDelegate()) return false;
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
