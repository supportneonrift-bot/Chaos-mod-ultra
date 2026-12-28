#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "ChaosManager.hpp"

using namespace geode::prelude;

class $modify(ChaosPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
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
        auto& chaos = ChaosManager::get();
        if (chaos.isNoclipActive()) {
            bool survived = chaos.handleNoclipCollision(this, player, object);
            if (survived) {
                return;
            }
            // Si no sobrevivió, handleNoclipCollision ya llamó
            // a destroyPlayer por dentro, así que no lo llamamos de nuevo
            return;
        }

        PlayLayer::destroyPlayer(player, object);
    }
};
