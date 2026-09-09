#pragma once
#include "pch.h"

#if UNKNOWNCHEATS == 0
namespace Hacks
{
    namespace ProfileCheck
    {
        enum class Risk
        {
            Pending,
            NoData,
            Clean,
            Watch,
            Suspect,
            LikelyCheat,
        };

        struct Entry
        {
            uint64_t steamId = 0;
            std::string name;
            Risk risk = Risk::Pending;
            float score = 0.0f;
            std::string reasons;
            std::string summary;
        };

        namespace Settings
        {
            inline bool enabled = false;
            inline bool autoscan = true;
            inline bool notify = true;

            void Save(std::ofstream& out);
            void Load(std::ifstream& in);
        }

        void Update();
        void RenderTab();
        void RenderOverlay();
        void ScanLobby(bool force);
        bool HasActiveNotification();
    }
}
#endif