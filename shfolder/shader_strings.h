#pragma once
#undef min
#undef max
namespace shaders
{

    inline const char* g_FullscreenVS = R"(
        struct VS_OUT
        {
            float4 pos : SV_POSITION;
            float2 uv  : TEXCOORD0;
        };

        VS_OUT main(uint id : SV_VertexID)
        {
            VS_OUT o;

            o.uv = float2((id << 1) & 2, id & 2);
            o.pos = float4(
                o.uv * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f),
                0.0f,
                1.0f
            );

            return o;
        }
    )";
   
    inline const char* g_FidelityFXCASPS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float resolutionX;
    float resolutionY;
    float sharpness;
    float pad0;
};

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

// ------------------------------------------------------------
// Luminance
// ------------------------------------------------------------

float Luma(float3 c)
{
    return dot(
        c,
        float3(0.2126, 0.7152, 0.0722)
    );
}

// ------------------------------------------------------------
// Contrast Adaptive Sharpening
//
// 5-tap neighborhood:
//          N
//      W   C   E
//          S
//
// CAS increases local contrast while reducing sharpening
// where the neighborhood is already very high contrast.
// ------------------------------------------------------------

float4 main(PSInput input) : SV_TARGET
{
    float2 uv = input.uv;

    float2 texel =
        1.0 /
        float2(
            resolutionX,
            resolutionY
        );

    // --------------------------------------------------------
    // Samples
    // --------------------------------------------------------

    float3 c =
        SceneTexture.Sample(
            SceneSampler,
            uv
        ).rgb;

    float3 n =
        SceneTexture.Sample(
            SceneSampler,
            uv + float2(
                0.0,
                -texel.y
            )
        ).rgb;

    float3 s =
        SceneTexture.Sample(
            SceneSampler,
            uv + float2(
                0.0,
                texel.y
            )
        ).rgb;

    float3 w =
        SceneTexture.Sample(
            SceneSampler,
            uv + float2(
                -texel.x,
                0.0
            )
        ).rgb;

    float3 e =
        SceneTexture.Sample(
            SceneSampler,
            uv + float2(
                texel.x,
                0.0
            )
        ).rgb;

    // --------------------------------------------------------
    // Find local min/max
    // --------------------------------------------------------

    float3 minColor =
        min(
            c,
            min(
                min(n, s),
                min(w, e)
            )
        );

    float3 maxColor =
        max(
            c,
            max(
                max(n, s),
                max(w, e)
            )
        );

    // --------------------------------------------------------
    // Local contrast
    // --------------------------------------------------------

    float3 range =
        maxColor - minColor;

    float maxRange =
        max(
            max(range.r, range.g),
            range.b
        );

    // --------------------------------------------------------
    // Contrast adaptive factor
    //
    // Low contrast = more sharpening.
    // High contrast = less sharpening.
    // --------------------------------------------------------

    float contrastFactor =
        1.0 -
        saturate(maxRange);

    contrastFactor =
        sqrt(
            max(
                contrastFactor,
                0.0
            )
        );

    // --------------------------------------------------------
    // Sharpness
    // --------------------------------------------------------

    float strength =
        saturate(sharpness) *
        contrastFactor;

    // --------------------------------------------------------
    // Cross-neighbor average
    // --------------------------------------------------------

    float3 average =
        (
            n +
            s +
            w +
            e
        ) * 0.25;

    // Difference between center and neighborhood.
    float3 detail =
        c - average;

    // Apply adaptive sharpening.
    float3 result =
        c +
        detail *
        strength;

    // --------------------------------------------------------
    // Prevent excessive ringing / halos
    // --------------------------------------------------------

    result =
        clamp(
            result,
            minColor,
            maxColor
        );

    return float4(
        saturate(result),
        1.0
    );
}
)";
    inline const char* g_LumaSharpenPS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float resolutionX;
    float resolutionY;
    float sharpness;
    float clampStrength;
};

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

float Luma(float3 color)
{
    return dot(
        color,
        float3(0.2126, 0.7152, 0.0722)
    );
}

float4 main(PSInput input) : SV_TARGET
{
    float2 uv = input.uv;

    float2 texel =
        1.0 /
        float2(
            resolutionX,
            resolutionY
        );

    float3 center =
        SceneTexture.Sample(
            SceneSampler,
            uv
        ).rgb;

    float3 north =
        SceneTexture.Sample(
            SceneSampler,
            uv + float2(0.0, -texel.y)
        ).rgb;

    float3 south =
        SceneTexture.Sample(
            SceneSampler,
            uv + float2(0.0, texel.y)
        ).rgb;

    float3 west =
        SceneTexture.Sample(
            SceneSampler,
            uv + float2(-texel.x, 0.0)
        ).rgb;

    float3 east =
        SceneTexture.Sample(
            SceneSampler,
            uv + float2(texel.x, 0.0)
        ).rgb;

    // --------------------------------------------------------
    // Luminance
    // --------------------------------------------------------

    float centerLuma = Luma(center);
    float northLuma  = Luma(north);
    float southLuma  = Luma(south);
    float westLuma   = Luma(west);
    float eastLuma   = Luma(east);

    // Average surrounding luminance.
    float surroundingLuma =
        (
            northLuma +
            southLuma +
            westLuma +
            eastLuma
        ) * 0.25;

    // Difference between center and surroundings.
    float difference =
        centerLuma -
        surroundingLuma;

    // --------------------------------------------------------
    // Luma-based sharpening
    // --------------------------------------------------------

    float sharpen =
        difference *
        sharpness;

    float3 result =
        center +
        sharpen;

    // --------------------------------------------------------
    // Prevent excessive oversharpening.
    // --------------------------------------------------------

    float3 minColor =
        min(
            min(north, south),
            min(west, east)
        );

    float3 maxColor =
        max(
            max(north, south),
            max(west, east)
        );

    float clampAmount =
        saturate(clampStrength);

    result =
        lerp(
            result,
            clamp(
                result,
                minColor,
                maxColor
            ),
            clampAmount
        );

    return float4(
        saturate(result),
        1.0
    );
}
)";
    inline const char* g_RTGIPS = R"(
Texture2D SceneTexture : register(t0);
Texture2D DepthTexture : register(t1);

SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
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

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

float Hash(float2 p)
{
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

float LinearDepth(float depth)
{
    // Approximation for a conventional D3D depth buffer.
    float nearPlane = 0.1;
    float farPlane = maxDistance;

    return
        (nearPlane * farPlane) /
        max(
            farPlane -
            depth * (farPlane - nearPlane),
            0.0001
        );
}

float GetDepth(float2 uv)
{
    return LinearDepth(
        DepthTexture.Sample(
            SceneSampler,
            saturate(uv)
        ).r
    );
}

float3 GetColor(float2 uv)
{
    return SceneTexture.Sample(
        SceneSampler,
        saturate(uv)
    ).rgb;
}

float3 GetNormal(float2 uv)
{
    float2 texel =
        1.0 /
        float2(
            resolutionX,
            resolutionY
        );

    float center =
        GetDepth(uv);

    float left =
        GetDepth(
            uv - float2(texel.x, 0.0)
        );

    float right =
        GetDepth(
            uv + float2(texel.x, 0.0)
        );

    float up =
        GetDepth(
            uv - float2(0.0, texel.y)
        );

    float down =
        GetDepth(
            uv + float2(0.0, texel.y)
        );

    float3 normal;

    normal.x =
        left - right;

    normal.y =
        up - down;

    normal.z =
        1.0;

    return normalize(normal);
}

float3 GetIndirectLight(
    float2 uv,
    float3 normal,
    float centerDepth)
{
    float2 directions[8] =
    {
        float2( 1.0,  0.0),
        float2(-1.0,  0.0),
        float2( 0.0,  1.0),
        float2( 0.0, -1.0),

        float2( 0.707,  0.707),
        float2(-0.707,  0.707),
        float2( 0.707, -0.707),
        float2(-0.707, -0.707)
    };

    float3 indirect = 0.0;
    float totalWeight = 0.0;

    int sampleCount =
        clamp(
            (int)samples,
            2,
            8
        );

    [loop]
    for (int d = 0; d < 8; ++d)
    {
        if (d >= sampleCount)
            break;

        float2 dir =
            directions[d];

        float random =
            Hash(
                uv *
                float2(
                    resolutionX,
                    resolutionY
                ) +
                d +
                floor(time * 2.0)
            );

        float3 rayLight = 0.0;

        [loop]
        for (int s = 1; s <= 8; ++s)
        {
            if (s * stepSize > radius)
                break;

            float distanceStep =
                s *
                stepSize;

            float2 sampleUV =
                uv +
                dir *
                distanceStep /
                max(centerDepth, 1.0);

            if (sampleUV.x < 0.0 ||
                sampleUV.x > 1.0 ||
                sampleUV.y < 0.0 ||
                sampleUV.y > 1.0)
            {
                continue;
            }

            float sampleDepth =
                GetDepth(sampleUV);

            float depthDifference =
                centerDepth -
                sampleDepth;

            // Nearby geometry contributes more.
            float proximity =
                exp(
                    -abs(depthDifference) *
                    falloff
                );

            // Ignore samples that are clearly behind us.
            float occlusion =
                step(
                    -thickness,
                    depthDifference
                );

            float3 sampleColor =
                GetColor(sampleUV);

            float brightness =
                dot(
                    sampleColor,
                    float3(
                        0.2126,
                        0.7152,
                        0.0722
                    )
                );

            // Lambert-style directional weighting.
            float directionWeight =
                saturate(
                    dot(
                        normal,
                        float3(
                            dir.x,
                            dir.y,
                            1.0
                        )
                    )
                );

            rayLight +=
                sampleColor *
                brightness *
                proximity *
                occlusion *
                directionWeight;

            totalWeight +=
                proximity *
                occlusion;
        }

        indirect += rayLight;
    }

    if (totalWeight > 0.0001)
        indirect /= totalWeight;

    return indirect;
}

float4 main(PSInput input) : SV_TARGET
{
    float2 uv = input.uv;

    float3 original =
        GetColor(uv);

    float rawDepth =
        DepthTexture.Sample(
            SceneSampler,
            uv
        ).r;

    // Sky/background.
    if (rawDepth >= 0.9999)
        return float4(
            original,
            1.0
        );

    float centerDepth =
        LinearDepth(rawDepth);

    float3 normal =
        GetNormal(uv);

    float3 indirect =
        GetIndirectLight(
            uv,
            normal,
            centerDepth
        );

    // --------------------------------------------------------
    // Noise / temporal variation
    // --------------------------------------------------------

    float noise =
        Hash(
            floor(
                uv *
                float2(
                    resolutionX,
                    resolutionY
                )
            ) +
            floor(time * 30.0)
        );

    indirect *=
        lerp(
            1.0 - noiseStrength,
            1.0 + noiseStrength,
            noise
        );

    // --------------------------------------------------------
    // Distance falloff
    // --------------------------------------------------------

    float distanceFade =
        saturate(
            1.0 -
            centerDepth /
            maxDistance
        );

    indirect *= distanceFade;

    // --------------------------------------------------------
    // Final GI
    // --------------------------------------------------------

    float3 result =
        original +
        indirect *
        intensity;

    return float4(
        saturate(result),
        1.0
    );
}
)";

    inline const char* g_BloomBrightPS = R"(
        Texture2D SceneTexture : register(t0);
        SamplerState SceneSampler : register(s0);

        cbuffer Constants : register(b0)
        {
            float threshold; // Luminance cutoff, e.g. 0.8
            float knee;      // Soft-knee width, e.g. 0.2
            float intensity; // Pre-multiply, usually 1.0
            float pad0;
        };

        float4 main(float4 pos : SV_POSITION, float2 uv : TEXCOORD0) : SV_TARGET
        {
            float3 color = SceneTexture.Sample(SceneSampler, uv).rgb;

            // Perceptual luminance
            float brightness = dot(
                color,
                float3(0.2126, 0.7152, 0.0722)
            );

            // Soft-knee curve so bright objects don't clip harshly
            // at the threshold.
            float soft = brightness - threshold + knee;

            soft = clamp(
                soft,
                0.0,
                2.0 * knee
            );

            soft = soft * soft / (4.0 * knee + 1e-5);

            float contribution = max(
                soft,
                brightness - threshold
            );

            contribution = max(contribution, 0.0);

            float scale = contribution / max(brightness, 1e-5);

            return float4(
                color * scale * intensity,
                1.0
            );
        }
    )";

    inline const char* g_DeepDreamPS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float2 resolution;
    float  time;
    float  intensity;

    float  zoom;
    float  saturation;
    float  distortion;
    float  pad0;
};

float Hash21(float2 p)
{
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

float3 SampleDream(float2 uv, float2 texel)
{
    float3 c = 0.0;

    c += SceneTexture.Sample(
        SceneSampler,
        uv + texel * float2( 2.0,  0.0)
    ).rgb;

    c += SceneTexture.Sample(
        SceneSampler,
        uv + texel * float2(-2.0,  0.0)
    ).rgb;

    c += SceneTexture.Sample(
        SceneSampler,
        uv + texel * float2( 0.0,  2.0)
    ).rgb;

    c += SceneTexture.Sample(
        SceneSampler,
        uv + texel * float2( 0.0, -2.0)
    ).rgb;

    c += SceneTexture.Sample(
        SceneSampler,
        uv + texel * float2( 3.0,  3.0)
    ).rgb;

    c += SceneTexture.Sample(
        SceneSampler,
        uv + texel * float2(-3.0,  3.0)
    ).rgb;

    c += SceneTexture.Sample(
        SceneSampler,
        uv + texel * float2( 3.0, -3.0)
    ).rgb;

    c += SceneTexture.Sample(
        SceneSampler,
        uv + texel * float2(-3.0, -3.0)
    ).rgb;

    return c / 8.0;
}

float3 HueRotate(float3 c, float amount)
{
    float angle = amount * 6.2831853;

    float s = sin(angle);
    float co = cos(angle);

    float3x3 m =
    {
        0.213 + co * 0.787 - s * 0.213,
        0.715 - co * 0.715 - s * 0.715,
        0.072 - co * 0.072 + s * 0.928,

        0.213 - co * 0.213 + s * 0.143,
        0.715 + co * 0.285 + s * 0.140,
        0.072 - co * 0.072 - s * 0.283,

        0.213 - co * 0.213 - s * 0.787,
        0.715 - co * 0.715 + s * 0.715,
        0.072 + co * 0.928 + s * 0.072
    };

    return saturate(mul(m, c));
}

float4 main(float4 pos : SV_POSITION, float2 uv : TEXCOORD0) : SV_TARGET
{
    float2 texel = 1.0 / resolution;

    float2 p = uv - 0.5;

    float radius = length(p);

    // Animated recursive-looking distortion
    float wave1 =
        sin(radius * 35.0 - time * 1.7);

    float wave2 =
        sin(p.x * 28.0 + time * 0.8) *
        cos(p.y * 24.0 - time * 0.6);

    float distortionAmount =
        (wave1 * 0.5 + wave2 * 0.5) *
        distortion *
        0.006;

    float2 dir = normalize(p + 0.00001);

    p += dir * distortionAmount;

    // Slight zoom
    p *= 1.0 - zoom * 0.01;

    float2 dreamUV = p + 0.5;

    float3 original =
        SceneTexture.Sample(
            SceneSampler,
            dreamUV
        ).rgb;

    // Multi-scale neighborhood
    float3 dream1 =
        SampleDream(
            dreamUV,
            texel * 1.0
        );

    float3 dream2 =
        SampleDream(
            dreamUV,
            texel * 2.5
        );

    float3 dream3 =
        SampleDream(
            dreamUV,
            texel * 5.0
        );

    float3 dream =
        dream1 * 0.50 +
        dream2 * 0.30 +
        dream3 * 0.20;

    // Feature amplification
    float3 detail = dream - original;

    dream += detail *
        (1.5 + intensity * 4.0);

    // Non-linear DeepDream-like amplification
    dream = max(dream, 0.0);

    dream = pow(
        dream,
        float3(
            0.72,
            0.72,
            0.72
        )
    );

    // Luminance feedback
    float luminance =
        dot(
            dream,
            float3(
                0.2126,
                0.7152,
                0.0722
            )
        );

    dream *=
        0.75 +
        luminance * 1.8;

    // Psychedelic color movement
    float hue =
        sin(
            time * 0.12 +
            radius * 8.0 +
            luminance * 5.0
        );

    dream = HueRotate(
        dream,
        hue * 0.025 * intensity
    );

    // Saturation
    float gray =
        dot(
            dream,
            float3(
                0.299,
                0.587,
                0.114
            )
        );

    dream = lerp(
        gray.xxx,
        dream,
        1.0 + saturation * intensity
    );

    // Edge enhancement
    float3 edge =
        abs(dream1 - original);

    dream +=
        edge *
        (intensity * 2.5);

    // Final blend
    float3 result =
        lerp(
            original,
            dream,
            saturate(intensity)
        );

    // Soft filmic compression
    result =
        result /
        (result + 0.25);

    return float4(
        saturate(result),
        1.0
    );
}
)";
    inline const char* g_LSDPS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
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

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

float3 HueShift(float3 color, float hue)
{
    float angle = hue * 6.2831853;

    float s = sin(angle);
    float c = cos(angle);

    float3x3 m = float3x3(
        0.299 + 0.701*c + 0.168*s,
        0.587 - 0.587*c + 0.330*s,
        0.114 - 0.114*c - 0.497*s,

        0.299 - 0.299*c - 0.328*s,
        0.587 + 0.413*c + 0.035*s,
        0.114 - 0.114*c + 0.292*s,

        0.299 - 0.299*c + 1.250*s,
        0.587 - 0.587*c - 1.050*s,
        0.114 + 0.886*c - 0.203*s
    );

    return saturate(mul(color, m));
}

float2 Warp(float2 uv, float t)
{
    float2 p = uv - 0.5;

    float r = length(p);
    float a = atan2(p.y, p.x);

    a += sin(r * 18.0 - t * 2.0) * 0.12 * distortion;
    a += sin(p.x * 12.0 + t) * 0.04 * distortion;

    r += sin(a * 6.0 + t * 1.5) *
         sin(r * 20.0 - t * 2.0) *
         0.025 * distortion;

    return 0.5 + float2(cos(a), sin(a)) * r;
}

float4 main(PSInput input) : SV_TARGET
{
    float t = time * speed;

    float2 uv = input.uv;

    // Psychedelic UV deformation
    uv = Warp(uv, t);

    // Animated wave distortion
    float2 centered = uv - 0.5;

    float wave =
        sin(centered.y * 25.0 + t * 2.0) *
        sin(centered.x * 18.0 - t * 1.4);

    uv += wave * 0.008 * distortion;

    // Chromatic aberration
    float2 dir = normalize(centered + 0.0001);

    float offset = chromatic * (0.5 + length(centered));

    float3 color;

    color.r = SceneTexture.Sample(
        SceneSampler,
        uv + dir * offset).r;

    color.g = SceneTexture.Sample(
        SceneSampler,
        uv).g;

    color.b = SceneTexture.Sample(
        SceneSampler,
        uv - dir * offset).b;

    // Animated psychedelic hue movement
    float hue =
        sin(length(centered) * 8.0 - t) *
        0.12 * colorShift;

    hue += sin(uv.x * 10.0 + t) *
           0.04 * colorShift;

    color = HueShift(color, hue);

    // Radial saturation boost
    float radial = saturate(length(centered) * 1.8);

    color = lerp(
        color,
        saturate(color * 1.35),
        radial * 0.5 * intensity
    );

    // Final intensity
    color = lerp(
        SceneTexture.Sample(SceneSampler, input.uv).rgb,
        color,
        saturate(intensity)
    );

    return float4(saturate(color), 1.0);
}
)";

    inline const char* g_RetroPS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float2 resolution;
    float  time;
    float  intensity;
};

float Hash21(float2 p)
{
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

float Hash11(float x)
{
    x = frac(x * 0.1031);
    x *= x + 33.33;
    x *= x + x;
    return frac(x);
}

// Cheap value noise for tape "static" bands
float Noise1D(float x)
{
    float i = floor(x);
    float f = frac(x);
    float a = Hash11(i);
    float b = Hash11(i + 1.0);
    return lerp(a, b, smoothstep(0.0, 1.0, f));
}

float4 main(float4 pos : SV_POSITION, float2 uv : TEXCOORD0) : SV_TARGET
{
    // ------------------------------------------------------------
    // 0. Setup
    // ------------------------------------------------------------
    float amt = saturate(intensity); // master strength dial, 0..1

    // ------------------------------------------------------------
    // 1. Pixelation (low-res CRT feel)
    // ------------------------------------------------------------
    float2 pixelCount = resolution / 2.0;
    float2 pUV = floor(uv * pixelCount) / pixelCount;

    // ------------------------------------------------------------
    // 2. Horizontal tracking jitter (subtle, rare glitches only)
    // ------------------------------------------------------------
    float lineId = floor(pos.y * 0.5);
    float trackNoise = Noise1D(lineId * 0.15 + time * 6.0);

    float glitchBand = step(0.99, Noise1D(lineId * 0.05 + floor(time * 4.0)));
    float jitter = (trackNoise - 0.5) * 0.006 * amt;
    jitter += (Hash21(float2(lineId, floor(time * 20.0))) - 0.5) * 0.06 * glitchBand * amt;

    pUV.x = frac(pUV.x + jitter);

    // ------------------------------------------------------------
    // 3. Chromatic aberration / RGB signal smear (gentle)
    // ------------------------------------------------------------
    float2 center = pUV * 2.0 - 1.0;
    float edgeFactor = dot(center, center);

    float aberration = (0.0006 + edgeFactor * 0.0012) * amt;
    float2 dir = float2(1.0, 0.0);

    float r = SceneTexture.Sample(SceneSampler, pUV + dir * aberration).r;
    float g = SceneTexture.Sample(SceneSampler, pUV).g;
    float b = SceneTexture.Sample(SceneSampler, pUV - dir * aberration).b;

    float3 color = float3(r, g, b);

    // ------------------------------------------------------------
    // 4. Horizontal color bleed (light touch)
    // ------------------------------------------------------------
    float bleedAmt = 0.0012 * amt;
    float3 bleed =
        SceneTexture.Sample(SceneSampler, pUV - float2(bleedAmt, 0.0)).rgb;

    color = lerp(color, color + bleed * 0.3, 0.3);

    // ------------------------------------------------------------
    // 5. Scanlines (soft, rolling)
    // ------------------------------------------------------------
    float scanFreq = resolution.y * 0.75;
    float scanline = sin(pos.y * (3.14159 / 1.0) * (scanFreq / resolution.y) * 2.0 + time * 2.0);
    scanline = scanline * 0.5 + 0.5;
    color *= lerp(1.0 - 0.08 * amt, 1.0, scanline);

    // Slow vertical roll bar, barely visible
    float rollY = frac(uv.y + time * 0.05);
    float rollBar = smoothstep(0.0, 0.02, rollY) * smoothstep(0.06, 0.02, rollY);
    color *= 1.0 - rollBar * 0.08 * amt;

    // ------------------------------------------------------------
    // 6. Grain (fine, animated, quiet)
    // ------------------------------------------------------------
    float noise = Hash21(floor(pos.xy) + floor(time * 24.0));
    color *= 1.0 + (noise - 0.5) * 0.025 * amt;

    // ------------------------------------------------------------
    // 7. Vignette
    // ------------------------------------------------------------
    float vignette = saturate(1.0 - edgeFactor * 0.25);
    color *= vignette;

    // ------------------------------------------------------------
    // 8. VHS color grade: light lift, light warmth, light desat.
    // ------------------------------------------------------------
    float luma = dot(color, float3(0.299, 0.587, 0.114));
    color = lerp(color, luma.xxx, 0.06 * amt);
    color = lerp(color, color * float3(1.03, 0.99, 0.95), 0.35 * amt);
    color = color * 0.96 + 0.02;

    color = (color - 0.5) * 1.04 + 0.5;

    return float4(saturate(color), 1.0);
}
)";
    inline const char* g_PosterizePS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float levels;
    float intensity;
    float dither;
    float pad0;
};

float4 main(
    float4 pos : SV_POSITION,
    float2 uv : TEXCOORD0
) : SV_TARGET
{
    float3 original =
        SceneTexture.Sample(
            SceneSampler,
            uv
        ).rgb;

    float l = max(levels, 2.0);

    // Posterization
    float3 posterized =
        floor(original * l) / l;

    // Blend strength
    float3 result =
        lerp(
            original,
            posterized,
            saturate(intensity)
        );

    return float4(
        saturate(result),
        1.0
    );
}
)";
    inline const char* g_CRTPS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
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

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

float2 CRTCurve(float2 uv, float amount)
{
    // Convert 0..1 UV to -1..1
    float2 p = uv * 2.0 - 1.0;

    // Barrel distortion
    float2 offset;
    offset.x = p.x * (1.0 + amount * p.y * p.y);
    offset.y = p.y * (1.0 + amount * p.x * p.x);

    return offset * 0.5 + 0.5;
}

float3 SampleCRT(float2 uv, float aberration)
{
    float2 dir = uv - 0.5;
    float2 offset = dir * aberration;

    float r = SceneTexture.Sample(
        SceneSampler,
        uv + offset
    ).r;

    float g = SceneTexture.Sample(
        SceneSampler,
        uv
    ).g;

    float b = SceneTexture.Sample(
        SceneSampler,
        uv - offset
    ).b;

    return float3(r, g, b);
}

float4 main(PSInput input) : SV_TARGET
{
    float2 uv = CRTCurve(input.uv, curvature);

    // Black outside the curved screen
    if (uv.x < 0.0 || uv.x > 1.0 ||
        uv.y < 0.0 || uv.y > 1.0)
    {
        return float4(0.0, 0.0, 0.0, 1.0);
    }

    float3 color = SampleCRT(
        uv,
        chromaticAberration
    );

    // Scanlines
    float scanline =
        sin(uv.y * resolutionY * 3.14159265);

    float scan =
        1.0 - scanlineStrength * (0.5 + 0.5 * scanline);

    color *= scan;

    // CRT vignette
    float2 centered = uv * 2.0 - 1.0;

    float dist =
        dot(centered, centered);

    float vig =
        1.0 - dist * vignette;

    color *= saturate(vig);

    // Slight brightness compensation
    color *= brightness;

    return float4(
        saturate(color),
        1.0
    );
}
)";
    inline const char* g_customskysnow = R"(
cbuffer Custom : register(b6) { float4 c_params; };

struct ps_in {
    float3 dir : TEXCOORD0;
    float4 position : SV_Position;
};

// 3D Hash for stars and noise
float hash13(float3 p3) {
    p3 = frac(p3 * 0.1031);
    p3 += dot(p3, p3.zyx + 31.32);
    return frac((p3.x + p3.y) * p3.z);
}

// 3D Value Noise
float noise3D(float3 p) {
    float3 i = floor(p);
    float3 f = frac(p);
    f = f * f * (3.0 - 2.0 * f);

    float n000 = hash13(i + float3(0, 0, 0));
    float n100 = hash13(i + float3(1, 0, 0));
    float n010 = hash13(i + float3(0, 1, 0));
    float n110 = hash13(i + float3(1, 1, 0));
    float n001 = hash13(i + float3(0, 0, 1));
    float n101 = hash13(i + float3(1, 0, 1));
    float n011 = hash13(i + float3(0, 1, 1));
    float n111 = hash13(i + float3(1, 1, 1));

    float nx00 = lerp(n000, n100, f.x);
    float nx10 = lerp(n010, n110, f.x);
    float nx01 = lerp(n001, n101, f.x);
    float nx11 = lerp(n011, n111, f.x);

    float nxy0 = lerp(nx00, nx10, f.y);
    float nxy1 = lerp(nx01, nx11, f.y);

    return lerp(nxy0, nxy1, f.z);
}

// Fractal Brownian Motion
float fbm(float3 p) {
    float v = 0.0;
    float amp = 0.5;
    for (int j = 0; j < 5; j++) {
        v += amp * noise3D(p);
        p = p * 2.04 + float3(13.1, 7.7, 5.3);
        amp *= 0.5;
    }
    return v;
}

// Cold star layer
float3 starLayer(float3 d, float scale, float threshold, float time) {
    float3 p = d * scale;
    float3 id = floor(p);
    float3 f = frac(p) - 0.5;

    float rnd = hash13(id);
    if (rnd < threshold) return float3(0.0, 0.0, 0.0);

    float3 offset = float3(
        frac(rnd * 17.3),
        frac(rnd * 31.7),
        frac(rnd * 47.1)
    ) - 0.5;

    float dist = length(f - offset * 0.65);
    float brightness = smoothstep(0.36, 0.018, dist);

    float twinkle = 0.78 + 0.22 * sin(time * 2.6 + rnd * 62.83);
    
    // Icy star colors: pure white → pale blue → soft cyan
    float3 starCol = lerp(float3(0.85, 0.92, 1.0), float3(0.55, 0.78, 1.0), frac(rnd * 91.7));
    starCol = lerp(starCol, float3(0.7, 0.95, 1.0), pow(frac(rnd * 53.3), 2.5));
    
    return starCol * pow(brightness, 2.4) * twinkle * ((rnd - threshold) / (1.0 - threshold)) * 2.3;
}

float4 main(ps_in i) : SV_Target0 {
    float3 d = normalize(i.dir);
    float time = c_params.x;

    // Gentle slow rotation
    float angle = time * 0.015;
    float s = sin(angle), c = cos(angle);
    d.xy = mul(float2x2(c, -s, s, c), d.xy);

    // Slightly flatter icy plane
    float3 galDir = normalize(float3(d.x, d.y * 0.85 - d.z * 0.52, d.y * 0.52 + d.z * 0.85));

    float band = exp(-abs(galDir.z) * 5.2);
    float3 warp = float3(fbm(galDir * 2.6), fbm(galDir * 2.6 + 3.8), fbm(galDir * 2.6 + 7.9));
    float neb1 = fbm(galDir * 3.8 + warp * 1.25);
    float neb2 = fbm(galDir * 7.5 - warp * 0.95);

    // Soft icy dust lanes (lighter than hell)
    float dustLane = smoothstep(0.42, 0.72, neb2) * exp(-abs(galDir.z) * 9.0);

    // Snow / ice palette
    float3 deepSpace   = float3(0.012, 0.018, 0.035);                     // cold deep blue
    float3 outerGlow   = float3(0.18, 0.35, 0.65) * smoothstep(0.22, 0.72, neb1) * band;  // frosty blue
    float3 iceCloud    = float3(0.55, 0.82, 0.95) * smoothstep(0.48, 0.88, neb2) * band;  // cyan-white
    float3 coreSnow    = float3(0.92, 0.97, 1.0) * pow(band, 2.4) * smoothstep(0.28, 0.78, neb1); // pure snow core

    float3 color = deepSpace + outerGlow + iceCloud + coreSnow;
    color *= (1.0 - dustLane * 0.65);   // soft grey-blue rifts

    // Multi-scale cold starfield
    color += starLayer(d, 100.0, 0.91, time) * (0.55 + 1.1 * band);
    color += starLayer(d, 52.0, 0.945, time) * 1.35;
    color += starLayer(d, 24.0, 0.975, time) * 2.1;

    // Soft tone mapping (keeps the ice bright but clean)
    color = color / (1.0 + color * 0.32);
    color = pow(saturate(color), 0.97);

    return float4(color, 1.0);
}
)";
    inline const char* g_customskygalaxy = R"(
cbuffer Custom : register(b6) { float4 c_params; };

struct ps_in {
    float3 dir : TEXCOORD0;
    float4 position : SV_Position;
};

// 3D Hash for stars and noise
float hash13(float3 p3) {
    p3 = frac(p3 * 0.1031);
    p3 += dot(p3, p3.zyx + 31.32);
    return frac((p3.x + p3.y) * p3.z);
}

// 3D Value Noise for seamless skybox nebulae (no polar pinching)
float noise3D(float3 p) {
    float3 i = floor(p);
    float3 f = frac(p);
    f = f * f * (3.0 - 2.0 * f);

    float n000 = hash13(i + float3(0, 0, 0));
    float n100 = hash13(i + float3(1, 0, 0));
    float n010 = hash13(i + float3(0, 1, 0));
    float n110 = hash13(i + float3(1, 1, 0));
    float n001 = hash13(i + float3(0, 0, 1));
    float n101 = hash13(i + float3(1, 0, 1));
    float n011 = hash13(i + float3(0, 1, 1));
    float n111 = hash13(i + float3(1, 1, 1));

    float nx00 = lerp(n000, n100, f.x);
    float nx10 = lerp(n010, n110, f.x);
    float nx01 = lerp(n001, n101, f.x);
    float nx11 = lerp(n011, n111, f.x);

    float nxy0 = lerp(nx00, nx10, f.y);
    float nxy1 = lerp(nx01, nx11, f.y);

    return lerp(nxy0, nxy1, f.z);
}

// Fractal Brownian Motion for cosmic dust & gas clouds
float fbm(float3 p) {
    float v = 0.0;
    float amp = 0.5;
    for (int j = 0; j < 5; j++) {
        v += amp * noise3D(p);
        p = p * 2.04 + float3(13.1, 7.7, 5.3);
        amp *= 0.5;
    }
    return v;
}

// Procedural 3D Starfield Layer
float3 starLayer(float3 d, float scale, float threshold, float time) {
    float3 p = d * scale;
    float3 id = floor(p);
    float3 f = frac(p) - 0.5;

    float rnd = hash13(id);
    if (rnd < threshold) return float3(0.0, 0.0, 0.0);

    // Random offset inside cell so stars don't look like a grid
    float3 offset = float3(
        frac(rnd * 17.3),
        frac(rnd * 31.7),
        frac(rnd * 47.1)
    ) - 0.5;

    float dist = length(f - offset * 0.65);
    float brightness = smoothstep(0.35, 0.02, dist);

    // Subtle twinkle using c_params.x (time)
    float twinkle = 0.75 + 0.25 * sin(time * 3.0 + rnd * 62.83);
    
    // Star color variation (blue-white to warm gold)
    float3 starCol = lerp(float3(0.65, 0.8, 1.0), float3(1.0, 0.85, 0.65), frac(rnd * 91.7));
    return starCol * pow(brightness, 2.5) * twinkle * ((rnd - threshold) / (1.0 - threshold)) * 2.5;
}

float4 main(ps_in i) : SV_Target0 {
    float3 d = normalize(i.dir);
    float time = c_params.x;

    // 1. Slow sky rotation around Z axis
    float angle = time * 0.02;
    float s = sin(angle), c = cos(angle);
    d.xy = mul(float2x2(c, -s, s, c), d.xy);

    // 2. Tilt the galactic plane (~35 degrees)
    float3 galDir = normalize(float3(d.x, d.y * 0.82 - d.z * 0.57, d.y * 0.57 + d.z * 0.82));

    // 3. Galactic band mask & warped nebula noise
    float band = exp(-abs(galDir.z) * 4.5);
    float3 warp = float3(fbm(galDir * 2.5), fbm(galDir * 2.5 + 4.2), fbm(galDir * 2.5 + 8.4));
    float neb1 = fbm(galDir * 3.5 + warp * 1.4);
    float neb2 = fbm(galDir * 7.0 - warp * 1.1);

    // Dark dust lanes cutting through the bright Milky Way core
    float dustLane = smoothstep(0.38, 0.68, neb2) * exp(-abs(galDir.z) * 8.0);

    // 4. Deep space background & nebula colors
    float3 deepSpace = float3(0.008, 0.01, 0.025);
    float3 outerGlow = float3(0.12, 0.22, 0.55) * smoothstep(0.25, 0.75, neb1) * band;
    float3 magentaCloud = float3(0.55, 0.14, 0.42) * smoothstep(0.45, 0.85, neb2) * band;
    float3 coreGold = float3(1.0, 0.72, 0.42) * pow(band, 2.2) * smoothstep(0.3, 0.8, neb1);

    float3 color = deepSpace + outerGlow + magentaCloud + coreGold;
    color *= (1.0 - dustLane * 0.78); // Carve dark rifts into the galaxy

    // 5. Multi-scale starfields (dense faint stars + sparse bright stars)
    color += starLayer(d, 95.0, 0.90, time) * (0.6 + 1.2 * band);
    color += starLayer(d, 48.0, 0.94, time) * 1.4;
    color += starLayer(d, 22.0, 0.97, time) * 2.2;

    // 6. Subtle tone mapping so bright core doesn't clip harshly
    color = color / (1.0 + color * 0.35);
    color = pow(saturate(color), 0.95);

    return float4(color, 1.0);
}
)";
    inline const char* g_customsky_snow = R"(
cbuffer Custom : register(b6) { float4 c_params; };

struct ps_in {
    float3 dir : TEXCOORD0;
    float4 position : SV_Position;
};

// 3D Hash for stars and noise
float hash13(float3 p3) {
    p3 = frac(p3 * 0.1031);
    p3 += dot(p3, p3.zyx + 31.32);
    return frac((p3.x + p3.y) * p3.z);
}

// 3D Value Noise
float noise3D(float3 p) {
    float3 i = floor(p);
    float3 f = frac(p);
    f = f * f * (3.0 - 2.0 * f);

    float n000 = hash13(i + float3(0, 0, 0));
    float n100 = hash13(i + float3(1, 0, 0));
    float n010 = hash13(i + float3(0, 1, 0));
    float n110 = hash13(i + float3(1, 1, 0));
    float n001 = hash13(i + float3(0, 0, 1));
    float n101 = hash13(i + float3(1, 0, 1));
    float n011 = hash13(i + float3(0, 1, 1));
    float n111 = hash13(i + float3(1, 1, 1));

    float nx00 = lerp(n000, n100, f.x);
    float nx10 = lerp(n010, n110, f.x);
    float nx01 = lerp(n001, n101, f.x);
    float nx11 = lerp(n011, n111, f.x);

    float nxy0 = lerp(nx00, nx10, f.y);
    float nxy1 = lerp(nx01, nx11, f.y);

    return lerp(nxy0, nxy1, f.z);
}

// Fractal Brownian Motion
float fbm(float3 p) {
    float v = 0.0;
    float amp = 0.5;
    for (int j = 0; j < 5; j++) {
        v += amp * noise3D(p);
        p = p * 2.04 + float3(13.1, 7.7, 5.3);
        amp *= 0.5;
    }
    return v;
}

// Cold star layer
float3 starLayer(float3 d, float scale, float threshold, float time) {
    float3 p = d * scale;
    float3 id = floor(p);
    float3 f = frac(p) - 0.5;

    float rnd = hash13(id);
    if (rnd < threshold) return float3(0.0, 0.0, 0.0);

    float3 offset = float3(
        frac(rnd * 17.3),
        frac(rnd * 31.7),
        frac(rnd * 47.1)
    ) - 0.5;

    float dist = length(f - offset * 0.65);
    float brightness = smoothstep(0.36, 0.018, dist);

    float twinkle = 0.78 + 0.22 * sin(time * 2.6 + rnd * 62.83);
    
    // Icy star colors: pure white → pale blue → soft cyan
    float3 starCol = lerp(float3(0.85, 0.92, 1.0), float3(0.55, 0.78, 1.0), frac(rnd * 91.7));
    starCol = lerp(starCol, float3(0.7, 0.95, 1.0), pow(frac(rnd * 53.3), 2.5));
    
    return starCol * pow(brightness, 2.4) * twinkle * ((rnd - threshold) / (1.0 - threshold)) * 2.3;
}

float4 main(ps_in i) : SV_Target0 {
    float3 d = normalize(i.dir);
    float time = c_params.x;

    // Gentle slow rotation
    float angle = time * 0.015;
    float s = sin(angle), c = cos(angle);
    d.xy = mul(float2x2(c, -s, s, c), d.xy);

    // Slightly flatter icy plane
    float3 galDir = normalize(float3(d.x, d.y * 0.85 - d.z * 0.52, d.y * 0.52 + d.z * 0.85));

    float band = exp(-abs(galDir.z) * 5.2);
    float3 warp = float3(fbm(galDir * 2.6), fbm(galDir * 2.6 + 3.8), fbm(galDir * 2.6 + 7.9));
    float neb1 = fbm(galDir * 3.8 + warp * 1.25);
    float neb2 = fbm(galDir * 7.5 - warp * 0.95);

    // Soft icy dust lanes (lighter than hell)
    float dustLane = smoothstep(0.42, 0.72, neb2) * exp(-abs(galDir.z) * 9.0);

    // Snow / ice palette
    float3 deepSpace   = float3(0.012, 0.018, 0.035);                     // cold deep blue
    float3 outerGlow   = float3(0.18, 0.35, 0.65) * smoothstep(0.22, 0.72, neb1) * band;  // frosty blue
    float3 iceCloud    = float3(0.55, 0.82, 0.95) * smoothstep(0.48, 0.88, neb2) * band;  // cyan-white
    float3 coreSnow    = float3(0.92, 0.97, 1.0) * pow(band, 2.4) * smoothstep(0.28, 0.78, neb1); // pure snow core

    float3 color = deepSpace + outerGlow + iceCloud + coreSnow;
    color *= (1.0 - dustLane * 0.65);   // soft grey-blue rifts

    // Multi-scale cold starfield
    color += starLayer(d, 100.0, 0.91, time) * (0.55 + 1.1 * band);
    color += starLayer(d, 52.0, 0.945, time) * 1.35;
    color += starLayer(d, 24.0, 0.975, time) * 2.1;

    // Soft tone mapping (keeps the ice bright but clean)
    color = color / (1.0 + color * 0.32);
    color = pow(saturate(color), 0.97);

    return float4(color, 1.0);
}
)";
    inline const char* g_customskyrelax = R"(
cbuffer Custom : register(b6) { float4 c_params; };

struct ps_in {
    float3 dir : TEXCOORD0;
    float4 position : SV_Position;
};

// 3D Hash for stars and noise
float hash13(float3 p3) {
    p3 = frac(p3 * 0.1031);
    p3 += dot(p3, p3.zyx + 31.32);
    return frac((p3.x + p3.y) * p3.z);
}

// 3D Value Noise
float noise3D(float3 p) {
    float3 i = floor(p);
    float3 f = frac(p);
    f = f * f * (3.0 - 2.0 * f);

    float n000 = hash13(i + float3(0, 0, 0));
    float n100 = hash13(i + float3(1, 0, 0));
    float n010 = hash13(i + float3(0, 1, 0));
    float n110 = hash13(i + float3(1, 1, 0));
    float n001 = hash13(i + float3(0, 0, 1));
    float n101 = hash13(i + float3(1, 0, 1));
    float n011 = hash13(i + float3(0, 1, 1));
    float n111 = hash13(i + float3(1, 1, 1));

    float nx00 = lerp(n000, n100, f.x);
    float nx10 = lerp(n010, n110, f.x);
    float nx01 = lerp(n001, n101, f.x);
    float nx11 = lerp(n011, n111, f.x);

    float nxy0 = lerp(nx00, nx10, f.y);
    float nxy1 = lerp(nx01, nx11, f.y);

    return lerp(nxy0, nxy1, f.z);
}

// Soft Fractal Brownian Motion
float fbm(float3 p) {
    float v = 0.0;
    float amp = 0.5;
    for (int j = 0; j < 5; j++) {
        v += amp * noise3D(p);
        p = p * 2.02 + float3(11.3, 6.9, 4.7);
        amp *= 0.5;
    }
    return v;
}

// Soft dreamy star layer
float3 starLayer(float3 d, float scale, float threshold, float time) {
    float3 p = d * scale;
    float3 id = floor(p);
    float3 f = frac(p) - 0.5;

    float rnd = hash13(id);
    if (rnd < threshold) return float3(0.0, 0.0, 0.0);

    float3 offset = float3(
        frac(rnd * 17.3),
        frac(rnd * 31.7),
        frac(rnd * 47.1)
    ) - 0.5;

    float dist = length(f - offset * 0.6);
    float brightness = smoothstep(0.4, 0.025, dist);

    // Very gentle, slow twinkle
    float twinkle = 0.82 + 0.18 * sin(time * 1.8 + rnd * 48.0);
    
    // Soft pastel star colors (pale blue → soft lavender → warm cream)
    float3 starCol = lerp(float3(0.75, 0.85, 1.0), float3(0.92, 0.82, 0.95), frac(rnd * 71.3));
    starCol = lerp(starCol, float3(1.0, 0.94, 0.88), pow(frac(rnd * 39.7), 2.8));
    
    return starCol * pow(brightness, 2.6) * twinkle * ((rnd - threshold) / (1.0 - threshold)) * 1.9;
}

float4 main(ps_in i) : SV_Target0 {
    float3 d = normalize(i.dir);
    float time = c_params.x;

    // Very slow, calming rotation
    float angle = time * 0.011;
    float s = sin(angle), c = cos(angle);
    d.xy = mul(float2x2(c, -s, s, c), d.xy);

    // Soft tilted plane
    float3 galDir = normalize(float3(d.x, d.y * 0.86 - d.z * 0.51, d.y * 0.51 + d.z * 0.86));

    float band = exp(-abs(galDir.z) * 4.2);
    float3 warp = float3(fbm(galDir * 2.1), fbm(galDir * 2.1 + 3.6), fbm(galDir * 2.1 + 7.2));
    float neb1 = fbm(galDir * 3.1 + warp * 1.15);
    float neb2 = fbm(galDir * 6.2 - warp * 0.9);

    // Very soft, almost transparent dust lanes
    float dustLane = smoothstep(0.45, 0.75, neb2) * exp(-abs(galDir.z) * 7.5) * 0.45;

    // Relaxing pastel palette
    float3 deepSpace   = float3(0.025, 0.028, 0.045);                          // soft deep twilight
    float3 softBlue    = float3(0.28, 0.42, 0.72) * smoothstep(0.18, 0.68, neb1) * band;   // gentle blue
    float3 lavender    = float3(0.58, 0.38, 0.68) * smoothstep(0.38, 0.82, neb2) * band;   // soft lavender
    float3 peachCore   = float3(0.95, 0.72, 0.62) * pow(band, 2.0) * smoothstep(0.22, 0.72, neb1); // warm peach

    float3 color = deepSpace + softBlue + lavender + peachCore;
    color *= (1.0 - dustLane);   // very soft rifts

    // Soft multi-scale starfield
    color += starLayer(d, 88.0, 0.915, time) * (0.5 + 0.9 * band);
    color += starLayer(d, 46.0, 0.95, time) * 1.15;
    color += starLayer(d, 21.0, 0.978, time) * 1.7;

    // Gentle tone mapping – keeps everything soft and luminous
    color = color / (1.0 + color * 0.38);
    color = pow(saturate(color), 0.98);

    return float4(color, 1.0);
}
)";
   
    inline const char* g_customskyhell = R"(
cbuffer Custom : register(b6) { float4 c_params; };

struct ps_in {
    float3 dir : TEXCOORD0;
    float4 position : SV_Position;
};

// 3D Hash for stars and noise
float hash13(float3 p3) {
    p3 = frac(p3 * 0.1031);
    p3 += dot(p3, p3.zyx + 31.32);
    return frac((p3.x + p3.y) * p3.z);
}

// 3D Value Noise
float noise3D(float3 p) {
    float3 i = floor(p);
    float3 f = frac(p);
    f = f * f * (3.0 - 2.0 * f);

    float n000 = hash13(i + float3(0, 0, 0));
    float n100 = hash13(i + float3(1, 0, 0));
    float n010 = hash13(i + float3(0, 1, 0));
    float n110 = hash13(i + float3(1, 1, 0));
    float n001 = hash13(i + float3(0, 0, 1));
    float n101 = hash13(i + float3(1, 0, 1));
    float n011 = hash13(i + float3(0, 1, 1));
    float n111 = hash13(i + float3(1, 1, 1));

    float nx00 = lerp(n000, n100, f.x);
    float nx10 = lerp(n010, n110, f.x);
    float nx01 = lerp(n001, n101, f.x);
    float nx11 = lerp(n011, n111, f.x);

    float nxy0 = lerp(nx00, nx10, f.y);
    float nxy1 = lerp(nx01, nx11, f.y);

    return lerp(nxy0, nxy1, f.z);
}

// Fractal Brownian Motion
float fbm(float3 p) {
    float v = 0.0;
    float amp = 0.5;
    for (int j = 0; j < 5; j++) {
        v += amp * noise3D(p);
        p = p * 2.04 + float3(13.1, 7.7, 5.3);
        amp *= 0.5;
    }
    return v;
}

// Ember / hellish star layer
float3 starLayer(float3 d, float scale, float threshold, float time) {
    float3 p = d * scale;
    float3 id = floor(p);
    float3 f = frac(p) - 0.5;

    float rnd = hash13(id);
    if (rnd < threshold) return float3(0.0, 0.0, 0.0);

    float3 offset = float3(
        frac(rnd * 17.3),
        frac(rnd * 31.7),
        frac(rnd * 47.1)
    ) - 0.5;

    float dist = length(f - offset * 0.65);
    float brightness = smoothstep(0.38, 0.015, dist);

    float twinkle = 0.7 + 0.3 * sin(time * 4.2 + rnd * 62.83);
    
    // Hell star colors: deep red → molten orange → sickly yellow
    float3 starCol = lerp(float3(1.0, 0.18, 0.05), float3(1.0, 0.55, 0.12), frac(rnd * 91.7));
    starCol = lerp(starCol, float3(1.0, 0.85, 0.35), pow(frac(rnd * 43.1), 3.0));
    
    return starCol * pow(brightness, 2.2) * twinkle * ((rnd - threshold) / (1.0 - threshold)) * 2.8;
}

float4 main(ps_in i) : SV_Target0 {
    float3 d = normalize(i.dir);
    float time = c_params.x;

    // Slow ominous rotation
    float angle = time * 0.018;
    float s = sin(angle), c = cos(angle);
    d.xy = mul(float2x2(c, -s, s, c), d.xy);

    // Tilted hell plane
    float3 galDir = normalize(float3(d.x, d.y * 0.82 - d.z * 0.57, d.y * 0.57 + d.z * 0.82));

    float band = exp(-abs(galDir.z) * 3.8);
    float3 warp = float3(fbm(galDir * 2.3), fbm(galDir * 2.3 + 5.1), fbm(galDir * 2.3 + 9.7));
    float neb1 = fbm(galDir * 3.2 + warp * 1.6);
    float neb2 = fbm(galDir * 6.8 - warp * 1.3);

    // Thick black ash / sulfur rifts
    float dustLane = smoothstep(0.32, 0.62, neb2) * exp(-abs(galDir.z) * 7.5);

    // Hell palette
    float3 deepSpace   = float3(0.025, 0.004, 0.008);                    // almost black-red
    float3 outerGlow   = float3(0.55, 0.06, 0.02) * smoothstep(0.2, 0.7, neb1) * band;   // deep blood
    float3 magmaCloud  = float3(0.95, 0.22, 0.04) * smoothstep(0.4, 0.85, neb2) * band;  // lava
    float3 coreHell    = float3(1.0, 0.45, 0.08) * pow(band, 1.9) * smoothstep(0.25, 0.75, neb1); // molten core

    float3 color = deepSpace + outerGlow + magmaCloud + coreHell;
    color *= (1.0 - dustLane * 0.85);   // deep black rifts

    // Ember stars (more intense near the band)
    color += starLayer(d, 90.0, 0.88, time) * (0.7 + 1.4 * band);
    color += starLayer(d, 42.0, 0.93, time) * 1.6;
    color += starLayer(d, 18.0, 0.965, time) * 2.6;

    // Slightly harsher tone map for that scorched feel
    color = color / (1.0 + color * 0.28);
    color = pow(saturate(color), 0.92);

    return float4(color, 1.0);
}
)";
    inline const char* g_customskysaturn = R"(
cbuffer Custom : register(b6) { float4 c_params; };

struct ps_in {
    float3 dir : TEXCOORD0;
    float4 position : SV_Position;
};

// ---------------- Planet setup (tweak these) ----------------
static const float3 PLANET_DIR = float3(0.62, 0.48, 0.30); // where Saturn sits in the sky
static const float  PD   = 4.0;    // distance (local units)
static const float  PR   = 1.0;    // planet radius  (angular radius ~ PR/PD rad)
static const float  RIN  = 1.25;   // ring inner radius (in PR)
static const float  ROUT = 2.35;   // ring outer radius (in PR)

// ---------------- Noise ----------------
float hash13(float3 p3) {
    p3 = frac(p3 * 0.1031);
    p3 += dot(p3, p3.zyx + 31.32);
    return frac((p3.x + p3.y) * p3.z);
}

float noise3D(float3 p) {
    float3 i = floor(p);
    float3 f = frac(p);
    f = f * f * (3.0 - 2.0 * f);

    float n000 = hash13(i + float3(0, 0, 0));
    float n100 = hash13(i + float3(1, 0, 0));
    float n010 = hash13(i + float3(0, 1, 0));
    float n110 = hash13(i + float3(1, 1, 0));
    float n001 = hash13(i + float3(0, 0, 1));
    float n101 = hash13(i + float3(1, 0, 1));
    float n011 = hash13(i + float3(0, 1, 1));
    float n111 = hash13(i + float3(1, 1, 1));

    float nxy0 = lerp(lerp(n000, n100, f.x), lerp(n010, n110, f.x), f.y);
    float nxy1 = lerp(lerp(n001, n101, f.x), lerp(n011, n111, f.x), f.y);
    return lerp(nxy0, nxy1, f.z);
}

float fbm(float3 p) {
    float v = 0.0;
    float amp = 0.5;
    for (int j = 0; j < 5; j++) {
        v += amp * noise3D(p);
        p = p * 2.04 + float3(13.1, 7.7, 5.3);
        amp *= 0.5;
    }
    return v;
}

// ---------------- Stars ----------------
float3 starLayer(float3 d, float scale, float threshold, float time) {
    float3 p = d * scale;
    float3 id = floor(p);
    float3 f = frac(p) - 0.5;

    float rnd = hash13(id);
    if (rnd < threshold) return float3(0.0, 0.0, 0.0);

    float3 offset = float3(frac(rnd * 17.3), frac(rnd * 31.7), frac(rnd * 47.1)) - 0.5;
    float dist = length(f - offset * 0.65);
    float brightness = smoothstep(0.38, 0.015, dist);
    float twinkle = 0.8 + 0.2 * sin(time * 3.1 + rnd * 62.83);

    // blue-white -> warm white, rare orange giants
    float3 starCol = lerp(float3(0.62, 0.78, 1.0), float3(1.0, 0.94, 0.80), frac(rnd * 91.7));
    starCol = lerp(starCol, float3(1.0, 0.62, 0.32), pow(frac(rnd * 43.1), 6.0));

    return starCol * pow(brightness, 2.2) * twinkle * ((rnd - threshold) / (1.0 - threshold)) * 2.4;
}

// ---------------- Deep space + milky way ----------------
float3 Background(float3 d, float time) {
    float3 gd = normalize(float3(d.x, d.y * 0.82 - d.z * 0.57, d.y * 0.57 + d.z * 0.82));

    float band = exp(-abs(gd.z) * 3.8);
    float3 warp = float3(fbm(gd * 2.3), fbm(gd * 2.3 + 5.1), fbm(gd * 2.3 + 9.7));
    float neb1 = fbm(gd * 3.2 + warp * 1.6);
    float neb2 = fbm(gd * 6.8 - warp * 1.3);
    float dust = smoothstep(0.32, 0.62, neb2) * exp(-abs(gd.z) * 7.5);

    float3 deep  = float3(0.004, 0.006, 0.016);
    float3 outer = float3(0.05, 0.07, 0.20) * smoothstep(0.2, 0.7, neb1) * band;
    float3 mid   = float3(0.26, 0.12, 0.30) * smoothstep(0.4, 0.85, neb2) * band;
    float3 core  = float3(0.95, 0.72, 0.45) * pow(band, 2.0) * smoothstep(0.3, 0.8, neb1) * 0.32;

    float3 color = deep + outer + mid + core;
    color *= (1.0 - dust * 0.8);

    color += starLayer(d, 90.0, 0.88, time) * (0.6 + 1.4 * band);
    color += starLayer(d, 42.0, 0.93, time) * 1.5;
    color += starLayer(d, 18.0, 0.965, time) * 2.4;
    return color;
}

// ---------------- Rings ----------------
float bandMask(float w, float a, float b, float s) {
    return smoothstep(a - s, a + s, w) * (1.0 - smoothstep(b - s, b + s, w));
}

// w: 0..1 across the ring system. Returns opacity, outputs tint.
float ringDensity(float w, out float3 tint) {
    float dD = bandMask(w, 0.02, 0.12, 0.020) * 0.12;   // D ring (faint)
    float dC = bandMask(w, 0.12, 0.30, 0.020) * 0.32;   // C ring (crepe)
    float dB = bandMask(w, 0.30, 0.62, 0.015) * 0.95;   // B ring (bright, dense)
    float dA = bandMask(w, 0.69, 0.98, 0.012) * 0.72;   // A ring
    dA *= 1.0 - bandMask(w, 0.885, 0.905, 0.004) * 0.9; // Encke gap
    // Cassini division is the empty gap between 0.62 and 0.69

    float groove = 0.72 + 0.56 * noise3D(float3(w * 260.0, 3.1, 7.7));
    groove *= 0.85 + 0.30 * noise3D(float3(w * 900.0, 1.7, 2.3));

    float sum = dD + dC + dB + dA;
    float3 cD = float3(0.45, 0.42, 0.40);
    float3 cC = float3(0.50, 0.45, 0.40);
    float3 cB = float3(0.97, 0.88, 0.70);
    float3 cA = float3(0.82, 0.70, 0.52);
    tint = (cD * dD + cC * dC + cB * dB + cA * dA) / max(sum, 1e-4);
    tint *= 0.85 + 0.3 * groove;

    return saturate(sum * groove);
}

float4 main(ps_in i) : SV_Target0 {
    float3 d0 = normalize(i.dir);
    float time = c_params.x;

    // slow drift of the star field only; Saturn stays majestic and still
    float3 d = d0;
    float ang = time * 0.012;
    float s = sin(ang), c = cos(ang);
    d.xy = mul(float2x2(c, -s, s, c), d.xy);

    float3 color = Background(d, time);

    // ---- local frame looking at Saturn ----
    float3 fwd   = normalize(PLANET_DIR);
    float3 right = normalize(cross(fwd, float3(0, 0, 1)));
    float3 up    = cross(right, fwd);
    float cz = dot(d0, fwd);

    if (cz > 0.25) {
        float3 r = normalize(float3(dot(d0, right), dot(d0, up), cz));

        float3 C = float3(0, 0, PD);
        float3 L = normalize(float3(-0.75, 0.30, -0.55));  // direction to the sun
        float3 n = normalize(float3(0.16, 0.90, -0.38));   // ring plane / spin axis

        // ---- sphere ----
        float b  = -dot(C, r);
        float cc = dot(C, C) - PR * PR;
        float disc = b * b - cc;
        float tP = -b - sqrt(max(disc, 0.0));
        float dmin = length(cross(r, C));
        float cover = 1.0 - smoothstep(PR - 0.006, PR + 0.006, dmin);

        // atmospheric halo outside the limb
        float halo = exp(-max(dmin - PR, 0.0) / (PR * 0.10)) * 0.10;
        color += float3(1.0, 0.80, 0.50) * halo * (1.0 - cover);

        float3 planetCol = float3(0, 0, 0);
        if (cover > 0.0) {
            float3 P = r * tP;
            float3 N = normalize(P - C);

            float3 e1 = normalize(cross(n, float3(1, 0, 0)));
            float3 e2 = cross(n, e1);
            float lat = dot(N, n);
            float lon = atan2(dot(N, e2), dot(N, e1)) + time * 0.03;

            float turb = fbm(float3(cos(lon) * 1.6, sin(lon) * 1.6, lat * 5.0));
            float l = lat * 10.0 + (turb - 0.5) * 1.4;
            float bnd  = 0.5 + 0.5 * sin(l * 2.6);
            float fine = 0.5 + 0.5 * sin(l * 9.0 + turb * 3.0);

            float3 cA = float3(0.95, 0.85, 0.62);
            float3 cB = float3(0.78, 0.58, 0.34);
            float3 cD = float3(0.62, 0.42, 0.24);
            float3 alb = lerp(cB, cA, bnd);
            alb = lerp(alb, cD, fine * 0.25 * (1.0 - bnd));
            alb *= 0.9 + 0.2 * turb;
            float pol = smoothstep(0.72, 0.95, abs(lat));
            alb = lerp(alb, float3(0.40, 0.47, 0.55), pol * 0.7);

            float ndl = dot(N, L);
            float lit = smoothstep(-0.08, 0.45, ndl);

            // shadow of the rings cast on the planet
            float sh = 1.0;
            float dl = dot(L, n);
            if (abs(dl) > 1e-3) {
                float tS = dot(C - P, n) / dl;
                if (tS > 0.0) {
                    float3 q = P + L * tS;
                    float w = (length(q - C) / PR - RIN) / (ROUT - RIN);
                    if (w > 0.0 && w < 1.0) {
                        float3 tt;
                        sh = 1.0 - ringDensity(w, tt) * 0.9;
                    }
                }
            }

            float mu = saturate(dot(N, -r));
            float limb = lerp(0.55, 1.0, pow(mu, 0.4));
            float3 sunCol = float3(1.0, 0.95, 0.86) * 1.15;

            planetCol = alb * (lit * sh * sunCol + float3(0.012, 0.014, 0.03)) * limb;
            planetCol += pow(1.0 - mu, 3.5) * lit * float3(0.55, 0.65, 0.90) * 0.35; // blue rim
        }
        color = lerp(color, planetCol, cover);

        // ---- rings ----
        float dn = dot(r, n);
        if (abs(dn) > 1e-4) {
            float tR = dot(C, n) / dn;
            if (tR > 0.0) {
                float3 h = r * tR;
                float w = (length(h - C) / PR - RIN) / (ROUT - RIN);
                if (w > 0.0 && w < 1.0) {
                    float3 tint;
                    float dens = ringDensity(w, tint);
                    float visW = (tR < tP) ? 1.0 : (1.0 - cover);

                    // planet shadow on the ring
                    float3 oc = h - C;
                    float bb = dot(oc, L);
                    float dist = length(oc - L * bb);
                    float blocked = (bb < 0.0) ? smoothstep(PR * 1.02, PR * 0.96, dist) : 0.0;
                    float shadow = 1.0 - 0.92 * blocked;

                    float light = 0.35 + 0.75 * abs(dot(n, L));
                    float3 ringCol = tint * light * shadow * 1.2 + float3(0.004, 0.005, 0.01);

                    // unlit side: sun and viewer on opposite sides of the ring plane
                    if (dot(n, L) * dot(n, -r) < 0.0) {
                        ringCol *= 0.45;
                        ringCol += tint * float3(1.0, 0.8, 0.55) * 0.08 * shadow; // forward scatter
                        dens *= 0.8;
                    }
                    color = lerp(color, ringCol, dens * visW);
                }
            }
        }
    }

    // gentle filmic tone map
    color = color / (1.0 + color * 0.25);
    color = pow(saturate(color), 0.95);

    return float4(color, 1.0);
}
)";
    inline const char* g_EdgeDetectionPS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float resolutionX;
    float resolutionY;
    float edgeStrength;
    float threshold;
};

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

float Luma(float3 color)
{
    return dot(
        color,
        float3(0.2126, 0.7152, 0.0722)
    );
}

float SampleLuma(float2 uv)
{
    return Luma(
        SceneTexture.Sample(
            SceneSampler,
            uv
        ).rgb
    );
}

float4 main(PSInput input) : SV_TARGET
{
    float2 texel =
        float2(
            1.0 / resolutionX,
            1.0 / resolutionY
        );

    float2 uv = input.uv;

    // Sobel 3x3 kernel
    float tl = SampleLuma(uv + texel * float2(-1.0, -1.0));
    float tc = SampleLuma(uv + texel * float2( 0.0, -1.0));
    float tr = SampleLuma(uv + texel * float2( 1.0, -1.0));

    float ml = SampleLuma(uv + texel * float2(-1.0,  0.0));
    float mr = SampleLuma(uv + texel * float2( 1.0,  0.0));

    float bl = SampleLuma(uv + texel * float2(-1.0,  1.0));
    float bc = SampleLuma(uv + texel * float2( 0.0,  1.0));
    float br = SampleLuma(uv + texel * float2( 1.0,  1.0));

    float gx =
        -tl - 2.0 * ml - bl
        +tr + 2.0 * mr + br;

    float gy =
        -tl - 2.0 * tc - tr
        +bl + 2.0 * bc + br;

    float edge =
        sqrt(
            gx * gx +
            gy * gy
        );

    edge =
        smoothstep(
            threshold,
            threshold + 0.05,
            edge
        );

    edge =
        saturate(
            edge * edgeStrength
        );

    float3 original =
        SceneTexture.Sample(
            SceneSampler,
            uv
        ).rgb;

    // Black edges over the original image.
    float3 result =
        lerp(
            original,
            float3(0.0, 0.0, 0.0),
            edge
        );

    return float4(
        saturate(result),
        1.0
    );
}
)";
    inline const char* mapped_s3 = R"(
Texture2D<float4> BaseTexture : register(t14);
SamplerState BaseSampler : register(s3);

float4 main(
    float4 uv : TEXCOORD2
) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";      
        inline const char* mapped_s4 = R"(
Texture2D<float4> BaseTexture : register(t14);
SamplerState BaseSampler : register(s4);

float4 main(
    float4 uv : TEXCOORD2
) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";    
                inline const char* mapped_t_13_s0 = R"(
Texture2D<float4> BaseTexture : register(t13);
SamplerState BaseSampler : register(s0);

float4 main(
    float4 uv : TEXCOORD2
) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";    
inline const char* complex_t_14_s5 = R"(
Texture2D<float4> BaseTexture : register(t14);
SamplerState BaseSampler : register(s5);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";

                inline const char* complex_t_19_s4 = R"(
Texture2D<float4> BaseTexture : register(t19);
SamplerState BaseSampler : register(s4);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";

                inline const char* complex_t_21_s4 = R"(
Texture2D<float4> BaseTexture : register(t21);
SamplerState BaseSampler : register(s4);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";

                inline const char* complex_t_20_s4 = R"(
Texture2D<float4> BaseTexture : register(t20);
SamplerState BaseSampler : register(s4);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";

                inline const char* complex_t_22_s4 = R"(
Texture2D<float4> BaseTexture : register(t22);
SamplerState BaseSampler : register(s4);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";

                inline const char* complex_t_23_s4 = R"(
Texture2D<float4> BaseTexture : register(t23);
SamplerState BaseSampler : register(s4);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";

                inline const char* complex_t_24_s4 = R"(
Texture2D<float4> BaseTexture : register(t24);
SamplerState BaseSampler : register(s4);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";

                inline const char* complex_t_15_s1 = R"(
Texture2D<float4> BaseTexture : register(t15);
SamplerState BaseSampler : register(s1);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";
                inline const char* simple_t14_s5 = R"(
Texture2D<float4> BaseTexture : register(t14);
SamplerState BaseSampler : register(s5);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(BaseTexture.Sample(BaseSampler, uv.xy).rgb, 1.0f);
}
)";

inline const char* simple_t16_s5 = R"(
Texture2D<float4> BaseTexture : register(t16);
SamplerState BaseSampler : register(s5);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(BaseTexture.Sample(BaseSampler, uv.xy).rgb, 1.0f);
}
)";

inline const char* simple_t17_s5 = R"(
Texture2D<float4> BaseTexture : register(t17);
SamplerState BaseSampler : register(s5);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(BaseTexture.Sample(BaseSampler, uv.xy).rgb, 1.0f);
}
)";
inline const char* foliage_t14_s5 = R"(
Texture2D<float4> BaseTexture : register(t14);
SamplerState BaseSampler : register(s5);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    float4 color = BaseTexture.Sample(BaseSampler, uv.xy);

    clip(color.a - 0.5f);

    return float4(color.rgb, 1.0f);
}
)";
                inline const char* complex_t_13_s0 = R"(
Texture2D<float4> BaseTexture : register(t13);
SamplerState BaseSampler : register(s0);

float4 main(float4 uv : TEXCOORD2) : SV_Target0
{
    return float4(
        BaseTexture.Sample(BaseSampler, uv.xy).rgb,
        1.0f
    );
}
)";
    inline const char* fade_rainbow = R"(
cbuffer FrameCB : register(b6)
{
    float seed;          // unique per object
    float3 pad;
};

struct PS_INPUT {
    float4 pos : SV_Position;
};

struct PS_OUTPUT {
    float4 color : SV_Target0;
};

float3 RandomColor(float s)
{
    s = frac(s * 0.1031);
    float3 p = float3(s, s + 0.3, s + 0.7);
    p += dot(p, p.yzx + 19.19);
    return frac((p.xxy + p.yzz) * p.zyx);
}

PS_OUTPUT main(PS_INPUT input)
{
    PS_OUTPUT output;
    output.color = float4(RandomColor(seed), 1.0);
    return output;
}
)";
    inline const char* g_HalftonePS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float resolutionX;
    float resolutionY;
    float dotSize;
    float intensity;

    float contrast;
    float angle;
    float brightness;
    float pad0;
};

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

float Luma(float3 color)
{
    return dot(
        color,
        float3(0.2126, 0.7152, 0.0722)
    );
}

float2 RotateUV(float2 p, float angle)
{
    float s = sin(angle);
    float c = cos(angle);

    return float2(
        p.x * c - p.y * s,
        p.x * s + p.y * c
    );
}

float HalftonePattern(float2 uv, float value)
{
    float2 cell =
        frac(uv) - 0.5;

    float dist =
        length(cell);

    // Darker pixels produce larger dots.
    float radius =
        0.5 * sqrt(saturate(value));

    return 1.0 -
        smoothstep(
            radius - 0.03,
            radius + 0.03,
            dist
        );
}

float4 main(PSInput input) : SV_TARGET
{
    float2 uv = input.uv;

    float3 original =
        SceneTexture.Sample(
            SceneSampler,
            uv
        ).rgb;

    // Increase/decrease contrast.
    float3 adjusted =
        (original - 0.5) * contrast + 0.5;

    adjusted =
        saturate(adjusted);

    // Convert to screen-space coordinates.
    float2 screenUV =
        uv * float2(
            resolutionX,
            resolutionY
        );

    // Rotate the halftone grid.
    screenUV =
        RotateUV(
            screenUV,
            angle
        );

    // Create halftone cells.
    float2 gridUV =
        screenUV / max(dotSize, 1.0);

    float2 cellUV =
        frac(gridUV);

    // Sample at cell center for stable dots.
    float2 sampleUV =
        (floor(gridUV) + 0.5) *
        max(dotSize, 1.0) /
        float2(resolutionX, resolutionY);

    float3 cellColor =
        SceneTexture.Sample(
            SceneSampler,
            sampleUV
        ).rgb;

    cellColor =
        saturate(
            (cellColor - 0.5) *
            contrast +
            0.5
        );

    // RGB halftone dots.
    float redDot =
        HalftonePattern(
            cellUV,
            1.0 - cellColor.r
        );

    float greenDot =
        HalftonePattern(
            cellUV,
            1.0 - cellColor.g
        );

    float blueDot =
        HalftonePattern(
            cellUV,
            1.0 - cellColor.b
        );

    // Slightly offset RGB channels.
    float3 halftone =
        float3(
            redDot,
            greenDot,
            blueDot
        );

    // Mix with original.
    float3 result =
        lerp(
            original,
            halftone,
            saturate(intensity)
        );

    result *= brightness;

    return float4(
        saturate(result),
        1.0
    );
}
)";
    inline const char* g_CrosshatchingPS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float resolutionX;
    float resolutionY;
    float lineSpacing;
    float lineThickness;

    float intensity;
    float darkness;
    float angle1;
    float angle2;
};

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

float Luma(float3 c)
{
    return dot(c, float3(0.299, 0.587, 0.114));
}

// Anti-aliased hatch line.
float HatchLine(
    float2 pixelPos,
    float angle,
    float spacing,
    float thickness)
{
    float s = sin(angle);
    float c = cos(angle);

    // Rotate coordinates.
    float x =
        pixelPos.x * c -
        pixelPos.y * s;

    spacing = max(spacing, 2.0);
    thickness = max(thickness, 0.5);

    float position =
        abs(frac(x / spacing) - 0.5) * spacing;

    float aa = max(fwidth(position), 0.75);

    return 1.0 -
        smoothstep(
            thickness,
            thickness + aa,
            position
        );
}

float4 main(PSInput input) : SV_TARGET
{
    float2 uv = input.uv;

    float3 original =
        SceneTexture.Sample(
            SceneSampler,
            uv
        ).rgb;

    float luminance = Luma(original);

    // ------------------------------------------------------------
    // Pixel coordinates
    // ------------------------------------------------------------

    float2 pixelPos =
        uv * float2(
            resolutionX,
            resolutionY
        );

    // ------------------------------------------------------------
    // Darkness
    // ------------------------------------------------------------

    float dark =
        1.0 - luminance;

    // Don't hatch very bright areas.
    float hatchAmount =
        smoothstep(
            0.20,
            0.85,
            dark
        );

    // ------------------------------------------------------------
    // First hatch direction
    // ------------------------------------------------------------

    float hatch1 =
        HatchLine(
            pixelPos,
            angle1,
            lineSpacing,
            lineThickness
        );

    // ------------------------------------------------------------
    // Second hatch direction
    // Only appears in darker areas.
    // ------------------------------------------------------------

    float hatch2 =
        HatchLine(
            pixelPos,
            angle2,
            lineSpacing,
            lineThickness
        );

    float secondLayer =
        smoothstep(
            0.45,
            0.85,
            dark
        );

    // ------------------------------------------------------------
    // Third layer
    // Creates much darker areas.
    // ------------------------------------------------------------

    float hatch3 =
        HatchLine(
            pixelPos,
            angle1 + 1.570796,
            lineSpacing,
            lineThickness
        );

    float thirdLayer =
        smoothstep(
            0.70,
            0.95,
            dark
        );

    // ------------------------------------------------------------
    // Combine
    // ------------------------------------------------------------

    float hatch =
        hatch1 * hatchAmount;

    hatch +=
        hatch2 *
        secondLayer *
        0.85;

    hatch +=
        hatch3 *
        thirdLayer *
        0.65;

    hatch =
        saturate(hatch);

    hatch *=
        saturate(intensity);

    // ------------------------------------------------------------
    // Ink
    // ------------------------------------------------------------

    float3 inkColor =
        float3(0.08, 0.07, 0.06);

    float3 result =
        lerp(
            original,
            inkColor,
            hatch * darkness
        );

    return float4(
        saturate(result),
        1.0
    );
}
)";
    inline const char* g_PaintingBWPS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float resolutionX;
    float resolutionY;
    float contrast;
    float threshold;

    float posterize;
    float inkStrength;
    float paperBrightness;
    float time;
};

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

// ------------------------------------------------------------
// Cheap procedural noise
// ------------------------------------------------------------

float Hash(float2 p)
{
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);

    return frac(p.x * p.y);
}

float Noise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);

    f = f * f * (3.0 - 2.0 * f);

    float a = Hash(i);
    float b = Hash(i + float2(1.0, 0.0));
    float c = Hash(i + float2(0.0, 1.0));
    float d = Hash(i + float2(1.0, 1.0));

    return lerp(
        lerp(a, b, f.x),
        lerp(c, d, f.x),
        f.y
    );
}

// ------------------------------------------------------------
// Luminance
// ------------------------------------------------------------

float Luma(float3 color)
{
    return dot(
        color,
        float3(0.299, 0.587, 0.114)
    );
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------

float4 main(PSInput input) : SV_TARGET
{
    float2 uv = input.uv;

    float3 color =
        SceneTexture.Sample(
            SceneSampler,
            uv
        ).rgb;

    // --------------------------------------------------------
    // Grayscale
    // --------------------------------------------------------

    float gray = Luma(color);

    // --------------------------------------------------------
    // Contrast
    // --------------------------------------------------------

    gray =
        (gray - 0.5) *
        contrast +
        0.5;

    gray = saturate(gray);

    // --------------------------------------------------------
    // Paint-like tonal steps
    // --------------------------------------------------------

    float levels =
        max(posterize, 2.0);

    gray =
        floor(
            gray * levels
        ) / levels;

    // --------------------------------------------------------
    // Soft paper / paint variation
    // --------------------------------------------------------

    float2 pixel =
        uv *
        float2(
            resolutionX,
            resolutionY
        );

    float n =
        Noise(
            pixel * 0.025 +
            time * 0.15
        );

    // Very subtle texture.
    gray +=
        (n - 0.5) *
        0.035;

    // --------------------------------------------------------
    // Ink shadows
    // --------------------------------------------------------

    float shadow =
        1.0 - gray;

    shadow =
        smoothstep(
            threshold,
            0.9,
            shadow
        );

    // Make dark areas more "ink-like".
    gray -=
        shadow *
        inkStrength *
        0.12;

    // --------------------------------------------------------
    // Slight paper lift
    // --------------------------------------------------------

    gray =
        lerp(
            gray,
            1.0,
            0.035 * paperBrightness
        );

    gray = saturate(gray);

    // --------------------------------------------------------
    // Black & white
    // --------------------------------------------------------

    float3 result =
        float3(
            gray,
            gray,
            gray
        );

    return float4(
        result,
        1.0
    );
}
)";
    inline const char* g_BloomBlurPS = R"(
Texture2D SceneTexture : register(t0);
Texture2D BloomTexture : register(t1);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float2 texelSize;
    float  bloomStrength;
    float  time;
};

float3 SampleBloom(float2 uv)
{
    return BloomTexture.Sample(
        SceneSampler,
        saturate(uv)
    ).rgb;
}

float4 main(float4 pos : SV_POSITION, float2 uv : TEXCOORD0) : SV_TARGET
{
    float3 original =
        SceneTexture.Sample(
            SceneSampler,
            uv
        ).rgb;

    // ---------------------------------------------------------
    // Tight 5-tap bloom
    // ---------------------------------------------------------

    float2 px = texelSize;

    float3 bloom =
        SampleBloom(uv) * 0.40;

    bloom +=
        SampleBloom(uv + float2(px.x, 0.0)) * 0.15;

    bloom +=
        SampleBloom(uv - float2(px.x, 0.0)) * 0.15;

    bloom +=
        SampleBloom(uv + float2(0.0, px.y)) * 0.15;

    bloom +=
        SampleBloom(uv - float2(0.0, px.y)) * 0.15;

    // ---------------------------------------------------------
    // Very small secondary spread
    // ---------------------------------------------------------

    float3 soft =
        SampleBloom(uv + px * 2.0) +
        SampleBloom(uv - px * 2.0) +
        SampleBloom(uv + float2(px.x * 2.0, -px.y * 2.0)) +
        SampleBloom(uv + float2(-px.x * 2.0, px.y * 2.0));

    soft *= 0.025;

    bloom += soft;

    // ---------------------------------------------------------
    // Keep bloom from becoming a huge fog
    // ---------------------------------------------------------

    bloom = max(bloom, 0.0);

    float3 result =
        original +
        bloom * bloomStrength;

    return float4(
        saturate(result),
        1.0
    );
}
)";
    inline const char* g_AsciiPS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float resolutionX;
    float resolutionY;
    float intensity;   // unused (kept so the cbuffer layout doesn't change)
    float cellSize;
    float monochrome;  // unused (kept so the cbuffer layout doesn't change)
    float pad0;
    float pad1;
    float pad2;
};

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

// 5x5 bitmask character
float character(int n, float2 p)
{
    p = floor(p * float2(-4.0, -4.0) + 2.5);

    if (p.x < 0.0 || p.x > 4.0 || p.y < 0.0 || p.y > 4.0)
        return 0.0;

    int a = (int)(p.x + 5.0 * p.y);
    return ((n >> a) & 1) ? 1.0 : 0.0;
}

float4 main(PSInput input) : SV_TARGET
{
    float2 uv  = input.uv;
    float2 res = float2(resolutionX, resolutionY);
    float  cs  = max(cellSize, 4.0);

    // Sample the scene at the center of each character cell
    float2 cellUV = (floor(uv * res / cs) + 0.5) * cs / res;
    float3 col    = SceneTexture.Sample(SceneSampler, cellUV).rgb;
    float  gray   = dot(col, float3(0.299, 0.587, 0.114));

    // Brightness -> character bit pattern
    int n = 0;                     // (space)
    if (gray > 0.10) n = 4096;     // .
    if (gray > 0.20) n = 65600;    // :
    if (gray > 0.30) n = 332772;   // *
    if (gray > 0.40) n = 15255086; // o
    if (gray > 0.50) n = 23385164; // &
    if (gray > 0.60) n = 15252014; // 8
    if (gray > 0.70) n = 13199452; // @
    if (gray > 0.80) n = 11512810; // #

    // Local UV inside the character cell
    float2 p = fmod(uv * res / (cs * 0.5), 2.0) - 1.0;
    float mask = character(n, p);

    // cmd style: black background, light gray text (use 1.0 for pure white)
    const float3 textColor = float3(0.8, 0.8, 0.8);
    float3 result = mask * textColor;

    return float4(result, 1.0);
}
)";
    inline const char* g_AmbientLightPS = R"(
Texture2D SceneTexture : register(t0);
Texture2D DepthTexture : register(t1);

SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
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

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

// ------------------------------------------------------------
// Utility
// ------------------------------------------------------------

float Luma(float3 c)
{
    return dot(
        c,
        float3(
            0.2126,
            0.7152,
            0.0722
        )
    );
}

float Hash(float2 p)
{
    p = frac(
        p * float2(
            123.34,
            456.21
        )
    );

    p += dot(
        p,
        p + 45.32
    );

    return frac(
        p.x * p.y
    );
}

// ------------------------------------------------------------
// Depth
// ------------------------------------------------------------

float LinearDepth(float depth)
{
    float nearPlane = 0.1;
    float farPlane =
        max(
            maxDistance,
            1.0
        );

    return
        (nearPlane * farPlane) /
        max(
            farPlane -
            depth *
            (farPlane - nearPlane),
            0.0001
        );
}

float GetDepth(float2 uv)
{
    return LinearDepth(
        DepthTexture.Sample(
            SceneSampler,
            saturate(uv)
        ).r
    );
}

float3 GetColor(float2 uv)
{
    return SceneTexture.Sample(
        SceneSampler,
        saturate(uv)
    ).rgb;
}

// ------------------------------------------------------------
// Approximate screen-space normal
// ------------------------------------------------------------

float3 GetNormal(float2 uv)
{
    float2 texel =
        1.0 /
        float2(
            resolutionX,
            resolutionY
        );

    float center =
        GetDepth(uv);

    float left =
        GetDepth(
            uv - float2(
                texel.x,
                0.0
            )
        );

    float right =
        GetDepth(
            uv + float2(
                texel.x,
                0.0
            )
        );

    float up =
        GetDepth(
            uv - float2(
                0.0,
                texel.y
            )
        );

    float down =
        GetDepth(
            uv + float2(
                0.0,
                texel.y
            )
        );

    float3 normal;

    normal.x = left - right;
    normal.y = up - down;
    normal.z = 1.0;

    return normalize(normal);
}

// ------------------------------------------------------------
// Saturation
// ------------------------------------------------------------

float3 ApplySaturation(
    float3 color,
    float amount)
{
    float luma = Luma(color);

    return lerp(
        luma.xxx,
        color,
        amount
    );
}

// ------------------------------------------------------------
// Ambient Light
// ------------------------------------------------------------

float3 CalculateAmbient(
    float2 uv,
    float3 normal,
    float centerDepth,
    out float occlusion)
{
    static const float2 directions[12] =
    {
        float2( 1.000,  0.000),
        float2(-1.000,  0.000),

        float2( 0.000,  1.000),
        float2( 0.000, -1.000),

        float2( 0.707,  0.707),
        float2(-0.707,  0.707),

        float2( 0.707, -0.707),
        float2(-0.707, -0.707),

        float2( 0.923,  0.382),
        float2(-0.923,  0.382),

        float2( 0.923, -0.382),
        float2(-0.923, -0.382)
    };

    int sampleCount =
        clamp(
            (int)samples,
            4,
            12
        );

    float3 ambient = 0.0;

    float blocked = 0.0;

    float totalWeight = 0.0;

    float2 texel =
        1.0 /
        float2(
            resolutionX,
            resolutionY
        );

    // Small temporal rotation.
    float noise =
        Hash(
            floor(
                uv *
                float2(
                    resolutionX,
                    resolutionY
                )
            )
        );

    [loop]
    for (int d = 0; d < 12; ++d)
    {
        if (d >= sampleCount)
            break;

        float2 dir =
            directions[d];

        [loop]
        for (int s = 1; s <= 6; ++s)
        {
            float step =
                (float)s / 6.0;

            float sampleRadius =
                radius * step;

            // Slight jitter prevents visible rings.
            float jitter =
                (noise - 0.5) *
                texel.x *
                2.0;

            float2 sampleUV =
                uv +
                dir *
                (sampleRadius + jitter);

            if (sampleUV.x < 0.0 ||
                sampleUV.x > 1.0 ||
                sampleUV.y < 0.0 ||
                sampleUV.y > 1.0)
            {
                continue;
            }

            float sampleDepth =
                GetDepth(sampleUV);

            float depthDifference =
                centerDepth -
                sampleDepth;

            // Depth similarity.
            float depthWeight =
                exp(
                    -abs(depthDifference) *
                    3.0
                );

            // Hemisphere weighting.
            float3 sampleDir =
                normalize(
                    float3(
                        dir.x,
                        dir.y,
                        1.0
                    )
                );

            float normalWeight =
                saturate(
                    dot(
                        normal,
                        sampleDir
                    )
                );

            float weight =
                depthWeight *
                normalWeight;

            // ------------------------------------------------
            // Nearby geometry in front contributes occlusion.
            // ------------------------------------------------

            float isBlocked =
                step(
                    0.0,
                    depthDifference
                );

            blocked +=
                isBlocked *
                weight;

            // ------------------------------------------------
            // Color bleeding
            // ------------------------------------------------

            float3 sampleColor =
                GetColor(sampleUV);

            float sampleLuma =
                Luma(sampleColor);

            // Bright pixels illuminate surroundings more.
            float lightContribution =
                sampleLuma *
                (1.0 - isBlocked);

            ambient +=
                sampleColor *
                lightContribution *
                weight;

            totalWeight +=
                weight;
        }
    }

    if (totalWeight > 0.0001)
    {
        ambient /=
            totalWeight;

        blocked /=
            totalWeight;
    }

    occlusion =
        saturate(blocked);

    return ambient;
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------

float4 main(PSInput input) : SV_TARGET
{
    float2 uv =
        input.uv;

    float3 original =
        GetColor(uv);

    float rawDepth =
        DepthTexture.Sample(
            SceneSampler,
            uv
        ).r;

    // Don't affect sky/background.
    if (rawDepth >= 0.9999)
    {
        return float4(
            original,
            1.0
        );
    }

    float depth =
        LinearDepth(rawDepth);

    float3 normal =
        GetNormal(uv);

    float occlusion = 0.0;

    float3 ambient =
        CalculateAmbient(
            uv,
            normal,
            depth,
            occlusion
        );

    // --------------------------------------------------------
    // Distance fade
    // --------------------------------------------------------

    float distanceFade =
        1.0 -
        saturate(
            depth /
            max(
                maxDistance,
                0.0001
            )
        );

    distanceFade =
        pow(
            distanceFade,
            max(
                fade,
                0.001
            )
        );

    // --------------------------------------------------------
    // ReShade-style ambient color processing
    // --------------------------------------------------------

    ambient =
        ApplySaturation(
            ambient,
            saturation
        );

    ambient *=
        brightness;

    // Contrast
    ambient =
        (ambient - 0.5) *
        contrast +
        0.5;

    ambient =
        max(
            ambient,
            0.0
        );

    // --------------------------------------------------------
    // Ambient contribution
    // --------------------------------------------------------

    float3 ambientLight =
        ambient *
        intensity *
        distanceFade;

    // --------------------------------------------------------
    // Soft AO component
    //
    // Keep this relatively weak so the effect behaves more
    // like ambient light than a traditional AO shader.
    // --------------------------------------------------------

    float ao =
        occlusion *
        0.35 *
        intensity *
        distanceFade;

    float3 result =
        original *
        (1.0 - ao);

    result +=
        ambientLight;

    return float4(
        saturate(result),
        1.0
    );
}
)";
    inline const char* rcas = R"(
#define A_GPU 1
#define A_HLSL 1
#define FSR_RCAS_F 1

#include "ffx_a.h"

Texture2D<float4> InputTexture : register(t0);

cbuffer RCASConstants : register(b0)
{
    uint4 RcasCon;
};

AF4 FsrRcasLoadF(ASU2 p)
{
    return InputTexture.Load(int3(p, 0));
}

void FsrRcasInputF(
    inout AF1 r,
    inout AF1 g,
    inout AF1 b)
{
}

#include "ffx_fsr1.h"

float4 main(float4 position : SV_Position) : SV_Target
{
    uint2 pixel = uint2(position.xy);

    float3 color;

    FsrRcasF(
        color.r,
        color.g,
        color.b,
        pixel,
        RcasCon
    );

    return float4(color, 1.0);
}
)";
    inline const char* g_TemperaturePS = R"(
Texture2D SceneTexture : register(t0);
SamplerState SceneSampler : register(s0);

cbuffer Constants : register(b0)
{
    float temperature;   // -1.0 = cold (blue), 0.0 = neutral, +1.0 = warm (orange)
    float strength;      // overall effect strength 0..1 (usually keep at 1.0)
    float preserveLuma;  // 0 = pure filter, 1 = try to keep original brightness
    float pad0;
};

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

float Luma(float3 c)
{
    return dot(c, float3(0.2126, 0.7152, 0.0722));
}

float4 main(PSInput input) : SV_TARGET
{
    float3 color = SceneTexture.Sample(SceneSampler, input.uv).rgb;

    // Soft clamp the control so extreme values still look natural
    float t = saturate(temperature * 0.5 + 0.5);   // map -1..1 → 0..1
    t = smoothstep(0.0, 1.0, t);

    // Classic warm / cold filters
    // Warm  → boost red/orange, slightly reduce blue
    // Cold  → boost blue/cyan, slightly reduce red
    float3 warmFilter = float3(1.08, 0.97, 0.82);   // soft orange
    float3 coldFilter = float3(0.82, 0.95, 1.12);   // soft blue

    float3 filter = lerp(coldFilter, warmFilter, t);

    // Apply filter
    float3 filtered = color * filter;

    // Optional luminance preservation (prevents the image from getting too dark/bright)
    float originalLuma = Luma(color);
    float filteredLuma = Luma(filtered);
    filtered *= (originalLuma + 1e-5) / (filteredLuma + 1e-5);

    // Mix between original and filtered based on strength
    float3 result = lerp(color, filtered, saturate(strength));

    // Final mild luminance restore if requested
    result = lerp(result, result * (originalLuma / (Luma(result) + 1e-5)), preserveLuma);

    return float4(saturate(result), 1.0);
}
)";
    inline const char* g_MotionBlurPS = R"(
Texture2D CurrentFrame  : register(t0);
Texture2D PreviousFrame : register(t1);
SamplerState LinearSampler : register(s0);

cbuffer Constants : register(b0)
{
    float resolutionX;
    float resolutionY;
    float intensity;      // overall strength 0..1
    float threshold;      // how much change is needed to blur (0.01 - 0.06)

    float softFalloff;    // higher = softer transition
    float samples;        // 4..16 recommended
    float pad0;
    float pad1;
};

struct PSInput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

float4 main(PSInput input) : SV_TARGET
{
    float2 uv = input.uv;
    float2 texel = 1.0 / float2(resolutionX, resolutionY);

    float3 current  = CurrentFrame.Sample(LinearSampler, uv).rgb;
    float3 previous = PreviousFrame.Sample(LinearSampler, uv).rgb;

    // -------------------------------------------------
    // Pixel difference
    // -------------------------------------------------
    float3 delta = abs(current - previous);
    float  diff  = max(delta.r, max(delta.g, delta.b));

    // Only blur pixels that moved enough
    float blurMask = smoothstep(threshold, threshold + softFalloff, diff);
    blurMask *= intensity;

    // Early out if almost nothing changed
    if (blurMask < 0.001)
        return float4(current, 1.0);

    // -------------------------------------------------
    // Simple directional blur along the change vector
    // -------------------------------------------------
    float2 motionDir = float2(delta.r - delta.b, delta.g - delta.b); // rough direction
    float  len = length(motionDir);

    if (len > 0.0001)
        motionDir /= len;
    else
        motionDir = float2(1.0, 0.0);

    // Scale by how much it changed + intensity
    float2 offsetStep = motionDir * blurMask * 0.008 * (resolutionY / 1080.0);

    int sampleCount = clamp((int)samples, 3, 16);

    float3 color = current;
    float totalWeight = 1.0;

    [loop]
    for (int i = 1; i <= sampleCount; ++i)
    {
        float t = (float)i / (float)sampleCount;
        float weight = 1.0 - t;               // triangular falloff

        float2 sampleUV = saturate(uv + offsetStep * (float)i);

        float3 sampleColor = CurrentFrame.Sample(LinearSampler, sampleUV).rgb;

        color += sampleColor * weight;
        totalWeight += weight;
    }

    color /= totalWeight;

    // Mix only the moving parts
    float3 result = lerp(current, color, blurMask);

    return float4(saturate(result), 1.0);
}
)";
    inline const char* extrapolationShader = R"(
Texture2D CurrentFrame  : register(t0);
Texture2D PreviousFrame : register(t1);
SamplerState LinearSampler : register(s0);

cbuffer ExtrapolationSettings : register(b0)
{
    float2 texelSize;
    float  strength;
    float  threshold;
};

float Luma(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }

static const float2 kTaps[5] = {
    float2(0, 0), float2(-2, 0), float2(2, 0), float2(0, -2), float2(0, 2)
};

float PatchCost(float curL[5], float2 uv, float2 offPx)
{
    float c = 0;
    [unroll]
    for (int i = 0; i < 5; ++i)
    {
        float2 p = uv + (offPx + kTaps[i]) * texelSize;
        c += abs(curL[i] - Luma(PreviousFrame.SampleLevel(LinearSampler, p, 0).rgb));
    }
    return c * 0.2 + length(offPx) * 0.002;   // small bias toward zero motion
}

float4 main(float4 pos : SV_POSITION, float2 uv : TEXCOORD0) : SV_TARGET
{
    float3 current = CurrentFrame.SampleLevel(LinearSampler, uv, 0).rgb;

    // Cache current-frame patch luma once
    float curL[5];
    [unroll]
    for (int t = 0; t < 5; ++t)
        curL[t] = Luma(CurrentFrame.SampleLevel(LinearSampler, uv + kTaps[t] * texelSize, 0).rgb);

    // ---- Coarse search (step 2) ----
    float2 best = 0; float bestC = 1e6;
    [loop]
    for (int y = -6; y <= 6; y += 2)
        [loop]
        for (int x = -6; x <= 6; x += 2)
        {
            float c = PatchCost(curL, uv, float2(x, y));
            if (c < bestC) { bestC = c; best = float2(x, y); }
        }

    // ---- Integer refine ----
    float2 center = best;
    [unroll]
    for (int ry = -1; ry <= 1; ++ry)
        [unroll]
        for (int rx = -1; rx <= 1; ++rx)
        {
            float2 o = center + float2(rx, ry);
            float c = PatchCost(curL, uv, o);
            if (c < bestC) { bestC = c; best = o; }
        }

    // ---- Sub-pixel refine (parabola fit per axis) ----
    float cC = bestC;
    float cL = PatchCost(curL, uv, best + float2(-1, 0));
    float cR = PatchCost(curL, uv, best + float2( 1, 0));
    float cU = PatchCost(curL, uv, best + float2(0, -1));
    float cD = PatchCost(curL, uv, best + float2(0,  1));
    float2 sub;
    sub.x = 0.5 * (cL - cR) / max(cL - 2.0 * cC + cR, 1e-5);
    sub.y = 0.5 * (cU - cD) / max(cU - 2.0 * cC + cD, 1e-5);
    best += clamp(sub, -0.5, 0.5);

    // ---- Confidence ----
    float confidence = 1.0 - saturate(bestC / max(threshold, 0.001));
    confidence *= confidence;

    // ---- Prediction: sample current frame BEHIND the motion ----
    float2 srcUV = uv + best * texelSize * strength;
    float3 predicted = CurrentFrame.SampleLevel(LinearSampler, srcUV, 0).rgb;

    // Neighbourhood clamp kills ghosting without blurring
    float3 mn = current, mx = current;
    [unroll]
    for (int j = -1; j <= 1; ++j)
        [unroll]
        for (int i = -1; i <= 1; ++i)
        {
            float3 n = CurrentFrame.SampleLevel(LinearSampler, uv + float2(i, j) * texelSize * 2.0, 0).rgb;
            mn = min(mn, n); mx = max(mx, n);
        }
    predicted = clamp(predicted, mn, mx);

    // Fade out near screen edges (no valid data beyond them)
    float2 e = min(srcUV, 1.0 - srcUV);
    confidence *= saturate(min(e.x, e.y) * 50.0);

    return float4(lerp(current, predicted, confidence), 1.0);
}
)";
}