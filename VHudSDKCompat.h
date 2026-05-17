// VHUD_SDKCOMPAT_V93_NO_GLOBAL_M_NTYPE_MARKER
#pragma once
// V-HUD compatibility layer for the current DK22Pac/plugin-sdk headers.
// This file maps old V-HUD field names to current Plugin-SDK names without
// changing the original V-HUD frontend/menu flow.

#include <algorithm>
#include <cstdint>
#include <d3d9.h>

using std::min;
using std::max;

#ifndef SAFE_RELEASE
#define SAFE_RELEASE(x) do { if (x) { (x)->Release(); (x) = nullptr; } } while (0)
#endif

// Old V-HUD weapon enum names -> current plugin-sdk eWeaponType names.
#ifndef WEAPON_UNARMED
#define WEAPON_UNARMED        WEAPONTYPE_UNARMED
#define WEAPON_DETONATOR      WEAPONTYPE_DETONATOR
#define WEAPON_DILDO1         WEAPONTYPE_DILDO1
#define WEAPON_GRENADE        WEAPONTYPE_GRENADE
#define WEAPON_PARACHUTE      WEAPONTYPE_PARACHUTE
#define WEAPON_TEC9           WEAPONTYPE_TEC9
#define WEAPON_MICRO_UZI      WEAPONTYPE_MICRO_UZI
#define WEAPON_PISTOL         WEAPONTYPE_PISTOL
#define WEAPON_M4             WEAPONTYPE_M4
#define WEAPON_FTHROWER       WEAPONTYPE_FTHROWER
#endif

// Old controller action names used by V-HUD/GInput glue.
#ifndef CA_PED_CYCLE_WEAPON_LEFT
#define CA_PED_CYCLE_WEAPON_LEFT       PED_CYCLE_WEAPON_LEFT
#define CA_PED_CYCLE_WEAPON_RIGHT      PED_CYCLE_WEAPON_RIGHT
#define CA_VEHICLE_RADIO_STATION_UP    VEHICLE_RADIO_STATION_UP
#define CA_VEHICLE_RADIO_STATION_DOWN  VEHICLE_RADIO_STATION_DOWN
#endif

// Old CPed/CPlayerPed/CWeapon member names -> current plugin-sdk names.
#define m_nActiveWeaponSlot  m_nSelectedWepSlot
#define m_nPedState          m_ePedState
// V93: do not globally map m_nType -> m_eWeaponType.
// That macro breaks CEntity/CUserDisplay/marker structs. Use m_eWeaponType explicitly for CWeapon.
#define m_nTotalAmmo         m_nAmmoTotal

// Old CWeaponInfo first-model field -> current plugin-sdk name.
#define m_nModelId1          m_nModelId

// Current plugin-sdk keeps this typo in CCamera.
#define m_fMouseAccelHorzntl m_fMouseAccelHorzntal

// Old CRadar/tRadarTrace names -> current plugin-sdk names.
#define m_nBlipDisplayFlag   m_nBlipDisplay
#define m_vPosition          m_vecPos
#define m_nBlipSprite        m_nRadarSprite
#define m_dwColour           m_nColour
#define m_bTrackingBlip      m_bInUse
#define gRadarTextures       gRadarTxdIds

// Old CMenuManager preference names -> current DK22Pac/plugin-sdk fields.
#define invertPadX1                  m_bPrefsInvertPadX1
#define invertPadY1                  m_bPrefsInvertPadY1
#define invertPadX2                  m_bPrefsInvertPadX2
#define invertPadY2                  m_bPrefsInvertPadY2
#define swapPadAxis1                 m_bPrefsSwapPadAxis1
#define swapPadAxis2                 m_bPrefsSwapPadAxis2
#define m_nSfxVolume                 m_nPrefsSfxVolume
#define m_nRadioVolume               m_nPrefsMusicVolume
#define m_bRadioAutoSelect           m_bPrefsRadioAutoSelect
#define m_bRadioEq                   m_bPrefsRadioEq
#define m_bTracksAutoScan            m_bPrefsTracksAutoScan
#define m_nRadioStation              m_nPrefsRadioStation
#define m_nRadioMode                 m_nPrefsRadioMode
#define m_nBrightness                m_nPrefsBrightness
#define m_bShowSubtitles             m_bPrefsShowSubtitles
#define m_nLanguage                  m_nPrefsLanguage
#define m_bHudOn                     m_bPrefsShowHud
#define m_nRadarMode                 m_nPrefsRadarMode
#define m_bSavePhotos                m_bPrefsSavePhotos
#define m_bLanguageChanged           m_bLanguageLoaded
#define m_nAppliedResolution         m_nDisplayVideoMode
#define m_nResolution                m_nPrefsVideoMode
#define m_bMipMapping                m_bPrefsMipMapping
#define m_nAntiAliasingLevel         m_nPrefsAntiAliasing
#define m_nAppliedAntiAliasingLevel  m_nPrefsAntiAliasingDisp
#define m_fDrawDistance              m_fPrefsLOD
#define m_bWidescreenOn              m_bPrefsUseWideScreen
#define m_bFrameLimiterOn            m_bPrefsVsync
#define m_nSelectedMenuItem          m_nCurrentMenuEntry

// Important: do NOT map this to m_bMenuActive. That was the source of the
// stuck keyboard/black frontend state. In current Plugin-SDK the equivalent
// persistent frontend/game-loading flag is m_bGameNotLoaded.
#define m_bDontDrawFrontEnd          m_bGameNotLoaded
#define m_bLoadingData               m_bWantToLoad

inline IDirect3DDevice9* VHud_D3DDevice() {
    return reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
}

// Helper for converting CVector to RenderWare vector where old SDK exposed ToRwV3d().
inline RwV3d VHud_ToRwV3d(const CVector& v) {
    return { v.x, v.y, v.z };
}
