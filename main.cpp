#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/CCTextureAtlas.hpp>
#include <Geode/modify/CCParticleSystem.hpp>
#include "Stats.hpp"

using namespace geode::prelude;

// ---------------------------------------------------------------------
// Settings cache (reading settings every frame / every particle is slow)
// ---------------------------------------------------------------------
namespace {
    bool g_enabled = true;
    bool g_showOverlay = true;
    int64_t g_maxParticles = 0;
}

$execute {
    g_enabled = Mod::get()->getSettingValue<bool>("enabled");
    g_showOverlay = Mod::get()->getSettingValue<bool>("show_overlay");
    g_maxParticles = Mod::get()->getSettingValue<int64_t>("max_particles_per_system");

    listenForSettingChanges<bool>("enabled", [](bool v) { g_enabled = v; });
    listenForSettingChanges<bool>("show_overlay", [](bool v) { g_showOverlay = v; });
    listenForSettingChanges<int64_t>("max_particles_per_system", [](int64_t v) { g_maxParticles = v; });
}

// ---------------------------------------------------------------------
// Frame timing: runs once per frame, before drawing.
// ---------------------------------------------------------------------
class $modify(DashiumScheduler, CCScheduler) {
    void update(float dt) {
        if (g_enabled) dashium::stats().beginFrame();
        CCScheduler::update(dt);
    }
};

// ---------------------------------------------------------------------
// Batch counting: how many atlas draw calls and quads per frame.
// This is the number a future batching stage should reduce.
// NOTE: if drawQuads() on your GD version already routes through
// drawNumberOfQuads(), this is exact; if the counts look doubled or
// zero, tell me and I'll adjust which function is hooked.
// ---------------------------------------------------------------------
class $modify(DashiumAtlas, CCTextureAtlas) {
    void drawNumberOfQuads(unsigned int n, unsigned int start) {
        if (g_enabled) {
            auto& s = dashium::stats();
            s.pendingBatches += 1;
            s.pendingQuads += n;
        }
        CCTextureAtlas::drawNumberOfQuads(n, start);
    }
};

// ---------------------------------------------------------------------
// Optional particle cap (opt-in, default 0 = off).
// ---------------------------------------------------------------------
class $modify(DashiumParticles, CCParticleSystem) {
    bool addParticle() {
        if (g_enabled && g_maxParticles > 0 &&
            static_cast<int64_t>(m_uParticleCount) >= g_maxParticles) {
            return false;
        }
        return CCParticleSystem::addParticle();
    }
};

// ---------------------------------------------------------------------
// Overlay in PlayLayer
// ---------------------------------------------------------------------
class $modify(DashiumPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* label = nullptr;
        float timer = 0.f;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        // Log GPU info once per level load so bug reports include it.
        log::info("Dashium: GL vendor='{}' renderer='{}' version='{}'",
            reinterpret_cast<const char*>(glGetString(GL_VENDOR)),
            reinterpret_cast<const char*>(glGetString(GL_RENDERER)),
            reinterpret_cast<const char*>(glGetString(GL_VERSION)));

        auto label = CCLabelBMFont::create("Dashium", "chatFont.fnt");
        label->setAnchorPoint({0.f, 1.f});
        label->setScale(0.5f);
        label->setOpacity(190);
        label->setZOrder(10000);
        label->setID("dashium-overlay"_spr);
        auto winSize = CCDirector::get()->getWinSize();
        label->setPosition({6.f, winSize.height - 6.f});
        this->addChild(label);
        m_fields->label = label;
        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto label = m_fields->label;
        if (!label) return;

        label->setVisible(g_enabled && g_showOverlay);

        m_fields->timer += dt;
        if (m_fields->timer < 0.5f) return;
        m_fields->timer = 0.f;

        if (!(g_enabled && g_showOverlay)) return;

        auto& s = dashium::stats();
        label->setString(fmt::format(
            "FPS {:.0f}  1% low {:.0f}\nbatches {}  quads {}",
            s.averageFps(), s.onePercentLowFps(), s.batches, s.quads
        ).c_str());
    }
};
