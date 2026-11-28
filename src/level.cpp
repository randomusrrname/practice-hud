// Hacks de nivel y bypasses de creador:
// No shake, layout mode, all passable, solid wave trail, no level kick,
// copy bypass, verify bypass e indicador de trucos en la pantalla final.

#include "common.hpp"

#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>

using namespace geode::prelude;

// -------------------------------------------------------------------
// No shake + No level kick
// -------------------------------------------------------------------
class $modify(PhudLevelBase, GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (phud::on("no-shake")) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }

    bool shouldExitHackedLevel() {
        if (phud::on("level-kick")) return false;
        return GJBaseGameLayer::shouldExitHackedLevel();
    }
};

// -------------------------------------------------------------------
// Layout mode (simple), all passable, no end shake
// -------------------------------------------------------------------
class $modify(PhudLevelPlay, PlayLayer) {
    void addObject(GameObject* object) {
        if (object && phud::on("layout-mode")) {
            object->m_hasNoGlow = true;
            // 44 = checkpoint de practica; los demas son objetos que el juego necesita.
            int id = object->m_objectID;
            if (object->m_objectType == GameObjectType::Decoration
                && id != 44 && id != 38 && id != 749 && id != 747) {
                object->m_isHide = true;
            }
        }
        PlayLayer::addObject(object);
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        if (!phud::on("all-passable")) return;
        for (auto obj : CCArrayExt<GameObject*>(m_objects)) {
            if (obj) obj->m_isPassable = true;
        }
    }

    void showCompleteEffect() {
        PlayLayer::showCompleteEffect();
        if (phud::on("no-shake")) m_gameState.m_cameraShakeEnabled = false;
    }
};

// -------------------------------------------------------------------
// Solid wave trail
// -------------------------------------------------------------------
class $modify(PhudWavePlayer, PlayerObject) {
    void setupStreak() {
        PlayerObject::setupStreak();
        if (phud::on("solid-wave-trail") && m_waveTrail) {
            m_waveTrail->m_isSolid = true;
            m_waveTrail->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        }
    }
};

// -------------------------------------------------------------------
// Copy bypass: la contrasena 1 significa "copia gratis".
// -------------------------------------------------------------------
class $modify(PhudCopyInfo, LevelInfoLayer) {
    struct Fields {
        int password = 0;
        bool saved = false;
    };

    bool init(GJGameLevel* level, bool challenge) {
        if (level) {
            m_fields->password = static_cast<int>(level->m_password);
            m_fields->saved = true;
            if (phud::on("copy-bypass")) level->m_password = 1;
        }
        return LevelInfoLayer::init(level, challenge);
    }

    void restorePassword() {
        if (m_fields->saved && m_level) m_level->m_password = m_fields->password;
    }

    void onBack(CCObject* sender) {
        this->restorePassword();
        LevelInfoLayer::onBack(sender);
    }

    void confirmClone(CCObject* sender) {
        this->restorePassword();
        LevelInfoLayer::confirmClone(sender);
    }
};

// -------------------------------------------------------------------
// Verify bypass: tus niveles figuran como verificados.
// -------------------------------------------------------------------
class $modify(PhudVerifyEdit, EditLevelLayer) {
    bool init(GJGameLevel* level) {
        if (level && phud::on("verify-bypass")) level->m_isVerified = true;
        return EditLevelLayer::init(level);
    }
};

// -------------------------------------------------------------------
// Indicador en la pantalla final cuando el Modo Seguro actuo.
// -------------------------------------------------------------------
class $modify(PhudEndScreen, EndLevelLayer) {
    void customSetup() {
        EndLevelLayer::customSetup();
        if (!phud::on("endscreen-indicator") || !m_mainLayer) return;
        if (!(phud::g_tripped || phud::cheatsOn())) return;

        auto win = CCDirector::get()->getWinSize();
        auto label = CCLabelBMFont::create(
            phud::on("safe-mode") ? phud::tr("Cheats used - Safe mode").c_str()
                                  : phud::tr("Cheats used").c_str(),
            "bigFont.fnt"
        );
        label->setColor({255, 90, 90});
        label->setScale(0.45f);
        label->setPosition({win.width / 2.f, win.height - 14.f});
        label->setID("cheat-indicator"_spr);
        m_mainLayer->addChild(label, 20);
    }
};
