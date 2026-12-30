// "Visuals over the game": watermark, active macro list, keys, mouse and ribbon.
// Drawn in the main window; when the menu is closed (and composition is available) the window becomes
// a full-screen click-through overlay and only this HUD is drawn.
#include "ui_internal.h"
#include <cmath>
#include <algorithm>
#include <cstring>

namespace {

bool key_down(int code) {
    if (code <= 0) return false;
    UINT vk = MapVirtualKeyW((UINT)(code & 0xFF), MAPVK_VSC_TO_VK_EX);
    if (!vk) return false;
    return (GetAsyncKeyState((int)vk) & 0x8000) != 0;
}

void sparkle(ImDrawList* dl, ImVec2 c, float s, ImU32 col) {
    dl->AddLine(ImVec2(c.x - s, c.y), ImVec2(c.x + s, c.y), col, 1.4f);
    dl->AddLine(ImVec2(c.x, c.y - s), ImVec2(c.x, c.y + s), col, 1.4f);
}

} // namespace

void hud_draw(App& app, float W, float H) {
    ui_theme_update(app);
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(W, H));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##hud", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                 ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleVar();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    UiFrame f;
    f.app = &app; f.dl = dl; f.size = ImVec2(W, H);
    f.dt = io.DeltaTime > 0 ? io.DeltaTime : 0.016f;
    f.mouse = io.MousePos;
    U = &f;

    const HudSettings& hs = app.cfg.hud;
    const HudLook& lk = hs.look;
    float S = std::max(0.6f, std::min(1.6f, lk.size / 100.f));
    float alpha = std::max(0.15f, std::min(1.f, lk.opacity / 100.f));
    int style = lk.style; // 0 Liquid, 1 Glass, 2 Key caps, 3 Text only
    float glow = lk.glow / 100.f;
    float flow = lk.flow / 100.f;
    float round = lk.round / 100.f;
    double tsec = app.now / 1000.0;

    auto al = [&](ImU32 c, float mul) -> ImU32 {
        int a = (int)(((c >> 24) & 255) * alpha * mul);
        return A(c, a);
    };
    auto panel = [&](ImVec2 p, ImVec2 sz, float rad, bool accentEdge) {
        if (style == 3) return;
        float r = rad * (0.35f + 0.65f * round);
        if (style == 1) {
            rrect(dl, p, p + sz, r, IM_COL32(22, 23, 28, (int)(150 * alpha)), A(T.white, (int)(40 * alpha)));
        } else if (style == 2) {
            rrect(dl, p, p + sz, r * 0.6f, IM_COL32(15, 16, 20, (int)(205 * alpha)), A(T.accent, (int)(110 * alpha)), 1.4f);
        } else {
            if (glow > 0.01f) {
                dl->AddRect(ImVec2(p.x - 6, p.y - 6), ImVec2(p.x + sz.x + 6, p.y + sz.y + 6), A(T.accent, (int)(30 * glow * alpha)), r + 6, 0, 7.0f);
            }
            rrect(dl, p, p + sz, r, IM_COL32(16, 17, 21, (int)(190 * alpha)), A(T.accent, (int)((accentEdge ? 95 : 55) * alpha)));
        }
    };
    auto label = [&](ImVec2 pos, ImU32 c, const std::string& s, bool medium = false) {
        txt(dl, medium ? FnMedium() : FnRegular(), 13 * S, pos, al(c, 1.0f), s);
    };
    ImU32 textCol = T.text, dimCol = T.dim, faintCol = T.faint;
    if (style == 3) {
        // soft shadow behind text for readability over the game
        dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), IM_COL32(0, 0, 0, 0));
    }

    int onCount = 0;
    for (const auto& ft : app.feats) if (ft.on) ++onCount;

    // ---------------- watermark (top-left)
    if (hs.watermark) {
        float w = 188 * S, h = 42 * S;
        float x = W * 0.03f, y = H * 0.04f;
        panel(ImVec2(x, y), ImVec2(w, h), 14 * S, false);
        if (style == 0 && flow > 0.01f) {
            float ph = (float)(std::sin(tsec * 1.3) * 0.5 + 0.5);
            dl->AddRectFilled(ImVec2(x + 12 * S, y + h - 2.5f * S), ImVec2(x + 12 * S + (w - 24 * S) * ph, y + h - 1 * S), A(T.accent, (int)(150 * alpha * flow)), 1.0f);
        }
        ui_logo(dl, ImVec2(x + 24 * S, y + h * 0.5f), 8.5f * S, al(T.accent, 1.0f), 2.2f * S);
        txt(dl, FnMedium(), 15 * S, ImVec2(x + 44 * S, y + h * 0.5f - 10 * S), al(textCol, 1.0f), "Infinity");
        std::string st = app.eng.running ? (onCount > 0 ? Sf("%d on", onCount) : std::string("idle")) : std::string("paused");
        float tw = txt_w(FnSmall(), 11.5f * S, st);
        txt(dl, FnSmall(), 11.5f * S, ImVec2(x + w - 14 * S - tw, y + h * 0.5f - 7 * S), app.eng.running ? al(T.accent, 1.0f) : al(faintCol, 1.0f), st);
    }

    // ---------------- list of active macros (left, under watermark)
    if (hs.list) {
        std::vector<int> act;
        for (int i = 0; i < (int)app.feats.size(); ++i) if (app.feats[i].on) act.push_back(i);
        int shown = std::min((int)act.size(), 6);
        float rowH = 30 * S, w = 214 * S;
        float h = 42 * S + (shown > 0 ? shown * rowH + 4 * S : 30 * S);
        float x = W * 0.03f, y = H * 0.04f + (hs.watermark ? 54 * S : 0);
        panel(ImVec2(x, y), ImVec2(w, h), 14 * S, false);
        txt(dl, FnSmallMed(), 11.5f * S, ImVec2(x + 16 * S, y + 13 * S), al(faintCol, 1.0f), app.eng.running ? "RUNNING" : "PAUSED");
        if (shown == 0) {
            txt(dl, FnRegular(), 13 * S, ImVec2(x + 16 * S, y + 40 * S), al(dimCol, 1.0f), "No macros on");
        }
        for (int i = 0; i < shown; ++i) {
            const FeatureDef& ft = app.feats[act[i]];
            float yy = y + 40 * S + i * rowH;
            dl->AddCircleFilled(ImVec2(x + 22 * S, yy + 14 * S), 3.2f * S, al(T.accent, 1.0f), 12);
            txt(dl, FnMedium(), 13 * S, ImVec2(x + 34 * S, yy + 5 * S), al(textCol, 1.0f), ft.title);
            int key = ft.trigger >= 0 ? app.binds[ft.trigger] : 0;
            if (key) {
                std::string kn = key_name(key);
                float kw = std::max(26 * S, txt_w(FnSmallMed(), 11 * S, kn) + 14 * S);
                ImVec2 kp(x + w - 12 * S - kw, yy + 4 * S);
                rrect(dl, kp, kp + ImVec2(kw, 21 * S), 6 * S, al(A(T.white, 26), 1.0f), style == 2 ? al(T.accent, 0.9f) : al(T.white, 40), 1.0f);
                txt(dl, FnSmallMed(), 11 * S, ImVec2(kp.x + 7 * S, kp.y + 3.5f * S), al(textCol, 1.0f), kn);
            }
        }
        if ((int)act.size() > shown) {
            txt(dl, FnSmall(), 11 * S, ImVec2(x + 16 * S, y + h - 4 * S), al(faintCol, 1.0f), Sf("+ %d more", (int)act.size() - shown));
        }
    }

    // ---------------- keys (bottom-left)
    if (hs.keys) {
        struct KeyRow { const char* names[5]; int codes[5]; int n; };
        const KeyRow rows[4] = {
            { { "Q", "W", "E", "R", "T" }, { 0x10, 0x11, 0x12, 0x13, 0x14 }, 5 },
            { { "A", "S", "D", "F", "G" }, { 0x1E, 0x1F, 0x20, 0x21, 0x22 }, 5 },
            { { "L Shift", "Z", "X", "C", "V" }, { 0x2A, 0x2C, 0x2D, 0x2E, 0x2F }, 5 },
            { { "L Ctrl", "Space", "L Alt", "", "" }, { 0x1D, 0x39, 0x38, 0, 0 }, 3 },
        };
        float ks = 36 * S, gap = 5 * S, pad = 14 * S;
        float kw[4] = { 5 * ks + 4 * gap, 5 * ks + 4 * gap, 5 * ks + 4 * gap, ks + ks + 4 * gap + 4 * gap };
        float w = kw[0] + pad * 2 + 2 * S;
        float h = pad * 2 + 4 * ks + 3 * gap + 22 * S;
        float x = W * 0.03f, y = H - 0.04f * H - h;
        panel(ImVec2(x, y), ImVec2(w, h), 14 * S, false);
        txt(dl, FnSmallMed(), 11.5f * S, ImVec2(x + pad, y + 10 * S), al(faintCol, 1.0f), "YOUR KEYS");
        float ky = y + pad + 18 * S;
        for (int r = 0; r < 4; ++r) {
            float kx = x + pad;
            for (int c = 0; c < rows[r].n; ++c) {
                float thisW = ks;
                int code = rows[r].codes[c];
                if (r == 3 && c == 0) thisW = ks + gap;
                if (r == 3 && c == 1) thisW = ks * 2 + gap * 2;
                if (r == 3 && c == 2) thisW = ks + gap * 0.4f;
                bool pressed = key_down(code);
                ImVec2 a(kx, ky), b(kx + thisW, ky + ks);
                ImU32 fill = pressed ? al(T.accent, 0.92f) : al(A(T.white, style == 2 ? 26 : 18), 1.0f);
                ImU32 border = pressed ? al(T.accent, 1.0f) : al(A(T.white, 44), 1.0f);
                rrect(dl, a, b, 7 * S * (0.4f + 0.6f * round), fill, border, 1.0f);
                if (style == 2 && !pressed) dl->AddLine(ImVec2(a.x + 4 * S, b.y - 2.5f * S), ImVec2(b.x - 4 * S, b.y - 2.5f * S), al(A(T.white, 46), 1.0f), 1.4f * S);
                std::string nm = rows[r].names[c];
                float tw = txt_w(FnSmallMed(), 10.5f * S, nm);
                ImU32 tc = pressed ? IM_COL32(24, 17, 12, (int)(255 * alpha)) : al(textCol, 0.92f);
                txt(dl, FnSmallMed(), 10.5f * S, ImVec2(kx + (thisW - tw) * 0.5f, ky + ks * 0.5f - 7 * S), tc, nm);
                kx += thisW + gap;
            }
            ky += ks + gap;
        }
    }

    // ---------------- mouse (bottom-right)
    if (hs.mouse) {
        float mw = 62 * S, mh = 92 * S;
        float x = W - 0.03f * W - mw - 16 * S, y = H - 0.04f * H - mh - 16 * S;
        ImVec2 c(x + mw * 0.5f, y + mh * 0.5f);
        if (style != 3 && glow > 0.01f) dl->AddCircleFilled(c, mw * 0.92f, A(T.accent, (int)(22 * glow * alpha)), 32);
        if (style != 3) {
            rrect(dl, ImVec2(x - 16 * S, y - 16 * S), ImVec2(x + mw + 16 * S, y + mh + 16 * S), 26 * S, IM_COL32(16, 17, 21, (int)(150 * alpha)), A(T.white, (int)(26 * alpha)));
        }
        bool l = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        bool r = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        float rr = 20 * S * (0.5f + 0.5f * round);
        rrect(dl, ImVec2(x, y), ImVec2(x + mw, y + mh), rr, al(A(T.white, 16), 1.0f), al(A(T.white, 70), 1.0f), 1.2f * S);
        ImVec2 la(x + 3 * S, y + 3 * S), lb(x + mw * 0.5f - 1.5f * S, y + mh * 0.42f);
        dl->AddRectFilled(la, lb, l ? al(T.accent, 0.92f) : al(A(T.white, 26), 1.0f), rr * 0.55f, ImDrawFlags_RoundCornersTopLeft);
        ImVec2 ra(x + mw * 0.5f + 1.5f * S, y + 3 * S), rb(x + mw - 3 * S, y + mh * 0.42f);
        dl->AddRectFilled(ra, rb, r ? al(T.accent, 0.92f) : al(A(T.white, 26), 1.0f), rr * 0.55f, ImDrawFlags_RoundCornersTopRight);
        float wx = c.x - 4 * S, wy = y + 17 * S;
        rrect(dl, ImVec2(wx, wy), ImVec2(wx + 8 * S, wy + 20 * S), 4 * S, al(A(T.white, 60), 1.0f), al(A(T.white, 95), 1.0f), 1.0f);
        label(ImVec2(x + mw * 0.25f - 4 * S, y + mh * 0.62f), l ? IM_COL32(24, 17, 12, (int)(255 * alpha)) : dimCol, "L", true);
        label(ImVec2(x + mw * 0.75f - 4 * S, y + mh * 0.62f), r ? IM_COL32(24, 17, 12, (int)(255 * alpha)) : dimCol, "R", true);
        bool x1 = (GetAsyncKeyState(VK_XBUTTON1) & 0x8000) != 0;
        bool x2 = (GetAsyncKeyState(VK_XBUTTON2) & 0x8000) != 0;
        rrect(dl, ImVec2(x - 5 * S, y + 22 * S), ImVec2(x + 1 * S, y + 34 * S), 3 * S, x1 ? al(T.accent, 1.0f) : al(A(T.white, 70), 1.0f));
        rrect(dl, ImVec2(x - 5 * S, y + 38 * S), ImVec2(x + 1 * S, y + 50 * S), 3 * S, x2 ? al(T.accent, 1.0f) : al(A(T.white, 70), 1.0f));
    }

    // ---------------- ribbon (top centre)
    if (hs.ribbon) {
        float rw = 300 * S, rh = 8 * S, rad = 4 * S;
        float x = (W - rw) * 0.5f, y = 10 * S;
        float ph = (float)(std::sin(tsec * 1.4) * 0.5 + 0.5);
        ImU32 c1 = al(T.accent, 0.95f), c2 = al(Mix(T.accent, T.second, 0.55f), 0.95f);
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + rw, y + rh), al(A(T.white, 30), 1.0f), rad);
        float fill = 0.25f + 0.5f * ph * (0.4f + 0.6f * flow) + 0.25f * flow;
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + rw * std::min(1.f, fill), y + rh), c1, rad);
        dl->AddRectFilled(ImVec2(x + rw * std::max(0.f, fill - 0.18f), y), ImVec2(x + rw * fill, y + rh), c2, rad);
        ui_logo(dl, ImVec2(x + rw + 18 * S, y + rh * 0.5f), 6.5f * S, al(T.accent, 0.9f), 1.8f * S);
        if (style == 0 && glow > 0.01f) dl->AddRectFilled(ImVec2(x - 8, y - 8), ImVec2(x + rw + 8, y + rh + 8), A(T.accent, (int)(14 * glow * alpha)), 12 * S);
    }

    // Edit assist: outline the tiles it found ("Show what it sees").
    {
        int ai = feature_index(app, "assist");
        if (ai >= 0 && app.feats[ai].on && app.feats[ai].val("show") > 0.5f) {
            AssistTileView tv[9];
            int n = assist_copy_active(tv, 9);
            if (n > 0 && std::fabs(W - GetSystemMetrics(SM_CXSCREEN)) < 2.0f && std::fabs(H - GetSystemMetrics(SM_CYSCREEN)) < 2.0f) {
                unsigned pc = (unsigned)(std::max(0.0f, std::min(16777215.0f, app.feats[ai].val("colour"))) + 0.5f);
                ImU32 col = IM_COL32((pc >> 16) & 255, (pc >> 8) & 255, pc & 255, 235);
                for (int i = 0; i < n; ++i) {
                    ImVec2 a(tv[i].x0, tv[i].y0), b(tv[i].x1, tv[i].y1);
                    dl->AddRect(a, b, col, 3.0f, 0, 2.4f);
                    float L = 16.0f;
                    dl->AddLine(a, ImVec2(a.x + L, a.y), col, 3.2f);
                    dl->AddLine(a, ImVec2(a.x, a.y + L), col, 3.2f);
                    dl->AddLine(b, ImVec2(b.x - L, b.y), col, 3.2f);
                    dl->AddLine(b, ImVec2(b.x, b.y - L), col, 3.2f);
                    dl->AddCircleFilled(ImVec2(tv[i].cx, tv[i].cy), 3.0f, col, 12);
                }
            }
        }
    }

    U = nullptr;
    ImGui::End();
}
