#include "ChaosManager.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

using namespace geode::prelude;
#define m_timewarp m_gameState.m_timeWarp
#define HideProgress HideBar

namespace {
    constexpr const char* TAG_BLACKOUT = "chaos-blackout";
    constexpr const char* TAG_WHITEOUT = "chaos-whiteout";
    constexpr const char* TAG_GRAYSCALE = "chaos-grayscale";
    constexpr const char* TAG_INVERT = "chaos-invert";
    constexpr const char* TAG_CONTRAST = "chaos-contrast";
    constexpr const char* TAG_TUNNEL = "chaos-tunnel";
    constexpr const char* TAG_PIXEL = "chaos-pixel";
    constexpr const char* TAG_NEON = "chaos-neon";
    constexpr const char* TAG_DISCO = "chaos-disco";
    constexpr const char* TAG_FOG_RED = "chaos-fog-red";
    constexpr const char* TAG_FOG_CYAN = "chaos-fog-cyan";
    constexpr const char* TAG_STROBE = "chaos-strobe";
    constexpr const char* TAG_CRT = "chaos-crt";
    constexpr const char* TAG_LETTERBOX = "chaos-letterbox";
    constexpr const char* TAG_BANNER = "chaos-banner";
    constexpr const char* TAG_NOCLIP_BAR = "chaos-noclip-bar";

    struct SavedAudioState { bool captured = false; float musicVolume = 1.0f; float sfxVolume = 1.0f; };
    SavedAudioState g_audioState;
    float g_savedPlayerScale = 1.0f;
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
        if (auto* channel = engine->m_globalChannel) channel->setPitch(1.0f);
        g_audioState.captured = false;
    }
    std::string fullTag(const char* idName) { return fmt::format("{}_{}", Mod::get()->getID(), idName); }
    void addScreenTintLayer(PlayLayer* pl, const char* idName, ccColor4B color, int zOrder = 990) {
        if (!pl) return;
        auto id = fullTag(idName);
        if (auto existing = pl->getChildByID(id)) existing->removeFromParent();
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto layer = CCLayerColor::create(color, winSize.width, winSize.height);
        layer->setID(id);
        pl->addChild(layer, zOrder);
    }
    void removeScreenTintLayer(PlayLayer* pl, const char* idName) {
        if (!pl) return;
        if (auto existing = pl->getChildByID(fullTag(idName))) existing->removeFromParent();
    }
}

ChaosManager& ChaosManager::get() { static ChaosManager instance; return instance; }
ChaosManager::ChaosManager() : m_rng(std::random_device{}()) { m_catalog = buildCatalog(); }

std::vector<EffectDefinition> ChaosManager::buildCatalog() {
    return {
        {ChaosEffectId::CrashGame,"effect-01-crash","CRASH GAME",0.0f,true,true},
        {ChaosEffectId::KickLevel,"effect-02-kick","KICK LEVEL",0.0f,true,true},
        {ChaosEffectId::Blackout,"effect-03-blackout","PANTALLA NEGRA",1.0f,false,false},
        {ChaosEffectId::Whiteout,"effect-04-whiteout","PANTALLA BLANCA",1.0f,false,false},
        {ChaosEffectId::InvertGravity,"effect-05-invert-gravity","GRAVEDAD INVERTIDA",1.0f,false,false},
        {ChaosEffectId::LowGravity,"effect-06-low-gravity","GRAVEDAD BAJA",1.0f,false,false},
        {ChaosEffectId::HighGravity,"effect-07-high-gravity","GRAVEDAD ALTA",1.0f,false,false},
        {ChaosEffectId::HyperSpeed,"effect-08-hyper-speed","VELOCIDAD x1.6",0.8f,false,false},
        {ChaosEffectId::SlowMo,"effect-09-slow-mo","CAMARA LENTA x0.5",0.8f,false,false},
        {ChaosEffectId::BulletTime,"effect-10-bullet-time","BULLET TIME x0.25",0.6f,false,false},
        {ChaosEffectId::FlipScreenX,"effect-11-flip-screen-x","ESPEJO HORIZONTAL",1.0f,false,false},
        {ChaosEffectId::FlipScreenY,"effect-12-flip-screen-y","ESPEJO VERTICAL",1.0f,false,false},
        {ChaosEffectId::SpinScreen,"effect-13-spin-screen","ROTACION CONTINUA",1.0f,false,false},
        {ChaosEffectId::DrunkCam,"effect-14-drunk-cam","CAMARA EBRIA",1.0f,false,false},
        {ChaosEffectId::Earthquake,"effect-15-earthquake","TERREMOTO",1.0f,false,false},
        {ChaosEffectId::ZoomIn,"effect-16-zoom-in","ZOOM CERCANO",1.0f,false,false},
        {ChaosEffectId::ZoomOut,"effect-17-zoom-out","ZOOM LEJANO",1.0f,false,false},
        {ChaosEffectId::TinyPlayer,"effect-18-tiny-player","JUGADOR MINI",1.0f,false,false},
        {ChaosEffectId::GiantPlayer,"effect-19-giant-player","JUGADOR GIGANTE",1.0f,false,false},
        {ChaosEffectId::InvisiblePlayer,"effect-20-invisible-player","JUGADOR INVISIBLE",1.0f,false,false},
        {ChaosEffectId::GhostTrail,"effect-21-ghost-trail","ESTELA INFINITA",1.0f,false,false},
        {ChaosEffectId::DiscoBg,"effect-22-disco-bg","FONDO DISCO",1.0f,false,false},
        {ChaosEffectId::Grayscale,"effect-23-grayscale","ESCALA DE GRISES",1.0f,false,false},
        {ChaosEffectId::InvertColors,"effect-24-invert-colors","COLORES INVERTIDOS",1.0f,false,false},
        {ChaosEffectId::HighContrast,"effect-25-high-contrast","CONTRASTE EXTREMO",1.0f,false,false},
        {ChaosEffectId::HideHud,"effect-26-hide-hud","OCULTAR HUD",1.0f,false,false},
        {ChaosEffectId::HideBar,"effect-27-hide-progress","SIN BARRA",1.0f,false,false},
