#include "pch.h"
#include <cctype>
#include <d3dcompiler.h>

#if KIERO_INCLUDE_D3D11

typedef long(__stdcall* Present)(IDXGISwapChain*, UINT, UINT);
static Present oPresent = NULL;

namespace
{
    constexpr float kSidebarWidth = 190.0f;
    constexpr float kTitleBarHeight = 52.0f;
    const ImVec2 kWindowSize = ImVec2(860.0f, 560.0f);

    const ImVec4 kAccent = ImVec4(1.f, 1.f, 1.f, 1.f);
    static bool init2 = false;

    static ID3D11Device* device = nullptr;
    static ID3D11DeviceContext* context = nullptr;
    static ID3D11RenderTargetView* renderTargetView = nullptr;

    static std::string cfilepath = GetSteamPath() + "/imgui.ini";
    enum class Tab
    {
        Gameplay,
        Sound,
        Graphics,
        Perfomance,
        ViewModel,
        Skins,
        ProfileCheck,
    };

    struct TabInfo
    {
        Tab tab;
        const char* icon;
        const char* label;
    };

    constexpr TabInfo kTabs[] = {
        { Tab::Gameplay, ICON_PH_GAME_CONTROLLER, "Gameplay" },
        { Tab::Sound, ICON_PH_SPEAKER_HIGH, "Sounds" },
        { Tab::Graphics, ICON_PH_GRAPHICS_CARD, "Graphics" },
        { Tab::Perfomance, ICON_PH_GAME_CONTROLLER, "Perfomance" },
        { Tab::ViewModel, ICON_PH_EYE, "Viewmodel" },
        { Tab::Skins, ICON_PH_SPRAY_BOTTLE, "Skins" },
        { Tab::ProfileCheck, ICON_PH_DETECTIVE, "Lobby Check" },
    };

    Tab g_currentTab = Tab::Gameplay;

    ImU32 Col(const ImVec4& c, float alphaMul = 1.0f)
    {
        return ImGui::GetColorU32(ImVec4(c.x, c.y, c.z, c.w * alphaMul));
    }

    void ApplyTheme()
    {
        ImGuiStyle& s = ImGui::GetStyle();
        ImVec4* colors = s.Colors;

        s.WindowPadding = ImVec2(0.0f, 0.0f);
        s.FramePadding = ImVec2(10.0f, 7.0f);
        s.ItemSpacing = ImVec2(8.0f, 12.0f);
        s.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
        s.IndentSpacing = 18.0f;
        s.ScrollbarSize = 10.0f;
        s.GrabMinSize = 10.0f;

        s.WindowRounding = 12.0f;
        s.ChildRounding = 8.0f;
        s.FrameRounding = 6.0f;
        s.PopupRounding = 8.0f;
        s.ScrollbarRounding = 8.0f;
        s.GrabRounding = 6.0f;

        s.WindowBorderSize = 1.0f;
        s.ChildBorderSize = 0.0f;
        s.FrameBorderSize = 0.0f;
        s.PopupBorderSize = 1.0f;

        colors[ImGuiCol_Text] = ImVec4(0.92f, 0.93f, 0.95f, 1.00f);
        colors[ImGuiCol_TextDisabled] = ImVec4(0.45f, 0.47f, 0.51f, 1.00f);

        colors[ImGuiCol_WindowBg] = ImVec4(0.055f, 0.055f, 0.065f, 1.00f);
        colors[ImGuiCol_ChildBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.07f, 0.08f, 0.98f);

        colors[ImGuiCol_Border] = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
        colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

        colors[ImGuiCol_FrameBg] = ImVec4(1.00f, 1.00f, 1.00f, 0.05f);
        colors[ImGuiCol_FrameBgHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.08f);
        colors[ImGuiCol_FrameBgActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.11f);

        colors[ImGuiCol_TitleBg] = colors[ImGuiCol_WindowBg];
        colors[ImGuiCol_TitleBgActive] = colors[ImGuiCol_WindowBg];
        colors[ImGuiCol_TitleBgCollapsed] = colors[ImGuiCol_WindowBg];

        colors[ImGuiCol_MenuBarBg] = ImVec4(0.05f, 0.05f, 0.06f, 1.00f);

        colors[ImGuiCol_ScrollbarBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        colors[ImGuiCol_ScrollbarGrab] = ImVec4(1.00f, 1.00f, 1.00f, 0.10f);
        colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.16f);
        colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.22f);

        colors[ImGuiCol_CheckMark] = kAccent;
        colors[ImGuiCol_SliderGrab] = kAccent;
        colors[ImGuiCol_SliderGrabActive] = ImVec4(0.60f, 0.68f, 1.00f, 1.00f);

        colors[ImGuiCol_Button] = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
        colors[ImGuiCol_ButtonHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.10f);
        colors[ImGuiCol_ButtonActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.14f);

        colors[ImGuiCol_Header] = ImVec4(kAccent.x, kAccent.y, kAccent.z, 0.16f);
        colors[ImGuiCol_HeaderHovered] = ImVec4(kAccent.x, kAccent.y, kAccent.z, 0.24f);
        colors[ImGuiCol_HeaderActive] = ImVec4(kAccent.x, kAccent.y, kAccent.z, 0.32f);

        colors[ImGuiCol_Separator] = ImVec4(1.00f, 1.00f, 1.00f, 0.08f);
        colors[ImGuiCol_SeparatorHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.14f);
        colors[ImGuiCol_SeparatorActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.18f);

        colors[ImGuiCol_ResizeGrip] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        colors[ImGuiCol_ResizeGripActive] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    }

    bool NavItem(const char* icon, const char* label, bool active)
    {
        ImGui::PushID(label);

        ImVec2 size = ImVec2(kSidebarWidth - 16.0f, 40.0f);
        ImVec2 cursor = ImGui::GetCursorScreenPos();
        ImVec2 rectMax = ImVec2(cursor.x + size.x, cursor.y + size.y);

        ImGui::InvisibleButton("##nav", size);
        bool hovered = ImGui::IsItemHovered();
        bool clicked = ImGui::IsItemClicked();

        ImDrawList* dl = ImGui::GetWindowDrawList();

        if (active)
        {
            dl->AddRectFilled(cursor, rectMax, Col(kAccent, 0.16f), 6.0f);
            dl->AddRectFilled(ImVec2(cursor.x, cursor.y + 6.0f), ImVec2(cursor.x + 3.0f, rectMax.y - 6.0f), Col(kAccent), 2.0f);
        }
        else if (hovered)
        {
            dl->AddRectFilled(cursor, rectMax, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.05f)), 6.0f);
        }

        ImU32 textCol = active ? Col(kAccent) : ImGui::GetColorU32(ImVec4(0.82f, 0.83f, 0.87f, 1.0f));

        ImVec2 iconSize = fonts::Body->CalcTextSizeA(16.0f, FLT_MAX, 0.0f, icon);
        dl->AddText(fonts::Body, 16.0f, ImVec2(cursor.x + 14.0f, cursor.y + (size.y - iconSize.y) * 0.5f), textCol, icon);

        ImVec2 labelSize = fonts::Body->CalcTextSizeA(16.0f, FLT_MAX, 0.0f, label);
        dl->AddText(fonts::Body, 16.0f, ImVec2(cursor.x + 42.0f, cursor.y + (size.y - labelSize.y) * 0.5f), textCol, label);

        ImGui::PopID();
        return clicked;
    }

    void SectionHeader(const char* icon, const char* label)
    {
        ImGui::PushFont(fonts::Header);
        ImGui::TextColored(kAccent, "%s  %s", icon, label);
        ImGui::PopFont();
        ImGui::Separator();
    }

    enum class WeaponCategory
    {
        Knife,
        Rifle,
        Sniper,
        Pistol,
        SMG,
        Heavy,
    };

    struct CategoryInfo
    {
        WeaponCategory category;
        const char* icon;
        const char* label;
    };

    constexpr CategoryInfo kCategories[] = {
        { WeaponCategory::Knife, ICON_PH_KNIFE, "Knives" },
        { WeaponCategory::Rifle, ICON_PH_CROSSHAIR, "Rifles" },
        { WeaponCategory::Sniper, ICON_PH_TARGET, "Snipers" },
        { WeaponCategory::Pistol, ICON_PH_CROSSHAIR_SIMPLE, "Pistols" },
        { WeaponCategory::SMG, ICON_PH_LIGHTNING, "SMGs" },
        { WeaponCategory::Heavy, ICON_PH_FLAME, "Heavy" },
    };

    WeaponCategory GetWeaponCategory(const cs2_sdk::WeaponID& weaponID)
    {
        if (IsKnife(weaponID)) return WeaponCategory::Knife;
        if (IsSniper(weaponID)) return WeaponCategory::Sniper;
        if (IsPistol(weaponID)) return WeaponCategory::Pistol;

        switch (weaponID)
        {
        case cs2_sdk::WeaponID::WEAPON_AK47:
        case cs2_sdk::WeaponID::WEAPON_M4A1:
        case cs2_sdk::WeaponID::WEAPON_M4A1_SILENCER:
            return WeaponCategory::Rifle;

        case cs2_sdk::WeaponID::WEAPON_MAC10:
        case cs2_sdk::WeaponID::WEAPON_MP7:
        case cs2_sdk::WeaponID::WEAPON_MP9:
        case cs2_sdk::WeaponID::WEAPON_UMP45:
        case cs2_sdk::WeaponID::WEAPON_P90:
        case cs2_sdk::WeaponID::WEAPON_BIZON:
        case cs2_sdk::WeaponID::WEAPON_MP5SD:
            return WeaponCategory::SMG;

        default:
            return WeaponCategory::Heavy;
        }
    }

    bool ContainsCaseInsensitive(const char* haystack, const char* needle)
    {
        if (!needle || !*needle)
            return true;

        size_t hLen = strlen(haystack);
        size_t nLen = strlen(needle);
        if (nLen > hLen)
            return false;

        for (size_t i = 0; i + nLen <= hLen; i++)
        {
            size_t j = 0;
            for (; j < nLen; j++)
            {
                if (tolower((unsigned char)haystack[i + j]) != tolower((unsigned char)needle[j]))
                    break;
            }
            if (j == nLen)
                return true;
        }
        return false;
    }

    void DrawGameplayTab()
    {
        ImGui::Indent(15.0f);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 15.0f);
        SectionHeader(ICON_PH_TARGET, "Gui");
        if (ImGui::BeginCombo("##VkKeyCombo", vkKeys[config::gui::keybind].name.c_str()))
        {
            for (int i = 0; i < (int)vkKeys.size(); ++i)
            {
                const bool is_selected = (config::gui::keybind == i);

                if (ImGui::Selectable(vkKeys[i].name.c_str(), is_selected))
                    config::gui::keybind = i;

                if (is_selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        SectionHeader(ICON_PH_TARGET, "Sniper");

        if (ImGui::Checkbox("Custom awp scope", &config::gameplay::customawpscope)) config::save();
        if (ImGui::Checkbox("Disable sniper fov", &config::gameplay::disablesniperfov)) config::save();
        if (ImGui::Checkbox("Disable sniper sensitivity", &config::gameplay::disablesnipersensitivity)) config::save();
        if (ImGui::Checkbox("Use sniper sensitivity zoom 1", &config::gameplay::SniperSensitivity_zoom1)) config::save();

        if (ImGui::Checkbox("Use sniper sensitivity zoom 2", &config::gameplay::SniperSensitivity_zoom2)) config::save();

        SectionHeader(ICON_PH_TERMINAL, "Scripts");
        if (ImGui::Checkbox("1_3 slot script", &config::gameplay::awp3_1slot)) config::save();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("After shooting with sniper it goes to knife and then sniper slot");
      
        if (ImGui::Checkbox("antihold", &config::gameplay::antihold)) config::save();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("You can't spray, only tap allowed´.");

        SectionHeader(ICON_PH_PERSON_SIMPLE_RUN, "Combat/Visual");
        if (ImGui::Checkbox("Autojump", &config::gameplay::bunnyhop)) config::save();

        if (ImGui::Checkbox("Grenade Trajectory", &config::gameplay::camera_grenade)) config::save();
        if (ImGui::Checkbox("Subtick input fix", &config::gameplay::subtickinputfix)) config::save();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Removes first input delay of the frame.");

        if (ImGui::Checkbox("Extrapolation", &config::gameplay::extrapolation)) config::save();
        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("Generates prediction frames which sometimes can be wrong, which is why it's disabled by default in This Menu.");
        }
        if (ImGui::InputFloat("Extrapolation_amount", &config::gameplay::extrapolation_amount)) config::save();
        if (ImGui::InputFloat("Crosshair_length", &config::gameplay::crosshair_length)) config::save();
        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("Removes crosshair_length limits");
        }
        ImGui::Dummy(ImVec2(0.0f, 6.0f));
        if (ImGui::Button(ICON_PH_ARROW_COUNTER_CLOCKWISE "  Reset this tab to default"))
        {
            config::gameplay::disablesniperfov = false;
            config::gameplay::disablesnipersensitivity = false;
            config::gameplay::bunnyhop = false;
            config::gameplay::subtickinputfix = true;
            config::gameplay::customawpscope = false;
            config::gameplay::antihold = false;
            config::gameplay::awp3_1slot = false;
            config::gameplay ::SniperSensitivity_zoom1 = false;
            config::gameplay ::SniperSensitivity_zoom2 = false;
            config::save();
        }

        ImGui::Unindent();
    }

    void DrawSoundsTab()
    {
        ImGui::Indent(15.0f);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 15.0f);
        SectionHeader(ICON_PH_SPEAKER_HIGH, "Sounds");
        if (ImGui::Checkbox("Old csgo sounds replacement", &config::sound::old_csgo_sounds)) config::save();

            if (ImGui::InputFloat("Ambient volume", &config::sound::ambient_volume))
        {
            UpdateAllSounds();
            config::save();
        }
        if (ImGui::InputFloat("Weapon volume", &config::sound::weapons_volume))
        {
            UpdateAllSounds();
            config::save();
        }
        if (ImGui::InputFloat("Weapon distant volume", &config::sound::weaponsdistant_volume))
        {
            UpdateAllSounds();
            config::save();
        }
        if (ImGui::InputFloat("Voip Volume", &config::sound::voice))
        {
            UpdateAllSounds();
            config::save();
        }
        if (ImGui::InputFloat("Footsteps volume", &config::sound::footsteps_volume))
        {
            UpdateAllSounds();
            config::save();
        }

        ImGui::Dummy(ImVec2(0.0f, 6.0f));
        if (ImGui::Button(ICON_PH_ARROW_COUNTER_CLOCKWISE "  Reset this tab to default"))
        {
            config::sound::ambient_volume = 1;
            config::sound::weapons_volume = 1;
            config::sound::weaponsdistant_volume = 1;
            config::sound::voice = 1;
            config::sound::footsteps_volume = 1;

            config::save();
        }
        ImGui::Unindent();
    }

    void DrawPerfomanceTab()
    {
        ImGui::Indent(15.0f);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 15.0f);
        SectionHeader(ICON_PH_TARGET, "Perfomance");

        SectionHeader(ICON_PH_SLIDERS_HORIZONTAL, "CS2");

        if (ImGui::Checkbox("Sh#tty graphics", &config::graphics::enableshittygraphics)) config::save();
        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("it'll skip cubemap logic / texture loading into gpu every frame so that way it will be faster");
        }
        if (ImGui::Checkbox("Fps max fix", &config::gameplay::fpx_max_fix)) config::save();
        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("When capping your fps using fps_max, the cap waits between frames using a busy loop (via ThreadNanoSleep), therefore leaving the main core at 100%.\n by fixing this we can gain some nice headroom allowing the cpu to be more efficient.");
        }
        if (ImGui::Checkbox("Particles", &config::graphics::enableparticles)) config::save();
        if (ImGui::Checkbox("Post processing", &config::graphics::enablepostprocessing)) config::save();

        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, config::gui::shadow1_grayed);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, config::gui::shadow1_grayed ? ImGui::GetStyle().Alpha * 0.5f : ImGui::GetStyle().Alpha * 1.f);
        if (ImGui::Checkbox("Shadows (must not use with shadow 2)", &config::graphics::enableplayershadows)) config::save();
        ImGui::PopItemFlag();
        ImGui::PopStyleVar();

        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, config::gui::shadow2_grayed);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, config::gui::shadow2_grayed ? ImGui::GetStyle().Alpha * 0.5f : ImGui::GetStyle().Alpha * 1.f);
        if (ImGui::Checkbox("Shadows 2 (must not use with shadow 1)", &config::graphics::enableplayershadows2)) config::save();
        ImGui::PopItemFlag();
        ImGui::PopStyleVar();
        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("Must restart match to apply changes(shadow)");
        }


        if (ImGui::Checkbox("Decals", &config::graphics::enabledecals)) config::save();
        if (ImGui::Checkbox("Physics", &config::graphics::enablephysics)) config::save();
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, config::gui::indirect_grayed);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, config::gui::indirect_grayed ? ImGui::GetStyle().Alpha * 0.5f : ImGui::GetStyle().Alpha * 1.f);
        if (ImGui::Checkbox("Indirect lighting (must not use with shadow 1)", &config::graphics::enableindirectlighting)) config::save();
        ImGui::PopItemFlag();
        ImGui::PopStyleVar();
        if (ImGui::Checkbox("AnimGraph 2", &config::graphics::enableanimgraph2)) config::save();
        if (ImGui::Checkbox("Update World", &config::gameplay::updateworld)) config::save();
        if (ImGui::Checkbox("Skybox", &config::graphics::enableskybox)) config::save();

        if (!config::graphics::enableplayershadows)
        {
            config::gui::shadow2_grayed = true;
            config::gui::indirect_grayed = true;
            config::graphics::enableplayershadows2 = true;
            config::graphics::enableindirectlighting = true;
        }
        else
        {
            config::gui::shadow2_grayed = false;
            config::gui::indirect_grayed = false;
        }

        if (!config::graphics::enableplayershadows2)
        {
            config::gui::shadow1_grayed = true;
            config::graphics::enableplayershadows = true;
        }
        else
        {
            config::gui::shadow1_grayed = false;
        }

                if (ImGui::Checkbox("Water", &config::graphics::enablemapoptimization)) config::save();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Removes water");


        ImGui::Dummy(ImVec2(0.0f, 6.0f));
        if (ImGui::Button(ICON_PH_ARROW_COUNTER_CLOCKWISE "  Disable all"))
        {
            config::graphics::enableparticles = false;
            config::graphics::enablepostprocessing = false;
            config::graphics::enableplayershadows = false;
            config::graphics::enabledecals = false;
            config::graphics::enablewaterEffects = false;
            config::graphics::enablephysics = false;
            config::graphics::enableanimgraph2 = false;
            config::graphics::enablemapoptimization = true;
            config::graphics::enableplayershadows2 = false;
            config::graphics::enableindirectlighting = false;

            config::save();
        }

        if (ImGui::Button(ICON_PH_ARROW_COUNTER_CLOCKWISE "  Enable all"))
        {
            config::graphics::enableparticles = true;
            config::graphics::enablepostprocessing = true;
            config::graphics::enableplayershadows = true;
            config::graphics::enabledecals = true;
            config::graphics::enablewaterEffects = true;
            config::graphics::enablephysics = true;
            config::graphics::enableanimgraph2 = true;
            config::graphics::enablemapoptimization = false;
            config::graphics::enableplayershadows2 = true;
            config::graphics::enableindirectlighting = true;

            config::save();
        }
        ImGui::Unindent();
    }
    
    void DrawGraphicsTab()
    {
        ImGui::Indent(15.0f);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 15.0f);
        SectionHeader(ICON_PH_GRAPHICS_CARD, "Graphics");
#if UNKNOWNCHEATS == 0
        SectionHeader(ICON_PH_SLIDERS_HORIZONTAL, "Ai in realtime (world)");
        if (ImGui::Checkbox("Generative ai", &config::graphics::generative_ai))
        {
            config::save();
        }

        ImGui::InputText("Ai prompt", &config::graphics::ai_prompt);

        
        if (ImGui::IsItemDeactivatedAfterEdit())
        {
            config::save();
            decartd3d11.Connect(config::graphics::ai_model, config::graphics::ai_token, config::graphics::ai_prompt);
        }
        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("Type for example water to get ai to draw water styled for example");
        }
        ImGui::InputText("Ai token", &config::graphics::ai_token);
        if (ImGui::IsItemDeactivatedAfterEdit())
        {
            config::save();
            decartd3d11.Connect(config::graphics::ai_model, config::graphics::ai_token, config::graphics::ai_prompt);
        }
        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("Go to https://platform.decart.ai/api-keys to get ai token");
        }
        if (ImGui::InputText("Ai model", &config::graphics::ai_model))
        {
            config::save();
        }
        if (ImGui::IsItemDeactivatedAfterEdit())
        {
            config::save();
            decartd3d11.Connect(config::graphics::ai_model, config::graphics::ai_token, config::graphics::ai_prompt);
        }
        #endif
        SectionHeader(ICON_PH_SLIDERS_HORIZONTAL, "Shaders");
        static int guishader = 0;
        if (ImGui::Combo("skybox ##Skybox", &config::graphics::skybox_slot, config::graphics::skyboxes, IM_ARRAYSIZE(config::graphics::skyboxes)))
        {
            config::save();
        }
        if (ImGui::Combo("weapon ##Weapon", &config::graphics::weapon_slot, config::graphics::skyboxes, IM_ARRAYSIZE(config::graphics::skyboxes)))
        {
            config::save();
        }
        ImGui::Text("Post Process:"); 
        ImGui::Combo("##Shader_Slot", &guishader, config::graphics::shaderslots, IM_ARRAYSIZE(config::graphics::shaderslots));
        if (ImGui::BeginCombo("##Shader_Config", config::graphics::shadercount[guishader].shaders[config::graphics::shadercount[guishader].currentshader]))
        {
            for (int i = 0; i <
                            config::graphics::shadercount[guishader].shaders.size();
                 i++)
            {
                const bool selected = (config::graphics::shadercount[guishader].currentshader == i);

                if (ImGui::Selectable(config::graphics::shadercount[guishader].shaders[i], selected))
                {
                    config::graphics::shadercount[guishader].currentshader = i;
                    config::save();
                }

                if (selected)
                    ImGui::SetItemDefaultFocus();
            }

            ImGui::EndCombo();
        }
        uint64_t currentshader = fnv1a_64(config::graphics::shadercount[guishader].shaders[config::graphics::shadercount[guishader].currentshader]);

        if (currentshader == string_hashes::LumaSharp)
        {
            if (ImGui::InputFloat("ClampStrength", &shaders::lumasharpen.clampStrength))
                config::save();

            if (ImGui::InputFloat("Sharpness", &shaders::lumasharpen.sharpness))
                config::save();
        }
        if (currentshader == string_hashes::RCAS)
        {
            if (ImGui::InputFloat("Sharpness", &shaders::R_CAS.sharpness))
                config::save();
        }
        if (currentshader == string_hashes::Temperature)
        {
            if (ImGui::InputFloat("Temperature", &shaders::temperature.temperature))
                config::save();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("-1.0 = cold (blue), 0.0 = neutral, +1.0 = warm (orange)");

            if (ImGui::InputFloat("Strength", &shaders::temperature.strength))
                config::save();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("overall effect strength 0..1 (usually keep at 1.0)");

            if (ImGui::InputFloat("Preserve Luma", &shaders::temperature.preserveLuma))
                config::save();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("0 = pure filter, 1 = try to keep original brightness");
        }
        if (currentshader == string_hashes::MotionBlur)
        {
            if (ImGui::InputFloat("Intensity", &shaders::motionblur.intensity))
                config::save();

            if (ImGui::InputFloat("Samples", &shaders::motionblur.samples))
                config::save();

            if (ImGui::InputFloat("softFalloff", &shaders::motionblur.softFalloff))
                config::save();

            if (ImGui::InputFloat("threshold", &shaders::motionblur.threshold))
                config::save();
        }

        SectionHeader(ICON_PH_SLIDERS_HORIZONTAL, "General");
        if (ImGui::InputInt("Fov", &config::gameplay::fov)) config::save();
        if (ImGui::InputFloat("Tonemap", &config::graphics::m_tonemap))
        {
            config::save();
        }
        if (ImGui::BeginCombo("Custom Bullet Particle", kParticles[config::gameplay::selectedbullettracer]))
        {
            for (int i = 0; i < static_cast<int>(kParticles.size()); i++)
            {
                bool selected = (config::gameplay::selectedbullettracer == i);
                if (ImGui::Selectable(kParticles[i], selected))
                {
                    config::gameplay::selectedbullettracer = i;
                    config::save();
                }
                if (selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        if (ImGui::Checkbox("Remove local player legs", &config::graphics::removelocalplayerlegs))
        {
            config::save();
        }

        SectionHeader(ICON_PH_CLOUD_RAIN, "Weather");
        ImGui::Text("Current Weather particle: ");
        if (ImGui::Combo("##WeatherParticle", &config::graphics::weather, config::graphics::weathers.data(), config::graphics::weathers.size()))
        {
            ChangedRain = true;
            config::save();
        }
        if (ImGui::Checkbox("Enable Weather", &config::graphics::rain_enable))
        {
            ChangedRain = true;
            config::save();
        }
        if (ImGui::Checkbox("Enable Viewmodel Rain", &config::graphics::rain_viewmodel_enable))
        {
            ChangedRain = true;
            config::save();
        }
        if (ImGui::InputInt("Weather Amount", &config::graphics::rain_amount))
        {
            ChangedRain = true;
            config::save();
        }

        SectionHeader(ICON_PH_EYE, "Fog");
        if (ImGui::Checkbox("Enable Fog", &config::graphics::fog_enable))
        {
            UpdateEntities();
            config::save();

        }
        if (ImGui::Checkbox("Enable Cubemap Fog ", &config::graphics::fog_cubemap))
        {
            UpdateEntities();
            config::save();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Makes fog more realistic, recommended");
        if (ImGui::Checkbox("Enable Colorful Fog ", &config::graphics::fog_colorful))
        {
            config::save();
        }
        if (ImGui::Checkbox("Enable Fog Player", &config::graphics::fog_player))
        {
            UpdateEntities();
            config::save();
        }

        if (ImGui::InputFloat("Fog Density", &config::graphics::fog_density))
        {
            UpdateEntities();
            config::save();

        }
        if (ImGui::InputFloat("Fog Start", &config::graphics::fog_start))
        {
            UpdateEntities();
            config::save();

        }
        if (ImGui::InputFloat("Fog End", &config::graphics::fog_end))
        {
            UpdateEntities();
            config::save();

        }
        if (ImGui::SliderFloat("Fog Color R", &config::graphics::fog_color.x, 0, 1))
        {
            UpdateEntities();
            config::save();

        }
        if (ImGui::SliderFloat("Fog Color G", &config::graphics::fog_color.y, 0, 1))
        {
            UpdateEntities();
            config::save();

        }

        if (ImGui::SliderFloat("Fog Color B", &config::graphics::fog_color.z, 0, 1))
        {
            UpdateEntities();
            config::save();
        }

        SectionHeader(ICON_PH_CLOUD_FOG, "Sky");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Recommended to remove skybox from perfomance tab");
        if (ImGui::SliderFloat("Sky Color R", &config::graphics::skybox_color.x, 0, 1))
        {
            UpdateEntities();
            config::save();
        }
        if (ImGui::SliderFloat("Sky Color G", &config::graphics::skybox_color.y, 0, 1))
        {
            UpdateEntities();
            config::save();
        }
        if (ImGui::SliderFloat("Sky Color B", &config::graphics::skybox_color.z, 0, 1))
        {
            UpdateEntities();
            config::save();
        }


        ImGui::Dummy(ImVec2(0.0f, 6.0f));
        if (ImGui::Button(ICON_PH_ARROW_COUNTER_CLOCKWISE "  Reset this tab to default"))
        {
            config::gameplay::fov = 90;
            config::graphics::m_tonemap = 1;

            config::gameplay::selectedbullettracer = 0;
            config::graphics::removelocalplayerlegs = false;

            config::graphics::rain_enable = false;
            config::graphics::rain_viewmodel_enable = false;
            config::graphics::rain_amount = 4;

            config::graphics::fog_color.x = 0;
            config::graphics::fog_color.y = 0;
            config::graphics::fog_color.z = 0;

            config::graphics::fog_enable = false;
            config::graphics::fog_player = false;
            config::graphics::fog_density = 1;
            config::graphics::fog_start = 0;
            config::graphics::fog_end = 1000;
            for (int i = 0; i < 11; i++) // init if not
                config::graphics::shadercount[i] = config::graphics::shaderconfig();
            config::graphics::skybox_color.x = 0;
            config::graphics::skybox_color.y = 0;
            config::graphics::skybox_color.z = 0;
            config::save();
        }
        ImGui::Unindent();
    }

    void DrawViewModelTab()
    {
        ImGui::Indent(15.0f);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 15.0f);
        SectionHeader(ICON_PH_EYE, "Viewmodel");

        if (ImGui::Checkbox("Sway", &config::gameplay::viewmodel::sway)) config::save();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Weapon lag/delay when you move");

        if (ImGui::Checkbox("Recoil", &config::gameplay::viewmodel::recoil)) config::save();

        if (ImGui::Checkbox("Left", &config::gameplay::viewmodel::left))
        {
            uintptr_t localPawn = GetLocalPlayerPawn();
            ;

            if (localPawn)
            {
                if (config::gameplay::viewmodel::left)
                {
                    hooks::SwitchToLeftHand();
                    *(bool*)(localPawn + runtime_cs2_dumper::C_CSPlayerPawn::m_bLeftHanded) = true;
                }
                else
                {
                    hooks::SwitchToRightHand();
                    *(bool*)(localPawn + runtime_cs2_dumper::C_CSPlayerPawn::m_bLeftHanded) = false;
                }
            }
            config::save();
        }
        if (ImGui::InputFloat("X", &config::gameplay::viewmodel::x)) config::save();
        if (ImGui::InputFloat("Y", &config::gameplay::viewmodel::y)) config::save();
        if (ImGui::InputFloat("Z", &config::gameplay::viewmodel::z)) config::save();

        if (ImGui::InputFloat("Fov", &config::gameplay::viewmodel::fov)) config::save();

        if (ImGui::InputFloat("Scale bob x", &config::gameplay::viewmodel::scale_bob_x)) config::save();
        if (ImGui::InputFloat("Scale bob y", &config::gameplay::viewmodel::scale_bob_y)) config::save();
        if (ImGui::InputFloat("Scale bob z", &config::gameplay::viewmodel::scale_bob_z)) config::save();

        ImGui::Dummy(ImVec2(0.0f, 6.0f));
        if (ImGui::Button(ICON_PH_ARROW_COUNTER_CLOCKWISE "  Reset this tab to default"))
        {
            config::gameplay::viewmodel::fov = 70;
            config::gameplay::viewmodel::recoil = true;
            config::gameplay::viewmodel::sway = true;
            config::gameplay::viewmodel::z = -1.5;
            config::gameplay::viewmodel::y = 1;
            config::gameplay::viewmodel::x = 2.5;


            config::save();
        }
        ImGui::Unindent();
    }

    void DrawSkinsTab()
    {
        ImGui::Indent(15.0f);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 15.0f);

        SectionHeader(ICON_PH_SPRAY_BOTTLE, "Loadout");

        if (ImGui::Button(ICON_PH_ARROW_CLOCKWISE "  Clear all skins"))
        {
            for (auto& ws : weaponSkinTable)
            {
                for (int i = 0; i < (int)std::size(kAllSkins); i++)
                {
                    if (strstr(kAllSkins[i].name, "None"))
                    {
                        config::gameplay::SkinSelections[(int)ws.weaponID] = i;
                    }
                }
                ws.seed = 0;
                ws.wear = 0.0f;
                ws.stattrack = false;
            }

            config::gameplay::skinchanger = true;
            config::gameplay::selectedknife = 0;
            config::gameplay::selectedglove = 0;
            config::save();
        }
        ImGui::SameLine();
        if (ImGui::Button(ICON_PH_ARROW_COUNTER_CLOCKWISE "  Reset this tab to default"))
        {
            for (auto& ws : weaponSkinTable)
            {
                config::gameplay::SkinSelections[(int)ws.weaponID] = 0;
                ws.seed = 0;
                ws.wear = 0.0f;
                ws.stattrack = false;
            }

            config::gameplay::skinchanger = true;
            config::gameplay::selectedknife = 0;
            config::gameplay::selectedglove = 0;
            config::save();
        }

        if (ImGui::Checkbox("Skin changer", &config::gameplay::skinchanger)) config::save();

        ImGui::Text("Current skin config:");
        if (ImGui::BeginCombo("##SkinConfig", config::skinconfigs[config::currentskinconfigindex].c_str()))
        {
            for (int i = 0; i < static_cast<int>(config::skinconfigs.size()); i++)
            {
                bool selected = (config::currentskinconfigindex == i);
                if (ImGui::Selectable(config::skinconfigs[i].c_str(), selected))
                {
                    config::currentskinconfigindex = i;
                    config::loadskinconfig();
                    config::save();
                }
                if (selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        // Add button
        if (ImGui::Button("Add"))
        {
            ImGui::OpenPopup("##SkinConfigAdd");
        }
        // Popup
        static char filename[256] = "";
        if (ImGui::BeginPopupModal("##SkinConfigAdd", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Text("Enter config name:");

            ImGui::InputText("##ConfigName", filename, IM_ARRAYSIZE(filename));

            ImGui::Spacing();

            if (ImGui::Button("Save", ImVec2(100, 0)))
            {
                if (filename[0] != '\0')
                {
                    config::skinconfigs.push_back(filename);

                    config::currentskinconfigindex =
                        static_cast<int>(config::skinconfigs.size()) - 1;

                    filename[0] = '\0';
                    for (auto& ws : weaponSkinTable)
                    {
                        config::gameplay::SkinSelections[(int)ws.weaponID] = 0;
                        ws.seed = 0;
                        ws.wear = 0.0f;
                        ws.stattrack = false;
                    }
                    config::gameplay::selectedknife = 0;
                    config::gameplay::selectedglove = 0;
                    config::save();

                    ImGui::CloseCurrentPopup();
                }
            }

            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(100, 0)))
            {
                filename[0] = '\0';
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }
        if (ImGui::Button("Remove"))
        {
            ImGui::OpenPopup("##SkinConfigRemove");
        }

        static int removeSkinConfigIndex = 0;

        if (ImGui::BeginPopupModal("##SkinConfigRemove", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Text("Select config to remove:");
            ImGui::Spacing();

            if (removeSkinConfigIndex >= static_cast<int>(config::skinconfigs.size()))
                removeSkinConfigIndex = 0;

            if (!config::skinconfigs.empty())
            {
                if (ImGui::BeginCombo(
                        "##RemoveSkinConfig",
                        config::skinconfigs[removeSkinConfigIndex].c_str()))
                {
                    for (int i = 0; i < static_cast<int>(config::skinconfigs.size()); i++)
                    {
                        bool selected = (removeSkinConfigIndex == i);

                        if (ImGui::Selectable(config::skinconfigs[i].c_str(), selected))
                            removeSkinConfigIndex = i;

                        if (selected)
                            ImGui::SetItemDefaultFocus();
                    }

                    ImGui::EndCombo();
                }

                ImGui::Spacing();

                if (ImGui::Button("Remove", ImVec2(100, 0)))
                {
                    const int index = removeSkinConfigIndex;
                    if (config::skinconfigs[index] != "default")
                    {
                        if (index >= 0 &&
                            index < static_cast<int>(config::skinconfigs.size()))
                        {
                            std::filesystem::path skinConfigFile =
                                std::filesystem::path(GetSteamPath()) /
                                (config::skinconfigs[index] + ".skinconfig");

                            // Delete the actual .skinconfig file
                            std::error_code ec;
                            std::filesystem::remove(skinConfigFile, ec);

                            // Remove it from the list
                            config::skinconfigs.erase(
                                config::skinconfigs.begin() + index);

                            // Fix indexes
                            if (config::skinconfigs.empty())
                            {
                                config::currentskinconfigindex = 0;
                                removeSkinConfigIndex = 0;
                            }
                            else
                            {
                                if (removeSkinConfigIndex >=
                                    static_cast<int>(config::skinconfigs.size()))
                                {
                                    removeSkinConfigIndex =
                                        static_cast<int>(config::skinconfigs.size()) - 1;
                                }

                                if (config::currentskinconfigindex >=
                                    static_cast<int>(config::skinconfigs.size()))
                                {
                                    config::currentskinconfigindex =
                                        static_cast<int>(config::skinconfigs.size()) - 1;
                                }
                            }

                            config::save();
                            ImGui::CloseCurrentPopup();
                        }
                    }
                }

                ImGui::SameLine();
            }

            if (ImGui::Button("Cancel", ImVec2(100, 0)))
            {
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }

        ImGui::Spacing();

        ImGui::PushItemWidth(-1);

        if (config::gameplay::currentagent < 0 || config::gameplay::currentagent >= (int)kAgents.size())
            config::gameplay::currentagent = 0;
        if (config::gameplay::selectedknife < 0 || config::gameplay::selectedknife >= (int)kKnives.size())
            config::gameplay::selectedknife = 0;
        ImGui::Text("Player character:");
        if (ImGui::BeginCombo("##Agent", kAgents[config::gameplay::currentagent]))
        {
            for (int i = 0; i < static_cast<int>(kAgents.size()); i++)
            {
                bool selected = (config::gameplay::currentagent == i);
                if (ImGui::Selectable(kAgents[i], selected))
                {
                    config::gameplay::currentagent = i;
      
                    config::save();
                }
                if (selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("Disable glove changer if custom agents enabled.");
        }

        ImGui::Text("Current knife:");
        if (ImGui::BeginCombo("##Knife", kKnives[config::gameplay::selectedknife].name))
        {
            for (int i = 0; i < static_cast<int>(kKnives.size()); i++)
            {
                bool selected = (config::gameplay::selectedknife == i);
                if (ImGui::Selectable(kKnives[i].name, selected))
                {
                    config::gameplay::selectedknife = i;
                    config::save();
                    uintptr_t& player = GetLocalPlayerPawn();
                    ;
                    if (player)
                    {
                        uintptr_t weaponServices = *(uintptr_t*)(player + runtime_cs2_dumper::C_BasePlayerPawn::m_pWeaponServices);
                        if (weaponServices)
                        {
                            uintptr_t vecWeapons = weaponServices + runtime_cs2_dumper::CPlayer_WeaponServices::m_hMyWeapons;

                            int size = *(int*)(vecWeapons + 0x00);
                            uintptr_t pData = *(uintptr_t*)(vecWeapons + 0x08);

                            for (int i = 0; i < size; ++i)
                            {
                                uint32_t hWeapon = *(uint32_t*)(pData + i * sizeof(uint32_t));

                                if (hWeapon == 0 || hWeapon == 0xFFFFFFFF)
                                    continue;

                                uint32_t index = hWeapon & 0x7FFF;
                                uintptr_t weapon = GetBaseEntity(index);

                                uintptr_t econ = weapon + runtime_cs2_dumper::C_EconEntity::m_AttributeManager + runtime_cs2_dumper::C_AttributeContainer::m_Item;
                                WeaponID& weaponID = *(WeaponID*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemDefinitionIndex);

                                if (IsKnife(weaponID))
                                {
                                    hooks::SetModel(weapon, kKnives[config::gameplay::selectedknife].model);
                                    hooks::hkUpdateSubClass(weapon);

                                                                    const SkinEntry& customskin = GetCustomPaintkit(weaponID);

                                    if (customskin.paintKit != 0)
                                    {
                                        WeaponSkins& currentweapon = GetCustomWeaponSkin(weaponID);

                                        *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackSeed) = currentweapon.seed;
                                        *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackPaintKit) = customskin.paintKit;
                                        *(float*)(weapon + runtime_cs2_dumper::C_EconEntity::m_flFallbackWear) = currentweapon.wear;

                                        *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bDisallowSOC) = false;
                                        *(uint64_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemID) = -1;
                                        *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDHigh) = -1;
                                        *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDLow) = -1;
                                        *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache) = true;
                                    }

                                }
                            }
                            hooks::Regerateweaponskins();
                        }
                    }
                   

                }
                if (selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::PopItemWidth();
        SectionHeader(ICON_PH_STICKER, "Stickers");
        if (ImGui::Checkbox("Sticker changer", &config::gameplay::stickers))
        {
            config::save();
        }

        static int selectedStickerSlot = 0;

        ImGui::Combo(
            "Sticker Slot",
            &selectedStickerSlot,
            config::gameplay::stickerslots.data(),
            (int)(config::gameplay::stickerslots.size()));

        static char stickerSearch[128] = "";

ImGui::InputTextWithHint(
            "Search Sticker",
            "titan_holo",
            stickerSearch,
            IM_ARRAYSIZE(stickerSearch));
        std::string strslot = "Sticker slot ";
        std::string strwear = strslot + " wear";
        std::string strscale = strslot + " scale";
        std::string stroffsetx = strslot + " offset x";
        std::string stroffsety = strslot + " offset y";

        if (ImGui::BeginCombo(
                "##Sticker",
                kStickers[config::gameplay::StickerSelections[selectedStickerSlot].id].name))
        {
            ImGui::Separator();

            std::string searchLower = stickerSearch;
            std::transform(
                searchLower.begin(),
                searchLower.end(),
                searchLower.begin(),
                [](unsigned char c)
                { return std::tolower(c); });

            for (int i = 0; i < (int)kStickers.size(); ++i)
            {
                std::string name = kStickers[i].name;

                std::string nameLower = name;
                std::transform(
                    nameLower.begin(),
                    nameLower.end(),
                    nameLower.begin(),
                    [](unsigned char c)
                    { return std::tolower(c); });

                if (!searchLower.empty() &&
                    nameLower.find(searchLower) == std::string::npos)
                {
                    continue;
                }

                const bool is_selected =
                    config::gameplay::StickerSelections[selectedStickerSlot].id == i;

                if (ImGui::Selectable(kStickers[i].name, is_selected))
                {
                    config::gameplay::StickerSelections[selectedStickerSlot].id = i;
                    config::save();

                    uintptr_t& player = GetLocalPlayerPawn();
                    ;
                    if (player)
                    {
                        uintptr_t weaponServices = *(uintptr_t*)(player + runtime_cs2_dumper::C_BasePlayerPawn::m_pWeaponServices);
                        if (weaponServices)
                        {
                            uintptr_t vecWeapons = weaponServices + runtime_cs2_dumper::CPlayer_WeaponServices::m_hMyWeapons;

                            int size = *(int*)(vecWeapons + 0x00);
                            uintptr_t pData = *(uintptr_t*)(vecWeapons + 0x08);

                            for (int i = 0; i < size; ++i)
                            {
                                uint32_t hWeapon = *(uint32_t*)(pData + i * sizeof(uint32_t));

                                if (hWeapon == 0 || hWeapon == 0xFFFFFFFF)
                                    continue;

                                uint32_t index = hWeapon & 0x7FFF;
                                uintptr_t weapon = GetBaseEntity(index);

                                uintptr_t econ = weapon + runtime_cs2_dumper::C_EconEntity::m_AttributeManager + runtime_cs2_dumper::C_AttributeContainer::m_Item;
                                WeaponID& weaponID = *(WeaponID*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemDefinitionIndex);

                                const SkinEntry& customskin = GetCustomPaintkit(weaponID);

                                if (customskin.paintKit != 0)
                                {
                                    WeaponSkins& currentweapon = GetCustomWeaponSkin(weaponID);

                                    *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackSeed) = currentweapon.seed;
                                    *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackPaintKit) = customskin.paintKit;
                                    *(float*)(weapon + runtime_cs2_dumper::C_EconEntity::m_flFallbackWear) = currentweapon.wear;

                                    *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bDisallowSOC) = false;
                                    *(uint64_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemID) = -1;
                                    *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDHigh) = -1;
                                    *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDLow) = -1;
                                    *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache) = true;
                                    ApplyStickers(econ);
                                    hooks::PostDataUpdate(weapon, 1);
                                    hooks::Regerateweaponskins();
                                }
                            }
                        }
                    }
                }

                if (is_selected)
                    ImGui::SetItemDefaultFocus();

                if (ImGui::IsItemHovered() && ImGui::GetIO().NavActive && ImGui::GetIO().NavVisible && config::gameplay::StickerSelections[selectedStickerSlot].id != i)
                {
                    config::gameplay::StickerSelections[selectedStickerSlot].id = i;
                    config::save();
                    uintptr_t& player = GetLocalPlayerPawn();
                    ;
                    if (player)
                    {
                        uintptr_t weaponServices = *(uintptr_t*)(player + runtime_cs2_dumper::C_BasePlayerPawn::m_pWeaponServices);
                        if (weaponServices)
                        {
                            uintptr_t vecWeapons = weaponServices + runtime_cs2_dumper::CPlayer_WeaponServices::m_hMyWeapons;

                            int size = *(int*)(vecWeapons + 0x00);
                            uintptr_t pData = *(uintptr_t*)(vecWeapons + 0x08);

                            for (int i = 0; i < size; ++i)
                            {
                                uint32_t hWeapon = *(uint32_t*)(pData + i * sizeof(uint32_t));

                                if (hWeapon == 0 || hWeapon == 0xFFFFFFFF)
                                    continue;

                                uint32_t index = hWeapon & 0x7FFF;
                                uintptr_t weapon = GetBaseEntity(index);

                                uintptr_t econ = weapon + runtime_cs2_dumper::C_EconEntity::m_AttributeManager + runtime_cs2_dumper::C_AttributeContainer::m_Item;
                                WeaponID& weaponID = *(WeaponID*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemDefinitionIndex);

                                const SkinEntry& customskin = GetCustomPaintkit(weaponID);

                                if (customskin.paintKit != 0)
                                {
                                    WeaponSkins& currentweapon = GetCustomWeaponSkin(weaponID);

                                    *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackSeed) = currentweapon.seed;
                                    *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackPaintKit) = customskin.paintKit;
                                    *(float*)(weapon + runtime_cs2_dumper::C_EconEntity::m_flFallbackWear) = currentweapon.wear;

                                    *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bDisallowSOC) = false;
                                    *(uint64_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemID) = -1;
                                    *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDHigh) = -1;
                                    *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDLow) = -1;
                                    *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache) = true;
                                    ApplyStickers(econ);
                                    hooks::PostDataUpdate(weapon, 1);
                                    hooks::Regerateweaponskins();
                                }
                            }
                        }
                    
                    }
                }
            }

            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Recommended to use arrow keys");

            if (ImGui::InputFloat(strwear.c_str(), &config::gameplay::StickerSelections[selectedStickerSlot].wear))
            {
                config::save();
                uintptr_t& player = GetLocalPlayerPawn();
                ;
                if (player)
                {
                    uintptr_t weaponServices = *(uintptr_t*)(player + runtime_cs2_dumper::C_BasePlayerPawn::m_pWeaponServices);
                    if (weaponServices)
                    {
                        uintptr_t vecWeapons = weaponServices + runtime_cs2_dumper::CPlayer_WeaponServices::m_hMyWeapons;

                        int size = *(int*)(vecWeapons + 0x00);
                        uintptr_t pData = *(uintptr_t*)(vecWeapons + 0x08);

                        for (int i = 0; i < size; ++i)
                        {
                            uint32_t hWeapon = *(uint32_t*)(pData + i * sizeof(uint32_t));

                            if (hWeapon == 0 || hWeapon == 0xFFFFFFFF)
                                continue;

                            uint32_t index = hWeapon & 0x7FFF;
                            uintptr_t weapon = GetBaseEntity(index);

                            uintptr_t econ = weapon + runtime_cs2_dumper::C_EconEntity::m_AttributeManager + runtime_cs2_dumper::C_AttributeContainer::m_Item;
                            WeaponID& weaponID = *(WeaponID*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemDefinitionIndex);

                            const SkinEntry& customskin = GetCustomPaintkit(weaponID);

                            if (customskin.paintKit != 0)
                            {
                                WeaponSkins& currentweapon = GetCustomWeaponSkin(weaponID);

                                *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackSeed) = currentweapon.seed;
                                *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackPaintKit) = customskin.paintKit;
                                *(float*)(weapon + runtime_cs2_dumper::C_EconEntity::m_flFallbackWear) = currentweapon.wear;

                                *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bDisallowSOC) = false;
                                *(uint64_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemID) = -1;
                                *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDHigh) = -1;
                                *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDLow) = -1;
                                *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache) = true;
                                ApplyStickers(econ);
                                hooks::PostDataUpdate(weapon, 1);
                                hooks::Regerateweaponskins();
                            }
                        }
                    }
                }
            }
            if (ImGui::InputFloat(strscale.c_str(), &config::gameplay::StickerSelections[selectedStickerSlot].scale))
            {
                
                config::save();
                uintptr_t& player = GetLocalPlayerPawn();
                ;
                if (player)
                {
                    uintptr_t weaponServices = *(uintptr_t*)(player + runtime_cs2_dumper::C_BasePlayerPawn::m_pWeaponServices);
                    if (weaponServices)
                    {
                        uintptr_t vecWeapons = weaponServices + runtime_cs2_dumper::CPlayer_WeaponServices::m_hMyWeapons;

                        int size = *(int*)(vecWeapons + 0x00);
                        uintptr_t pData = *(uintptr_t*)(vecWeapons + 0x08);

                        for (int i = 0; i < size; ++i)
                        {
                            uint32_t hWeapon = *(uint32_t*)(pData + i * sizeof(uint32_t));

                            if (hWeapon == 0 || hWeapon == 0xFFFFFFFF)
                                continue;

                            uint32_t index = hWeapon & 0x7FFF;
                            uintptr_t weapon = GetBaseEntity(index);

                            uintptr_t econ = weapon + runtime_cs2_dumper::C_EconEntity::m_AttributeManager + runtime_cs2_dumper::C_AttributeContainer::m_Item;
                            WeaponID& weaponID = *(WeaponID*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemDefinitionIndex);

                            const SkinEntry& customskin = GetCustomPaintkit(weaponID);

                            if (customskin.paintKit != 0)
                            {
                                WeaponSkins& currentweapon = GetCustomWeaponSkin(weaponID);

                                *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackSeed) = currentweapon.seed;
                                *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackPaintKit) = customskin.paintKit;
                                *(float*)(weapon + runtime_cs2_dumper::C_EconEntity::m_flFallbackWear) = currentweapon.wear;

                                *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bDisallowSOC) = false;
                                *(uint64_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemID) = -1;
                                *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDHigh) = -1;
                                *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDLow) = -1;
                                *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache) = true;
                                ApplyStickers(econ);
                                hooks::PostDataUpdate(weapon, 1);
                                hooks::Regerateweaponskins();
                            }
                        }
                    }
                }
            }

            if (ImGui::InputFloat(stroffsetx.c_str(), &config::gameplay::StickerSelections[selectedStickerSlot].x))
            {
                config::save();
                uintptr_t& player = GetLocalPlayerPawn();
                ;
                if (player)
                {
                    uintptr_t weaponServices = *(uintptr_t*)(player + runtime_cs2_dumper::C_BasePlayerPawn::m_pWeaponServices);
                    if (weaponServices)
                    {
                        uintptr_t vecWeapons = weaponServices + runtime_cs2_dumper::CPlayer_WeaponServices::m_hMyWeapons;

                        int size = *(int*)(vecWeapons + 0x00);
                        uintptr_t pData = *(uintptr_t*)(vecWeapons + 0x08);

                        for (int i = 0; i < size; ++i)
                        {
                            uint32_t hWeapon = *(uint32_t*)(pData + i * sizeof(uint32_t));

                            if (hWeapon == 0 || hWeapon == 0xFFFFFFFF)
                                continue;

                            uint32_t index = hWeapon & 0x7FFF;
                            uintptr_t weapon = GetBaseEntity(index);

                            uintptr_t econ = weapon + runtime_cs2_dumper::C_EconEntity::m_AttributeManager + runtime_cs2_dumper::C_AttributeContainer::m_Item;
                            WeaponID& weaponID = *(WeaponID*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemDefinitionIndex);

                            const SkinEntry& customskin = GetCustomPaintkit(weaponID);

                            if (customskin.paintKit != 0)
                            {
                                WeaponSkins& currentweapon = GetCustomWeaponSkin(weaponID);

                                *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackSeed) = currentweapon.seed;
                                *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackPaintKit) = customskin.paintKit;
                                *(float*)(weapon + runtime_cs2_dumper::C_EconEntity::m_flFallbackWear) = currentweapon.wear;

                                *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bDisallowSOC) = false;
                                *(uint64_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemID) = -1;
                                *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDHigh) = -1;
                                *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDLow) = -1;
                                *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache) = true;
                                ApplyStickers(econ);
                                hooks::PostDataUpdate(weapon, 1);
                                hooks::Regerateweaponskins();
                            }
                        }
                    }
                }
            }

            if (ImGui::InputFloat(stroffsety.c_str(), &config::gameplay::StickerSelections[selectedStickerSlot].y))
            {
                config::save();
                uintptr_t& player = GetLocalPlayerPawn();
                ;
                if (player)
                {
                    uintptr_t weaponServices = *(uintptr_t*)(player + runtime_cs2_dumper::C_BasePlayerPawn::m_pWeaponServices);
                    if (weaponServices)
                    {
                        uintptr_t vecWeapons = weaponServices + runtime_cs2_dumper::CPlayer_WeaponServices::m_hMyWeapons;

                        int size = *(int*)(vecWeapons + 0x00);
                        uintptr_t pData = *(uintptr_t*)(vecWeapons + 0x08);

                        for (int i = 0; i < size; ++i)
                        {
                            uint32_t hWeapon = *(uint32_t*)(pData + i * sizeof(uint32_t));

                            if (hWeapon == 0 || hWeapon == 0xFFFFFFFF)
                                continue;

                            uint32_t index = hWeapon & 0x7FFF;
                            uintptr_t weapon = GetBaseEntity(index);

                            uintptr_t econ = weapon + runtime_cs2_dumper::C_EconEntity::m_AttributeManager + runtime_cs2_dumper::C_AttributeContainer::m_Item;
                            WeaponID& weaponID = *(WeaponID*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemDefinitionIndex);

                            const SkinEntry& customskin = GetCustomPaintkit(weaponID);

                            if (customskin.paintKit != 0)
                            {
                                WeaponSkins& currentweapon = GetCustomWeaponSkin(weaponID);

                                *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackSeed) = currentweapon.seed;
                                *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackPaintKit) = customskin.paintKit;
                                *(float*)(weapon + runtime_cs2_dumper::C_EconEntity::m_flFallbackWear) = currentweapon.wear;

                                *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bDisallowSOC) = false;
                                *(uint64_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemID) = -1;
                                *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDHigh) = -1;
                                *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDLow) = -1;
                                *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache) = true;
                                ApplyStickers(econ);
                                hooks::PostDataUpdate(weapon, 1);
                                hooks::Regerateweaponskins();
                            }
                        }
                    }
                }
            }
        

        SectionHeader(ICON_PH_HAND, "Gloves");
       

        if (config::gameplay::selectedglove < 0 || config::gameplay::selectedglove >= (int)kGloves.size())
            config::gameplay::selectedglove = 0;

        GloveInfo& glove = kGloves[config::gameplay::selectedglove];

        ImGui::Text("Current gloves:");
        if (ImGui::BeginCombo("##Glove", glove.name))
        {
            for (int i = 0; i < (int)kGloves.size(); i++)
            {
                bool selected = (config::gameplay::selectedglove == i);
                if (ImGui::Selectable(kGloves[i].name, selected))
                {
                    config::gameplay::selectedglove = i;
                    config::save();
                }
                if (selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        int& gloveSkinIdx = config::gameplay::SkinSelections[(int)glove.itemDef];
        if (gloveSkinIdx < 0 || gloveSkinIdx >= (int)glove.skins.size())
            gloveSkinIdx = 0;

        ImGui::Text("Glove finish:");
        if (ImGui::BeginCombo("##GloveSkin", glove.skins[gloveSkinIdx].name))
        {
            for (int i = 0; i < (int)glove.skins.size(); i++)
            {
                bool selected = (gloveSkinIdx == i);
                if (ImGui::Selectable(glove.skins[i].name, selected))
                {
                    gloveSkinIdx = i;
                    config::save();
                }
                if (selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::PopItemWidth();

        SectionHeader(ICON_PH_PALETTE, "Weapon Skins");

        static char searchBuf[64] = "";
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##WeaponSearch", ICON_PH_MAGNIFYING_GLASS "  Search weapons...", searchBuf, sizeof(searchBuf));
        ImGui::Dummy(ImVec2(0.0f, 4.0f));


        bool searching = searchBuf[0] != '\0';

        for (const CategoryInfo& cat : kCategories)
        {
            static std::vector<WeaponSkins*> matches;
            matches.clear();

            for (auto& ws : weaponSkinTable)
            {
                if (GetWeaponCategory(ws.weaponID) != cat.category)
                    continue;
                if (searching)
                {
                    bool weaponMatch = ContainsCaseInsensitive(ws.weaponName, searchBuf);

                    bool skinMatch = false;

                    for (const auto& skin : kAllSkins)
                    {
                        if (ContainsCaseInsensitive(skin.name, searchBuf))
                        {
                            skinMatch = true;
                            break;
                        }
                    }

                    if (!weaponMatch && !skinMatch)
                        continue;
                }
                matches.push_back(&ws);
            }

            if (matches.empty())
                continue;

            char header[64];
            snprintf(header, sizeof(header), "%s  %s (%d)", cat.icon, cat.label, (int)matches.size());

            if (searching)
                ImGui::SetNextItemOpen(true, ImGuiCond_Always);

            if (!ImGui::CollapsingHeader(header))
                continue;

            float avail = ImGui::GetContentRegionAvail().x;
            const float wName = 150.0f;
            const float wSeed = 65.0f;
            const float wWear = 65.0f;
            const float wStat = 40.0f;
            float wSkin = avail - wName - wSeed - wWear - wStat;
            if (wSkin < 120.0f) wSkin = 120.0f;

            ImGui::Columns(5, "##WeaponCols", false);
            ImGui::SetColumnWidth(0, wName);
            ImGui::SetColumnWidth(1, wSkin);
            ImGui::SetColumnWidth(2, wSeed);
            ImGui::SetColumnWidth(3, wWear);

            ImGui::TextDisabled("Weapon");
            ImGui::NextColumn();
            ImGui::TextDisabled("Skin");
            ImGui::NextColumn();
            ImGui::TextDisabled("Seed");
            ImGui::NextColumn();
            ImGui::TextDisabled("Wear");
            ImGui::NextColumn();
            ImGui::TextDisabled("ST");
            ImGui::NextColumn();
            ImGui::Separator();

            for (WeaponSkins* wsPtr : matches)
            {
                WeaponSkins& ws = *wsPtr;
                ImGui::PushID(&ws);

                int& selectedIdx = config::gameplay::SkinSelections[(int)ws.weaponID];
                if (selectedIdx < 0 || selectedIdx >= (int)std::size(kAllSkins))
                    selectedIdx = 0;

                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(ws.weaponName);
                ImGui::NextColumn();

                ImGui::SetNextItemWidth(-1);
                if (ImGui::BeginCombo("##skin", kAllSkins[selectedIdx].name))
                {
                    for (int i = 0; i < (int)std::size(kAllSkins); i++)
                    {
                        const char* skinName = kAllSkins[i].name;

                        // Filter individual skins using the search text
                        if (searching &&
                            !ContainsCaseInsensitive(skinName, searchBuf) &&
                            !ContainsCaseInsensitive(ws.weaponName, searchBuf))
                        {
                            continue;
                        }

                        bool selected = (selectedIdx == i);

                        if (ImGui::Selectable(skinName, selected))
                        {
                            selectedIdx = i;
                            config::save();
                            hooks::Regerateweaponskins();
                        }

                        if (selected)
                            ImGui::SetItemDefaultFocus();

                        if (ImGui::IsItemHovered() &&
                            ImGui::GetIO().NavActive &&
                            ImGui::GetIO().NavVisible &&
                            selectedIdx != i)
                        {
                            selectedIdx = i;
                            hooks::Regerateweaponskins();
                            config::save();
                        }
                    }

                    ImGui::EndCombo();
                }
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Recommended to use arrow keys");

                ImGui::NextColumn();

                ImGui::SetNextItemWidth(-1);
                if (ImGui::InputInt("##seed", &ws.seed, 0, 0))
                {
                    config::save();
                    uintptr_t& player = GetLocalPlayerPawn();
                    ;
                    if (player)
                    {
                        uintptr_t weaponServices = *(uintptr_t*)(player + runtime_cs2_dumper::C_BasePlayerPawn::m_pWeaponServices);
                        if (weaponServices)
                        {
                            uintptr_t vecWeapons = weaponServices + runtime_cs2_dumper::CPlayer_WeaponServices::m_hMyWeapons;

                            int size = *(int*)(vecWeapons + 0x00);
                            uintptr_t pData = *(uintptr_t*)(vecWeapons + 0x08);

                            for (int i = 0; i < size; ++i)
                            {
                                uint32_t hWeapon = *(uint32_t*)(pData + i * sizeof(uint32_t));

                                if (hWeapon == 0 || hWeapon == 0xFFFFFFFF)
                                    continue;

                                uint32_t index = hWeapon & 0x7FFF;
                                uintptr_t weapon = GetBaseEntity(index);

                                uintptr_t econ = weapon + runtime_cs2_dumper::C_EconEntity::m_AttributeManager + runtime_cs2_dumper::C_AttributeContainer::m_Item;
                                WeaponID& weaponID = *(WeaponID*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemDefinitionIndex);

                                const SkinEntry& customskin = GetCustomPaintkit(weaponID);

                                if (customskin.paintKit != 0)
                                {
                                    WeaponSkins& currentweapon = GetCustomWeaponSkin(weaponID);

                                    *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackSeed) = currentweapon.seed;
                                    *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackPaintKit) = customskin.paintKit;
                                    *(float*)(weapon + runtime_cs2_dumper::C_EconEntity::m_flFallbackWear) = ws.wear;

                                    *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bDisallowSOC) = false;
                                    *(uint64_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemID) = -1;
                                    *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDHigh) = -1;
                                    *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDLow) = -1;
                                    *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache) = true;

                                    hooks::PostDataUpdate(weapon, 1);
                                    hooks::Regerateweaponskins();
                                }
                            }
                        }
                    }
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Pattern seed");
                ImGui::NextColumn();

                ImGui::SetNextItemWidth(-1);
                if (ImGui::InputFloat("##wear", &ws.wear))
                {
                    if (ws.wear < 0.000000000000000000000000000000000000000000001f)
                        ws.wear = 0.000000000000000000000000000000000000000000001f;
                    else if (ws.wear > 1.0f)
                        ws.wear = 1.0f;

                                        uintptr_t& player = GetLocalPlayerPawn();
                    ;
                    if (player)
                    {
                        uintptr_t weaponServices = *(uintptr_t*)(player + runtime_cs2_dumper::C_BasePlayerPawn::m_pWeaponServices);
                        if (weaponServices)
                        {
                            uintptr_t vecWeapons = weaponServices + runtime_cs2_dumper::CPlayer_WeaponServices::m_hMyWeapons;

                            int size = *(int*)(vecWeapons + 0x00);
                            uintptr_t pData = *(uintptr_t*)(vecWeapons + 0x08);

                            for (int i = 0; i < size; ++i)
                            {
                                uint32_t hWeapon = *(uint32_t*)(pData + i * sizeof(uint32_t));

                                if (hWeapon == 0 || hWeapon == 0xFFFFFFFF)
                                    continue;

                                uint32_t index = hWeapon & 0x7FFF;
                                uintptr_t weapon = GetBaseEntity(index);

                                uintptr_t econ = weapon + runtime_cs2_dumper::C_EconEntity::m_AttributeManager + runtime_cs2_dumper::C_AttributeContainer::m_Item;
                                WeaponID& weaponID = *(WeaponID*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemDefinitionIndex);

                                const SkinEntry& customskin = GetCustomPaintkit(weaponID);

                                if (customskin.paintKit != 0)
                                {
                                    WeaponSkins& currentweapon = GetCustomWeaponSkin(weaponID);

                                    *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackSeed) = currentweapon.seed;
                                    *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackPaintKit) = customskin.paintKit;
                                    *(float*)(weapon + runtime_cs2_dumper::C_EconEntity::m_flFallbackWear) = ws.wear;

                                    *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bDisallowSOC) = false;
                                    *(uint64_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemID) = -1;
                                    *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDHigh) = -1;
                                    *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDLow) = -1;
                                    *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache) = true;
                                    ApplyStickers(econ);
                                    hooks::PostDataUpdate(weapon, 1);
                                    hooks::Regerateweaponskins();
                                }
                            }
                        }
                    }

                    config::save();


                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Wear value (0.00 - 1.00)");
                ImGui::NextColumn();

                if (ImGui::Checkbox("##stattrack", &ws.stattrack))
                {
                    uintptr_t& player = GetLocalPlayerPawn();
                    ;
                    if (player)
                    {
                        uintptr_t weaponServices = *(uintptr_t*)(player + runtime_cs2_dumper::C_BasePlayerPawn::m_pWeaponServices);
                        if (weaponServices)
                        {
                            uintptr_t vecWeapons = weaponServices + runtime_cs2_dumper::CPlayer_WeaponServices::m_hMyWeapons;

                            int size = *(int*)(vecWeapons + 0x00);
                            uintptr_t pData = *(uintptr_t*)(vecWeapons + 0x08);

                            for (int i = 0; i < size; ++i)
                            {
                                uint32_t hWeapon = *(uint32_t*)(pData + i * sizeof(uint32_t));

                                if (hWeapon == 0 || hWeapon == 0xFFFFFFFF)
                                    continue;

                                uint32_t index = hWeapon & 0x7FFF;
                                uintptr_t weapon = GetBaseEntity(index);

                                uintptr_t econ = weapon + runtime_cs2_dumper::C_EconEntity::m_AttributeManager + runtime_cs2_dumper::C_AttributeContainer::m_Item;
                                WeaponID& weaponID = *(WeaponID*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemDefinitionIndex);

                                const SkinEntry& customskin = GetCustomPaintkit(weaponID);

                                if (customskin.paintKit != 0)
                                {
                                    WeaponSkins& currentweapon = GetCustomWeaponSkin(weaponID);

                                    *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackSeed) = currentweapon.seed;
                                    *(int32_t*)(weapon + runtime_cs2_dumper::C_EconEntity::m_nFallbackPaintKit) = customskin.paintKit;
                                    *(float*)(weapon + runtime_cs2_dumper::C_EconEntity::m_flFallbackWear) = currentweapon.wear;

                                    *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bDisallowSOC) = false;
                                    *(uint64_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemID) = -1;
                                    *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDHigh) = -1;
                                    *(uint32_t*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemIDLow) = -1;
                                    *(bool*)(econ + runtime_cs2_dumper::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache) = true;
                                    ApplyStickers(econ);
                                    hooks::PostDataUpdate(weapon, 1);
                                    hooks::Regerateweaponskins();
                                }
                            }
                        }
                    }
                    config::save();
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("StatTrak");
                ImGui::NextColumn();

                ImGui::PopID();
            }

            ImGui::Columns(1);
            ImGui::Dummy(ImVec2(0.0f, 6.0f));
        }
        ImGui::Unindent();
    }
}
// 1. Define the original function signature
void(__stdcall* PSSetShader)(
    ID3D11DeviceContext* pContext,
    ID3D11PixelShader* pPixelShader,
    ID3D11ClassInstance* const* ppClassInstances,
    UINT NumClassInstances);

bool replaced = false;
void UpdateShaders()
{
}

void __stdcall hkPSSetShader(
    ID3D11DeviceContext* pContext,
    ID3D11PixelShader* pPixelShader,
    ID3D11ClassInstance* const* ppClassInstances,
    UINT NumClassInstances)
{
    for (auto& custom : shader_obj)
    {
        if (custom.handle == pPixelShader)
        {
            for (auto& selected_skyshader : shaders::customsky.m_shader.g_Shaders)
            {
                if (custom.type == ShaderObjType::Sky)
                {
                    if (fnv1a_64(config::graphics::skyboxes[config::graphics::skybox_slot]) == string_hashes::Galaxy1 && selected_skyshader.ps_source == shaders::g_customskygalaxy)
                    {
                        shaders::customsky.bind_constants(pContext, selected_skyshader, *(float*)(GetGlobalVarsOffset() + 0x30));
                        return PSSetShader(pContext, selected_skyshader.SHADERPS, ppClassInstances, NumClassInstances);
                    }
                    if (fnv1a_64(config::graphics::skyboxes[config::graphics::skybox_slot]) == string_hashes::Galaxy2 && selected_skyshader.ps_source == shaders::g_customskyhell)
                    {
                        shaders::customsky.bind_constants(pContext, selected_skyshader, *(float*)(GetGlobalVarsOffset() + 0x30));
                        return PSSetShader(pContext, selected_skyshader.SHADERPS, ppClassInstances, NumClassInstances);
                    }
                    if (fnv1a_64(config::graphics::skyboxes[config::graphics::skybox_slot]) == string_hashes::Galaxy3 && selected_skyshader.ps_source == shaders::g_customskyrelax)
                    {
                        shaders::customsky.bind_constants(pContext, selected_skyshader, *(float*)(GetGlobalVarsOffset() + 0x30));
                        return PSSetShader(pContext, selected_skyshader.SHADERPS, ppClassInstances, NumClassInstances);
                    }

                }
            }

            if (config::graphics::enableshittygraphics)
            {
                if (custom.type == ShaderObjType::Lightmap_s3)
                {
                    return PSSetShader(pContext, shaders::lights3.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Lightmap_s4)
                {
                    return PSSetShader(pContext, shaders::lights4.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Lightmap_s0)
                {
                    return PSSetShader(pContext, shaders::lights0.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Complex_s14)
                {
                    return PSSetShader(pContext, shaders::complex14.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Complex_s19)
                {
                    return PSSetShader(pContext, shaders::complex19.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Complex_s21)
                {
                    return PSSetShader(pContext, shaders::complex21.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Complex_s20)
                {
                    return PSSetShader(pContext, shaders::complex20.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Complex_s22)
                {
                    return PSSetShader(pContext, shaders::complex22.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Complex_s23)
                {
                    return PSSetShader(pContext, shaders::complex23.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Complex_s24)
                {
                    return PSSetShader(pContext, shaders::complex24.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Complex_s15)
                {
                    return PSSetShader(pContext, shaders::complex15.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Complex_s13)
                {
                    return PSSetShader(pContext, shaders::complex13.m_shader.g_Shaders[0].SHADERPS, ppClassInstances, NumClassInstances);
                }
                if (custom.type == ShaderObjType::Simple_s14)
                {
                    return PSSetShader(
                        pContext,
                        shaders::simple14.m_shader.g_Shaders[0].SHADERPS,
                        ppClassInstances,
                        NumClassInstances);
                }
                if (custom.type == ShaderObjType::Simple_s16)
                {
                    return PSSetShader(
                        pContext,
                        shaders::simple16.m_shader.g_Shaders[0].SHADERPS,
                        ppClassInstances,
                        NumClassInstances);
                }
                if (custom.type == ShaderObjType::Simple_s17)
                {
                    return PSSetShader(
                        pContext,
                        shaders::simple17.m_shader.g_Shaders[0].SHADERPS,
                        ppClassInstances,
                        NumClassInstances);
                }
                if (custom.type == ShaderObjType::Foliage_s14)
                {
                    return PSSetShader(
                        pContext,
                        shaders::foliage14.m_shader.g_Shaders[0].SHADERPS,
                        ppClassInstances,
                        NumClassInstances);
                }
            }
        }
    }

    PSSetShader(pContext, pPixelShader, ppClassInstances, NumClassInstances);
}
void RenderTrajectoryInternal()
{
    uintptr_t& localPawn = GetLocalPlayerPawn();

    if (localPawn)
    {
        cs2_sdk::LifeState_t& lifestate = *(cs2_sdk::LifeState_t*)(localPawn + runtime_cs2_dumper::C_BaseEntity::m_lifeState);

        if (lifestate == cs2_sdk::LifeState_t::LIFE_ALIVE)
        {
            ImDrawList* draw = ImGui::GetBackgroundDrawList();
            const auto& points = hooks::trajs;
            const auto& viewMatrix = GetViewMatrix();

            const ImU32 glowOuter = IM_COL32(0, 255, 255, 30);
            const ImU32 glowInner = IM_COL32(0, 255, 255, 70);
            const ImU32 outline = IM_COL32(0, 25, 30, 180);
            const ImU32 core = IM_COL32(0, 255, 255, 255);

            std::vector<ImVec2> run;
            run.reserve(points.size());

            auto drawRun = [&]()
            {
                if (run.size() >= 2)
                {
                    const int n = static_cast<int>(run.size());
                    draw->AddPolyline(run.data(), n, glowOuter, 0, 9.0f);
                    draw->AddPolyline(run.data(), n, glowInner, 0, 6.0f);
                    draw->AddPolyline(run.data(), n, outline, 0, 4.0f);
                    draw->AddPolyline(run.data(), n, core, 0, 2.0f);
                }
                run.clear();
            };

            for (const auto& point : points)
            {
                ImVec2 screen;
                if (WorldToScreen(point, viewMatrix, screen))
                    run.push_back(screen);
                else
                    drawRun(); // break the line where it goes off screen
            }

            // Only mark the endpoint if the final point is visible
            const bool hasEnd = !run.empty();
            const ImVec2 end = hasEnd ? run.back() : ImVec2();
            drawRun();

            if (hasEnd)
            {
                draw->AddCircleFilled(end, 10.0f, IM_COL32(0, 255, 255, 40), 24);
                draw->AddCircle(end, 10.0f, IM_COL32(0, 255, 255, 200), 24, 1.5f);
                draw->AddCircleFilled(end, 4.5f, outline, 16);
                draw->AddCircleFilled(end, 3.0f, core, 16);
            }
        }
    }
}

void RenderTrajectory()
{
    __try
    {
        RenderTrajectoryInternal();
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
}

HRESULT __stdcall hkPresent11(IDXGISwapChain* pSwapChain,
                              UINT SyncInterval,
                              UINT Flags)
{
    if (!init2)
    {
        DXGI_SWAP_CHAIN_DESC desc{};
        if (FAILED(pSwapChain->GetDesc(&desc)))
            return oPresent(pSwapChain, SyncInterval, Flags);

        if (FAILED(pSwapChain->GetDevice(
                __uuidof(ID3D11Device),
                (void**)&device)))
        {
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        device->GetImmediateContext(&context);

        ID3D11Texture2D* backBuffer = nullptr;
        if (SUCCEEDED(pSwapChain->GetBuffer(
                0,
                __uuidof(ID3D11Texture2D),
                (void**)&backBuffer)))
        {
            device->CreateRenderTargetView(
                backBuffer,
                nullptr,
                &renderTargetView);

            backBuffer->Release();
        }

        ImGui::CreateContext();
        impl::win32::init(desc.OutputWindow);
        ImGui_ImplWin32_Init(desc.OutputWindow);
        ImGui_ImplDX11_Init(device, context);

        ImGuiIO& io = ImGui::GetIO();
        fonts::Load(io);
        ApplyTheme();

        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.IniFilename = cfilepath.c_str();

        shaders::R_CAS.Init(device, context, pSwapChain);
        shaders::lumasharpen.Init(device, context, pSwapChain);
        shaders::customsky.Init(device, pSwapChain);
        shaders::motionblur.Init(device, context, pSwapChain);
        shaders::temperature.Init(device, context, pSwapChain);
        shaders::lights3.Init(device, context, pSwapChain);
        shaders::lights4.Init(device, context, pSwapChain);
        shaders::lights0.Init(device, context, pSwapChain);
        shaders::complex14.Init(device, context, pSwapChain);
        shaders::complex19.Init(device, context, pSwapChain);
        shaders::complex21.Init(device, context, pSwapChain);
        shaders::complex20.Init(device, context, pSwapChain);
        shaders::complex22.Init(device, context, pSwapChain);
        shaders::complex23.Init(device, context, pSwapChain);
        shaders::complex24.Init(device, context, pSwapChain);
        shaders::complex15.Init(device, context, pSwapChain);
        shaders::complex13.Init(device, context, pSwapChain);
        shaders::simple14.Init(device, context, pSwapChain);
        shaders::simple16.Init(device, context, pSwapChain);
        shaders::simple17.Init(device, context, pSwapChain);
        shaders::foliage14.Init(device, context, pSwapChain);

#if UNKNOWNCHEATS == 0
        decartd3d11.Init(device, context, pSwapChain);
        
        if (config::graphics::generative_ai)
        {
            decartd3d11.Connect(config::graphics::ai_model, config::graphics::ai_token, config::graphics::ai_prompt); 
        }
        #endif
        
         void* pPSSetShader = (*reinterpret_cast<void***>(context))[9];

        static safetyhook::InlineHook g_setshaderHook = safetyhook::create_inline(
            pPSSetShader,
            reinterpret_cast<void*>(hkPSSetShader));

        PSSetShader = g_setshaderHook.original<void(__stdcall*)(ID3D11DeviceContext * pContext, ID3D11PixelShader * pPixelShader, ID3D11ClassInstance* const* ppClassInstances, UINT NumClassInstances)>();

        init2 = true;
    }
#if UNKNOWNCHEATS == 0
    if (config::graphics::generative_ai)
    {
        decartd3d11.CaptureAndSend();
        decartd3d11.UpdateOutputTexture();

        if (renderTargetView)
            decartd3d11.DrawOutputToBackbuffer(renderTargetView);
    }
    #endif
    for (auto& chosenshader : config::graphics::shadercount)
    {
        uint64_t currentshader = fnv1a_64(chosenshader.second.shaders[chosenshader.second.currentshader]);

        if (currentshader == string_hashes::LumaSharp)
            shaders::lumasharpen.Update(context, pSwapChain, renderTargetView);

        if (currentshader == string_hashes::RCAS)
            shaders::R_CAS.Update(context, pSwapChain, renderTargetView);

        if (currentshader == string_hashes::Temperature)
            shaders::temperature.Update(context, pSwapChain, renderTargetView);

        if (currentshader == string_hashes::MotionBlur)
            shaders::motionblur.Update(context, pSwapChain, renderTargetView);
    }
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
#if UNKNOWNCHEATS == 0
    Hacks::ProfileCheck::Update();
#endif
    if (config::show)
    {

#if UNKNOWNCHEATS == 0
        Hacks::ProfileCheck::RenderOverlay();
#endif

            ImGuiIO& io = ImGui::GetIO();

            constexpr ImGuiWindowFlags windowFlags =
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
            if (!std::filesystem::exists(cfilepath))
            {
                ImGui::SetNextWindowSize(ImVec2(640, 480), ImGuiCond_Once);
            }
            ImGui::Begin("Menu", nullptr, windowFlags);

            ImVec2 winPos = ImGui::GetWindowPos();
            ImVec2 winSize = ImGui::GetWindowSize();
            ImDrawList* dl = ImGui::GetWindowDrawList();

            dl->AddRectFilled(
                winPos, ImVec2(winPos.x + winSize.x, winPos.y + kTitleBarHeight),
                Col(ImVec4(0.03f, 0.03f, 0.04f, 1.0f)), 12.0f, ImDrawCornerFlags_Top);
            dl->AddLine(
                ImVec2(winPos.x, winPos.y + kTitleBarHeight), ImVec2(winPos.x + winSize.x, winPos.y + kTitleBarHeight),
                ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.06f)));

            dl->AddText(fonts::Header, 20.0f, ImVec2(winPos.x + 20.0f, winPos.y + 15.0f), Col(kAccent), ICON_PH_CROSSHAIR);
            dl->AddText(fonts::Header, 20.0f, ImVec2(winPos.x + 50.0f, winPos.y + 15.0f), ImGui::GetColorU32(ImVec4(0.95f, 0.95f, 0.97f, 1.0f)), "Internal");

            static const char* hint = "ALT to toggle";
            ImVec2 hintSize = fonts::Body->CalcTextSizeA(16.0f, FLT_MAX, 0.0f, hint);
            dl->AddText(fonts::Body, 16.0f, ImVec2(winPos.x + winSize.x - hintSize.x - 20.0f, winPos.y + (kTitleBarHeight - hintSize.y) * 0.5f),
                        ImGui::GetColorU32(ImVec4(0.5f, 0.52f, 0.56f, 1.0f)), hint);

            ImGui::SetCursorScreenPos(winPos);
            ImGui::InvisibleButton("##TitleBarDrag", ImVec2(winSize.x, kTitleBarHeight));
            if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
            {
                ImVec2 delta = ImGui::GetIO().MouseDelta;
                ImGui::SetWindowPos(ImVec2(winPos.x + delta.x, winPos.y + delta.y));
            }

            dl->AddRectFilled(
                ImVec2(winPos.x, winPos.y + kTitleBarHeight), ImVec2(winPos.x + kSidebarWidth, winPos.y + winSize.y),
                ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.02f)), 12.0f, ImDrawCornerFlags_BotLeft);
            dl->AddLine(
                ImVec2(winPos.x + kSidebarWidth, winPos.y + kTitleBarHeight), ImVec2(winPos.x + kSidebarWidth, winPos.y + winSize.y),
                ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.06f)));

            ImGui::PushFont(fonts::Body);

            ImGui::SetCursorScreenPos(ImVec2(winPos.x, winPos.y + kTitleBarHeight));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 16.0f));
            ImGui::BeginChild("##Sidebar", ImVec2(kSidebarWidth, winSize.y - kTitleBarHeight), false, ImGuiWindowFlags_NoScrollbar);
            ImGui::PopStyleVar();

            for (const TabInfo& t : kTabs)
            {
                if (NavItem(t.icon, t.label, g_currentTab == t.tab))
                    g_currentTab = t.tab;
                ImGui::Dummy(ImVec2(0.0f, 4.0f));
            }

            ImGui::EndChild();

            ImGui::SetCursorScreenPos(ImVec2(winPos.x + kSidebarWidth, winPos.y + kTitleBarHeight));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24.0f, 20.0f));
            ImGui::BeginChild("##Content", ImVec2(winSize.x - kSidebarWidth, winSize.y - kTitleBarHeight), false);
            ImGui::PopStyleVar();

            switch (g_currentTab)
            {
            case Tab::Gameplay: DrawGameplayTab(); break;
            case Tab::Perfomance: DrawPerfomanceTab(); break;
            case Tab::Sound: DrawSoundsTab(); break;
            case Tab::Graphics: DrawGraphicsTab(); break;
            case Tab::ViewModel: DrawViewModelTab(); break;
            case Tab::Skins: DrawSkinsTab(); break;
#if UNKNOWNCHEATS == 0
            case Tab::ProfileCheck: Hacks::ProfileCheck::RenderTab(); break;
#endif
            }

            ImGui::EndChild();

            ImGui::PopFont();

            ImGui::End();


        
    }
    RenderTrajectory();
   
    ImGui::Render();

    if (renderTargetView)
        context->OMSetRenderTargets(1, &renderTargetView, nullptr);

    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    return oPresent(pSwapChain, SyncInterval, Flags);
}


void impl::d3d11::init()
{
    static safetyhook::InlineHook g_presentHook = safetyhook::create_inline((void*)kiero::g_methodsTable[8], reinterpret_cast<void*>(hkPresent11));

    oPresent = g_presentHook.original<HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT)>();
}

#endif // KIERO_INCLUDE_D3D11