// "Visuals over the game": original HUD — watermark pill (top-left), macro list (top-right),
// key + mouse cluster (bottom-left) and ribbon. Drawn over the desktop while the menu is closed.
#include "ui_internal.h"
#include "ui_render.h"
#include <cmath>
#include <algorithm>
#include <cstring>

namespace {

bool key_down(int code) {
    if (code <= 0) return false;
    UINT vk = MapVirtualKeyW((UINT)(code & 0xFF), MAPVK_VSC_TO_VK_EX);
    if (code & 0x100) vk = (code & 0xFF) == 0x52 ? VK_INSERT : vk;
    if ((code & 0xFF) == 0x52 && (code & 0x100)) vk = VK_INSERT;
    if (!vk) return false;
    return (GetAsyncKeyState((int)vk) & 0x8000) != 0;
}

void hud_pill(ImDrawList* dl, float x0, float y0, float x1, float y1, float radius, float alpha = 0.86f) {
    blob_panel(dl, x0, y0, x1, y1, radius, IM_COL32(20, 21, 25, 255), alpha, 0.14f, 0);
    rrect(dl, ImVec2(x0, y0), ImVec2(x1, y1), radius, 0, IM_COL32(48, 51, 59, 180), 1.0f);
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
    float alpha = std::max(0.2f, std::min(1.f, lk.opacity / 100.f));
    ImU32 textCol = IM_COL32(236, 237, 239, 255);
    ImU32 dimCol = IM_COL32(154, 157, 165, 255);
    ImU32 faintCol = IM_COL32(104, 107, 116, 255);
    ImU32 acc = T.accent;

    int onCount = 0;
    for (const auto& ft : app.feats) if (ft.on) ++onCount;
    double tsec = app.now / 1000.0;

    // ---------------- watermark (top-left, original x=25 y=18 h=33)
    if (hs.watermark) {
        float x = 25 * S, y = 18 * S, h = 33 * S;
        float padL = 10 * S, gap = 7 * S;
        std::string brand = "Infinity";
        std::string state = app.eng.running ? (onCount > 0 ? Sf("Running \xc2\xb7 %d on", onCount) : std::string("Running")) : std::string("Paused");
        std::string cps = "0 cps";
        std::string lat = Sf("%.0f \xc2\xb5s", U ? U->dt * 1000000.0f : 54.0f);
        SYSTEMTIME lt; GetLocalTime(&lt);
        char tim[16]; snprintf(tim, sizeof(tim), "%02d:%02d", lt.wHour, lt.wMinute);
        float bx = x + padL + 18 * S + gap;
        float wBrand = txt_w(FnMedium(), 13.0f * S, brand);
        float wState = txt_w(FnRegular(), 12.5f * S, state);
        float wCps = txt_w(FnRegular(), 12.5f * S, cps);
        float wLat = txt_w(FnRegular(), 12.5f * S, lat);
        float wTim = txt_w(FnRegular(), 12.5f * S, tim);
        float dotW = 18 * S;
        float total = padL + 18 * S + gap + wBrand + dotW + wState + dotW + wCps + dotW + wLat + dotW + wTim + 12 * S;
        float x1 = x + total;
        hud_pill(dl, x, y, x1, y + h, 12 * S, alpha * 0.9f);
        ui_logo(dl, ImVec2(x + padL + 8 * S, y + h * 0.5f), 7.5f * S, textCol, 1.7f * S);
        float ty = y + h * 0.5f - 9.0f * S;
        float cx = bx;
        txt(dl, FnMedium(), 13.0f * S, ImVec2(cx, ty), A(textCol, (int)(255 * alpha)), brand); cx += wBrand;
        auto dot = [&]() {
            dl->AddCircleFilled(ImVec2(cx + dotW * 0.5f, y + h * 0.5f), 1.6f * S, A(faintCol, (int)(230 * alpha)), 10);
            cx += dotW;
        };
        dot();
        txt(dl, FnRegular(), 12.5f * S, ImVec2(cx, ty), A(dimCol, (int)(255 * alpha)), state); cx += wState;
        dot();
        txt(dl, FnRegular(), 12.5f * S, ImVec2(cx, ty), A(dimCol, (int)(255 * alpha)), cps); cx += wCps;
        dot();
        txt(dl, FnRegular(), 12.5f * S, ImVec2(cx, ty), A(dimCol, (int)(255 * alpha)), lat); cx += wLat;
        dot();
        txt(dl, FnRegular(), 12.5f * S, ImVec2(cx, ty), A(dimCol, (int)(255 * alpha)), tim);
    }

    // ---------------- list of active macros (top-right, right aligned)
    if (hs.list) {
        std::vector<int> act;
        for (int i = 0; i < (int)app.feats.size(); ++i) if (app.feats[i].on) act.push_back(i);
        float right = W - 14 * S, y = 18 * S, rh = 26 * S, pitch = 32 * S;
        int shown = std::min((int)act.size(), 6);
        for (int i = 0; i < shown; ++i) {
            const FeatureDef& ft = app.feats[act[i]];
            std::vector<int> keys;
            if (ft.id == "instabuild") { keys = { app.binds[B_Wall], app.binds[B_Stairs], app.binds[B_Floor], app.binds[B_Cone] }; }
            else if (ft.id == "drag") { keys = { app.binds[B_Edit], app.binds[B_LookKey] }; }
            else if (ft.id == "crouchpeek" || ft.id == "clicksprint") { keys = { 0x201 }; }
            else if (ft.trigger >= 0) keys = { app.binds[ft.trigger] };
            int nk = 0; for (int k : keys) if (k) ++nk;
            float titleW = txt_w(FnRegular(), 13.0f * S, ft.title);
            float kw = 17 * S, kgap = 3 * S;
            float pw = 11 * S + titleW + (nk ? 8 * S + nk * kw + (nk - 1) * kgap : 0.0f) + 9 * S;
            float x0 = right - pw;
            hud_pill(dl, x0, y, right, y + rh, 10 * S, alpha * 0.86f);
            txt(dl, FnRegular(), 13.0f * S, ImVec2(x0 + 11 * S, y + rh * 0.5f - 9.0f * S), A(textCol, (int)(255 * alpha)), ft.title);
            float kx = x0 + 11 * S + titleW + 8 * S;
            for (int k : keys) {
                if (!k) continue;
                std::string kn = key_name(k);
                if (kn == "LButton") kn = "LMB";
                if (kn == "RButton") kn = "RMB";
                if (kn.size() > 4) kn = kn.substr(0, 4);
                blob_key(dl, kx, y + (rh - 17 * S) * 0.5f, kw, 17 * S, IM_COL32(58, 61, 69, 255), 0.92f, false, 4 * S);
                rrect(dl, ImVec2(kx, y + (rh - 17 * S) * 0.5f), ImVec2(kx + kw, y + (rh - 17 * S) * 0.5f + 17 * S), 4 * S, 0, IM_COL32(84, 87, 96, 255), 0.8f);
                float twk = txt_w(FnSmallMed(), 9.5f * S, kn);
                txt(dl, FnSmallMed(), 9.5f * S, ImVec2(kx + (kw - twk) * 0.5f, y + rh * 0.5f - 6.5f * S), A(textCol, (int)(240 * alpha)), kn);
                kx += kw + kgap;
            }
            y += pitch;
        }
    }

    // ---------------- keys + mouse cluster (bottom-left, original: W / A S D / Space + mouse)
    if (hs.keys || hs.mouse) {
        float ks = 36 * S, gap = 5 * S;
        float clusterW = 36 * S + 6 * S + 44 * S * 1.15f; // keys + mouse
        float clusterH = ks * 3 + gap * 2;
        float x = 25 * S, y = H - 34 * S - clusterH - 22 * S;
        // W
        // panel behind the mouse/keys (subtle dark glass like the original)
        hud_pill(dl, x - 6 * S, y - 8 * S, x + clusterW + 14 * S, y + clusterH + 10 * S, 14 * S, alpha * 0.55f);
        struct K { const char* nm; float x, y, w; int code; };
        const K lay[] = {
            { "W", 1, 0, 1, 0x11 },
            { "A", 0, 1, 1, 0x1E }, { "S", 1, 1, 1, 0x1F }, { "D", 2, 1, 1, 0x20 },
            { "Space", 0, 2, 3, 0x39 },
        };
        for (const auto& k : lay) {
            float kx = x + k.x * (ks + gap), ky = y + k.y * (ks + gap), kw = k.w * ks + (k.w - 1) * gap;
            bool down = key_down(k.code);
            if (hs.keys) {
                blob_key(dl, kx, ky, kw, ks, down ? T.accent : IM_COL32(22, 24, 28, 255), alpha * 0.92f, down, 8 * S);
                rrect(dl, ImVec2(kx, ky), ImVec2(kx + kw, ky + ks), 8 * S, 0, down ? Mix(T.accent, IM_COL32(255, 255, 255, 255), 0.2f) : IM_COL32(58, 61, 69, 255), 1.0f);
                float tw = txt_w(FnSmallMed(), 11.0f * S, k.nm);
                txt(dl, FnSmallMed(), 11.0f * S, ImVec2(kx + (kw - tw) * 0.5f, ky + ks * 0.5f - 7.5f * S), down ? IM_COL32(24, 17, 12, 255) : A(textCol, (int)(240 * alpha)), k.nm);
            }
        }
        if (hs.mouse) {
            float mx = x + 3 * (ks + gap) + 2 * S, mw = 44 * S, mh = clusterH;
            ImVec2 c(mx + mw * 0.5f, y + mh * 0.5f);
            bool l = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
            bool r = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
            ImU32 line = IM_COL32(78, 81, 90, 255), fill = IM_COL32(20, 22, 26, 255);
            float rr = mw * 0.5f;
            dl->AddRectFilled(ImVec2(mx, y), ImVec2(mx + mw, y + mh), fill, rr);
            dl->AddRect(ImVec2(mx, y), ImVec2(mx + mw, y + mh), line, rr, 0, 1.2f);
            dl->AddLine(ImVec2(c.x, y), ImVec2(c.x, y + mh * 0.42f), line, 1.0f);
            dl->AddLine(ImVec2(mx, y + mh * 0.42f), ImVec2(mx + mw, y + mh * 0.42f), line, 1.0f);
            // left button lit
            if (l) {
                dl->AddRectFilled(ImVec2(mx + 3 * S, y + 3 * S), ImVec2(c.x - 2 * S, y + mh * 0.42f - 2 * S), T.accent, rr * 0.55f, ImDrawFlags_RoundCornersTopLeft);
            }
            // wheel
            rrect(dl, ImVec2(c.x - 2.2f * S, y + mh * 0.14f), ImVec2(c.x + 2.2f * S, y + mh * 0.30f), 2.2f * S, IM_COL32(92, 95, 104, 255), 0, 0);
            // side buttons
            bool x1 = (GetAsyncKeyState(VK_XBUTTON1) & 0x8000) != 0;
            bool x2 = (GetAsyncKeyState(VK_XBUTTON2) & 0x8000) != 0;
            rrect(dl, ImVec2(mx - 4 * S, y + mh * 0.30f), ImVec2(mx + 1 * S, y + mh * 0.44f), 2 * S, x1 ? T.accent : IM_COL32(72, 75, 84, 255));
            rrect(dl, ImVec2(mx - 4 * S, y + mh * 0.48f), ImVec2(mx + 1 * S, y + mh * 0.62f), 2 * S, x2 ? T.accent : IM_COL32(72, 75, 84, 255));
            // live dot (original shows the accent dot on the left button when pressed / active)
            dl->AddCircleFilled(ImVec2(c.x - 8 * S, y + mh * 0.68f), 4.2f * S, A(T.accent, 230), 16);
        }
        // "0 cps" label below the cluster
        txt(dl, FnSmall(), 11.0f * S, ImVec2(x + 100 * S, y + clusterH + 12 * S), A(dimCol, (int)(235 * alpha)), "0 cps");
    }

    // ---------------- ribbon (thin accent line along the top)
    if (hs.ribbon) {
        float rw = 300 * S, rh = 3 * S, rad = 1.5f * S;
        float x = (W - rw) * 0.5f, y = 8 * S;
        float ph = (float)(std::sin(tsec * 1.4) * 0.5 + 0.5);
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + rw, y + rh), A(T.white, 24), rad);
        float fill = 0.25f + 0.5f * ph + 0.25f * lk.flow / 100.f;
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + rw * std::min(1.f, fill), y + rh), T.accent, rad);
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
                }
            }
        }
    }

    U = nullptr;
    ImGui::End();
}
