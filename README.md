IF YOU SET UNKNOWNCHEATS 0 in pch.h put all BINARIES dlls into Counter-Strike Global Offensive\game\bin\win64 folder or else the GameOverlayRenderer64.dll won't lod

How to build:
1. (If you haven't created cfg file and renamed) Follow how to install steps first
1. Close steam
2. Press build

How to install: Rename/replace project build dir if steam folder is in different directory
1. Close steam
2. Create steam.cfg file in steam folder put inside the cfg "BootStrapperInhibitAll=Enable" (this removes steam dll checking/update validation)
3. Rename GameOverlayRenderer64.dll to GameOverlayRenderer64_original.dll (in steam folder)
And then put the modded GameOverlayRenderer64.dll to the steam folder
Run cs2, steam will give you warning "corrupt file signature" but just press ok and launch cs2 again. When cs2 menu has loaded, press alt to show menu.

How to uninstall:
1. Close steam
2. Delete modded GameOverlayRenderer64.dll in the steam folder
3. Replace GameOverlayRenderer64.dll with the modded in the steam folder

Enable show all files for clearer files in visual studio<img width="209" height="126" alt="{1C9AD93F-0C1C-494C-A61F-1DBA5F01943B}" src="https://github.com/user-attachments/assets/2967c62a-da49-4b28-ae22-b28dae4495cc" />
