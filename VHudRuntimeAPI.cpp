// VHudRuntimeAPI_v36.cpp
// Add this file to the V-HUD project. Do NOT replace HudNew.cpp with this file.
// Exports a small runtime API so other ASI mods can move/scale V-HUD elements.

#include "VHud.h"
#include "HudNew.h"

#include <Windows.h>
#include <fstream>

namespace {
    constexpr int VH_API_VERSION = 1;

    bool IsValidHudSettingId(int id) {
        return id >= 0 && id < NUM_HUD_SETTINGS;
    }

    void ApiLogOnce(const char* text) {
        static bool logged = false;
        if (logged)
            return;

        logged = true;

        char logPath[MAX_PATH]{};
        strcpy_s(logPath, PLUGIN_PATH("VHud_debug.log"));

        std::ofstream log(logPath, std::ios::app);
        if (log.is_open()) {
            log << text << "\n";
        }
    }

    bool SetPositionById(int settingId, float x, float y) {
        if (!IsValidHudSettingId(settingId))
            return false;

        CHudNew::m_HudList[settingId].x = x;
        CHudNew::m_HudList[settingId].y = y;
        ApiLogOnce("VHudAPI: runtime HUD layout API enabled");
        return true;
    }

    bool SetScaleById(int settingId, float w, float h) {
        if (!IsValidHudSettingId(settingId))
            return false;

        CHudNew::m_HudList[settingId].w = w;
        CHudNew::m_HudList[settingId].h = h;
        ApiLogOnce("VHudAPI: runtime HUD layout API enabled");
        return true;
    }

    bool SetLayoutById(int settingId, float x, float y, float w, float h) {
        if (!IsValidHudSettingId(settingId))
            return false;

        CHudNew::m_HudList[settingId].x = x;
        CHudNew::m_HudList[settingId].y = y;
        CHudNew::m_HudList[settingId].w = w;
        CHudNew::m_HudList[settingId].h = h;
        ApiLogOnce("VHudAPI: runtime HUD layout API enabled");
        return true;
    }

    bool AddOffsetById(int settingId, float dx, float dy, float scaleMulW, float scaleMulH) {
        if (!IsValidHudSettingId(settingId))
            return false;

        CHudNew::m_HudList[settingId].x += dx;
        CHudNew::m_HudList[settingId].y += dy;
        CHudNew::m_HudList[settingId].w *= scaleMulW;
        CHudNew::m_HudList[settingId].h *= scaleMulH;
        ApiLogOnce("VHudAPI: runtime HUD layout API enabled");
        return true;
    }
}

extern "C" {

__declspec(dllexport) int __cdecl VHudAPI_GetVersion() {
    return VH_API_VERSION;
}

__declspec(dllexport) int __cdecl VHudAPI_SetHudElementPosition(int settingId, float x, float y) {
    return SetPositionById(settingId, x, y) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_SetHudElementScale(int settingId, float w, float h) {
    return SetScaleById(settingId, w, h) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_SetHudElementLayout(int settingId, float x, float y, float w, float h) {
    return SetLayoutById(settingId, x, y, w, h) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_AddHudElementOffset(int settingId, float dx, float dy, float scaleMulW, float scaleMulH) {
    return AddOffsetById(settingId, dx, dy, scaleMulW, scaleMulH) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_SetVehicleNamePosition(float x, float y) {
    return SetPositionById(HUD_VEHICLE_NAME, x, y) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_SetVehicleNameScale(float w, float h) {
    return SetScaleById(HUD_VEHICLE_NAME, w, h) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_SetVehicleNameLayout(float x, float y, float w, float h) {
    return SetLayoutById(HUD_VEHICLE_NAME, x, y, w, h) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_AddVehicleNameOffset(float dx, float dy, float scaleMulW, float scaleMulH) {
    return AddOffsetById(HUD_VEHICLE_NAME, dx, dy, scaleMulW, scaleMulH) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_SetZoneNamePosition(float x, float y) {
    return SetPositionById(HUD_ZONE_NAME, x, y) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_SetZoneNameScale(float w, float h) {
    return SetScaleById(HUD_ZONE_NAME, w, h) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_SetZoneNameLayout(float x, float y, float w, float h) {
    return SetLayoutById(HUD_ZONE_NAME, x, y, w, h) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_AddZoneNameOffset(float dx, float dy, float scaleMulW, float scaleMulH) {
    return AddOffsetById(HUD_ZONE_NAME, dx, dy, scaleMulW, scaleMulH) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_SetLevelNamePosition(float x, float y) {
    return SetPositionById(HUD_LEVEL_NAME, x, y) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_SetLevelNameScale(float w, float h) {
    return SetScaleById(HUD_LEVEL_NAME, w, h) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_SetLevelNameLayout(float x, float y, float w, float h) {
    return SetLayoutById(HUD_LEVEL_NAME, x, y, w, h) ? 1 : 0;
}

__declspec(dllexport) int __cdecl VHudAPI_AddLevelNameOffset(float dx, float dy, float scaleMulW, float scaleMulH) {
    return AddOffsetById(HUD_LEVEL_NAME, dx, dy, scaleMulW, scaleMulH) ? 1 : 0;
}

} // extern "C"
