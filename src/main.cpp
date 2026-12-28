#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "ChaosManager.hpp"

using namespace geode::prelude;

class $modify(ChaosPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        ChaosManager::get().resetForLevel(this);
        this->schedule(schedule_selector(ChaosPlayLayer::onChaosTick), 0.0f);
        return true;
    }

    void onChaosTick(float dt) {
        ChaosManager::get().tick(this, dt);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        ChaosManager::get().resetForLevel(this);
    }

    void onQuit() {
        ChaosManager::get().clearAllEffects(this);
        PlayLayer::onQuit();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        static bool s_forcingDeath = false;
        if (s_forcingDeath) {
            PlayLayer::destroyPlayer(player, object);
            return;
        }

        auto& chaos = ChaosManager::get();
        if (chaos.isNoclipActive()) {
            bool survived = chaos.handleNoclipCollision(this, player, object);
            if (survived) {
                return;
            }

            s_forcingDeath = true;
            PlayLayer::destroyPlayer(player, object);
            s_forcingDeath = false;
            return;
        }

        PlayLayer::destroyPlayer(player, object);
    }
};
