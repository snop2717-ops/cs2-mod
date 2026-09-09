#include "pch.h"
#include "Fonts.h"
#include "IconsPhosphor.h"

#include "EmbeddedAssets/Inter_Regular.h"
#include "EmbeddedAssets/Inter_SemiBold.h"
#include "EmbeddedAssets/Phosphor_Regular.h"

namespace
{
    constexpr char kBase85Alphabet[] =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!#$%&()*+-;<=>?@^_`{|}~";

    int Base85Value(char c)
    {
        static int table[256];
        static bool initialized = false;
        if (!initialized)
        {
            memset(table, -1, sizeof(table));
            for (int i = 0; i < 85; i++)
                table[(unsigned char)kBase85Alphabet[i]] = i;
            initialized = true;
        }
        return table[(unsigned char)c];
    }

    void* DecodeBase85Font(const char* encoded, unsigned int decodedSize)
    {
        unsigned char* out = (unsigned char*)IM_ALLOC(decodedSize);
        size_t outPos = 0;
        size_t i = 0;
        while (outPos < decodedSize)
        {
            unsigned int value = 0;
            for (int j = 0; j < 5; j++)
                value = value * 85 + (unsigned int)Base85Value(encoded[i + j]);

            for (int j = 0; j < 4 && outPos < decodedSize; j++)
                out[outPos++] = (unsigned char)(value >> (24 - j * 8));

            i += 5;
        }
        return out;
    }

    ImFont* AddTextWithIcons(ImGuiIO& io, const char* textData, unsigned int textSize, float sizePixels)
    {
        ImFontConfig textCfg;
        textCfg.OversampleH = 3;
        textCfg.OversampleV = 3;
        textCfg.FontDataOwnedByAtlas = true;

        void* text = DecodeBase85Font(textData, textSize);
        ImFont* font = io.Fonts->AddFontFromMemoryTTF(text, (int)textSize, sizePixels, &textCfg);

        static const ImWchar iconRanges[] = { ICON_MIN_PH, ICON_MAX_PH, 0 };

        ImFontConfig iconCfg;
        iconCfg.MergeMode = true;
        iconCfg.PixelSnapH = true;
        iconCfg.OversampleH = 2;
        iconCfg.OversampleV = 2;
        iconCfg.GlyphMinAdvanceX = sizePixels;
        iconCfg.FontDataOwnedByAtlas = true;

        void* icons = DecodeBase85Font(Phosphor_Regular_data_base85, Phosphor_Regular_size);
        io.Fonts->AddFontFromMemoryTTF(icons, (int)Phosphor_Regular_size, sizePixels, &iconCfg, iconRanges);

        return font;
    }
}

void fonts::Load(ImGuiIO& io)
{
    fonts::Body = AddTextWithIcons(io, Inter_Regular_data_base85, Inter_Regular_size, 16.0f);
    fonts::Header = AddTextWithIcons(io, Inter_SemiBold_data_base85, Inter_SemiBold_size, 20.0f);

    io.Fonts->Build();
    io.FontDefault = fonts::Body;
}
