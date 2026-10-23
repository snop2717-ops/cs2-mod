#pragma once

#include "pch.h"

class DecartD3D11
{
  public:
    bool Init(ID3D11Device* device,
              ID3D11DeviceContext* context,
              IDXGISwapChain* swapChain,
              ID3D11RenderTargetView* /*backBufferRTV*/ = nullptr)
    {
        if (!device || !context || !swapChain)
            return false;

        m_device = device;
        m_context = context;
        m_swapChain = swapChain;

        DXGI_SWAP_CHAIN_DESC desc{};
        swapChain->GetDesc(&desc);
        m_bbWidth = static_cast<int>(desc.BufferDesc.Width);
        m_bbHeight = static_cast<int>(desc.BufferDesc.Height);

        CreateStagingResources(m_bbWidth, m_bbHeight);
        return true;
    }

    bool Connect(const std::string& modelName = "lucy-restyle-2",
                 const std::string& prompt = "A watercolor painting")
    {
        try
        {
            decart::ClientOptions options;
            // Prefer env var DECART_API_KEY; fallback to hardcoded if you must
            options.apiKey = "dct_cs2_yojVzMSDIGukiANerCNBLWRUAhQPIwdRCARzKaTcWxwDJphoiPlcjckBxeaOLEJA";
            m_client = std::make_unique<decart::Client>(options);

            const auto model = decart::models::realtime(modelName);
            m_width = model.width;
            m_height = model.height;

            // Staging = backbuffer size, output = model size
            CreateStagingResources(m_bbWidth, m_bbHeight);
            CreateOutputTexture(m_width, m_height);
            CreateBlitResources();

            m_source = std::make_shared<livekit::VideoSource>(m_width, m_height);

            decart::ConnectOptions opt;
            opt.model = model;
            opt.initialState.prompt = decart::Prompt{ prompt, true };

            opt.onConnectionState = [](decart::ConnectionState s)
            {
                std::cout << "[Decart] " << decart::toString(s) << "\n";
            };

            opt.onError = [](const decart::Error& e)
            {
                std::cerr << "[Decart error] " << e.message << "\n";
            };

            opt.onRemoteFrame = [this](const livekit::VideoFrame& frame, int64_t)
            {
                OnRemoteFrame(frame);
            };

            m_session = m_client->realtime().connect(m_source, opt);
            return true;
        }
        catch (const decart::Exception& e)
        {
            std::cerr << "Decart connect failed: " << e.what() << "\n";
            return false;
        }
    }

    void CaptureAndSend()
    {
        if (!m_session || !m_source || !m_staging)
            return;

        // Handle resolution changes
        DXGI_SWAP_CHAIN_DESC desc{};
        m_swapChain->GetDesc(&desc);
        const int bbW = static_cast<int>(desc.BufferDesc.Width);
        const int bbH = static_cast<int>(desc.BufferDesc.Height);
        if (bbW != m_bbWidth || bbH != m_bbHeight)
        {
            m_bbWidth = bbW;
            m_bbHeight = bbH;
            CreateStagingResources(m_bbWidth, m_bbHeight);
        }

        Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
        if (FAILED(m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D),
                                          reinterpret_cast<void**>(backBuffer.GetAddressOf()))))
            return;

        // Same size → always safe
        m_context->CopyResource(m_staging.Get(), backBuffer.Get());

        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (FAILED(m_context->Map(m_staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)))
            return;

        livekit::VideoFrame frame =
            livekit::VideoFrame::create(m_width, m_height, livekit::VideoBufferType::RGBA);

        const uint8_t* src = static_cast<const uint8_t*>(mapped.pData);
        uint8_t* dst = frame.data();

        // Nearest-neighbor scale backbuffer → model + BGRA → RGBA
        for (int y = 0; y < m_height; ++y)
        {
            const int srcY = y * m_bbHeight / m_height;
            const uint8_t* srcRow = src + srcY * mapped.RowPitch;
            uint8_t* dstRow = dst + y * m_width * 4;

            for (int x = 0; x < m_width; ++x)
            {
                const int srcX = x * m_bbWidth / m_width;
                const uint8_t* p = srcRow + srcX * 4;
                dstRow[x * 4 + 0] = p[2]; // R
                dstRow[x * 4 + 1] = p[1]; // G
                dstRow[x * 4 + 2] = p[0]; // B
                dstRow[x * 4 + 3] = 255;
            }
        }

        m_context->Unmap(m_staging.Get(), 0);
        m_source->captureFrame(frame);
    }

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
                memcpy(dst + y * mapped.RowPitch, src + y * m_width * 4, m_width * 4);

            m_context->Unmap(m_outputTex.Get(), 0);
        }
    }

    void DrawOutputToBackbuffer(ID3D11RenderTargetView* rtv)
    {
        if (!m_blitReady || !m_outputSRV || !rtv)
            return;

        Microsoft::WRL::ComPtr<ID3D11RenderTargetView> oldRTV;
        m_context->OMGetRenderTargets(1, &oldRTV, nullptr);

        m_context->OMSetRenderTargets(1, &rtv, nullptr);
        m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        m_context->VSSetShader(m_blitVS.Get(), nullptr, 0);
        m_context->PSSetShader(m_blitPS.Get(), nullptr, 0);

        ID3D11ShaderResourceView* srv = m_outputSRV.Get();
        m_context->PSSetShaderResources(0, 1, &srv);
        m_context->PSSetSamplers(0, 1, m_blitSampler.GetAddressOf());

        m_context->Draw(3, 0); // fullscreen triangle

        ID3D11ShaderResourceView* nullSRV = nullptr;
        m_context->PSSetShaderResources(0, 1, &nullSRV);

        if (oldRTV)
            m_context->OMSetRenderTargets(1, oldRTV.GetAddressOf(), nullptr);
    }

    void SetPrompt(const std::string& prompt, bool enhance = true)
    {
        if (m_session)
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
    int BackbufferWidth() const
    {
        return m_bbWidth;
    }
    int BackbufferHeight() const
    {
        return m_bbHeight;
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
    void CreateStagingResources(int width, int height)
    {
        m_staging.Reset();
        if (!m_device || width <= 0 || height <= 0)
            return;

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = width;
        desc.Height = height;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_STAGING;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

        m_device->CreateTexture2D(&desc, nullptr, &m_staging);
    }

    void CreateOutputTexture(int width, int height)
    {
        m_outputTex.Reset();
        m_outputSRV.Reset();
        if (!m_device || width <= 0 || height <= 0)
            return;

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

        m_device->CreateTexture2D(&desc, nullptr, &m_outputTex);
        m_device->CreateShaderResourceView(m_outputTex.Get(), nullptr, &m_outputSRV);
    }

    void CreateBlitResources()
    {
        if (m_blitReady || !m_device)
            return;

        static const char* kBlitVS = R"(
            struct VSOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
            VSOut main(uint id : SV_VertexID) {
                VSOut o;
                o.uv  = float2((id << 1) & 2, id & 2);
                o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
                return o;
            }
        )";

        static const char* kBlitPS = R"(
            Texture2D    tex  : register(t0);
            SamplerState samp : register(s0);
            float4 main(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
                return tex.Sample(samp, uv);
            }
        )";

        Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob, err;
        if (FAILED(D3DCompile(kBlitVS, strlen(kBlitVS), nullptr, nullptr, nullptr,
                              "main", "vs_4_0", 0, 0, &vsBlob, &err)))
            return;
        if (FAILED(D3DCompile(kBlitPS, strlen(kBlitPS), nullptr, nullptr, nullptr,
                              "main", "ps_4_0", 0, 0, &psBlob, &err)))
            return;

        m_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &m_blitVS);
        m_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &m_blitPS);

        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        m_device->CreateSamplerState(&sd, &m_blitSampler);

        m_blitReady = true;
    }

    void OnRemoteFrame(const livekit::VideoFrame& frame)
    {
        std::lock_guard<std::mutex> lock(m_frameMutex);
        m_latestRGBA.assign(frame.data(), frame.data() + frame.dataSize());
        m_hasNewFrame = true;
    }

    // D3D11
    Microsoft::WRL::ComPtr<ID3D11Device> m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_context;
    Microsoft::WRL::ComPtr<IDXGISwapChain> m_swapChain;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_staging;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_outputTex;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_outputSRV;

    // Fullscreen blit
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_blitVS;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_blitPS;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> m_blitSampler;
    bool m_blitReady = false;

    // Decart / LiveKit
    std::unique_ptr<decart::Client> m_client;
    std::shared_ptr<livekit::VideoSource> m_source;
    std::unique_ptr<decart::RealtimeSession> m_session;

    int m_bbWidth = 0; // backbuffer
    int m_bbHeight = 0;
    int m_width = 0; // model
    int m_height = 0;

    std::mutex m_frameMutex;
    std::vector<uint8_t> m_latestRGBA;
    std::atomic<bool> m_hasNewFrame{ false };
};

inline DecartD3D11 decartd3d11;