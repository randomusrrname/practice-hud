// Noclip (con precision y limites), Speedhack y Modo Seguro.

#include "common.hpp"

#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

namespace {
    // Estado del noclip del intento actual.
    bool s_wouldDie = false;     // el noclip nos salvo en este paso
    bool s_wouldDieLast = false; // ... y en el paso anterior
    int s_steps = 0;
    int s_deadSteps = 0;

    void resetNoclipState() {
        s_wouldDie = false;
        s_wouldDieLast = false;
        s_steps = 0;
        s_deadSteps = 0;
        phud::g_noclipDeaths = 0;
        phud::g_noclipAcc = 100.f;
    }

    bool accLimitReached() {
        return phud::on("noclip-acc-limit-on")
            && phud::g_noclipAcc < static_cast<float>(phud::num("noclip-acc-limit"));
    }

    bool deathLimitReached() {
        return phud::on("noclip-death-limit-on")
            && phud::g_noclipDeaths >= static_cast<int>(phud::num("noclip-death-limit"));
    }
}

// -------------------------------------------------------------------
// Noclip + Modo Seguro (en PlayLayer)
// -------------------------------------------------------------------
class $modify(PhudCheatsLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        phud::g_deathObject = nullptr;
        resetNoclipState();
        return PlayLayer::init(level, dontCreateObjects);
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        // El spike anti-cheat del juego siempre debe matar.
        if (object == m_anticheatSpike) {
            PlayLayer::destroyPlayer(player, object);
            return;
        }

        if (phud::on("noclip") && !accLimitReached() && !deathLimitReached()) {
            bool p1 = phud::on("noclip-p1") && player == m_player1;
            bool p2 = phud::on("noclip-p2") && player == m_player2;
            if (p1 || p2) {
                // Nos salvamos de una muerte: este intento ya no es limpio.
                s_wouldDie = true;
                phud::g_tripped = true;
                return;
            }
        }

        // Muerte real: recordamos el objeto y, si el Modo Seguro esta
        // activo, el juego la trata como una prueba.
        phud::g_deathObject = object;
        bool wasTest = m_isTestMode;
        if (phud::safeModeActive()) m_isTestMode = true;
        PlayLayer::destroyPlayer(player, object);
        m_isTestMode = wasTest;
    }

    void levelComplete() {
        // Con trucos, el nivel no se marca como completado de verdad.
        bool wasTest = m_isTestMode;
        if (phud::safeModeActive()) m_isTestMode = true;
        PlayLayer::levelComplete();
        m_isTestMode = wasTest;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        phud::g_tripped = false; // intento nuevo, empieza limpio
        phud::g_deathObject = nullptr;
        resetNoclipState();
        // Random seed: cada intento empieza con la misma semilla.
        if (phud::on("random-seed")) {
            GameToolbox::fast_srand(static_cast<uint64_t>(phud::num("random-seed-value")));
        }
    }
};

// Cuenta pasos de fisica para la precision del noclip.
class $modify(PhudNoclipBase, GJBaseGameLayer) {
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);

        auto pl = PlayLayer::get();
        if (!pl || static_cast<GJBaseGameLayer*>(pl) != this) return;
        if (pl->m_hasCompletedLevel || (m_player1 && m_player1->m_isDead)) return;

        ++s_steps;
        if (s_wouldDie) {
            ++s_deadSteps;
            if (!s_wouldDieLast) {
                ++phud::g_noclipDeaths;
                if (deathLimitReached()) {
                    // Llegamos al limite: esta vez si morimos.
                    pl->destroyPlayer(m_player1, nullptr);
                }
            }
        }
        s_wouldDieLast = s_wouldDie;
        s_wouldDie = false;

        phud::g_noclipAcc = s_steps > 0
            ? static_cast<float>(s_steps - s_deadSteps) * 100.f / static_cast<float>(s_steps)
            : 100.f;
    }
};

// -------------------------------------------------------------------
// Speedhack: multiplica el tiempo que ve el juego.
// -------------------------------------------------------------------
class $modify(PhudScheduler, CCScheduler) {
    void update(float dt) {
        if (phud::on("speedhack-on")) {
            auto speed = static_cast<float>(phud::num("speedhack"));
            if (speed > 0.f && speed != 1.f) {
                dt *= speed;
                if (PlayLayer::get()) phud::g_tripped = true;
            }
        }
        CCScheduler::update(dt);
    }
};
