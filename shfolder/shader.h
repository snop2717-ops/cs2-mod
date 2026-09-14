#pragma once
#include "pch.h"

inline QAngle g_prevAngles = { 0.f, 0.f, 0.f };
inline float g_motionAmount = 0.0f;

struct D3D11Shaders
{
    ID3D11VertexShader* SHADERVS = nullptr;
    ID3D11PixelShader* SHADERPS = nullptr;
    ID3D11Buffer* SHADERCB = nullptr;
    ID3D11ShaderResourceView* SHADERSRV = nullptr;
    ID3D11RenderTargetView* SHADERRTV = nullptr;
    ID3D11SamplerState* SHADERSampler = nullptr;
    ID3D11Texture2D* SHADERTex = nullptr;
};

class Shader
{
public:
    template <typename CONSTANTS>
    void CreateShader(const char* PS, const char* VS, ID3D11Device * dev, ID3D11DeviceContext * ctx, IDXGISwapChain * swap)
  {
        D3D11Shaders SHADERS;

            ID3DBlob* vsBlob = nullptr;
            ID3DBlob* psBlob = nullptr;
            ID3DBlob* errorBlob = nullptr;
            HRESULT hr;
            
            // ===== Vertex Shader =====
            hr = D3DCompile(VS, strlen(VS), nullptr, nullptr, nullptr,
                            "main", "vs_5_0", 0, 0, &vsBlob, &errorBlob);

            dev->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &SHADERS.SHADERVS);
            vsBlob->Release();

            // ===== Motion Blur =====
            hr = D3DCompile(PS, strlen(PS), nullptr, nullptr, nullptr,
                            "main", "ps_5_0", 0, 0, &psBlob, &errorBlob);

            dev->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &SHADERS.SHADERPS);
            psBlob->Release();

            // Sampler
            D3D11_SAMPLER_DESC sampDesc = {};
            sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
            sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
            sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
            sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
            sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
            sampDesc.MinLOD = 0;
            sampDesc.MaxLOD = D3D11_FLOAT32_MAX;
            dev->CreateSamplerState(&sampDesc, &SHADERS.SHADERSampler);

            // Constant buffer
            D3D11_BUFFER_DESC cbDesc = {};
            cbDesc.ByteWidth = sizeof(CONSTANTS);
            cbDesc.Usage = D3D11_USAGE_DYNAMIC;
            cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
            cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
            dev->CreateBuffer(&cbDesc, nullptr, &SHADERS.SHADERCB);

            // Intermediate texture
            DXGI_SWAP_CHAIN_DESC scDesc = {};
            swap->GetDesc(&scDesc);

            D3D11_TEXTURE2D_DESC texDesc = {};
            texDesc.Width = scDesc.BufferDesc.Width;
            texDesc.Height = scDesc.BufferDesc.Height;
            texDesc.MipLevels = 1;
            texDesc.ArraySize = 1;
            texDesc.Format = scDesc.BufferDesc.Format;
            texDesc.SampleDesc.Count = 1;
            texDesc.Usage = D3D11_USAGE_DEFAULT;
            texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;

            dev->CreateTexture2D(&texDesc, nullptr, &SHADERS.SHADERTex);
            dev->CreateShaderResourceView(SHADERS.SHADERTex, nullptr, &SHADERS.SHADERSRV);
            dev->CreateRenderTargetView(SHADERS.SHADERTex, nullptr, &SHADERS.SHADERRTV);

            g_Shaders.push_back(SHADERS);

    }

  public:
    std::vector<D3D11Shaders> g_Shaders;

};

namespace shaders
{

    class MotionBlur
    {
     public:
        struct PPConstants
        {
            float strength;
            float motionAmount;
            float direction[2];
            float resolution[2];
            float pad[2]; // ← padding to make size 32 bytes
        };

        void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(g_MotionBlurPS, g_FullscreenVS, dev, ctx, swap);
        }
        void Update(ID3D11DeviceContext* d3d11Context, IDXGISwapChain* pSwapChain, ID3D11RenderTargetView* renderTargetView)
        {
            for (auto& shader : m_shader.g_Shaders)
            {
                if (shader.SHADERVS && shader.SHADERPS)
                {
                    ID3D11Texture2D* backBuffer = nullptr;
                    if (SUCCEEDED(pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer)))
                    {
                        // 1. Copy current frame into our intermediate texture
                        d3d11Context->CopyResource(shader.SHADERTex, backBuffer);

                        // 2. Update constants
                        D3D11_MAPPED_SUBRESOURCE mapped = {};
                        if (SUCCEEDED(d3d11Context->Map(shader.SHADERCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
                        {
                            QAngle& currentAngles = *reinterpret_cast<QAngle*>(
                                cs2_sdk::offsets::clientBase + cs2_dumper::offsets::client_dll::dwViewAngles);

                            float deltaYaw = currentAngles.y - g_prevAngles.y;
                            float deltaPitch = currentAngles.x - g_prevAngles.x;

                            // Normalize yaw wrap
                            if (deltaYaw > 180.0f) deltaYaw -= 360.0f;
                            if (deltaYaw < -180.0f) deltaYaw += 360.0f;

                            float absYaw = fabsf(deltaYaw);
                            float absPitch = fabsf(deltaPitch);

                            g_motionAmount = (absYaw + absPitch) * 0.22f;

                            // Direction of movement (important!)
                            Vector moveDir = { 0.0f, 0.0f };
                            if (g_motionAmount > 0.f)
                            {
                                moveDir.x = deltaYaw;    // left/right
                                moveDir.y = -deltaPitch; // up/down (inverted because of screen space)

                                // Normalize
                                float len = sqrtf(moveDir.x * moveDir.x + moveDir.y * moveDir.y);
                                if (len > 0.f)
                                {
                                    moveDir.x /= len;
                                    moveDir.y /= len;
                                }
                            }

                            g_prevAngles = currentAngles;

                            PPConstants* cb = (PPConstants*)mapped.pData;

                            DXGI_SWAP_CHAIN_DESC desc{};
                            pSwapChain->GetDesc(&desc);

                            cb->strength = 1.f;
                            cb->motionAmount = g_motionAmount;
                            cb->direction[0] = moveDir.x;
                            cb->direction[1] = moveDir.y;
                            cb->resolution[0] = (float)desc.BufferDesc.Width;
                            cb->resolution[1] = (float)desc.BufferDesc.Height;

                            d3d11Context->Unmap(shader.SHADERCB, 0);
                        }

                        // 3. Set pipeline – sample from intermediate, draw to real backbuffer
                        d3d11Context->VSSetShader(shader.SHADERVS, nullptr, 0);
                        d3d11Context->PSSetShader(shader.SHADERPS, nullptr, 0);
                        d3d11Context->PSSetShaderResources(0, 1, &shader.SHADERSRV); // ← intermediate
                        d3d11Context->PSSetSamplers(0, 1, &shader.SHADERSampler);
                        d3d11Context->PSSetConstantBuffers(0, 1, &shader.SHADERCB);
                        d3d11Context->IASetInputLayout(nullptr);
                        d3d11Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

                        d3d11Context->OMSetRenderTargets(1, &renderTargetView, nullptr);
                        d3d11Context->Draw(3, 0);

                        // 4. Unbind
                        ID3D11ShaderResourceView* nullSRV = nullptr;
                        d3d11Context->PSSetShaderResources(0, 1, &nullSRV);

                        backBuffer->Release();
                    }
                }
            }
        }
            
    public:
        Shader m_shader;
    };

    class Bloom
    {
      public:
        struct BrightConstants
        {
            float threshold; // luminance cutoff, e.g. 0.8
            float knee;      // soft-knee width, e.g. 0.2
            float intensity; // pre-multiply on the bright-pass, usually 1.0
            float pad0;
        };

        struct BlurConstants
        {
            float texelSize[2];  // 1.0f / resolution.x, 1.0f / resolution.y
            float bloomStrength; // overall bloom mix, e.g. 0.6
            float time;
            //float pad0;          // 16 bytes total
        };

        // Tunables exposed to the app (e.g. via ImGui)
        float threshold = 0.5f;
        float knee = 0.16f;
        float brightIntensity = 1.0f;
        float bloomStrength = 1.0f;

        void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
        {
            // Index 0 = Bright extract
            m_shader.CreateShader<BrightConstants>(shaders::g_BloomBrightPS, shaders::g_FullscreenVS, dev, ctx, swap);
            // Index 1 = Blur + Combine
            m_shader.CreateShader<BlurConstants>(shaders::g_BloomBlurPS, shaders::g_FullscreenVS, dev, ctx, swap);
        }

        void Update(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* pSwapChain, ID3D11RenderTargetView* renderTargetView)
        {
            ID3D11Texture2D* backBuffer = nullptr;
            if (!SUCCEEDED(pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer)))
                return;

            // Grab resolution from the backbuffer so blur radius is resolution-independent
            D3D11_TEXTURE2D_DESC desc = {};
            backBuffer->GetDesc(&desc);

            // Temporary SRV of the real backbuffer (input to pass 1 and pass 2)
            ID3D11ShaderResourceView* backSRV = nullptr;
            dev->CreateShaderResourceView(backBuffer, nullptr, &backSRV);

            // ---- Update bright-pass constants ----
            D3D11_MAPPED_SUBRESOURCE mapped = {};
            if (SUCCEEDED(ctx->Map(m_shader.g_Shaders[0].SHADERCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
            {
                BrightConstants* cb = (BrightConstants*)mapped.pData;
                cb->threshold = threshold;
                cb->knee = knee;
                cb->intensity = brightIntensity;
                cb->pad0 = 0.0f;
                ctx->Unmap(m_shader.g_Shaders[0].SHADERCB, 0);
            }

            // ---- Update blur+combine constants ----
            if (SUCCEEDED(ctx->Map(m_shader.g_Shaders[1].SHADERCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
            {
                BlurConstants* cb = (BlurConstants*)mapped.pData;
                cb->texelSize[0] = 1.0f / (float)desc.Width;
                cb->texelSize[1] = 1.0f / (float)desc.Height;
                cb->bloomStrength = bloomStrength;
                uintptr_t& globalvars = *(uintptr_t*)(cs2_sdk::offsets::clientBase + cs2_dumper::offsets::client_dll::dwGlobalVars);

                float& currentTime = *(float*)(globalvars + 0x30);
                cb->time = currentTime;

                ctx->Unmap(m_shader.g_Shaders[1].SHADERCB, 0);
            }

            // Common states
            ctx->VSSetShader(m_shader.g_Shaders[0].SHADERVS, nullptr, 0);
            ctx->PSSetSamplers(0, 1, &m_shader.g_Shaders[0].SHADERSampler);
            ctx->IASetInputLayout(nullptr);
            ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

            // ========== PASS 1: Bright extract -> intermediate ==========
            ctx->OMSetRenderTargets(1, &m_shader.g_Shaders[0].SHADERRTV, nullptr);
            ctx->PSSetShader(m_shader.g_Shaders[0].SHADERPS, nullptr, 0);
            ctx->PSSetConstantBuffers(0, 1, &m_shader.g_Shaders[0].SHADERCB);
            ctx->PSSetShaderResources(0, 1, &backSRV);
            ctx->Draw(3, 0);

            // ========== PASS 2: Blur + Combine -> real backbuffer ==========
            ctx->OMSetRenderTargets(1, &renderTargetView, nullptr);
            ctx->PSSetShader(m_shader.g_Shaders[1].SHADERPS, nullptr, 0);
            ctx->PSSetConstantBuffers(0, 1, &m_shader.g_Shaders[1].SHADERCB);

            ID3D11ShaderResourceView* srvs[2] = { backSRV, m_shader.g_Shaders[0].SHADERSRV };
            ctx->PSSetShaderResources(0, 2, srvs);
            ctx->Draw(3, 0);

            // Cleanup
            ID3D11ShaderResourceView* nullSRVs[2] = { nullptr, nullptr };
            ctx->PSSetShaderResources(0, 2, nullSRVs);

            if (backSRV) backSRV->Release();
            backBuffer->Release();
        }

      public:
        Shader m_shader;
    };
    class Retro
    {
      public:
        struct PPConstants
        {
            float resolution[2];
            float time;
            float intensity;
        };

        // Tunables
        float intensity = 1.0f;

        void Init(
            ID3D11Device* dev,
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(
                g_RetroPS,
                g_FullscreenVS,
                dev,
                ctx,
                swap);
        }

        void Update(
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* pSwapChain,
            ID3D11RenderTargetView* renderTargetView)
        {
            for (auto& shader : m_shader.g_Shaders)
            {
                if (!shader.SHADERVS || !shader.SHADERPS)
                    continue;

                ID3D11Texture2D* backBuffer = nullptr;

                if (FAILED(
                        pSwapChain->GetBuffer(
                            0,
                            __uuidof(ID3D11Texture2D),
                            (void**)&backBuffer)))
                {
                    continue;
                }

                // ------------------------------------------------
                // Copy current frame into intermediate texture
                // ------------------------------------------------

                ctx->CopyResource(
                    shader.SHADERTex,
                    backBuffer);

                // ------------------------------------------------
                // Get resolution
                // ------------------------------------------------

                D3D11_TEXTURE2D_DESC desc{};
                backBuffer->GetDesc(&desc);

                // ------------------------------------------------
                // Update constant buffer
                // ------------------------------------------------

                D3D11_MAPPED_SUBRESOURCE mapped{};

                if (SUCCEEDED(
                        ctx->Map(
                            shader.SHADERCB,
                            0,
                            D3D11_MAP_WRITE_DISCARD,
                            0,
                            &mapped)))
                {
                    PPConstants* cb =
                        reinterpret_cast<PPConstants*>(mapped.pData);

                    cb->resolution[0] =
                        static_cast<float>(desc.Width);

                    cb->resolution[1] =
                        static_cast<float>(desc.Height);

                    uintptr_t& globalvars =
                        *(uintptr_t*)(cs2_sdk::offsets::clientBase +
                                      cs2_dumper::offsets::client_dll::dwGlobalVars);

                    float& currentTime =
                        *(float*)(globalvars + 0x30);

                    cb->time = currentTime;
                    cb->intensity = intensity;

                    ctx->Unmap(
                        shader.SHADERCB,
                        0);
                }

                // ------------------------------------------------
                // Bind shader
                // ------------------------------------------------

                ctx->VSSetShader(
                    shader.SHADERVS,
                    nullptr,
                    0);

                ctx->PSSetShader(
                    shader.SHADERPS,
                    nullptr,
                    0);

                ctx->PSSetShaderResources(
                    0,
                    1,
                    &shader.SHADERSRV);

                ctx->PSSetSamplers(
                    0,
                    1,
                    &shader.SHADERSampler);

                ctx->PSSetConstantBuffers(
                    0,
                    1,
                    &shader.SHADERCB);

                ctx->IASetInputLayout(nullptr);

                ctx->IASetPrimitiveTopology(
                    D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

                // ------------------------------------------------
                // Render to actual backbuffer
                // ------------------------------------------------

                ctx->OMSetRenderTargets(
                    1,
                    &renderTargetView,
                    nullptr);

                ctx->Draw(3, 0);

                // ------------------------------------------------
                // Unbind SRV
                // ------------------------------------------------

                ID3D11ShaderResourceView* nullSRV = nullptr;

                ctx->PSSetShaderResources(
                    0,
                    1,
                    &nullSRV);

                backBuffer->Release();
            }
        }

      public:
        Shader m_shader;
    };

    class DeepDream
    {
      public:
        struct PPConstants
        {
            float resolution[2];
            float time;
            float intensity;

            float zoom;
            float saturation;
            float distortion;
            float pad0;
        };

        // Tunables
        float intensity = 0.65f;
        float zoom = 0.5f;
        float saturation = 1.25f;
        float distortion = 1.0f;

        void Init(
            ID3D11Device* dev,
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(
                g_DeepDreamPS,
                g_FullscreenVS,
                dev,
                ctx,
                swap);
        }

        void Update(
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* pSwapChain,
            ID3D11RenderTargetView* renderTargetView)
        {
            for (auto& shader : m_shader.g_Shaders)
            {
                if (!shader.SHADERVS || !shader.SHADERPS)
                    continue;

                ID3D11Texture2D* backBuffer = nullptr;

                if (FAILED(
                        pSwapChain->GetBuffer(
                            0,
                            __uuidof(ID3D11Texture2D),
                            (void**)&backBuffer)))
                {
                    continue;
                }

                // Copy current frame into our intermediate texture.
                ctx->CopyResource(
                    shader.SHADERTex,
                    backBuffer);

                // Backbuffer resolution.
                D3D11_TEXTURE2D_DESC desc{};
                backBuffer->GetDesc(&desc);

                // Update constants.
                D3D11_MAPPED_SUBRESOURCE mapped{};

                if (SUCCEEDED(
                        ctx->Map(
                            shader.SHADERCB,
                            0,
                            D3D11_MAP_WRITE_DISCARD,
                            0,
                            &mapped)))
                {
                    PPConstants* cb =
                        reinterpret_cast<PPConstants*>(
                            mapped.pData);

                    cb->resolution[0] =
                        static_cast<float>(desc.Width);

                    cb->resolution[1] =
                        static_cast<float>(desc.Height);

                    uintptr_t& globalvars =
                        *(uintptr_t*)(cs2_sdk::offsets::clientBase +
                                      cs2_dumper::offsets::client_dll::dwGlobalVars);

                    float& currentTime =
                        *(float*)(globalvars + 0x30);

                    cb->time = currentTime;
                    cb->intensity = intensity;
                    cb->zoom = zoom;
                    cb->saturation = saturation;
                    cb->distortion = distortion;
                    cb->pad0 = 0.0f;

                    ctx->Unmap(
                        shader.SHADERCB,
                        0);
                }

                // Bind shaders.
                ctx->VSSetShader(
                    shader.SHADERVS,
                    nullptr,
                    0);

                ctx->PSSetShader(
                    shader.SHADERPS,
                    nullptr,
                    0);

                ctx->PSSetShaderResources(
                    0,
                    1,
                    &shader.SHADERSRV);

                ctx->PSSetSamplers(
                    0,
                    1,
                    &shader.SHADERSampler);

                ctx->PSSetConstantBuffers(
                    0,
                    1,
                    &shader.SHADERCB);

                ctx->IASetInputLayout(nullptr);

                ctx->IASetPrimitiveTopology(
                    D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

                // Draw to actual backbuffer.
                ctx->OMSetRenderTargets(
                    1,
                    &renderTargetView,
                    nullptr);

                ctx->Draw(3, 0);

                // Unbind SRV.
                ID3D11ShaderResourceView* nullSRV = nullptr;

                ctx->PSSetShaderResources(
                    0,
                    1,
                    &nullSRV);

                backBuffer->Release();
            }
        }

      public:
        Shader m_shader;
    };
    class Posterize
    {
      public:
        struct PPConstants
        {
            float levels;
            float intensity;
            float dither;
            float pad0;
        };

        float levels = 6.0f;
        float intensity = 1.0f;
        float dither = 0.0f;

        void Init(
            ID3D11Device* dev,
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(
                g_PosterizePS,
                g_FullscreenVS,
                dev,
                ctx,
                swap);
        }

        void Update(
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* pSwapChain,
            ID3D11RenderTargetView* renderTargetView)
        {
            for (auto& shader : m_shader.g_Shaders)
            {
                if (!shader.SHADERVS ||
                    !shader.SHADERPS)
                    continue;

                ID3D11Texture2D* backBuffer = nullptr;

                if (FAILED(
                        pSwapChain->GetBuffer(
                            0,
                            __uuidof(ID3D11Texture2D),
                            (void**)&backBuffer)))
                {
                    continue;
                }

                // Copy backbuffer to our input texture.
                ctx->CopyResource(
                    shader.SHADERTex,
                    backBuffer);

                // Update constants.
                D3D11_MAPPED_SUBRESOURCE mapped{};

                if (SUCCEEDED(
                        ctx->Map(
                            shader.SHADERCB,
                            0,
                            D3D11_MAP_WRITE_DISCARD,
                            0,
                            &mapped)))
                {
                    PPConstants* cb =
                        reinterpret_cast<PPConstants*>(
                            mapped.pData);

                    cb->levels = levels;
                    cb->intensity = intensity;
                    cb->dither = dither;
                    cb->pad0 = 0.0f;

                    ctx->Unmap(
                        shader.SHADERCB,
                        0);
                }

                // Bind.
                ctx->VSSetShader(
                    shader.SHADERVS,
                    nullptr,
                    0);

                ctx->PSSetShader(
                    shader.SHADERPS,
                    nullptr,
                    0);

                ctx->PSSetShaderResources(
                    0,
                    1,
                    &shader.SHADERSRV);

                ctx->PSSetSamplers(
                    0,
                    1,
                    &shader.SHADERSampler);

                ctx->PSSetConstantBuffers(
                    0,
                    1,
                    &shader.SHADERCB);

                ctx->IASetInputLayout(nullptr);

                ctx->IASetPrimitiveTopology(
                    D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

                ctx->OMSetRenderTargets(
                    1,
                    &renderTargetView,
                    nullptr);

                ctx->Draw(3, 0);

                // Unbind SRV.
                ID3D11ShaderResourceView* nullSRV =
                    nullptr;

                ctx->PSSetShaderResources(
                    0,
                    1,
                    &nullSRV);

                backBuffer->Release();
            }
        }

        Shader m_shader;
    };
    class CRT
    {
      public:
        struct PPConstants
        {
            float curvature;
            float scanlineStrength;
            float chromaticAberration;
            float vignette;

            float resolutionX;
            float resolutionY;
            float brightness;
            float time;
        };

        float curvature = 0.22f;
        float scanlineStrength = 0.30f;
        float chromaticAberration = 0.004f;
        float vignette = 0.45f;
        float brightness = 1.05f;

        void Init(
            ID3D11Device* dev,
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(
                g_CRTPS,
                g_FullscreenVS,
                dev,
                ctx,
                swap);
        }

        void Update(
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* pSwapChain,
            ID3D11RenderTargetView* renderTargetView)
        {
            for (auto& shader : m_shader.g_Shaders)
            {
                if (!shader.SHADERVS ||
                    !shader.SHADERPS ||
                    !shader.SHADERTex ||
                    !shader.SHADERSRV)
                    continue;

                ID3D11Texture2D* backBuffer = nullptr;

                if (FAILED(pSwapChain->GetBuffer(
                        0,
                        __uuidof(ID3D11Texture2D),
                        (void**)&backBuffer)))
                {
                    continue;
                }

                // Copy current frame into shader texture
                ctx->CopyResource(
                    shader.SHADERTex,
                    backBuffer);

                D3D11_TEXTURE2D_DESC desc{};
                shader.SHADERTex->GetDesc(&desc);

                D3D11_MAPPED_SUBRESOURCE mapped{};

                if (SUCCEEDED(ctx->Map(
                        shader.SHADERCB,
                        0,
                        D3D11_MAP_WRITE_DISCARD,
                        0,
                        &mapped)))
                {
                    auto* cb =
                        reinterpret_cast<PPConstants*>(
                            mapped.pData);

                    cb->curvature =
                        curvature;

                    cb->scanlineStrength =
                        scanlineStrength;

                    cb->chromaticAberration =
                        chromaticAberration;

                    cb->vignette =
                        vignette;

                    cb->resolutionX =
                        static_cast<float>(desc.Width);

                    cb->resolutionY =
                        static_cast<float>(desc.Height);

                    cb->brightness =
                        brightness;

                    cb->time = 0.0f;

                    ctx->Unmap(
                        shader.SHADERCB,
                        0);
                }

                ctx->VSSetShader(
                    shader.SHADERVS,
                    nullptr,
                    0);

                ctx->PSSetShader(
                    shader.SHADERPS,
                    nullptr,
                    0);

                ctx->PSSetShaderResources(
                    0,
                    1,
                    &shader.SHADERSRV);

                ctx->PSSetSamplers(
                    0,
                    1,
                    &shader.SHADERSampler);

                ctx->PSSetConstantBuffers(
                    0,
                    1,
                    &shader.SHADERCB);

                ctx->IASetInputLayout(nullptr);

                ctx->IASetPrimitiveTopology(
                    D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

                ctx->OMSetRenderTargets(
                    1,
                    &renderTargetView,
                    nullptr);

                ctx->Draw(3, 0);

                // Unbind SRV before it can be used as a render target
                ID3D11ShaderResourceView* nullSRV = nullptr;

                ctx->PSSetShaderResources(
                    0,
                    1,
                    &nullSRV);

                backBuffer->Release();
            }
        }

        Shader m_shader;
    };
    class EdgeDetection
    {
      public:
        struct PPConstants
        {
            float resolutionX;
            float resolutionY;
            float edgeStrength;
            float threshold;
        };

        float edgeStrength = 1.0f;
        float threshold = 0.15f;

        void Init(
            ID3D11Device* dev,
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(
                g_EdgeDetectionPS,
                g_FullscreenVS,
                dev,
                ctx,
                swap);
        }

        void Update(
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* pSwapChain,
            ID3D11RenderTargetView* renderTargetView)
        {
            if (!ctx || !pSwapChain || !renderTargetView)
                return;

            for (auto& shader : m_shader.g_Shaders)
            {
                if (!shader.SHADERVS ||
                    !shader.SHADERPS ||
                    !shader.SHADERCB ||
                    !shader.SHADERTex ||
                    !shader.SHADERSRV ||
                    !shader.SHADERSampler)
                {
                    continue;
                }

                ID3D11Texture2D* backBuffer = nullptr;

                if (FAILED(pSwapChain->GetBuffer(
                        0,
                        IID_PPV_ARGS(&backBuffer))))
                {
                    continue;
                }

                D3D11_TEXTURE2D_DESC desc{};
                shader.SHADERTex->GetDesc(&desc);

                if (desc.Width == 0 ||
                    desc.Height == 0)
                {
                    backBuffer->Release();
                    continue;
                }

                ctx->CopyResource(
                    shader.SHADERTex,
                    backBuffer);

                D3D11_MAPPED_SUBRESOURCE mapped{};

                if (SUCCEEDED(ctx->Map(
                        shader.SHADERCB,
                        0,
                        D3D11_MAP_WRITE_DISCARD,
                        0,
                        &mapped)))
                {
                    auto* cb =
                        reinterpret_cast<PPConstants*>(
                            mapped.pData);

                    cb->resolutionX =
                        static_cast<float>(desc.Width);

                    cb->resolutionY =
                        static_cast<float>(desc.Height);

                    cb->edgeStrength =
                        edgeStrength;

                    cb->threshold =
                        threshold;

                    ctx->Unmap(
                        shader.SHADERCB,
                        0);
                }

                ctx->VSSetShader(
                    shader.SHADERVS,
                    nullptr,
                    0);

                ctx->PSSetShader(
                    shader.SHADERPS,
                    nullptr,
                    0);

                ctx->PSSetShaderResources(
                    0,
                    1,
                    &shader.SHADERSRV);

                ctx->PSSetSamplers(
                    0,
                    1,
                    &shader.SHADERSampler);

                ctx->PSSetConstantBuffers(
                    0,
                    1,
                    &shader.SHADERCB);

                ctx->IASetInputLayout(nullptr);

                ctx->IASetPrimitiveTopology(
                    D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

                ctx->OMSetRenderTargets(
                    1,
                    &renderTargetView,
                    nullptr);

                ctx->Draw(3, 0);

                ID3D11ShaderResourceView* nullSRV = nullptr;

                ctx->PSSetShaderResources(
                    0,
                    1,
                    &nullSRV);

                backBuffer->Release();
            }
        }

        Shader m_shader;
    };

    inline shaders::Retro retroshader;
    inline shaders::Bloom bloomshader;
    inline shaders::DeepDream deepdreamshader;
    inline shaders::Posterize posterizeshader;
    inline shaders::CRT crtshader;
    inline shaders::EdgeDetection edgedetectionshader;
}