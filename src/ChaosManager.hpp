#pragma once
#include <Geode/Geode.hpp>
#include <random>
#include <string>
#include <vector>

using namespace geode::prelude;

enum class ChaosEffectId {
    CrashGame,
    KickLevel,
    Blackout,
    Whiteout,
    InvertGravity,
    LowGravity,
    HighGravity,
    HyperSpeed,
    SlowMo,
    BulletTime,
    FlipScreenX,
    FlipScreenY,
    SpinScreen,
    ZoomIn,
    ZoomOut,
    ZoomPulse,
    CameraDriftX,
    CameraDriftY,
    CameraLag,
    Earthquake,
    DrunkCam,
    MirrorPulse,
    Grayscale,
    InvertColors,
    HighContrast,
    TunnelVision,
    PixelVibe,
    NeonTint,
    DiscoBg,
    FogRed,
    FogCyan,
    StrobeFlash,
    CrtScanlines,
    Letterbox,
    GiantBanner,
    TinyBanner,
    HideHud,
    HideProgress,
    HideBar,
    TiltHud,
    UpsideHud,
    HudOrbit,
    Fake100,
    Fake0,
    FakeVictoryBanner,
    FakeDeathFlash,
    InvisiblePlayer,
    PlayerBlink,
    GiantPlayer,
    TinyPlayer,
    PlayerShrinkPulse,
    SpinPlayer,
    GhostTrail,
    NoJump,
    AutoJump,
    ReverseInput,
    BouncyFloor,
    IcePhysics,
    WindLeft,
    WindRight,
    GravityFlipSpam,
    RandomGamemode,
    TeleportForward,
    InstantDeath,
    NoclipLite,
    NoclipEmergency,
    NoclipOvercharge,
    CheckpointSpam,
    CheckpointBurst,
    RemoveCheckpoints,
    DoubleAttempts,
    MuteAudio,
    MusicSwapMute,
    SfxSwapMute,
    PitchUp,
    PitchDown,
    EarrapeBoost,
    AudioChop,
    PauseFlicker,
    PopupSpam,
    MicroFreeze,
    HyperTimeJitter,
    DoubleChaos,
    TripleChaos,
    RerollNow,
    CleanseAll
};

struct EffectDefinition {
    ChaosEffectId id;
    const char* settingKey;
    const char* displayName;
    float durationMultiplier = 1.0f;
    bool destructive = false;
    bool instantOnly = false;
};

struct ActiveEffect {
    EffectDefinition def;
    float remaining = 0.0f;
};

struct NoclipState {
    bool enabled = false;
    int wallHits = 0;
    float hitCooldown = 0.0f;
    float drainPerHit = 0.0f;
};

class ChaosManager {
public:
    static ChaosManager& get();

    void tick(PlayLayer* pl, float dt);
    void resetForLevel(PlayLayer* pl);
    void clearAllEffects(PlayLayer* pl);
    bool handleNoclipCollision(PlayLayer* pl, PlayerObject* player, GameObject* obj);
    void triggerRandomEffect(PlayLayer* pl, int depth = 0);
    void applyEffect(PlayLayer* pl, const EffectDefinition& def);
    void revertEffect(PlayLayer* pl, const EffectDefinition& def);
    void showBanner(PlayLayer* pl, const std::string& text, ccColor3B color);
    void setNoclipEnabled(PlayLayer* pl, bool enabled, float drainPerHit = 0.0f);

private:
    ChaosManager();

    std::vector<EffectDefinition> buildCatalog();
    std::vector<EffectDefinition> getEnabledCatalog(bool allowDestructive) const;
    void rollNextCooldown();

    std::vector<EffectDefinition> m_catalog;
    std::vector<ActiveEffect> m_active;
    NoclipState m_noclip;

    std::mt19937 m_rng;
    float m_cooldown = 0.0f;
    float m_warning = 0.0f;
    std::string m_pendingName;

    float m_pulseTimer = 0.0f;
    float m_chopTimer = 0.0f;
    float m_gravSpamTimer = 0.0f;
    float m_discoTimer = 0.0f;
    float m_shakeTimer = 0.0f;
    float m_spinAngle = 0.0f;
};
