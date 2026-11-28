// Menu de configuracion (GUI propio con FLAlertLayer + nodos de GD).
// v3.4: estilo moderno (esquinas redondeadas), secciones con descripcion,
// interruptores animados, color de acento configurable y animacion al
// abrir / cerrar / cambiar de pestana.

#include "common.hpp"

#include <Geode/ui/GeodeUI.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstring>
#include <string>
#include <string_view>

using namespace geode::prelude;

namespace {
    enum class K { Header, Bool, Num, Choice, File, Action, Info };
    using Opts = std::vector<char const*>;

    struct Row {
        K kind;
        char const* key;
        char const* label;
        double min = 0, max = 0, step = 0;
        bool isInt = false;
        Opts opts;
        char const* desc = nullptr; // texto pequeno bajo el nombre (opcional)
        char const* btn = "Reset";  // texto del boton (solo K::Action)
    };

    struct Page {
        char const* title;
        std::vector<Row> rows;
    };

    Row Sec(char const* l) { return Row{K::Header, "", l}; }
    Row B(char const* k, char const* l, char const* d = nullptr) {
        Row r{K::Bool, k, l};
        r.desc = d;
        return r;
    }
    Row N(char const* k, char const* l, double lo, double hi, double st, bool isInt = false,
          char const* d = nullptr) {
        Row r{K::Num, k, l, lo, hi, st, isInt};
        r.desc = d;
        return r;
    }
    Row C(char const* k, char const* l, Opts o, char const* d = nullptr) {
        Row r{K::Choice, k, l, 0, 0, 0, false, std::move(o)};
        r.desc = d;
        return r;
    }
    Row F(char const* k, char const* l) { return Row{K::File, k, l}; }
    // Texto informativo de dos lineas (l = titulo, d = detalle, p. ej. una ruta).
    Row I(char const* l, char const* d) {
        Row r{K::Info, "", l};
        r.desc = d;
        return r;
    }
    // Accion: `key` dice que hace ("reset-ball", "geode-settings", "edit-search").
    Row A(char const* key, char const* l, char const* d = nullptr, char const* btn = "Reset") {
        Row r{K::Action, key, l};
        r.desc = d;
        r.btn = btn;
        return r;
    }

    // Las tres imagenes van en una sola pagina (con desplazamiento).
    void addImageRows(std::vector<Row>& v, int n, Opts const& slots) {
        static std::array<std::string, 12> keys[3];
        auto& k = keys[n - 1];
        char const* names[7] = {"enabled", "file", "slot", "scale", "opacity", "offset-x", "offset-y"};
        for (int i = 0; i < 7; ++i) k[i] = fmt::format("img{}-{}", n, names[i]);
        static std::array<std::string, 3> titles = {"Image 1", "Image 2", "Image 3"};
        v.push_back(Sec(titles[n - 1].c_str()));
        v.push_back(B(k[0].c_str(), "Enabled"));
        v.push_back(F(k[1].c_str(), "File"));
        v.push_back(C(k[2].c_str(), "Position", slots));
        v.push_back(N(k[3].c_str(), "Scale", 0.05, 3.0, 0.05));
        v.push_back(N(k[4].c_str(), "Opacity", 0, 255, 15, true));
        v.push_back(N(k[5].c_str(), "Offset X", -300, 300, 5, true));
        v.push_back(N(k[6].c_str(), "Offset Y", -300, 300, 5, true));
    }

    void addLabelRows(std::vector<Row>& v, int n, Opts const& slots) {
        static std::array<std::string, 9> keys;
        int b = (n - 1) * 3;
        keys[b] = fmt::format("label{}-enabled", n);
        keys[b + 1] = fmt::format("label{}-slot", n);
        static std::array<std::string, 3> titles = {"Label 1", "Label 2", "Label 3"};
        v.push_back(Sec(titles[n - 1].c_str()));
        v.push_back(B(keys[b].c_str(), "Enabled"));
        v.push_back(C(keys[b + 1].c_str(), "Position", slots));
        v.push_back(A("geode-settings", "Text", "Edit it in the mod settings", "Edit"));
    }

    constexpr char const* kSearchTitle = "Search";

    std::string const& macroDir() {
        static std::string const dir = phud::configDir() + "/macros";
        return dir;
    }

    std::vector<Page> const& pages() {
        static std::vector<Page> const p = [] {
            Opts slots(phud::kSlots.begin(), phud::kSlots.end());
            Opts langs = {"English", "Espa\xC3\xB1ol"};
            Opts accents = {"Blue", "Purple", "Pink", "Red", "Orange", "Green", "Cyan", "Mauve", "Teal"};
            Opts themes = {"Default", "Catppuccin Macchiato", "Midnight", "Light"};
            Opts botModes = {"Off", "Record", "Replay"};
            std::vector<Page> v;
            v.push_back(Page{"General", {
                Sec("Interface"),
                C("language", "Language", langs, "Menu and HUD language"),
                C("theme", "Theme", themes, "Colors of this menu"),
                C("accent", "Accent color", accents, "Highlight color of this menu"),
                Sec("Overlay"),
                B("show-hud", "Show HUD", "Stats on screen while playing"),
                B("ball-hide-ingame", "Hide ball while playing", "Reappears when you pause"),
                A("reset-ball", "Floating ball", "Move it back to the default spot"),
                Sec("Settings"),
                A("geode-settings", "All settings", "Open the full Geode settings screen", "Open")
            }});
            v.push_back(Page{"Player", {
                Sec("Safety"),
                B("safe-mode", "Safe mode", "Attempts with cheats save no progress"),
                Sec("Noclip"),
                B("noclip", "Noclip", "Pass through obstacles"),
                B("noclip-p1", "Noclip P1"),
                B("noclip-p2", "Noclip P2"),
                B("noclip-acc-limit-on", "Accuracy limit", "Die if accuracy falls below the limit"),
                N("noclip-acc-limit", "Min accuracy (%)", 1.0, 100.0, 1.0),
                B("noclip-death-limit-on", "Death limit", "Die after this many noclip deaths"),
                N("noclip-death-limit", "Max deaths", 1, 100, 1, true),
                Sec("Speed"),
                B("speedhack-on", "Speedhack", "Changes the game speed"),
                N("speedhack", "Speed", 0.1, 5.0, 0.1),
                Sec("Movement"),
                B("jump-hack", "Jump hack", "Jump in mid-air")
            }});
            v.push_back(Page{"Practice", {
                Sec("Practice mode"),
                B("practice-music", "Practice music", "Level music plays in practice mode"),
                B("auto-practice", "Auto practice", "Enters practice as the level starts"),
                B("no-death-effect", "No death effect", "Removes the death explosion"),
                B("checkpoint-limit", "No checkpoint limit", "Unlimited checkpoints in practice"),
                Sec("Respawn"),
                B("respawn-delay-on", "Respawn delay", "Change the time before you respawn"),
                N("respawn-delay", "Delay (seconds)", 0.0, 2.0, 0.05),
                Sec("Frame stepper"),
                B("frame-stepper", "Frame stepper", "Freezes the game, step with the on-screen arrows"),
                N("stepper-ticks", "Ticks per step", 1, 16, 1, true, "The game runs at 240 ticks per second")
            }});
            v.push_back(Page{"Level", {
                Sec("Mirror portals"),
                B("no-mirror", "No mirror portal", "Mirror portals do not flip the screen"),
                B("instant-mirror", "Instant mirror", "Mirror portals flip with no animation"),
                Sec("Layout"),
                B("layout-mode", "Layout mode", "Hides decorations and glow"),
                B("all-passable", "All passable", "Pass through every solid block"),
                Sec("Random"),
                B("random-seed", "Random seed", "Random triggers repeat every attempt"),
                N("random-seed-value", "Seed", 0, 999999, 1, true),
                Sec("Camera"),
                B("no-shake", "No shake", "Removes camera shake and the end shake")
            }});
            v.push_back(Page{"Visual", {
                Sec("Effects"),
                B("no-glow", "No glow", "Removes the glow from objects"),
                B("no-respawn-flash", "No respawn flash", "Removes the flash when you respawn"),
                B("no-music-fadeout", "No music fade out", "Music keeps playing when you die"),
                B("solid-wave-trail", "Solid wave trail", "Wave trail without the faded look"),
                Sec("Performance"),
                B("fps-bypass", "FPS bypass", "Raises the frame cap (limited by your screen)"),
                N("fps-target", "FPS target", 30, 360, 10, true)
            }});
            v.push_back(Page{"Hitboxes", {
                Sec("Hitboxes"),
                B("show-hitboxes", "Show hitboxes", "Draws the collision boxes"),
                Sec("Types"),
                B("hitbox-solids", "Solids"),
                B("hitbox-hazards", "Hazards"),
                B("hitbox-others", "Others"),
                N("hitbox-fill", "Fill", 0.0, 1.0, 0.05),
                Sec("Extras"),
                B("hitbox-death-only", "Only death object", "After dying, only the object that killed you"),
                B("hitbox-trail", "Hitbox trail", "Draws the player's path behind it"),
                N("hitbox-trail-length", "Trail length", 10, 600, 10, true)
            }});
            v.push_back(Page{"Bypass", {
                Sec("Local only"),
                B("unlock-icons", "Unlock icons", "All icons, colors and trails"),
                B("unlock-shops", "Unlock shops", "Opens the secret shops"),
                B("unlock-main-levels", "Unlock main levels", "No coin requirement"),
                B("unlock-paths", "Unlock paths"),
                B("unlock-music-customizer", "Unlock music customizer"),
                B("char-limit", "No char limit", "No limit in text fields"),
                Sec("Levels"),
                B("level-kick", "No level kick", "Do not get kicked from modified levels"),
                B("copy-bypass", "Copy bypass", "Copy levels that are not copyable"),
                B("verify-bypass", "Verify bypass", "Your levels count as verified"),
                B("endscreen-indicator", "Cheat indicator", "Shows 'Cheats used' on the end screen")
            }});
            v.push_back(Page{"Bot", {
                Sec("Replay bot"),
                C("bot-mode", "Mode", botModes, "Record your clicks, then replay them"),
                N("bot-slot", "Macro slot", 1, 9, 1, true, "Each slot is a separate macro file"),
                I("Macros are saved in:", macroDir().c_str())
            }});
            v.push_back(Page{"HUD", {
                Sec("Position"),
                C("slot-fps", "FPS", slots),
                C("slot-cps", "CPS", slots),
                C("slot-maxcps", "Max CPS", slots),
                C("slot-clicks", "Clicks", slots),
                C("slot-attempt", "Attempt", slots),
                C("slot-percent", "Percent", slots),
                C("slot-noclip-acc", "Noclip accuracy", slots),
                C("slot-noclip-deaths", "Noclip deaths", slots),
                B("merge-cps-clicks", "Merge CPS + Clicks"),
                Sec("Style"),
                N("hud-scale", "Text size", 0.2, 1.0, 0.05),
                N("hud-opacity", "Text opacity", 30, 255, 15, true)
            }});
            {
                Page labels{"Labels", {}};
                labels.rows.push_back(A("geode-settings", "How it works",
                    "Text uses {fps} {cps} {percent}... see settings", "Help"));
                for (int n = 1; n <= 3; ++n) addLabelRows(labels.rows, n, slots);
                v.push_back(std::move(labels));
            }
            {
                Page images{"Images", {}};
                static std::string const imgDir = phud::imagesDir();
                images.rows.push_back(I("Put PNG files in:", imgDir.c_str()));
                for (int n = 1; n <= 3; ++n) addImageRows(images.rows, n, slots);
                v.push_back(std::move(images));
            }
            v.push_back(Page{kSearchTitle, {}}); // se rellena al abrir (ver searchPage)
            return v;
        }();
        return p;
    }

    // Pagina de busqueda: filas de todas las paginas cuyo nombre contiene el texto.
    std::string lower(std::string s) {
        for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return s;
    }

    Page& searchPage() {
        static Page page{kSearchTitle, {}};
        return page;
    }

    void rebuildSearch() {
        auto& page = searchPage();
        page.rows.clear();
        auto q = lower(phud::str("search-query"));
        page.rows.push_back(Sec("Search"));
        page.rows.push_back(A("edit-search", q.empty() ? "Search text" : "Search text", q.empty()
            ? "Tap Edit, type a name and come back" : "Showing matches below", "Edit"));
        if (q.empty()) return;
        for (auto const& pg : pages()) {
            if (std::strcmp(pg.title, kSearchTitle) == 0) continue;
            for (auto const& r : pg.rows) {
                if (r.kind == K::Header || r.kind == K::Action) continue;
                auto name = lower(phud::tr(r.label)) + " " + lower(r.label);
                if (name.find(q) != std::string::npos) page.rows.push_back(r);
            }
        }
    }

    int searchIndex() {
        return static_cast<int>(pages().size()) - 1;
    }

    std::string valueText(Row const& r) {
        auto mod = Mod::get();
        switch (r.kind) {
            case K::Num:
                if (r.isInt) return fmt::format("{}", mod->getSettingValue<int64_t>(r.key));
                return fmt::format("{:.2f}", mod->getSettingValue<double>(r.key));
            case K::Choice: {
                auto v = phud::str(r.key);
                if (v == "Espa\xC3\xB1ol") return "Espanol";
                return phud::tr(v);
            }
            case K::File: {
                auto v = phud::str(r.key);
                return v.empty() ? phud::tr("None") : v;
            }
            default: return "";
        }
    }

    ccColor3B accentFor(std::string const& n) {
        if (n == "Purple") return ccColor3B{170, 124, 255};
        if (n == "Pink") return ccColor3B{255, 124, 184};
        if (n == "Red") return ccColor3B{255, 104, 108};
        if (n == "Orange") return ccColor3B{255, 164, 74};
        if (n == "Green") return ccColor3B{92, 214, 140};
        if (n == "Cyan") return ccColor3B{72, 204, 232};
        if (n == "Mauve") return ccColor3B{198, 160, 246};
        if (n == "Teal") return ccColor3B{139, 213, 202};
        return ccColor3B{108, 140, 255}; // Blue
    }

    std::string upper(std::string s) {
        for (auto& ch : s) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        return s;
    }

    struct Theme {
        ccColor3B line, bg, side, panel, row, field, tab, text, sub, off, knob, dark;
    };

    Theme themeFor(std::string const& n) {
        if (n == "Catppuccin Macchiato") {
            return Theme{{73, 77, 100}, {36, 39, 58}, {24, 25, 38}, {30, 32, 48}, {54, 58, 79}, {73, 77, 100},
                         {45, 49, 69}, {202, 211, 245}, {165, 173, 203}, {91, 96, 120}, {202, 211, 245}, {24, 25, 38}};
        }
        if (n == "Midnight") {
            return Theme{{36, 36, 50}, {12, 12, 16}, {8, 8, 12}, {18, 18, 24}, {28, 28, 38}, {40, 40, 54},
                         {22, 22, 30}, {230, 230, 240}, {130, 134, 160}, {58, 60, 80}, {236, 238, 248}, {10, 10, 16}};
        }
        if (n == "Light") {
            return Theme{{196, 201, 224}, {236, 238, 246}, {222, 225, 238}, {246, 247, 252}, {226, 229, 242},
                         {206, 211, 232}, {228, 231, 244}, {30, 34, 52}, {96, 103, 134}, {170, 176, 204},
                         {255, 255, 255}, {24, 26, 40}};
        }
        return Theme{{50, 56, 84}, {26, 29, 44}, {20, 22, 34}, {31, 35, 53}, {41, 46, 69}, {55, 61, 92},
                     {32, 36, 56}, {232, 234, 244}, {138, 145, 175}, {70, 76, 108}, {236, 238, 248}, {18, 20, 32}};
    }

    // Altura de una fila en el panel y espacio disponible (ver buildRows).
    float rowHeight(Row const& r) {
        if (r.kind == K::Header) return 18.f;
        if (r.kind == K::Info) return 30.f;
        return (r.desc ? 32.f : 22.f) + 2.f;
    }
    constexpr float kPaneSpace = 240.f;

    // Reparte las filas en "bloques" que caben en pantalla. Devuelve el indice
    // de la primera fila de cada bloque.
    std::vector<size_t> chunkStarts(Page const& page) {
        std::vector<size_t> starts{0};
        float used = 0.f;
        for (size_t i = 0; i < page.rows.size(); ++i) {
            float h = rowHeight(page.rows[i]);
            bool header = page.rows[i].kind == K::Header;
            float need = header && i + 1 < page.rows.size() ? h + rowHeight(page.rows[i + 1]) : h;
            if (used > 0.f && used + need > kPaneSpace) {
                starts.push_back(i);
                used = 0.f;
            }
            used += h;
        }
        return starts;
    }

    // ---- Dibujo: rectangulos redondeados con CCDrawNode ----

    constexpr float kPi = 3.14159265f;

    ccColor4F col4(ccColor3B c, GLubyte a = 255) {
        return ccColor4F{c.r / 255.f, c.g / 255.f, c.b / 255.f, a / 255.f};
    }

    std::vector<CCPoint> roundedPts(float w, float h, float r) {
        r = std::min(r, std::min(w, h) / 2.f);
        constexpr int steps = 7;
        float cx[4] = {w - r, r, r, w - r};
        float cy[4] = {h - r, h - r, r, r};
        std::vector<CCPoint> p;
        p.reserve(4 * (steps + 1));
        for (int c = 0; c < 4; ++c) {
            for (int i = 0; i <= steps; ++i) {
                float a = (90.f * static_cast<float>(c) + 90.f * static_cast<float>(i) / steps) * kPi / 180.f;
                p.push_back(CCPoint{cx[c] + r * std::cos(a), cy[c] + r * std::sin(a)});
            }
        }
        return p;
    }

    // Rectangulo redondeado centrado (ancla 0.5, 0.5) de tamano exacto w x h.
    CCDrawNode* rr(float w, float h, float r, ccColor3B c, GLubyte a = 255) {
        auto d = CCDrawNode::create();
        d->m_bUseArea = false;
        d->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        d->setContentSize({w, h});
        d->setAnchorPoint({0.5f, 0.5f});
        auto pts = roundedPts(w, h, r);
        d->drawPolygon(pts.data(), static_cast<unsigned int>(pts.size()), col4(c, a), 0.f,
                       ccColor4F{0.f, 0.f, 0.f, 0.f});
        return d;
    }

    // Rectangulo plano (se usa como area tocable invisible, opacidad 0).
    CCLayerColor* flat(float w, float h, ccColor3B c, GLubyte op = 255) {
        auto l = CCLayerColor::create(ccColor4B{c.r, c.g, c.b, op}, w, h);
        l->ignoreAnchorPointForPosition(false);
        l->setAnchorPoint({0.5f, 0.5f});
        return l;
    }

    // Triangulo pequeno (flecha) dibujado alrededor de (0, 0).
    CCDrawNode* tri(bool right, ccColor3B c) {
        auto d = CCDrawNode::create();
        d->m_bUseArea = false;
        d->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        std::array<CCPoint, 3> t = right
            ? std::array<CCPoint, 3>{CCPoint{-2.5f, 4.f}, CCPoint{-2.5f, -4.f}, CCPoint{3.5f, 0.f}}
            : std::array<CCPoint, 3>{CCPoint{2.5f, 4.f}, CCPoint{2.5f, -4.f}, CCPoint{-3.5f, 0.f}};
        d->drawPolygon(t.data(), 3, col4(c), 0.f, ccColor4F{0.f, 0.f, 0.f, 0.f});
        return d;
    }

    void addLine(CCDrawNode* d, CCPoint a, CCPoint b, float thick, ccColor3B c) {
        float dx = b.x - a.x;
        float dy = b.y - a.y;
        float len = std::max(0.001f, std::hypot(dx, dy));
        float nx = -dy / len * thick / 2.f;
        float ny = dx / len * thick / 2.f;
        std::array<CCPoint, 4> q = {
            CCPoint{a.x + nx, a.y + ny}, CCPoint{a.x - nx, a.y - ny},
            CCPoint{b.x - nx, b.y - ny}, CCPoint{b.x + nx, b.y + ny}
        };
        d->drawPolygon(q.data(), 4, col4(c), 0.f, ccColor4F{0.f, 0.f, 0.f, 0.f});
    }

    CCDrawNode* xMark(ccColor3B c) {
        auto d = CCDrawNode::create();
        d->m_bUseArea = false;
        d->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        addLine(d, {-4.f, -4.f}, {4.f, 4.f}, 1.8f, c);
        addLine(d, {-4.f, 4.f}, {4.f, -4.f}, 1.8f, c);
        return d;
    }

    CCLabelBMFont* text(std::string const& str, ccColor3B c, float maxW, float scale = 0.7f) {
        auto l = CCLabelBMFont::create(str.c_str(), "chatFont.fnt");
        l->setColor(c);
        l->limitLabelWidth(maxW, scale, 0.25f);
        return l;
    }

    // Si esta version de Geode tiene m_noElasticity, apagamos la animacion
    // elastica nativa para usar la nuestra. Si no existe, no hace nada.
    template <class T>
    void noElastic(T* t) {
        if constexpr (requires { t->m_noElasticity = true; }) t->m_noElasticity = true;
    }
}

class PhudGui : public FLAlertLayer {
protected:
    static inline int s_page = 0;
    static inline int s_chunk = 0;
    static inline PhudGui* s_open = nullptr;

    struct Sw {
        CCNode* on = nullptr;
        CCNode* knob = nullptr;
        CCPoint at;
    };

    CCNode* m_root = nullptr;    // centro de la pantalla; aqui se anima la escala
    CCNode* m_chrome = nullptr;  // barra lateral + cabecera (se reconstruye)
    CCNode* m_pane = nullptr;    // filas de la pagina (se reconstruye / se desliza)
    CCMenu* m_paneMenu = nullptr;
    std::vector<CCLabelBMFont*> m_values;
    std::vector<Sw> m_sw;
    ccColor3B m_accent{108, 140, 255};
    bool m_closing = false;
    bool m_slideNext = false;

    // Medidas (el origen es el centro de la pantalla).
    static constexpr float kW = 470.f;
    static constexpr float kH = 304.f;
    static constexpr float kSideW = 118.f;
    static constexpr float kSideCx = -kW / 2.f + 8.f + kSideW / 2.f;
    static constexpr float kPanelL = -kW / 2.f + 8.f + kSideW + 8.f;
    static constexpr float kPanelR = kW / 2.f - 8.f;
    static constexpr float kPanelW = kPanelR - kPanelL;
    static constexpr float kPanelCx = (kPanelL + kPanelR) / 2.f;

    // Paleta (cambia con el tema).
    Theme m_t = themeFor("Default");
    CCNode* m_bg = nullptr;      // fondo del menu (se reconstruye al cambiar de tema)

    bool setup() {
        if (!FLAlertLayer::init(150)) return false;
        noElastic(this);

        m_mainLayer = CCLayer::create();
        this->addChild(m_mainLayer);

        auto win = CCDirector::get()->getWinSize();
        m_root = CCNode::create();
        m_root->setPosition({win.width / 2.f, win.height / 2.f});
        m_mainLayer->addChild(m_root);

        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition({0.f, 0.f});
        m_buttonMenu->setTouchPriority(-501);
        m_root->addChild(m_buttonMenu, 10);

        this->setTouchEnabled(true);
        this->setKeypadEnabled(true);

        this->build(false);

        // Animacion de apertura.
        m_root->setScale(0.9f);
        m_root->runAction(CCEaseBackOut::create(CCScaleTo::create(0.22f, 1.f)));

        s_open = this;
        return true;
    }

    // Boton con fondo redondeado y texto centrado.
    CCMenuItemSpriteExtra* labelButton(std::string const& str, float w, float h, ccColor3B bg,
                                       ccColor3B fg, SEL_MenuHandler cb) {
        auto b = rr(w, h, std::min(h / 2.f, 9.f), bg);
        auto l = text(str, fg, w - 12.f, 0.7f);
        l->setPosition({w / 2.f, h / 2.f});
        b->addChild(l);
        auto btn = CCMenuItemSpriteExtra::create(b, this, cb);
        btn->m_scaleMultiplier = 1.04f;
        return btn;
    }

    // Area tocable invisible.
    CCMenuItemSpriteExtra* hitArea(float w, float h, int tag, SEL_MenuHandler cb) {
        auto n = flat(w, h, m_t.row, 0);
        auto btn = CCMenuItemSpriteExtra::create(n, this, cb);
        btn->m_scaleMultiplier = 1.f;
        btn->setTag(tag);
        return btn;
    }

    Page const& curPage() const {
        return s_page == searchIndex() ? searchPage() : pages()[s_page];
    }

    // Fondo: sombra, borde, tarjeta, barra lateral y panel (depende del tema).
    void buildBackground() {
        auto shadow = rr(kW + 8.f, kH + 8.f, 18.f, ccColor3B{0, 0, 0}, 90);
        shadow->setPosition({0.f, -3.f});
        m_bg->addChild(shadow, 0);
        m_bg->addChild(rr(kW, kH, 14.f, m_t.line), 0);
        m_bg->addChild(rr(kW - 3.f, kH - 3.f, 13.f, m_t.bg), 0);
        auto side = rr(kSideW, kH - 16.f, 10.f, m_t.side);
        side->setPosition({kSideCx, 0.f});
        m_bg->addChild(side, 1);
        auto panel = rr(kPanelW, kH - 16.f, 10.f, m_t.panel);
        panel->setPosition({kPanelCx, 0.f});
        m_bg->addChild(panel, 1);
    }

    void build(bool slide) {
        int n = static_cast<int>(pages().size());
        s_page = ((s_page % n) + n) % n;
        if (s_page == searchIndex()) rebuildSearch();
        auto const& page = curPage();
        m_t = themeFor(phud::str("theme"));
        m_accent = accentFor(phud::str("accent"));

        auto starts = chunkStarts(page);
        s_chunk = std::clamp(s_chunk, 0, static_cast<int>(starts.size()) - 1);

        m_buttonMenu->removeAllChildrenWithCleanup(true);
        if (m_bg) m_bg->removeFromParentAndCleanup(true);
        if (m_chrome) m_chrome->removeFromParentAndCleanup(true);
        if (m_pane) m_pane->removeFromParentAndCleanup(true);

        m_bg = CCNode::create();
        m_root->addChild(m_bg, 0);
        this->buildBackground();

        m_chrome = CCNode::create();
        m_root->addChild(m_chrome, 3);
        m_pane = CCNode::create();
        m_root->addChild(m_pane, 4);
        m_paneMenu = CCMenu::create();
        m_paneMenu->setPosition({0.f, 0.f});
        m_paneMenu->setTouchPriority(-501);
        m_pane->addChild(m_paneMenu, 5);

        m_values.assign(page.rows.size(), nullptr);
        m_sw.assign(page.rows.size(), Sw{});

        this->buildChrome(page, n, static_cast<int>(starts.size()));
        this->buildRows(page, starts);

        if (slide) {
            m_pane->setPosition({8.f, 0.f});
            m_pane->runAction(CCEaseSineOut::create(CCMoveTo::create(0.14f, CCPoint{0.f, 0.f})));
        }
    }

    void buildChrome(Page const& page, int n, int chunks) {
        auto const& all = pages();

        // ---- Barra lateral ----
        auto title = text("Practice Suite", m_accent, kSideW - 14.f, 0.8f);
        title->setPosition({kSideCx, 128.f});
        m_chrome->addChild(title);
        auto ver = text(Mod::get()->getVersion().toVString(), m_t.sub, kSideW - 14.f, 0.45f);
        ver->setPosition({kSideCx, 115.f});
        m_chrome->addChild(ver);

        for (int i = 0; i < n; ++i) {
            bool sel = (i == s_page);
            auto btn = this->labelButton(phud::tr(all[i].title), kSideW - 14.f, 17.f,
                sel ? m_accent : m_t.tab, sel ? m_t.dark : m_t.text, menu_selector(PhudGui::onTab));
            btn->m_scaleMultiplier = 1.02f;
            btn->setTag(i);
            btn->setPosition({kSideCx, 98.f - static_cast<float>(i) * 19.f});
            m_buttonMenu->addChild(btn);
        }

        // ---- Cabecera del panel ----
        auto bar = rr(3.f, 14.f, 1.5f, m_accent);
        bar->setPosition({kPanelL + 12.f, 130.f});
        m_chrome->addChild(bar);
        auto pt = text(phud::tr(page.title), m_t.text, 190.f, 0.85f);
        pt->setAnchorPoint({0.f, 0.5f});
        pt->setPosition({kPanelL + 22.f, 130.f});
        m_chrome->addChild(pt);

        auto closeBase = rr(24.f, 24.f, 12.f, m_t.row);
        auto x = xMark(m_t.text);
        x->setPosition({12.f, 12.f});
        closeBase->addChild(x);
        auto close = CCMenuItemSpriteExtra::create(closeBase, this, menu_selector(PhudGui::onClose));
        close->m_scaleMultiplier = 1.1f;
        close->setPosition({kPanelR - 18.f, 130.f});
        m_buttonMenu->addChild(close);

        // Flechas para pasar de bloque cuando la pagina tiene muchas filas.
        if (chunks > 1) {
            for (int dir = 0; dir < 2; ++dir) {
                auto base = rr(24.f, 20.f, 8.f, m_t.row);
                auto arrow = tri(dir == 1, m_accent);
                arrow->setPosition({12.f, 10.f});
                base->addChild(arrow);
                auto btn = CCMenuItemSpriteExtra::create(base, this, menu_selector(PhudGui::onNav));
                btn->m_scaleMultiplier = 1.1f;
                btn->setTag(dir);
                btn->setPosition({dir == 0 ? kPanelR - 108.f : kPanelR - 52.f, 130.f});
                m_buttonMenu->addChild(btn);
            }
            auto cnt = text(fmt::format("{}/{}", s_chunk + 1, chunks), m_t.sub, 40.f, 0.6f);
            cnt->setPosition({kPanelR - 80.f, 130.f});
            m_chrome->addChild(cnt);
        }
    }

    void buildRows(Page const& page, std::vector<size_t> const& starts) {
        float cardW = kPanelW - 16.f;
        float cardL = kPanelCx - cardW / 2.f;
        float cardR = kPanelCx + cardW / 2.f;
        float cursor = 118.f;

        size_t first = starts[static_cast<size_t>(s_chunk)];
        size_t last = static_cast<size_t>(s_chunk) + 1 < starts.size()
            ? starts[static_cast<size_t>(s_chunk) + 1] : page.rows.size();

        for (size_t i = first; i < last; ++i) {
            auto const& r = page.rows[i];

            if (r.kind == K::Header) {
                auto t = text(upper(phud::tr(r.label)), m_accent, cardW - 8.f, 0.5f);
                t->setAnchorPoint({0.f, 0.5f});
                t->setPosition({cardL + 4.f, cursor - 11.f});
                m_pane->addChild(t, 1);
                cursor -= 18.f;
                continue;
            }

            if (r.kind == K::Info) {
                auto a = text(phud::tr(r.label), m_t.sub, cardW - 20.f, 0.55f);
                a->setPosition({kPanelCx, cursor - 8.f});
                m_pane->addChild(a, 1);
                if (r.desc) {
                    auto b = text(r.desc, ccColor3B{110, 116, 146}, cardW - 20.f, 0.45f);
                    b->setPosition({kPanelCx, cursor - 20.f});
                    m_pane->addChild(b, 1);
                }
                cursor -= 30.f;
                continue;
            }

            float h = r.desc ? 32.f : 22.f;
            float y = cursor - h / 2.f;
            cursor -= h + 2.f;

            auto card = rr(cardW, h, 8.f, m_t.row);
            card->setPosition({kPanelCx, y});
            m_pane->addChild(card, 0);

            float reserve = r.kind == K::Bool ? 62.f : (r.kind == K::Action ? 92.f : 150.f);
            auto label = text(phud::tr(r.label), m_t.text, cardW - 12.f - reserve, 0.7f);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({cardL + 12.f, r.desc ? y + 7.f : y});
            m_pane->addChild(label, 1);
            if (r.desc) {
                auto d = text(phud::tr(r.desc), m_t.sub, cardW - 12.f - reserve, 0.5f);
                d->setAnchorPoint({0.f, 0.5f});
                d->setPosition({cardL + 12.f, y - 8.f});
                m_pane->addChild(d, 1);
            }

            if (r.kind == K::Bool) {
                CCPoint at{cardR - 12.f - 17.f, y};
                auto offT = rr(34.f, 18.f, 9.f, m_t.off);
                offT->setPosition(at);
                m_pane->addChild(offT, 1);
                auto onT = rr(34.f, 18.f, 9.f, m_accent);
                onT->setPosition(at);
                m_pane->addChild(onT, 2);
                auto knob = rr(14.f, 14.f, 7.f, m_t.knob);
                m_pane->addChild(knob, 3);
                m_sw[i] = Sw{onT, knob, at};
                this->applySwitch(i, phud::on(r.key), false);

                auto hit = this->hitArea(cardW, h, static_cast<int>(i), menu_selector(PhudGui::onBool));
                hit->setPosition({kPanelCx, y});
                m_paneMenu->addChild(hit);
            } else if (r.kind == K::Action) {
                auto b = this->labelButton(phud::tr(r.btn), 64.f, 18.f, m_accent, m_t.dark,
                    menu_selector(PhudGui::onAction));
                b->setTag(static_cast<int>(i));
                b->setPosition({cardR - 8.f - 32.f, y});
                m_paneMenu->addChild(b);
            } else {
                float fw = 118.f;
                float fx = cardR - 8.f - fw / 2.f;
                auto field = rr(fw, 18.f, 9.f, m_t.field);
                field->setPosition({fx, y});
                m_pane->addChild(field, 1);

                auto la = tri(false, m_accent);
                la->setPosition({fx - fw / 2.f + 13.f, y});
                m_pane->addChild(la, 2);
                auto ra = tri(true, m_accent);
                ra->setPosition({fx + fw / 2.f - 13.f, y});
                m_pane->addChild(ra, 2);

                auto val = text(valueText(r), m_t.text, 74.f, 0.65f);
                val->setPosition({fx, y});
                m_pane->addChild(val, 2);
                m_values[i] = val;

                int base = static_cast<int>(i) * 2;
                auto lb = this->hitArea(30.f, h, base, menu_selector(PhudGui::onStep));
                lb->setPosition({fx - fw / 2.f + 15.f, y});
                m_paneMenu->addChild(lb);
                auto rb = this->hitArea(30.f, h, base + 1, menu_selector(PhudGui::onStep));
                rb->setPosition({fx + fw / 2.f - 15.f, y});
                m_paneMenu->addChild(rb);
                auto mb = this->hitArea(fw - 60.f, h, base + 1, menu_selector(PhudGui::onStep));
                mb->setPosition({fx, y});
                m_paneMenu->addChild(mb);
            }
        }
    }

    // Mueve la bolita del interruptor y muestra / oculta el fondo de color.
    void applySwitch(size_t i, bool v, bool animate) {
        if (i >= m_sw.size() || !m_sw[i].knob) return;
        auto& s = m_sw[i];
        s.on->setVisible(v);
        CCPoint to{s.at.x + (v ? 8.f : -8.f), s.at.y};
        s.knob->stopAllActions();
        if (animate) s.knob->runAction(CCEaseSineOut::create(CCMoveTo::create(0.12f, to)));
        else s.knob->setPosition(to);
    }

    void onRebuild(float) {
        bool slide = m_slideNext;
        m_slideNext = false;
        this->build(slide);
    }

    // Reconstruir dentro de un callback de boton puede liberar el boton
    // que se esta usando: se hace un instante despues.
    void deferRebuild() {
        this->scheduleOnce(schedule_selector(PhudGui::onRebuild), 0.f);
    }

    void onTab(CCObject* sender) {
        if (m_closing) return;
        int tag = static_cast<CCNode*>(sender)->getTag();
        if (tag == s_page) return;
        s_page = tag;
        s_chunk = 0;
        m_slideNext = true;
        this->deferRebuild();
    }

    void onBool(CCObject* sender) {
        if (m_closing) return;
        size_t i = static_cast<size_t>(static_cast<CCNode*>(sender)->getTag());
        auto const& r = curPage().rows[i];
        bool v = !phud::on(r.key);
        (void)Mod::get()->setSettingValue<bool>(r.key, v);
        this->applySwitch(i, v, true);
    }

    void onStep(CCObject* sender) {
        if (m_closing) return;
        int tag = static_cast<CCNode*>(sender)->getTag();
        size_t i = static_cast<size_t>(tag / 2);
        int dir = (tag % 2) ? 1 : -1;
        auto const& r = curPage().rows[i];
        auto mod = Mod::get();

        if (r.kind == K::Num) {
            double cur = r.isInt
                ? static_cast<double>(mod->getSettingValue<int64_t>(r.key))
                : mod->getSettingValue<double>(r.key);
            double v = std::round((cur + dir * r.step) / r.step) * r.step;
            v = std::clamp(v, r.min, r.max);
            if (r.isInt) (void)mod->setSettingValue<int64_t>(r.key, static_cast<int64_t>(std::llround(v)));
            else (void)mod->setSettingValue<double>(r.key, v);
        } else if (r.kind == K::Choice) {
            auto cur = phud::str(r.key);
            int count = static_cast<int>(r.opts.size());
            int idx = 0;
            for (int j = 0; j < count; ++j) {
                if (cur == r.opts[j]) idx = j;
            }
            idx = (idx + dir + count) % count;
            (void)mod->setSettingValue<std::string>(r.key, std::string(r.opts[idx]));
            if (std::strcmp(r.key, "language") == 0 || std::strcmp(r.key, "accent") == 0
                || std::strcmp(r.key, "theme") == 0) {
                this->deferRebuild(); // cambian textos / colores de todo el menu
                return;
            }
        } else if (r.kind == K::File) {
            std::vector<std::string> files = {""};
            for (auto& f : phud::listImages()) files.push_back(f);
            auto cur = phud::str(r.key);
            int count = static_cast<int>(files.size());
            int idx = 0;
            for (int j = 0; j < count; ++j) {
                if (cur == files[j]) idx = j;
            }
            idx = (idx + dir + count) % count;
            (void)mod->setSettingValue<std::string>(r.key, files[idx]);
        }

        if (i < m_values.size() && m_values[i]) {
            m_values[i]->setString(valueText(r).c_str());
            m_values[i]->limitLabelWidth(74.f, 0.65f, 0.25f);
        }
    }

    void onNav(CCObject* sender) {
        if (m_closing) return;
        int dir = static_cast<CCNode*>(sender)->getTag() == 0 ? -1 : 1;
        s_chunk += dir;
        m_slideNext = true;
        this->deferRebuild();
    }

    void onAction(CCObject* sender) {
        if (m_closing) return;
        size_t i = static_cast<size_t>(static_cast<CCNode*>(sender)->getTag());
        auto const& rows = curPage().rows;
        if (i >= rows.size()) return;
        std::string key = rows[i].key;

        if (key == "reset-ball") {
            phud::resetBall();
        } else if (key == "geode-settings" || key == "edit-search") {
            // Al volver, el menu se abre en la pestana de busqueda si venimos de ahi.
            if (key == "edit-search") {
                s_page = searchIndex();
                s_chunk = 0;
            }
            this->onClose(nullptr);
            geode::openSettingsPopup(Mod::get());
        }
    }

    void onClose(CCObject*) {
        if (m_closing) return;
        m_closing = true;
        this->setKeypadEnabled(false);
        m_root->stopAllActions();
        m_root->runAction(CCEaseSineIn::create(CCScaleTo::create(0.12f, 0.8f)));
        this->runAction(CCFadeTo::create(0.12f, 0));
        this->scheduleOnce(schedule_selector(PhudGui::onFinishClose), 0.13f);
    }

    void onFinishClose(float) {
        if (s_open == this) s_open = nullptr;
        this->setTouchEnabled(false);
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override { this->onClose(nullptr); }

    void registerWithTouchDispatcher() override {
        CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -500, true);
    }

    bool ccTouchBegan(CCTouch*, CCEvent*) override { return true; }

public:
    ~PhudGui() override {
        if (s_open == this) s_open = nullptr;
    }

    static PhudGui* create() {
        auto ret = new PhudGui();
        if (ret->setup()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    static bool isOpen() { return s_open != nullptr; }
};

namespace phud {
    void openGui() {
        if (PhudGui::isOpen()) return;
        if (auto gui = PhudGui::create()) gui->show();
    }
}
