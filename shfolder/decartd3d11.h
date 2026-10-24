#pragma once

#include "pch.h"

class DecartD3D11
{
  public:
    bool Init(ID3D11Device* device,
              ID3D11DeviceContext* context,
              IDXGISwapChain* swapChain)
    {
        if (!device || !context || !swapChain)
            return false;

        m_device = device;
        m_context = context;
        m_swapChain = swapChain;

        DXGI_SWAP_CHAIN_DESC desc{};
        if (FAILED(swapChain->GetDesc(&desc)))
            return false;

        m_bbWidth = static_cast<int>(desc.BufferDesc.Width);
        m_bbHeight = static_cast<int>(desc.BufferDesc.Height);
        m_bbFormat = desc.BufferDesc.Format;

        return CreateStagingResources(m_bbWidth, m_bbHeight, m_bbFormat);
    }

    bool Connect(const std::string& modelName,
                 const std::string& apiKeyOrToken,
                 const std::string& initialPrompt = {})
    {
        try
        {
            decart::ClientOptions options;
            options.apiKey = apiKeyOrToken; // client token or API key

            m_client = std::make_unique<decart::Client>(options);

            const auto model = decart::models::realtime(modelName);
            m_width = model.width;
            m_height = model.height;

            if (!CreateOutputTexture(m_width, m_height))
                return false;
            if (!CreateBlitResources())
                return false;

            m_source = std::make_shared<livekit::VideoSource>(m_width, m_height);

            // Pre-allocate reusable frame buffer (RGBA)
            m_sendBuffer.resize(static_cast<size_t>(m_width) * m_height * 4);

            decart::ConnectOptions opt;
            opt.model = model;

            if (!initialPrompt.empty())
                opt.initialState.prompt = decart::Prompt{ initialPrompt, true };

            opt.onConnectionState = [](decart::ConnectionState s)
            {
                MessageBoxA(NULL, decart::toString(s), "Connection Error", MB_OK | MB_ICONERROR);
            };

            opt.onError = [](const decart::Error& e)
            {
                MessageBoxA(NULL, e.message.c_str(), "Connection Error", MB_OK | MB_ICONERROR);
            };

            opt.onRemoteFrame = [this](const livekit::VideoFrame& frame, int64_t)
            {
                OnRemoteFrame(frame);
            };

            m_session = m_client->realtime().connect(m_source, std::move(opt));
            return m_session != nullptr;
        }
        catch (const decart::Exception& e)
        {
            MessageBoxA(NULL, e.error().message.c_str(), "Connection Error", MB_OK | MB_ICONERROR);
            return false;
        }
    }

    // Call once per frame from the render thread
    void CaptureAndSend()
    {
        if (!m_session || !m_source || !m_staging || !m_session->isConnected())
            return;

        // Handle back-buffer resize
        DXGI_SWAP_CHAIN_DESC desc{};
        if (SUCCEEDED(m_swapChain->GetDesc(&desc)))
        {
            const int w = static_cast<int>(desc.BufferDesc.Width);
            const int h = static_cast<int>(desc.BufferDesc.Height);
            if (w != m_bbWidth || h != m_bbHeight || desc.BufferDesc.Format != m_bbFormat)
            {
                m_bbWidth = w;
                m_bbHeight = h;
                m_bbFormat = desc.BufferDesc.Format;
                CreateStagingResources(m_bbWidth, m_bbHeight, m_bbFormat);
            }
        }

        Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
        if (FAILED(m_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))))
            return;

        // Copy back-buffer → staging (same format)
        m_context->CopyResource(m_staging.Get(), backBuffer.Get());

        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (FAILED(m_context->Map(m_staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)))
            return;

        // Convert + scale into the pre-allocated RGBA buffer
        ScaleAndConvertToRGBA(
            static_cast<const uint8_t*>(mapped.pData),
            mapped.RowPitch,
            m_bbWidth, m_bbHeight,
            m_bbFormat,
            m_sendBuffer.data(),
            m_width, m_height);

        m_context->Unmap(m_staging.Get(), 0);

        // Feed LiveKit / Decart
        livekit::VideoFrame frame = livekit::VideoFrame::create(
            m_width, m_height, livekit::VideoBufferType::RGBA);

        std::memcpy(frame.data(), m_sendBuffer.data(), m_sendBuffer.size());
        m_source->captureFrame(frame);
    }

    // Call from render thread after CaptureAndSend (or when you want to show the result)
    void UpdateOutputTexture()
    {
        if (!m_hasNewFrame.exchange(false) || !m_outputTex)
            return;

        std::lock_guard<std::mutex> lock(m_frameMutex);
        if (m_latestRGBA.empty())
            return;

        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (SUCCEEDED(m_context->Map(m_outputTex.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
        {
            const uint8_t* src = m_latestRGBA.data();
            uint8_t* dst = static_cast<uint8_t*>(mapped.pData);

            for (int y = 0; y < m_height; ++y)
                std::memcpy(dst + y * mapped.RowPitch,
                            src + y * m_width * 4,
                            static_cast<size_t>(m_width) * 4);

            m_context->Unmap(m_outputTex.Get(), 0);
        }
    }

    // Safe fullscreen blit that restores the previous pipeline state
    void DrawOutputToBackbuffer(ID3D11RenderTargetView* rtv)
    {
        if (!m_blitReady || !m_outputSRV || !rtv)
            return;

        // ---- Save state ----
        Microsoft::WRL::ComPtr<ID3D11RenderTargetView> oldRTV;
        Microsoft::WRL::ComPtr<ID3D11DepthStencilView> oldDSV;
        m_context->OMGetRenderTargets(1, &oldRTV, &oldDSV);

        D3D11_VIEWPORT oldVP{};
        UINT numVP = 1;
        m_context->RSGetViewports(&numVP, &oldVP);

        Microsoft::WRL::ComPtr<ID3D11BlendState> oldBlend;
        FLOAT oldBlendFactor[4];
        UINT oldSampleMask;
        m_context->OMGetBlendState(&oldBlend, oldBlendFactor, &oldSampleMask);

        Microsoft::WRL::ComPtr<ID3D11DepthStencilState> oldDSS;
        UINT oldStencilRef;
        m_context->OMGetDepthStencilState(&oldDSS, &oldStencilRef);

        Microsoft::WRL::ComPtr<ID3D11RasterizerState> oldRS;
        m_context->RSGetState(&oldRS);

        // ---- Set minimal state for blit ----
        m_context->OMSetRenderTargets(1, &rtv, nullptr);

        D3D11_VIEWPORT vp{};
        vp.Width = static_cast<float>(m_bbWidth);
        vp.Height = static_cast<float>(m_bbHeight);
        vp.MaxDepth = 1.0f;
        m_context->RSSetViewports(1, &vp);

        m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        m_context->VSSetShader(m_blitVS.Get(), nullptr, 0);
        m_context->PSSetShader(m_blitPS.Get(), nullptr, 0);

        ID3D11ShaderResourceView* srv = m_outputSRV.Get();
        m_context->PSSetShaderResources(0, 1, &srv);
        m_context->PSSetSamplers(0, 1, m_blitSampler.GetAddressOf());

        // Disable depth / blending for the blit
        m_context->OMSetBlendState(nullptr, nullptr, 0xffffffff);
        m_context->OMSetDepthStencilState(nullptr, 0);

        m_context->Draw(3, 0);

        // ---- Restore ----
        ID3D11ShaderResourceView* nullSRV = nullptr;
        m_context->PSSetShaderResources(0, 1, &nullSRV);

        m_context->OMSetRenderTargets(1, oldRTV.GetAddressOf(), oldDSV.Get());
        m_context->RSSetViewports(1, &oldVP);
        m_context->OMSetBlendState(oldBlend.Get(), oldBlendFactor, oldSampleMask);
        m_context->OMSetDepthStencilState(oldDSS.Get(), oldStencilRef);
        m_context->RSSetState(oldRS.Get());
    }

    void SetPrompt(const std::string& prompt, bool enhance = true)
    {
        if (m_session && m_session->isConnected())
            m_session->setPrompt(prompt, enhance);
    }

    ID3D11ShaderResourceView* GetOutputSRV() const
    {
        return m_outputSRV.Get();
    }
    int Width() const
    {
        return m_width;
    }
    int Height() const
    {
        return m_height;
    }
    bool IsConnected() const
    {
        return m_session && m_session->isConnected();
    }

    void Disconnect()
    {
        if (m_session)
        {
            m_session->disconnect();
            m_session.reset();
        }
        m_source.reset();
        m_client.reset();
    }

    ~DecartD3D11()
    {
        Disconnect();
    }

  private:
    bool CreateStagingResources(int width, int height, DXGI_FORMAT format)
    {
        m_staging.Reset();
        if (!m_device || width <= 0 || height <= 0)
            return false;

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = width;
        desc.Height = height;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = format; // match back-buffer exactly
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_STAGING;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

        return SUCCEEDED(m_device->CreateTexture2D(&desc, nullptr, &m_staging));
    }

    bool CreateOutputTexture(int width, int height)
    {
        m_outputTex.Reset();
        m_outputSRV.Reset();
        if (!m_device || width <= 0 || height <= 0)
            return false;

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = width;
        desc.Height = height;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DYNAMIC;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

        if (FAILED(m_device->CreateTexture2D(&desc, nullptr, &m_outputTex)))
            return false;

        return SUCCEEDED(m_device->CreateShaderResourceView(m_outputTex.Get(), nullptr, &m_outputSRV));
    }

    bool CreateBlitResources()
    {
        if (m_blitReady || !m_device)
            return m_blitReady;

        static const char* kVS = R"(
            struct VSOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
            VSOut main(uint id : SV_VertexID) {
                VSOut o;
                o.uv  = float2((id << 1) & 2, id & 2);
                o.pos = float4(o.uv * float2(2,-2) + float2(-1,1), 0, 1);
                return o;
            }
        )";

        static const char* kPS = R"(
            Texture2D    tex  : register(t0);
            SamplerState samp : register(s0);
            float4 main(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
                return tex.Sample(samp, uv);
            }
        )";

        Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob, err;
        if (FAILED(D3DCompile(kVS, strlen(kVS), nullptr, nullptr, nullptr,
                              "main", "vs_4_0", 0, 0, &vsBlob, &err)))
            return false;
        if (FAILED(D3DCompile(kPS, strlen(kPS), nullptr, nullptr, nullptr,
                              "main", "ps_4_0", 0, 0, &psBlob, &err)))
            return false;

        if (FAILED(m_device->CreateVertexShader(vsBlob->GetBufferPointer(),
                                                vsBlob->GetBufferSize(), nullptr, &m_blitVS)))
            return false;
        if (FAILED(m_device->CreatePixelShader(psBlob->GetBufferPointer(),
                                               psBlob->GetBufferSize(), nullptr, &m_blitPS)))
            return false;

        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        if (FAILED(m_device->CreateSamplerState(&sd, &m_blitSampler)))
            return false;

        m_blitReady = true;
        return true;
    }

    // Simple nearest-neighbor + format conversion (BGRA/RGBA → RGBA)
    // For production you would replace this with a GPU compute/pixel shader.
    static void ScaleAndConvertToRGBA(const uint8_t* src, UINT srcPitch,
                                      int srcW, int srcH, DXGI_FORMAT srcFormat,
                                      uint8_t* dst, int dstW, int dstH)
    {
        const bool isBGRA = (srcFormat == DXGI_FORMAT_B8G8R8A8_UNORM ||
                             srcFormat == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB);

        for (int y = 0; y < dstH; ++y)
        {
            const int srcY = y * srcH / dstH;
            const uint8_t* srcRow = src + srcY * srcPitch;
            uint8_t* dstRow = dst + y * dstW * 4;

            for (int x = 0; x < dstW; ++x)
            {
                const int srcX = x * srcW / dstW;
                const uint8_t* p = srcRow + srcX * 4;

                if (isBGRA)
                {
                    dstRow[x * 4 + 0] = p[2]; // R
                    dstRow[x * 4 + 1] = p[1]; // G
                    dstRow[x * 4 + 2] = p[0]; // B
                    dstRow[x * 4 + 3] = 255;
                }
                else
                {
                    // Assume already RGBA or close enough
                    dstRow[x * 4 + 0] = p[0];
                    dstRow[x * 4 + 1] = p[1];
                    dstRow[x * 4 + 2] = p[2];
                    dstRow[x * 4 + 3] = 255;
                }
            }
        }
    }

    void OnRemoteFrame(const livekit::VideoFrame& frame)
    {
        std::lock_guard<std::mutex> lock(m_frameMutex);
        m_latestRGBA.assign(frame.data(), frame.data() + frame.dataSize());
        m_hasNewFrame.store(true, std::memory_order_release);
    }

    // D3D11
    Microsoft::WRL::ComPtr<ID3D11Device> m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_context;
    Microsoft::WRL::ComPtr<IDXGISwapChain> m_swapChain;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_staging;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_outputTex;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_outputSRV;

    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_blitVS;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_blitPS;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> m_blitSampler;
    bool m_blitReady = false;

    // Decart / LiveKit
    std::unique_ptr<decart::Client> m_client;
    std::shared_ptr<livekit::VideoSource> m_source;
    std::unique_ptr<decart::RealtimeSession> m_session;

    int m_bbWidth = 0, m_bbHeight = 0;
    DXGI_FORMAT m_bbFormat = DXGI_FORMAT_UNKNOWN;
    int m_width = 0, m_height = 0;

    std::vector<uint8_t> m_sendBuffer; // reusable send buffer
    std::mutex m_frameMutex;
    std::vector<uint8_t> m_latestRGBA;
    std::atomic<bool> m_hasNewFrame{ false };
};
inline DecartD3D11 decartd3d11;