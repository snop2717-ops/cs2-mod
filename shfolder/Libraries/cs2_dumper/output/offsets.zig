// Generated using https://github.com/a2x/cs2-dumper
// 2026-10-12 16:44:00.491466700 UTC

pub const cs2_dumper = struct {
    pub const offsets = struct {
        // Module: client.dll
        pub const client_dll = struct {
            pub const dwCSGOInput: usize = 0x2572460;
            pub const dwEntityList: usize = 0x2711598;
            pub const dwGameEntitySystem: usize = 0x2711598;
            pub const dwGameEntitySystem_highestEntityIndex: usize = 0x2120;
            pub const dwGameRules: usize = 0x255BE80;
            pub const dwGlobalVars: usize = 0x2228090;
            pub const dwGlowManager: usize = 0x2558BA0;
            pub const dwLocalPlayerController: usize = 0x25338A8;
            pub const dwLocalPlayerPawn: usize = 0x255C3C8;
            pub const dwPlantedC4: usize = 0x24C2248;
            pub const dwPrediction: usize = 0x255C2D0;
            pub const dwViewAngles: usize = 0x2572AE8;
            pub const dwViewMatrix: usize = 0x2561CD0;
            pub const dwViewRender: usize = 0x2562698;
            pub const dwWeaponC4: usize = 0x24C0800;
        };
        // Module: engine2.dll
        pub const engine2_dll = struct {
            pub const dwBuildNumber: usize = 0x61CFE8;
            pub const dwNetworkGameClient: usize = 0x91AFC0;
            pub const dwNetworkGameClient_clientTickCount: usize = 0x398;
            pub const dwNetworkGameClient_deltaTick: usize = 0x24C;
            pub const dwNetworkGameClient_isBackgroundMap: usize = 0x2C143F;
            pub const dwNetworkGameClient_localPlayer: usize = 0xF8;
            pub const dwNetworkGameClient_maxClients: usize = 0x240;
            pub const dwNetworkGameClient_serverTickCount: usize = 0x24C;
            pub const dwNetworkGameClient_signOnState: usize = 0x230;
            pub const dwWindowHeight: usize = 0x91F334;
            pub const dwWindowWidth: usize = 0x91F330;
        };
        // Module: inputsystem.dll
        pub const inputsystem_dll = struct {
            pub const dwInputSystem: usize = 0x46BC0;
        };
        // Module: matchmaking.dll
        pub const matchmaking_dll = struct {
            pub const dwGameTypes: usize = 0x1B0FD0;
        };
        // Module: soundsystem.dll
        pub const soundsystem_dll = struct {
            pub const dwSoundSystem: usize = 0x535350;
        };
    };
};
