#pragma once
#include "pch.h"

std::string GetSteamPath();

inline float x = 0;
inline float y = 0;
inline float z = 0;
inline float x_rot = 0;
inline float y_rot = 0;
inline void PrecacheResource(const char*);

namespace config
{
    inline bool show = true;

    inline std::vector<std::string> skinconfigs;
    inline int currentskinconfigindex = 0;

    namespace gui
    {
        inline bool shadow1_grayed = false;
        inline bool shadow2_grayed = false;
        inline bool indirect_grayed = false;

        inline int keybind = 12; //vk alt
    }

    namespace graphics
    {
        struct shaderconfig
        {
            int currentshader = 0;
            std::vector<const char*> shaders = { "None", "Luma Sharp", "MotionBlur", "RCAS", "Temperature" };
        };
        inline int weather = 0;
        inline std::vector<const char*> weathers;

        inline const char* shaderslots[] = {
            "Slot 1",
            "Slot 2",
            "Slot 3",
            "Slot 4",
            "Slot 5",
            "Slot 6",
            "Slot 7",
            "Slot 8",
            "Slot 9",
            "Slot 10",
            "Slot 11"
        };
        inline const char* skyboxes[] = {
            "None",
            "Galaxy 1",
            "Galaxy 2",
            "Galaxy 3",
        };
        inline int weapon_slot = 0;
        inline int skybox_slot = 0;

        inline std::unordered_map<int, shaderconfig> shadercount;

        inline int currentshader = 0;
        //
        inline int rain_amount = 4;
        inline bool rain_enable = false;
        inline bool rain_viewmodel_enable = false;
        inline bool removelocalplayerlegs = false;
        inline float m_tonemap = 1;
        inline bool generative_ai = false;
        inline std::string ai_model = "lucy-restyle-2";
        inline std::string ai_prompt = "water";
        inline std::string ai_token = "";
        inline bool enableplayershadows = true;
        inline bool enableplayershadows2 = true;
        inline bool enablepostprocessing = true;
        inline bool enableparticles = true;
        inline bool enabledecals = true;
        inline bool enablewaterEffects = true;
        inline bool enablephysics = true;
        inline bool enableanimgraph2 = true;

        inline bool enablemapoptimization = false;
        inline bool enableindirectlighting = true;
        inline bool enableskybox = true;
        inline bool enableshittygraphics = false;
        inline bool fog_enable = false;
        inline bool fog_cubemap = true;
        inline bool fog_colorful = false;
        inline float fog_density = 1;
        inline Vector fog_color = { 1, 1, 1 };
        inline float fog_start = 0;
        inline float fog_end = 1000;
        inline bool fog_player = false;
        inline Vector skybox_color = { 0, 0, 0 };
    }

    namespace gameplay
    {
        inline int fov = 90;
        inline bool extrapolation = false;
        inline float extrapolation_amount = 0.25f;
        inline float crosshair_length = -1;
        inline bool SniperSensitivity_zoom1 = false;
        inline bool grenade_camera = false;
        inline bool SniperSensitivity_zoom2 = false;
        inline bool disablesniperfov = false;
        inline bool disablesnipersensitivity = false;
        inline bool bunnyhop = false;
        inline bool fpx_max_fix = true;
        inline bool subtickinputfix = true;
        inline bool camera_grenade = false;
        inline bool awp3_1slot = false;
        inline bool antihold = false;
        inline bool customawpscope = false;
        inline bool updateworld = true;
        inline std::unordered_map<int, int> SkinSelections;
        inline std::vector<StickerAttribute> StickerSelections = { StickerAttribute(), StickerAttribute(), StickerAttribute(), StickerAttribute(), StickerAttribute() };

        inline int currentagent = 0;
        inline bool skinchanger = true;
        inline int selectedknife = 0;

        inline bool stickers = true;
        inline int selectedglove = 0;
        inline int selectedbullettracer = 0;
        inline std::vector<const char*> stickerslots = {
            "sticker slot 1",
            "sticker slot 2",
            "sticker slot 3",
            "sticker slot 4",
            "sticker slot 5"
        };

        namespace viewmodel
        {
            inline bool sway = true;
            inline float z = -1.5;
            inline float x = 2.5;
            inline float y = 0;
            inline float fov = 70;
            inline bool recoil = true;
            inline bool left = false;

            inline float scale_bob_x = 1;
            inline float scale_bob_y = 1;
            inline float scale_bob_z = 1;
        }
    }

    namespace sound
    {
        inline bool old_csgo_sounds = false;
        inline float footsteps_volume = 1;
        inline float ambient_volume = 1;
        inline float weapons_volume = 1;
        inline float weaponsdistant_volume = 1;
        inline float voice = 1;
    }

    inline constexpr const char* File = "config.json";

    // ---------------------------------------------------------------
    // JSON helpers
    // `ptr` is a JSON pointer such as "/gameplay/fov".
    // write() creates intermediate objects automatically.
    // read() leaves the variable untouched if the key is missing or has
    // the wrong type, so old/partial configs keep their defaults.
    // ---------------------------------------------------------------
    namespace detail
    {
        using json = nlohmann::json;

        template <typename T>
        inline void write(json& j, const char* ptr, const T& value)
        {
            j[json::json_pointer(ptr)] = value;
        }

        template <typename T>
        inline void read(const json& j, const char* ptr, T& out)
        {
            try
            {
                const json::json_pointer p(ptr);
                if (j.contains(p))
                    out = j.at(p).get<T>();
            }
            catch (...)
            {
            }
        }

        inline json vec_to_json(const Vector& v)
        {
            return json::array({ v.x, v.y, v.z });
        }

        inline void vec_from_json(const json& j, const char* ptr, Vector& v)
        {
            try
            {
                const json::json_pointer p(ptr);
                if (!j.contains(p))
                    return;

                const auto& a = j.at(p);
                if (a.is_array() && a.size() >= 3)
                {
                    v.x = a[0].get<float>();
                    v.y = a[1].get<float>();
                    v.z = a[2].get<float>();
                }
            }
            catch (...)
            {
            }
        }

        inline std::filesystem::path skinconfig_path()
        {
            return std::filesystem::path(GetSteamPath()) /
                   (skinconfigs[currentskinconfigindex] + ".skinconfig");
        }

        inline bool write_file(const std::filesystem::path& path, const json& j)
        {
            std::ofstream out(path);
            if (!out.is_open())
                return false;

            out << j.dump(4);
            return true;
        }

        inline bool read_file(const std::filesystem::path& path, json& j)
        {
            std::ifstream in(path);
            if (!in.is_open())
                return false;

            // allow_exceptions = false -> returns a discarded value on parse error
            j = json::parse(in, nullptr, false);
            return !j.is_discarded() && j.is_object();
        }
    }

    inline void saveskinconfig()
    {
        using namespace detail;

        if (currentskinconfigindex < 0 ||
            currentskinconfigindex >= static_cast<int>(skinconfigs.size()))
            return;

        json j;

        j["currentagent"] = gameplay::currentagent;
        j["selectedknife"] = gameplay::selectedknife;
        j["selectedglove"] = gameplay::selectedglove;

        // unordered_map<int,int> -> array of pairs (JSON object keys must be strings)
        json skins = json::array();
        for (const auto& [weaponID, skinIndex] : gameplay::SkinSelections)
            skins.push_back({ { "weapon", weaponID }, { "skin", skinIndex } });
        j["skins"] = std::move(skins);

        json table = json::array();
        for (auto& ws : weaponSkinTable)
        {
            table.push_back({ { "seed", ws.seed },
                              { "wear", ws.wear },
                              { "stattrack", ws.stattrack } });
        }
        j["weaponSkinTable"] = std::move(table);

        json stickers = json::array();
        for (const auto& s : gameplay::StickerSelections)
        {
            stickers.push_back({ { "id", s.id },
                                 { "x", s.x },
                                 { "y", s.y },
                                 { "scale", s.scale },
                                 { "wear", s.wear } });
        }
        j["stickers"] = std::move(stickers);

        write_file(skinconfig_path(), j);
    }

    inline void refreshskinconfigs()
    {
        skinconfigs.clear();
        skinconfigs.push_back("default");

        std::filesystem::path directory = GetSteamPath();

        if (!std::filesystem::exists(directory))
            return;

        for (const auto& entry : std::filesystem::directory_iterator(directory))
        {
            if (!entry.is_regular_file())
                continue;

            if (entry.path().stem().string() != "default" && entry.path().extension() == ".skinconfig")
            {
                skinconfigs.push_back(entry.path().stem().string());
            }
        }

        if (skinconfigs.empty())
        {
            config::saveskinconfig();
            return;
        }

        if (currentskinconfigindex < 0 ||
            currentskinconfigindex >= static_cast<int>(skinconfigs.size()))
        {
            currentskinconfigindex = 0;
        }
    }

    inline void loadskinconfig()
    {
        using namespace detail;

        if (currentskinconfigindex < 0 ||
            currentskinconfigindex >= static_cast<int>(skinconfigs.size()))
            return;

        json j;
        if (!read_file(skinconfig_path(), j))
            return;

        read(j, "/currentagent", gameplay::currentagent);
        read(j, "/selectedknife", gameplay::selectedknife);
        read(j, "/selectedglove", gameplay::selectedglove);

        // Skin selections
        if (j.contains("skins") && j["skins"].is_array())
        {
            gameplay::SkinSelections.clear();

            for (const auto& e : j["skins"])
            {
                if (e.contains("weapon") && e.contains("skin"))
                    gameplay::SkinSelections[e["weapon"].get<int>()] = e["skin"].get<int>();
            }
        }

        // Weapon skin table (matched by index)
        if (j.contains("weaponSkinTable") && j["weaponSkinTable"].is_array())
        {
            const auto& arr = j["weaponSkinTable"];
            size_t i = 0;

            for (auto& ws : weaponSkinTable)
            {
                if (i >= arr.size())
                    break;

                const auto& e = arr[i++];
                try
                {
                    if (e.contains("seed")) ws.seed = e["seed"].get<decltype(ws.seed)>();
                    if (e.contains("wear")) ws.wear = e["wear"].get<decltype(ws.wear)>();
                    if (e.contains("stattrack")) ws.stattrack = e["stattrack"].get<decltype(ws.stattrack)>();
                }
                catch (...)
                {
                }
            }
        }

        // Stickers
        if (j.contains("stickers") && j["stickers"].is_array())
        {
            const auto& arr = j["stickers"];
            const size_t count = (std::min)(arr.size(), gameplay::StickerSelections.size());

            for (size_t i = 0; i < count; i++)
            {
                auto& s = gameplay::StickerSelections[i];
                const auto& e = arr[i];
                try
                {
                    if (e.contains("id")) s.id = e["id"].get<decltype(s.id)>();
                    if (e.contains("x")) s.x = e["x"].get<decltype(s.x)>();
                    if (e.contains("y")) s.y = e["y"].get<decltype(s.y)>();
                    if (e.contains("scale")) s.scale = e["scale"].get<decltype(s.scale)>();
                    if (e.contains("wear")) s.wear = e["wear"].get<decltype(s.wear)>();
                }
                catch (...)
                {
                }
            }
        }
    }

    inline void save()
    {
        using namespace detail;

        json j;

        // Gameplay
        write(j, "/gameplay/fov", gameplay::fov);
        write(j, "/gameplay/fps_max_fix", gameplay::fpx_max_fix);
        write(j, "/gameplay/bunnyhop", gameplay::bunnyhop);
        write(j, "/gameplay/subtickinputfix", gameplay::subtickinputfix);
        write(j, "/gameplay/disablesniperfov", gameplay::disablesniperfov);
        write(j, "/gameplay/disablesnipersensitivity", gameplay::disablesnipersensitivity);
        write(j, "/gameplay/SniperSensitivity_zoom1", gameplay::SniperSensitivity_zoom1);
        write(j, "/gameplay/SniperSensitivity_zoom2", gameplay::SniperSensitivity_zoom2);
        write(j, "/gameplay/customawpscope", gameplay::customawpscope);
        write(j, "/gameplay/selectedbullettracer", gameplay::selectedbullettracer);
        write(j, "/gameplay/awp3_1slot", gameplay::awp3_1slot);
        write(j, "/gameplay/skinchanger", gameplay::skinchanger);
        write(j, "/gameplay/antihold", gameplay::antihold);
        write(j, "/gameplay/stickers", gameplay::stickers);
        write(j, "/gameplay/updateworld", gameplay::updateworld);
        write(j, "/gameplay/camera_grenade", gameplay::camera_grenade);
        write(j, "/gameplay/extrapolation", gameplay::extrapolation);
        write(j, "/gameplay/extrapolationamount", gameplay::extrapolation_amount);
        write(j, "/gameplay/crosshairlength", gameplay::crosshair_length);

        // Viewmodel
        write(j, "/viewmodel/sway", gameplay::viewmodel::sway);
        write(j, "/viewmodel/recoil", gameplay::viewmodel::recoil);
        write(j, "/viewmodel/z", gameplay::viewmodel::z);
        write(j, "/viewmodel/y", gameplay::viewmodel::y);
        write(j, "/viewmodel/x", gameplay::viewmodel::x);
        write(j, "/viewmodel/fov", gameplay::viewmodel::fov);
        write(j, "/viewmodel/left", gameplay::viewmodel::left);
        write(j, "/viewmodel/scale_bob_x", gameplay::viewmodel::scale_bob_x);
        write(j, "/viewmodel/scale_bob_y", gameplay::viewmodel::scale_bob_y);
        write(j, "/viewmodel/scale_bob_z", gameplay::viewmodel::scale_bob_z);

        // Graphics
        write(j, "/graphics/enableparticles", graphics::enableparticles);
        write(j, "/graphics/rain_enable", graphics::rain_enable);
        write(j, "/graphics/rain_amount", graphics::rain_amount);
        write(j, "/graphics/rain_viewmodel_enable", graphics::rain_viewmodel_enable);
        write(j, "/graphics/weather", graphics::weather);
        write(j, "/graphics/enableshittygraphics", graphics::enableshittygraphics);

        write(j, "/graphics/fog_enable", graphics::fog_enable);
        write(j, "/graphics/fog_density", graphics::fog_density);
        write(j, "/graphics/fog_start", graphics::fog_start);
        write(j, "/graphics/fog_end", graphics::fog_end);
        write(j, "/graphics/fog_color", vec_to_json(graphics::fog_color));
        write(j, "/graphics/fog_player", graphics::fog_player);
        write(j, "/graphics/fog_colorful", graphics::fog_colorful);
        write(j, "/graphics/fog_cubemap", graphics::fog_cubemap);
        write(j, "/graphics/skybox_color", vec_to_json(graphics::skybox_color));
        write(j, "/graphics/m_tonemap", graphics::m_tonemap);
        write(j, "/graphics/enablepostprocessing", graphics::enablepostprocessing);
        write(j, "/graphics/enableplayershadows", graphics::enableplayershadows);
        write(j, "/graphics/enableplayershadows2", graphics::enableplayershadows2);
        write(j, "/graphics/enabledecals", graphics::enabledecals);
        write(j, "/graphics/enablewaterEffects", graphics::enablewaterEffects);
        write(j, "/graphics/enablephysics", graphics::enablephysics);
        write(j, "/graphics/enableanimgraph2", graphics::enableanimgraph2);
        write(j, "/graphics/enablemapoptimization", graphics::enablemapoptimization);
        write(j, "/graphics/removelocalplayerlegs", graphics::removelocalplayerlegs);
        write(j, "/graphics/enableindirectlighting", graphics::enableindirectlighting);
        write(j, "/graphics/enableskybox", graphics::enableskybox);

        // Sound
        write(j, "/sound/old_csgo_sounds", sound::old_csgo_sounds);
        write(j, "/sound/voice", sound::voice);
        write(j, "/sound/footsteps_volume", sound::footsteps_volume);
        write(j, "/sound/ambient_volume", sound::ambient_volume);
        write(j, "/sound/weaponsdistant_volume", sound::weaponsdistant_volume);
        write(j, "/sound/weapons_volume", sound::weapons_volume);

        // Selected skin config
        write(j, "/currentskinconfigindex", currentskinconfigindex);

        // Shader slots
        json slots = json::array();
        for (int i = 0; i < 11; i++)
            slots.push_back(graphics::shadercount[i].currentshader);
        j["shaders"]["slots"] = std::move(slots);

        // Shader settings
      
        write(j, "/shaders/lumasharpen/sharpness", shaders::lumasharpen.sharpness);
        write(j, "/shaders/lumasharpen/clampStrength", shaders::lumasharpen.clampStrength);
        write(j, "/shaders/lumasharpen/sharpness", shaders::lumasharpen.sharpness);
        write(j, "/shaders/lumasharpen/clampStrength", shaders::lumasharpen.clampStrength);

        // RCAS
        write(j, "/shaders/rcas/sharpness", shaders::R_CAS.sharpness);

        // Temperature
        write(j, "/shaders/temperature/temperature", shaders::temperature.temperature);
        write(j, "/shaders/temperature/strength", shaders::temperature.strength);
        write(j, "/shaders/temperature/preserveLuma", shaders::temperature.preserveLuma);

        // Motion Blur
        write(j, "/shaders/motionblur/intensity", shaders::motionblur.intensity);
        write(j, "/shaders/motionblur/samples", shaders::motionblur.samples);
        write(j, "/shaders/motionblur/softFalloff", shaders::motionblur.softFalloff);
        write(j, "/shaders/motionblur/threshold", shaders::motionblur.threshold);


        write(j, "/gui/keybind", gui::keybind);

        write(j, "/graphics/generative_ai", graphics::generative_ai);
        write(j, "/graphics/ai_model", graphics::ai_model);
        write(j, "/graphics/ai_prompt", graphics::ai_prompt);
        write(j, "/graphics/ai_token", graphics::ai_token);
        write(j, "/graphics/skybox_slot", graphics::skybox_slot);
        write(j, "/graphics/weapon_slot", graphics::weapon_slot);
        write_file(std::filesystem::path(GetSteamPath()) / File, j);

        saveskinconfig();
    }

    inline void load()
    {
        using namespace detail;

        json j;
        if (!read_file(std::filesystem::path(GetSteamPath()) / File, j))
            return;

        // Gameplay
        read(j, "/gameplay/fov", gameplay::fov);
        read(j, "/gameplay/bunnyhop", gameplay::bunnyhop);
        read(j, "/gameplay/subtickinputfix", gameplay::subtickinputfix);
        read(j, "/gameplay/disablesniperfov", gameplay::disablesniperfov);
        read(j, "/gameplay/disablesnipersensitivity", gameplay::disablesnipersensitivity);
        read(j, "/gameplay/SniperSensitivity_zoom1", gameplay::SniperSensitivity_zoom1);
        read(j, "/gameplay/SniperSensitivity_zoom2", gameplay::SniperSensitivity_zoom2);
        read(j, "/gameplay/customawpscope", gameplay::customawpscope);
        read(j, "/gameplay/selectedbullettracer", gameplay::selectedbullettracer);
        read(j, "/gameplay/awp3_1slot", gameplay::awp3_1slot);
        read(j, "/gameplay/skinchanger", gameplay::skinchanger);
        read(j, "/gameplay/antihold", gameplay::antihold);
        read(j, "/gameplay/stickers", gameplay::stickers);
        read(j, "/gameplay/updateworld", gameplay::updateworld);
        read(j, "/gameplay/camera_grenade", gameplay::camera_grenade);
        read(j, "/gameplay/extrapolation", gameplay::extrapolation);
        read(j, "/gameplay/extrapolationamount", gameplay::extrapolation_amount);
        read(j, "/gameplay/crosshairlength", gameplay::crosshair_length);

        // Viewmodel
        read(j, "/viewmodel/sway", gameplay::viewmodel::sway);
        read(j, "/viewmodel/recoil", gameplay::viewmodel::recoil);
        read(j, "/viewmodel/z", gameplay::viewmodel::z);
        read(j, "/viewmodel/y", gameplay::viewmodel::y);
        read(j, "/viewmodel/x", gameplay::viewmodel::x);
        read(j, "/viewmodel/fov", gameplay::viewmodel::fov);
        read(j, "/viewmodel/left", gameplay::viewmodel::left);
        read(j, "/viewmodel/scale_bob_x", gameplay::viewmodel::scale_bob_x);
        read(j, "/viewmodel/scale_bob_y", gameplay::viewmodel::scale_bob_y);
        read(j, "/viewmodel/scale_bob_z", gameplay::viewmodel::scale_bob_z);
        read(j, "/graphics/enableparticles", graphics::enableparticles);
        read(j, "/graphics/rain_enable", graphics::rain_enable);
        read(j, "/graphics/rain_amount", graphics::rain_amount);
        read(j, "/graphics/rain_viewmodel_enable", graphics::rain_viewmodel_enable);
        read(j, "/graphics/weather", graphics::weather);
        read(j, "/graphics/enableshittygraphics", graphics::enableshittygraphics);
        read(j, "/graphics/fog_enable", graphics::fog_enable);
        read(j, "/graphics/fog_density", graphics::fog_density);
        read(j, "/graphics/fog_start", graphics::fog_start);
        read(j, "/graphics/fog_end", graphics::fog_end);
        vec_from_json(j, "/graphics/fog_color", graphics::fog_color);
        read(j, "/graphics/fog_player", graphics::fog_player);
        read(j, "/graphics/fog_colorful", graphics::fog_colorful);
        read(j, "/graphics/fog_cubemap", graphics::fog_cubemap);

        vec_from_json(j, "/graphics/skybox_color", graphics::skybox_color);
        read(j, "/graphics/m_tonemap", graphics::m_tonemap);
        read(j, "/graphics/enablepostprocessing", graphics::enablepostprocessing);
        read(j, "/graphics/enableplayershadows", graphics::enableplayershadows);
        read(j, "/graphics/enableplayershadows2", graphics::enableplayershadows2);
        read(j, "/graphics/enabledecals", graphics::enabledecals);
        read(j, "/graphics/enablewaterEffects", graphics::enablewaterEffects);
        read(j, "/graphics/enablephysics", graphics::enablephysics);
        read(j, "/graphics/enableanimgraph2", graphics::enableanimgraph2);
        read(j, "/graphics/enablemapoptimization", graphics::enablemapoptimization);
        read(j, "/graphics/removelocalplayerlegs", graphics::removelocalplayerlegs);
        read(j, "/graphics/enableindirectlighting", graphics::enableindirectlighting);
        read(j, "/graphics/enableskybox", graphics::enableskybox);

        // Sound
        read(j, "/sound/old_csgo_sounds", sound::old_csgo_sounds);
        read(j, "/sound/footsteps_volume", sound::footsteps_volume);
        read(j, "/sound/ambient_volume", sound::ambient_volume);
        read(j, "/sound/weaponsdistant_volume", sound::weaponsdistant_volume);
        read(j, "/sound/weapons_volume", sound::weapons_volume);

        read(j, "/currentskinconfigindex", currentskinconfigindex);

        // Shader slots
        if (j.contains("shaders") && j["shaders"].contains("slots") && j["shaders"]["slots"].is_array())
        {
            const auto& slots = j["shaders"]["slots"];
            for (int i = 0; i < 11 && i < static_cast<int>(slots.size()); i++)
            {
                try
                {
                    graphics::shadercount[i].currentshader = slots[i].get<int>();
                }
                catch (...)
                {
                }
            }
        }


read(j, "/shaders/lumasharpen/sharpness", shaders::lumasharpen.sharpness);
        read(j, "/shaders/lumasharpen/clampStrength", shaders::lumasharpen.clampStrength);

        // RCAS
        read(j, "/shaders/rcas/sharpness", shaders::R_CAS.sharpness);

        // Temperature
        read(j, "/shaders/temperature/temperature", shaders::temperature.temperature);
        read(j, "/shaders/temperature/strength", shaders::temperature.strength);
        read(j, "/shaders/temperature/preserveLuma", shaders::temperature.preserveLuma);

        // Motion Blur
        read(j, "/shaders/motionblur/intensity", shaders::motionblur.intensity);
        read(j, "/shaders/motionblur/samples", shaders::motionblur.samples);
        read(j, "/shaders/motionblur/softFalloff", shaders::motionblur.softFalloff);
        read(j, "/shaders/motionblur/threshold", shaders::motionblur.threshold);
      
        read(j, "/gui/keybind", gui::keybind);
        
        read(j, "/graphics/generative_ai", graphics::generative_ai);
        read(j, "/graphics/ai_model", graphics::ai_model);
        read(j, "/graphics/ai_prompt", graphics::ai_prompt);
        read(j, "/graphics/ai_token", graphics::ai_token);
        read(j, "/graphics/skybox_slot", graphics::skybox_slot);
        read(j, "/graphics/weapon_slot", graphics::weapon_slot);

        refreshskinconfigs();

        // Load selected skin config
        loadskinconfig();

        if (j.is_object() && j.contains("shaders") && j["shaders"].is_object())
        {
            const auto& shaders = j["shaders"];

            if (shaders.contains("slots") && shaders["slots"].is_array())
            {
                const auto& slots = shaders["slots"];

                // Safely get the max slots from the actual shadercount array/vector size
                const int max_slots = static_cast<int>(std::size(graphics::shadercount));
                const int count = std::min({ 11, max_slots, static_cast<int>(slots.size()) });

                for (int i = 0; i < count; ++i)
                {
                    if (!slots[i].is_number_integer())
                    {
                        continue;
                    }

                    const int shader_id = slots[i].get<int>();
                    const int max_shader_index = static_cast<int>(graphics::shadercount[i].shaders.size());

                    // Strictly validate against the actual vector bounds (0 to 4)
                    if (shader_id >= 0 && shader_id < max_shader_index)
                    {
                        graphics::shadercount[i].currentshader = shader_id;
                    }
                    else
                    {
                        // Fallback to 0 ("None") if the config value was tampered with or out of range
                        graphics::shadercount[i].currentshader = 0;
                    }
                }
            }
        }
    }
}