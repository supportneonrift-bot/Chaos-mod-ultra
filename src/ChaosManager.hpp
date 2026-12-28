#pragma once
#include <Geode/Geode.hpp>
#include <vector>
#include <string>
#include <random>

enum class ChaosEffectId {
    CrashGame, KickLevel, Blackout, Whiteout, InvertGravity,
    LowGravity, HighGravity, HyperSpeed, SlowMo, BulletTime,
    FlipScreenX, FlipScreenY, SpinScreen, DrunkCam, Earthquake,
    ZoomIn, ZoomOut, TinyPlayer, GiantPlayer, InvisiblePlayer,
    GhostTrail, DiscoBg, Grayscale, InvertColors, HighContrast,
    HideHud, HideProgress, Fake100, Fake0, MuteAudio,
    PitchUp, PitchDown, EarrapeBoost, AutoJump, NoJump,
    ReverseInput, IcePhysics, BouncyFloor, NoclipLite, InstantDeath,
    CheckpointSpam, RemoveCheckpoints, TeleportForward, CameraLag, TunnelVision,
    PixelVibe, TiltHud, SpinPlayer, DoubleAttempts, PopupSpam,
    PauseFlicker, NeonTint, RandomGamemode, DoubleChaos, RerollNow,
    MirrorPulse, ZoomPulse, HudOrbit, PlayerShrinkPulse, FogRed,
    FogCyan, StrobeFlash, CrtScanlines, Letterbox, UpsideHud,
    TinyBanner, GiantBanner, AudioChop, MusicSwapMute, SfxSwapMute,
    HyperTimeJitter, MicroFreeze, WindLeft, WindRight, GravityFlipSpam,
    NoclipEmergency, NoclipOvercharge, CheckpointBurst, FakeDeathFlash, FakeVictoryBanner,
    CameraDriftX, CameraDriftY, PlayerBlink, TripleChaos, CleanseAll
};

struct EffectDefinition {
    ChaosEffectId id;
    const char* settingKey;
    const char* displayName;
    float durationMultiplier;
    bool destructive;
    bool instantOnly;
};

struct ActiveEffect {
    EffectDefinition def;
    float remaining;
};

struct NoclipState {
    bool active = false;
    float charge = 1.0f;
    float drainPerHit = 0.14f;
    float hitCooldown = 0.0f;
    int wallHits = 0;
};

class ChaosManager {
public:
    static ChaosManager& get();

    void resetForLevel(PlayLayer* pl);
    void tick(PlayLayer* pl, float dt);
    void triggerRandomEffect(PlayLayer* pl, int depth = 0);
    void clearAllEffects(PlayLayer* pl);

    bool handleNoclipCollision(PlayLayer* pl, PlayerObject* player, GameObject* obj, float dt = 0.016f);
    bool isNoclipActive() const { return m_noclip.active; }
    float getNoclipCharge() const { return m_noclip.charge; }
    void setNoclipEnabled(PlayLayer* pl, bool enabled, float initialCharge = 1.0f);

private:
    ChaosManager();
    std::vector<EffectDefinition> buildCatalog();
    std::vector<EffectDefinition> getEnabledCatalog(bool allowDestructive) const;

    void applyEffect(PlayLayer* pl, const EffectDefinition& def);
    void revertEffect(PlayLayer* pl, const EffectDefinition& def);
    void showBanner(PlayLayer* pl, const std::string& text, cocos2d::ccColor3B color);
    void updateNoclipHud(PlayLayer* pl);
    void rollNextCooldown();

    std::vector<EffectDefinition> m_catalog;
    std::vector<ActiveEffect> m_active;
    NoclipState m_noclip;
    std::mt19937 m_rng;

    float m_cooldown = 5.0f;
    float m_warning = 0.0f;
    std::string m_pendingName;
    float m_discoTimer = 0.0f;
    float m_shakeTimer = 0.0f;
    float m_spinAngle = 0.0f;
    float m_pulseTimer = 0.0f;
    float m_chopTimer = 0.0f;
    float m_gravSpamTimer = 0.0f;
};
