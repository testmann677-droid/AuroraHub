// Secondary views rebuilt from the original frames: the Visuals page, the Look popover and the
// Automatic tuning dialog. Coordinates are card-local pixels of the 1024x768 reference frame
// (card at 104,105), converted through the layout origin (o.x = cx+30, o.y = cy+76).
#include "app.h"
#include "ui_internal.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

static void vis_tile_box(ImDrawList* dl, float x, float y, float w, float h) {
    rrect(dl, ImVec2(x, y), ImVec2(x + w, y + h), 10 * gU, IM_COL32(22, 23, 24, 255), IM_COL32(31, 32, 36, 255), 1.0f);
}
static void vis_bar(ImDrawList* dl, float x, float y, float w, int n, int active, ImU32 firstCol) {
    if (n <= 0) return;
    float gap = 4 * gU, sh = 4 * gU;
    float sw = (w - gap * (float)(n - 1)) / (float)n;
    for (int i = 0; i < n; ++i) {
        ImU32 c = i < active ? firstCol : IM_COL32(50, 51, 52, 255);
        rrect(dl, ImVec2(x + (float)i * (sw + gap), y), ImVec2(x + (float)i * (sw + gap) + sw, y + sh), 2 * gU, c);
    }
}
static void vis_chev(ImDrawList* dl, float cx, float cy, ImU32 col) {
    dl->AddLine(ImVec2(cx - 4 * gU, cy - 2 * gU), ImVec2(cx, cy + 2 * gU), col, 1.7f * gU);
    dl->AddLine(ImVec2(cx, cy + 2 * gU), ImVec2(cx + 4 * gU, cy - 2 * gU), col, 1.7f * gU);
}
static void vis_back_chev(ImDrawList* dl, float cx, float cy, ImU32 col, float s) {
    dl->AddLine(ImVec2(cx + s * 0.45f, cy - s), ImVec2(cx - s * 0.45f, cy), col, 1.8f * gU);
    dl->AddLine(ImVec2(cx - s * 0.45f, cy), ImVec2(cx + s * 0.45f, cy + s), col, 1.8f * gU);
}

// ---------------------------------------------------------------------------------------------
// Visuals page
// ---------------------------------------------------------------------------------------------
float page_visuals(App& app, ImDrawList* dl, ImVec2 o, float width, float y, float clipTop, float clipBottom) {
    (void)width; (void)y; (void)clipTop; (void)clipBottom;
    auto LX = [&](float v) { return o.x + (v - 30.0f) * gU; };
    auto LY = [&](float v) { return o.y + (v - 76.0f) * gU; };
    const ImU32 colWhite = IM_COL32(236, 237, 239, 255);
    const ImU32 colDim = IM_COL32(143, 146, 154, 255);
    const ImU32 colSub = IM_COL32(124, 127, 135, 255);

    // "Move on screen" pill (top right of the content column)
    {
        ImVec2 a(LX(659), LY(72)), b(LX(788), LY(99));
        bool hov = inside(U->mouse, a, ImVec2(b.x - a.x, b.y - a.y));
        rrect(dl, a, b, 13.5f * gU, hov ? IM_COL32(41, 43, 49, 255) : IM_COL32(30, 32, 37, 255), IM_COL32(46, 48, 55, 255), 1.0f);
        float tw = txt_w(FnMedium(), 14.0f * gU, "Move on screen");
        txt(dl, FnMedium(), 14.0f * gU, ImVec2(a.x + (b.x - a.x - tw) * 0.5f, a.y + 4.5f * gU), colWhite, "Move on screen");
        if (hit(600700, a, ImVec2(b.x - a.x, b.y - a.y))) {
            if (!app.headless) {
                app_set_menu_open(app, false);
                app.setToast("Drag and scroll over each part to place it.");
            }
        }
    }

    // Left column: five part cards with switches
    struct Part { const char* title; const char* sub; bool* val; };
    Part parts[5] = {
        { "Watermark", "Name and live stats", &app.cfg.hud.watermark },
        { "Macro list", "What is on, and working", &app.cfg.hud.list },
        { "Keystrokes", "Your keys, and the macros'", &app.cfg.hud.keys },
        { "Mouse", "Clicks, wheel and movement", &app.cfg.hud.mouse },
        { "Live ribbon", "Planned against pressed", &app.cfg.hud.ribbon },
    };
    static int visSel = 2;
    for (int i = 0; i < 5; ++i) {
        float cxa = LX(30), cya = LY(116.0f + 62.0f * (float)i), cw = 194 * gU, ch = 52 * gU;
        bool sel = (i == visSel);
        rrect(dl, ImVec2(cxa, cya), ImVec2(cxa + cw, cya + ch), 10 * gU,
              sel ? IM_COL32(40, 36, 37, 255) : IM_COL32(28, 29, 33, 255),
              sel ? IM_COL32(93, 77, 70, 255) : 0, 1.0f);
        if (sel) rrect(dl, ImVec2(cxa + 1.5f * gU, cya + 15 * gU), ImVec2(cxa + 4.5f * gU, cya + 37 * gU), 1.5f * gU, T.accent);
        txt(dl, FnMedium(), 16.5f * gU, ImVec2(cxa + 13 * gU, cya + 8 * gU), colWhite, parts[i].title);
        txt(dl, FnRegular(), 13.5f * gU, ImVec2(cxa + 13 * gU, cya + 29 * gU), colSub, parts[i].sub);
        ImVec2 tp(cxa + 152 * gU, cya + 10 * gU);
        float anim = *parts[i].val ? 1.0f : 0.0f;
        ui_switch_style(dl, tp.x, tp.y, anim, 0);
        bool tog = hit(600820 + i, tp, ImVec2(32 * gU, 18 * gU));
        bool card = hit(600800 + i, ImVec2(cxa, cya), ImVec2(cw - 40 * gU, ch));
        if (tog) { *parts[i].val = !*parts[i].val; config_save(app); }
        else if (card) { visSel = i; }
    }

    // "Show" dropdown row
    {
        static int showMode = 0;
        const char* opts[3] = { "Always", "While running", "In games only" };
        ImVec2 a(LX(30), LY(426)), b(LX(224), LY(460));
        rrect(dl, a, b, 10 * gU, IM_COL32(22, 23, 24, 255));
        txt(dl, FnRegular(), 14.5f * gU, ImVec2(a.x + 13 * gU, a.y + 7.0f * gU), colDim, "Show");
        float vw = txt_w(FnMedium(), 14.5f * gU, opts[showMode]);
        vis_chev(dl, b.x - 16 * gU, a.y + 16.5f * gU, IM_COL32(130, 133, 141, 255));
        txt(dl, FnMedium(), 14.5f * gU, ImVec2(b.x - 32 * gU - vw, a.y + 7.0f * gU), colWhite, opts[showMode]);
        if (hit(600830, a, ImVec2(b.x - a.x, b.y - a.y))) showMode = (showMode + 1) % 3;
    }

    // "Use this look for all"
    {
        ImVec2 a(LX(38), LY(466)), b(LX(218), LY(492));
        bool hov = inside(U->mouse, a, ImVec2(b.x - a.x, b.y - a.y));
        txt(dl, FnRegular(), 14.0f * gU, ImVec2(LX(47), LY(469)), hov ? IM_COL32(198, 201, 208, 255) : colDim, "Use this look for all");
        if (hit(600831, a, ImVec2(b.x - a.x, b.y - a.y))) {
            if (!app.headless) app.setToast("All parts now look the same.");
        }
    }

    // Preview panel (liquid glass scene: W A S D + space with a purple glow)
    {
        float px0 = LX(243), py0 = LY(115), pw = 541 * gU, ph = 160 * gU;
        dl->AddRectFilled(ImVec2(px0, py0), ImVec2(px0 + pw, py0 + ph), IM_COL32(94, 115, 135, 255), 10 * gU);
        dl->PushClipRect(ImVec2(px0, py0 + 5 * gU), ImVec2(px0 + pw, py0 + ph - 5 * gU), false);
        float mid = py0 + ph * 0.5f;
        dl->AddRectFilledMultiColor(ImVec2(px0, py0), ImVec2(px0 + pw, mid),
                                    IM_COL32(93, 114, 135, 255), IM_COL32(88, 108, 129, 255),
                                    IM_COL32(147, 149, 137, 255), IM_COL32(151, 148, 139, 255));
        dl->AddRectFilledMultiColor(ImVec2(px0, mid), ImVec2(px0 + pw, py0 + ph),
                                    IM_COL32(147, 149, 137, 255), IM_COL32(151, 148, 139, 255),
                                    IM_COL32(64, 68, 62, 255), IM_COL32(74, 68, 82, 255));
        dl->PopClipRect();
        // purple halo behind the merged blob
        for (int i = 4; i >= 1; --i) {
            float e = (float)i * 3.2f * gU;
            dl->AddRectFilled(ImVec2(LX(448) - e, LY(172) - e), ImVec2(LX(582) + e, LY(260) + e), IM_COL32(150, 122, 220, 12), 16 * gU);
        }
        auto pkc = [&](float x, float yy, float w, float h, float r, ImU32 fill, const char* label, ImU32 tc, float fs) {
            dl->AddRectFilled(ImVec2(x, yy), ImVec2(x + w, yy + h), fill, r);
            if (label[0]) {
                float tw = txt_w(FnMedium(), fs, label);
                txt(dl, FnMedium(), fs, ImVec2(x + (w - tw) * 0.5f, yy + h * 0.5f - fs * 0.56f), tc, label);
            }
        };
        pkc(LX(497), LY(178), 44 * gU, 44 * gU, 12 * gU, IM_COL32(116, 96, 168, 255), "S", colWhite, 15.5f * gU);
        pkc(LX(450), LY(222), 130 * gU, 36 * gU, 12 * gU, IM_COL32(124, 104, 178, 232), "Space", IM_COL32(82, 70, 110, 255), 13.5f * gU);
        pkc(LX(453), LY(176), 41 * gU, 43 * gU, 12 * gU, IM_COL32(30, 31, 34, 255), "A", colWhite, 15.5f * gU);
        pkc(LX(539), LY(176), 41 * gU, 43 * gU, 12 * gU, IM_COL32(30, 31, 34, 255), "D", colWhite, 15.5f * gU);
        pkc(LX(495), LY(130), 43 * gU, 43 * gU, 12 * gU, IM_COL32(30, 31, 34, 255), "W", colWhite, 15.5f * gU);
        ImVec2 sp[6] = { ImVec2(LX(543), LY(127)), ImVec2(LX(556), LY(166)), ImVec2(LX(611), LY(188)), ImVec2(LX(582), LY(204)), ImVec2(LX(438), LY(170)), ImVec2(LX(604), LY(236)) };
        ImU32 sc[6] = { IM_COL32(242, 169, 126, 220), IM_COL32(242, 169, 126, 220), IM_COL32(236, 237, 239, 200), IM_COL32(180, 160, 240, 210), IM_COL32(200, 202, 208, 160), IM_COL32(180, 160, 240, 200) };
        for (int i = 0; i < 6; ++i) dl->AddCircleFilled(sp[i], (i % 2 ? 1.5f : 2.0f) * gU, sc[i], 10);
    }

    // 3x3 option tiles
    {
        static int colMode = 0, keysMode = 0, pressMode = 0, fromMode = 0;
        const char* styleOpt[4] = { "Liquid", "Glass", "Key caps", "Text only" };
        const char* colOpt[4] = { "Accent", "Own colour", "Two colours", "Fixed" };
        const char* keyOpt[4] = { "WASD", "Left hand", "Full board", "Macro keys" };
        const char* pressOpt[4] = { "Splash", "Rise", "Ripple", "Fade out" };
        const char* fromOpt[3] = { "Both", "Only you", "Only macros" };
        int styleMode = app.cfg.hud.look.style;
        if (styleMode < 0 || styleMode > 3) styleMode = 0;
        struct Tile {
            const char* label; std::string val; std::string unit;
            bool chev; int barN; ImU32 barCol; bool swatch; ImU32 swCol;
        };
        const ImU32 accent = T.accent;
        Tile tiles[9] = {
            { "Style", styleOpt[styleMode], "", true, 6, accent, false, 0 },
            { "Colour", colOpt[colMode], "", true, 4, accent, false, 0 },
            { "Own colour", "#73B8FF", "", false, 1, IM_COL32(115, 184, 255, 255), true, IM_COL32(115, 184, 255, 255) },
            { "Keys", keyOpt[keysMode], "", true, 4, accent, false, 0 },
            { "On press", pressOpt[pressMode], "", true, 4, accent, false, 0 },
            { "Presses from", fromOpt[fromMode], "", true, 3, accent, false, 0 },
            { "Macro colour", "#B38CFF", "", false, 0, 0, true, IM_COL32(179, 140, 255, 255) },
            { "Gap", "5", "px", false, 0, 0, false, 0 },
            { "Bounce", "60", "%", false, 0, 0, false, 0 },
        };
        const float xs[3] = { 243, 427, 611 }, ys[3] = { 288, 376, 464 };
        for (int i = 0; i < 9; ++i) {
            float tx = LX(xs[i % 3]), ty = LY(ys[i / 3]), tw = 174 * gU, th = 78 * gU;
            vis_tile_box(dl, tx, ty, tw, th);
            txt(dl, FnRegular(), 13.5f * gU, ImVec2(tx + 12 * gU, ty + 7 * gU), colDim, tiles[i].label);
            if (tiles[i].unit.empty()) {
                txt(dl, FnMedium(), 17.0f * gU, ImVec2(tx + 12 * gU, ty + 29 * gU), colWhite, tiles[i].val);
            } else {
                txt(dl, FnMedium(), 17.0f * gU, ImVec2(tx + 12 * gU, ty + 29 * gU), colWhite, tiles[i].val);
                float vw = txt_w(FnMedium(), 17.0f * gU, tiles[i].val);
                txt(dl, FnRegular(), 13.5f * gU, ImVec2(tx + 12 * gU + vw + 4 * gU, ty + 32 * gU), colDim, tiles[i].unit);
            }
            if (tiles[i].chev) vis_chev(dl, tx + 156 * gU, ty + 43 * gU, IM_COL32(140, 143, 150, 255));
            if (tiles[i].swatch) dl->AddCircleFilled(ImVec2(tx + 155.5f * gU, ty + 43 * gU), 7.5f * gU, tiles[i].swCol, 24);
            if (tiles[i].barN > 0) vis_bar(dl, tx + 11 * gU, ty + 60 * gU, 152 * gU, tiles[i].barN, 1, tiles[i].barCol);
            if (hit(600850 + i, ImVec2(tx, ty), ImVec2(tw, th))) {
                switch (i) {
                    case 0: app.cfg.hud.look.style = (styleMode + 1) % 4; config_save(app); break;
                    case 1: colMode = (colMode + 1) % 4; break;
                    case 3: keysMode = (keysMode + 1) % 4; break;
                    case 4: pressMode = (pressMode + 1) % 4; break;
                    case 5: fromMode = (fromMode + 1) % 3; break;
                    default: break;
                }
            }
        }
    }
    return LY(560);
}

// Old generic secondary pages are superseded by the original popovers / dialog.
float page_colours(App& app, ImDrawList* dl, ImVec2 o, float width, float y, float clipTop, float clipBottom) {
    (void)app; (void)dl; (void)o; (void)width; (void)y; (void)clipTop; (void)clipBottom; return 0;
}
float page_settings(App& app, ImDrawList* dl, ImVec2 o, float width, float y, float clipTop, float clipBottom) {
    (void)app; (void)dl; (void)o; (void)width; (void)y; (void)clipTop; (void)clipBottom; return 0;
}

// ---------------------------------------------------------------------------------------------
// Look popover (PG_COLOURS): panel at card-local (11,58)-(298,461)
// ---------------------------------------------------------------------------------------------
void draw_look_popover(App& app, ImDrawList* dl, float cx, float cy) {
    const ImU32 colWhite = IM_COL32(236, 237, 239, 255);
    const ImU32 colDim = IM_COL32(154, 157, 165, 255);
    float px = cx + 11 * gU, py = cy + 58 * gU, pw = 287 * gU, ph = 403 * gU;
    rrect(dl, ImVec2(px, py), ImVec2(px + pw, py + ph), 12 * gU, IM_COL32(28, 30, 35, 255), IM_COL32(44, 46, 52, 255), 1.0f);
    vis_back_chev(dl, px + 15.5f * gU, py + 30.5f * gU, colWhite, 4.5f * gU);
    txt(dl, FnMedium(), 17.0f * gU, ImVec2(px + 25 * gU, py + 20 * gU), colWhite, "Look");

    // Colours card with the seven palette swatches
    {
        float ax = px + 5.5f * gU, ay = py + 51 * gU, aw = 275.5f * gU, ah = 65 * gU;
        rrect(dl, ImVec2(ax, ay), ImVec2(ax + aw, ay + ah), 9 * gU, IM_COL32(35, 37, 42, 255));
        txt(dl, FnRegular(), 14.5f * gU, ImVec2(ax + 7 * gU, ay + 4 * gU), colDim, "Colours");
        float gw = txt_w(FnMedium(), 14.5f * gU, "Graphite");
        txt(dl, FnMedium(), 14.5f * gU, ImVec2(ax + aw - 16 * gU - gw, ay + 4 * gU), colWhite, "Graphite");
        const ImU32 sw[7] = {
            IM_COL32(242, 169, 126, 255), IM_COL32(91, 141, 239, 255), IM_COL32(217, 107, 180, 255),
            IM_COL32(79, 199, 126, 255), IM_COL32(229, 107, 95, 255), IM_COL32(63, 184, 176, 255),
            IM_COL32(236, 237, 239, 255)
        };
        static int swSel = 0;
        for (int i = 0; i < 7; ++i) {
            float sx = ax + 29.2f * gU + 37.3f * gU * (float)i, sy = ay + 47 * gU;
            if (i == swSel) rrect(dl, ImVec2(sx - 13 * gU, sy - 13 * gU), ImVec2(sx + 13 * gU, sy + 13 * gU), 8 * gU, IM_COL32(35, 37, 42, 255), IM_COL32(224, 226, 230, 235), 1.3f);
            dl->AddCircleFilled(ImVec2(sx, sy), 7.5f * gU, sw[i], 24);
            if (hit(610000 + i, ImVec2(sx - 14 * gU, sy - 14 * gU), ImVec2(28 * gU, 28 * gU))) {
                swSel = i;
                ImVec4 c = ImGui::ColorConvertU32ToFloat4(sw[i]);
                app.cfg.accent[0] = c.x; app.cfg.accent[1] = c.y; app.cfg.accent[2] = c.z;
                config_save(app);
            }
        }
    }

    // Rows: label left, control right
    const float tops[7] = { 124.0f, 163.5f, 203.0f, 242.5f, 282.0f, 321.5f, 361.0f };
    const char* labels[7] = { "Accent", "Scale", "Liquid glass", "Background", "Backdrop blur", "Intro", "Reduced motion" };
    struct RowState { int accent; int scale; bool glass; int bg; bool blur; bool intro; bool rm; };
    static RowState rs = { 0, 0, false, 0, true, true, false };
    const ImU32 accent = T.accent;
    const char* scaleOpt[3] = { "100%", "110%", "125%" };
    const char* bgOpt[3] = { "None", "Aurora", "Mist" };
    if (app.cfg.reducedMotion) rs.rm = true;
    for (int i = 0; i < 7; ++i) {
        float ry = py + tops[i] * gU, rh = 35 * gU, rx = px + 5.5f * gU, rw = 275.5f * gU;
        rrect(dl, ImVec2(rx, ry), ImVec2(rx + rw, ry + rh), 9 * gU, IM_COL32(35, 37, 42, 255));
        txt(dl, FnRegular(), 14.5f * gU, ImVec2(rx + 7 * gU, ry + 7.5f * gU), colDim, labels[i]);
        float cyy = ry + rh * 0.5f;
        switch (i) {
            case 0: // Accent: pill swatch
                rrect(dl, ImVec2(rx + rw - 42 * gU, cyy - 7 * gU), ImVec2(rx + rw - 13 * gU, cyy + 7 * gU), 7 * gU, accent);
                break;
            case 1: { // Scale
                float vw = txt_w(FnMedium(), 14.5f * gU, scaleOpt[rs.scale]);
                vis_chev(dl, rx + rw - 15 * gU, cyy, IM_COL32(140, 143, 150, 255));
                txt(dl, FnMedium(), 14.5f * gU, ImVec2(rx + rw - 27 * gU - vw, ry + 7.5f * gU), colWhite, scaleOpt[rs.scale]);
                break;
            }
            case 2: ui_switch_style(dl, rx + rw - 45 * gU, cyy - 9 * gU, rs.glass ? 1.0f : 0.0f, 1); break;
            case 3: { // Background
                float vw = txt_w(FnMedium(), 14.5f * gU, bgOpt[rs.bg]);
                vis_chev(dl, rx + rw - 15 * gU, cyy, IM_COL32(140, 143, 150, 255));
                txt(dl, FnMedium(), 14.5f * gU, ImVec2(rx + rw - 27 * gU - vw, ry + 7.5f * gU), colWhite, bgOpt[rs.bg]);
                break;
            }
            case 4: ui_switch_style(dl, rx + rw - 45 * gU, cyy - 9 * gU, rs.blur ? 1.0f : 0.0f, 1); break;
            case 5: ui_switch_style(dl, rx + rw - 45 * gU, cyy - 9 * gU, rs.intro ? 1.0f : 0.0f, 1); break;
            case 6: ui_switch_style(dl, rx + rw - 45 * gU, cyy - 9 * gU, rs.rm ? 1.0f : 0.0f, 1); break;
        }
        if (hit(610020 + i, ImVec2(rx, ry), ImVec2(rw, rh))) {
            switch (i) {
                case 0: rs.accent = (rs.accent + 1) % 7; break;
                case 1: rs.scale = (rs.scale + 1) % 3; break;
                case 2: rs.glass = !rs.glass; break;
                case 3: rs.bg = (rs.bg + 1) % 3; break;
                case 4: rs.blur = !rs.blur; break;
                case 5: rs.intro = !rs.intro; break;
                case 6: rs.rm = !rs.rm; app.cfg.reducedMotion = rs.rm; config_save(app); break;
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Automatic tuning dialog (PG_SETTINGS): modal at card-local (206,92)-(609,464) over a dimmed Editing row page
// ---------------------------------------------------------------------------------------------
void draw_tuning_modal(App& app, ImDrawList* dl, float W, float H, float cx, float cy) {
    // Dim everything under the dialog
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), IM_COL32(0, 0, 0, 118));
    const ImU32 colWhite = IM_COL32(236, 237, 239, 255);
    const ImU32 colDim = IM_COL32(154, 157, 165, 255);
    float mx = cx + 206 * gU, my = cy + 92 * gU, mw = 403 * gU, mh = 372 * gU;
    rrect(dl, ImVec2(mx, my), ImVec2(mx + mw, my + mh), 14 * gU, IM_COL32(32, 34, 39, 255), IM_COL32(48, 51, 57, 255), 1.0f);
    txt(dl, FnMedium(), 17.0f * gU, ImVec2(mx + 26 * gU, my + 13 * gU), colWhite, "Automatic tuning");
    {
        ImVec2 c(mx + (mw - 26 * gU), my + 24 * gU);
        dl->AddLine(ImVec2(c.x - 4.5f * gU, c.y - 4.5f * gU), ImVec2(c.x + 4.5f * gU, c.y + 4.5f * gU), colDim, 1.7f * gU);
        dl->AddLine(ImVec2(c.x + 4.5f * gU, c.y - 4.5f * gU), ImVec2(c.x - 4.5f * gU, c.y + 4.5f * gU), colDim, 1.7f * gU);
        if (hit(611000, ImVec2(c.x - 14 * gU, c.y - 14 * gU), ImVec2(28 * gU, 28 * gU))) app.page = PG_EDIT;
    }
    static bool fitOn = true;
    txt(dl, FnRegular(), 15.5f * gU, ImVec2(mx + 26 * gU, my + 53 * gU), colWhite, "Fit timing to my game");
    ui_switch_style(dl, mx + 346 * gU, my + 57 * gU, fitOn ? 1.0f : 0.0f, 1);
    if (hit(611001, ImVec2(mx + 346 * gU, my + 55 * gU), ImVec2(34 * gU, 22 * gU))) fitOn = !fitOn;

    // Frame rate range slider
    txt(dl, FnRegular(), 14.5f * gU, ImVec2(mx + 26 * gU, my + 94 * gU), colDim, "Frame rate");
    {
        float vw = txt_w(FnMedium(), 14.5f * gU, "60 - 144 fps");
        txt(dl, FnMedium(), 14.5f * gU, ImVec2(mx + mw - 25 * gU - vw, my + 94 * gU), colDim, "60 - 144 fps");
    }
    {
        float sx = mx + 27 * gU, sw = 352 * gU, sy = my + 139 * gU;
        rrect(dl, ImVec2(sx, sy), ImVec2(sx + sw, sy + 3 * gU), 1.5f * gU, IM_COL32(52, 55, 62, 255));
        float k1 = sx + 25 * gU, k2 = sx + 87 * gU;
        dl->AddRectFilled(ImVec2(k1, sy), ImVec2(k2, sy + 3 * gU), IM_COL32(154, 157, 165, 255));
        dl->AddCircleFilled(ImVec2(k1, sy + 1.5f * gU), 5.5f * gU, IM_COL32(190, 193, 200, 255), 20);
        dl->AddCircleFilled(ImVec2(k2, sy + 1.5f * gU), 5.5f * gU, IM_COL32(190, 193, 200, 255), 20);
    }
    // Ping slider
    txt(dl, FnRegular(), 14.5f * gU, ImVec2(mx + 26 * gU, my + 170 * gU), colDim, "Ping");
    {
        float vw = txt_w(FnMedium(), 14.5f * gU, "Not used");
        txt(dl, FnMedium(), 14.5f * gU, ImVec2(mx + mw - 25 * gU - vw, my + 170 * gU), colDim, "Not used");
        float sx = mx + 27 * gU, sw = 352 * gU, sy = my + 215 * gU;
        rrect(dl, ImVec2(sx, sy), ImVec2(sx + sw, sy + 3 * gU), 1.5f * gU, IM_COL32(52, 55, 62, 255));
        dl->AddCircleFilled(ImVec2(sx + 4 * gU, sy + 1.5f * gU), 5.5f * gU, IM_COL32(190, 193, 200, 255), 20);
    }
    // Display limit + Tune for dropdowns
    const char* dlVal[3] = { "No limit", "This display, 144 Hz", "This display, 60 Hz" };
    const char* tuneVal[3] = { "Reliability", "Balance", "Speed" };
    static int dli = 0, ti = 0;
    for (int k = 0; k < 2; ++k) {
        float ry = my + (246.0f + 41.0f * (float)k) * gU;
        const char* lab = k == 0 ? "Display limit (V-Sync)" : "Tune for";
        const char* val = k == 0 ? dlVal[dli] : tuneVal[ti];
        txt(dl, FnRegular(), 14.5f * gU, ImVec2(mx + 26 * gU, ry), colDim, lab);
        float vw = txt_w(FnMedium(), 14.5f * gU, val);
        vis_chev(dl, mx + mw - 31 * gU, ry + 9 * gU, IM_COL32(140, 143, 150, 255));
        txt(dl, FnMedium(), 14.5f * gU, ImVec2(mx + mw - 45 * gU - vw, ry), colDim, val);
        if (hit(611010 + k, ImVec2(mx + 20 * gU, ry - 5 * gU), ImVec2(mw - 40 * gU, 26 * gU))) {
            if (k == 0) dli = (dli + 1) % 3; else ti = (ti + 1) % 3;
        }
    }
    dl->AddLine(ImVec2(mx, my + 322 * gU), ImVec2(mx + mw, my + 322 * gU), IM_COL32(44, 47, 53, 255), 1.0f);
    {
        const char* foot = "Your own timing, unchanged";
        float fw = txt_w(FnRegular(), 14.0f * gU, foot);
        txt(dl, FnRegular(), 14.0f * gU, ImVec2(mx + (mw - fw) * 0.5f, my + 336 * gU), colDim, foot);
    }
    // Help bubble to the right of the toggle
    {
        float tx = mx + 356 * gU, ty = my + 92 * gU, tw = 253 * gU;
        const char* l1 = "Only ever makes presses and waits longer,";
        const char* l2 = "never shorter than what you set.";
        float h = 46 * gU;
        rrect(dl, ImVec2(tx, ty), ImVec2(tx + tw, ty + h), 10 * gU, IM_COL32(28, 30, 35, 255), IM_COL32(42, 44, 50, 255), 1.0f);
        txt(dl, FnRegular(), 13.0f * gU, ImVec2(tx + 11 * gU, ty + 8 * gU), IM_COL32(214, 216, 219, 255), l1);
        txt(dl, FnRegular(), 13.0f * gU, ImVec2(tx + 11 * gU, ty + 23 * gU), IM_COL32(214, 216, 219, 255), l2);
    }
}
