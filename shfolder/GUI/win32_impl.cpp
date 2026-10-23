#include "pch.h"

static WNDPROC oWndProc = NULL;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
bool wasRelative = false;
LRESULT CALLBACK hkWindowProc(
    _In_ HWND hwnd,
    _In_ UINT uMsg,
    _In_ WPARAM wParam,
    _In_ LPARAM lParam)
{
    if ((uMsg == WM_KEYUP || uMsg == WM_SYSKEYUP) &&
        wParam == vkKeys[config::gui::keybind].id)
    {
        config::show = !config::show;
        if (wasRelative)
        {
            hooks::SetWindowRelativeMouseMode(hooks::lastsdk3ptr, true);
            wasRelative = false;
        }
        if (hooks::lastsdk3ptr && hooks::lastsdk3bool && config::show)
        {
            wasRelative = true;
            hooks::SetWindowRelativeMouseMode(hooks::lastsdk3ptr, false);
        }
    }

    if (config::show)
    {
        ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam);

        ImGuiIO& io = ImGui::GetIO();

        if (io.WantCaptureMouse || io.WantCaptureKeyboard)
            return 1L;
    }

    return ::CallWindowProcA(oWndProc, hwnd, uMsg, wParam, lParam);
}

void impl::win32::init(void* hwnd)
{
    oWndProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtr(
            (HWND)hwnd,
            GWLP_WNDPROC,
            reinterpret_cast<LONG_PTR>(hkWindowProc)));
}
