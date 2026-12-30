// Secondary pages (part 2): Profiles, the Infinity menu popup and the tutorial wizard — original layout.
#include "ui_internal.h"
#include "ui_render.h"
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cmath>
#include <tuple>
#include <algorithm>

bool name_ok(const std::string& n, std::string* why);
void set_clipboard(const std::string& s);


// Profiles popover (PG_PROFILES): panel at card-local (11,58)-(298,178.6) over the Editing page
float page_profiles(App& app, ImDrawList* dl, ImVec2 o, float width, float y, float ct, float cb) {
    (void)app; (void)dl; (void)o; (void)width; (void)y; (void)ct; (void)cb; return 0;
}
void draw_profiles_popover(App& app, ImDrawList* dl, float cx, float cy) {
    const ImU32 colWhite = IM_COL32(236, 237, 239, 255);
    const ImU32 colDim = IM_COL32(154, 157, 165, 255);
    float px = cx + 11 * gU, py = cy + 58 * gU, pw = 287 * gU, ph = 120.6f * gU;
    rrect(dl, ImVec2(px, py), ImVec2(px + pw, py + ph), 12 * gU, IM_COL32(28, 30, 35, 255), IM_COL32(44, 46, 52, 255), 1.0f);
    dl->AddLine(ImVec2(px + 15.5f * gU - 2.0f * gU, py + 30.5f * gU), ImVec2(px + 15.5f * gU + 2.0f * gU, py + 26 * gU), colWhite, 1.8f * gU);
    dl->AddLine(ImVec2(px + 15.5f * gU + 2.0f * gU, py + 26 * gU), ImVec2(px + 15.5f * gU - 2.0f * gU, py + 35 * gU), colWhite, 1.8f * gU);
    txt(dl, FnMedium(), 17.0f * gU, ImVec2(px + 25 * gU, py + 20 * gU), colWhite, "Profiles");
    // Default (current) profile in the accent colour
    txt(dl, FnRegular(), 15.5f * gU, ImVec2(px + 25 * gU, py + 53 * gU), T.accent, app.activeProfile.c_str());
    txt(dl, FnRegular(), 15.0f * gU, ImVec2(px + 25 * gU, py + 84 * gU), colDim, "Save as new profile");
    if (hit(620000, ImVec2(px + 16 * gU, py + 48 * gU), ImVec2(pw - 32 * gU, 32 * gU))) {
        app.activeProfile = "Default";
        app.page = PG_EDIT;
        if (!app.headless) app.setToast("Loaded Default. Macros paused.");
    }
    if (hit(620001, ImVec2(px + 16 * gU, py + 78 * gU), ImVec2(pw - 32 * gU, 32 * gU))) {
        app.page = PG_EDIT;
        if (!app.headless) app.setToast("Saved as " + app.activeProfile);
    }
}


// ---------------------------------------------------------------- Infinity menu popup (original layout)
void draw_infinity_popup(App& app, ImDrawList* dl, float W, float H) {
    (void)W; (void)H;
    const float cardW = 818 * gU, cardH = 560 * gU;
    float cx = std::floor((ImGui::GetIO().DisplaySize.x - cardW) * 0.5f), cy = std::floor((ImGui::GetIO().DisplaySize.y - cardH) * 0.5f);
    // Original popup: 291x537 at card (10,60): two plain rows, eleven card rows (30 px high, 36 px pitch) and Quit.
    float px = cx + 10 * gU, py = cy + 60 * gU, pw = 291 * gU, ph = 537 * gU;
    dl->AddRectFilled(ImVec2(px, py), ImVec2(px + pw, py + ph), IM_COL32(28, 30, 35, 255), 12 * gU);
    dl->AddRect(ImVec2(px, py), ImVec2(px + pw, py + ph), IM_COL32(44, 46, 52, 255), 12 * gU, 0, 1.0f);
    int onCount = 0;
    for (const auto& f : app.feats) if (f.on) ++onCount;
    auto lookName = [&]() -> const char* {
        switch (app.cfg.hud.look.style) { case 1: return "Glass"; case 2: return "Key caps"; case 3: return "Text only"; default: return "Plain"; }
    };
    struct Row { const char* label; std::string right; int kind; const char* arrow; }; // 0 plain, 1 card value, 2 card toggle, 3 response, 4 quit
    std::string resp = "54 \xc2\xb5s";
    Row rows[14];
    rows[0] = { "Profile", app.activeProfile, 0, "r" };
    rows[1] = { "Look", lookName(), 0, "r" };
    rows[2] = { "Start / stop", key_name(app.binds[B_Toggle]), 1, "" };
    rows[3] = { "Open menu", key_name(app.menuKey), 1, "" };
    rows[4] = { "Time left", "None", 1, "r" };
    rows[5] = { "Automatic tuning", app.cfg.tuningOn > 0.5f ? "On" : "Off", 1, "r" };
    rows[6] = { "Macros work", app.cfg.gate == 2 ? "In games only" : "Everywhere", 1, "d" };
    rows[7] = { "Sound on start and stop", "", 2, "" };
    rows[8] = { "Visuals over the game", Sf("%d on", onCount), 1, "r" };
    rows[9] = { "Tutorial", "", 1, "r" };
    rows[10] = { "Hide from captures", "", 2, "" };
    rows[11] = { "Hide from taskbar", "", 2, "" };
    rows[12] = { "Response", resp, 3, "" };
    rows[13] = { "Quit", "", 4, "" };
    float rowCy[14];
    rowCy[0] = 86.5f; rowCy[1] = 126.5f;
    for (int i = 2; i <= 12; ++i) rowCy[i] = 164.5f + (i - 2) * 36.0f;
    rowCy[13] = 567.0f;
    auto chev = [&](float ax, float ay, ImU32 col, bool down) {
        float sc = gU;
        if (down) {
            dl->AddLine(ImVec2(ax - 3.2f * sc, ay - 1.4f * sc), ImVec2(ax, ay + 1.8f * sc), col, 1.4f * gU);
            dl->AddLine(ImVec2(ax, ay + 1.8f * sc), ImVec2(ax + 3.2f * sc, ay - 1.4f * sc), col, 1.4f * gU);
        } else {
            dl->AddLine(ImVec2(ax - 1.4f * sc, ay - 3.2f * sc), ImVec2(ax + 1.8f * sc, ay), col, 1.4f * gU);
            dl->AddLine(ImVec2(ax + 1.8f * sc, ay), ImVec2(ax - 1.4f * sc, ay + 3.2f * sc), col, 1.4f * gU);
        }
    };
    bool anyHit = false;
    for (int i = 0; i < 14; ++i) {
        float rcy = py + rowCy[i] * gU;
        bool isCard = rows[i].kind >= 1 && rows[i].kind <= 3;
        bool click = false;
        if (isCard) {
            ImVec2 ra(px + 7 * gU, rcy - 15 * gU), rb(px + pw - 12 * gU, rcy + 15 * gU);
            bool hov = inside(U->mouse, ra, ImVec2(rb.x - ra.x, rb.y - ra.y));
            click = hit(950000 + i, ra, ImVec2(rb.x - ra.x, rb.y - ra.y));
            dl->AddRectFilled(ra, rb, hov ? IM_COL32(40, 42, 48, 255) : IM_COL32(35, 37, 42, 255), 8 * gU);
        } else {
            ImVec2 ra(px + 6 * gU, rcy - 15 * gU), rb(px + pw - 6 * gU, rcy + 15 * gU);
            click = hit(950000 + i, ra, ImVec2(rb.x - ra.x, rb.y - ra.y));
        }
        if (click) anyHit = true;
        float tx = px + 17 * gU;
        if (rows[i].kind == 2) {
            bool on = (i == 7) ? app.cfg.sound : (i == 10) ? app.cfg.hideCapture : app.cfg.hideTaskbar;
            txt(dl, FnRegular(), 13.5f * gU, ImVec2(tx, rcy - 9.5f * gU), IM_COL32(154, 157, 165, 255), rows[i].label);
            float sw = 32 * gU, sh = 18 * gU;
            ImVec2 tp(px + pw - 29 * gU - sw, rcy - sh * 0.5f);
            dl->AddRectFilled(tp, ImVec2(tp.x + sw, tp.y + sh), on ? T.accent : IM_COL32(43, 46, 53, 255), 9 * gU);
            dl->AddCircleFilled(ImVec2(on ? tp.x + sw - 9.5f * gU : tp.x + 9.5f * gU, rcy), 6 * gU, on ? IM_COL32(14, 15, 17, 255) : IM_COL32(154, 157, 165, 255), 24);
            if (click) {
                if (i == 7) app.cfg.sound = !app.cfg.sound;
                else if (i == 10) app.cfg.hideCapture = !app.cfg.hideCapture;
                else app.cfg.hideTaskbar = !app.cfg.hideTaskbar;
                config_save(app);
            }
        } else {
            bool plainTop = (i == 0 || i == 1);
            ImU32 lc = plainTop ? T.text : IM_COL32(154, 157, 165, 255);
            if (i == 13) lc = IM_COL32(154, 157, 165, 255);
            txt(dl, plainTop ? FnMedium() : FnRegular(), 13.5f * gU, ImVec2(tx, rcy - 9.5f * gU), lc, rows[i].label);
            float rx = px + pw - 29 * gU;
            float aw = rows[i].arrow[0] ? 14 * gU : 0;
            if (!rows[i].right.empty()) {
                ImU32 vc = IM_COL32(154, 157, 165, 255);
                if (i == 4) vc = T.accent;
                if (i == 2 || i == 3 || i == 12) vc = IM_COL32(214, 216, 221, 255);
                float rw2 = txt_w(FnRegular(), 13.5f * gU, rows[i].right);
                if (i == 12) {
                    for (int b = 0; b < 3; ++b) {
                        float bx = rx - aw - rw2 - 20 * gU + b * 3.4f * gU, bh = (4.0f + 1.8f * b) * gU;
                        dl->AddRectFilled(ImVec2(bx, rcy + 6 * gU - bh), ImVec2(bx + 2.0f * gU, rcy + 6 * gU), T.accent, 1.0f * gU);
                    }
                }
                txt(dl, FnRegular(), 13.5f * gU, ImVec2(rx - aw - rw2, rcy - 9.5f * gU), vc, rows[i].right);
            }
            if (rows[i].arrow[0]) chev(rx - 5 * gU, rcy, IM_COL32(120, 123, 131, 255), rows[i].arrow[0] == 'd');
            if (click) {
                if (i == 13) {
                    app.menuPopupOpen = false;
                    if (app.hwnd) PostMessageW(app.hwnd, WM_CLOSE, 0, 0);
                } else {
                    app.menuPopupOpen = false;
                    app.detailFeat = -1; app.search.clear(); app.focusSearch = false;
                    switch (i) {
                    case 0: app.page = PG_PROFILES; break;
                    case 1: app.page = PG_VISUALS; break;
                    case 2: app_begin_capture(app, B_Toggle); break;
                    case 3: app_begin_capture(app, B_COUNT); break;
                    case 4: app.setToast("Your time is your own."); break;
                    case 5: app.page = PG_SETTINGS; break;
                    case 6: app.cfg.gate = (app.cfg.gate == 2) ? 1 : 2; app.cfg.gate = (app.cfg.gate == 1) ? 2 : 1; app_save_profile(app); app.page = PG_EDIT; break;
                    case 8: app.page = PG_VISUALS; break;
                    case 9: app.tutorialStep = 0; app.cfg.tutorial = 0; app.page = PG_EDIT; config_save(app); break;
                    default: break;
                    }
                }
            }
        }
    }
    if (app.menuPopupOpen && !anyHit && ImGui::IsMouseClicked(0) &&
        inside(U->mouse, ImVec2(0, 0), ImVec2((float)ImGui::GetIO().DisplaySize.x, (float)ImGui::GetIO().DisplaySize.y)) &&
        !inside(U->mouse, ImVec2(px, py), ImVec2(pw, ph))) {
        app.menuPopupOpen = false;
    }
}

// ---------------------------------------------------------------- Tutorial
void ui_tutorial_finish(App& app) {
    app.tutorialStep = -1;
    app.cfg.tutorial = -1;
    app.page = PG_EDIT;
    app.capturing = -1;
    app_save_profile(app);
}

void draw_tutorial(App& app, ImDrawList* dl, float W, float H) {
    int step = std::max(0, std::min(3, app.tutorialStep));
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), IM_COL32(8, 9, 11, 168));
    float cw = 602 * gU, ch = 451 * gU;
    float tx = std::floor((W - cw) * 0.5f) + 1.0f * gU, ty = std::floor((H - ch) * 0.5f) + 0.5f;
    rrect(dl, ImVec2(tx, ty), ImVec2(tx + cw, ty + ch), 14 * gU, IM_COL32(28, 30, 35, 255), IM_COL32(44, 46, 52, 255), 1.0f);
    const ImU32 colWhite = IM_COL32(236, 237, 239, 255);
    const ImU32 colDim = IM_COL32(154, 157, 165, 255);
    const ImU32 colBody = IM_COL32(214, 216, 221, 255);

    static const char* partName[4] = { "Your keys", "Start and stop", "Finding your way", "The macros" };
    static const char* titles[4] = {
        "Welcome to Infinity!", "Start and stop", "Finding your way", "The macros"
    };
    static const char* subs[4] = {
        "Let's set it up together. It is easy, and you only do it once.",
        "Two keys control the app. One starts your macros, the other stops them.",
        "Everything is one or two clicks away. Here is where things live.",
        "Every macro is a card. Turn it on, set its keys, and the app does the rest."
    };
    static const char* items[4][3] = {
        { "You tell us which keys you use in Fortnite.",
          "You learn the two keys that control this app.",
          "We show you every macro. You pick the ones you want." },
        { "Start and stop: one key switches your macros on and off.",
          "Macros work: choose whether they run everywhere or only in games.",
          "The Infinity menu shows what is on and lets you pause it." },
        { "Editing and Building hold the two halves of the app.",
          "Search finds any macro or setting by name, from any page.",
          "The Infinity logo opens the menu and the quick switches." },
        { "Press a key to light the keys your macro uses.",
          "Drag an action onto a key, or drag it to another key, to move it.",
          "Turn on the ones you want now. You can change them any time." }
    };

    // Header
    std::string head = Sf("Part %d of 4: %s", step + 1, partName[step]);
    txt(dl, FnRegular(), 14.5f * gU, ImVec2(tx + 23 * gU, ty + 13.5f * gU), colDim, head);
    {
        const char* sk = "Skip tutorial";
        float sw = txt_w(FnRegular(), 14.5f * gU, sk);
        txt(dl, FnRegular(), 14.5f * gU, ImVec2(tx + cw - 23 * gU - sw, ty + 13.5f * gU), colDim, sk);
        if (hit(970000, ImVec2(tx + cw - 23 * gU - sw - 6 * gU, ty + 8 * gU), ImVec2(sw + 12 * gU, 26 * gU))) ui_tutorial_finish(app);
    }
    // Progress segments
    {
        float sx = tx + 26 * gU, sy = ty + 38 * gU, sw = 557 * gU, gap = 6 * gU;
        float segW = (sw - gap * 3) / 4.0f;
        for (int i = 0; i < 4; ++i) rrect(dl, ImVec2(sx + (segW + gap) * i, sy), ImVec2(sx + (segW + gap) * i + segW, sy + 2.5f * gU), 1.25f * gU, IM_COL32(52, 55, 62, 255));
        float fillW = 18 * gU + (float)step * (segW + gap);
        dl->PushClipRect(ImVec2(sx, sy - 1), ImVec2(sx + fillW, sy + 4 * gU), false);
        dl->AddRectFilled(ImVec2(sx, sy), ImVec2(sx + sw, sy + 2.5f * gU), T.accent, 1.25f * gU);
        dl->PopClipRect();
    }
    // Big peach squircle badge with the Infinity logo
    {
        float bx = tx + 248 * gU, by = ty + 64 * gU, bw = 106 * gU, bh = 102 * gU;
        rrect(dl, ImVec2(bx, by), ImVec2(bx + bw, by + bh), 27 * gU, IM_COL32(242, 169, 126, 255));
        rrect(dl, ImVec2(bx + 27 * gU, by + 25 * gU), ImVec2(bx + 79 * gU, by + 77 * gU), 14 * gU, IM_COL32(28, 30, 35, 255));
        ImVec2 c1(bx + 44 * gU, by + 51 * gU), c2(bx + 62 * gU, by + 51 * gU);
        dl->AddCircle(c1, 8.5f * gU, colWhite, 28, 3.0f * gU);
        dl->AddCircle(c2, 8.5f * gU, colWhite, 28, 3.0f * gU);
    }
    // Title + subtitle
    {
        float tw = txt_w(FnMedium(), 24.5f * gU, titles[step]);
        txt(dl, FnMedium(), 24.5f * gU, ImVec2(tx + (cw - tw) * 0.5f, ty + 185 * gU), colWhite, titles[step]);
        float sw = txt_w(FnRegular(), 14.0f * gU, subs[step]);
        txt(dl, FnRegular(), 14.0f * gU, ImVec2(tx + (cw - sw) * 0.5f, ty + 222 * gU), colDim, subs[step]);
    }
    // Three numbered points
    for (int i = 0; i < 3; ++i) {
        float cyy = ty + (258.0f + 34.5f * (float)i) * gU;
        ImVec2 c(tx + 119 * gU, cyy);
        dl->AddCircleFilled(c, 10.5f * gU, T.accent, 28);
        char num[4]; snprintf(num, sizeof(num), "%d", i + 1);
        float nw = txt_w(FnMedium(), 13.0f * gU, num);
        txt(dl, FnMedium(), 13.0f * gU, ImVec2(c.x - nw * 0.5f, c.y - 7.5f * gU), IM_COL32(26, 22, 20, 255), num);
        txt(dl, FnRegular(), 14.5f * gU, ImVec2(tx + 147 * gU, cyy - 9.0f * gU), colBody, items[step][i]);
    }
    // Primary button
    {
        ImVec2 a(tx + 468 * gU, ty + 394 * gU), b(tx + 576 * gU, ty + 429 * gU);
        bool hov = inside(U->mouse, a, ImVec2(b.x - a.x, b.y - a.y));
        rrect(dl, a, b, 17.5f * gU, hov ? IM_COL32(250, 184, 144, 255) : IM_COL32(242, 169, 126, 255));
        const char* lbl = step == 3 ? "Finish" : "Let's go";
        float lw = txt_w(FnMedium(), 15.5f * gU, lbl);
        txt(dl, FnMedium(), 15.5f * gU, ImVec2(a.x + (b.x - a.x - lw) * 0.5f, a.y + 10 * gU), IM_COL32(26, 22, 20, 255), lbl);
        if (hit(970001, a, ImVec2(b.x - a.x, b.y - a.y))) {
            if (step >= 3) ui_tutorial_finish(app);
            else { app.tutorialStep = step + 1; config_save(app); }
        }
    }
}
