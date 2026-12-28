#include "ChaosManager.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

using namespace geode::prelude;

namespace {
    constexpr const char* TAG_BLACKOUT    = "chaos-blackout";
    constexpr const char* TAG_WHITEOUT    = "chaos-whiteout";
    constexpr const char* TAG_GRAYSCALE   = "chaos-grayscale";
    constexpr const char* TAG_INVERT      = "chaos-invert";
    constexpr const char* TAG_CONTRAST    = "chaos-contrast";
    constexpr const char* TAG_TUNNEL      = "chaos-tunnel";
    constexpr const char* TAG_PIXEL       = "chaos-pixel";
    constexpr const char* TAG_NEON        = "chaos-neon";
    constexpr const char* TAG_FOG_RED     = "chaos-fog-red";
    constexpr const char* TAG_FOG_CYAN    = "chaos-fog-cyan";
    constexpr const char* TAG_STROBE      = "chaos-strobe";
    constexpr const char* TAG_CRT         = "chaos-crt";
    constexpr const char* TAG_LETTERBOX   = "chaos-letterbox";
    constexpr const char* TAG_BANNER      = "chaos-banner";
    constexpr const char* TAG_NOCLIP_BAR  = "chaos-noclip-bar";

    struct SavedAudioState {
        bool captured = false;
        float musicVolume = 1.0f;
        float sfxVolume = 1.0f;
    };

    SavedAudioState g_audioState;
    float g_savedPlayerScale = 1.0f;
    float g_savedGravityMod = 1.0f;
    int g_savedVisualMode = -1;

    void captureAudioIfNeeded() {
        if (g_audioState.captured) return;
        auto* engine = FMODAudioEngine::sharedEngine();
        if (!engine) return;
        g_audioState.musicVolume = engine->getBackgroundMusicVolume();
        g_audioState.sfxVolume = engine->getEffectsVolume();
        g_audioState.captured = true;
    }

    void restoreAudio() {
        if (!g_audioState.captured) return;
        auto* engine = FMODAudioEngine::sharedEngine();
        if (!engine) return;
        engine->setBackgroundMusicVolume(g_audioState.musicVolume);
        engine->setEffectsVolume(g_audioState.sfxVolume);
        if (auto* channel = engine->m_globalChannel) {
            channel->setPitch(1.0f);
        }
        g_audioState.captured = false;
    }

    void addScreenTintLayer(PlayLayer* pl, const char* idName, ccColor4B color, int zOrder = 990) {
        if (!pl) return;
        auto fullId = fmt::format("{}_{}", Mod::get()->getID(), idName);
        if (auto existing = pl->getChildByID(fullId)) {
            existing->removeFromParent();
        }
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto layer = CCLayerColor::create(color, winSize.width, winSize.height);
        layer->setID(fullId);
        pl->addChild(layer, zOrder);
    }

    void removeScreenTintLayer(PlayLayer* pl, const char* idName) {
        if (!pl) return;
        auto fullId = fmt::format("{}_{}", Mod::get()->getID(), idName);
        if (auto existing = pl->getChildByID(fullId)) {
            existing->removeFromParent();
        }
    }
}

ChaosManager& ChaosManager::get() {
    static ChaosManager instance;
    return instance;
}

ChaosManager::ChaosManager() : m_rng(std::random_device{}()) {
    m_catalog = buildCatalog();
}

std::vector<EffectDefinition> ChaosManager::buildCatalog() {
    return {
        {ChaosEffectId::CrashGame,         "effect-01-crash",             "CRASH GAME",            0.0f, true,  true},
        {ChaosEffectId::KickLevel,         "effect-02-kick",              "KICK LEVEL",            0.0f, true,  true},
        {ChaosEffectId::Blackout,          "effect-03-blackout",          "PANTALLA NEGRA",        1.0f, false, false},
        {ChaosEffectId::Whiteout,          "effect-04-whiteout",          "PANTALLA BLANCA",       1.0f, false, false},
        {ChaosEffectId::InvertGravity,     "effect-05-invert-gravity",    "GRAVEDAD INVERTIDA",    1.0f, false, false},
        {ChaosEffectId::LowGravity,        "effect-06-low-gravity",       "GRAVEDAD BAJA",         1.0f, false, false},
        {ChaosEffectId::HighGravity,       "effect-07-high-gravity",      "GRAVEDAD ALTA",         1.0f, false, false},
        {ChaosEffectId::HyperSpeed,        "effect-08-hyper-speed",       "VELOCIDAD x1.6",        0.8f, false, false},
        {ChaosEffectId::SlowMo,            "effect-09-slow-mo",           "CAMARA LENTA x0.5",     0.8f, false, false},
        {ChaosEffectId::BulletTime,        "effect-10-bullet-time",       "BULLET TIME x0.25",     0.6f, false, false},
        {ChaosEffectId::FlipScreenX,       "effect-11-flip-screen-x",     "ESPEJO HORIZONTAL",     1.0f, false, false},
        {ChaosEffectId::FlipScreenY,       "effect-12-flip-screen-y",     "ESPEJO VERTICAL",       1.0f, false, false},
        {ChaosEffectId::SpinScreen,        "effect-13-spin-screen",       "ROTACION CONTINUA",     1.0f, false, false},
        {ChaosEffectId::DrunkCam,          "effect-14-drunk-cam",         "CAMARA EBRIA",          1.0f, false, false},
        {ChaosEffectId::Earthquake,        "effect-15-earthquake",        "TERREMOTO",             1.0f, false, false},
        {ChaosEffectId::ZoomIn,            "effect-16-zoom-in",           "ZOOM CERCANO",          1.0f, false, false},
        {ChaosEffectId::ZoomOut,           "effect-17-zoom-out",          "ZOOM LEJANO",           1.0f, false, false},
        {ChaosEffectId::TinyPlayer,        "effect-18-tiny-player",       "JUGADOR MINI",          1.0f, false, false},
        {ChaosEffectId::GiantPlayer,       "effect-19-giant-player",      "JUGADOR GIGANTE",       1.0f, false, false},
        {ChaosEffectId::InvisiblePlayer,   "effect-20-invisible-player",  "JUGADOR INVISIBLE",     1.0f, false, false},
        {ChaosEffectId::GhostTrail,        "effect-21-ghost-trail",       "ESTELA INFINITA",       1.0f, false, false},
        {ChaosEffectId::DiscoBg,           "effect-22-disco-bg",          "FONDO DISCO",           1.0f, false, false},
        {ChaosEffectId::Grayscale,         "effect-23-grayscale",         "ESCALA DE GRISES",      1.0f, false, false},
        {ChaosEffectId::InvertColors,      "effect-24-invert-colors",     "COLORES INVERTIDOS",    1.0f, false, false},
        {ChaosEffectId::HighContrast,      "effect-25-high-contrast",     "CONTRASTE EXTREMO",     1.0f, false, false},
        {ChaosEffectId::HideHud,           "effect-26-hide-hud",          "OCULTAR HUD",           1.0f, false, false},
        {ChaosEffectId::HideProgress,      "effect-27-hide-progress",     "OCULTAR BARRA %",       1.0f, false, false},
        {ChaosEffectId::Fake100,           "effect-28-fake-100",          "FAKE 100%",             1.0f, false, false},
        {ChaosEffectId::Fake0,             "effect-29-fake-0",            "FAKE 0%",               1.0f, false, false},
        {ChaosEffectId::MuteAudio,         "effect-30-mute-audio",        "SILENCIO TOTAL",        1.0f, false, false},
        {ChaosEffectId::PitchUp,           "effect-31-pitch-up",          "AUDIO ARDILLA",         1.0f, false, false},
        {ChaosEffectId::PitchDown,         "effect-32-pitch-down",        "AUDIO ULTRATUMBA",      1.0f, false, false},
        {ChaosEffectId::EarrapeBoost,      "effect-33-earrape-boost",     "VOLUMEN MAXIMO",        0.7f, false, false},
        {ChaosEffectId::AutoJump,          "effect-34-auto-jump",         "AUTO JUMP",             0.7f, false, false},
        {ChaosEffectId::NoJump,            "effect-35-no-jump",           "PROHIBIDO SALTAR",      0.7f, false, false},
        {ChaosEffectId::ReverseInput,      "effect-36-reverse-input",     "CONTROLES INVERTIDOS",  1.0f, false, false},
        {ChaosEffectId::IcePhysics,        "effect-37-ice-physics",       "FISICA DE HIELO",       1.0f, false, false},
        {ChaosEffectId::BouncyFloor,       "effect-38-bouncy-floor",      "REBOTE CONSTANTE",      1.0f, false, false},
        {ChaosEffectId::NoclipLite,        "effect-39-noclip-lite",       "NOCLIP CON AGUANTE",    0.4f, false, false},
        {ChaosEffectId::InstantDeath,      "effect-40-instant-death",     "MUERTE INSTANTANEA",    0.0f, false, true},
        {ChaosEffectId::CheckpointSpam,    "effect-41-checkpoint-spam",   "CHECKPOINT SPAM",       0.0f, false, true},
        {ChaosEffectId::RemoveCheckpoints, "effect-42-remove-checkpoints","BORRAR CHECKPOINTS",    0.0f, false, true},
        {ChaosEffectId::TeleportForward,   "effect-43-teleport-forward",  "SALTO TEMPORAL",        0.0f, false, true},
        {ChaosEffectId::CameraLag,         "effect-44-camera-lag",        "CAMARA CON LAG",        1.0f, false, false},
        {ChaosEffectId::TunnelVision,      "effect-45-tunnel-vision",     "VISION TUNEL",          1.0f, false, false},
        {ChaosEffectId::PixelVibe,         "effect-46-pixel-vibe",        "ASPECTO RETRO",         1.0f, false, false},
        {ChaosEffectId::TiltHud,           "effect-47-tilt-hud",          "HUD INCLINADO",         1.0f, false, false},
        {ChaosEffectId::SpinPlayer,        "effect-48-spin-player",       "GIRO LOCO JUGADOR",     1.0f, false, false},
        {ChaosEffectId::DoubleAttempts,    "effect-49-double-attempts",   "SUMAR INTENTOS +10",    0.0f, false, true},
        {ChaosEffectId::PopupSpam,         "effect-50-popup-spam",        "ALERTA FALSA",          0.0f, false, true},
        {ChaosEffectId::PauseFlicker,      "effect-51-pause-flicker",     "PARPADEO DE PAUSA",     0.8f, false, false},
        {ChaosEffectId::NeonTint,          "effect-52-neon-tint",         "TINTE NEON",            1.0f, false, false},
        {ChaosEffectId::RandomGamemode,    "effect-53-random-gamemode",   "MODO VISUAL RANDOM",    1.0f, false, false},
        {ChaosEffectId::DoubleChaos,       "effect-54-double-chaos",      "DOBLE CAOS x2",         0.0f, false, true},
        {ChaosEffectId::RerollNow,         "effect-55-reroll-now",        "REROLL INMEDIATO",      0.0f, false, true},
        {ChaosEffectId::MirrorPulse,       "effect-56-mirror-pulse",      "PULSO ESPEJO",          1.0f, false, false},
        {ChaosEffectId::ZoomPulse,         "effect-57-zoom-pulse",        "ZOOM CARDIACO",         1.0f, false, false},
        {ChaosEffectId::HudOrbit,          "effect-58-hud-orbit",         "HUD EN ORBITA",         1.0f, false, false},
        {ChaosEffectId::PlayerShrinkPulse, "effect-59-player-shrink-pulse","JUGADOR ELASTICO",     1.0f, false, false},
        {ChaosEffectId::FogRed,            "effect-60-fog-red",           "NIEBLA SANGRE",         1.0f, false, false},
        {ChaosEffectId::FogCyan,           "effect-61-fog-cyan",          "NIEBLA CIBER",          1.0f, false, false},
        {ChaosEffectId::StrobeFlash,       "effect-62-strobe-flash",      "ESTROBOSCOPICO",        0.7f, false, false},
        {ChaosEffectId::CrtScanlines,      "effect-63-crt-scanlines",     "LINEAS CRT",            1.0f, false, false},
        {ChaosEffectId::Letterbox,         "effect-64-letterbox",         "FRANJAS CINE",          1.0f, false, false},
        {ChaosEffectId::UpsideHud,         "effect-65-upside-hud",        "HUD DE CABEZA",         1.0f, false, false},
        {ChaosEffectId::TinyBanner,        "effect-66-tiny-banner",       "MICRO TEXTO",           1.0f, false, false},
        {ChaosEffectId::GiantBanner,       "effect-67-giant-banner",      "MEGA TEXTO",            1.0f, false, false},
        {ChaosEffectId::AudioChop,         "effect-68-audio-chop",        "AUDIO ENTRECORTADO",    0.8f, false, false},
        {ChaosEffectId::MusicSwapMute,     "effect-69-music-swap-mute",   "SOLO SFX",              1.0f, false, false},
        {ChaosEffectId::SfxSwapMute,       "effect-70-sfx-swap-mute",     "SOLO MUSICA",           1.0f, false, false},
        {ChaosEffectId::HyperTimeJitter,   "effect-71-hyper-time-jitter", "TIEMPO TEMBLOROSO",     0.7f, false, false},
        {ChaosEffectId::MicroFreeze,       "effect-72-micro-freeze",      "MICRO CONGELACION",     0.0f, false, true},
        {ChaosEffectId::WindLeft,          "effect-73-wind-left",         "VIENTO IZQUIERDA",      1.0f, false, false},
        {ChaosEffectId::WindRight,         "effect-74-wind-right",        "VIENTO DERECHA",        1.0f, false, false},
        {ChaosEffectId::GravityFlipSpam,   "effect-75-gravity-flip-spam", "GRAVEDAD LOCA",         0.8f, false, false},
        {ChaosEffectId::NoclipEmergency,   "effect-76-noclip-emergency",  "NOCLIP EMERGENCIA 50%", 0.6f, false, false},
        {ChaosEffectId::NoclipOvercharge,  "effect-77-noclip-overcharge", "SOBRECARGA NOCLIP",      0.8f, false, false},
        {ChaosEffectId::CheckpointBurst,   "effect-78-checkpoint-burst",  "RAFAGA CHECKPOINTS",    0.0f, false, true},
        {ChaosEffectId::FakeDeathFlash,    "effect-79-fake-death-flash",  "FALSA MUERTE",          0.0f, false, true},
        {ChaosEffectId::FakeVictoryBanner, "effect-80-fake-victory-banner","FALSA VICTORIA",       0.0f, false, true},
        {ChaosEffectId::CameraDriftX,      "effect-81-camera-drift-x",    "DERIVA HORIZONTAL",     1.0f, false, false},
        {ChaosEffectId::CameraDriftY,      "effect-82-camera-drift-y",    "DERIVA VERTICAL",       1.0f, false, false},
        {ChaosEffectId::PlayerBlink,       "effect-83-player-blink",      "PARPADEO JUGADOR",      1.0f, false, false},
        {ChaosEffectId::TripleChaos,       "effect-84-triple-chaos",      "TRIPLE CAOS x3",        0.0f, false, true},
        {ChaosEffectId::CleanseAll,        "effect-85-cleanse-all",       "PURGA TOTAL",           0.0f, false, true},
    };
}

std::vector<EffectDefinition> ChaosManager::getEnabledCatalog(bool allowDestructive) const {
    auto mod = Mod::get();
    std::vector<EffectDefinition> enabled;
    for (const auto& def : m_catalog) {
        if (def.destructive && !allowDestructive) continue;
        if (mod->getSettingValue<bool>(def.settingKey)) {
            enabled.push_back(def);
        }
    }
    return enabled;
}

void ChaosManager::rollNextCooldown() {
    auto mod = Mod::get();
    float minCd = static_cast<float>(mod->getSettingValue<double>("min-cooldown"));
    float maxCd = static_cast<float>(mod->getSettingValue<double>("max-cooldown"));
    if (maxCd < minCd) maxCd = minCd;
    std::uniform_real_distribution<float> dist(minCd, maxCd);
    m_cooldown = dist(m_rng);
}

void ChaosManager::resetForLevel(PlayLayer* pl) {
    clearAllEffects(pl);
    m_warning = 0.0f;
    m_discoTimer = 0.0f;
    m_shakeTimer = 0.0f;
    m_spinAngle = 0.0f;
    m_pulseTimer = 0.0f;
    m_chopTimer = 0.0f;
    m_gravSpamTimer = 0.0f;
    rollNextCooldown();
}

void ChaosManager::clearAllEffects(PlayLayer* pl) {
    for (const auto& active : m_active) {
        revertEffect(pl, active.def);
    }
    m_active.clear();
    setNoclipEnabled(pl, false, 0.0f);
    restoreAudio();

    if (pl) {
        pl->setScale(1.0f);
        pl->setRotation(0.0f);
        pl->setPosition({0.0f, 0.0f});
        pl->setColor({255, 255, 255});

        if (pl->m_player1) {
            pl->m_player1->setVisible(true);
            pl->m_player1->setScale(1.0f);
            pl->m_player1->setRotation(0.0f);
        }
        if (pl->m_uiLayer) {
            pl->m_uiLayer->setVisible(true);
            pl->m_uiLayer->setRotation(0.0f);
            pl->m_uiLayer->setPosition({0.0f, 0.0f});
        }

        const char* tags[] = {
            TAG_BLACKOUT, TAG_WHITEOUT, TAG_GRAYSCALE, TAG_INVERT, TAG_CONTRAST,
            TAG_TUNNEL, TAG_PIXEL, TAG_NEON, TAG_FOG_RED, TAG_FOG_CYAN,
            TAG_STROBE, TAG_CRT, TAG_LETTERBOX, TAG_BANNER, TAG_NOCLIP_BAR
        };
        for (const char* t : tags) {
            removeScreenTintLayer(pl, t);
        }
    }

    CCDirector::sharedDirector()->getScheduler()->setTimeScale(1.0f);
}

void ChaosManager::setNoclipEnabled(PlayLayer* pl, bool enabled, float initialCharge) {
    m_noclip.active = enabled;
    m_noclip.charge = enabled ? std::clamp(initialCharge, 0.05f, 1.0f) : 0.0f;
    m_noclip.drainPerHit = static_cast<float>(Mod::get()->getSettingValue<double>("noclip-drain-per-hit"));
    m_noclip.hitCooldown = 0.0f;
    m_noclip.wallHits = 0;
    updateNoclipHud(pl);
}

bool ChaosManager::handleNoclipCollision(PlayLayer* pl, PlayerObject* player, GameObject* obj, float dt) {
    if (!pl || !m_noclip.active) return false;
    if (m_noclip.hitCooldown > 0.0f) return true;

    m_noclip.wallHits++;
    m_noclip.hitCooldown = 0.08f;
    m_noclip.charge = std::max(0.0f, m_noclip.charge - m_noclip.drainPerHit);
    updateNoclipHud(pl);

    if (m_noclip.charge > 0.0f) {
        return true;
    }

    m_noclip.active = false;
    updateNoclipHud(pl);
    showBanner(pl, "NOCLIP ROTO! MUERES", {255, 60, 60});

    if (player) {
        pl->destroyPlayer(player, obj);
    }
    return false;
}

void ChaosManager::updateNoclipHud(PlayLayer* pl) {
    if (!pl) return;
    auto id = fmt::format("{}_{}", Mod::get()->getID(), TAG_NOCLIP_BAR);
    auto* label = static_cast<CCLabelBMFont*>(pl->getChildByID(id));

    if (!m_noclip.active) {
        if (label) label->removeFromParent();
        return;
    }

    if (!label) {
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        label = CCLabelBMFont::create("", "bigFont.fnt");
        label->setID(id);
        label->setScale(0.45f);
        label->setPosition({winSize.width * 0.5f, winSize.height - 74.0f});
        pl->addChild(label, 1001);
    }

    int pct = static_cast<int>(std::round(m_noclip.charge * 100.0f));
    label->setString(fmt::format("NOCLIP: {}%", pct).c_str());
    label->setColor(pct > 35 ? ccColor3B{80, 255, 180} : ccColor3B{255, 90, 90});
}

void ChaosManager::tick(PlayLayer* pl, float dt) {
    auto mod = Mod::get();
    if (!pl || !mod->getSettingValue<bool>("enabled")) return;
    if (mod->getSettingValue<bool>("disable-in-practice") && pl->m_isPracticeMode) return;

    if (m_noclip.hitCooldown > 0.0f) {
        m_noclip.hitCooldown = std::max(0.0f, m_noclip.hitCooldown - dt);
    }
    if (m_noclip.active) {
        updateNoclipHud(pl);
    }

    for (auto it = m_active.begin(); it != m_active.end();) {
        it->remaining -= dt;
        switch (it->def.id) {
            case ChaosEffectId::DiscoBg: {
                m_discoTimer += dt * 4.0f;
                ccColor3B col = {
                    static_cast<GLubyte>((std::sin(m_discoTimer) * 0.5f + 0.5f) * 255),
                    static_cast<GLubyte>((std::sin(m_discoTimer + 2.09f) * 0.5f + 0.5f) * 255),
                    static_cast<GLubyte>((std::sin(m_discoTimer + 4.18f) * 0.5f + 0.5f) * 255),
                };
                pl->setColor(col);
                break;
            }
            case ChaosEffectId::Earthquake: {
                m_shakeTimer += dt * 55.0f;
                pl->setPosition({std::sin(m_shakeTimer) * 9.0f, std::cos(m_shakeTimer * 1.3f) * 9.0f});
                break;
            }
            case ChaosEffectId::SpinScreen: {
                m_spinAngle += dt * 180.0f;
                pl->setRotation(m_spinAngle);
                break;
            }
            case ChaosEffectId::DrunkCam: {
                m_shakeTimer += dt * 2.5f;
                pl->setRotation(std::sin(m_shakeTimer) * 14.0f);
                break;
            }
            case ChaosEffectId::SpinPlayer: {
                if (pl->m_player1) {
                    pl->m_player1->setRotation(pl->m_player1->getRotation() + dt * 540.0f);
                }
                break;
            }
            case ChaosEffectId::AutoJump: {
                if (pl->m_player1) pl->m_player1->m_isHolding = true;
                break;
            }
            case ChaosEffectId::NoJump: {
                if (pl->m_player1) pl->m_player1->m_isHolding = false;
                break;
            }
            case ChaosEffectId::PauseFlicker: {
                static float flickerAccum = 0.0f;
                flickerAccum += dt;
                if (flickerAccum >= 0.45f) {
                    flickerAccum = 0.0f;
                    pl->pauseGame(true);
                }
                break;
            }
            case ChaosEffectId::MirrorPulse: {
                m_pulseTimer += dt * 6.0f;
                float sx = std::sin(m_pulseTimer) >= 0.0f ? 1.0f : -1.0f;
                pl->setScaleX(sx * std::abs(pl->getScaleX()));
                break;
            }
            case ChaosEffectId::ZoomPulse: {
                m_pulseTimer += dt * 5.0f;
                pl->setScale(1.0f + std::sin(m_pulseTimer) * 0.22f);
                break;
            }
            case ChaosEffectId::HudOrbit: {
                m_pulseTimer += dt * 3.0f;
                if (pl->m_uiLayer) {
                    pl->m_uiLayer->setPosition({std::cos(m_pulseTimer) * 18.0f, std::sin(m_pulseTimer) * 12.0f});
                }
                break;
            }
            case ChaosEffectId::PlayerShrinkPulse: {
                m_pulseTimer += dt * 7.0f;
                if (pl->m_player1) {
                    pl->m_player1->setScale(1.0f + std::sin(m_pulseTimer) * 0.45f);
                }
                break;
            }
            case ChaosEffectId::StrobeFlash: {
                m_pulseTimer += dt * 24.0f;
                if (auto layer = pl->getChildByID(fmt::format("{}_{}", Mod::get()->getID(), TAG_STROBE))) {
                    layer->setVisible(std::sin(m_pulseTimer) > 0.0f);
                }
                break;
            }
            case ChaosEffectId::AudioChop: {
                m_chopTimer += dt;
                if (m_chopTimer >= 0.18f) {
                    m_chopTimer = 0.0f;
                    if (auto* engine = FMODAudioEngine::sharedEngine()) {
                        float nextVol = engine->getBackgroundMusicVolume() > 0.1f ? 0.0f : 1.0f;
                        engine->setBackgroundMusicVolume(nextVol);
                    }
                }
                break;
            }
            case ChaosEffectId::HyperTimeJitter: {
                std::uniform_real_distribution<float> jitter(0.55f, 1.55f);
                CCDirector::sharedDirector()->getScheduler()->setTimeScale(jitter(m_rng));
                break;
            }
            case ChaosEffectId::WindLeft:
                if (pl->m_player1) pl->m_player1->setPositionX(pl->m_player1->getPositionX() - dt * 110.0f);
                break;
            case ChaosEffectId::WindRight:
                if (pl->m_player1) pl->m_player1->setPositionX(pl->m_player1->getPositionX() + dt * 110.0f);
                break;
            case ChaosEffectId::GravityFlipSpam: {
                m_gravSpamTimer += dt;
                if (m_gravSpamTimer >= 0.65f) {
                    m_gravSpamTimer = 0.0f;
                    if (pl->m_player1) {
                        pl->m_player1->flipGravity(!pl->m_player1->m_isUpsideDown, true);
                    }
                }
                break;
            }
            case ChaosEffectId::CameraDriftX:
                m_pulseTimer += dt * 1.8f;
                pl->setPositionX(std::sin(m_pulseTimer) * 38.0f);
                break;
            case ChaosEffectId::CameraDriftY:
                m_pulseTimer += dt * 1.8f;
                pl->setPositionY(std::cos(m_pulseTimer) * 28.0f);
                break;
            case ChaosEffectId::PlayerBlink: {
                m_pulseTimer += dt * 16.0f;
                if (pl->m_player1) {
                    pl->m_player1->setVisible(std::sin(m_pulseTimer) > 0.0f);
                }
                break;
            }
            default:
                break;
        }

        if (it->remaining <= 0.0f) {
            revertEffect(pl, it->def);
            it = m_active.erase(it);
        } else {
            ++it;
        }
    }

    float warnSec = static_cast<float>(mod->getSettingValue<double>("warning-seconds"));
    if (m_warning > 0.0f) {
        m_warning -= dt;
        if (m_warning <= 0.0f) {
            triggerRandomEffect(pl, 0);
            rollNextCooldown();
        }
        return;
    }

    m_cooldown -= dt;
    if (m_cooldown <= 0.0f) {
        bool allowDestructive = mod->getSettingValue<bool>("allow-destructive");
        auto pool = getEnabledCatalog(allowDestructive);
        if (pool.empty()) {
            rollNextCooldown();
            return;
        }
        std::uniform_int_distribution<size_t> dist(0, pool.size() - 1);
        m_pendingName = pool[dist(m_rng)].displayName;
        if (warnSec > 0.05f) {
            m_warning = warnSec;
            showBanner(pl, fmt::format("PROXIMO: {}", m_pendingName), {255, 210, 60});
        } else {
            triggerRandomEffect(pl, 0);
            rollNextCooldown();
        }
    }
}

void ChaosManager::triggerRandomEffect(PlayLayer* pl, int depth) {
    if (!pl || depth > 2) return;
    auto mod = Mod::get();
    bool allowDestructive = mod->getSettingValue<bool>("allow-destructive");
    auto pool = getEnabledCatalog(allowDestructive);
    if (pool.empty()) return;

    std::uniform_int_distribution<size_t> dist(0, pool.size() - 1);
    auto def = pool[dist(m_rng)];

    int maxActive = static_cast<int>(mod->getSettingValue<int64_t>("max-active-effects"));
    while (static_cast<int>(m_active.size()) >= maxActive && !m_active.empty()) {
        revertEffect(pl, m_active.front().def);
        m_active.erase(m_active.begin());
    }

    applyEffect(pl, def);
    showBanner(pl, def.displayName, def.destructive ? ccColor3B{255, 70, 70} : ccColor3B{120, 240, 255});

    if (!def.instantOnly) {
        float baseDur = static_cast<float>(mod->getSettingValue<double>("effect-duration"));
        m_active.push_back({def, baseDur * def.durationMultiplier});
    }
}

void ChaosManager::applyEffect(PlayLayer* pl, const EffectDefinition& def) {
    if (!pl) return;
    auto* scheduler = CCDirector::sharedDirector()->getScheduler();
    auto* engine = FMODAudioEngine::sharedEngine();
    auto* p1 = pl->m_player1;

    switch (def.id) {
        case ChaosEffectId::CrashGame: std::abort();
        case ChaosEffectId::KickLevel: pl->onQuit(); break;
        case ChaosEffectId::Blackout: addScreenTintLayer(pl, TAG_BLACKOUT, {0, 0, 0, 255}, 995); break;
        case ChaosEffectId::Whiteout: addScreenTintLayer(pl, TAG_WHITEOUT, {255, 255, 255, 255}, 995); break;
        case ChaosEffectId::InvertGravity: if (p1) p1->flipGravity(!p1->m_isUpsideDown, true); break;
        case ChaosEffectId::LowGravity: g_savedGravityMod = 0.55f; if (p1) p1->m_gravityMod = 0.55f; break;
        case ChaosEffectId::HighGravity: g_savedGravityMod = 1.75f; if (p1) p1->m_gravityMod = 1.75f; break;
        case ChaosEffectId::HyperSpeed: scheduler->setTimeScale(1.6f); break;
        case ChaosEffectId::SlowMo: scheduler->setTimeScale(0.5f); break;
        case ChaosEffectId::BulletTime: scheduler->setTimeScale(0.25f); break;
        case ChaosEffectId::FlipScreenX: pl->setScaleX(-std::abs(pl->getScaleX())); break;
        case ChaosEffectId::FlipScreenY: pl->setScaleY(-std::abs(pl->getScaleY())); break;
        case ChaosEffectId::SpinScreen: m_spinAngle = pl->getRotation(); break;
        case ChaosEffectId::DrunkCam:
        case ChaosEffectId::Earthquake: m_shakeTimer = 0.0f; break;
        case ChaosEffectId::ZoomIn: pl->runAction(CCScaleTo::create(0.25f, 1.35f)); break;
        case ChaosEffectId::ZoomOut: pl->runAction(CCScaleTo::create(0.25f, 0.72f)); break;
        case ChaosEffectId::TinyPlayer: if (p1) { g_savedPlayerScale = p1->getScale(); p1->setScale(0.45f); } break;
        case ChaosEffectId::GiantPlayer: if (p1) { g_savedPlayerScale = p1->getScale(); p1->setScale(1.9f); } break;
        case ChaosEffectId::InvisiblePlayer: if (p1) p1->setVisible(false); break;
        case ChaosEffectId::GhostTrail: if (p1) p1->m_hasGhostTrail = true; break;
        case ChaosEffectId::DiscoBg: m_discoTimer = 0.0f; break;
        case ChaosEffectId::Grayscale: addScreenTintLayer(pl, TAG_GRAYSCALE, {128, 128, 128, 145}, 920); break;
        case ChaosEffectId::InvertColors: addScreenTintLayer(pl, TAG_INVERT, {255, 255, 255, 110}, 921); break;
        case ChaosEffectId::HighContrast: addScreenTintLayer(pl, TAG_CONTRAST, {20, 20, 20, 120}, 922); pl->setColor({255, 240, 240}); break;
        case ChaosEffectId::HideHud: if (pl->m_uiLayer) pl->m_uiLayer->setVisible(false); break;
        case ChaosEffectId::HideProgress: if (pl->m_progressBar) pl->m_progressBar->setVisible(false); break;
        case ChaosEffectId::Fake100: if (pl->m_percentageLabel) pl->m_percentageLabel->setString("100.00%"); break;
        case ChaosEffectId::Fake0: if (pl->m_percentageLabel) pl->m_percentageLabel->setString("0.00%"); break;
        case ChaosEffectId::MuteAudio: captureAudioIfNeeded(); if (engine) { engine->setBackgroundMusicVolume(0.0f); engine->setEffectsVolume(0.0f); } break;
        case ChaosEffectId::PitchUp: captureAudioIfNeeded(); if (engine && engine->m_globalChannel) engine->m_globalChannel->setPitch(1.45f); break;
        case ChaosEffectId::PitchDown: captureAudioIfNeeded(); if (engine && engine->m_globalChannel) engine->m_globalChannel->setPitch(0.65f); break;
        case ChaosEffectId::EarrapeBoost: captureAudioIfNeeded(); if (engine) { engine->setBackgroundMusicVolume(1.0f); engine->setEffectsVolume(1.0f); } break;
        case ChaosEffectId::AutoJump: if (p1) p1->m_isHolding = true; break;
        case ChaosEffectId::NoJump: if (p1) p1->m_isHolding = false; break;
        case ChaosEffectId::ReverseInput: break;
        case ChaosEffectId::IcePhysics: if (p1) p1->m_accelerationMod = 0.35f; break;
        case ChaosEffectId::BouncyFloor: if (p1) p1->m_yVelocity = std::max(p1->m_yVelocity, 11.5f); break;
        case ChaosEffectId::NoclipLite: setNoclipEnabled(pl, true, 1.0f); break;
        case ChaosEffectId::InstantDeath: if (p1) pl->destroyPlayer(p1, nullptr); break;
        case ChaosEffectId::CheckpointSpam: pl->markCheckpoint(); break;
        case ChaosEffectId::RemoveCheckpoints: if (auto* last = pl->m_checkpoints.lastObject()) pl->removeCheckpoint(static_cast<CheckpointObject*>(last)); break;
        case ChaosEffectId::TeleportForward: if (p1) { auto pos = p1->getPosition(); p1->setPosition({pos.x + 180.0f, pos.y}); } break;
        case ChaosEffectId::CameraLag: pl->runAction(CCMoveBy::create(0.25f, {-45.0f, 0.0f})); break;
        case ChaosEffectId::TunnelVision: addScreenTintLayer(pl, TAG_TUNNEL, {0, 0, 0, 175}, 930); pl->runAction(CCScaleTo::create(0.2f, 1.22f)); break;
        case ChaosEffectId::PixelVibe: addScreenTintLayer(pl, TAG_PIXEL, {255, 255, 255, 45}, 925); pl->setScale(std::abs(pl->getScale()) * 0.85f); break;
        case ChaosEffectId::TiltHud: if (pl->m_uiLayer) pl->m_uiLayer->setRotation(12.0f); break;
        case ChaosEffectId::SpinPlayer: if (p1) p1->setRotation(p1->getRotation() + 45.0f); break;
        case ChaosEffectId::DoubleAttempts: if (pl->m_level) pl->m_level->m_attempts += 10; break;
        case ChaosEffectId::PopupSpam: FLAlertLayer::create("CHAOS MOD", "Se detecto un bug imaginario en tu nivel.", "OK")->show(); break;
        case ChaosEffectId::PauseFlicker: break;
        case ChaosEffectId::NeonTint: addScreenTintLayer(pl, TAG_NEON, {255, 0, 180, 70}, 915); pl->setColor({150, 255, 255}); break;
        case ChaosEffectId::RandomGamemode: if (p1) { std::uniform_int_distribution<int> d(0, 7); g_savedVisualMode = d(m_rng); p1->togglePlayerScale(g_savedVisualMode % 2 == 1); } break;
        case ChaosEffectId::DoubleChaos: triggerRandomEffect(pl, 1); triggerRandomEffect(pl, 1); break;
        case ChaosEffectId::RerollNow: clearAllEffects(pl); triggerRandomEffect(pl, 1); break;
        case ChaosEffectId::MirrorPulse:
        case ChaosEffectId::ZoomPulse:
        case ChaosEffectId::HudOrbit:
        case ChaosEffectId::PlayerShrinkPulse:
        case ChaosEffectId::CameraDriftX:
        case ChaosEffectId::CameraDriftY:
        case ChaosEffectId::PlayerBlink: m_pulseTimer = 0.0f; break;
        case ChaosEffectId::FogRed: addScreenTintLayer(pl, TAG_FOG_RED, {220, 20, 40, 95}, 918); break;
        case ChaosEffectId::FogCyan: addScreenTintLayer(pl, TAG_FOG_CYAN, {0, 220, 255, 85}, 918); break;
        case ChaosEffectId::StrobeFlash: addScreenTintLayer(pl, TAG_STROBE, {255, 255, 255, 190}, 994); break;
        case ChaosEffectId::CrtScanlines: addScreenTintLayer(pl, TAG_CRT, {15, 35, 25, 75}, 926); break;
        case ChaosEffectId::Letterbox: addScreenTintLayer(pl, TAG_LETTERBOX, {0, 0, 0, 140}, 940); break;
        case ChaosEffectId::UpsideHud: if (pl->m_uiLayer) pl->m_uiLayer->setRotation(180.0f); break;
        case ChaosEffectId::TinyBanner: showBanner(pl, "psst... caos", {200, 200, 255}); break;
        case ChaosEffectId::GiantBanner: showBanner(pl, "CAOS MAXIMO!!", {255, 80, 180}); break;
        case ChaosEffectId::AudioChop: captureAudioIfNeeded(); m_chopTimer = 0.0f; break;
        case ChaosEffectId::MusicSwapMute: captureAudioIfNeeded(); if (engine) engine->setBackgroundMusicVolume(0.0f); break;
        case ChaosEffectId::SfxSwapMute: captureAudioIfNeeded(); if (engine) engine->setEffectsVolume(0.0f); break;
        case ChaosEffectId::HyperTimeJitter: break;
        case ChaosEffectId::MicroFreeze: scheduler->setTimeScale(0.05f); break;
        case ChaosEffectId::WindLeft:
        case ChaosEffectId::WindRight: break;
        case ChaosEffectId::GravityFlipSpam: m_gravSpamTimer = 0.0f; break;
        case ChaosEffectId::NoclipEmergency: setNoclipEnabled(pl, true, 0.5f); break;
        case ChaosEffectId::NoclipOvercharge: setNoclipEnabled(pl, true, 1.0f); m_noclip.drainPerHit = 0.05f; break;
        case ChaosEffectId::CheckpointBurst: for (int i = 0; i < 3; ++i) pl->markCheckpoint(); break;
        case ChaosEffectId::FakeDeathFlash: addScreenTintLayer(pl, TAG_WHITEOUT, {255, 40, 40, 180}, 996); break;
        case ChaosEffectId::FakeVictoryBanner: showBanner(pl, "LEVEL COMPLETE! (MENTIRA)", {90, 255, 130}); break;
        case ChaosEffectId::TripleChaos: triggerRandomEffect(pl, 1); triggerRandomEffect(pl, 1); triggerRandomEffect(pl, 1); break;
        case ChaosEffectId::CleanseAll: clearAllEffects(pl); break;
    }
}

void ChaosManager::revertEffect(PlayLayer* pl, const EffectDefinition& def) {
    if (!pl) return;
    auto* scheduler = CCDirector::sharedDirector()->getScheduler();
    auto* p1 = pl->m_player1;

    switch (def.id) {
        case ChaosEffectId::Blackout: removeScreenTintLayer(pl, TAG_BLACKOUT); break;
        case ChaosEffectId::Whiteout: removeScreenTintLayer(pl, TAG_WHITEOUT); break;
        case ChaosEffectId::InvertGravity: if (p1) p1->flipGravity(false, true); break;
        case ChaosEffectId::LowGravity:
        case ChaosEffectId::HighGravity: g_savedGravityMod = 1.0f; if (p1) p1->m_gravityMod = 1.0f; break;
        case ChaosEffectId::HyperSpeed:
        case ChaosEffectId::SlowMo:
        case ChaosEffectId::BulletTime:
        case ChaosEffectId::HyperTimeJitter: scheduler->setTimeScale(1.0f); break;
        case ChaosEffectId::FlipScreenX: pl->setScaleX(std::abs(pl->getScaleX())); break;
        case ChaosEffectId::FlipScreenY: pl->setScaleY(std::abs(pl->getScaleY())); break;
        case ChaosEffectId::SpinScreen:
        case ChaosEffectId::DrunkCam: pl->setRotation(0.0f); break;
        case ChaosEffectId::Earthquake:
        case ChaosEffectId::CameraLag:
        case ChaosEffectId::CameraDriftX:
        case ChaosEffectId::CameraDriftY: pl->setPosition({0.0f, 0.0f}); break;
        case ChaosEffectId::ZoomIn:
        case ChaosEffectId::ZoomOut:
        case ChaosEffectId::PixelVibe:
        case ChaosEffectId::MirrorPulse:
        case ChaosEffectId::ZoomPulse: pl->runAction(CCScaleTo::create(0.2f, 1.0f)); pl->setPosition({0.0f, 0.0f}); break;
        case ChaosEffectId::TinyPlayer:
        case ChaosEffectId::GiantPlayer: if (p1) p1->setScale(g_savedPlayerScale); break;
        case ChaosEffectId::InvisiblePlayer: if (p1) p1->setVisible(true); break;
        case ChaosEffectId::GhostTrail: if (p1) p1->m_hasGhostTrail = false; break;
        case ChaosEffectId::DiscoBg:
        case ChaosEffectId::HighContrast:
        case ChaosEffectId::NeonTint: pl->setColor({255, 255, 255}); break;
        case ChaosEffectId::Grayscale: removeScreenTintLayer(pl, TAG_GRAYSCALE); break;
        case ChaosEffectId::InvertColors: removeScreenTintLayer(pl, TAG_INVERT); break;
        case ChaosEffectId::HideHud: if (pl->m_uiLayer) pl->m_uiLayer->setVisible(true); break;
        case ChaosEffectId::HideProgress: if (pl->m_progressBar) pl->m_progressBar->setVisible(true); break;
        case ChaosEffectId::MuteAudio:
        case ChaosEffectId::PitchUp:
        case ChaosEffectId::PitchDown:
        case ChaosEffectId::EarrapeBoost:
        case ChaosEffectId::AudioChop:
        case ChaosEffectId::MusicSwapMute:
        case ChaosEffectId::SfxSwapMute: restoreAudio(); break;
        case ChaosEffectId::AutoJump: if (p1) p1->m_isHolding = false; break;
        case ChaosEffectId::IcePhysics: if (p1) p1->m_accelerationMod = 1.0f; break;
        case ChaosEffectId::NoclipLite:
        case ChaosEffectId::NoclipEmergency:
        case ChaosEffectId::NoclipOvercharge: setNoclipEnabled(pl, false, 0.0f); break;
        case ChaosEffectId::TunnelVision: removeScreenTintLayer(pl, TAG_TUNNEL); pl->runAction(CCScaleTo::create(0.2f, 1.0f)); break;
        case ChaosEffectId::TiltHud:
        case ChaosEffectId::UpsideHud:
        case ChaosEffectId::HudOrbit: if (pl->m_uiLayer) { pl->m_uiLayer->setRotation(0.0f); pl->m_uiLayer->setPosition({0.0f, 0.0f}); } break;
        case ChaosEffectId::SpinPlayer: if (p1) p1->setRotation(0.0f); break;
        case ChaosEffectId::PlayerShrinkPulse:
        case ChaosEffectId::PlayerBlink: if (p1) { p1->setScale(1.0f); p1->setVisible(true); } break;
        case ChaosEffectId::FogRed: removeScreenTintLayer(pl, TAG_FOG_RED); break;
        case ChaosEffectId::FogCyan: removeScreenTintLayer(pl, TAG_FOG_CYAN); break;
        case ChaosEffectId::StrobeFlash: removeScreenTintLayer(pl, TAG_STROBE); break;
        case ChaosEffectId::CrtScanlines: removeScreenTintLayer(pl, TAG_CRT); break;
        case ChaosEffectId::Letterbox: removeScreenTintLayer(pl, TAG_LETTERBOX); break;
        default: break;
    }
}

void ChaosManager::showBanner(PlayLayer* pl, const std::string& text, ccColor3B color) {
    if (!pl || !Mod::get()->getSettingValue<bool>("show-banner")) return;
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto bannerId = fmt::format("{}_{}", Mod::get()->getID(), TAG_BANNER);

    if (auto prev = pl->getChildByID(bannerId)) {
        prev->removeFromParent();
    }

    auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
    label->setID(bannerId);
    label->setScale(0.65f);
    label->setColor(color);
    label->setPosition({winSize.width * 0.5f, winSize.height - 42.0f});
    pl->addChild(label, 1000);

    label->runAction(CCSequence::create(
        CCDelayTime::create(2.2f),
        CCFadeOut::create(0.4f),
        CCRemoveSelf::create(),
        nullptr
    ));
}
