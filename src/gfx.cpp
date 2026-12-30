// Direct3D 11 renderer: composition swap chain (DComp) with an hwnd fallback,
// the original background shader (FX 1..14, default 8 = infinity), ImGui draw, PNG capture.
#include "app.h"
#include "shaders_embed.h"
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <dcomp.h>
#include <wincodec.h>
#include <cstdio>
#include <cstring>
#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

namespace {
struct BgCB {
    float centre[2];
    float scale, time;
    float mouse[2];
    float level, pixel;
    float accent[4];
    float ripple[4];
};

const char* kBgVS =
    "struct O { float4 pos : SV_Position; };\n"
    "O main(uint id : SV_VertexID) { float2 uv = float2((id << 1) & 2, id & 2); O o; o.pos = float4(uv.x * 2 - 1, 1 - uv.y * 2, 0, 1); return o; }\n";
}

struct Gfx {
    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    IDXGISwapChain1* sc = nullptr;
    IDCompositionDevice* dcomp = nullptr;
    IDCompositionTarget* target = nullptr;
    IDCompositionVisual* visual = nullptr;
    bool composed = false;
    bool offscreen = false;
    bool platform = false;   // ImGui Win32 backend active
    int w = 0, h = 0;
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11Texture2D* offTex = nullptr;
    ID3D11Texture2D* staging = nullptr;

    ID3D11VertexShader* bgVS = nullptr;
    ID3D11PixelShader* bgPS[16] = {};
    ID3D11Buffer* bgCB = nullptr;
    ID3D11BlendState* blendOpaque = nullptr;
    ID3D11RasterizerState* raster = nullptr;
    ID3D11DepthStencilState* dss = nullptr;

    double lastT = 0;
    float bgTime = 0;
    float uiScale = 1.0f;
    UINT lastErr = 0;
};

UINT gfx_last_error() { return 0; }

static bool make_device(Gfx* g, bool warp) {
    D3D_FEATURE_LEVEL fl{};
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    HRESULT hr = D3D11CreateDevice(nullptr, warp ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
                                   nullptr, 0, D3D11_SDK_VERSION, &g->dev, &fl, &g->ctx);
    g->lastErr = (UINT)hr;
    return SUCCEEDED(hr) && g->dev && g->ctx;
}

static void make_states(Gfx* g) {
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].BlendEnable = FALSE;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    g->dev->CreateBlendState(&bd, &g->blendOpaque);

    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE; rd.DepthClipEnable = FALSE; rd.ScissorEnable = FALSE;
    g->dev->CreateRasterizerState(&rd, &g->raster);

    D3D11_DEPTH_STENCIL_DESC ds{};
    ds.DepthEnable = FALSE; ds.StencilEnable = FALSE;
    g->dev->CreateDepthStencilState(&ds, &g->dss);
}

static bool make_rtv(Gfx* g) {
    ID3D11Texture2D* back = nullptr;
    HRESULT hr = g->sc->GetBuffer(0, IID_PPV_ARGS(&back));
    if (FAILED(hr) || !back) { g->lastErr = (UINT)hr; return false; }
    hr = g->dev->CreateRenderTargetView(back, nullptr, &g->rtv);
    back->Release();
    g->lastErr = (UINT)hr;
    return SUCCEEDED(hr);
}

static void make_bg_objects(Gfx* g) {
    if (!g->bgVS) {
        ID3DBlob* blob = nullptr; ID3DBlob* err = nullptr;
        if (SUCCEEDED(D3DCompile(kBgVS, strlen(kBgVS), "bg_vs", nullptr, nullptr, "main", "vs_5_0", 0, 0, &blob, &err))) {
            g->dev->CreateVertexShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, &g->bgVS);
            blob->Release();
        }
        if (err) err->Release();
    }
    if (!g->bgCB) {
        D3D11_BUFFER_DESC cb{};
        cb.ByteWidth = sizeof(BgCB); cb.Usage = D3D11_USAGE_DYNAMIC; cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        cb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        g->dev->CreateBuffer(&cb, nullptr, &g->bgCB);
    }
}

static ID3D11PixelShader* bg_ps(Gfx* g, int effect) {
    if (effect < 0 || effect > 15) effect = 8;
    if (g->bgPS[effect]) return g->bgPS[effect];
    if (!g->bgVS) return nullptr;
    char fx[8]; snprintf(fx, sizeof(fx), "%d", effect);
    D3D_SHADER_MACRO macros[2] = { { "FX", fx }, { nullptr, nullptr } };
    ID3DBlob* blob = nullptr; ID3DBlob* err = nullptr;
    HRESULT hr = D3DCompile(kShader_background, strlen(kShader_background), "background.hlsl", macros, nullptr, "main", "ps_5_0",
                            D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &blob, &err);
    g->lastErr = (UINT)hr;
    if (err) err->Release();
    if (FAILED(hr) || !blob) return nullptr;
    ID3D11PixelShader* ps = nullptr;
    g->dev->CreatePixelShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, &ps);
    blob->Release();
    g->bgPS[effect] = ps;
    return ps;
}

void gfx_draw_background(Gfx* g, const float accent[3], int effect, float time, float level, float speed, int w, int h, float mouseX, float mouseY) {
    (void)speed;
    if (!g || !g->dev || !g->ctx || !g->rtv) return;
    make_bg_objects(g);
    ID3D11PixelShader* ps = bg_ps(g, effect);
    if (!g->bgVS || !ps || !g->bgCB) return;

    BgCB cb{};
    cb.centre[0] = w * 0.5f; cb.centre[1] = h * 0.5f;
    cb.scale = (h > w ? (float)h : (float)w) * 0.66f;
    cb.time = time;
    cb.mouse[0] = mouseX; cb.mouse[1] = mouseY;
    cb.level = level;
    cb.pixel = 1.0f / cb.scale * 1.35f;
    cb.accent[0] = accent[0]; cb.accent[1] = accent[1]; cb.accent[2] = accent[2]; cb.accent[3] = 1.0f;
    cb.ripple[0] = 0; cb.ripple[1] = 0; cb.ripple[2] = 1e6f; cb.ripple[3] = 0;

    D3D11_MAPPED_SUBRESOURCE map{};
    if (SUCCEEDED(g->ctx->Map(g->bgCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &map))) {
        memcpy(map.pData, &cb, sizeof(cb));
        g->ctx->Unmap(g->bgCB, 0);
    }

    D3D11_VIEWPORT vp{ 0, 0, (float)w, (float)h, 0, 1 };
    g->ctx->RSSetViewports(1, &vp);
    g->ctx->RSSetState(g->raster);
    g->ctx->OMSetDepthStencilState(g->dss, 0);
    float blend[4] = { 0, 0, 0, 0 };
    g->ctx->OMSetBlendState(g->blendOpaque, blend, 0xFFFFFFFF);
    g->ctx->IASetInputLayout(nullptr);
    g->ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g->ctx->VSSetShader(g->bgVS, nullptr, 0);
    g->ctx->PSSetShader(ps, nullptr, 0);
    ID3D11Buffer* cbs[1] = { g->bgCB };
    g->ctx->VSSetConstantBuffers(0, 1, cbs);
    g->ctx->PSSetConstantBuffers(0, 1, cbs);
    g->ctx->Draw(3, 0);
}

bool gfx_init(Gfx*& out, HWND hwnd, int w, int h, bool headless, std::string* err) {
    out = nullptr;
    Gfx* g = new Gfx();
    g->w = w; g->h = h; g->offscreen = headless;
    if (!make_device(g, false) && !make_device(g, true)) {
        if (err) *err = "Could not start Direct3D 11.";
        delete g; return false;
    }
    make_states(g);

    if (headless) {
        D3D11_TEXTURE2D_DESC td{};
        td.Width = w; td.Height = h; td.MipLevels = 1; td.ArraySize = 1; td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        td.SampleDesc.Count = 1; td.Usage = D3D11_USAGE_DEFAULT; td.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(g->dev->CreateTexture2D(&td, nullptr, &g->offTex))) { if (err) *err = "Could not create the offscreen target."; delete g; return false; }
        g->dev->CreateRenderTargetView(g->offTex, nullptr, &g->rtv);
        D3D11_TEXTURE2D_DESC sd = td; sd.Usage = D3D11_USAGE_STAGING; sd.BindFlags = 0; sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        g->dev->CreateTexture2D(&sd, nullptr, &g->staging);
        ImGui::CreateContext();
        ImGui_ImplDX11_Init(g->dev, g->ctx);
        g->platform = false;
        out = g;
        return true;
    }

    // swap chain: composition + DComp first, hwnd swap chain as fallback
    IDXGIDevice* dxgiDev = nullptr;
    IDXGIAdapter* adapter = nullptr;
    IDXGIFactory2* factory = nullptr;
    if (SUCCEEDED(g->dev->QueryInterface(IID_PPV_ARGS(&dxgiDev)))) {
        if (SUCCEEDED(dxgiDev->GetAdapter(&adapter))) {
            adapter->GetParent(IID_PPV_ARGS(&factory));
        }
    }
    DXGI_SWAP_CHAIN_DESC1 sd{};
    sd.Width = w; sd.Height = h; sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM; sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.BufferCount = 2; sd.Scaling = DXGI_SCALING_STRETCH;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL; sd.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;

    if (factory && SUCCEEDED(factory->CreateSwapChainForComposition(g->dev, &sd, nullptr, &g->sc))) {
        if (dxgiDev && SUCCEEDED(DCompositionCreateDevice(dxgiDev, IID_PPV_ARGS(&g->dcomp)))) {
            if (SUCCEEDED(g->dcomp->CreateTargetForHwnd(hwnd, TRUE, &g->target)) &&
                SUCCEEDED(g->dcomp->CreateVisual(&g->visual)) &&
                SUCCEEDED(g->visual->SetContent(g->sc)) &&
                SUCCEEDED(g->target->SetRoot(g->visual)) &&
                SUCCEEDED(g->dcomp->Commit())) {
                g->composed = true;
            }
        }
        if (!g->composed && g->sc) { g->sc->Release(); g->sc = nullptr; }
    }
    if (!g->sc && factory) {
        DXGI_SWAP_CHAIN_DESC1 hd = sd;
        hd.AlphaMode = DXGI_ALPHA_MODE_IGNORE; hd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        factory->CreateSwapChainForHwnd(g->dev, hwnd, &hd, nullptr, nullptr, &g->sc);
    }
    if (factory) factory->Release();
    if (adapter) adapter->Release();
    if (dxgiDev) dxgiDev->Release();
    if (!g->sc) { if (err) *err = "Could not create the swap chain."; delete g; return false; }
    if (!make_rtv(g)) { if (err) *err = "Could not create the render target."; delete g; return false; }

    ImGui::CreateContext();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g->dev, g->ctx);
    g->platform = true;
    out = g;
    return true;
}

Gfx* gfx_create_offscreen(int w, int h) {
    Gfx* g = nullptr;
    std::string err;
    if (!gfx_init(g, nullptr, w, h, true, &err)) return nullptr;
    return g;
}

void gfx_destroy_offscreen(Gfx* g) { gfx_shutdown(g); }

void gfx_shutdown(Gfx* g) {
    if (!g) return;
    if (ImGui::GetCurrentContext()) {
        ImGui_ImplDX11_Shutdown();
        if (g->platform) ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
    if (g->rtv) g->rtv->Release();
    if (g->offTex) g->offTex->Release();
    if (g->staging) g->staging->Release();
    if (g->sc) g->sc->Release();
    if (g->visual) g->visual->Release();
    if (g->target) g->target->Release();
    if (g->dcomp) g->dcomp->Release();
    if (g->bgVS) g->bgVS->Release();
    for (auto* p : g->bgPS) if (p) p->Release();
    if (g->bgCB) g->bgCB->Release();
    if (g->blendOpaque) g->blendOpaque->Release();
    if (g->raster) g->raster->Release();
    if (g->dss) g->dss->Release();
    if (g->ctx) g->ctx->Release();
    if (g->dev) g->dev->Release();
    delete g;
}

void gfx_resize(Gfx* g, int w, int h) {
    if (!g || w <= 0 || h <= 0) return;
    if (g->w == w && g->h == h) return;
    g->w = w; g->h = h;
    if (g->offscreen) return;
    if (g->rtv) { g->rtv->Release(); g->rtv = nullptr; }
    if (g->sc) {
        g->sc->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0);
        make_rtv(g);
    }
}

bool gfx_composed(Gfx* g) { return g && g->composed; }
void gfx_set_ui_scale(Gfx* g, float s) { if (g) g->uiScale = s; }

void gfx_ui_frame_begin(Gfx* g, int w, int h) {
    if (!g) return;
    if (g->platform) ImGui_ImplWin32_NewFrame();
    else {
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2((float)w, (float)h);
        io.DeltaTime = 1.0f / 60.0f;
        io.MousePos = ImVec2(-FLT_MAX, -FLT_MAX);
    }
    ImGui_ImplDX11_NewFrame();
    ImGui::NewFrame();
}

void gfx_frame(Gfx* g, App& app, bool drawBackground, float bgLevel) {
    if (!g || !g->ctx || !g->rtv) return;
    ID3D11RenderTargetView* rt = g->rtv;
    g->ctx->OMSetRenderTargets(1, &rt, nullptr);
    float clear[4] = { 0.0f, 0.0f, 0.0f, drawBackground ? 1.0f : 0.0f };
    g->ctx->ClearRenderTargetView(g->rtv, clear);
    D3D11_VIEWPORT vp{ 0, 0, (float)g->w, (float)g->h, 0, 1 };
    g->ctx->RSSetViewports(1, &vp);

    double now = engine_now_ms();
    float dt = g->lastT > 0 ? (float)((now - g->lastT) / 1000.0) : 0.016f;
    g->lastT = now;
    if (dt > 0.1f) dt = 0.1f;

    if (drawBackground) {
        float speed = app.cfg.reducedMotion ? 0.0f : app.cfg.effectSpeed / 100.0f;
        g->bgTime += dt * speed * 0.9f;
        ImGuiIO& io = ImGui::GetIO();
        float mx = io.MousePos.x, my = io.MousePos.y;
        if (mx <= -1e6f) { mx = 0; my = -10000; }
        float lvl = bgLevel * (0.30f + 0.70f * app.cfg.effectLevel / 100.0f);
        gfx_draw_background(g, app.cfg.accent, app.cfg.effect, g->bgTime, lvl * 2.1f, speed, g->w, g->h, mx, my);
    }
    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void gfx_present(Gfx* g) {
    if (!g || !g->sc) return;
    g->sc->Present(1, 0);
}

bool gfx_capture(Gfx* g, const std::wstring& pngPath) {
    if (!g || !g->offscreen || !g->staging || !g->offTex) return false;
    g->ctx->CopyResource(g->staging, g->offTex);
    D3D11_MAPPED_SUBRESOURCE map{};
    if (FAILED(g->ctx->Map(g->staging, 0, D3D11_MAP_READ, 0, &map))) return false;
    int w = g->w, h = g->h;
    bool ok = false;
    IWICImagingFactory* fac = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&fac)))) {
        IWICStream* stream = nullptr;
        IWICBitmapEncoder* enc = nullptr;
        IWICBitmapFrameEncode* frame = nullptr;
        if (SUCCEEDED(fac->CreateStream(&stream)) &&
            SUCCEEDED(stream->InitializeFromFilename(pngPath.c_str(), GENERIC_WRITE)) &&
            SUCCEEDED(fac->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc)) &&
            SUCCEEDED(enc->Initialize(stream, WICBitmapEncoderNoCache)) &&
            SUCCEEDED(enc->CreateNewFrame(&frame, nullptr)) &&
            SUCCEEDED(frame->Initialize(nullptr)) &&
            SUCCEEDED(frame->SetSize((UINT)w, (UINT)h))) {
            WICPixelFormatGUID pf = GUID_WICPixelFormat32bppBGRA;
            frame->SetPixelFormat(&pf);
            if (SUCCEEDED(frame->WritePixels((UINT)h, map.RowPitch, map.RowPitch * (UINT)h, (BYTE*)map.pData)) &&
                SUCCEEDED(frame->Commit()) && SUCCEEDED(enc->Commit())) ok = true;
        }
        if (frame) frame->Release();
        if (enc) enc->Release();
        if (stream) stream->Release();
        fac->Release();
    }
    g->ctx->Unmap(g->staging, 0);
    return ok;
}
