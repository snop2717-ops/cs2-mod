#pragma once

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

    inline const char* g_MotionBlurPS = R"(
        Texture2D SceneTexture : register(t0);
        SamplerState SceneSampler : register(s0);

        cbuffer Constants : register(b0)
        {
            float  strength;
            float  motionAmount;
            float2 direction;
            float2 resolution;
        };

        float4 main(float4 pos : SV_POSITION, float2 uv : TEXCOORD0) : SV_TARGET
        {
            float3 center = SceneTexture.Sample(SceneSampler, uv).rgb;

            // No blur when almost still
            if (motionAmount < 0.035)
                return float4(center, 1.0);

            float2 texel = 1.0 / resolution;

            // Scale the blur length
            float2 dir =
                direction *
                texel *
                motionAmount *
                strength *
                11.0;

            // High quality weighted samples
            const int samples = 9;

            float3 result = 0.0;
            float totalWeight = 0.0;

            [unroll]
            for (int i = -samples; i <= samples; ++i)
            {
                float t = (float)i / (float)samples;
                float weight = exp(-t * t * 3.5);

                // Nice Gaussian falloff
                float2 offset = dir * t;

                result +=
                    SceneTexture.Sample(
                        SceneSampler,
                        uv + offset
                    ).rgb * weight;

                totalWeight += weight;
            }

            result /= totalWeight;

            // Slight mix with original to keep sharpness
            result = lerp(
                center,
                result,
                saturate(motionAmount * 1.4)
            );

            return float4(result, 1.0);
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

// Cheap hash-based noise
float Hash21(float2 p)
{
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

static const float weights[5] =
{
    0.227027,
    0.1945946,
    0.1216216,
    0.054054,
    0.016216
};

float3 GaussianBlur(float2 uv, float2 dir)
{
    float3 result =
        BloomTexture.Sample(SceneSampler, uv).rgb * weights[0];

    [unroll]
    for (int i = 1; i < 5; ++i)
    {
        float2 offset = dir * (float)i;

        result += BloomTexture.Sample(
            SceneSampler, uv + offset
        ).rgb * weights[i];

        result += BloomTexture.Sample(
            SceneSampler, uv - offset
        ).rgb * weights[i];
    }

    return result;
}

float4 main(float4 pos : SV_POSITION, float2 uv : TEXCOORD0) : SV_TARGET
{
    float3 original = SceneTexture.Sample(SceneSampler, uv).rgb;

    // -----------------------------------------
    // Tiny 1-pixel random bloom movement
    // -----------------------------------------

    float2 pixel = floor(pos.xy);

    float2 noise = float2(
        Hash21(pixel + floor(time * 12.0)),
        Hash21(pixel + float2(91.7, 37.2) + floor(time * 12.0))
    );

    // -0.5 ... +0.5 pixel
    noise = noise - 0.5;

    // Keep it subtle: max ~0.35 pixel movement
    float2 jitter = noise * texelSize * 0.7;

    float2 bloomUV = uv + jitter;

    float3 bloom = 0;

    bloom += GaussianBlur(
        bloomUV,
        float2(texelSize.x, 0.0)
    );

    bloom += GaussianBlur(
        bloomUV,
        float2(0.0, texelSize.y)
    );

    bloom *= 0.5;

    bloom += GaussianBlur(
        bloomUV,
        float2(texelSize.x * 3.0, 0.0)
    ) * 0.35;

    bloom += GaussianBlur(
        bloomUV,
        float2(0.0, texelSize.y * 3.0)
    ) * 0.35;

    float3 result = original + bloom * bloomStrength;

    return float4(saturate(result), 1.0);
}
)";

}