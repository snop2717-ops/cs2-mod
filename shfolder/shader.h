#pragma once
#include "pch.h"


inline QAngle g_prevAngles = { 0.f, 0.f, 0.f };
inline float g_motionAmount = 0.0f;

inline std::pair<std::vector<uint8_t>, std::string> ParseSignature2(const char* sig)
{
    std::vector<uint8_t> bytes;
    std::string mask;

    const char* ptr = sig;
    while (*ptr)
    {
        if (*ptr == ' ')
        {
            ptr++;
            continue;
        }
        if (*ptr == '?')
        {
            bytes.push_back(0);
            mask += '?';
            ptr += (*(ptr + 1) == '?' ? 2 : 1);
        }
        else
        {
            bytes.push_back((uint8_t)strtol(ptr, nullptr, 16));
            mask += 'x';
            ptr += 2;
        }
    }
    return { bytes, mask };
}

inline uintptr_t FindSignature2(const char* moduleName, const char* signature)
{
    HMODULE hModule = GetModuleHandleA(moduleName);
    if (!hModule)
        return 0;

    MODULEINFO modInfo{};
    if (!GetModuleInformation(
            GetCurrentProcess(), hModule, &modInfo, sizeof(modInfo)))
        return 0;

    auto [pattern, mask] = ParseSignature2(signature);

    const size_t patternLen = pattern.size();

    if (patternLen == 0 || mask.size() != patternLen ||
        patternLen > modInfo.SizeOfImage)
        return 0;

    const auto* start =
        reinterpret_cast<const uint8_t*>(hModule);

    const size_t imageSize = modInfo.SizeOfImage;
    const size_t lastOffset = imageSize - patternLen;

    // Find the last fixed byte in the pattern.
    size_t anchor = patternLen;
    for (size_t i = patternLen; i-- > 0;)
    {
        if (mask[i] == 'x')
        {
            anchor = i;
            break;
        }
    }

    // An all-wildcard signature matches the first position.
    if (anchor == patternLen)
        return reinterpret_cast<uintptr_t>(start);

    const uint8_t anchorByte = pattern[anchor];

    for (size_t offset = 0; offset <= lastOffset; ++offset)
    {
        if (start[offset + anchor] != anchorByte)
            continue;

        size_t i = 0;
        for (; i < patternLen; ++i)
        {
            if (mask[i] == 'x' && start[offset + i] != pattern[i])
                break;
        }

        if (i == patternLen)
            return reinterpret_cast<uintptr_t>(start + offset);
    }

    return 0;
}

inline uintptr_t GetGlobalVarsOffset()
{
    static auto instr = FindSignature2("client.dll",
                                      "48 89 15 ? ? ? ? 48 89 42");

    if (!instr)
        return 0;

    // Resolve RIP-relative (same as dumper's ${'})
    // instr points to the start of "48 89 15"
    // displacement is at +3, instruction length is 7
    uintptr_t dwGlobalVars = instr + 7 + *reinterpret_cast<int32_t*>(instr + 3);

    return *(uintptr_t*)(dwGlobalVars);
}
inline void ShowDXError(const char* context, HRESULT hr, ID3DBlob* errorBlob = nullptr)
{
    char* winMsg = nullptr;
    FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, hr, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPSTR>(&winMsg), 0, nullptr);

    char hrHex[32];
    snprintf(hrHex, sizeof(hrHex), "0x%08X", static_cast<unsigned int>(hr));

    std::string msg = std::string(context) + "\n\n";
    msg += "HRESULT: " + std::string(hrHex);
    if (winMsg)
    {
        msg += " - " + std::string(winMsg);
        LocalFree(winMsg); // Free buffer allocated by FormatMessageA
    }

    if (errorBlob && errorBlob->GetBufferPointer())
    {
        msg += "\nCompiler Output:\n";
        msg += static_cast<const char*>(errorBlob->GetBufferPointer());
    }

    MessageBoxA(nullptr, msg.c_str(), "DirectX / Shader Error", MB_OK | MB_ICONERROR);
}
struct D3D11Shaders
{
    ID3D11VertexShader* SHADERVS = nullptr;
    ID3D11PixelShader* SHADERPS = nullptr;
    ID3D11Buffer* SHADERCB = nullptr;
    ID3D11ShaderResourceView* SHADERSRV = nullptr;
    ID3D11RenderTargetView* SHADERRTV = nullptr;
    ID3D11SamplerState* SHADERSampler = nullptr;
    ID3D11Texture2D* SHADERTex = nullptr;

    const char* vs_source = nullptr;
    const char* ps_source = nullptr;
};
class Shader
{
  public:
    template <typename CONSTANTS>
    void CreateShader(const char* PS, const char* VS, ID3D11Device* dev, IDXGISwapChain* swap)
    {
        D3D11Shaders result;
        ID3DBlob* vsBlob = nullptr;
        ID3DBlob* psBlob = nullptr;
        ID3DBlob* errorBlob = nullptr;
        HRESULT hr;

        if (VS != nullptr)
        {
            hr = D3DCompile(VS, strlen(VS), nullptr, nullptr, nullptr, "main", "vs_5_0", 0, 0, &vsBlob, &errorBlob);
            if (FAILED(hr))
            {
                ShowDXError("Vertex Shader Compilation Failed", hr, errorBlob);
                if (errorBlob) errorBlob->Release();
                return;
            }
            if (errorBlob)
            {
                errorBlob->Release();
                errorBlob = nullptr;
            }

            hr = dev->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &result.SHADERVS);
            vsBlob->Release();
            if (FAILED(hr))
            {
                ShowDXError("CreateVertexShader Failed", hr);
                return;
            }
            result.vs_source = VS;
        }

        if (PS != nullptr)
        {
            hr = D3DCompile(PS, strlen(PS), nullptr, nullptr, nullptr, "main", "ps_5_0", 0, 0, &psBlob, &errorBlob);
            if (FAILED(hr))
            {
                ShowDXError("Pixel Shader Compilation Failed", hr, errorBlob);
                if (errorBlob) errorBlob->Release();
                return;
            }
            if (errorBlob)
            {
                errorBlob->Release();
                errorBlob = nullptr;
            }

            hr = dev->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &result.SHADERPS);
            psBlob->Release();
            if (FAILED(hr))
            {
                ShowDXError("CreatePixelShader Failed", hr);
                return;
            }
            result.ps_source = PS;
        }


        // Sampler
        D3D11_SAMPLER_DESC sampDesc = {};
        sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
        sampDesc.MinLOD = 0;
        sampDesc.MaxLOD = D3D11_FLOAT32_MAX;
        dev->CreateSamplerState(&sampDesc, &result.SHADERSampler);

        // Constant buffer
        D3D11_BUFFER_DESC cbDesc = {};
        cbDesc.ByteWidth = sizeof(CONSTANTS);
        cbDesc.Usage = D3D11_USAGE_DYNAMIC;
        cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        dev->CreateBuffer(&cbDesc, nullptr, &result.SHADERCB);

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

        dev->CreateTexture2D(&texDesc, nullptr, &result.SHADERTex);
        dev->CreateShaderResourceView(result.SHADERTex, nullptr, &result.SHADERSRV);
        dev->CreateRenderTargetView(result.SHADERTex, nullptr, &result.SHADERRTV);

        g_Shaders.push_back(result);
    }

  public:
    std::vector<D3D11Shaders> g_Shaders;
};

class DepthResource
{
  public:
    ID3D11Texture2D* texture = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;

    UINT width = 0;
    UINT height = 0;

    void Release()
    {
        if (srv)
        {
            srv->Release();
            srv = nullptr;
        }

        if (dsv)
        {
            dsv->Release();
            dsv = nullptr;
        }

        if (texture)
        {
            texture->Release();
            texture = nullptr;
        }

        width = 0;
        height = 0;
    }

    bool Create(
        ID3D11Device* device,
        UINT newWidth,
        UINT newHeight)
    {
        if (!device || !newWidth || !newHeight)
            return false;

        // Don't recreate if dimensions haven't changed.
        if (texture &&
            width == newWidth &&
            height == newHeight)
        {
            return srv != nullptr;
        }

        Release();

        width = newWidth;
        height = newHeight;

        // --------------------------------------------------------
        // Typeless resource.
        //
        // DSV sees it as D24_UNORM_S8_UINT.
        // SRV sees it as R24_UNORM_X8_TYPELESS.
        // --------------------------------------------------------

        D3D11_TEXTURE2D_DESC texDesc{};
        texDesc.Width = width;
        texDesc.Height = height;
        texDesc.MipLevels = 1;
        texDesc.ArraySize = 1;
        texDesc.Format = DXGI_FORMAT_R24G8_TYPELESS;
        texDesc.SampleDesc.Count = 1;
        texDesc.SampleDesc.Quality = 0;
        texDesc.Usage = D3D11_USAGE_DEFAULT;
        texDesc.BindFlags =
            D3D11_BIND_DEPTH_STENCIL |
            D3D11_BIND_SHADER_RESOURCE;

        HRESULT hr = device->CreateTexture2D(
            &texDesc,
            nullptr,
            &texture);

        if (FAILED(hr))
        {
            Release();
            return false;
        }

        // --------------------------------------------------------
        // Depth-stencil view
        // --------------------------------------------------------

        D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
        dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
        dsvDesc.Texture2D.MipSlice = 0;

        hr = device->CreateDepthStencilView(
            texture,
            &dsvDesc,
            &dsv);

        if (FAILED(hr))
        {
            Release();
            return false;
        }

        // --------------------------------------------------------
        // Shader-resource view
        // --------------------------------------------------------

        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
        srvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
        srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MostDetailedMip = 0;
        srvDesc.Texture2D.MipLevels = 1;

        hr = device->CreateShaderResourceView(
            texture,
            &srvDesc,
            &srv);

        if (FAILED(hr))
        {
            Release();
            return false;
        }

        return true;
    }
};
inline DepthResource depth;

static std::chrono::high_resolution_clock::time_point g_mblurLastFrame =
    std::chrono::high_resolution_clock::now();
namespace shaders
{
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
            m_shader.CreateShader<BrightConstants>(shaders::g_BloomBrightPS, shaders::g_FullscreenVS, dev, swap);
            // Index 1 = Blur + Combine
            m_shader.CreateShader<BlurConstants>(shaders::g_BloomBlurPS, shaders::g_FullscreenVS, dev, swap);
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
                uintptr_t globalvars = GetGlobalVarsOffset();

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
                        *(uintptr_t*)(GetGlobalVarsOffset());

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
                        *(uintptr_t*)(GetGlobalVarsOffset());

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
    class LumaSharpen
    {
      public:
        struct PPConstants
        {
            float resolutionX;
            float resolutionY;
            float sharpness;
            float clampStrength;
        };

        float sharpness = 1.f;
        float clampStrength = 0.f;

        void Init(
            ID3D11Device* dev,
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(
                g_LumaSharpenPS,
                g_FullscreenVS,
                dev,
                
                swap);
        }

        void Update(
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* pSwapChain,
            ID3D11RenderTargetView* renderTargetView)
        {
            if (!ctx ||
                !pSwapChain ||
                !renderTargetView)
            {
                return;
            }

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

                // Copy current frame.
                ctx->CopyResource(
                    shader.SHADERTex,
                    backBuffer);

                // ------------------------------------------------
                // Constant buffer
                // ------------------------------------------------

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

                    cb->sharpness =
                        sharpness;

                    cb->clampStrength =
                        clampStrength;

                    ctx->Unmap(
                        shader.SHADERCB,
                        0);
                }

                // ------------------------------------------------
                // Bind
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

                ctx->OMSetRenderTargets(
                    1,
                    &renderTargetView,
                    nullptr);

                ctx->Draw(3, 0);

                // ------------------------------------------------
                // Unbind
                // ------------------------------------------------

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
    class RTGI
    {
      public:
        struct PPConstants
        {
            float resolutionX;
            float resolutionY;
            float intensity;
            float radius;

            float falloff;
            float thickness;
            float samples;
            float time;

            float noiseStrength;
            float maxDistance;
            float stepSize;
            float pad0;
        };

        float intensity = 0.35f;
        float radius = 0.08f;

        float falloff = 2.0f;
        float thickness = 0.15f;

        float samples = 8.0f;

        float time = 0.0f;

        float noiseStrength = 0.08f;

        float maxDistance = 500.0f;
        float stepSize = 0.01f;

        void Init(
            ID3D11Device* dev,
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(
                g_RTGIPS,
                g_FullscreenVS,
                dev,
                
                swap);
        }

        void Update(
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* pSwapChain,
            ID3D11RenderTargetView* renderTargetView,
            ID3D11ShaderResourceView* depthSRV)
        {
            if (!ctx ||
                !pSwapChain ||
                !renderTargetView ||
                !depthSRV)
            {
                return;
            }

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

                if (FAILED(
                        pSwapChain->GetBuffer(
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

                // ------------------------------------------------
                // Copy scene
                // ------------------------------------------------

                ctx->CopyResource(
                    shader.SHADERTex,
                    backBuffer);

                // ------------------------------------------------
                // Constants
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
                    auto* cb =
                        reinterpret_cast<PPConstants*>(
                            mapped.pData);

                    cb->resolutionX =
                        static_cast<float>(desc.Width);

                    cb->resolutionY =
                        static_cast<float>(desc.Height);

                    cb->intensity =
                        intensity;

                    cb->radius =
                        radius;

                    cb->falloff =
                        falloff;

                    cb->thickness =
                        thickness;

                    cb->samples =
                        samples;

                    cb->time =
                        time;

                    cb->noiseStrength =
                        noiseStrength;

                    cb->maxDistance =
                        maxDistance;

                    cb->stepSize =
                        stepSize;

                    cb->pad0 = 0.0f;

                    ctx->Unmap(
                        shader.SHADERCB,
                        0);
                }

                // ------------------------------------------------
                // Bind
                // ------------------------------------------------

                ctx->VSSetShader(
                    shader.SHADERVS,
                    nullptr,
                    0);

                ctx->PSSetShader(
                    shader.SHADERPS,
                    nullptr,
                    0);

                // Scene -> t0
                ctx->PSSetShaderResources(
                    0,
                    1,
                    &shader.SHADERSRV);

                // Depth -> t1
                ctx->PSSetShaderResources(
                    1,
                    1,
                    &depthSRV);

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

                // ------------------------------------------------
                // Unbind
                // ------------------------------------------------

                ID3D11ShaderResourceView* nullSRVs[2] = {
                    nullptr,
                    nullptr
                };

                ctx->PSSetShaderResources(
                    0,
                    2,
                    nullSRVs);

                backBuffer->Release();
            }
        }

        Shader m_shader;
    };

    class Ascii
    {
      public:
        struct PPConstants
        {
            float resolutionX;
            float resolutionY;
            float intensity;
            float cellSize;
            float monochrome;
            float pad0;
            float pad1;
            float pad2;
        };

        // Tunables
        float intensity = 1.0f;
        float cellSize = 8.0f;
        float monochrome = 0.0f; // 0 = colored ASCII, 1 = green terminal

        void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(
                g_AsciiPS,
                g_FullscreenVS,
                dev,  swap);
        }

        void Update(ID3D11DeviceContext* ctx, IDXGISwapChain* pSwapChain,
                    ID3D11RenderTargetView* renderTargetView)
        {
            if (!ctx || !pSwapChain || !renderTargetView)
                return;

            for (auto& shader : m_shader.g_Shaders)
            {
                if (!shader.SHADERVS || !shader.SHADERPS || !shader.SHADERCB ||
                    !shader.SHADERTex || !shader.SHADERSRV || !shader.SHADERSampler)
                    continue;

                ID3D11Texture2D* backBuffer = nullptr;
                if (FAILED(pSwapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))))
                    continue;

                D3D11_TEXTURE2D_DESC desc{};
                shader.SHADERTex->GetDesc(&desc);
                if (desc.Width == 0 || desc.Height == 0)
                {
                    backBuffer->Release();
                    continue;
                }

                ctx->CopyResource(shader.SHADERTex, backBuffer);

                D3D11_MAPPED_SUBRESOURCE mapped{};
                if (SUCCEEDED(ctx->Map(shader.SHADERCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
                {
                    auto* cb = reinterpret_cast<PPConstants*>(mapped.pData);
                    cb->resolutionX = static_cast<float>(desc.Width);
                    cb->resolutionY = static_cast<float>(desc.Height);
                    cb->intensity = intensity;
                    cb->cellSize = cellSize;
                    cb->monochrome = monochrome;
                    cb->pad0 = cb->pad1 = cb->pad2 = 0.0f;
                    ctx->Unmap(shader.SHADERCB, 0);
                }

                ctx->VSSetShader(shader.SHADERVS, nullptr, 0);
                ctx->PSSetShader(shader.SHADERPS, nullptr, 0);
                ctx->PSSetShaderResources(0, 1, &shader.SHADERSRV);
                ctx->PSSetSamplers(0, 1, &shader.SHADERSampler);
                ctx->PSSetConstantBuffers(0, 1, &shader.SHADERCB);
                ctx->IASetInputLayout(nullptr);
                ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
                ctx->OMSetRenderTargets(1, &renderTargetView, nullptr);
                ctx->Draw(3, 0);

                ID3D11ShaderResourceView* nullSRV = nullptr;
                ctx->PSSetShaderResources(0, 1, &nullSRV);
                backBuffer->Release();
            }
        }

        Shader m_shader;
    };
    class AmbientLight
    {
      public:
        struct PPConstants
        {
            float resolutionX;
            float resolutionY;

            float intensity;
            float radius;

            float saturation;
            float brightness;

            float contrast;
            float fade;

            float maxDistance;
            float samples;

            float time;
            float pad0;
        };

        // --------------------------------------------------------
        // ReShade-style controls
        // --------------------------------------------------------

        float intensity = 0.18f;
        float radius = 0.035f;

        float saturation = 1.15f;
        float brightness = 1.0f;

        float contrast = 1.0f;
        float fade = 1.0f;

        float maxDistance = 500.0f;
        float samples = 8.0f;

        float time = 0.0f;

        void Init(
            ID3D11Device* dev,
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(
                g_AmbientLightPS,
                g_FullscreenVS,
                dev,
               
                swap);
        }

        void Update(
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* pSwapChain,
            ID3D11RenderTargetView* renderTargetView,
            ID3D11ShaderResourceView* depthSRV)
        {
            if (!ctx ||
                !pSwapChain ||
                !renderTargetView ||
                !depthSRV)
            {
                return;
            }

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

                if (FAILED(
                        pSwapChain->GetBuffer(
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

                // ------------------------------------------------
                // Copy scene into our intermediate texture.
                // ------------------------------------------------

                ctx->CopyResource(
                    shader.SHADERTex,
                    backBuffer);

                // ------------------------------------------------
                // Update constants.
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
                    auto* cb =
                        reinterpret_cast<PPConstants*>(
                            mapped.pData);

                    cb->resolutionX =
                        static_cast<float>(
                            desc.Width);

                    cb->resolutionY =
                        static_cast<float>(
                            desc.Height);

                    cb->intensity =
                        intensity;

                    cb->radius =
                        radius;

                    cb->saturation =
                        saturation;

                    cb->brightness =
                        brightness;

                    cb->contrast =
                        contrast;

                    cb->fade =
                        fade;

                    cb->maxDistance =
                        maxDistance;

                    cb->samples =
                        samples;

                    cb->time =
                        time;

                    cb->pad0 = 0.0f;

                    ctx->Unmap(
                        shader.SHADERCB,
                        0);
                }

                // ------------------------------------------------
                // Bind vertex shader.
                // ------------------------------------------------

                ctx->VSSetShader(
                    shader.SHADERVS,
                    nullptr,
                    0);

                // ------------------------------------------------
                // Bind pixel shader.
                // ------------------------------------------------

                ctx->PSSetShader(
                    shader.SHADERPS,
                    nullptr,
                    0);

                // Scene -> t0
                ctx->PSSetShaderResources(
                    0,
                    1,
                    &shader.SHADERSRV);

                // Depth -> t1
                ctx->PSSetShaderResources(
                    1,
                    1,
                    &depthSRV);

                ctx->PSSetSamplers(
                    0,
                    1,
                    &shader.SHADERSampler);

                ctx->PSSetConstantBuffers(
                    0,
                    1,
                    &shader.SHADERCB);

                // ------------------------------------------------
                // Fullscreen triangle.
                // ------------------------------------------------

                ctx->IASetInputLayout(
                    nullptr);

                ctx->IASetPrimitiveTopology(
                    D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

                ctx->OMSetRenderTargets(
                    1,
                    &renderTargetView,
                    nullptr);

                ctx->Draw(
                    3,
                    0);

                // ------------------------------------------------
                // Unbind SRVs.
                // ------------------------------------------------

                ID3D11ShaderResourceView* nullSRVs[2] = {
                    nullptr,
                    nullptr
                };

                ctx->PSSetShaderResources(
                    0,
                    2,
                    nullSRVs);

                backBuffer->Release();
            }
        }

        Shader m_shader;
    };
    class LSD
    {
      public:
        struct PPConstants
        {
            float resolutionX;
            float resolutionY;
            float intensity;
            float speed;

            float distortion;
            float chromatic;
            float colorShift;
            float time;
        };

        float intensity = 1.0f;
        float speed = 0.7f;
        float distortion = 1.0f;
        float chromatic = 0.006f;
        float colorShift = 1.0f;
        float time = 0.0f;

        void Init(
            ID3D11Device* dev,
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(
                g_LSDPS,
                g_FullscreenVS,
                dev,
                
                swap);
        }

        void Update(
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap,
            ID3D11RenderTargetView* rtv)
        {
            if (!ctx || !swap || !rtv)
                return;

            for (auto& shader : m_shader.g_Shaders)
            {
                if (!shader.SHADERVS ||
                    !shader.SHADERPS ||
                    !shader.SHADERCB ||
                    !shader.SHADERTex ||
                    !shader.SHADERSRV ||
                    !shader.SHADERSampler)
                    continue;

                ID3D11Texture2D* backBuffer = nullptr;

                if (FAILED(swap->GetBuffer(
                        0,
                        IID_PPV_ARGS(&backBuffer))))
                    continue;

                D3D11_TEXTURE2D_DESC desc{};
                shader.SHADERTex->GetDesc(&desc);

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

                    cb->intensity = intensity;
                    cb->speed = speed;
                    cb->distortion = distortion;
                    cb->chromatic = chromatic;
                    cb->colorShift = colorShift;
                    cb->time = time;

                    ctx->Unmap(shader.SHADERCB, 0);
                }

                ctx->VSSetShader(
                    shader.SHADERVS, nullptr, 0);

                ctx->PSSetShader(
                    shader.SHADERPS, nullptr, 0);

                ctx->PSSetShaderResources(
                    0, 1, &shader.SHADERSRV);

                ctx->PSSetSamplers(
                    0, 1, &shader.SHADERSampler);

                ctx->PSSetConstantBuffers(
                    0, 1, &shader.SHADERCB);

                ctx->IASetInputLayout(nullptr);

                ctx->IASetPrimitiveTopology(
                    D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

                ctx->OMSetRenderTargets(
                    1, &rtv, nullptr);

                ctx->Draw(3, 0);

                ID3D11ShaderResourceView* nullSRV = nullptr;

                ctx->PSSetShaderResources(
                    0, 1, &nullSRV);

                backBuffer->Release();
            }
        }

        Shader m_shader;
    };

        class CustomSky
        {
          public:
            struct PPConstants
            {
                float time;
                float pad[3];
            };

            void Init(ID3D11Device* dev, IDXGISwapChain* swap) // CALL THIS ONCE IN THE PRESENT HOOK
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::g_customskygalaxy,
                    nullptr,
                    dev, swap);
                m_shader.CreateShader<PPConstants>(
                    shaders::g_customskyhell,
                    nullptr,
                    dev, swap);
                m_shader.CreateShader<PPConstants>(
                    shaders::g_customskysnow,
                    nullptr,
                    dev, swap);
                // add more custom shaders if you want to
            }

            void bind_constants(
                ID3D11DeviceContext* ctx, D3D11Shaders& shader)
            {
                D3D11_MAPPED_SUBRESOURCE m{};
                if (FAILED(ctx->Map(shader.SHADERCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
                    return;

                auto* cb = reinterpret_cast<PPConstants*>(m.pData);


                float& currentTime = *(float*)(GetGlobalVarsOffset() + 0x30);

                cb->time = currentTime;

                ctx->Unmap(shader.SHADERCB, 0);
                ctx->PSSetConstantBuffers(6, 1, &shader.SHADERCB); // i bind constant 6 for time because it's not used in the skybox/weapon slot
            }

            Shader m_shader;
        };

        class Lightmap_s4
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::mapped_s4,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };
        class Lightmap_s3
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::mapped_s3,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };
        class Lightmap_s0
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::mapped_t_13_s0,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };
        class Complex_t14
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::complex_t_14_s5,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };

        class Complex_t19
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::complex_t_19_s4,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };

        class Complex_t21
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::complex_t_21_s4,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };

        class Complex_t20
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::complex_t_20_s4,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };

        class Complex_t22
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::complex_t_22_s4,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };

        class Complex_t23
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::complex_t_23_s4,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };

        class Complex_t24
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::complex_t_24_s4,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };

        class Complex_t15
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::complex_t_15_s1,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };

        class Complex_t13
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::complex_t_13_s0,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };
        class Simple_t14
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::simple_t14_s5,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };

        class Simple_t16
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::simple_t16_s5,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };

        class Simple_t17
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::simple_t17_s5,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };
        class Foliage_t14
        {
          public:
            struct PPConstants
            {
            };

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    shaders::foliage_t14_s5,
                    nullptr,
                    dev,
                    swap);
            }

            Shader m_shader;
        };
        inline Foliage_t14 foliage14;
    inline shaders::Retro retroshader;
    inline shaders::Bloom bloomshader;
    inline shaders::DeepDream deepdreamshader;
    inline shaders::Posterize posterizeshader;
    inline shaders::CRT crtshader;
    inline shaders::EdgeDetection edgedetectionshader;
    inline shaders::LumaSharpen lumasharpen;
    inline shaders::RTGI rtgi;
    inline shaders::Ascii asciishader;
    inline shaders::AmbientLight ambientlightshader;
    inline shaders::LSD lsdshader;
    inline shaders::CustomSky customsky;
    inline shaders::Lightmap_s3 lights3;
    inline shaders::Lightmap_s4 lights4;
    inline shaders::Lightmap_s4 lights0;
    inline shaders::Complex_t14 complex14;
    inline shaders::Complex_t19 complex19;
    inline shaders::Complex_t21 complex21;
    inline shaders::Complex_t20 complex20;
    inline shaders::Complex_t22 complex22;
    inline shaders::Complex_t23 complex23;
    inline shaders::Complex_t24 complex24;
    inline shaders::Complex_t15 complex15;
    inline shaders::Complex_t13 complex13;
    inline Simple_t14 simple14;
    inline Simple_t16 simple16;
    inline Simple_t17 simple17;
}