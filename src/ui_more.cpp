// Secondary pages (part 2): Profiles, the Infinity menu popup and the tutorial wizard.
#include "ui_internal.h"
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cmath>
#include <tuple>
#include <algorithm>

bool name_ok(const std::string& n, std::string* why);
void set_clipboard(const std::string& s);
void section_title(ImDrawList* dl, ImVec2 o, float width, float y, const std::string& title, const std::string& sub);

float page_profiles(App& app, ImDrawList* dl, ImVec2 o, float width, float y, float ct, float cb) {
    const float pad = 18.0f * gU;
    {
        bool formOpen = app.newProfileOpen || app.renameProfileOpen || app.importOpen;
        float h = pad + 52 * gU + 44 * gU + 12 * gU + (formOpen ? 76 * gU : 0) + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "Current profile", "Changes are saved to this profile as you go.");
            float nameW = txt_w(FnSerif(), 17 * gU, app.activeProfile);
            ImVec2 pp(o.x + pad + nameW + 16 * gU, y + pad + 4 * gU);
            rrect(dl, pp, pp + ImVec2(64 * gU, 24 * gU), 12 * gU, A(T.accent, 40));
            txt(dl, FnMedium(), 11.5f * gU, ImVec2(pp.x + 14 * gU, pp.y + 4.5f * gU), T.accent, "Active");
            float yy = y + pad + 58 * gU;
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
                    bool enter = false;
                    (void)enter;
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
        float cellH = 46 * gU;
        float h = pad + 46 * gU + cellH * (float)list.size() + 8 * gU;
        if (y + h >= ct - 8 * gU && y <= cb + 8 * gU) {
            panel_card(dl, o, width, y, h, ct, cb);
            section_title(dl, o, width, y, "Profiles", Sf("%d saved %s. Click one to switch.", (int)list.size(), list.size() == 1 ? "profile" : "profiles"));
            float yy = y + pad + 46 * gU;
            for (size_t i = 0; i < list.size(); ++i) {
                bool active = list[i] == app.activeProfile;
                ImVec2 ra(o.x + 10 * gU, yy), rb(o.x + width - 10 * gU, yy + cellH - 4 * gU);
                bool clicked = hit(601100 + (int)i, ra, ImVec2(rb.x - ra.x, rb.y - ra.y));
                bool hov = ImGui::IsItemHovered();
                if (active) rrect(dl, ra, rb, 10 * gU, A(T.accent, 22), A(T.accent, 60));
                else if (hov) rrect(dl, ra, rb, 10 * gU, A(T.white, 12));
                txt(dl, active ? FnMedium() : FnRegular(), 14 * gU, ImVec2(ra.x + 14 * gU, ra.y + 11 * gU), active ? T.text : T.dim, list[i]);
                if (active) {
                    float tw = txt_w(FnMedium(), 11.5f * gU, "Active");
                    txt(dl, FnMedium(), 11.5f * gU, ImVec2(rb.x - tw - 16 * gU, ra.y + 13 * gU), T.accent, "Active");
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

// ---------------------------------------------------------------- Infinity menu popup
void draw_infinity_popup(App& app, ImDrawList* dl, float W, float H) {
    (void)W; (void)H;
    float sb = 236 * gU;
    struct Item { int page; const char* title; const char* sub; };
    const Item items[] = {
        { PG_COLOURS, "Colours", "Accent, background and interface" },
        { PG_PROFILES, "Profiles", "Save, share and switch setups" },
        { PG_VISUALS, "Visuals over the game", "Watermark, keys, mouse and more" },
        { PG_SETTINGS, "Settings", "Keys, sound and behaviour" },
        { PG_TUTORIAL, "Tutorial", "See the tour again" },
    };
    int n = 5;
    float pad = 8 * gU;
    float ih = 54 * gU;
    ImVec2 a(8 * gU, 80 * gU);
    ImVec2 b(sb - 8 * gU, a.y + pad * 2 + n * ih);
    dl->AddRectFilled(ImVec2(a.x - 1, a.y + 3 * gU), ImVec2(b.x + 1, b.y + 6 * gU), IM_COL32(0, 0, 0, 130), 14 * gU);
    rrect(dl, a, b, 13 * gU, IM_COL32(26, 27, 32, 253), T.cardLine);
    bool clickedAny = false;
    for (int i = 0; i < n; ++i) {
        ImVec2 ia(a.x + pad, a.y + pad + i * ih);
        ImVec2 is(b.x - a.x - pad * 2, ih - 4 * gU);
        bool clicked = hit(850000 + i, ia, is);
        bool hov = ImGui::IsItemHovered();
        if (hov) rrect(dl, ia, ia + is, 9 * gU, A(T.white, 14));
        txt(dl, FnMedium(), 14 * gU, ImVec2(ia.x + 12 * gU, ia.y + 8 * gU), hov ? T.text : T.text, items[i].title);
        txt(dl, FnSmall(), 12 * gU, ImVec2(ia.x + 12 * gU, ia.y + 27 * gU), T.dim, items[i].sub);
        if (clicked) {
            clickedAny = true;
            app.menuPopupOpen = false;
            app.search.clear();
            if (items[i].page == PG_TUTORIAL) { app.tutorialStep = 0; app.cfg.tutorial = 0; config_save(app); }
            else app.page = items[i].page;
        }
    }
    if (!clickedAny && app.menuPopupOpen && ImGui::IsMouseClicked(0)) {
        bool onLogo = inside(U->mouse, ImVec2(10 * gU, 16 * gU), ImVec2(sb - 22 * gU, 60 * gU));
        if (!onLogo && !inside(U->mouse, a, ImVec2(b.x - a.x, b.y - a.y))) app.menuPopupOpen = false;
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
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), IM_COL32(9, 10, 12, 196));
    ui_logo(dl, ImVec2(54 * gU, 46 * gU), 11 * gU, T.accent, 2.6f * gU);
    txt(dl, FnTitle(), 20 * gU, ImVec2(78 * gU, 32 * gU), T.text, "Infinity");
    txt(dl, FnSmall(), 12.5f * gU, ImVec2(W - 118 * gU, 40 * gU), T.faint, "Tutorial");
    if (w_button(810001, ImVec2(W - 96 * gU, 30 * gU), 70 * gU, 32 * gU, "Skip", 0)) { ui_tutorial_finish(app); return; }

    float lx = W * 0.095f, lw = W * 0.40f;
    float rx = W * 0.555f, rw = W * 0.345f;
    float ry = H * 0.205f, rh = H * 0.50f;

    static const char* eyebrows[6] = { "WELCOME", "STEP 1 OF 6", "STEP 2 OF 6", "STEP 3 OF 6", "STEP 4 OF 6", "STEP 5 OF 6" };
    static const char* titles[6] = {
        "Welcome to Infinity!", "Start and stop", "Your game keys", "Pick your macros", "Open the menu", "You are ready!"
    };
    static const char* bodies[6] = {
        "Let's set it up together. It is easy, and you only do it once.",
        "Pick a key you can press without looking. It turns every macro on and off.",
        "Copy the keys from Fortnite: Settings, Keyboard Controls.",
        "Switch on the ones you want. You can change this any time.",
        "Press this key any time to open or close Infinity. It stays out of your way while you play.",
        ""
    };
    static const char* bullets[6][3] = {
        { "You learn the two keys that control this app.", "You tell us which keys you use in Fortnite.", "We show you every macro. You pick the ones you want." },
        { nullptr, nullptr, nullptr }, { nullptr, nullptr, nullptr }, { nullptr, nullptr, nullptr }, { nullptr, nullptr, nullptr },
        { nullptr, nullptr, nullptr }
    };

    float ly = H * 0.225f;
    txt(dl, FnSmallMed(), 12 * gU, ImVec2(lx, ly), T.accent, eyebrows[step]);
    ly += 26 * gU;
    txt(dl, FnBig(), 34 * gU, ImVec2(lx, ly), T.text, titles[step]);
    ly += 52 * gU;
    if (step == 5) {
        txt_wrapped(dl, FnRegular(), 15.5f * gU, ImVec2(lx, ly), T.dim,
                    Sf("Everything is set. Press %s to start, and have fun.", key_name(app.binds[B_Toggle]).c_str()).c_str(), lw);
        ly += 44 * gU;
    } else {
        txt_wrapped(dl, FnRegular(), 15.5f * gU, ImVec2(lx, ly), T.dim, bodies[step], lw);
        ImVec2 bs = txt_size(FnRegular(), 15.5f * gU, bodies[step], lw);
        ly += bs.y + 22 * gU;
    }
    if (step == 0) {
        for (int i = 0; i < 3; ++i) {
            dl->AddCircleFilled(ImVec2(lx + 5 * gU, ly + 10 * gU), 3.2f * gU, T.accent, 12);
            txt(dl, FnRegular(), 14 * gU, ImVec2(lx + 20 * gU, ly), T.text, bullets[0][i]);
            ly += 32 * gU;
        }
    }
    if (step == 2) {
        txt_wrapped(dl, FnSmall(), 12.5f * gU, ImVec2(lx, ly + 6 * gU), T.faint,
                    "Don't know your keys? Open Fortnite, go to Settings, and look at your keyboard controls.", lw);
    }
    if (step == 5) {
        dl->AddCircleFilled(ImVec2(lx + 5 * gU, ly + 10 * gU), 3.2f * gU, T.accent, 12);
        txt(dl, FnRegular(), 14 * gU, ImVec2(lx + 20 * gU, ly), T.text, "Your keys are saved in this profile.");
        ly += 32 * gU;
        dl->AddCircleFilled(ImVec2(lx + 5 * gU, ly + 10 * gU), 3.2f * gU, T.accent, 12);
        txt(dl, FnRegular(), 14 * gU, ImVec2(lx + 20 * gU, ly), T.text, "Open the Aim tab and click Calibrate if you want dynamic sensitivity.");
    }

    ImVec2 ca(rx, ry), cb2(rx + rw, ry + rh);
    rrect(dl, ca, cb2, 20 * gU, IM_COL32(25, 26, 31, 244), T.cardLine);
    dl->AddLine(ImVec2(ca.x + 22 * gU, ca.y + 1), ImVec2(cb2.x - 22 * gU, ca.y + 1), A(T.white, 14), 1.0f);
    float cx = ca.x + 26 * gU, cw = rw - 52 * gU;
    float cy = ca.y + 28 * gU;

    if (step == 0) {
        ui_logo(dl, ImVec2(cx + cw * 0.5f, cy + 96 * gU), 42 * gU, T.accent, 8.0f * gU);
        ImVec2 ts = txt_size(FnBig(), 34 * gU, "Infinity", 0);
        txt(dl, FnBig(), 34 * gU, ImVec2(cx + (cw - ts.x) * 0.5f, cy + 158 * gU), T.text, "Infinity");
        ImVec2 ts2 = txt_size(FnRegular(), 13.5f * gU, "Version 1.1", 0);
        txt(dl, FnRegular(), 13.5f * gU, ImVec2(cx + (cw - ts2.x) * 0.5f, cy + 208 * gU), T.dim, "Version 1.1");
    } else if (step == 1) {
        txt(dl, FnMedium(), 13.5f * gU, ImVec2(cx, cy), T.text, "Start / stop key");
        txt(dl, FnSmall(), 12.5f * gU, ImVec2(cx, cy + 22 * gU), T.dim, "Turns every macro on and off.");
        w_keycap(811001, ImVec2(cx, cy + 62 * gU), cw, 64 * gU, B_Toggle);
        txt(dl, FnSmall(), 12 * gU, ImVec2(cx, cy + 140 * gU), T.faint, "Click the keycap, then press a key.");
        txt(dl, FnSmall(), 12 * gU, ImVec2(cx, cy + 162 * gU), T.faint, "F12 cancels. Start / stop cannot be left empty.");
    } else if (step == 2) {
        txt(dl, FnMedium(), 13.5f * gU, ImVec2(cx, cy), T.text, "Your game keys");
        txt(dl, FnSmall(), 12.5f * gU, ImVec2(cx, cy + 22 * gU), T.dim, "Click a keycap to change it.");
        const int binds[8] = { B_Edit, B_Select, B_Reset, B_Wall, B_Floor, B_Cone, B_Sprint, B_Crouch };
        for (int i = 0; i < 8; ++i) {
            int col = i % 2, row = i / 2;
            float x = cx + col * (cw * 0.5f + 4 * gU);
            float yy = cy + 58 * gU + row * 62 * gU;
            txt(dl, FnSmall(), 12 * gU, ImVec2(x, yy), T.dim, bind_desc(binds[i]));
            w_keycap(811100 + i, ImVec2(x, yy + 19 * gU), cw * 0.5f - 8 * gU, 34 * gU, binds[i]);
        }
    } else if (step == 3) {
        txt(dl, FnMedium(), 13.5f * gU, ImVec2(cx, cy), T.text, "Macros");
        txt(dl, FnSmall(), 12.5f * gU, ImVec2(cx, cy + 22 * gU), T.dim, "Switch on what you want to use.");
        const char* ids[8] = { "drag", "single", "instabuild", "prefire", "clicksprint", "mantle", "quickfire", "fastheal" };
        for (int i = 0; i < 8; ++i) {
            int fi = feature_index(app, ids[i]);
            if (fi < 0) continue;
            float yy = cy + 52 * gU + i * 39 * gU;
            txt(dl, FnRegular(), 13.5f * gU, ImVec2(cx + 2 * gU, yy + 4 * gU), T.text, app.feats[fi].title);
            w_toggle(811200 + i, ImVec2(cx + cw - 44 * gU, yy + 2 * gU), &app.feats[fi].on);
        }
        int onCount = 0;
        for (const auto& f : app.feats) if (f.on) ++onCount;
        txt(dl, FnSmall(), 12 * gU, ImVec2(cx, cb2.y - 36 * gU), onCount > 0 ? T.accent : T.faint,
            onCount > 0 ? Sf("You switched on %d %s. You can change this later.", onCount, onCount == 1 ? "macro" : "macros")
                        : std::string("You can switch macros on later on their pages."));
    } else if (step == 4) {
        txt(dl, FnMedium(), 13.5f * gU, ImVec2(cx, cy), T.text, "Open menu key");
        txt(dl, FnSmall(), 12.5f * gU, ImVec2(cx, cy + 22 * gU), T.dim, "Opens and closes this menu.");
        w_keycap(811301, ImVec2(cx, cy + 62 * gU), cw, 64 * gU, B_COUNT);
        txt(dl, FnSmall(), 12 * gU, ImVec2(cx, cy + 140 * gU), T.faint, Sf("F12 cancels. The default is Insert."));
        txt(dl, FnSmall(), 12 * gU, ImVec2(cx, cy + 162 * gU), T.faint, "F12 always stops every macro at once.");
    } else {
        std::string k = key_name(app.binds[B_Toggle]);
        txt(dl, FnMedium(), 13.5f * gU, ImVec2(cx, cy), T.text, "Ready to play");
        txt(dl, FnSmall(), 12.5f * gU, ImVec2(cx, cy + 22 * gU), T.dim, "A quick look at your two keys:");
        ImVec2 k1(cx, cy + 62 * gU);
        txt(dl, FnSmall(), 12 * gU, k1, T.dim, "Start and stop");
        rrect(dl, ImVec2(cx + cw - 116 * gU, k1.y - 8 * gU), ImVec2(cx + cw, k1.y + 26 * gU), 9 * gU, A(T.white, 12), T.cardLine);
        { ImVec2 ts = txt_size(FnMedium(), 13 * gU, k, 0); txt(dl, FnMedium(), 13 * gU, ImVec2(cx + cw - 58 * gU - ts.x * 0.5f, k1.y), T.text, k); }
        ImVec2 k2(cx, cy + 124 * gU);
        txt(dl, FnSmall(), 12 * gU, k2, T.dim, "Open the menu");
        std::string mk = key_name(app.menuKey);
        rrect(dl, ImVec2(cx + cw - 116 * gU, k2.y - 8 * gU), ImVec2(cx + cw, k2.y + 26 * gU), 9 * gU, A(T.white, 12), T.cardLine);
        { ImVec2 ts = txt_size(FnMedium(), 13 * gU, mk, 0); txt(dl, FnMedium(), 13 * gU, ImVec2(cx + cw - 58 * gU - ts.x * 0.5f, k2.y), T.text, mk); }
        txt_wrapped(dl, FnSmall(), 12 * gU, ImVec2(cx, cy + 186 * gU), T.faint, Sf("You can change every key later on the Keys page."), cw);
    }

    float dotsW = 6 * 22 * gU;
    for (int i = 0; i < 6; ++i) {
        ImVec2 c(W * 0.5f - dotsW * 0.5f + i * 22 * gU + 8 * gU, H - 58 * gU);
        if (i == step) rrect(dl, ImVec2(c.x - 4 * gU, c.y - 4 * gU), ImVec2(c.x + 12 * gU, c.y + 4 * gU), 4 * gU, T.accent);
        else dl->AddCircleFilled(c, 3.6f * gU, A(T.white, 50), 12);
    }

    float by = H - 82 * gU;
    if (step > 0) {
        if (w_button(810010, ImVec2(W - 340 * gU, by), 96 * gU, 42 * gU, "Back", 0)) {
            app.tutorialStep = step - 1;
            app.cfg.tutorial = app.tutorialStep;
            config_save(app);
            return;
        }
    }
    std::string nextLabel = step == 0 ? "Let's go" : (step == 5 ? "Finish" : "Next");
    if (w_button(810011, ImVec2(W - 232 * gU, by), 150 * gU, 42 * gU, nextLabel, 2)) {
        if (step == 5) { ui_tutorial_finish(app); return; }
        app.tutorialStep = step + 1;
        app.cfg.tutorial = app.tutorialStep;
        config_save(app);
    }
}
