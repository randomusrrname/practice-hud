// Replay bot: graba tus clicks (frame, boton, abajo/arriba, jugador) y los
// reproduce. Los macros se guardan en <config>/macros/slot<N>.phm
// Experimental: funciona mejor sin cambiar la velocidad ni los FPS entre
// la grabacion y la reproduccion.

#include "common.hpp"

#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

using namespace geode::prelude;

namespace {
    struct Ev {
        unsigned frame;
        int button;
        bool down;
        bool p1;
    };

    std::vector<Ev> s_events;
    size_t s_next = 0;
    bool s_injecting = false;

    enum class Mode { Off, Record, Replay };

    int s_modeCountdown = 0;
    Mode s_mode = Mode::Off;

    // Se lee del ajuste cada ~60 llamadas (la fisica corre muchas veces por segundo).
    Mode mode() {
        if (s_modeCountdown-- <= 0) {
            s_modeCountdown = 60;
            auto s = phud::str("bot-mode");
            s_mode = s == "Record" ? Mode::Record : (s == "Replay" ? Mode::Replay : Mode::Off);
        }
        return s_mode;
    }

    void refreshMode() { s_modeCountdown = 0; }

    std::filesystem::path slotPath() {
        auto dir = std::filesystem::path(phud::configDir()) / "macros";
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        auto slot = static_cast<int>(phud::num("bot-slot"));
        return dir / fmt::format("slot{}.phm", slot);
    }

    void saveMacro() {
        std::ofstream out(slotPath(), std::ios::trunc);
        if (!out) return;
        out << "PHM1\n";
        for (auto const& e : s_events) {
            out << e.frame << ' ' << e.button << ' ' << (e.down ? 1 : 0) << ' ' << (e.p1 ? 1 : 0) << '\n';
        }
    }

    void loadMacro() {
        s_events.clear();
        s_next = 0;
        std::ifstream in(slotPath());
        if (!in) return;
        std::string header;
        std::getline(in, header);
        if (header != "PHM1") return;
        unsigned frame;
        int button, down, p1;
        while (in >> frame >> button >> down >> p1) {
            s_events.push_back(Ev{frame, button, down != 0, p1 != 0});
            if (s_events.size() > 2000000) break;
        }
    }

    void seekTo(unsigned frame) {
        s_next = static_cast<size_t>(std::lower_bound(
            s_events.begin(), s_events.end(), frame,
            [](Ev const& e, unsigned f) { return e.frame < f; }
        ) - s_events.begin());
    }

    bool isPlayLayer(GJBaseGameLayer* layer) {
        auto pl = PlayLayer::get();
        return pl && static_cast<GJBaseGameLayer*>(pl) == layer;
    }
}

namespace phud {
    std::string botStatus() {
        switch (mode()) {
            case Mode::Record: return fmt::format("Rec {}", s_events.size());
            case Mode::Replay: return fmt::format("Replay {}/{}", s_next, s_events.size());
            default: return "Off";
        }
    }
}

class $modify(PhudBotInput, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        bool pl = isPlayLayer(this);
        auto m = mode();

        // En reproduccion ignoramos los clicks reales (solo valen los del macro).
        if (pl && !s_injecting && m == Mode::Replay && !s_events.empty()) return;

        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        if (pl && !s_injecting && m == Mode::Record) {
            s_events.push_back(Ev{m_gameState.m_currentProgress, button, down, isPlayer1});
        }
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);

        if (!isPlayLayer(this) || mode() != Mode::Replay || s_events.empty()) return;

        phud::g_tripped = true; // reproducir un macro cuenta como truco (Modo Seguro)
        auto frame = m_gameState.m_currentProgress;
        s_injecting = true;
        while (s_next < s_events.size() && s_events[s_next].frame <= frame) {
            auto const& e = s_events[s_next++];
            this->handleButton(e.down, e.button, e.p1);
        }
        s_injecting = false;
    }
};

class $modify(PhudBotLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        s_injecting = false;
        refreshMode();
        auto m = mode();
        if (m == Mode::Replay) loadMacro();
        else if (m == Mode::Record) { s_events.clear(); s_next = 0; }
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        refreshMode();
        auto m = mode();
        auto frame = m_gameState.m_currentProgress;

        if (m == Mode::Record) {
            // Al reaparecer (desde el inicio o un checkpoint) se descarta lo
            // grabado despues de ese punto y se suelta el boton.
            if (m_checkpointArray && m_checkpointArray->count() == 0) {
                s_events.clear();
            } else {
                s_events.erase(
                    std::remove_if(s_events.begin(), s_events.end(),
                        [frame](Ev const& e) { return e.frame > frame; }),
                    s_events.end()
                );
            }
            s_events.push_back(Ev{frame, 1, false, true});
            s_events.push_back(Ev{frame, 1, false, false});
        } else if (m == Mode::Replay) {
            seekTo(frame);
        }
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        refreshMode();
        if (mode() == Mode::Record && !s_events.empty()) saveMacro();
    }

    void onQuit() {
        refreshMode();
        if (mode() == Mode::Record && !s_events.empty()) saveMacro();
        PlayLayer::onQuit();
    }
};
