#pragma once
#include "pch.h"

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
    void CreateShader(const char* PS, const char* VS, ID3D11Device* dev, IDXGISwapChain* swap, const char* vt_ps =nullptr)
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
            static ffx_embedded::MemInclude inc;
            hr = D3DCompile(
                PS,
                strlen(PS),
                vt_ps,   // source name, nullptr is fine
                nullptr, // defines
                vt_ps ? &inc : nullptr,    // pInclude (5th parameter)
                "main",
                "ps_5_0",
                0, // Flags1
                0, // Flags2
                &psBlob,
                &errorBlob);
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
    
    class RCAS
    {
      public:
        struct alignas(16) PPConstants
        {
            uint32_t con[4];
        };

        // 0.0 = maximum sharpening
        // Higher values = less sharpening
        float sharpness = 1.0f;

        void Init(
            ID3D11Device* dev,
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap)
        {
            m_shader.CreateShader<PPConstants>(
                shaders::rcas,
                g_FullscreenVS,
                dev,
                swap, "RCAS.hlsl");
        }

        void Update(
            ID3D11DeviceContext* ctx,
            IDXGISwapChain* swap,
            ID3D11RenderTargetView* rtv)
        {
            if (!ctx || !swap || !rtv)
                return;

            if (m_shader.g_Shaders.empty())
                return;

            auto& shader = m_shader.g_Shaders[0];
            if (!shader.SHADERVS ||
                !shader.SHADERPS ||
                !shader.SHADERCB ||
                !shader.SHADERTex ||
                !shader.SHADERSRV)
            {
                return;
            }
            ID3D11Texture2D* backBuffer = nullptr;

            if (FAILED(swap->GetBuffer(
                    0, IID_PPV_ARGS(&backBuffer))))
                return;

            // Copy the current frame.
            ctx->CopyResource(shader.SHADERTex, backBuffer);

            // Update RCAS constants.
            PPConstants constants{};

            float stops = (1.0f - std::clamp(sharpness, 0.0f, 1.0f)) * 2.0f; // 0..2 stops
            float scale = std::exp2(-stops);

            static_assert(sizeof(scale) == sizeof(uint32_t));
            memcpy(&constants.con[0], &scale, sizeof(scale));

            D3D11_MAPPED_SUBRESOURCE mapped{};

            if (FAILED(ctx->Map(
                    shader.SHADERCB,
                    0,
                    D3D11_MAP_WRITE_DISCARD,
                    0,
                    &mapped)))
            {
                backBuffer->Release();
                return;
            }

            memcpy(mapped.pData, &constants, sizeof(constants));
            ctx->Unmap(shader.SHADERCB, 0);

            // Bind fullscreen shaders.
            ctx->VSSetShader(shader.SHADERVS, nullptr, 0);
            ctx->PSSetShader(shader.SHADERPS, nullptr, 0);

            ctx->PSSetShaderResources(
                0, 1, &shader.SHADERSRV);

            ctx->PSSetConstantBuffers(
                0, 1, &shader.SHADERCB);

            ctx->IASetInputLayout(nullptr);

            ctx->IASetPrimitiveTopology(
                D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

            ctx->OMSetRenderTargets(1, &rtv, nullptr);

            // Fullscreen pass.
            ctx->Draw(3, 0);

            // Unbind input texture.
            ID3D11ShaderResourceView* nullSRV = nullptr;
            ctx->PSSetShaderResources(0, 1, &nullSRV);

            backBuffer->Release();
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
                ID3D11DeviceContext* ctx, D3D11Shaders& shader, const float& currentTime)
            {
                D3D11_MAPPED_SUBRESOURCE m{};
                if (FAILED(ctx->Map(shader.SHADERCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
                    return;

                auto* cb = reinterpret_cast<PPConstants*>(m.pData);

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
        class Temperature
        {
          public:
            struct PPConstants
            {
                float temperature;  // -1 .. +1
                float strength;     // 0 .. 1
                float preserveLuma; // 0 .. 1
                float pad0;
            };

            // User-controllable parameters
            float temperature = 0.0f; // -1.0 = cold, +1.0 = warm
            float strength = 1.0f;
            float preserveLuma = 0.65f; // recommended default

            void Init(
                ID3D11Device* dev,
                ID3D11DeviceContext* ctx,
                IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    g_TemperaturePS,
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
                    if (!shader.SHADERVS || !shader.SHADERPS ||
                        !shader.SHADERCB || !shader.SHADERTex ||
                        !shader.SHADERSRV || !shader.SHADERSampler)
                    {
                        continue;
                    }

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

                    // Copy current frame
                    ctx->CopyResource(shader.SHADERTex, backBuffer);

                    // Update constant buffer
                    D3D11_MAPPED_SUBRESOURCE mapped{};
                    if (SUCCEEDED(ctx->Map(shader.SHADERCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
                    {
                        auto* cb = reinterpret_cast<PPConstants*>(mapped.pData);

                        cb->temperature = temperature;
                        cb->strength = strength;
                        cb->preserveLuma = preserveLuma;
                        cb->pad0 = 0.0f;

                        ctx->Unmap(shader.SHADERCB, 0);
                    }

                    // Bind & draw
                    ctx->VSSetShader(shader.SHADERVS, nullptr, 0);
                    ctx->PSSetShader(shader.SHADERPS, nullptr, 0);

                    ctx->PSSetShaderResources(0, 1, &shader.SHADERSRV);
                    ctx->PSSetSamplers(0, 1, &shader.SHADERSampler);
                    ctx->PSSetConstantBuffers(0, 1, &shader.SHADERCB);

                    ctx->IASetInputLayout(nullptr);
                    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
                    ctx->OMSetRenderTargets(1, &renderTargetView, nullptr);

                    ctx->Draw(3, 0);

                    // Unbind
                    ID3D11ShaderResourceView* nullSRV = nullptr;
                    ctx->PSSetShaderResources(0, 1, &nullSRV);

                    backBuffer->Release();
                }
            }

            Shader m_shader;
        };
        class MotionBlur
        {
          public:
            struct PPConstants
            {
                float resolutionX;
                float resolutionY;
                float intensity;
                float threshold;

                float softFalloff;
                float samples;
                float pad0;
                float pad1;
            };

            // User settings
            float intensity = 0.5f;  // 0.3 – 0.7 is good for shooters
            float threshold = 0.010f; // lower = more sensitive
            float softFalloff = 0.05f;
            float samples = 100000.0f;

            void Init(ID3D11Device* dev, ID3D11DeviceContext* ctx, IDXGISwapChain* swap)
            {
                m_shader.CreateShader<PPConstants>(
                    g_MotionBlurPS,
                    g_FullscreenVS,
                    dev,
                    swap);

                // Create previous frame texture
                DXGI_SWAP_CHAIN_DESC scDesc{};
                swap->GetDesc(&scDesc);

                D3D11_TEXTURE2D_DESC texDesc{};
                texDesc.Width = scDesc.BufferDesc.Width;
                texDesc.Height = scDesc.BufferDesc.Height;
                texDesc.MipLevels = 1;
                texDesc.ArraySize = 1;
                texDesc.Format = scDesc.BufferDesc.Format;
                texDesc.SampleDesc.Count = 1;
                texDesc.Usage = D3D11_USAGE_DEFAULT;
                texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;

                dev->CreateTexture2D(&texDesc, nullptr, &m_prevTex);
                dev->CreateShaderResourceView(m_prevTex, nullptr, &m_prevSRV);
            }

            void Update(
                ID3D11DeviceContext* ctx,
                IDXGISwapChain* pSwapChain,
                ID3D11RenderTargetView* renderTargetView)
            {
                if (!ctx || !pSwapChain || !renderTargetView || !m_prevTex)
                    return;

                for (auto& shader : m_shader.g_Shaders)
                {
                    if (!shader.SHADERVS || !shader.SHADERPS ||
                        !shader.SHADERCB || !shader.SHADERTex ||
                        !shader.SHADERSRV || !shader.SHADERSampler)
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

                    // Current frame → intermediate texture
                    ctx->CopyResource(shader.SHADERTex, backBuffer);

                    // -------------------------------------------------
                    // Constants
                    // -------------------------------------------------
                    D3D11_MAPPED_SUBRESOURCE mapped{};
                    if (SUCCEEDED(ctx->Map(shader.SHADERCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
                    {
                        auto* cb = reinterpret_cast<PPConstants*>(mapped.pData);

                        cb->resolutionX = static_cast<float>(desc.Width);
                        cb->resolutionY = static_cast<float>(desc.Height);
                        cb->intensity = intensity;
                        cb->threshold = threshold;
                        cb->softFalloff = softFalloff;
                        cb->samples = samples;
                        cb->pad0 = 0.0f;
                        cb->pad1 = 0.0f;

                        ctx->Unmap(shader.SHADERCB, 0);
                    }

                    // -------------------------------------------------
                    // Bind both frames
                    // -------------------------------------------------
                    ID3D11ShaderResourceView* srvs[2] = {
                        shader.SHADERSRV, // t0 = current
                        m_prevSRV         // t1 = previous
                    };

                    ctx->VSSetShader(shader.SHADERVS, nullptr, 0);
                    ctx->PSSetShader(shader.SHADERPS, nullptr, 0);

                    ctx->PSSetShaderResources(0, 2, srvs);
                    ctx->PSSetSamplers(0, 1, &shader.SHADERSampler);
                    ctx->PSSetConstantBuffers(0, 1, &shader.SHADERCB);

                    ctx->IASetInputLayout(nullptr);
                    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
                    ctx->OMSetRenderTargets(1, &renderTargetView, nullptr);

                    ctx->Draw(3, 0);

                    // Unbind
                    ID3D11ShaderResourceView* nullSRVs[2] = { nullptr, nullptr };
                    ctx->PSSetShaderResources(0, 2, nullSRVs);

                    // -------------------------------------------------
                    // Store current frame as previous for next frame
                    // -------------------------------------------------
                    ctx->CopyResource(m_prevTex, shader.SHADERTex);

                    backBuffer->Release();
                }
            }

            void Release()
            {
                if (m_prevSRV)
                {
                    m_prevSRV->Release();
                    m_prevSRV = nullptr;
                }
                if (m_prevTex)
                {
                    m_prevTex->Release();
                    m_prevTex = nullptr;
                }
            }

          private:
            Shader m_shader;
            ID3D11Texture2D* m_prevTex = nullptr;
            ID3D11ShaderResourceView* m_prevSRV = nullptr;
        };

        inline Foliage_t14 foliage14;
        inline shaders::Temperature temperature;
    inline shaders::LumaSharpen lumasharpen;
        inline shaders::MotionBlur motionblur;
    inline shaders::RCAS R_CAS;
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