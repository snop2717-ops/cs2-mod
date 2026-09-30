#pragma once
#include "pch.h"
#include <filesystem>

std::string GetSteamPath();

inline float x = 0;
inline float y = 0;
inline float z = 0;
inline float x_rot = 0;
inline float y_rot = 0;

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
    }

    namespace graphics
    {
        struct shaderconfig
        {
            int currentshader = 0;
            std::vector<const char*> shaders = { "None", "Retro", "Bloom", "Deepdream", "Posterize", "CRT", "Edge Detection", "Luma Sharp", "ASCII", "LSD" };
        };
        inline int weather = 0;
        inline std::vector<const char*> weathers = { "particles/rain_fx/rain_volume_vanity.vpcf" };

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
        inline std::unordered_map<int, shaderconfig> shadercount;

        inline int currentshader = 0;
        //
        inline int rain_amount = 4;
        inline bool rain_enable = false;
        inline bool rain_viewmodel_enable = false;
        inline bool removelocalplayerlegs = false;
        inline float m_tonemap = 1;

        inline bool enablehair = true;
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
        inline bool enablesun = true;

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
        inline bool SniperSensitivity_zoom1 = false;
        inline bool SniperSensitivity_zoom2 = false;
        inline bool disablesniperfov = false;
        inline int selected_weaponmodel = 0;
        inline bool disablesnipersensitivity = false;
        inline bool bunnyhop = false;
        inline bool subtickinputfix = true;
        inline bool awp3_1slot = false;
        inline bool antihold = false;
        inline bool customawpscope = false;
        inline bool updateworld = true;
        inline std::unordered_map<int, int> SkinSelections;
        inline std::vector<StickerAttribute> StickerSelections = { StickerAttribute(), StickerAttribute(), StickerAttribute(), StickerAttribute(), StickerAttribute() };

        inline int currentagent = 0;
        inline bool skinchanger = true;
        inline int selectedknife = 0;
        inline bool gloves = true;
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
            inline bool disablesway = true;
            inline bool ironsight = false;
            inline float down = 0;
            inline float distance = 1;
            inline float fov = 60;

            inline float scale_bob_x = 1;
            inline float scale_bob_y = 1;
            inline float scale_bob_z = 1;

        }
    }

    namespace sound
    {
        inline float footsteps_volume = 1;
        inline int footstep_distance = 2000;
        inline float ambient_volume = 1;
        inline float weapons_volume = 1;
        inline float weaponsdistant_volume = 1;
        inline float rain_volume = 0.5f;
    }

    inline constexpr const char* File = "config.cfg";

    inline void saveskinconfig()
    {
        if (currentskinconfigindex < 0 ||
            currentskinconfigindex >= static_cast<int>(skinconfigs.size()))
            return;

        std::filesystem::path path =
            std::filesystem::path(GetSteamPath()) /
            (skinconfigs[currentskinconfigindex] + ".skinconfig");

        std::ofstream out(path);

        if (!out.is_open())
            return;

        // Skins
        out << gameplay::currentagent << '\n';
        out << gameplay::selectedknife << '\n';

        out << gameplay::SkinSelections.size() << '\n';

        for (const auto& [weaponID, skinIndex] : gameplay::SkinSelections)
        {
            out << weaponID << ' ' << skinIndex << '\n';
        }

        for (auto& ws : weaponSkinTable)
        {
            out << ws.seed << ' '
                << ws.wear << ' '
                << ws.stattrack << '\n';
        }

        out << gameplay::selectedglove << '\n';

        for (int stickerslot = 0; stickerslot < 5; stickerslot++)
        {
            out << config::gameplay::StickerSelections[stickerslot].id << '\n';
            out << config::gameplay::StickerSelections[stickerslot].x << '\n';
            out << config::gameplay::StickerSelections[stickerslot].y << '\n';
            out << config::gameplay::StickerSelections[stickerslot].scale << '\n';
            out << config::gameplay::StickerSelections[stickerslot].wear << '\n';
        }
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
        std::filesystem::path path =
            std::filesystem::path(GetSteamPath()) /
            (skinconfigs[currentskinconfigindex] + ".skinconfig");

        std::ifstream in(path);

        if (!in.is_open())
            return;

        // Skins
        in >> gameplay::currentagent;
        in >> gameplay::selectedknife;

        // Skin selections
        size_t size = 0;
        in >> size;

        gameplay::SkinSelections.clear();

        for (size_t i = 0; i < size; ++i)
        {
            int weaponID;
            int skinIndex;

            in >> weaponID >> skinIndex;

            gameplay::SkinSelections[weaponID] = skinIndex;
        }

        // Weapon skin table
        for (auto& ws : weaponSkinTable)
        {
            in >> ws.seed >> ws.wear >> ws.stattrack;
        }

        // Gloves
        in >> gameplay::selectedglove;

        for (int stickerslot = 0; stickerslot < 5; stickerslot++)
        {
            in >> config::gameplay::StickerSelections[stickerslot].id;
            in >> config::gameplay::StickerSelections[stickerslot].x;
            in >> config::gameplay::StickerSelections[stickerslot].y;
            in >> config::gameplay::StickerSelections[stickerslot].scale;
            in >> config::gameplay::StickerSelections[stickerslot].wear;
        }
    }

    inline void save()
    {
        std::ofstream out(
            std::filesystem::path(GetSteamPath()) / File);

        if (!out.is_open())
            return;

        // Gameplay
        out << gameplay::fov << '\n';
        out << graphics::enableparticles << '\n';
        out << gameplay::bunnyhop << '\n';
        out << gameplay::subtickinputfix << '\n';
        out << gameplay::disablesniperfov << '\n';
        out << gameplay::disablesnipersensitivity << '\n';

        // Viewmodel
        out << gameplay::viewmodel::disablesway << '\n';
        out << gameplay::viewmodel::down << '\n';
        out << gameplay::viewmodel::distance << '\n';
        out << gameplay::viewmodel::fov << '\n';

        out << gameplay::customawpscope << '\n';

        // Other gameplay settings
        out << gameplay::selectedbullettracer << '\n';

        // Graphics
        out << graphics::rain_enable << '\n';
        out << sound::rain_volume << '\n';

        out << graphics::fog_enable << '\n';
        out << graphics::fog_density << '\n';
        out << graphics::fog_start << '\n';
        out << graphics::fog_end << '\n';

        out << graphics::fog_color.x << '\n';
        out << graphics::fog_color.y << '\n';
        out << graphics::fog_color.z << '\n';

        out << graphics::rain_amount << '\n';

        out << graphics::skybox_color.x << '\n';
        out << graphics::skybox_color.y << '\n';
        out << graphics::skybox_color.z << '\n';

        out << graphics::rain_viewmodel_enable << '\n';

        out << graphics::m_tonemap << '\n';
        out << graphics::enablepostprocessing << '\n';
        out << graphics::enableplayershadows << '\n';
        out << graphics::enabledecals << '\n';
        out << graphics::enablewaterEffects << '\n';
        out << gameplay::SniperSensitivity_zoom1 << '\n';
        out << gameplay::SniperSensitivity_zoom2 << '\n';
        out << gameplay::awp3_1slot << '\n';
        out << graphics::enablephysics << '\n';
        out << gameplay::gloves << '\n';
        out << gameplay::skinchanger << '\n';
        out << sound::footsteps_volume << '\n';
        out << sound::ambient_volume << '\n';
        out << sound::weaponsdistant_volume << '\n';
        out << sound::weapons_volume << '\n';

        out << graphics::enableanimgraph2 << '\n';
        out << graphics::enablemapoptimization << '\n';
        out << graphics::removelocalplayerlegs << '\n';
        out << graphics::enablehair << '\n';

        // Save the currently selected skin config index
        out << currentskinconfigindex << '\n';
        out << gameplay::antihold << '\n';
        out << sound::footstep_distance << '\n';
        out << graphics::fog_player << '\n';
        out << gameplay::stickers << '\n';
        out << graphics::enableplayershadows2 << '\n';
        out << graphics::enableindirectlighting << '\n';
        out << gameplay::updateworld << '\n';

                
        for (int i = 0; i < 11; i++)
        {
            out << config::graphics::shadercount[i].currentshader << '\n';
        }

        // Shader settings
        out << shaders::retroshader.intensity << '\n';

        out << shaders::bloomshader.threshold << '\n';
        out << shaders::bloomshader.brightIntensity << '\n';

        out << shaders::crtshader.brightness << '\n';
        out << shaders::crtshader.chromaticAberration << '\n';
        out << shaders::crtshader.curvature << '\n';
        out << shaders::crtshader.scanlineStrength << '\n';
        out << shaders::crtshader.vignette << '\n';

        out << shaders::deepdreamshader.distortion << '\n';
        out << shaders::deepdreamshader.intensity << '\n';
        out << shaders::deepdreamshader.saturation << '\n';
        out << shaders::deepdreamshader.zoom << '\n';

        out << shaders::edgedetectionshader.edgeStrength << '\n';
        out << shaders::edgedetectionshader.threshold << '\n';

        out << shaders::posterizeshader.dither << '\n';
        out << shaders::posterizeshader.intensity << '\n';
        out << shaders::posterizeshader.levels << '\n';

        out << shaders ::lumasharpen.sharpness << '\n';
        out << shaders ::lumasharpen.clampStrength << '\n';
        out << gameplay::selected_weaponmodel << '\n';
        out << shaders::asciishader.cellSize << '\n';
        out << shaders::lsdshader.chromatic << '\n';
        out << shaders::lsdshader.colorShift << '\n';
        out << shaders::lsdshader.distortion << '\n';
        out << shaders::lsdshader.intensity << '\n';
        out << shaders::lsdshader.speed << '\n';

        out << gameplay::viewmodel::ironsight << '\n';
        out << graphics::weather << '\n';
        out << graphics::enablesun << '\n';
        out << graphics::enableskybox << '\n';
        out << gameplay::viewmodel::scale_bob_x << '\n';
        out << gameplay::viewmodel::scale_bob_y << '\n';
        out << gameplay::viewmodel::scale_bob_z << '\n';
        out << graphics::fog_colorful << '\n';
        out << graphics::fog_cubemap << '\n';
        
        saveskinconfig();
    }

    inline void load()
    {
        std::ifstream in(
            std::filesystem::path(GetSteamPath()) / File);

        if (!in.is_open())
            return;

        // Gameplay
        in >> gameplay::fov;
        in >> graphics::enableparticles;
        in >> gameplay::bunnyhop;
        in >> gameplay::subtickinputfix;
        in >> gameplay::disablesniperfov;
        in >> gameplay::disablesnipersensitivity;

        // Viewmodel
        in >> gameplay::viewmodel::disablesway;
        in >> gameplay::viewmodel::down;
        in >> gameplay::viewmodel::distance;
        in >> gameplay::viewmodel::fov;
        in >> gameplay::customawpscope;

        // Other gameplay settings
        in >> gameplay::selectedbullettracer;

        // Graphics
        in >> graphics::rain_enable;
        in >> sound::rain_volume;

        in >> graphics::fog_enable;
        in >> graphics::fog_density;
        in >> graphics::fog_start;
        in >> graphics::fog_end;

        in >> graphics::fog_color.x;
        in >> graphics::fog_color.y;
        in >> graphics::fog_color.z;

        in >> graphics::rain_amount;

        in >> graphics::skybox_color.x;
        in >> graphics::skybox_color.y;
        in >> graphics::skybox_color.z;


        in >> graphics::rain_viewmodel_enable;

        in >> graphics::m_tonemap;
        in >> graphics::enablepostprocessing;
        in >> graphics::enableplayershadows;
        in >> graphics::enabledecals;
        in >> graphics::enablewaterEffects;
        in >> gameplay::SniperSensitivity_zoom1;
        in >> gameplay::SniperSensitivity_zoom2;
        in >> gameplay::awp3_1slot;
        in >> graphics::enablephysics;
        in >> gameplay::gloves;
        in >> gameplay::skinchanger;
        in >> sound::footsteps_volume;
        in >> sound::ambient_volume;
        in >> sound::weaponsdistant_volume;
        in >> sound::weapons_volume;

        in >> graphics::enableanimgraph2;
        in >> graphics::enablemapoptimization;
        in >> graphics::removelocalplayerlegs;
        in >> graphics::enablehair;

        in >> currentskinconfigindex;
        in >> gameplay::antihold;
        in >> sound::footstep_distance;
        in >> graphics::fog_player;
        in >> gameplay::stickers;
        in >> graphics::enableplayershadows2;
        in >> graphics::enableindirectlighting;
        in >> gameplay::updateworld;
        for (int i = 0; i < 11; i++) // init if not
        {
            in >> config::graphics::shadercount[i].currentshader;
        }
        // Shader settings
        in >> shaders::retroshader.intensity;

        in >> shaders::bloomshader.threshold;
        in >> shaders::bloomshader.brightIntensity;

        in >> shaders::crtshader.brightness;
        in >> shaders::crtshader.chromaticAberration;
        in >> shaders::crtshader.curvature;
        in >> shaders::crtshader.scanlineStrength;
        in >> shaders::crtshader.vignette;

        in >> shaders::deepdreamshader.distortion;
        in >> shaders::deepdreamshader.intensity;
        in >> shaders::deepdreamshader.saturation;
        in >> shaders::deepdreamshader.zoom;

        in >> shaders::edgedetectionshader.edgeStrength;
        in >> shaders::edgedetectionshader.threshold;

        in >> shaders::posterizeshader.dither;
        in >> shaders::posterizeshader.intensity;
        in >> shaders::posterizeshader.levels;

        in >> shaders::lumasharpen.sharpness;
        in >> shaders::lumasharpen.clampStrength;
        in >> gameplay::selected_weaponmodel;
        in >> shaders::asciishader.cellSize; 
        in >> shaders::lsdshader.chromatic ;
        in >> shaders::lsdshader.colorShift ;
        in >> shaders::lsdshader.distortion ;
        in >> shaders::lsdshader.intensity ;
        in >> shaders::lsdshader.speed ;

        in >> gameplay::viewmodel::ironsight;
        in >> graphics::weather;
        in >> graphics::enablesun;
        in >> graphics::enableskybox;
        in >> gameplay::viewmodel::scale_bob_x;
        in >> gameplay::viewmodel::scale_bob_y;
        in >> gameplay::viewmodel::scale_bob_z;
        in >> graphics::fog_colorful;
        in >> graphics::fog_cubemap;

        refreshskinconfigs();

        // Load selected skin config
        loadskinconfig();
    }
}