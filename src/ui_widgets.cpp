// UI primitives and custom widgets: theme colours, drawing helpers, controls, rows, key capture overlay.
#include "ui_internal.h"
#include "imgui_stdlib.h"
#include <cstdio>
#include <cstdarg>
#include <cmath>
#include <algorithm>

UiTheme T;
float gU = 1.0f;
UiFrame* U = nullptr;
Fonts g_fonts;

ImU32 Mix(ImU32 a, ImU32 b, float t) {
    t = std::max(0.0f, std::min(1.0f, t));
    float ar = (a & 255) / 255.f, ag = ((a >> 8) & 255) / 255.f, ab = ((a >> 16) & 255) / 255.f, aa = ((a >> 24) & 255) / 255.f;
    float br = (b & 255) / 255.f, bg = ((b >> 8) & 255) / 255.f, bb = ((b >> 16) & 255) / 255.f, ba = ((b >> 24) & 255) / 255.f;
    return IM_COL32((int)((ar + (br - ar) * t) * 255 + 0.5f), (int)((ag + (bg - ag) * t) * 255 + 0.5f),
                    (int)((ab + (bb - ab) * t) * 255 + 0.5f), (int)((aa + (ba - aa) * t) * 255 + 0.5f));
}

std::string Sf(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return std::string(buf);
}

static ImFont* fn(void* p) { return (ImFont*)p; }
ImFont* FnRegular() { return fn(g_fonts.regular); }
ImFont* FnMedium() { return fn(g_fonts.medium); }
ImFont* FnSmall() { return fn(g_fonts.small); }
ImFont* FnSmallMed() { return fn(g_fonts.smallMed); }
ImFont* FnTitle() { return fn(g_fonts.title); }
ImFont* FnBig() { return fn(g_fonts.big); }
ImFont* FnSerif() { return fn(g_fonts.serif); }

void ui_theme_update(const App& app) {
    int r = (int)(std::max(0.0f, std::min(1.0f, app.cfg.accent[0])) * 255 + 0.5f);
    int g = (int)(std::max(0.0f, std::min(1.0f, app.cfg.accent[1])) * 255 + 0.5f);
    int b = (int)(std::max(0.0f, std::min(1.0f, app.cfg.accent[2])) * 255 + 0.5f);
    T.accentRgb[0] = r / 255.f; T.accentRgb[1] = g / 255.f; T.accentRgb[2] = b / 255.f;
    T.accent = IM_COL32(r, g, b, 255);
    T.accentV = ImVec4(r / 255.f, g / 255.f, b / 255.f, 1.0f);
    T.text = IM_COL32(236, 237, 239, 255);
    T.dim = IM_COL32(154, 157, 165, 255);
    T.faint = IM_COL32(112, 115, 124, 255);
    T.second = IM_COL32(230, 91, 95, 255);
    T.card = IM_COL32(25, 26, 31, 240);
    T.cardLine = IM_COL32(45, 48, 56, 255);
    T.line = IM_COL32(38, 41, 48, 255);
    T.white = IM_COL32(255, 255, 255, 255);
    T.accentSoft = A(T.accent, 40);
    T.track = A(T.white, 14);
    T.bg = IM_COL32(14, 15, 17, 255);
}

void rrect(ImDrawList* dl, ImVec2 a, ImVec2 b, float r, ImU32 fill, ImU32 border, float bw) {
    if (fill) dl->AddRectFilled(a, b, fill, r);
    if (border) dl->AddRect(a, b, border, r, 0, bw);
}

void txt(ImDrawList* dl, ImFont* f, float px, ImVec2 pos, ImU32 col, const std::string& s) {
    if (!f || s.empty()) return;
    dl->AddText(f, px, pos, col, s.c_str(), s.c_str() + s.size());
}

float txt_w(ImFont* f, float px, const std::string& s) {
    if (!f || s.empty()) return 0;
    return f->CalcTextSizeA(px, FLT_MAX, 0.0f, s.c_str(), s.c_str() + s.size()).x;
}

ImVec2 txt_size(ImFont* f, float px, const std::string& s, float wrap) {
    if (!f || s.empty()) return ImVec2(0, wrap > 0 ? px * 1.3f : 0);
    if (wrap > 0) return f->CalcTextSizeA(px, wrap, wrap, s.c_str(), s.c_str() + s.size());
    return f->CalcTextSizeA(px, FLT_MAX, 0.0f, s.c_str(), s.c_str() + s.size());
}

void txt_wrapped(ImDrawList* dl, ImFont* f, float px, ImVec2 pos, ImU32 col, const std::string& s, float wrap) {
    if (!f || s.empty()) return;
    dl->AddText(f, px, pos, col, s.c_str(), s.c_str() + s.size(), wrap);
}

void circ(ImDrawList* dl, ImVec2 c, float r, ImU32 col, float th) {
    if (th <= 0) dl->AddCircleFilled(c, r, col, 24);
    else dl->AddCircle(c, r, col, 24, th);
}

bool inside(ImVec2 p, ImVec2 a, ImVec2 sz) {
    return p.x >= a.x && p.y >= a.y && p.x < a.x + sz.x && p.y < a.y + sz.y;
}

bool hit(int id, ImVec2 pos, ImVec2 sz) {
    if (U && U->app && U->app->openDropdown >= 0) return false;
    if (U && U->app && U->app->menuPopupOpen && id < 800000) return false;
    ImGui::PushID(id);
    ImGui::SetCursorScreenPos(pos);
    bool c = ImGui::InvisibleButton("##h", ImVec2(sz.x < 1 ? 1.f : sz.x, sz.y < 1 ? 1.f : sz.y));
    ImGui::PopID();
    return c;
}

void ui_logo(ImDrawList* dl, ImVec2 c, float r, ImU32 col, float th) {
    float dx = r * 0.58f;
    dl->AddCircle(ImVec2(c.x - dx, c.y), r * 0.80f, col, 28, th);
    dl->AddCircle(ImVec2(c.x + dx, c.y), r * 0.80f, col, 28, th);
}

void ui_icon(ImDrawList* dl, int idx, ImVec2 c, ImU32 col) {
    float s = gU;
    float th = 1.6f * s;
    switch (idx) {
    case 0:
        dl->AddRect(ImVec2(c.x - 6 * s, c.y - 6 * s), ImVec2(c.x + 6 * s, c.y + 6 * s), col, 2.5f * s, 0, th);
        dl->AddLine(ImVec2(c.x - 2 * s, c.y + 2 * s), ImVec2(c.x + 3.5f * s, c.y - 3.5f * s), col, th);
        break;
    case 1:
        dl->AddTriangle(ImVec2(c.x, c.y - 6.5f * s), ImVec2(c.x + 6.5f * s, c.y + 5 * s), ImVec2(c.x - 6.5f * s, c.y + 5 * s), col, th);
        break;
    case 2:
        dl->AddLine(ImVec2(c.x - 5 * s, c.y + 1 * s), ImVec2(c.x, c.y - 5 * s), col, th);
        dl->AddLine(ImVec2(c.x, c.y - 5 * s), ImVec2(c.x + 5 * s, c.y + 1 * s), col, th);
        dl->AddLine(ImVec2(c.x - 5 * s, c.y + 6 * s), ImVec2(c.x, c.y), col, th);
        dl->AddLine(ImVec2(c.x, c.y), ImVec2(c.x + 5 * s, c.y + 6 * s), col, th);
        break;
    case 3:
        dl->AddCircle(c, 6 * s, col, 20, th);
        dl->AddCircleFilled(c, 2.2f * s, col, 12);
        break;
    case 4:
        dl->AddCircle(c, 5.5f * s, col, 20, th);
        dl->AddLine(ImVec2(c.x, c.y - 8 * s), ImVec2(c.x, c.y - 3 * s), col, th);
        dl->AddLine(ImVec2(c.x, c.y + 3 * s), ImVec2(c.x, c.y + 8 * s), col, th);
        dl->AddLine(ImVec2(c.x - 8 * s, c.y), ImVec2(c.x - 3 * s, c.y), col, th);
        dl->AddLine(ImVec2(c.x + 3 * s, c.y), ImVec2(c.x + 8 * s, c.y), col, th);
        break;
    case 5:
        dl->AddRect(ImVec2(c.x - 7 * s, c.y - 6 * s), ImVec2(c.x + 7 * s, c.y + 6 * s), col, 2.5f * s, 0, th);
        dl->AddLine(ImVec2(c.x - 3 * s, c.y + 2.5f * s), ImVec2(c.x + 3 * s, c.y + 2.5f * s), col, th);
        break;
    case 6:
        dl->AddCircle(c, 6 * s, col, 20, th);
        dl->AddCircleFilled(ImVec2(c.x + 2 * s, c.y - 2 * s), 2.2f * s, col, 12);
        break;
    case 7:
        dl->AddRect(ImVec2(c.x - 7 * s, c.y - 7 * s), ImVec2(c.x + 2 * s, c.y + 2 * s), col, 2 * s, 0, th);
        dl->AddRect(ImVec2(c.x - 2 * s, c.y - 2 * s), ImVec2(c.x + 7 * s, c.y + 7 * s), col, 2 * s, 0, th);
        break;
    case 8:
        dl->AddRect(ImVec2(c.x - 7.5f * s, c.y - 6 * s), ImVec2(c.x + 7.5f * s, c.y + 3.5f * s), col, 2 * s, 0, th);
        dl->AddLine(ImVec2(c.x - 3.5f * s, c.y + 7 * s), ImVec2(c.x + 3.5f * s, c.y + 7 * s), col, th);
        break;
    default:
        for (int i = 0; i < 3; ++i) {
            float yy = c.y + (i - 1) * 4.6f * s;
            dl->AddLine(ImVec2(c.x - 7 * s, yy), ImVec2(c.x + 7 * s, yy), col, th);
            float kx = c.x + (i == 1 ? -2.5f : 3.0f) * s;
            dl->AddCircleFilled(ImVec2(kx, yy), 2.1f * s, col, 12);
        }
        break;
    }
}

// ---------------------------------------------------------------- widgets
bool w_toggle(int id, ImVec2 pos, bool* v, float sc) {
    static std::unordered_map<int, float> anim;
    float w = 44.f * gU * sc, h = 24.f * gU * sc;
    bool clicked = hit(id, pos, ImVec2(w, h));
    bool hov = ImGui::IsItemHovered();
    if (clicked) *v = !*v;
    float& a = anim[id];
    float target = *v ? 1.f : 0.f;
    a += (target - a) * std::min(1.f, (U ? U->dt : 0.016f) * 18.f);
    ImDrawList* dl = U->dl;
    ImU32 off = A(T.white, hov ? 40 : 30);
    rrect(dl, pos, ImVec2(pos.x + w, pos.y + h), h * 0.5f, Mix(off, T.accent, a));
    float kr = h * 0.5f - 3.2f * gU;
    ImVec2 kc(pos.x + 3.2f * gU + kr + (w - 6.4f * gU - kr * 2) * a, pos.y + h * 0.5f);
    dl->AddCircleFilled(kc, kr, IM_COL32(248, 248, 250, 250), 20);
    return clicked;
}

bool w_slider(int id, ImVec2 pos, float w, float* v, float mn, float mx, float step, const std::string& unit, bool whole) {
    float h = 30 * gU;
    if (w < 40 * gU) w = 40 * gU;
    bool clicked = hit(id, pos, ImVec2(w, h));
    (void)clicked;
    ImDrawList* dl = U->dl;
    bool hov = ImGui::IsItemHovered(), act = ImGui::IsItemActive();
    if (act) {
        float trackW = w - 78 * gU;
        float t = (U->mouse.x - pos.x - 10 * gU) / (trackW - 20 * gU);
        t = std::max(0.f, std::min(1.f, t));
        float nv = mn + t * (mx - mn);
        if (step > 0) nv = mn + std::round((nv - mn) / step) * step;
        nv = std::max(mn, std::min(mx, nv));
        *v = nv;
    }
    bool released = ImGui::IsItemDeactivated();
    float t = (mx > mn) ? (*v - mn) / (mx - mn) : 0.f;
    t = std::max(0.f, std::min(1.f, t));
    rrect(dl, pos, pos + ImVec2(w, h), 9 * gU, A(T.white, hov || act ? 20 : 13));
    float trackW = w - 78 * gU;
    float fx = pos.x + 10 * gU + (trackW - 20 * gU) * t;
    dl->AddLine(ImVec2(pos.x + 12 * gU, pos.y + h - 7 * gU), ImVec2(pos.x + trackW - 8 * gU, pos.y + h - 7 * gU), A(T.white, 26), 2.0f * gU);
    dl->AddLine(ImVec2(pos.x + 12 * gU, pos.y + h - 7 * gU), ImVec2(fx, pos.y + h - 7 * gU), T.accent, 2.0f * gU);
    dl->AddCircleFilled(ImVec2(fx, pos.y + h - 7 * gU), 4.6f * gU, T.accent, 18);
    std::string vs = (whole || step >= 1.0f) ? Sf("%.0f%s", *v, unit.c_str()) : Sf("%.1f%s", *v, unit.c_str());
    float tw = txt_w(FnMedium(), 12.5f * gU, vs);
    txt(dl, FnMedium(), 12.5f * gU, ImVec2(pos.x + w - 10 * gU - tw, pos.y + h * 0.5f - 8.5f * gU), T.text, vs);
    return released;
}

bool w_colour(int id, ImVec2 pos, float w, float* v) {
    ImDrawList* dl = U->dl;
    unsigned orig = (unsigned)(std::max(0.0f, std::min(16777215.0f, *v)) + 0.5f);
    int out[3] = { (int)((orig >> 16) & 255), (int)((orig >> 8) & 255), (int)(orig & 255) };
    float h = 30 * gU;
    float sw = 44 * gU;
    ImVec2 sa(pos.x, pos.y + (h - 24 * gU) * 0.5f);
    rrect(dl, sa, ImVec2(sa.x + sw - 6 * gU, sa.y + 24 * gU), 7 * gU, IM_COL32(out[0], out[1], out[2], 255), A(T.white, 80), 1.2f * gU);
    const char* letters[3] = { "R", "G", "B" };
    float x0 = sa.x + sw;
    float fullW = pos.x + w - x0;
    float letterW = 14 * gU, valW = 30 * gU;
    float trackW = std::max(30.0f * gU, fullW - letterW - valW - 8 * gU);
    bool changed = false, anyRel = false;
    for (int c = 0; c < 3; ++c) {
        float yy = pos.y + 3 * gU + c * 9.0f * gU;
        float ty = yy + 2.5f * gU;
        ImVec2 ha(x0 + letterW, yy - 2 * gU);
        hit(id * 4 + c + 1, ha, ImVec2(trackW + 4 * gU, 9 * gU));
        bool act = ImGui::IsItemActive();
        anyRel = anyRel || ImGui::IsItemDeactivated();
        if (act) {
            float t = (U->mouse.x - ha.x) / std::max(1.0f, trackW);
            t = std::max(0.f, std::min(1.f, t));
            out[c] = (int)std::lround(t * 255.0f);
            changed = true;
        }
        float t = out[c] / 255.0f;
        txt(dl, FnSmallMed(), 10 * gU, ImVec2(x0, yy - 4.5f * gU), T.faint, letters[c]);
        dl->AddLine(ImVec2(ha.x, ty), ImVec2(ha.x + trackW, ty), A(T.white, 28), 2.0f * gU);
        float fx = ha.x + trackW * t;
        dl->AddLine(ImVec2(ha.x, ty), ImVec2(fx, ty), T.accent, 2.0f * gU);
        dl->AddCircleFilled(ImVec2(fx, ty), 2.8f * gU, T.accent, 14);
        char buf[8]; snprintf(buf, sizeof(buf), "%d", out[c]);
        txt(dl, FnSmall(), 10 * gU, ImVec2(x0 + fullW - valW + 4 * gU, yy - 4.5f * gU), T.dim, buf);
    }
    unsigned now = (unsigned)((out[0] << 16) | (out[1] << 8) | out[2]);
    if (changed) *v = (float)now;
    return anyRel && now != orig;
}

bool w_button(int id, ImVec2 pos, float w, float h, const std::string& label, int kind) {
    bool clicked = hit(id, pos, ImVec2(w, h));
    ImDrawList* dl = U->dl;
    bool hov = ImGui::IsItemHovered();
    float r = 10 * gU;
    ImU32 fill = 0, border = 0, tc = T.text;
    switch (kind) {
    case 0: fill = hov ? A(T.white, 16) : 0; tc = hov ? T.text : T.dim; break;
    case 2: fill = hov ? Mix(T.accent, T.white, 0.14f) : T.accent; tc = IM_COL32(24, 17, 12, 255); break;
    case 3: fill = A(T.second, hov ? 52 : 34); border = A(T.second, 120); tc = Mix(T.second, T.white, 0.4f); break;
    default: fill = A(T.white, hov ? 26 : 15); border = T.cardLine; break;
    }
    if (fill) rrect(dl, pos, pos + ImVec2(w, h), r, fill, border);
    else if (border) rrect(dl, pos, pos + ImVec2(w, h), r, 0, border);
    ImVec2 ts = txt_size(FnMedium(), 13.5f * gU, label, 0);
    txt(dl, FnMedium(), 13.5f * gU, ImVec2(pos.x + (w - ts.x) * 0.5f, pos.y + (h - ts.y) * 0.5f - 0.5f * gU), tc, label);
    return clicked;
}

bool w_keycap(int id, ImVec2 pos, float w, float h, int bindIdx) {
    App& app = *U->app;
    bool capturing = app.capturing == bindIdx;
    bool clicked = hit(id, pos, ImVec2(w, h));
    if (clicked) app_begin_capture(app, bindIdx);
    ImDrawList* dl = U->dl;
    bool hov = ImGui::IsItemHovered();
    int code = bindIdx == B_COUNT ? app.menuKey : ((bindIdx >= 0 && bindIdx < B_COUNT) ? app.binds[bindIdx] : 0);
    std::string s = capturing ? "Press a key" : (code ? key_name(code) : "Not set");
    ImU32 border = capturing ? T.accent : (hov ? Mix(T.cardLine, T.accent, 0.4f) : T.cardLine);
    rrect(dl, pos, pos + ImVec2(w, h), 9 * gU, A(T.white, capturing ? 24 : (hov ? 20 : 11)), border, capturing ? 1.6f : 1.0f);
    ImVec2 ts = txt_size(FnMedium(), 12.5f * gU, s, 0);
    ImU32 tc = capturing ? T.accent : (code ? T.text : T.faint);
    txt(dl, FnMedium(), 12.5f * gU, ImVec2(pos.x + (w - ts.x) * 0.5f, pos.y + (h - ts.y) * 0.5f - 0.5f * gU), tc, s);
    return clicked;
}

bool w_dropdown(int id, ImVec2 pos, float w, float h, const std::vector<std::string>& opts, int* value) {
    App& app = *U->app;
    bool clicked = hit(id, pos, ImVec2(w, h));
    ImDrawList* dl = U->dl;
    bool hov = ImGui::IsItemHovered();
    bool open = app.openDropdown == id;
    rrect(dl, pos, pos + ImVec2(w, h), 9 * gU, A(T.white, hov || open ? 20 : 12), open ? T.accent : T.cardLine);
    int cur = *value;
    if (cur < 0 || cur >= (int)opts.size()) cur = 0;
    if (open && !U->popupSet) {
        U->popupSet = true; U->popupId = id;
        U->popupPos = ImVec2(pos.x, pos.y + h + 4 * gU); U->popupW = w;
        U->popupItems = opts; U->popupDest = value; U->popupCur = cur;
    }
    std::string s = opts.empty() ? std::string() : opts[cur];
    float maxW = w - 40 * gU;
    if (txt_w(FnRegular(), 13.5f * gU, s) > maxW) {
        while (s.size() > 3 && txt_w(FnRegular(), 13.5f * gU, s + "...") > maxW) s.pop_back();
        s += "...";
    }
    txt(dl, FnRegular(), 13.5f * gU, ImVec2(pos.x + 12 * gU, pos.y + (h - 18 * gU) * 0.5f - 1 * gU), T.text, s);
    ImVec2 cc(pos.x + w - 16 * gU, pos.y + h * 0.5f);
    dl->AddLine(ImVec2(cc.x - 4 * gU, cc.y - 2 * gU), ImVec2(cc.x, cc.y + 2.5f * gU), T.dim, 1.6f);
    dl->AddLine(ImVec2(cc.x, cc.y + 2.5f * gU), ImVec2(cc.x + 4 * gU, cc.y - 2 * gU), T.dim, 1.6f);
    if (clicked) {
        if (open) app.openDropdown = -1;
        else {
            app.openDropdown = id;
            U->popupSet = true; U->popupId = id;
            U->popupPos = ImVec2(pos.x, pos.y + h + 4 * gU); U->popupW = w;
            U->popupItems = opts; U->popupDest = value; U->popupCur = cur;
        }
    }
    return clicked;
}

void draw_dropdown_popup(UiFrame& f) {
    if (!f.popupSet || f.popupId < 0) return;
    App& app = *f.app;
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) { app.openDropdown = -1; f.popupSet = false; return; }
    ImDrawList* dl = f.dl;
    int n = (int)f.popupItems.size();
    if (n <= 0) { app.openDropdown = -1; f.popupSet = false; return; }
    float ih = 32 * gU, pad = 6 * gU;
    ImVec2 a = f.popupPos;
    ImVec2 b(a.x + f.popupW, a.y + pad * 2 + n * ih);
    dl->AddRectFilled(ImVec2(a.x - 1, a.y + 2 * gU), ImVec2(b.x + 1, b.y + 5 * gU), IM_COL32(0, 0, 0, 120), 12 * gU);
    rrect(dl, a, b, 11 * gU, IM_COL32(29, 30, 36, 253), T.cardLine);
    bool hitItem = false;
    for (int i = 0; i < n; ++i) {
        ImVec2 ia(a.x + pad, a.y + pad + i * ih);
        ImVec2 is(f.popupW - pad * 2, ih - 2 * gU);
        bool hov = inside(f.mouse, ia, is);
        if (hov) rrect(dl, ia, ia + is, 7 * gU, A(T.white, 16));
        ImU32 c = (i == f.popupCur) ? T.accent : T.text;
        txt(dl, (i == f.popupCur) ? FnMedium() : FnRegular(), 13.5f * gU, ImVec2(ia.x + 11 * gU, ia.y + (is.y - 18 * gU) * 0.5f - 1 * gU), c, f.popupItems[i]);
        if (hov && ImGui::IsMouseClicked(0)) {
            if (f.popupDest) *f.popupDest = i;
            app.openDropdown = -1;
            f.popupSet = false;
            hitItem = true;
            app_save_profile(app);
        }
    }
    if (!hitItem && app.openDropdown >= 0 && inside(f.mouse, ImVec2(0, 0), f.size) && ImGui::IsMouseClicked(0) && !inside(f.mouse, a, ImVec2(b.x - a.x, b.y - a.y))) {
        app.openDropdown = -1;
        f.popupSet = false;
    }
    if (app.openDropdown < 0) f.popupSet = false;
}

bool w_swatch(int id, ImVec2 pos, ImU32 col, bool selected) {
    bool clicked = hit(id, pos, ImVec2(32 * gU, 32 * gU));
    ImDrawList* dl = U->dl;
    bool hov = ImGui::IsItemHovered();
    ImVec2 c(pos.x + 16 * gU, pos.y + 16 * gU);
    if (selected) dl->AddCircle(c, 14.5f * gU, T.text, 28, 1.8f);
    dl->AddCircleFilled(c, 10 * gU, col, 28);
    if (hov && !selected) dl->AddCircle(c, 13 * gU, A(T.white, 130), 28, 1.2f);
    return clicked;
}

static void push_input_style() {
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(11 * gU, 6 * gU));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 10 * gU);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::ColorConvertU32ToFloat4(A(T.white, 12)));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImGui::ColorConvertU32ToFloat4(A(T.white, 18)));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImGui::ColorConvertU32ToFloat4(A(T.white, 22)));
    ImGui::PushStyleColor(ImGuiCol_Border, ImGui::ColorConvertU32ToFloat4(T.cardLine));
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(T.text));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, ImGui::ColorConvertU32ToFloat4(T.faint));
    ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, ImGui::ColorConvertU32ToFloat4(A(T.accent, 80)));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImGui::ColorConvertU32ToFloat4(A(T.white, 18)));
}
static void pop_input_style() {
    ImGui::PopStyleColor(8);
    ImGui::PopStyleVar(3);
}

void w_input(App& app, const char* idstr, ImVec2 pos, float w, const char* hint, std::string* value, bool* enter) {
    (void)app;
    push_input_style();
    ImGui::SetCursorScreenPos(pos);
    ImGui::SetNextItemWidth(w);
    bool changed = ImGui::InputTextWithHint(idstr, hint, value, ImGuiInputTextFlags_EnterReturnsTrue);
    if (enter) *enter = changed;
    pop_input_style();
}

void w_input_buf(const char* idstr, ImVec2 pos, float w, char* buf, size_t cap, const char* hint, bool* enter) {
    push_input_style();
    ImGui::SetCursorScreenPos(pos);
    ImGui::SetNextItemWidth(w);
    bool changed = ImGui::InputTextWithHint(idstr, hint, buf, cap, ImGuiInputTextFlags_EnterReturnsTrue);
    if (enter) *enter = changed;
    pop_input_style();
}

// ---------------------------------------------------------------- rows
RowGeom row_layout(ImDrawList* dl, ImVec2 o, float width, float y, const std::string& label, const std::string& desc, float ctrlW, float ctrlH) {
    (void)dl;
    float pad = 18 * gU;
    float leftW = width - pad * 2 - ctrlW - 22 * gU;
    if (leftW < 90 * gU) leftW = 90 * gU;
    ImVec2 ds = desc.empty() ? ImVec2(0, 0) : txt_size(FnSmall(), 12.5f * gU, desc, leftW);
    float rowH = 6 * gU + 21 * gU + (desc.empty() ? 0 : ds.y + 2 * gU) + 11 * gU;
    if (rowH < 50 * gU) rowH = 50 * gU;
    RowGeom g;
    g.rowH = rowH; g.ctrlW = ctrlW; g.ctrlH = ctrlH;
    g.labelPos = ImVec2(o.x + pad, y + 7 * gU);
    g.ctrlPos = ImVec2(o.x + width - pad - ctrlW, y + (rowH - ctrlH) * 0.5f);
    return g;
}

void row_text(ImDrawList* dl, const RowGeom& g, ImVec2 o, const std::string& label, const std::string& desc, float y) {
    (void)o; (void)y;
    txt(dl, FnMedium(), 14 * gU, g.labelPos, T.text, label);
    if (!desc.empty()) {
        float wrap = g.ctrlPos.x - g.labelPos.x - 20 * gU;
        if (wrap < 80 * gU) wrap = 80 * gU;
        txt_wrapped(dl, FnSmall(), 12.5f * gU, ImVec2(g.labelPos.x, g.labelPos.y + 21 * gU), T.dim, desc, wrap);
    }
}

void group_header(ImDrawList* dl, ImVec2 o, float width, float y, const std::string& title, const std::string& desc, float& outH) {
    float pad = 18 * gU;
    txt(dl, FnMedium(), 13 * gU, ImVec2(o.x + pad, y + 10 * gU), Mix(T.accent, T.text, 0.35f), title);
    float h = 30 * gU;
    if (!desc.empty()) {
        txt_wrapped(dl, FnSmall(), 12.5f * gU, ImVec2(o.x + pad, y + 27 * gU), T.faint, desc, width - pad * 2);
        h += 18 * gU;
    }
    outH = h;
}

float panel_card(ImDrawList* dl, ImVec2 o, float width, float y, float height, float clipTop, float clipBottom) {
    if (y + height >= clipTop - 4 * gU && y <= clipBottom + 4 * gU) {
        rrect(dl, ImVec2(o.x, y), ImVec2(o.x + width, y + height), 14 * gU, T.card, T.cardLine);
        dl->AddLine(ImVec2(o.x + 18 * gU, y + 1.0f), ImVec2(o.x + width - 18 * gU, y + 1.0f), A(T.white, 13), 1.0f);
    }
    return y + height + 14 * gU;
}

float ctrl_width(SKind kind, float& ctrlH) {
    ctrlH = 30 * gU;
    switch (kind) {
    case SKind::Slider: return 250 * gU;
    case SKind::Drop: return 200 * gU;
    case SKind::Key: return 136 * gU;
    case SKind::Toggle: ctrlH = 24 * gU; return 44 * gU;
    case SKind::Button: return 152 * gU;
    case SKind::Colour: return 250 * gU;
    }
    return 44 * gU;
}

bool is_macro_key(int b) {
    if (b == B_Toggle) return true;
    if (b >= B_PrefireKey && b <= B_ComboKey) return true;
    if (b >= B_AimKey && b <= B_LookKey) return true;
    if (b >= B_SingleKey && b <= B_QuickResetKey) return true;
    return false;
}

void ui_finish_capture(App& app, int code) {
    int bi = app.capturing;
    app.capturing = -1;
    app.captureCode = -2;
    if (code == KEY_F12) return;
    if (code == KEY_PAUSE) { app.setToast("Pause cannot be used here. Press a different key."); return; }
    if (bi == B_COUNT) {
        if (!key_valid(code, true) || code == 0) { app.setToast("This key cannot open the menu."); return; }
        app.menuKey = code;
        app.setToast(Sf("Open menu is now %s.", key_name(code).c_str()));
        app_save_profile(app);
        return;
    }
    if (bi < 0 || bi >= B_COUNT) return;
    if (bi == B_Toggle && code == 0) { app.setToast("Start / stop needs a key."); return; }
    if (!key_valid(code, false)) { app.setToast("This key cannot be used here. Press a different key."); return; }
    if (code != 0) {
        for (int i = 0; i < B_COUNT; ++i) {
            if (i == bi || app.binds[i] != code) continue;
            if (is_macro_key(bi) || is_macro_key(i)) {
                app.setToast(Sf("%s is already used by %s.", key_name(code).c_str(), bind_row_label(i)));
                return;
            }
        }
    }
    app.binds[bi] = code;
    app_save_profile(app);
}

void draw_capture_overlay(App& app, ImDrawList* dl, float W, float H) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), IM_COL32(8, 9, 11, 175));
    float bw = 430 * gU, bh = 172 * gU;
    ImVec2 a((W - bw) * 0.5f, (H - bh) * 0.5f);
    rrect(dl, a, a + ImVec2(bw, bh), 18 * gU, IM_COL32(27, 28, 34, 253), T.cardLine);
    std::string label = app.capturing == B_COUNT ? std::string("Open menu") : (app.capturing >= 0 && app.capturing < B_COUNT ? std::string(bind_row_label(app.capturing)) : std::string());
    const char* big = "Press a key";
    ImVec2 ts = txt_size(FnBig(), 26 * gU, big, 0);
    txt(dl, FnBig(), 26 * gU, ImVec2(a.x + (bw - ts.x) * 0.5f, a.y + 36 * gU), T.text, big);
    if (!label.empty()) {
        ImVec2 ts2 = txt_size(FnRegular(), 13.5f * gU, label, 0);
        txt(dl, FnRegular(), 13.5f * gU, ImVec2(a.x + (bw - ts2.x) * 0.5f, a.y + 86 * gU), T.dim, label);
    }
    const char* hint = "F12 cancels";
    ImVec2 ts3 = txt_size(FnSmall(), 12.5f * gU, hint, 0);
    txt(dl, FnSmall(), 12.5f * gU, ImVec2(a.x + (bw - ts3.x) * 0.5f, a.y + 122 * gU), T.faint, hint);
}
