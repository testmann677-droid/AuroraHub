// UI root: ImGui style, ui_init and the main ui_draw frame.
#include "ui_internal.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>

void ui_apply_style(App& app) {
    (void)app;
    ImGuiStyle& st = ImGui::GetStyle();
    ImGui::StyleColorsDark(&st);
    st.WindowPadding = ImVec2(0, 0);
    st.WindowBorderSize = 0;
    st.WindowRounding = 0;
    st.FrameBorderSize = 1;
    st.FrameRounding = 8;
    st.PopupRounding = 10;
    st.ScrollbarSize = 8;
    st.GrabMinSize = 8;
    st.AntiAliasedLines = true;
    st.AntiAliasedFill = true;
    st.CircleTessellationMaxError = 0.25f;
    st.Colors[ImGuiCol_PopupBg] = ImVec4(0.11f, 0.115f, 0.137f, 1.0f);
    st.Colors[ImGuiCol_Border] = ImVec4(0.18f, 0.19f, 0.22f, 1.0f);
    st.Colors[ImGuiCol_Text] = ImVec4(0.925f, 0.929f, 0.937f, 1.0f);
}

void ui_init(App& app) {
    gU = std::max(0.8f, std::min(1.5f, app.cfg.scale / 100.0f));
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    g_fonts.regular = load_res_font(101, 15.f * gU);
    g_fonts.medium = load_res_font(102, 15.f * gU);
    if (!g_fonts.regular) g_fonts.regular = io.Fonts->AddFontDefault();
    if (!g_fonts.medium) g_fonts.medium = g_fonts.regular;
    g_fonts.small = load_res_font(101, 12.5f * gU);
    if (!g_fonts.small) g_fonts.small = g_fonts.regular;
    g_fonts.smallMed = load_res_font(102, 12.5f * gU);
    if (!g_fonts.smallMed) g_fonts.smallMed = g_fonts.regular;
    g_fonts.serif = load_res_font(102, 17.f * gU);
    if (!g_fonts.serif) g_fonts.serif = g_fonts.medium;
    g_fonts.title = load_res_font(102, 24.f * gU);
    if (!g_fonts.title) g_fonts.title = g_fonts.medium;
    g_fonts.big = load_res_font(102, 31.f * gU);
    if (!g_fonts.big) g_fonts.big = g_fonts.medium;
    ui_apply_style(app);
    ui_theme_update(app);
}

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

bool ui_wants_mouse(const App& app) { return app.menuOpen && app.capturing < 0; }
