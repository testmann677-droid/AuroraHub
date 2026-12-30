// UI pages core: feature cards, sidebar, top bar, Aim page, Keys page, search, content and frame.
#include "ui_internal.h"
#include "imgui_stdlib.h"
#include <cstdio>
#include <cstdarg>
#include <cmath>
#include <algorithm>

static const char* kPageTitle[PG_COUNT] = {
    "Editing", "Building", "Movement", "Utility", "Aim", "Keys",
    "Settings", "Colours", "Profiles", "Visuals over the game", "Tutorial"
};
static const char* kPageSub[PG_COUNT] = {
    "Edits that finish in one sweep.",
    "Pieces that place themselves.",
    "Sprint, jump and crouch.",
    "Weapons, heals, pickups and your own combos.",
    "Dynamic sensitivity and calibration.",
    "Your game keys, macro keys and the menu key.",
    "How Infinity behaves.",
    "Accent, background and interface.",
    "Save, share and switch setups.",
    "What shows while the menu is closed.",
    ""
};

float ctrl_width(SKind kind, float& ctrlH);

// ---------------------------------------------------------------- feature cards
float feature_card(App& app, ImDrawList* dl, ImVec2 o, float width, float y, int fi, float clipTop, float clipBottom) {
    FeatureDef& f = app.feats[fi];
    float pad = 18 * gU;
    float headH = 48 * gU;

    float bodyH = 0;
    if (f.on) {
        std::string last;
        for (const auto& sd : f.settings) {
            if (!sd.group.empty() && sd.group != last) {
                float gh = 0;
                group_header(dl, o, width, 0, sd.group, sd.groupDesc, gh);
                bodyH += gh + 4 * gU;
                last = sd.group;
            }
            float ch = 0;
            float cw = ctrl_width(sd.kind, ch);
            RowGeom g = row_layout(dl, o, width, 0, sd.label, sd.desc, cw, ch);
            bodyH += g.rowH;
        }
        bodyH += 8 * gU;
    }
    float cardH = pad + headH + ((f.on && bodyH > 0) ? 1 + bodyH + 6 * gU : 0) + 4 * gU;
    if (y + cardH < clipTop - 24 * gU || y > clipBottom + 24 * gU) return y + cardH + 14 * gU;

    ImVec2 a(o.x, y), b(o.x + width, y + cardH);
    bool hov = inside(U->mouse, a, ImVec2(width, cardH));
    rrect(dl, a, b, 14 * gU, T.card, hov ? Mix(T.cardLine, T.accent, 0.22f) : T.cardLine);
    dl->AddLine(ImVec2(a.x + 18 * gU, y + 1.0f), ImVec2(b.x - 18 * gU, y + 1.0f), A(T.white, 13), 1.0f);

    float right = b.x - pad;
    txt(dl, FnSerif(), 17 * gU, ImVec2(a.x + pad, y + pad - 5 * gU), T.text, f.title);
    txt(dl, FnRegular(), 12.5f * gU, ImVec2(a.x + pad, y + pad + 21 * gU), T.dim, f.shortDesc);
    if (f.trigger >= 0 && !f.noTrigger) {
        w_keycap(fi * 1000 + 8, ImVec2(right - 44 * gU - 10 * gU - 94 * gU, y + pad + 1 * gU), 94 * gU, 30 * gU, f.trigger);
    }
    w_toggle(fi * 1000 + 7, ImVec2(right - 44 * gU, y + pad + 4 * gU), &f.on);

    float yy = y + pad + headH;
    if (f.on) {
        dl->AddLine(ImVec2(a.x + pad, yy - 2 * gU), ImVec2(b.x - pad, yy - 2 * gU), T.line, 1.0f);
        yy += 6 * gU;
        std::string last;
        for (int si = 0; si < (int)f.settings.size(); ++si) {
            const SettingDef& sd = f.settings[si];
            if (!sd.group.empty() && sd.group != last) {
                float gh = 0;
                group_header(dl, o, width, yy, sd.group, sd.groupDesc, gh);
                yy += gh + 4 * gU;
                last = sd.group;
            }
            float ch = 0;
            float cw = ctrl_width(sd.kind, ch);
            RowGeom g = row_layout(dl, o, width, yy, sd.label, sd.desc, cw, ch);
            if (yy + g.rowH >= clipTop - 8 * gU && yy <= clipBottom + 8 * gU) {
                row_text(dl, g, o, sd.label, sd.desc, yy);
                int id = fi * 1000 + 20 + si;
                switch (sd.kind) {
                case SKind::Toggle: {
                    float& vv = f.sv[sd.key];
                    bool bv = vv > 0.5f;
                    if (w_toggle(id, g.ctrlPos, &bv)) { vv = bv ? 1.0f : 0.0f; app_save_profile(app); }
                } break;
                case SKind::Slider: {
                    float& vv = f.sv[sd.key];
                    if (w_slider(id, g.ctrlPos, cw, &vv, sd.mn, sd.mx, sd.step, sd.unit, sd.stepless)) app_save_profile(app);
                } break;
                case SKind::Drop: {
                    float& vv = f.sv[sd.key];
                    int iv = (int)vv;
                    w_dropdown(id, g.ctrlPos, cw, ch, sd.opts, &iv);
                    vv = (float)iv;
                } break;
                case SKind::Key:
                    w_keycap(id, g.ctrlPos, cw, ch, sd.bind);
                    break;
                case SKind::Colour: {
                    float& vv = f.sv[sd.key];
                    if (w_colour(id, g.ctrlPos, cw, &vv)) app_save_profile(app);
                } break;
                case SKind::Button: {
                    bool rec = app.recordingCombo && f.id == "combo" && sd.key == "record";
                    bool meas = f.id == "dynamic" && sd.key == "measure";
                    std::string label = rec ? std::string("Stop recording") : ((meas && app.calibrating) ? std::string("Stop") : sd.btnText);
                    if (w_button(id, g.ctrlPos, cw, ch, label, (rec || (meas && app.calibrating)) ? 2 : 1)) {
                        if (f.id == "combo" && sd.key == "record") {
                            if (!app.recordingCombo) {
                                app.recordingCombo = true;
                                std::lock_guard<std::mutex> lk(app.eng.mu);
                                app.eng.recording = true;
                                app.eng.rec.clear();
                                app.eng.recStart = engine_now_ms();
                            } else {
                                engine_record_stop(app);
                            }
                        } else if (meas) {
                            app.calibrating = !app.calibrating;
                            app.calibratePhase = 0;
                        }
                    }
                } break;
                }
            }
            yy += g.rowH;
        }
    }
    return y + cardH + 14 * gU;
}

// ---------------------------------------------------------------- sidebar
struct NavItem { int page; const char* label; int icon; };

static float sidebar_width() { return 236 * gU; }

static void draw_sidebar(App& app, ImDrawList* dl, float W, float H) {
    (void)W;
    float sb = sidebar_width();
    int page = app.pageOverride >= 0 ? app.pageOverride : app.page;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(sb, H), IM_COL32(11, 12, 14, 216));
    dl->AddLine(ImVec2(sb - 0.5f, 0), ImVec2(sb - 0.5f, H), A(T.cardLine, 160), 1.0f);

    // logo block (click opens the Infinity menu)
    bool logoHit = hit(1001, ImVec2(10 * gU, 16 * gU), ImVec2(sb - 22 * gU, 60 * gU));
    bool logoHov = ImGui::IsItemHovered();
    if (logoHit) app.menuPopupOpen = !app.menuPopupOpen;
    if (logoHov) rrect(dl, ImVec2(10 * gU, 16 * gU), ImVec2(sb - 12 * gU, 74 * gU), 12 * gU, A(T.white, 10));
    ui_logo(dl, ImVec2(42 * gU, 46 * gU), 11 * gU, T.accent, 2.6f * gU);
    txt(dl, FnTitle(), 21 * gU, ImVec2(66 * gU, 30 * gU), T.text, "Infinity");
    txt(dl, FnSmall(), 11.5f * gU, ImVec2(67 * gU, 56 * gU), T.faint, "1.1");
    {
        ImVec2 cc(sb - 26 * gU, 46 * gU);
        dl->AddLine(ImVec2(cc.x - 4 * gU, cc.y - 2 * gU), ImVec2(cc.x, cc.y + 2.5f * gU), T.dim, 1.6f);
        dl->AddLine(ImVec2(cc.x, cc.y + 2.5f * gU), ImVec2(cc.x + 4 * gU, cc.y - 2 * gU), T.dim, 1.6f);
    }

    const NavItem items[] = {
        { PG_EDIT, "Editing", 0 }, { PG_BUILD, "Building", 1 }, { PG_MOVE, "Movement", 2 },
        { PG_UTIL, "Utility", 3 }, { PG_AIM, "Aim", 4 }, { PG_KEYS, "Keys", 5 },
    };
    float y = 94 * gU;
    for (const auto& it : items) {
        bool active = page == it.page;
        bool clicked = hit(1100 + it.page, ImVec2(14 * gU, y), ImVec2(sb - 28 * gU, 42 * gU));
        bool hov = ImGui::IsItemHovered();
        if (clicked) { app.page = it.page; app.menuPopupOpen = false; app.search.clear(); }
        if (active) {
            rrect(dl, ImVec2(14 * gU, y), ImVec2(sb - 14 * gU, y + 42 * gU), 11 * gU, A(T.accent, 30));
            dl->AddRectFilled(ImVec2(14 * gU, y + 12 * gU), ImVec2(17 * gU, y + 30 * gU), T.accent, 1.5f * gU);
        } else if (hov) {
            rrect(dl, ImVec2(14 * gU, y), ImVec2(sb - 14 * gU, y + 42 * gU), 11 * gU, A(T.white, 12));
        }
        ui_icon(dl, it.icon, ImVec2(38 * gU, y + 21 * gU), active ? T.accent : (hov ? T.text : T.dim));
        txt(dl, active ? FnMedium() : FnRegular(), 15 * gU, ImVec2(58 * gU, y + 10.5f * gU), active ? T.text : (hov ? T.text : T.dim), it.label);
        y += 46 * gU;
    }

    txt(dl, FnSmallMed(), 11.5f * gU, ImVec2(32 * gU, y + 16 * gU), T.faint, "MORE");
    y += 38 * gU;
    const NavItem more[] = {
        { PG_COLOURS, "Colours", 6 }, { PG_PROFILES, "Profiles", 7 }, { PG_VISUALS, "Visuals", 8 }, { PG_SETTINGS, "Settings", 9 },
    };
    for (const auto& it : more) {
        bool active = page == it.page;
        bool clicked = hit(1150 + it.page, ImVec2(14 * gU, y), ImVec2(sb - 28 * gU, 38 * gU));
        bool hov = ImGui::IsItemHovered();
        if (clicked) { app.page = it.page; app.menuPopupOpen = false; app.search.clear(); }
        if (active) {
            rrect(dl, ImVec2(14 * gU, y), ImVec2(sb - 14 * gU, y + 38 * gU), 10 * gU, A(T.accent, 30));
            dl->AddRectFilled(ImVec2(14 * gU, y + 10 * gU), ImVec2(17 * gU, y + 28 * gU), T.accent, 1.5f * gU);
        } else if (hov) {
            rrect(dl, ImVec2(14 * gU, y), ImVec2(sb - 14 * gU, y + 38 * gU), 10 * gU, A(T.white, 12));
        }
        ui_icon(dl, it.icon, ImVec2(38 * gU, y + 19 * gU), active ? T.accent : (hov ? T.text : T.dim));
        txt(dl, active ? FnMedium() : FnRegular(), 14 * gU, ImVec2(58 * gU, y + 9.5f * gU), active ? T.text : (hov ? T.text : T.dim), it.label);
        y += 42 * gU;
    }

    if (H > 640 * gU) {
        std::string hint = Sf("%s opens and closes this menu.", key_name(app.menuKey).c_str());
        txt(dl, FnSmall(), 11.5f * gU, ImVec2(30 * gU, H - 34 * gU), T.faint, hint);
    }
}

// ---------------------------------------------------------------- top bar
static void draw_topbar(App& app, ImDrawList* dl, float W, float H) {
    (void)H;
    int page = app.pageOverride >= 0 ? app.pageOverride : app.page;
    float sb = sidebar_width();
    float x0 = sb + 30 * gU;
    float y = 22 * gU;
    txt(dl, FnTitle(), 24 * gU, ImVec2(x0, y), T.text, kPageTitle[page]);
    txt(dl, FnRegular(), 13 * gU, ImVec2(x0, y + 36 * gU), T.dim, kPageSub[page]);

    float right = W - 18 * gU;
    ImVec2 cClose(right - 30 * gU, 22 * gU), cMin(right - 68 * gU, 22 * gU);
    auto winBtn = [&](int id, ImVec2 p, bool close) {
        bool c = hit(id, p, ImVec2(30 * gU, 30 * gU));
        bool hov = ImGui::IsItemHovered();
        if (hov) rrect(dl, p, p + ImVec2(30 * gU, 30 * gU), 9 * gU, close ? A(T.second, 55) : A(T.white, 18));
        ImVec2 cc(p.x + 15 * gU, p.y + 15 * gU);
        ImU32 col = hov ? T.text : T.dim;
        if (close) {
            dl->AddLine(ImVec2(cc.x - 4.5f * gU, cc.y - 4.5f * gU), ImVec2(cc.x + 4.5f * gU, cc.y + 4.5f * gU), col, 1.6f * gU);
            dl->AddLine(ImVec2(cc.x + 4.5f * gU, cc.y - 4.5f * gU), ImVec2(cc.x - 4.5f * gU, cc.y + 4.5f * gU), col, 1.6f * gU);
        } else {
            dl->AddLine(ImVec2(cc.x - 5 * gU, cc.y + 0.5f), ImVec2(cc.x + 5 * gU, cc.y + 0.5f), col, 1.6f * gU);
        }
        return c;
    };
    if (winBtn(900001, cClose, true)) { if (app.hwnd) PostMessageW(app.hwnd, WM_CLOSE, 0, 0); }
    if (winBtn(900002, cMin, false)) { if (app.hwnd) ShowWindow(app.hwnd, SW_MINIMIZE); }

    int onCount = 0;
    for (const auto& f : app.feats) if (f.on) ++onCount;
    std::string st = app.eng.running ? (onCount > 0 ? Sf("Running, %d on", onCount) : std::string("Running, nothing on"))
                                     : Sf("Paused, %s to start", key_name(app.binds[B_Toggle]).c_str());
    float stW = txt_w(FnMedium(), 12.5f * gU, st) + 48 * gU;
    ImVec2 pPill(right - 86 * gU - stW, 22 * gU);
    bool pill = hit(900003, pPill, ImVec2(stW, 30 * gU));
    bool phov = ImGui::IsItemHovered();
    if (pill) engine_toggle_running(app);
    rrect(dl, pPill, pPill + ImVec2(stW, 30 * gU), 15 * gU, A(T.white, phov ? 17 : 10),
          app.eng.running ? Mix(T.cardLine, T.accent, 0.5f) : T.cardLine);
    ImVec2 dot(pPill.x + 17 * gU, pPill.y + 15 * gU);
    if (app.eng.running) {
        dl->AddCircleFilled(dot, 4.0f * gU, T.accent, 16);
        dl->AddCircle(dot, 7.5f * gU, A(T.accent, 80), 20, 1.2f * gU);
    } else {
        dl->AddCircle(dot, 3.6f * gU, T.faint, 16, 1.5f * gU);
    }
    txt(dl, FnMedium(), 12.5f * gU, ImVec2(pPill.x + 29 * gU, pPill.y + 6.5f * gU), app.eng.running ? T.text : T.dim, st);

    float searchW = 210 * gU;
    ImVec2 sPos(pPill.x - 12 * gU - searchW, 22 * gU);
    bool enter = false;
    w_input(app, "##search", ImVec2(sPos.x, sPos.y), searchW, "Search", &app.search, &enter);

    if (app.hwnd && !app.headless && ImGui::IsMouseClicked(0) && U->mouse.x > sb && U->mouse.y >= 6 * gU && U->mouse.y < 80 * gU) {
        bool overCtl = inside(U->mouse, sPos, ImVec2(searchW, 34 * gU)) || inside(U->mouse, pPill, ImVec2(stW, 30 * gU)) ||
                       inside(U->mouse, cClose, ImVec2(30 * gU, 30 * gU)) || inside(U->mouse, cMin, ImVec2(30 * gU, 30 * gU));
        if (!overCtl) { ReleaseCapture(); SendMessageW(app.hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0); }
    }
}

// ---------------------------------------------------------------- feature pages
static float page_features(App& app, ImDrawList* dl, ImVec2 o, float width, float y, int tab, float clipTop, float clipBottom) {
    for (int i = 0; i < (int)app.feats.size(); ++i) {
        if (app.feats[i].tab != tab) continue;
        if (app.feats[i].id == "dynamic") continue;
        y = feature_card(app, dl, ImVec2(o.x, y), width, y, i, clipTop, clipBottom);
    }
    return y;
}

static float info_card(App& app, ImDrawList* dl, ImVec2 o, float width, float y, const std::string& title, const std::string& tag,
                       const std::vector<std::pair<std::string, std::string>>& lines, float clipTop, float clipBottom) {
    (void)app;
    float pad = 18 * gU;
    float h = pad + 24 * gU + 8 * gU;
    std::vector<RowGeom> rows;
    for (const auto& ln : lines) {
        RowGeom g = row_layout(dl, o, width, 0, ln.first, ln.second, 0, 0);
        g.rowH -= 6 * gU;
        rows.push_back(g);
        h += g.rowH;
    }
    h += 12 * gU;
    if (y + h >= clipTop - 8 * gU && y <= clipBottom + 8 * gU) {
        panel_card(dl, o, width, y, h, clipTop, clipBottom);
        txt(dl, FnSerif(), 16 * gU, ImVec2(o.x + pad, y + pad - 2 * gU), T.text, title);
        if (!tag.empty()) {
            float tw = txt_w(FnSmallMed(), 11.5f * gU, tag) + 18 * gU;
            ImVec2 tp(o.x + width - pad - tw, y + pad - 2 * gU);
            rrect(dl, tp, tp + ImVec2(tw, 22 * gU), 11 * gU, A(T.accent, 36));
            txt(dl, FnSmallMed(), 11.5f * gU, ImVec2(tp.x + 9 * gU, tp.y + 4 * gU), T.accent, tag);
        }
        float yy = y + pad + 30 * gU;
        for (size_t i = 0; i < lines.size(); ++i) {
            RowGeom g = rows[i];
            g.labelPos = ImVec2(o.x + pad, yy + 4 * gU);
            g.ctrlPos = ImVec2(o.x + width - pad, yy);
            row_text(dl, g, o, lines[i].first, lines[i].second, yy);
            yy += g.rowH;
        }
    }
    return y + h + 14 * gU;
}

static float page_aim(App& app, ImDrawList* dl, ImVec2 o, float width, float y, float clipTop, float clipBottom) {
    int fi = feature_index(app, "dynamic");
    if (fi < 0) return y;
    const FeatureDef& f = app.feats[fi];
    if (app.calibrating) {
        float pad = 18 * gU;
        float h = 128 * gU;
        if (y + h >= clipTop - 8 * gU && y <= clipBottom + 8 * gU) {
            panel_card(dl, o, width, y, h, clipTop, clipBottom);
            txt(dl, FnSerif(), 16 * gU, ImVec2(o.x + pad, y + pad - 2 * gU), T.accent, "Calibrating");
            std::string s = Sf("Aim at a mark first. Your mouse is set to %d DPI. %s cancels.", (int)f.val("dpi"), key_name(app.binds[B_TurnKey]).c_str());
            txt_wrapped(dl, FnRegular(), 13.5f * gU, ImVec2(o.x + pad, y + pad + 26 * gU), T.text, s, width - pad * 2);
            txt(dl, FnSmall(), 12.5f * gU, ImVec2(o.x + pad, y + pad + 74 * gU), T.dim, "Hold the finder key, turn once in Fortnite, then let go. It takes about two minutes.");
        }
        y += h + 14 * gU;
    }
    y = feature_card(app, dl, ImVec2(o.x, y), width, y, fi, clipTop, clipBottom);
    std::vector<std::pair<std::string, std::string>> lines = {
        { "1  Find your DPI", "Look at the DPI setting in your mouse software and set it here." },
        { "2  Measure a full turn", Sf("Hold %s, turn your character once in Fortnite, then let go.", key_name(app.binds[B_TurnKey]).c_str()) },
        { "3  Play", Sf("Hold %s to use the measured sensitivity.", key_name(app.binds[B_AimKey]).c_str()) },
    };
    y = info_card(app, dl, o, width, y, "How calibration works", "Aim",
                  { { "Dynamic sensitivity", "After this tutorial, open the Aim tab and click Calibrate. It takes about two minutes." }, lines[0], lines[1], lines[2] },
                  clipTop, clipBottom);
    return y;
}

// ---------------------------------------------------------------- keys page
static float keys_card(App& app, ImDrawList* dl, ImVec2 o, float width, float y, const std::string& title, const std::string& sub,
                       const std::vector<int>& binds, bool twoCols, float clipTop, float clipBottom) {
    float pad = 18 * gU;
    int cols = (twoCols && width > 760 * gU) ? 2 : 1;
    int rows = ((int)binds.size() + cols - 1) / cols;
    float cellH = 46 * gU;
    float h = pad + 42 * gU + rows * cellH + 6 * gU;
    if (y + h >= clipTop - 8 * gU && y <= clipBottom + 8 * gU) {
        panel_card(dl, o, width, y, h, clipTop, clipBottom);
        txt(dl, FnSerif(), 16 * gU, ImVec2(o.x + pad, y + pad - 2 * gU), T.text, title);
        txt(dl, FnSmall(), 12.5f * gU, ImVec2(o.x + pad, y + pad + 21 * gU), T.dim, sub);
        float cellW = (width - pad * 2 - (cols - 1) * 20 * gU) / cols;
        float ky = y + pad + 46 * gU;
        for (int i = 0; i < (int)binds.size(); ++i) {
            int b = binds[i];
            int cx = i % cols, cy = i / cols;
            float x = o.x + pad + cx * (cellW + 20 * gU);
            float yy = ky + cy * cellH;
            if (yy + cellH >= clipTop - 4 * gU && yy <= clipBottom + 4 * gU) {
                const char* label = b == B_COUNT ? "Open menu" : bind_row_label(b);
                txt(dl, FnMedium(), 13.5f * gU, ImVec2(x, yy + 3 * gU), T.text, label);
                std::string sub2 = b == B_COUNT ? "Opens and closes Infinity." : (b == B_Toggle ? "Turns every macro on and off. Cannot be left empty." : "");
                if (!sub2.empty()) txt(dl, FnSmall(), 11.5f * gU, ImVec2(x, yy + 22 * gU), T.faint, sub2);
                float kw = 118 * gU, kh = 30 * gU;
                w_keycap(700000 + b, ImVec2(x + cellW - kw, yy + 2 * gU), kw, kh, b);
            }
        }
    }
    return y + h + 14 * gU;
}

static float page_keys(App& app, ImDrawList* dl, ImVec2 o, float width, float y, float clipTop, float clipBottom) {
    std::string conflict;
    for (int i = 0; i < B_COUNT && conflict.empty(); ++i) {
        if (!is_macro_key(i) || app.binds[i] == 0) continue;
        for (int j = 0; j < B_COUNT; ++j) {
            if (j != i && app.binds[j] == app.binds[i]) {
                conflict = Sf("%s is used by both %s and %s.", key_name(app.binds[i]).c_str(), bind_row_label(i), bind_row_label(j));
                break;
            }
        }
    }
    if (!conflict.empty()) {
        float h = 46 * gU;
        if (y + h >= clipTop - 8 * gU && y <= clipBottom + 8 * gU) {
            rrect(dl, ImVec2(o.x, y), ImVec2(o.x + width, y + h), 12 * gU, A(T.second, 26), A(T.second, 110));
            ImVec2 cc(o.x + 22 * gU, y + h * 0.5f);
            dl->AddCircle(cc, 6.5f * gU, Mix(T.second, T.white, 0.3f), 20, 1.6f * gU);
            dl->AddLine(ImVec2(cc.x, cc.y - 3.5f * gU), ImVec2(cc.x, cc.y + 1.0f * gU), Mix(T.second, T.white, 0.3f), 1.6f * gU);
            dl->AddCircleFilled(ImVec2(cc.x, cc.y + 3.4f * gU), 1.0f * gU, Mix(T.second, T.white, 0.3f), 8);
            txt(dl, FnRegular(), 13 * gU, ImVec2(o.x + 40 * gU, y + 13 * gU), Mix(T.second, T.white, 0.45f), conflict);
        }
        y += h + 14 * gU;
    }
    y = keys_card(app, dl, o, width, y, "Your keys",
                  "The keys your game uses. Copy them from Fortnite: Settings, Keyboard Controls.",
                  { B_Edit, B_Select, B_Reset, B_Pickaxe, B_Wall, B_Stairs, B_Floor, B_Cone, B_Place, B_Sprint, B_Fire, B_Shotgun, B_HealSlot, B_Jump, B_Crouch, B_Interact },
                  true, clipTop, clipBottom);
    y = keys_card(app, dl, o, width, y, "Macro keys",
                  "One key for each macro. A macro key cannot be shared with another key.",
                  { B_Toggle, B_SingleKey, B_DoubleKey, B_SimpleKey, B_QuickResetKey, B_PrefireKey, B_RetakeKey, B_MantleKey, B_QuickFireKey, B_HealKey, B_PickupKey, B_ComboKey },
                  true, clipTop, clipBottom);
    y = keys_card(app, dl, o, width, y, "Aim and look",
                  "Keys for looking around and for the Aim tab.",
                  { B_LookKey, B_AimKey, B_TurnKey, B_COUNT }, false, clipTop, clipBottom);
    if (y + 30 * gU >= clipTop && y <= clipBottom) {
        txt(dl, FnSmall(), 12.5f * gU, ImVec2(o.x + 4 * gU, y + 2 * gU), T.faint, "Click a keycap, then press the key you want. F12 cancels.");
    }
    y += 30 * gU;
    return y;
}

// ---------------------------------------------------------------- search
static bool contains_ci(const std::string& hay, const std::string& needle) {
    if (needle.empty()) return true;
    std::string h = hay, n = needle;
    for (auto& c : h) c = (char)tolower((unsigned char)c);
    for (auto& c : n) c = (char)tolower((unsigned char)c);
    return h.find(n) != std::string::npos;
}

static float page_search(App& app, ImDrawList* dl, ImVec2 o, float width, float clipTop, float clipBottom) {
    float y = o.y;
    int count = 0;
    std::string q = app.search;
    int matches = 0;
    for (const auto& f : app.feats) if (contains_ci(f.title, q) || contains_ci(f.shortDesc, q) || contains_ci(f.longDesc, q)) ++matches;
    txt(dl, FnSmallMed(), 12 * gU, ImVec2(o.x + 4 * gU, y + 2 * gU), T.faint, Sf("%d %s for \"%s\"", matches, matches == 1 ? "macro" : "macros", q.c_str()));
    y += 26 * gU;
    for (int i = 0; i < (int)app.feats.size(); ++i) {
        const auto& f = app.feats[i];
        if (!(contains_ci(f.title, q) || contains_ci(f.shortDesc, q) || contains_ci(f.longDesc, q))) continue;
        y = feature_card(app, dl, ImVec2(o.x, y), width, y, i, clipTop, clipBottom);
        ++count;
    }
    if (count == 0) {
        float h = 96 * gU;
        if (y + h >= clipTop && y <= clipBottom) {
            panel_card(dl, o, width, y, h, clipTop, clipBottom);
            txt(dl, FnSerif(), 16 * gU, ImVec2(o.x + 18 * gU, y + 20 * gU), T.text, Sf("Nothing matches \"%s\"", q.c_str()));
            txt(dl, FnRegular(), 13 * gU, ImVec2(o.x + 18 * gU, y + 48 * gU), T.dim, "Try a macro name, or clear the search to see the page again.");
        }
        y += h + 14 * gU;
    }
    return y;
}

// ---------------------------------------------------------------- content
static void draw_content(App& app, ImDrawList* dl, float W, float H) {
    int page = app.pageOverride >= 0 ? app.pageOverride : app.page;
    float sb = sidebar_width();
    float x0 = sb + 30 * gU, x1 = W - 30 * gU - 12 * gU;
    float top = 96 * gU, bottom = H - 20 * gU;
    float width = x1 - x0;
    float viewH = bottom - top;
    float& scroll = app.scroll[page];
    ImGuiIO& io = ImGui::GetIO();

    if (app.openDropdown < 0 && U->mouse.x > sb && U->mouse.y > top && U->mouse.y < H && io.MouseWheel != 0.0f) scroll -= io.MouseWheel * 90 * gU;
    if (scroll < 0) scroll = 0;

    dl->PushClipRect(ImVec2(x0, top), ImVec2(x1, bottom), true);
    float startY = top + 4 * gU - scroll;
    float endY = startY;
    ImVec2 o(x0, startY);
    if (!app.search.empty()) {
        endY = page_search(app, dl, o, width, top, bottom);
    } else {
        switch (page) {
        case PG_EDIT: case PG_BUILD: case PG_MOVE: case PG_UTIL:
            endY = page_features(app, dl, o, width, startY, page, top, bottom); break;
        case PG_AIM: endY = page_aim(app, dl, o, width, startY, top, bottom); break;
        case PG_KEYS: endY = page_keys(app, dl, o, width, startY, top, bottom); break;
        case PG_SETTINGS: endY = page_settings(app, dl, o, width, startY, top, bottom); break;
        case PG_COLOURS: endY = page_colours(app, dl, o, width, startY, top, bottom); break;
        case PG_PROFILES: endY = page_profiles(app, dl, o, width, startY, top, bottom); break;
        case PG_VISUALS: endY = page_visuals(app, dl, o, width, startY, top, bottom); break;
        default: break;
        }
    }
    dl->PopClipRect();

    float contentH = endY - startY;
    app.contentH[page] = contentH;
    float maxScroll = std::max(0.0f, contentH - viewH + 8 * gU);
    if (scroll > maxScroll) scroll = maxScroll;

    if (contentH > viewH + 6 * gU) {
        float bh = std::max(34 * gU, viewH * (viewH / contentH));
        float t = scroll / std::max(1.0f, contentH - viewH);
        float by = top + (viewH - bh) * std::min(1.0f, std::max(0.0f, t));
        float bx = x1 + 4 * gU;
        rrect(dl, ImVec2(bx, top + 4 * gU), ImVec2(bx + 4 * gU, bottom - 4 * gU), 2 * gU, A(T.white, 16));
        rrect(dl, ImVec2(bx, by), ImVec2(bx + 4 * gU, by + bh), 2 * gU, A(T.accent, 160));
    }
}

// ---------------------------------------------------------------- frame
void ui_draw(App& app) {
    ImGuiIO& io = ImGui::GetIO();
    float W = io.DisplaySize.x, H = io.DisplaySize.y;
    ui_theme_update(app);
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(W, H));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##infinity", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                 ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    UiFrame f;
    f.app = &app; f.dl = dl; f.size = ImVec2(W, H);
    f.dt = io.DeltaTime > 0 ? io.DeltaTime : 0.016f;
    f.mouse = io.MousePos;
    U = &f;

    if (app.capturing >= 0) {
        if (app.captureCode != -2) ui_finish_capture(app, app.captureCode);
        io.MouseDown[0] = false;
        io.MouseDown[1] = false;
    }

    if (app.tutorialStep >= 0) {
        draw_tutorial(app, dl, W, H);
        draw_dropdown_popup(f);
    } else {
        draw_sidebar(app, dl, W, H);
        draw_topbar(app, dl, W, H);
        draw_content(app, dl, W, H);
        if (app.menuPopupOpen) draw_infinity_popup(app, dl, W, H);
        draw_dropdown_popup(f);
    }
    if (app.capturing >= 0) draw_capture_overlay(app, dl, W, H);

    if (!app.toast.empty() && app.now < app.toastUntil) {
        float a = 1.0f;
        float left = (float)(app.toastUntil - app.now);
        if (left < 350.0f) a = std::max(0.0f, left / 350.0f);
        float tw = txt_w(FnMedium(), 13 * gU, app.toast) + 40 * gU;
        ImVec2 p((W - tw) * 0.5f, H - 62 * gU);
        rrect(dl, p, p + ImVec2(tw, 38 * gU), 19 * gU, IM_COL32(30, 31, 37, (int)(248 * a)), A(T.cardLine, (int)(255 * a)));
        txt(dl, FnMedium(), 13 * gU, ImVec2(p.x + 20 * gU, p.y + 9.5f * gU), A(T.text, (int)(255 * a)), app.toast);
    }

    U = nullptr;
    ImGui::End();
}
