.data
extern GameOverlayRenderer64 : qword

.code

FakeBOverlayNeedsPresent proc
  jmp qword ptr [GameOverlayRenderer64 + 8]
FakeBOverlayNeedsPresent endp

FakeIsOverlayEnabled proc
  jmp qword ptr [GameOverlayRenderer64 + 16]
FakeIsOverlayEnabled endp

FakeOverlayHookD3D3 proc
  jmp qword ptr [GameOverlayRenderer64 + 24]
FakeOverlayHookD3D3 endp

FakeSetNotificationInset proc
  jmp qword ptr [GameOverlayRenderer64 + 32]
FakeSetNotificationInset endp

FakeSetNotificationPosition proc
  jmp qword ptr [GameOverlayRenderer64 + 40]
FakeSetNotificationPosition endp

FakeSteamOverlayIsUsingGamepad proc
  jmp qword ptr [GameOverlayRenderer64 + 48]
FakeSteamOverlayIsUsingGamepad endp

FakeSteamOverlayIsUsingKeyboard proc
  jmp qword ptr [GameOverlayRenderer64 + 56]
FakeSteamOverlayIsUsingKeyboard endp

FakeSteamOverlayIsUsingMouse proc
  jmp qword ptr [GameOverlayRenderer64 + 64]
FakeSteamOverlayIsUsingMouse endp

FakeValveHookScreenshots proc
  jmp qword ptr [GameOverlayRenderer64 + 72]
FakeValveHookScreenshots endp

FakeValveIsScreenshotsHooked proc
  jmp qword ptr [GameOverlayRenderer64 + 80]
FakeValveIsScreenshotsHooked endp

FakeVulkanSteamOverlayDestroySwapChain proc
  jmp qword ptr [GameOverlayRenderer64 + 88]
FakeVulkanSteamOverlayDestroySwapChain endp

FakeVulkanSteamOverlayPresent proc
  jmp qword ptr [GameOverlayRenderer64 + 96]
FakeVulkanSteamOverlayPresent endp

FakeVulkanSteamOverlayProcessCapturedFrame proc
  jmp qword ptr [GameOverlayRenderer64 + 104]
FakeVulkanSteamOverlayProcessCapturedFrame endp

FakeVulkanSteamOverlayProcessSharedPlanarFrame proc
  jmp qword ptr [GameOverlayRenderer64 + 112]
FakeVulkanSteamOverlayProcessSharedPlanarFrame endp

FakeVulkanSteamOverlaySetWindowType proc
  jmp qword ptr [GameOverlayRenderer64 + 120]
FakeVulkanSteamOverlaySetWindowType endp


end
