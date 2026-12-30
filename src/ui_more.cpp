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

float page_profiles(App& app, ImDrawList* dl, ImVec2 o, float width, float y, float ct, float cb) {
    const float pad = 18.0f * gU;
    {
        bool formOpen = app.newProfileOpen || app.renameProfileOpen || app.importOpen;
        float h = pad + 52 * gU + 44 * gU + 12 * gU + (formOpen ? 76 * gU : 0) + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            txt(dl, FnSerif(), 14.5f * gU, ImVec2(o.x + pad, y + pad - 2 * gU), T.text, "Current profile");
            txt(dl, FnSmall(), 12.5f * gU, ImVec2(o.x + pad, y + pad + 20 * gU), T.dim, "Changes are saved to this profile as you go.");
            float nameW = txt_w(FnSerif(), 14.5f * gU, "Current profile");
            ImVec2 pp(o.x + pad + nameW + 16 * gU, y + pad + 18 * gU);
            rrect(dl, pp, pp + ImVec2(64 * gU, 22 * gU), 11 * gU, A(T.accent, 40));
            txt(dl, FnMedium(), 11.5f * gU, ImVec2(pp.x + 14 * gU, pp.y + 3.5f * gU), T.accent, "Active");
            float yy = y + pad + 52 * gU;
            float bx = o.x + pad;
            float bh = 34 * gU;
            if (w_button(601001, ImVec2(bx, yy), 116 * gU, bh, "New profile", 1)) { app.newProfileOpen = true; app.renameProfileOpen = false; app.importOpen = false; app.nameBuf[0] = 0; }
            if (w_button(601002, ImVec2(bx + 126 * gU, yy), 92 * gU, bh, "Rename", 1)) {
                if (app.activeProfile == "Default") app.setToast("The Default profile cannot be renamed.");
                else { app.renameProfileOpen = true; app.newProfileOpen = false; app.importOpen = false; strncpy(app.nameBuf, app.activeProfile.c_str(), sizeof(app.nameBuf) - 1); app.nameBuf[sizeof(app.nameBuf) - 1] = 0; }
            }
            if (w_button(601003, ImVec2(bx + 228 * gU, yy), 86 * gU, bh, "Delete", 3)) {
                if (app.activeProfile == "Default") app.setToast("The Default profile cannot be deleted.");
                else {
                    std::string old = app.activeProfile;
                    profiles_delete(old);
                    app.activeProfile = "Default";
                    profiles_load(app, "Default");
                    engine_refresh_aim(app.eng);
                    app_save_profile(app);
                    app.setToast(Sf("Profile %s deleted.", old.c_str()));
                }
            }
            if (w_button(601004, ImVec2(bx + 324 * gU, yy), 142 * gU, bh, "Copy share code", 1)) {
                set_clipboard(make_share_code(app));
                app.setToast("Share code copied to the clipboard.");
            }
            if (w_button(601005, ImVec2(bx + 476 * gU, yy), 112 * gU, bh, "Import code", 1)) { app.importOpen = true; app.newProfileOpen = false; app.renameProfileOpen = false; app.importBuf[0] = 0; app.importMsg.clear(); }

            if (formOpen) {
                float fy = yy + 44 * gU;
                if (app.importOpen) {
                    w_input_buf("##importcode", ImVec2(bx, fy), width - pad * 2 - 210 * gU, app.importBuf, sizeof(app.importBuf), "Paste a share code here");
                    if (w_button(601006, ImVec2(o.x + width - pad - 196 * gU, fy), 96 * gU, 30 * gU, "Import", 2)) {
                        std::string err;
                        if (read_share_code(app, app.importBuf, &err)) {
                            engine_refresh_aim(app.eng);
                            app_save_profile(app);
                            app.importOpen = false;
                            app.setToast("Profile imported.");
                        } else {
                            app.importMsg = err.empty() ? "This code is not valid." : err;
                            app.setToast(app.importMsg);
                        }
                    }
                    if (w_button(601007, ImVec2(o.x + width - pad - 90 * gU, fy), 90 * gU, 30 * gU, "Cancel", 0)) { app.importOpen = false; app.importMsg.clear(); }
                } else {
                    w_input_buf("##profilename", ImVec2(bx, fy), 280 * gU, app.nameBuf, sizeof(app.nameBuf), "Profile name");
                    const char* okLabel = app.renameProfileOpen ? "Rename" : "Create";
                    bool doIt = w_button(601008, ImVec2(bx + 292 * gU, fy), 96 * gU, 30 * gU, okLabel, 2);
                    if (w_button(601009, ImVec2(bx + 398 * gU, fy), 84 * gU, 30 * gU, "Cancel", 0)) { app.newProfileOpen = false; app.renameProfileOpen = false; }
                    if (doIt) {
                        std::string nn = app.nameBuf;
                        while (!nn.empty() && nn.front() == ' ') nn.erase(nn.begin());
                        while (!nn.empty() && nn.back() == ' ') nn.pop_back();
                        std::string why;
                        auto list = profiles_list();
                        bool exists = std::find(list.begin(), list.end(), nn) != list.end();
                        if (!name_ok(nn, &why)) app.setToast(why);
                        else if (app.renameProfileOpen) {
                            if (exists && nn != app.activeProfile) app.setToast("A profile with that name already exists.");
                            else {
                                std::string old = app.activeProfile;
                                app.activeProfile = nn;
                                app_save_profile(app);
                                if (old != "Default" && old != nn) profiles_delete(old);
                                app.renameProfileOpen = false;
                                app.setToast(Sf("Profile renamed to %s.", nn.c_str()));
                            }
                        } else {
                            if (exists) app.setToast("A profile with that name already exists.");
                            else {
                                app.activeProfile = nn;
                                app_save_profile(app);
                                app.newProfileOpen = false;
                                app.setToast(Sf("Profile %s created.", nn.c_str()));
                            }
                        }
                    }
                }
                if (!app.importMsg.empty()) txt(dl, FnSmall(), 12 * gU, ImVec2(bx, fy + 36 * gU), Mix(T.second, T.white, 0.3f), app.importMsg);
            }
        }
        y += h + 14 * gU;
    }
    {
        auto list = profiles_list();
        float cellH = 44 * gU;
        float h = pad + 46 * gU + cellH * (float)list.size() + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            txt(dl, FnSerif(), 14.5f * gU, ImVec2(o.x + pad, y + pad - 2 * gU), T.text, "Profiles");
            txt(dl, FnSmall(), 12.5f * gU, ImVec2(o.x + pad, y + pad + 20 * gU), T.dim, Sf("%d saved %s. Click one to switch.", (int)list.size(), list.size() == 1 ? "profile" : "profiles"));
            float yy = y + pad + 46 * gU;
            for (size_t i = 0; i < list.size(); ++i) {
                bool active = list[i] == app.activeProfile;
                ImVec2 ra(o.x + 10 * gU, yy), rb(o.x + width - 10 * gU, yy + cellH - 4 * gU);
                bool clicked = hit(601100 + (int)i, ra, ImVec2(rb.x - ra.x, rb.y - ra.y));
                bool hovv = ImGui::IsItemHovered();
                if (active) rrect(dl, ra, rb, 10 * gU, A(T.accent, 22), A(T.accent, 60));
                else if (hovv) rrect(dl, ra, rb, 10 * gU, A(T.white, 12));
                txt(dl, active ? FnMedium() : FnRegular(), 13.5f * gU, ImVec2(ra.x + 14 * gU, ra.y + 10 * gU), active ? T.text : T.dim, list[i]);
                if (active) {
                    float tw = txt_w(FnMedium(), 11.5f * gU, "Active");
                    txt(dl, FnMedium(), 11.5f * gU, ImVec2(rb.x - tw - 16 * gU, ra.y + 12 * gU), T.accent, "Active");
                }
                if (clicked && !active) {
                    app_save_profile(app);
                    if (profiles_load(app, list[i])) {
                        engine_refresh_aim(app.eng);
                        config_save(app);
                        app.setToast(Sf("Switched to %s.", list[i].c_str()));
                    } else app.setToast("This profile could not be opened.");
                    app.newProfileOpen = app.renameProfileOpen = app.importOpen = false;
                }
                yy += cellH;
            }
        }
        y += h + 14 * gU;
    }
    return y;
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
    int step = std::max(0, std::min(5, app.tutorialStep));
    // dim the whole screen behind the wizard (original: menu dimmed under the card)
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), IM_COL32(8, 9, 11, 168));
    float cw = 600 * gU, ch = 449 * gU;
    float tx = std::floor((W - cw) * 0.5f), ty = std::floor((H - ch) * 0.5f + 0.5f);
    glass(dl, tx, ty, tx + cw, ty + ch, 14 * gU, 18.0f, 0.985f, 0.0f, 0.42f, 0.50f, 1);
    rrect(dl, ImVec2(tx, ty), ImVec2(tx + cw, ty + ch), 14 * gU, 0, IM_COL32(52, 55, 63, 255), 1.0f);

    static const char* titles[6] = {
        "Welcome to Infinity!", "Start and stop", "Your game keys", "Pick your macros", "Open the menu", "You are ready!"
    };
    static const char* parts[6] = { "Your keys", "Your keys", "Your keys", "Your macros", "Open menu", "Ready" };
    static const char* bodies[6] = {
        "Let's set it up together. It is easy, and you only do it once.",
        "Pick a key you can press without looking. It turns every macro on and off.",
        "Copy the keys from Fortnite: Settings, Keyboard Controls.",
        "Switch on the ones you want. You can change this any time.",
        "Press this key any time to open or close Infinity. It stays out of your way while you play.",
        "Everything is set. Press %s to start, and have fun."
    };
    static const char* bullets[3] = {
        "You tell us which keys you use in Fortnite.",
        "You learn the two keys that control this app.",
        "We show you every macro. You pick the ones you want."
    };

    // header
    txt(dl, FnMedium(), 13.0f * gU, ImVec2(tx + 19 * gU, ty + 17 * gU), T.text, Sf("Part %d of 6: %s", step + 1, parts[step]));
    {
        const char* skip = "Skip tutorial";
        float sw = txt_w(FnRegular(), 12.5f * gU, skip);
        bool hov = inside(U->mouse, ImVec2(tx + cw - 20 * gU - sw, ty + 14 * gU), ImVec2(sw, 22 * gU));
        txt(dl, FnRegular(), 12.5f * gU, ImVec2(tx + cw - 20 * gU - sw, ty + 16 * gU), hov ? T.text : T.dim, skip);
        if (hit(810001, ImVec2(tx + cw - 26 * gU - sw, ty + 10 * gU), ImVec2(sw + 12 * gU, 28 * gU))) { ui_tutorial_finish(app); return; }
    }
    // progress segments
    {
        float segW = (cw - 38 * gU - 5 * 5 * gU) / 6.0f;
        for (int i = 0; i < 6; ++i) {
            float sx = tx + 19 * gU + i * (segW + 5 * gU);
            rrect(dl, ImVec2(sx, ty + 40 * gU), ImVec2(sx + segW, ty + 43 * gU), 1.5f * gU, IM_COL32(52, 55, 63, 255));
            if (i <= step) rrect(dl, ImVec2(sx, ty + 40 * gU), ImVec2(sx + segW, ty + 43 * gU), 1.5f * gU, T.accent);
        }
    }

    if (step == 0) {
        // big app tile (original: 100x100 peach rounded tile with the infinity glyph)
        float iw = 100 * gU, ih = 100 * gU;
        ImVec2 ia((W - iw) * 0.5f, ty + 56 * gU);
        blob_panel(dl, ia.x, ia.y, ia.x + iw, ia.y + ih, 24 * gU, T.accent, 0.97f, 0.25f, 0);
        rrect(dl, ImVec2(ia.x + 12 * gU, ia.y + 3 * gU), ImVec2(ia.x + iw - 12 * gU, ia.y + 10 * gU), 4 * gU, A(T.white, 38));
        ui_logo(dl, ImVec2(ia.x + iw * 0.5f, ia.y + ih * 0.5f), 24 * gU, IM_COL32(24, 17, 12, 255), 5.4f * gU);
        ImVec2 ts = txt_size(FnHero(), 28.0f * gU, titles[0], 0);
        txt(dl, FnHero(), 28.0f * gU, ImVec2((W - ts.x) * 0.5f, ty + 190 * gU), T.text, titles[0]);
        ImVec2 bs = txt_size(FnBody(), 15.0f * gU, bodies[0], 0);
        txt(dl, FnBody(), 15.0f * gU, ImVec2((W - bs.x) * 0.5f, ty + 228 * gU), T.dim, bodies[0]);
        float by = ty + 270 * gU;
        for (int i = 0; i < 3; ++i) {
            ImVec2 c(tx + 116 * gU, by + 10 * gU + i * 34 * gU);
            blob_panel(dl, c.x - 9 * gU, c.y - 9 * gU, c.x + 9 * gU, c.y + 9 * gU, 9 * gU, IM_COL32(118, 92, 76, 255), 0.95f, 0.10f, 0);
            char num[4]; snprintf(num, sizeof(num), "%d", i + 1);
            float nw = txt_w(FnMedium(), 11.0f * gU, num);
            txt(dl, FnMedium(), 11.0f * gU, ImVec2(c.x - nw * 0.5f, c.y - 8.0f * gU), IM_COL32(236, 220, 208, 255), num);
            txt(dl, FnBody(), 14.5f * gU, ImVec2(tx + 140 * gU, by - 1 * gU + i * 34 * gU), IM_COL32(226, 228, 232, 255), bullets[i]);
        }
        if (w_button(810011, ImVec2(tx + cw - 128 * gU, ty + 395 * gU), 103 * gU, 34 * gU, "Let's go", 2)) {
            app.tutorialStep = 1; app.cfg.tutorial = 1; config_save(app);
        }
        return;
    }

    // steps 1..5: title + body + controls inside the card
    txt(dl, FnHero(), 22.0f * gU, ImVec2(tx + 30 * gU, ty + 62 * gU), T.text, titles[step]);
    std::string body = step == 5 ? Sf(bodies[5], key_name(app.binds[B_Toggle]).c_str()) : bodies[step];
    txt_wrapped(dl, FnBody(), 14.0f * gU, ImVec2(tx + 30 * gU, ty + 100 * gU), T.dim, body, cw - 60 * gU);
    float cx0 = tx + 30 * gU, cwid = cw - 60 * gU, cy0 = ty + 148 * gU;
    if (step == 1) {
        txt(dl, FnMedium(), 13.5f * gU, ImVec2(cx0, cy0), T.text, "Start / stop key");
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 21 * gU), T.dim, "Turns every macro on and off.");
        w_keycap(811001, ImVec2(cx0, cy0 + 54 * gU), cwid, 56 * gU, B_Toggle);
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 122 * gU), T.faint, "Click the keycap, then press a key.");
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 142 * gU), T.faint, "F12 cancels. Start / stop cannot be left empty.");
    } else if (step == 2) {
        txt(dl, FnMedium(), 13.5f * gU, ImVec2(cx0, cy0), T.text, "Your game keys");
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 21 * gU), T.dim, "Click a keycap to change it.");
        const int binds[8] = { B_Edit, B_Select, B_Reset, B_Wall, B_Floor, B_Cone, B_Sprint, B_Crouch };
        for (int i = 0; i < 8; ++i) {
            int col = i % 2, row = i / 2;
            float x = cx0 + col * (cwid * 0.5f + 6 * gU);
            float yy = cy0 + 50 * gU + row * 54 * gU;
            txt(dl, FnSmall(), 12.0f * gU, ImVec2(x, yy), T.dim, bind_desc(binds[i]));
            w_keycap(811100 + i, ImVec2(x, yy + 17 * gU), cwid * 0.5f - 10 * gU, 32 * gU, binds[i]);
        }
    } else if (step == 3) {
        txt(dl, FnMedium(), 13.5f * gU, ImVec2(cx0, cy0), T.text, "Macros");
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 21 * gU), T.dim, "Switch on what you want to use.");
        const char* ids[8] = { "drag", "single", "instabuild", "prefire", "clicksprint", "mantle", "quickfire", "fastheal" };
        for (int i = 0; i < 8; ++i) {
            int fi = feature_index(app, ids[i]);
            if (fi < 0) continue;
            float yy = cy0 + 46 * gU + i * 32 * gU;
            txt(dl, FnRegular(), 13.5f * gU, ImVec2(cx0 + 2 * gU, yy + 3 * gU), T.text, app.feats[fi].title);
            ImVec2 tp(cx0 + cwid - 34 * gU, yy + 4 * gU);
            bool c = hit(811200 + i, tp, ImVec2(32 * gU, 18 * gU));
            blob_toggle(dl, tp.x, tp.y, 32 * gU, 18 * gU, app.feats[fi].on ? 1.0f : 0.0f, ImGui::IsItemHovered());
            if (c) { app.feats[fi].on = !app.feats[fi].on; app_save_profile(app); }
        }
        int onCount = 0;
        for (const auto& f : app.feats) if (f.on) ++onCount;
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, ty + ch - 52 * gU), onCount > 0 ? T.accent : T.faint,
            onCount > 0 ? Sf("You switched on %d %s. You can change this later.", onCount, onCount == 1 ? "macro" : "macros")
                        : std::string("You can switch macros on later on their pages."));
    } else if (step == 4) {
        txt(dl, FnMedium(), 13.5f * gU, ImVec2(cx0, cy0), T.text, "Open menu key");
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 21 * gU), T.dim, "Opens and closes this menu.");
        w_keycap(811301, ImVec2(cx0, cy0 + 54 * gU), cwid, 56 * gU, B_COUNT);
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 122 * gU), T.faint, "F12 cancels. The default is Insert.");
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 142 * gU), T.faint, "F12 always stops every macro at once.");
    } else {
        std::string k = key_name(app.binds[B_Toggle]);
        txt(dl, FnMedium(), 13.5f * gU, ImVec2(cx0, cy0), T.text, "Ready to play");
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 21 * gU), T.dim, "A quick look at your two keys:");
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 50 * gU), T.dim, "Start and stop");
        rrect(dl, ImVec2(cx0 + cwid - 116 * gU, cy0 + 42 * gU), ImVec2(cx0 + cwid, cy0 + 76 * gU), 9 * gU, A(T.white, 14), T.cardLine);
        { float tw = txt_w(FnMedium(), 13 * gU, k); txt(dl, FnMedium(), 13 * gU, ImVec2(cx0 + cwid - 58 * gU - tw * 0.5f, cy0 + 51 * gU), T.text, k); }
        std::string mk = key_name(app.menuKey);
        txt(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 104 * gU), T.dim, "Open the menu");
        rrect(dl, ImVec2(cx0 + cwid - 116 * gU, cy0 + 96 * gU), ImVec2(cx0 + cwid, cy0 + 130 * gU), 9 * gU, A(T.white, 14), T.cardLine);
        { float tw = txt_w(FnMedium(), 13 * gU, mk); txt(dl, FnMedium(), 13 * gU, ImVec2(cx0 + cwid - 58 * gU - tw * 0.5f, cy0 + 105 * gU), T.text, mk); }
        txt_wrapped(dl, FnSmall(), 12.0f * gU, ImVec2(cx0, cy0 + 154 * gU), T.faint, "You can change every key later on the Keys page.", cwid);
    }

    // bottom buttons
    float by = ty + 395 * gU;
    if (step > 0) {
        if (w_button(810010, ImVec2(tx + cw - 216 * gU, by), 84 * gU, 34 * gU, "Back", 1)) {
            app.tutorialStep = step - 1; app.cfg.tutorial = app.tutorialStep; config_save(app);
            return;
        }
    }
    const char* nextLabel = step == 5 ? "Finish" : "Next";
    if (w_button(810011, ImVec2(tx + cw - 124 * gU, by), 96 * gU, 34 * gU, nextLabel, 2)) {
        if (step == 5) { ui_tutorial_finish(app); return; }
        app.tutorialStep = step + 1; app.cfg.tutorial = app.tutorialStep; config_save(app);
    }
}
