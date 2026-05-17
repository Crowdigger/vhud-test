#pragma once
// VHudAPI_v80_full_merged.h
// Header for external ASI/C++ mods that want to control V-HUD runtime layout,
// external radar blips, and mouse-capture suspension for ImGui menus.
// Do not link to VHud.asi. Resolve functions dynamically with GetModuleHandle/GetProcAddress.

#include <Windows.h>

namespace VHudAPI {
    enum HudElementId {
        HUD_RADAR = 0,
        HUD_RADAR_RECT,
        HUD_RADAR_MASK,
        HUD_RADAR_DAMAGE,
        HUD_RADAR_FOREGROUND,
        HUD_RADAR_BACKGROUND,
        HUD_RADAR_BACKGROUND_P2,
        HUD_RADAR_BLIPS_SIZE,
        HUD_RADAR_BLIPS_LEVEL_SIZE,
        HUD_RADAR_BLIPS_COP_SIZE,
        HUD_RADAR_BLIPS_COP_HELI_SIZE,
        HUD_RADAR_BLIPS_BORDER_SIZE,
        HUD_HEALTH_BAR,
        HUD_ARMOUR_BAR,
        HUD_ARMOUR_BAR_B,
        HUD_BREATH_BAR,
        HUD_NITRO_BAR,
        HUD_NITRO_TEXT,
        HUD_HEALTH_BAR_P2,
        HUD_ARMOUR_BAR_P2,
        HUD_ARMOUR_BAR_B_P2,
        HUD_BREATH_BAR_P2,
        HUD_RADAR_GPS_LINE,
        HUD_RADAR_GPS_RECT,
        HUD_RADAR_GPS_DIST_TEXT,
        HUD_RADAR_GPS_DIST_ARROW,
        HUD_SUBTITLES,
        HUD_WANTED_STARS,
        HUD_CASH,
        HUD_AMMO,
        HUD_WEAPON_WHEEL,
        HUD_WEAPON_WHEEL_MOUSE_LINE,
        HUD_WEAPON_STATS_BOX,
        HUD_WEAPON_STATS_BAR,
        HUD_VEHICLE_NAME,
        HUD_ZONE_NAME,
        HUD_LEVEL_NAME
    };

    using GetVersion_t = int(__cdecl*)();

    // Runtime layout API - preserved from the old v36 header.
    using SetHudElementPosition_t = int(__cdecl*)(int settingId, float x, float y);
    using SetHudElementScale_t = int(__cdecl*)(int settingId, float w, float h);
    using SetHudElementLayout_t = int(__cdecl*)(int settingId, float x, float y, float w, float h);
    using AddHudElementOffset_t = int(__cdecl*)(int settingId, float dx, float dy, float scaleMulW, float scaleMulH);

    // External V-HUD blip API. These blips are drawn only when [Features] Blips=1.
    using AddBlip_t = int(__cdecl*)(float x, float y, float z, int spriteId, float width, float height, int red, int green, int blue, int alpha, int showOnMinimap, int showOnPauseMap, int limitToRadar);
    using AddRwTextureBlip_t = int(__cdecl*)(int rwTexturePtr, float x, float y, float z, float width, float height, int red, int green, int blue, int alpha, int showOnMinimap, int showOnPauseMap, int limitToRadar);
    using UpdateBlipPosition_t = int(__cdecl*)(int handle, float x, float y, float z);
    using SetBlipSprite_t = int(__cdecl*)(int handle, int spriteId);
    using SetBlipRwTexture_t = int(__cdecl*)(int handle, int rwTexturePtr);
    using SetBlipColor_t = int(__cdecl*)(int handle, int red, int green, int blue, int alpha);
    using SetBlipVisible_t = int(__cdecl*)(int handle, int showOnMinimap, int showOnPauseMap);
    using RemoveBlip_t = int(__cdecl*)(int handle);
    using ClearExternalBlips_t = void(__cdecl*)();

    // Mouse lock / ImGui API.
    using SetMouseCaptureSuspended_t = void(__cdecl*)(int suspended);
    using GetMouseCaptureSuspended_t = int(__cdecl*)();

    inline HMODULE GetModule() {
        static const char* names[] = {
            "VHud.asi",
            "VHUD.asi",
            "v-hud.asi",
            "VHud.dll"
        };

        for (const char* name : names) {
            if (HMODULE module = GetModuleHandleA(name))
                return module;
        }
        return nullptr;
    }

    template <typename T>
    inline T Resolve(const char* name) {
        HMODULE module = GetModule();
        return module ? reinterpret_cast<T>(GetProcAddress(module, name)) : nullptr;
    }

    inline int GetAPIVersion() {
        auto fn = Resolve<GetVersion_t>("VHudAPI_GetVersion");
        return fn ? fn() : 0;
    }

    // Generic layout controls.
    inline bool SetHudElementPosition(int id, float x, float y) {
        auto fn = Resolve<SetHudElementPosition_t>("VHudAPI_SetHudElementPosition");
        return fn && fn(id, x, y) != 0;
    }

    inline bool SetHudElementScale(int id, float w, float h) {
        auto fn = Resolve<SetHudElementScale_t>("VHudAPI_SetHudElementScale");
        return fn && fn(id, w, h) != 0;
    }

    inline bool SetHudElementLayout(int id, float x, float y, float w, float h) {
        auto fn = Resolve<SetHudElementLayout_t>("VHudAPI_SetHudElementLayout");
        return fn && fn(id, x, y, w, h) != 0;
    }

    inline bool AddHudElementOffset(int id, float dx, float dy, float scaleMulW = 1.0f, float scaleMulH = 1.0f) {
        auto fn = Resolve<AddHudElementOffset_t>("VHudAPI_AddHudElementOffset");
        return fn && fn(id, dx, dy, scaleMulW, scaleMulH) != 0;
    }

    // Convenience wrappers preserved from the old API.
    inline bool SetVehicleNamePosition(float x, float y) { return SetHudElementPosition(HUD_VEHICLE_NAME, x, y); }
    inline bool SetVehicleNameScale(float w, float h) { return SetHudElementScale(HUD_VEHICLE_NAME, w, h); }
    inline bool SetVehicleNameLayout(float x, float y, float w, float h) { return SetHudElementLayout(HUD_VEHICLE_NAME, x, y, w, h); }
    inline bool AddVehicleNameOffset(float dx, float dy, float scaleMulW = 1.0f, float scaleMulH = 1.0f) { return AddHudElementOffset(HUD_VEHICLE_NAME, dx, dy, scaleMulW, scaleMulH); }

    inline bool SetZoneNamePosition(float x, float y) { return SetHudElementPosition(HUD_ZONE_NAME, x, y); }
    inline bool SetZoneNameScale(float w, float h) { return SetHudElementScale(HUD_ZONE_NAME, w, h); }
    inline bool SetZoneNameLayout(float x, float y, float w, float h) { return SetHudElementLayout(HUD_ZONE_NAME, x, y, w, h); }
    inline bool AddZoneNameOffset(float dx, float dy, float scaleMulW = 1.0f, float scaleMulH = 1.0f) { return AddHudElementOffset(HUD_ZONE_NAME, dx, dy, scaleMulW, scaleMulH); }

    inline bool SetLevelNamePosition(float x, float y) { return SetHudElementPosition(HUD_LEVEL_NAME, x, y); }
    inline bool SetLevelNameScale(float w, float h) { return SetHudElementScale(HUD_LEVEL_NAME, w, h); }
    inline bool SetLevelNameLayout(float x, float y, float w, float h) { return SetHudElementLayout(HUD_LEVEL_NAME, x, y, w, h); }
    inline bool AddLevelNameOffset(float dx, float dy, float scaleMulW = 1.0f, float scaleMulH = 1.0f) { return AddHudElementOffset(HUD_LEVEL_NAME, dx, dy, scaleMulW, scaleMulH); }

    // External blip controls.
    inline int AddBlip(float x, float y, float z, int spriteId, float width = 24.0f, float height = 24.0f, int red = 255, int green = 255, int blue = 255, int alpha = 255, bool showOnMinimap = true, bool showOnPauseMap = true, bool limitToRadar = false) {
        auto fn = Resolve<AddBlip_t>("VHudAPI_AddBlip");
        return fn ? fn(x, y, z, spriteId, width, height, red, green, blue, alpha, showOnMinimap ? 1 : 0, showOnPauseMap ? 1 : 0, limitToRadar ? 1 : 0) : 0;
    }

    inline int AddRwTextureBlip(int rwTexturePtr, float x, float y, float z, float width = 24.0f, float height = 24.0f, int red = 255, int green = 255, int blue = 255, int alpha = 255, bool showOnMinimap = true, bool showOnPauseMap = true, bool limitToRadar = false) {
        auto fn = Resolve<AddRwTextureBlip_t>("VHudAPI_AddRwTextureBlip");
        return fn ? fn(rwTexturePtr, x, y, z, width, height, red, green, blue, alpha, showOnMinimap ? 1 : 0, showOnPauseMap ? 1 : 0, limitToRadar ? 1 : 0) : 0;
    }

    inline bool UpdateBlipPosition(int handle, float x, float y, float z) {
        auto fn = Resolve<UpdateBlipPosition_t>("VHudAPI_UpdateBlipPosition");
        return fn && fn(handle, x, y, z) != 0;
    }

    inline bool SetBlipSprite(int handle, int spriteId) {
        auto fn = Resolve<SetBlipSprite_t>("VHudAPI_SetBlipSprite");
        return fn && fn(handle, spriteId) != 0;
    }

    inline bool SetBlipRwTexture(int handle, int rwTexturePtr) {
        auto fn = Resolve<SetBlipRwTexture_t>("VHudAPI_SetBlipRwTexture");
        return fn && fn(handle, rwTexturePtr) != 0;
    }

    inline bool SetBlipColor(int handle, int red, int green, int blue, int alpha = 255) {
        auto fn = Resolve<SetBlipColor_t>("VHudAPI_SetBlipColor");
        return fn && fn(handle, red, green, blue, alpha) != 0;
    }

    inline bool SetBlipVisible(int handle, bool showOnMinimap, bool showOnPauseMap) {
        auto fn = Resolve<SetBlipVisible_t>("VHudAPI_SetBlipVisible");
        return fn && fn(handle, showOnMinimap ? 1 : 0, showOnPauseMap ? 1 : 0) != 0;
    }

    inline bool RemoveBlip(int handle) {
        auto fn = Resolve<RemoveBlip_t>("VHudAPI_RemoveBlip");
        return fn && fn(handle) != 0;
    }

    inline void ClearExternalBlips() {
        auto fn = Resolve<ClearExternalBlips_t>("VHudAPI_ClearExternalBlips");
        if (fn)
            fn();
    }

    // For ImGui/external menus. Call SetMouseCaptureSuspended(true) while your UI is open.
    inline void SetMouseCaptureSuspended(bool suspended) {
        auto fn = Resolve<SetMouseCaptureSuspended_t>("VHudAPI_SetMouseCaptureSuspended");
        if (fn)
            fn(suspended ? 1 : 0);
    }

    inline bool GetMouseCaptureSuspended() {
        auto fn = Resolve<GetMouseCaptureSuspended_t>("VHudAPI_GetMouseCaptureSuspended");
        return fn ? fn() != 0 : false;
    }
}
