#pragma once
#include "imgui.h"

namespace fonts
{
    inline ImFont* Body = nullptr;
    inline ImFont* Header = nullptr;
    void Load(ImGuiIO& io);
}
