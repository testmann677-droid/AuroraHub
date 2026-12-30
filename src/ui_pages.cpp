// Secondary pages: Settings, Colours and Visuals over the game.
#include "ui_internal.h"
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cmath>
#include <tuple>
#include <algorithm>


inline const float kPad = 18.0f;

float cw_of(SKind k, float& ch) {
    ch = 30 * gU;
    switch (k) {
    case SKind::Slider: return 250 * gU;
    case SKind::Drop: return 200 * gU;
    case SKind::Key: return 136 * gU;
    case SKind::Toggle: ch = 24 * gU; return 44 * gU;
    case SKind::Button: return 152 * gU;
    }
    return 44 * gU;
}

bool name_ok(const std::string& n, std::string* why) {
    if (n.empty()) { if (why) *why = "Give the profile a name."; return false; }
    if (n.size() > 48) { if (why) *why = "Use up to 48 letters, numbers, spaces, - or _"; return false; }
    for (char c : n) {
        if (!(isalnum((unsigned char)c) || c == ' ' || c == '-' || c == '_')) { if (why) *why = "Use up to 48 letters, numbers, spaces, - or _"; return false; }
    }
    std::string up = n;
    for (auto& c : up) c = (char)toupper((unsigned char)c);
    if (up == "CON" || up == "PRN" || up == "AUX" || up == "NUL" || up.rfind("COM", 0) == 0 || up.rfind("LPT", 0) == 0) {
        if (why) *why = "That name is reserved by Windows."; return false;
    }
    if (n.back() == ' ' || n.back() == '.') { if (why) *why = "The name cannot end with a space."; return false; }
    return true;
}

std::string get_clipboard() {
    std::string out;
    if (!OpenClipboard(nullptr)) return out;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    if (h) {
        const wchar_t* w = (const wchar_t*)GlobalLock(h);
        if (w) {
            int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
            if (n > 1) { out.resize(n - 1); WideCharToMultiByte(CP_UTF8, 0, w, -1, out.data(), n - 1, nullptr, nullptr); }
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
    return out;
}

void set_clipboard(const std::string& s) {
    if (!OpenClipboard(nullptr)) return;
    EmptyClipboard();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (size_t)(n + 1) * sizeof(wchar_t));
    if (h) {
        wchar_t* w = (wchar_t*)GlobalLock(h);
        if (w) {
            MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), w, n);
            w[n] = 0;
            GlobalUnlock(h);
            SetClipboardData(CF_UNICODETEXT, h);
        }
    }
    CloseClipboard();
}

struct RowResult { bool changed = false; };

float row_tog(App& app, ImDrawList* dl, ImVec2 o, float width, float& y, int id, const std::string& label, const std::string& desc,
              bool* v, float ct, float cb, bool save = true) {
    RowGeom g = row_layout(dl, o, width, y, label, desc, 44 * gU, 24 * gU);
    if (y + g.rowH >= ct - 8 * gU && y <= cb + 8 * gU) {
        row_text(dl, g, o, label, desc, y);
        bool b = *v;
        if (w_toggle(id, g.ctrlPos, &b)) { *v = b; if (save) app_save_profile(app); }
    }
    y += g.rowH;
    return y;
}

float row_slider(App& app, ImDrawList* dl, ImVec2 o, float width, float& y, int id, const std::string& label, const std::string& desc,
                 float* v, float mn, float mx, float step, const std::string& unit, bool whole, float ct, float cb, bool save = true) {
    RowGeom g = row_layout(dl, o, width, y, label, desc, 250 * gU, 30 * gU);
    if (y + g.rowH >= ct - 8 * gU && y <= cb + 8 * gU) {
        row_text(dl, g, o, label, desc, y);
        if (w_slider(id, g.ctrlPos, 250 * gU, v, mn, mx, step, unit, whole)) { if (save) app_save_profile(app); }
    }
    y += g.rowH;
    return y;
}

float row_drop(App& app, ImDrawList* dl, ImVec2 o, float width, float& y, int id, const std::string& label, const std::string& desc,
               const std::vector<std::string>& opts, int* iv, float ct, float cb) {
    RowGeom g = row_layout(dl, o, width, y, label, desc, 200 * gU, 30 * gU);
    if (y + g.rowH >= ct - 8 * gU && y <= cb + 8 * gU) {
        row_text(dl, g, o, label, desc, y);
        w_dropdown(id, g.ctrlPos, 200 * gU, 30 * gU, opts, iv);
    }
    y += g.rowH;
    return y;
}

float row_key(App& app, ImDrawList* dl, ImVec2 o, float width, float& y, int id, const std::string& label, const std::string& desc,
              int bindIdx, float ct, float cb) {
    (void)app;
    RowGeom g = row_layout(dl, o, width, y, label, desc, 136 * gU, 30 * gU);
    if (y + g.rowH >= ct - 8 * gU && y <= cb + 8 * gU) {
        row_text(dl, g, o, label, desc, y);
        w_keycap(id, g.ctrlPos, 136 * gU, 30 * gU, bindIdx);
    }
    y += g.rowH;
    return y;
}

float row_button(App& app, ImDrawList* dl, ImVec2 o, float width, float& y, int id, const std::string& label, const std::string& desc,
                 const std::string& btn, int kind, bool* clicked, float ct, float cb) {
    (void)app;
    RowGeom g = row_layout(dl, o, width, y, label, desc, 152 * gU, 30 * gU);
    if (clicked) *clicked = false;
    if (y + g.rowH >= ct - 8 * gU && y <= cb + 8 * gU) {
        row_text(dl, g, o, label, desc, y);
        if (w_button(id, g.ctrlPos, 152 * gU, 30 * gU, btn, kind) && clicked) *clicked = true;
    }
    y += g.rowH;
    return y;
}

void section_title(ImDrawList* dl, ImVec2 o, float width, float y, const std::string& title, const std::string& sub) {
    (void)width;
    txt(dl, FnSerif(), 14.5f * gU, ImVec2(o.x + kPad * gU, y + kPad * gU - 4 * gU), T.text, title);
    if (!sub.empty()) txt(dl, FnRegular(), 12.5f * gU, ImVec2(o.x + kPad * gU, y + kPad * gU + 20 * gU), T.dim, sub);
}

float measure_rows(ImDrawList* dl, ImVec2 o, float width, const std::vector<std::tuple<std::string, std::string, float, float>>& rows) {
    float h = 0;
    for (const auto& r : rows) h += row_layout(dl, o, width, 0, std::get<0>(r), std::get<1>(r), std::get<2>(r), std::get<3>(r)).rowH;
    return h;
}


// ---------------------------------------------------------------- Settings
float page_settings(App& app, ImDrawList* dl, ImVec2 o, float width, float y, float ct, float cb) {
    const float pad = kPad * gU;
    {
        std::vector<std::tuple<std::string, std::string, float, float>> rows = {
            { "Sound on start and stop", "Play a short sound when the macros start and stop.", 44 * gU, 24 * gU },
            { "Hide from captures", "Keeps Infinity out of screenshots and screen recordings.", 44 * gU, 24 * gU },
            { "Hide from taskbar", "Keeps Infinity out of the taskbar and Alt+Tab.", 44 * gU, 24 * gU },
            { "Reduced motion", "Turns off moving effects.", 44 * gU, 24 * gU },
        };
        float h = pad + 52 * gU + measure_rows(dl, o, width, rows) + 8 * gU;
        bool vis = (y + h >= ct - 8 * gU && y <= cb + 8 * gU);
        if (vis) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "General", "How Infinity looks and sounds on your desktop.");
            float yy = y + pad + 52 * gU;
            row_tog(app, dl, o, width, yy, 600101, "Sound on start and stop", "Play a short sound when the macros start and stop.", &app.cfg.sound, ct, cb);
            row_tog(app, dl, o, width, yy, 600102, "Hide from captures", "Keeps Infinity out of screenshots and screen recordings.", &app.cfg.hideCapture, ct, cb);
            row_tog(app, dl, o, width, yy, 600103, "Hide from taskbar", "Keeps Infinity out of the taskbar and Alt+Tab.", &app.cfg.hideTaskbar, ct, cb);
            row_tog(app, dl, o, width, yy, 600104, "Reduced motion", "Turns off moving effects.", &app.cfg.reducedMotion, ct, cb);
        }
        y += h + 14 * gU;
    }
    {
        std::vector<std::tuple<std::string, std::string, float, float>> rows = {
            { "When macros run", "In games only: the macros act only while Fortnite is the front window.", 200 * gU, 30 * gU },
            { "Start / stop", "Turns every macro on and off. Cannot be left empty.", 136 * gU, 30 * gU },
        };
        float h = pad + 46 * gU + measure_rows(dl, o, width, rows) + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "Macros work", "");
            float yy = y + pad + 46 * gU;
            int gate = app.cfg.gate == 2 ? 1 : 0;
            row_drop(app, dl, o, width, yy, 600201, "When macros run", "In games only: the macros act only while Fortnite is the front window.", { "Everywhere", "In games only" }, &gate, ct, cb);
            app.cfg.gate = gate == 1 ? 2 : 1;
            row_key(app, dl, o, width, yy, 600202, "Start / stop", "Turns every macro on and off. Cannot be left empty.", B_Toggle, ct, cb);
            y += h + 14 * gU;
        } else y += h + 14 * gU;
    }
    {
        std::vector<std::tuple<std::string, std::string, float, float>> rows = {
            { "Open menu", "The key that opens and closes this menu.", 136 * gU, 30 * gU },
            { "Tutorial", "See the welcome tour again, or show your game keys.", 152 * gU, 30 * gU },
        };
        float h = pad + 46 * gU + measure_rows(dl, o, width, rows) + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "Menu and help", "");
            float yy = y + pad + 46 * gU;
            row_key(app, dl, o, width, yy, 600301, "Open menu", "The key that opens and closes this menu.", B_COUNT, ct, cb);
            bool openTut = false;
            row_button(app, dl, o, width, yy, 600302, "Tutorial", "See the welcome tour again, or show your game keys.", "Open tutorial", 1, &openTut, ct, cb);
            if (openTut) {
                app.tutorialStep = 0;
                app.cfg.tutorial = 0;
                app.page = PG_EDIT;
                app_save_profile(app);
            }
        }
        y += h + 14 * gU;
    }
    {
        float h = pad + 46 * gU + 3 * 44 * gU + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "About Infinity", "");
            float yy = y + pad + 46 * gU;
            const char* labs[3] = { "Version 1.1", "Key system", "Rebuild" };
            const char* descs[3] = {
                "The same version as the original app.",
                "Removed. Every macro is unlocked: there is no time key and no network check.",
                "Rebuilt from Infinity.exe with the original look, keys, macros and profile format."
            };
            for (int i = 0; i < 3; ++i) {
                RowGeom g = row_layout(dl, o, width, yy, labs[i], descs[i], 0, 0);
                g.rowH -= 6 * gU;
                row_text(dl, g, o, labs[i], descs[i], yy);
                yy += g.rowH;
            }
        }
        y += h + 14 * gU;
    }
    return y;
}

// ---------------------------------------------------------------- Colours
static const ImU32 kSwatches[8] = {
    IM_COL32(242, 169, 126, 255), IM_COL32(230, 91, 95, 255), IM_COL32(240, 195, 107, 255), IM_COL32(155, 226, 138, 255),
    IM_COL32(126, 224, 210, 255), IM_COL32(127, 178, 240, 255), IM_COL32(201, 155, 242, 255), IM_COL32(232, 233, 236, 255)
};

float page_colours(App& app, ImDrawList* dl, ImVec2 o, float width, float y, float ct, float cb) {
    const float pad = kPad * gU;
    {
        float h = pad + 52 * gU + 60 * gU + 10 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "Accent", "The colour of switches, highlights and the background effect.");
            float sx = o.x + pad * 2 + 8 * gU;
            float sy = y + pad + 62 * gU;
            for (int i = 0; i < 8; ++i) {
                ImU32 c = kSwatches[i];
                float r = ((c >> 0) & 255) / 255.f, g = ((c >> 8) & 255) / 255.f, b = ((c >> 16) & 255) / 255.f;
                bool sel = std::fabs(app.cfg.accent[0] - r) < 0.02f && std::fabs(app.cfg.accent[1] - g) < 0.02f && std::fabs(app.cfg.accent[2] - b) < 0.02f;
                if (w_swatch(600401 + i, ImVec2(sx + i * 44 * gU, sy), c, sel)) {
                    app.cfg.accent[0] = r; app.cfg.accent[1] = g; app.cfg.accent[2] = b;
                    ui_theme_update(app);
                    app_save_profile(app);
                }
            }
            std::string hex = Sf("#%02X%02X%02X", (int)(app.cfg.accent[0] * 255 + 0.5f), (int)(app.cfg.accent[1] * 255 + 0.5f), (int)(app.cfg.accent[2] * 255 + 0.5f));
            float tw = txt_w(FnMedium(), 13 * gU, hex);
            txt(dl, FnMedium(), 13 * gU, ImVec2(o.x + width - pad - tw, sy + 7 * gU), T.dim, hex);
        }
        y += h + 14 * gU;
    }
    {
        std::vector<std::tuple<std::string, std::string, float, float>> rows = {
            { "Effect", "The moving background behind the menu.", 200 * gU, 30 * gU },
            { "Effect level", "How strong the background shows.", 250 * gU, 30 * gU },
            { "Effect speed", "How fast the background moves.", 250 * gU, 30 * gU },
        };
        float h = pad + 46 * gU + measure_rows(dl, o, width, rows) + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "Background", "");
            float yy = y + pad + 46 * gU;
            std::vector<std::string> fx = { "Aurora", "Silk", "Contours", "Dot field", "Ribbons", "Stars", "Caustics", "Infinity", "Glow", "Horizon", "Ink", "Orbits", "Rain", "Tide" };
            int iv = std::max(0, std::min(13, app.cfg.effect - 1));
            row_drop(app, dl, o, width, yy, 600501, "Effect", "The moving background behind the menu.", fx, &iv, ct, cb);
            app.cfg.effect = iv + 1;
            float lvl = app.cfg.effectLevel;
            bool ch = false;
            {
                RowGeom g = row_layout(dl, o, width, yy, "Effect level", "How strong the background shows.", 250 * gU, 30 * gU);
                if (yy + g.rowH >= ct - 8 * gU && yy <= cb + 8 * gU) {
                    row_text(dl, g, o, "Effect level", "How strong the background shows.", yy);
                    if (w_slider(600502, g.ctrlPos, 250 * gU, &lvl, 0, 100, 1, " %", true)) ch = true;
                }
                yy += g.rowH;
            }
            app.cfg.effectLevel = lvl;
            float spd = app.cfg.effectSpeed;
            {
                RowGeom g = row_layout(dl, o, width, yy, "Effect speed", "How fast the background moves.", 250 * gU, 30 * gU);
                if (yy + g.rowH >= ct - 8 * gU && yy <= cb + 8 * gU) {
                    row_text(dl, g, o, "Effect speed", "How fast the background moves.", yy);
                    if (w_slider(600503, g.ctrlPos, 250 * gU, &spd, 0, 200, 5, " %", true)) ch = true;
                }
                yy += g.rowH;
            }
            app.cfg.effectSpeed = spd;
            if (ch) config_save(app);
        }
        y += h + 14 * gU;
    }
    {
        std::vector<std::tuple<std::string, std::string, float, float>> rows = {
            { "Frost", "How soft the panels behind the controls look.", 250 * gU, 30 * gU },
            { "Glass", "How much of the background shines through the panels.", 250 * gU, 30 * gU },
            { "Glass blur", "How far the background is blurred behind the panels.", 250 * gU, 30 * gU },
        };
        float h = pad + 46 * gU + measure_rows(dl, o, width, rows) + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "Glass", "");
            float yy = y + pad + 46 * gU;
            float v = (float)app.cfg.frost; bool ch = false;
            { RowGeom g = row_layout(dl, o, width, yy, "Frost", "How soft the panels behind the controls look.", 250 * gU, 30 * gU);
              if (yy + g.rowH >= ct - 8 * gU && yy <= cb + 8 * gU) { row_text(dl, g, o, "Frost", "How soft the panels behind the controls look.", yy); if (w_slider(600601, g.ctrlPos, 250 * gU, &v, 0, 100, 1, " %", true)) ch = true; } yy += g.rowH; }
            app.cfg.frost = (int)v;
            v = (float)app.cfg.glass;
            { RowGeom g = row_layout(dl, o, width, yy, "Glass", "How much of the background shines through the panels.", 250 * gU, 30 * gU);
              if (yy + g.rowH >= ct - 8 * gU && yy <= cb + 8 * gU) { row_text(dl, g, o, "Glass", "How much of the background shines through the panels.", yy); if (w_slider(600602, g.ctrlPos, 250 * gU, &v, 0, 100, 1, " %", true)) ch = true; } yy += g.rowH; }
            app.cfg.glass = (int)v;
            v = (float)app.cfg.blur;
            { RowGeom g = row_layout(dl, o, width, yy, "Glass blur", "How far the background is blurred behind the panels.", 250 * gU, 30 * gU);
              if (yy + g.rowH >= ct - 8 * gU && yy <= cb + 8 * gU) { row_text(dl, g, o, "Glass blur", "How far the background is blurred behind the panels.", yy); if (w_slider(600603, g.ctrlPos, 250 * gU, &v, 0, 100, 1, " %", true)) ch = true; } yy += g.rowH; }
            app.cfg.blur = (int)v;
            if (ch) config_save(app);
        }
        y += h + 14 * gU;
    }
    {
        std::vector<std::tuple<std::string, std::string, float, float>> rows = {
            { "Scale", "Size of the interface. Takes effect the next time you open Infinity.", 250 * gU, 30 * gU },
            { "Reduced motion", "Turns off moving effects.", 44 * gU, 24 * gU },
        };
        float h = pad + 46 * gU + measure_rows(dl, o, width, rows) + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "Interface", "");
            float yy = y + pad + 46 * gU;
            float sc = app.cfg.scale; bool ch = false;
            { RowGeom g = row_layout(dl, o, width, yy, "Scale", "Size of the interface. Takes effect the next time you open Infinity.", 250 * gU, 30 * gU);
              if (yy + g.rowH >= ct - 8 * gU && yy <= cb + 8 * gU) { row_text(dl, g, o, "Scale", "Size of the interface. Takes effect the next time you open Infinity.", yy); if (w_slider(600701, g.ctrlPos, 250 * gU, &sc, 80, 150, 5, " %", true)) ch = true; } yy += g.rowH; }
            app.cfg.scale = sc;
            row_tog(app, dl, o, width, yy, 600702, "Reduced motion", "Turns off moving effects.", &app.cfg.reducedMotion, ct, cb);
            if (ch) config_save(app);
        }
        y += h + 14 * gU;
    }
    return y;
}

// ---------------------------------------------------------------- Visuals
float page_visuals(App& app, ImDrawList* dl, ImVec2 o, float width, float y, float ct, float cb) {
    const float pad = kPad * gU;
    {
        std::vector<std::tuple<std::string, std::string, float, float>> rows = {
            { "Watermark", "A small Infinity mark with what is on.", 44 * gU, 24 * gU },
            { "What is on", "The list of your active macros.", 44 * gU, 24 * gU },
            { "Your keys", "The keys you press, with a live count.", 44 * gU, 24 * gU },
            { "Mouse", "Your left, right and side buttons.", 44 * gU, 24 * gU },
            { "Ribbon", "A thin accent line along the top.", 44 * gU, 24 * gU },
        };
        float h = pad + 52 * gU + measure_rows(dl, o, width, rows) + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "Parts", "What shows while the menu is closed.");
            float yy = y + pad + 52 * gU;
            row_tog(app, dl, o, width, yy, 600801, "Watermark", "A small Infinity mark with what is on.", &app.cfg.hud.watermark, ct, cb);
            row_tog(app, dl, o, width, yy, 600802, "What is on", "The list of your active macros.", &app.cfg.hud.list, ct, cb);
            row_tog(app, dl, o, width, yy, 600803, "Your keys", "The keys you press, with a live count.", &app.cfg.hud.keys, ct, cb);
            row_tog(app, dl, o, width, yy, 600804, "Mouse", "Your left, right and side buttons.", &app.cfg.hud.mouse, ct, cb);
            row_tog(app, dl, o, width, yy, 600805, "Ribbon", "A thin accent line along the top.", &app.cfg.hud.ribbon, ct, cb);
        }
        y += h + 14 * gU;
    }
    {
        std::vector<std::tuple<std::string, std::string, float, float>> rows = {
            { "Style", "The look of every part.", 200 * gU, 30 * gU },
            { "Size", "How big the parts are.", 250 * gU, 30 * gU },
            { "Opacity", "How solid the parts look.", 250 * gU, 30 * gU },
            { "Glow", "How much the accent colour glows around the parts.", 250 * gU, 30 * gU },
            { "Flow", "How strongly the accent moves inside the parts.", 250 * gU, 30 * gU },
            { "Round", "How round the corners of the parts are.", 250 * gU, 30 * gU },
        };
        float h = pad + 46 * gU + measure_rows(dl, o, width, rows) + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "Look", "");
            float yy = y + pad + 46 * gU;
            int style = app.cfg.hud.look.style;
            row_drop(app, dl, o, width, yy, 600901, "Style", "The look of every part.", { "Liquid", "Glass", "Key caps", "Text only" }, &style, ct, cb);
            app.cfg.hud.look.style = style;
            float lv[5] = { app.cfg.hud.look.size, app.cfg.hud.look.opacity, app.cfg.hud.look.glow, app.cfg.hud.look.flow, app.cfg.hud.look.round };
            const char* labs[5] = { "Size", "Opacity", "Glow", "Flow", "Round" };
            const char* dsc[5] = { "How big the parts are.", "How solid the parts look.", "How much the accent colour glows around the parts.", "How strongly the accent moves inside the parts.", "How round the corners of the parts are." };
            float mns[5] = { 70, 30, 0, 0, 0 }, mxs[5] = { 130, 100, 100, 100, 100 };
            for (int i = 0; i < 5; ++i) {
                RowGeom g = row_layout(dl, o, width, yy, labs[i], dsc[i], 250 * gU, 30 * gU);
                if (yy + g.rowH >= ct - 8 * gU && yy <= cb + 8 * gU) {
                    row_text(dl, g, o, labs[i], dsc[i], yy);
                    if (w_slider(600910 + i, g.ctrlPos, 250 * gU, &lv[i], mns[i], mxs[i], 5, " %", true)) app_save_profile(app);
                }
                yy += g.rowH;
            }
            app.cfg.hud.look.size = lv[0]; app.cfg.hud.look.opacity = lv[1]; app.cfg.hud.look.glow = lv[2];
            app.cfg.hud.look.flow = lv[3]; app.cfg.hud.look.round = lv[4];
        }
        y += h + 14 * gU;
    }
    {
        float h = pad + 46 * gU + 56 * gU + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "Preview", "See the parts without your game.");
            txt(dl, FnRegular(), 13 * gU, ImVec2(o.x + pad, y + pad + 54 * gU), T.dim, Sf("Close this menu (%s) to see the parts over your game.", key_name(app.menuKey).c_str()));
            if (w_button(600980, ImVec2(o.x + width - pad - 152 * gU, y + pad + 46 * gU), 152 * gU, 30 * gU, "Close menu", 1)) {
                if (!app.headless) app_set_menu_open(app, false);
            }
        }
        y += h + 14 * gU;
    }
    return y;
}
