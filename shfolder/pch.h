// pch.h: This is a precompiled header file.
// Files listed below are compiled only once, improving build performance for future builds.
// This also affects IntelliSense performance, including code completion and many code browsing features.
// However, files listed here are ALL re-compiled if any one of them is updated between builds.
// Do not add files here that you will be updating frequently as this negates the performance advantage.

#ifndef PCH_H
#define PCH_H
// add headers that you want to pre-compile here
#define UNKNOWNCHEATS 1

#include "GUI/d3d11_impl.h"
#include <d3d11.h>
#include <assert.h>
#include <print>
#include <algorithm>
#include "GUI/win32_impl.h"

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "imgui_stdlib.h"
#include "kiero.h"

#include "GUI/Fonts.h"
#include "GUI/IconsPhosphor.h"


#include <utility>
#include <vector>
#include <string>
#include <nlohmann/json.hpp>
#include <Psapi.h>
#include <winhttp.h>
#include <condition_variable>
#include <deque>
#include <map>
#include <mutex>
#include <regex>
#include "cs2-sdk/Include.h"
#include <dxgi.h>
#include <avrt.h>
#include <wrl/client.h>

#pragma comment(lib, "avrt.lib")
#pragma comment(lib, "dxgi.lib")
using namespace cs2_sdk;
#include "safetyhook/safetyhook.hpp"
#include <limits>
#include <unordered_map>
#include <d3dcompiler.h>
#include <fstream>

#include "skins.h"
#include "stickers.h"
#include "particles.h"
#include "profile_checker.h"
#include <chrono>
#include "ffx_embed.h"
#include "shader_strings.h"
#include "shader.h"
#include "config.h"
#include "signatures.h"
#include <thread>
#include <Shlobj_core.h>
#include <d3d11.h>
#include <DirectXMath.h>
#include <imgui_internal.h>
#include <wrl/client.h>

#if UNKNOWNCHEATS == 0
#include <livekit/livekit.h>
#include <decart/decart.h>
#include <decart/realtime/realtime.h>
#endif

#include "runtime_offsets.h"
#include "utilities.h"
#include "convars.h"
#include "csgo_sounds.h"

#include "hooks.h"
#include "custom_shader.h"
#include "sounds.h"

#include "string_hashes.h"
#include "world.h"
#include "keys.h"
#include "decartd3d11.h"

#include "entities.h"

#endif // PCH_H
