#include "VHud.h"
#include "CFont.h"
#include "CCutsceneMgr.h"
#include "CMenuManager.h"
#include "CReplay.h"
#include "CCamera.h"
#include "CTheScripts.h"
#include "CGameLogic.h"
#include "CText.h"
#include "CRadar.h"
#include "CTimer.h"
#include "CMenuSystem.h"
#include "CEntryExitManager.h"
#include "CWorld.h"
#include "eVehicleClass.h"
#include "CDarkel.h"
#include "CMessages.h"
#include "CUserDisplay.h"
#include "CModelInfo.h"
#include "CGarages.h"
#include "CStats.h"
#include "CKeyGen.h"
#include "CTheZones.h"
#include "CPickups.h"
#include "CWeapon.h"
#include "CAERadioTrackManager.h"
#include "CSprite.h"
#include "CWeaponEffects.h"
#include "extensions/ScriptCommands.h"

#include "3dMarkersNew.h"
#include "Audio.h"
#include "CellPhone.h"
#include "PedNew.h"
#include "TextNew.h"
#include "FontNew.h"
#include "PadNew.h"
#include "HudColoursNew.h"
#include "HudNew.h"
#include "WeaponSelector.h"
#include "RadioHud.h"
#include "OverlayLayer.h"
#include "RadarNew.h"
#include "Utility.h"
#include "GPS.h"
#include "MenuNew.h"
#include "MenuPanels.h"
#include "TextureMgr.h"
#include "resource.h"

#include <d3d9types.h>
#include <d3d9caps.h>
#include <Windows.h>
#include <fstream>
#include <string>
#include <algorithm>
#include <cctype>
#include <thread>
#include <atomic>
#include <chrono>
#include <cmath>

// VHUD_HUDNEW_V78_FINAL_NO_ENTITY_WEAPON_TYPE_MARKER
// VHUD_HUDNEW_V90_RED_DOT_MATCHES_SEPARATE_MOD_FILE_MARKER
// VHUD_HUDNEW_V91_COMPLEX_SHOT_EXPANSION_FIX_MARKER
// VHUD_HUDNEW_V95_JOSE_COMPILE_FIX_FILE_MARKER
// VHUD_HUDNEW_V98_CRASH_WINDOW_MOUSE_RELEASE_FILE_MARKER
// VHUD_HUDNEW_V100_LEGACY_DINPUT_MOUSE_LOCK_FILE_MARKER
using namespace plugin;

namespace {
    bool VHudStringReplaceAll_v95(std::string& text, const std::string& from, const std::string& to) {
        if (from.empty())
            return false;

        bool replaced = false;
        size_t pos = 0;
        while ((pos = text.find(from, pos)) != std::string::npos) {
            text.replace(pos, from.length(), to);
            pos += to.length();
            replaced = true;
        }
        return replaced;
    }
}

// VHUD_HUDNEW_V82_SIMPLE_DOT_ONLY_AND_SNIPPING_TOOL_FIX_MARKER
static constexpr int VHUD_HUDNEW_V77_CURRENT_PLUGINSDK_ENTITY_FIX_MARKER = 77;

CHudNew HudNew;

CHudSetting CHudNew::m_HudList[256];

bool CHudNew::bInitialised = false;
bool CHudNew::bShowMoney;
bool CHudNew::bShowMoneyDifference;
int CHudNew::nMoneyFadeAlpha;
int CHudNew::nMoneyDifferenceFadeAlpha;
unsigned int CHudNew::nTimeToShowMoney;
unsigned int CHudNew::nTimeToShowMoneyDifference;

bool CHudNew::bShowAmmo;
int CHudNew::nAmmoFadeAlpha;
int CHudNew::nTimeToShowAmmoDifference;

int CHudNew::m_nPreviousMoney;
int CHudNew::m_nDiffMoney;
int CHudNew::nTargettedEntityDeathTime;
float CHudNew::m_bBNWShaderAlphaScale;

bool CHudNew::m_bShowMissionText;
std::string CHudNew::m_LastMissionName;
bool CHudNew::m_bShowWastedBusted;
bool CHudNew::m_bShowSuccessFailed;
int CHudNew::m_nBigMessageTime;
int CHudNew::m_nBigMessageTime2;
float CHudNew::m_fBigMessageOffset;
CRGBA CHudNew::m_BigMessageColor;
std::string CHudNew::m_MissionCreditHeaderText;
std::string CHudNew::m_FailedMissionReason;
std::string CHudNew::m_sLastReadBigMessage;
bool CHudNew::m_bShowFailedReason;
bool CHudNew::m_bDisplayedMissState;
bool CHudNew::m_bFailedMission;
int CHudNew::m_nFailThudSoundTime;
unsigned int CHudNew::m_nMiddleTopMessageTime;
char CHudNew::m_MiddleTopMessage[16][128];
char CHudNew::m_MiddleTopSubMessage[128];

int CHudNew::m_nCurrentMiddleTopMessage;
bool CHudNew::m_bShowMiddleTopMessage;
int CHudNew::m_nMiddleTopMessageIdToSet;

char CHudNew::m_CurrentLevelName[128];
int CHudNew::m_nLevelNameState;

CSprite2d* CHudNew::WantedSprites[NUM_WANTED_SPRITES];
CSprite2d* CHudNew::CrosshairsSprites[NUM_CROSSHAIRS_SPRITES];
CSprite2d* CHudNew::StatsSprites[NUM_PLRSTATS_SPRITES];
CSprite2d* CHudNew::PlayerPortrait[4][2];
int CHudNew::previousModelIndex[4];
decltype(CHudNew::MissionTimersString) CHudNew::MissionTimersString;
int CHudNew::nTimersCount;

void* simple_mask_fxc;

static LateStaticInit InstallHooks([]() {
    patch::RedirectJump(0x58FAE0, CHudNew::Draw);
    patch::RedirectJump(0x58D490, CHudNew::DrawAfterFade);

    // VHUD_HUDNEW_V83_CROSSHAIR_ONLY_PATCH_MARKER
    // Same principle used by the separate VHudCrosshairOnly mod:
    // stop vanilla CHud::DrawCrossHairs from rendering its own weapon-effect reticle
    // behind V-HUD's Simple/Complex reticles. Without this, SMG/MP5 can show the
    // original expanding/retracted reticle together with the V-HUD dot/complex one.
    patch::Set<unsigned char>(0x58E020, 0xC3, true); // CHud::DrawCrossHairs return
    patch::PutRetn(0x60BA80); // CPlayerPed::DrawTriangleForMouseRecruitPed

    // No sniper/rocket borders.
    patch::Nop(0x53E4ED, 5);
    patch::Nop(0x53E49E, 5);
    patch::Nop(0x53E448, 5);
    patch::Nop(0x53E3F9, 5);
    patch::Nop(0x53E398, 5);

    patch::Nop(0x53E522, 5); // CGarages::PrintMessages

    CdeclEvent<AddressList<0x705310, H_CALL>, PRIORITY_AFTER, ArgPickNone, void()> onTakingScreenShot;
    onTakingScreenShot += [] {
        CHudNew::TakePhotograph();
        };
    patch::RedirectJump(0x705331, (void*)0x7053AF);

    patch::Nop(0x7434F2, 5);
    patch::Nop(0x7433A3, 5);

    // CMessages::InsertPlayerControlKeysInString

    patch::Nop(0x479EB7, 5);
    patch::Nop(0x588C55, 5);
    patch::Nop(0x588EB3, 5);
    patch::Nop(0x69E3AB, 5);
    patch::Nop(0x69E52B, 5);
    patch::Nop(0x69E63B, 5);
    patch::Nop(0x69E72B, 5);
    patch::Nop(0x69E836, 5);
    patch::Nop(0x69E986, 5);
    patch::Nop(0x69F018, 5);
    patch::Nop(0x69F092, 5);
    patch::Nop(0x69F0D3, 5);
    patch::Nop(0x69F203, 5);
    patch::Nop(0x69F2D3, 5);
    patch::Nop(0x69F394, 5);
    });

void CHudNew::Init() {
    if (bInitialised)
        return;

    WantedSprites[WANTED_STAR_1] = new CSprite2d();
    WantedSprites[WANTED_STAR_1]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\wanted"), "star1");
    WantedSprites[WANTED_STAR_2] = new CSprite2d();
    WantedSprites[WANTED_STAR_2]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\wanted"), "star2");

    CrosshairsSprites[CROSSHAIR_DOT] = new CSprite2d();
    CrosshairsSprites[CROSSHAIR_DOT]->m_pTexture = CTextureMgr::LoadDDSTextureCB(PLUGIN_PATH("VHud\\crosshair"), "dot");
    CrosshairsSprites[CROSSHAIR_CROSS] = new CSprite2d();
    CrosshairsSprites[CROSSHAIR_CROSS]->m_pTexture = CTextureMgr::LoadDDSTextureCB(PLUGIN_PATH("VHud\\crosshair"), "cross");
    CrosshairsSprites[CROSSHAIR_ROCKET] = new CSprite2d();
    CrosshairsSprites[CROSSHAIR_ROCKET]->m_pTexture = CTextureMgr::LoadDDSTextureCB(PLUGIN_PATH("VHud\\crosshair"), "rocket");
    CrosshairsSprites[CROSSHAIR_SNIPER] = new CSprite2d();
    CrosshairsSprites[CROSSHAIR_SNIPER]->m_pTexture = CTextureMgr::LoadDDSTextureCB(PLUGIN_PATH("VHud\\crosshair"), "sniper");
    CrosshairsSprites[CROSSHAIR_SNIPERTARGET] = new CSprite2d();
    CrosshairsSprites[CROSSHAIR_SNIPERTARGET]->m_pTexture = CTextureMgr::LoadDDSTextureCB(PLUGIN_PATH("VHud\\crosshair"), "snipertarget");
    CrosshairsSprites[CROSSHAIR_ASSAULT] = new CSprite2d();
    CrosshairsSprites[CROSSHAIR_ASSAULT]->m_pTexture = CTextureMgr::LoadDDSTextureCB(PLUGIN_PATH("VHud\\crosshair\\crosshairs"), "assault");

    CrosshairsSprites[CROSSHAIR_PISTOL] = new CSprite2d();
    CrosshairsSprites[CROSSHAIR_PISTOL]->m_pTexture = CTextureMgr::LoadDDSTextureCB(PLUGIN_PATH("VHud\\crosshair\\crosshairs"), "pistol");
    CrosshairsSprites[CROSSHAIR_SHOTGUN] = new CSprite2d();
    CrosshairsSprites[CROSSHAIR_SHOTGUN]->m_pTexture = CTextureMgr::LoadDDSTextureCB(PLUGIN_PATH("VHud\\crosshair\\crosshairs"), "shotgun");
    CrosshairsSprites[CROSSHAIR_SMG] = new CSprite2d();
    CrosshairsSprites[CROSSHAIR_SMG]->m_pTexture = CTextureMgr::LoadDDSTextureCB(PLUGIN_PATH("VHud\\crosshair\\crosshairs"), "smg");

    StatsSprites[PLRSTAT_PLAYER1_ACTIVE] = new CSprite2d();
    StatsSprites[PLRSTAT_PLAYER1_ACTIVE]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\stats\\wheel_part"), "player1_active");
    StatsSprites[PLRSTAT_PLAYER2_ACTIVE] = new CSprite2d();
    StatsSprites[PLRSTAT_PLAYER2_ACTIVE]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\stats\\wheel_part"), "player2_active");
    StatsSprites[PLRSTAT_PLAYER3_ACTIVE] = new CSprite2d();
    StatsSprites[PLRSTAT_PLAYER3_ACTIVE]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\stats\\wheel_part"), "player3_active");
    StatsSprites[PLRSTAT_PLAYER4_ACTIVE] = new CSprite2d();
    StatsSprites[PLRSTAT_PLAYER4_ACTIVE]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\stats\\wheel_part"), "player4_active");

    StatsSprites[PLRSTAT_PROGRESS_BAR] = new CSprite2d();
    StatsSprites[PLRSTAT_PROGRESS_BAR]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\stats"), "progress_bar");

    StatsSprites[PLRSTAT_WHEEL] = new CSprite2d();
    StatsSprites[PLRSTAT_WHEEL]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\stats"), "wheel");

    PlayerPortrait[0][0] = new CSprite2d();
    PlayerPortrait[0][1] = new CSprite2d();

    PlayerPortrait[1][0] = new CSprite2d();
    PlayerPortrait[1][1] = new CSprite2d();

    PlayerPortrait[2][0] = new CSprite2d();
    PlayerPortrait[2][1] = new CSprite2d();

    PlayerPortrait[3][0] = new CSprite2d();
    PlayerPortrait[3][1] = new CSprite2d();

    simple_mask_fxc = CreatePixelShaderFromResource(IDR_SIMPLE_MASK);

    ReadSettingsFromFile();
    ReInit();
    bInitialised = true;
}

void CHudNew::ReInit() {
    bShowMoney = false;
    bShowMoneyDifference = false;
    nMoneyFadeAlpha = 0;
    nMoneyDifferenceFadeAlpha = 0;
    nTimeToShowMoneyDifference = 0;

    bShowAmmo = false;
    nAmmoFadeAlpha = 0;
    nTimeToShowAmmoDifference = 0;

    if (CWorld::Players[CWorld::PlayerInFocus].m_pPed)
        m_nPreviousMoney = CWorld::Players[CWorld::PlayerInFocus].m_nMoney;
    else
        m_nPreviousMoney = 0;

    m_nDiffMoney = 0;
    nTargettedEntityDeathTime = 0;

    m_bShowWastedBusted = false;
    m_bShowSuccessFailed = false;
    m_nBigMessageTime = -1;
    m_nBigMessageTime2 = -1;
    m_nFailThudSoundTime = -1;
    m_fBigMessageOffset = 0.0f;
    m_BigMessageColor = { 255, 255, 255, 255 };
    m_bBNWShaderAlphaScale = 0.0f;
    m_MissionCreditHeaderText.clear();
    m_FailedMissionReason.clear();
    m_sLastReadBigMessage.clear();
    m_bShowFailedReason = false;
    m_bDisplayedMissState = false;
    m_bFailedMission = false;

    m_nMiddleTopMessageTime = 0;

    for (int i = 0; i < 16; i++) {
        m_MiddleTopMessage[i][0] = '\0';
    }
    m_MiddleTopSubMessage[0] = '\0';

    m_nCurrentMiddleTopMessage = 0;
    m_bShowMiddleTopMessage = false;
    m_nMiddleTopMessageIdToSet = 0;

    m_bShowMissionText = false;

    for (int i = 0; i < 4; i++) {
        previousModelIndex[i] = MODEL_NULL;
    }

    bDrawingVitalStats = false;

    nTimersCount = 0;

    CRadioHud::Clear();
    CRadarNew::Clear();
}

namespace {
    void VHudReleaseMouseClip_v63();
    void VHudStopMouseCaptureThread_v68();
}

void CHudNew::Shutdown() {
    VHudStopMouseCaptureThread_v68();

    if (!bInitialised)
        return;

    for (int i = 0; i < NUM_WANTED_SPRITES; i++) {
        if (WantedSprites[i]) {
            WantedSprites[i]->Delete();
            delete WantedSprites[i];
        }
    }

    for (int i = 0; i < NUM_CROSSHAIRS_SPRITES; i++) {
        if (CrosshairsSprites[i]) {
            CrosshairsSprites[i]->Delete();
            delete CrosshairsSprites[i];
        }
    }

    for (int i = 0; i < NUM_PLRSTATS_SPRITES; i++) {
        if (StatsSprites[i]) {
            StatsSprites[i]->Delete();
            delete StatsSprites[i];
        }
    }

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 2; j++) {
            if (PlayerPortrait[i][j]) {
                PlayerPortrait[i][j]->Delete();
                delete PlayerPortrait[i][j];
            }
        }
    }
    bInitialised = false;
}

void CHudNew::ReadSettingsFromFile() {
    std::ifstream file(PLUGIN_PATH("VHud\\data\\hud.dat"));

    if (file.is_open()) {
        int id = 0;
        for (std::string line; getline(file, line);) {
            char name[64];
            char link[64];
            float x, y, w, h;
            int a;

            if (!line[0] || line[0] == '\t' || line[0] == ' ' || line[0] == '#' || line[0] == '[')
                continue;

            m_HudList[id] = CHudSetting();

            if (line[0] == ';') {
                id++;
                continue;
            }

            sscanf(line.c_str(), "%s %f %f %f %f %s %d", &name, &x, &y, &w, &h, &link, &a);

            CRGBA col = HudColourNew.GetRGB(link, static_cast<unsigned char>(a));

            strcpy(m_HudList[id].name, name);
            m_HudList[id].x = x;
            m_HudList[id].y = y;
            m_HudList[id].w = w;
            m_HudList[id].h = h;
            m_HudList[id].col = col;
            printf("%s at id: %d \n", name, id);
            id++;
        }
        file.close();
    }
}

CHudSetting CHudNew::GetSetting(int setting) {
    return m_HudList[setting];
}

CHudSetting CHudNew::GetSetting(char* name) {
    CHudSetting result = CHudSetting();

    for (int i = 0; i < 256; i++) {
        if (name[4] == m_HudList[i].name[4] && faststrcmp(name, m_HudList[i].name, 5) == 0)
            result = GetSetting(i);
    }

    return result;
}


namespace {
    struct VHudExternalFeatureFlags {
        bool loaded = false;
        bool radar = true;
        bool crosshair = true;
        bool cellPhone = true;
        bool weaponBar = true;
        bool mouseCenterLock = true;
    };

    VHudExternalFeatureFlags gVHudExternalFeatures;

    std::string VHudFeatureTrim(const std::string& in) {
        const size_t first = in.find_first_not_of(" \t\r\n");
        if (first == std::string::npos)
            return std::string();

        const size_t last = in.find_last_not_of(" \t\r\n");
        return in.substr(first, last - first + 1);
    }

    std::string VHudFeatureLower(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
            });
        return value;
    }

    bool VHudFeatureValueIsFalse(const std::string& value) {
        const std::string v = VHudFeatureLower(VHudFeatureTrim(value));
        return v == "0" || v == "false" || v == "off" || v == "no" || v == "disabled";
    }

    bool VHudFeatureValueIsTrue(const std::string& value) {
        const std::string v = VHudFeatureLower(VHudFeatureTrim(value));
        return v == "1" || v == "true" || v == "on" || v == "yes" || v == "enabled";
    }

    void VHudFeatureLogOnce(const char* text) {
        static std::string last;
        if (last == text)
            return;

        last = text;
        char logPath[MAX_PATH]{};
        strcpy_s(logPath, PLUGIN_PATH("VHud_debug.log"));
        std::ofstream log(logPath, std::ios::app);
        if (log.is_open())
            log << text << "\n";
    }

    void VHudFeatureApplyKeyValue(const std::string& keyRaw, const std::string& valueRaw) {
        const std::string key = VHudFeatureLower(VHudFeatureTrim(keyRaw));
        const std::string value = VHudFeatureTrim(valueRaw);

        bool parsed = true;
        bool enabled = true;
        if (VHudFeatureValueIsFalse(value))
            enabled = false;
        else if (VHudFeatureValueIsTrue(value))
            enabled = true;
        else
            parsed = false;

        if (!parsed)
            return;

        if (key == "radar")
            gVHudExternalFeatures.radar = enabled;
        else if (key == "crosshair")
            gVHudExternalFeatures.crosshair = enabled;
        else if (key == "cellphone" || key == "cell_phone" || key == "phone")
            gVHudExternalFeatures.cellPhone = enabled;
        else if (key == "weaponbar" || key == "weapon_bar" || key == "playerinfo" || key == "weaponhud")
            gVHudExternalFeatures.weaponBar = enabled;
        else if (key == "mousecenterlock" || key == "mouse_center_lock" || key == "mousehardlock" || key == "mouse_hard_lock" || key == "centermouse" || key == "center_mouse")
            gVHudExternalFeatures.mouseCenterLock = enabled;
    }

    bool VHudFeatureReadIni(const char* path) {
        std::ifstream file(path);
        if (!file.is_open())
            return false;

        bool inFeatures = false;
        std::string line;
        while (std::getline(file, line)) {
            const size_t commentSemi = line.find(';');
            const size_t commentHash = line.find('#');
            size_t comment = std::string::npos;
            if (commentSemi != std::string::npos)
                comment = commentSemi;
            if (commentHash != std::string::npos)
                comment = (comment == std::string::npos) ? commentHash : std::min(comment, commentHash);
            if (comment != std::string::npos)
                line.erase(comment);

            line = VHudFeatureTrim(line);
            if (line.empty())
                continue;

            if (line.front() == '[' && line.back() == ']') {
                std::string section = line.substr(1, line.size() - 2);
                section = VHudFeatureLower(VHudFeatureTrim(section));
                inFeatures = section == "features";
                continue;
            }

            if (!inFeatures)
                continue;

            const size_t eq = line.find('=');
            if (eq == std::string::npos)
                continue;

            VHudFeatureApplyKeyValue(line.substr(0, eq), line.substr(eq + 1));
        }

        return true;
    }

    void VHudLoadExternalFeatureFlags() {
        if (gVHudExternalFeatures.loaded)
            return;

        gVHudExternalFeatures.loaded = true;
        char pathMain[MAX_PATH]{};
        char pathNested[MAX_PATH]{};
        strcpy_s(pathMain, PLUGIN_PATH("VHud.ini"));
        strcpy_s(pathNested, PLUGIN_PATH("VHud\\VHud.ini"));

        bool loaded = VHudFeatureReadIni(pathMain);
        if (!loaded)
            loaded = VHudFeatureReadIni(pathNested);

        char line[256]{};
        sprintf_s(line, "External INI features: loaded=%d Radar=%d Crosshair=%d CellPhone=%d WeaponBar=%d MouseCenterLock=%d",
            loaded ? 1 : 0,
            gVHudExternalFeatures.radar ? 1 : 0,
            gVHudExternalFeatures.crosshair ? 1 : 0,
            gVHudExternalFeatures.cellPhone ? 1 : 0,
            gVHudExternalFeatures.weaponBar ? 1 : 0,
            gVHudExternalFeatures.mouseCenterLock ? 1 : 0);
        VHudFeatureLogOnce(line);
    }

    bool VHudFeatureRadarEnabled() { VHudLoadExternalFeatureFlags(); return gVHudExternalFeatures.radar; }
    bool VHudFeatureCrosshairEnabled() { VHudLoadExternalFeatureFlags(); return gVHudExternalFeatures.crosshair; }
    bool VHudFeatureCellPhoneEnabled() { VHudLoadExternalFeatureFlags(); return gVHudExternalFeatures.cellPhone; }
    bool VHudFeatureWeaponBarEnabled() { VHudLoadExternalFeatureFlags(); return gVHudExternalFeatures.weaponBar; }
    bool VHudFeatureMouseCenterLockEnabled() { VHudLoadExternalFeatureFlags(); return gVHudExternalFeatures.mouseCenterLock; }

    // VHUD_HUDNEW_V81_MOUSE_CENTER_LOCK_INI_MARKER
    // VHudMouseCaptureGuard_v65
    // Borderless/multi-monitor style used by modern PC games:
    // 1) resolve the real foreground GTA root window;
    // 2) confine cursor to the monitor/client with ClipCursor;
    // 3) SetCapture while gameplay is active;
    // 4) hard-center the OS cursor every gameplay frame;
    // 5) release immediately on pause/menu/focus loss.
    bool gVHudMouseClipActive_v65 = false;
    bool gVHudMouseCaptureActive_v65 = false;
    bool gVHudMouseClipLogged_v65 = false;
    RECT gVHudMouseLastClip_v65{};
    HWND gVHudMouseLastHwnd_v65 = nullptr;
    std::atomic<bool> gVHudMouseThreadStarted_v68{ false };
    std::atomic<bool> gVHudMouseThreadStop_v68{ false };
    std::atomic<bool> gVHudMouseCaptureSuspendedByApi_v69{ false };
    std::atomic<bool> gVHudMouseSnippingActive_v83{ false };
    int gVHudMouseVisibleCursorTicks_v69 = 0;
    bool gVHudMouseOverlaySuspendLogged_v69 = false;
    std::thread gVHudMouseThread_v68;

    // VHUD_HUDNEW_V100_LEGACY_DINPUT_MOUSE_LOCK_MARKER
    // GTA SA stores DirectInput mouse objects here. This mirrors the old Windowed Mode
    // 1.6 approach: switch the game's mouse cooperative level instead of hard-centering
    // the OS cursor with SetCursorPos every frame.
    struct VHudGameDxInput_v100 {
        unsigned char pad0[24];
        void* pInput;
        void* pInputDevice;
        unsigned char pad1[8];
    };

    static constexpr DWORD VHUD_DISCL_EXCLUSIVE_v100 = 0x00000001;
    static constexpr DWORD VHUD_DISCL_NONEXCLUSIVE_v100 = 0x00000002;
    static constexpr DWORD VHUD_DISCL_FOREGROUND_v100 = 0x00000004;
    VHudGameDxInput_v100** gVHudSaInputData_v100 = reinterpret_cast<VHudGameDxInput_v100**>(0xC17054);
    HWND* gVHudSaGameWindow_v100 = reinterpret_cast<HWND*>(0xC97C1C);
    bool gVHudLegacyDInputExclusive_v100 = false;
    bool gVHudLegacyDInputHasState_v100 = false;
    bool gVHudLegacyDInputLogged_v100 = false;

    // VHUD_HUDNEW_V99_CRASH_WINDOW_FORWARD_DECL_FIX_MARKER
    // Forward declaration required because VHudGetForegroundGameWindow_v65() is
    // compiled before the crash-dialog helper implementation below.
    bool VHudWindowLooksLikeCrashDialog_v98(HWND hwnd);

    void VHudMouseClipLog_v65(const char* text) {
        if (gVHudMouseClipLogged_v65)
            return;
        gVHudMouseClipLogged_v65 = true;

        char logPath[MAX_PATH]{};
        strcpy_s(logPath, PLUGIN_PATH("VHud_debug.log"));
        std::ofstream log(logPath, std::ios::app);
        if (log.is_open())
            log << text << "\n";
    }

    void VHudLegacyMouseLogOnce_v100(const char* text) {
        if (gVHudLegacyDInputLogged_v100)
            return;
        gVHudLegacyDInputLogged_v100 = true;

        char logPath[MAX_PATH]{};
        strcpy_s(logPath, PLUGIN_PATH("VHud_debug.log"));
        std::ofstream log(logPath, std::ios::app);
        if (log.is_open())
            log << text << "\n";
    }

    HWND VHudGetSaGameWindow_v100(HWND fallback) {
        if (gVHudSaGameWindow_v100 && *gVHudSaGameWindow_v100 && IsWindow(*gVHudSaGameWindow_v100))
            return *gVHudSaGameWindow_v100;
        return fallback;
    }

    template <typename T>
    T VHudGetComMethod_v100(void* object, size_t index) {
        if (!object)
            return nullptr;
        void*** vtbl = reinterpret_cast<void***>(object);
        if (!vtbl || !*vtbl)
            return nullptr;
        return reinterpret_cast<T>((*vtbl)[index]);
    }

    bool VHudSetLegacyDInputExclusive_v100(bool exclusive, HWND hwndHint) {
        if (gVHudLegacyDInputHasState_v100 && gVHudLegacyDInputExclusive_v100 == exclusive)
            return true;

        if (!gVHudSaInputData_v100 || !*gVHudSaInputData_v100)
            return false;

        VHudGameDxInput_v100* input = *gVHudSaInputData_v100;
        void* device = input->pInputDevice;
        if (!device)
            return false;

        HWND gameWnd = VHudGetSaGameWindow_v100(hwndHint);
        if (!gameWnd || !IsWindow(gameWnd))
            return false;

        using Acquire_t = HRESULT(__stdcall*)(void* self);
        using Unacquire_t = HRESULT(__stdcall*)(void* self);
        using SetCooperativeLevel_t = HRESULT(__stdcall*)(void* self, HWND hwnd, DWORD flags);

        // DirectInputDevice vtable order: Acquire=7, Unacquire=8, SetCooperativeLevel=13.
        // This avoids adding a new DirectInput SDK/link dependency to V-HUD.
        Acquire_t acquire = VHudGetComMethod_v100<Acquire_t>(device, 7);
        Unacquire_t unacquire = VHudGetComMethod_v100<Unacquire_t>(device, 8);
        SetCooperativeLevel_t setCoop = VHudGetComMethod_v100<SetCooperativeLevel_t>(device, 13);
        if (!acquire || !unacquire || !setCoop)
            return false;

        unacquire(device);
        const DWORD flags = VHUD_DISCL_FOREGROUND_v100 | (exclusive ? VHUD_DISCL_EXCLUSIVE_v100 : VHUD_DISCL_NONEXCLUSIVE_v100);
        const HRESULT hr = setCoop(device, gameWnd, flags);
        acquire(device);

        if (FAILED(hr))
            return false;

        gVHudLegacyDInputExclusive_v100 = exclusive;
        gVHudLegacyDInputHasState_v100 = true;
        if (exclusive)
            VHudLegacyMouseLogOnce_v100("MouseCaptureGuard v100: legacy DirectInput EXCLUSIVE mouse lock active");
        return true;
    }

    void VHudReleaseMouseClip_v63() {
        VHudSetLegacyDInputExclusive_v100(false, gVHudMouseLastHwnd_v65);
        if (gVHudMouseClipActive_v65) {
            ClipCursor(nullptr);
            gVHudMouseClipActive_v65 = false;
        }

        if (gVHudMouseCaptureActive_v65 && GetCapture() == gVHudMouseLastHwnd_v65) {
            ReleaseCapture();
            gVHudMouseCaptureActive_v65 = false;
        }

        gVHudMouseLastHwnd_v65 = nullptr;
        gVHudMouseLastClip_v65 = RECT{};
        gVHudMouseVisibleCursorTicks_v69 = 0;
    }

    bool VHudShouldCaptureMouse_v65() {
        if (!VHudFeatureMouseCenterLockEnabled())
            return false;

        // v68 aggressive gameplay lock. Do not use MenuNew.bMenuActive/bShowMenu here:
        // in this V-HUD conversion those flags can remain true during gameplay and would
        // completely disable the mouse lock. Pause/alt-tab/focus loss still release it.
        if (CTimer::m_UserPause || CTimer::m_CodePause)
            return false;
        if (MenuNew.bLoadingPage || MenuNew.bLandingPage || MenuNew.bStartOrLoadGame)
            return false;
        if (CReplay::Mode == 1 || CWeapon::ms_bTakePhoto)
            return false;
        return true;
    }

    BOOL CALLBACK VHudFindProcessWindowEnum_v68(HWND candidate, LPARAM param) {
        DWORD pid = 0;
        GetWindowThreadProcessId(candidate, &pid);
        if (pid != GetCurrentProcessId())
            return TRUE;
        if (!IsWindowVisible(candidate) || IsIconic(candidate))
            return TRUE;

        RECT rc{};
        if (!GetWindowRect(candidate, &rc) || rc.right <= rc.left || rc.bottom <= rc.top)
            return TRUE;

        *reinterpret_cast<HWND*>(param) = candidate;
        return FALSE;
    }

    bool VHudGetForegroundGameWindow_v65(HWND& hwnd) {
        hwnd = nullptr;

        HWND fg = GetForegroundWindow();
        if (fg && !IsIconic(fg)) {
            if (VHudWindowLooksLikeCrashDialog_v98(fg))
                return false;

            HWND root = GetAncestor(fg, GA_ROOT);
            if (!root)
                root = fg;

            DWORD pid = 0;
            GetWindowThreadProcessId(root, &pid);
            if (pid == GetCurrentProcessId() && IsWindowVisible(root)) {
                RECT rc{};
                if (GetWindowRect(root, &rc) && rc.right > rc.left && rc.bottom > rc.top) {
                    hwnd = root;
                    return true;
                }
            }

            // VHUD_HUDNEW_V83_SNIPPING_FOREGROUND_FIX_MARKER
            // If another process owns the foreground window (Snipping Tool / Win+Shift+S
            // overlay / Alt-Tab / another app), do NOT fall back to the GTA window.
            // The v82 fallback kept finding the GTA HWND and continued hard-centering the
            // cursor while the Windows capture overlay was active.
            if (pid != GetCurrentProcessId())
                return false;
        }

        // Fallback only when Windows did not give us a usable foreground window.
        // Some borderless/window wrappers can make GetForegroundWindow() return null.
        EnumWindows(VHudFindProcessWindowEnum_v68, reinterpret_cast<LPARAM>(&hwnd));
        return hwnd != nullptr;
    }

    bool VHudGetClientRectScreen_v65(HWND hwnd, RECT& out) {
        RECT client{};
        if (!GetClientRect(hwnd, &client) || client.right <= client.left || client.bottom <= client.top)
            return false;

        POINT lt{ client.left, client.top };
        POINT rb{ client.right, client.bottom };
        if (!ClientToScreen(hwnd, &lt) || !ClientToScreen(hwnd, &rb))
            return false;

        out = RECT{ lt.x, lt.y, rb.x, rb.y };
        return out.right > out.left && out.bottom > out.top;
    }

    bool VHudGetMonitorRect_v65(HWND hwnd, RECT& out) {
        HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        if (!monitor)
            return false;

        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        if (!GetMonitorInfoA(monitor, &mi))
            return false;

        out = mi.rcMonitor;
        return out.right > out.left && out.bottom > out.top;
    }

    bool VHudWindowLooksBorderlessOnMonitor_v65(HWND hwnd, const RECT& monitorRect) {
        RECT wr{};
        if (!GetWindowRect(hwnd, &wr))
            return false;

        const int monW = monitorRect.right - monitorRect.left;
        const int monH = monitorRect.bottom - monitorRect.top;
        const int winW = wr.right - wr.left;
        const int winH = wr.bottom - wr.top;
        if (monW <= 0 || monH <= 0 || winW <= 0 || winH <= 0)
            return false;

        const int tolerance = 8;
        return abs(wr.left - monitorRect.left) <= tolerance &&
            abs(wr.top - monitorRect.top) <= tolerance &&
            abs(winW - monW) <= tolerance * 2 &&
            abs(winH - monH) <= tolerance * 2;
    }

    bool VHudBuildMouseClipRect_v65(HWND hwnd, RECT& out) {
        RECT monitorRect{};
        if (!VHudGetMonitorRect_v65(hwnd, monitorRect))
            return VHudGetClientRectScreen_v65(hwnd, out);

        // For real borderless/fullscreen, clip to the monitor. This is what modern
        // borderless games do: relative gameplay stays on the active monitor, not on
        // the whole virtual desktop.
        if (MenuNew.Settings.screenType == 2 || MenuNew.Settings.screenType == 0 || VHudWindowLooksBorderlessOnMonitor_v65(hwnd, monitorRect)) {
            out = monitorRect;
            return true;
        }

        // For classic windowed mode, clip to the client area.
        return VHudGetClientRectScreen_v65(hwnd, out);
    }

    bool VHudSameRect_v65(const RECT& a, const RECT& b) {
        return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
    }

    void VHudSoftRecenterIfNeeded_v65(const RECT& clip) {
        // v100: intentionally no SetCursorPos hard-centering here.
        // The legacy Windowed Mode-style lock uses DirectInput EXCLUSIVE instead.
        (void)clip;
    }


    bool VHudIsCursorVisibleForOverlay_v69() {
        CURSORINFO ci{};
        ci.cbSize = sizeof(ci);
        if (!GetCursorInfo(&ci))
            return false;

        return (ci.flags & CURSOR_SHOWING) != 0;
    }

    bool VHudKeyDown_v82(int vk) {
        return (GetAsyncKeyState(vk) & 0x8000) != 0;
    }

    bool VHudWinShiftSOrPrintScreenPressed_v82() {
        const bool winDown = VHudKeyDown_v82(VK_LWIN) || VHudKeyDown_v82(VK_RWIN);
        const bool shiftDown = VHudKeyDown_v82(VK_SHIFT) || VHudKeyDown_v82(VK_LSHIFT) || VHudKeyDown_v82(VK_RSHIFT);
        const bool sDown = VHudKeyDown_v82('S');
        const bool printDown = VHudKeyDown_v82(VK_SNAPSHOT);
        return (winDown && shiftDown && sDown) || printDown;
    }

    bool VHudContainsNoCase_v98(const char* text, const char* needle) {
        if (!text || !needle || !text[0] || !needle[0])
            return false;

        std::string a(text);
        std::string b(needle);
        std::transform(a.begin(), a.end(), a.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        std::transform(b.begin(), b.end(), b.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return a.find(b) != std::string::npos;
    }

    bool VHudWindowTextLooksLikeCrash_v98(const char* text) {
        return VHudContainsNoCase_v98(text, "crashinfo") ||
            VHudContainsNoCase_v98(text, "crash info") ||
            VHudContainsNoCase_v98(text, "unhandled exception") ||
            VHudContainsNoCase_v98(text, "access violation") ||
            VHudContainsNoCase_v98(text, "register dump") ||
            VHudContainsNoCase_v98(text, "stack dump") ||
            VHudContainsNoCase_v98(text, "exception at") ||
            VHudContainsNoCase_v98(text, "gta_sa.exe") ||
            VHudContainsNoCase_v98(text, "gta sa 1.0");
    }

    BOOL CALLBACK VHudCrashChildEnumProc_v98(HWND child, LPARAM param) {
        char text[1024]{};
        GetWindowTextA(child, text, sizeof(text));
        if (VHudWindowTextLooksLikeCrash_v98(text)) {
            *reinterpret_cast<bool*>(param) = true;
            return FALSE;
        }
        return TRUE;
    }

    bool VHudWindowLooksLikeCrashDialog_v98(HWND hwnd) {
        // VHUD_HUDNEW_V98_CRASH_WINDOW_MOUSE_RELEASE_MARKER
        // CrashInfo and GTA crash dialogs can belong to the same gta_sa.exe process.
        // If we only check process ownership, the hard mouse lock keeps recentering
        // while the crash dialog is open. Detect dialog/title/text instead.
        if (!hwnd || !IsWindow(hwnd) || !IsWindowVisible(hwnd))
            return false;

        HWND root = GetAncestor(hwnd, GA_ROOT);
        if (!root)
            root = hwnd;

        char title[512]{};
        char cls[256]{};
        GetWindowTextA(root, title, sizeof(title));
        GetClassNameA(root, cls, sizeof(cls));

        if (VHudWindowTextLooksLikeCrash_v98(title) || VHudWindowTextLooksLikeCrash_v98(cls))
            return true;

        const bool isDialog = strcmp(cls, "#32770") == 0;
        if (!isDialog)
            return false;

        // Do not release mouse for every possible dialog. Only release for dialogs
        // whose title/children contain crash/exception words.
        bool childLooksLikeCrash = false;
        EnumChildWindows(root, VHudCrashChildEnumProc_v98, reinterpret_cast<LPARAM>(&childLooksLikeCrash));
        return childLooksLikeCrash;
    }

    bool VHudCrashDialogActive_v98() {
        HWND fg = GetForegroundWindow();
        if (VHudWindowLooksLikeCrashDialog_v98(fg))
            return true;

        return false;
    }

    bool VHudShouldSuspendMouseLockForExternalUI_v69(HWND hwnd) {
        if (gVHudMouseCaptureSuspendedByApi_v69.load())
            return true;

        if (VHudCrashDialogActive_v98()) {
            VHudReleaseMouseClip_v63();
            return true;
        }

        // VHUD_HUDNEW_V83_SNIPPING_ACTIVE_RELEASE_MARKER
        // Do not use a fixed 15-second timer. Release immediately while the Windows
        // snipping shortcut is being invoked, then rely on foreground ownership and
        // cursor visibility to keep the lock released for as long as the capture UI is active.
        if (VHudWinShiftSOrPrintScreenPressed_v82()) {
            gVHudMouseSnippingActive_v83.store(true);
            VHudReleaseMouseClip_v63();
            return true;
        }

        if (!hwnd) {
            if (gVHudMouseSnippingActive_v83.load())
                return true;
            return false;
        }

        if (gVHudMouseSnippingActive_v83.load()) {
            HWND fg = GetForegroundWindow();
            DWORD pid = 0;
            if (fg)
                GetWindowThreadProcessId(GetAncestor(fg, GA_ROOT), &pid);
            if (pid != GetCurrentProcessId()) {
                VHudReleaseMouseClip_v63();
                return true;
            }
            gVHudMouseSnippingActive_v83.store(false);
        }

        // ImGuiHookSA and most ImGui backends show the real Win32 cursor while an
        // interactive menu is open. The hard-center thread must release in that case.
        if (VHudIsCursorVisibleForOverlay_v69()) {
            if (++gVHudMouseVisibleCursorTicks_v69 >= 8)
                return true;
        }
        else {
            gVHudMouseVisibleCursorTicks_v69 = 0;
        }

        return false;
    }

    bool VHudApplyMouseLockOnce_v68(bool allowSetCapture) {
        if (!VHudShouldCaptureMouse_v65()) {
            VHudReleaseMouseClip_v63();
            return false;
        }

        HWND hwnd = nullptr;
        if (!VHudGetForegroundGameWindow_v65(hwnd)) {
            VHudReleaseMouseClip_v63();
            return false;
        }

        if (VHudShouldSuspendMouseLockForExternalUI_v69(hwnd)) {
            if (!gVHudMouseOverlaySuspendLogged_v69) {
                gVHudMouseOverlaySuspendLogged_v69 = true;
                VHudMouseClipLog_v65("MouseCaptureGuard v98: suspended while external UI/ImGui/Windows capture/crash dialog owns mouse focus");
            }
            VHudReleaseMouseClip_v63();
            return false;
        }
        gVHudMouseOverlaySuspendLogged_v69 = false;

        // v100 preferred path: old Windowed Mode-style DirectInput cooperative level.
        // This is the important difference from the old V-HUD hard-center lock: no
        // SetCursorPos loop and no forced ClipCursor while DirectInput EXCLUSIVE works.
        if (VHudSetLegacyDInputExclusive_v100(true, hwnd)) {
            if (gVHudMouseClipActive_v65) {
                ClipCursor(nullptr);
                gVHudMouseClipActive_v65 = false;
                gVHudMouseLastClip_v65 = RECT{};
            }
            if (gVHudMouseCaptureActive_v65 && GetCapture() == gVHudMouseLastHwnd_v65) {
                ReleaseCapture();
                gVHudMouseCaptureActive_v65 = false;
            }
            gVHudMouseLastHwnd_v65 = hwnd;
            return true;
        }

        // Fallback only if GTA's DirectInput device is not ready yet. This still avoids
        // hard-centering the cursor; it only clips to the client/monitor temporarily.
        RECT clip{};
        if (!VHudBuildMouseClipRect_v65(hwnd, clip)) {
            VHudReleaseMouseClip_v63();
            return false;
        }

        if (!gVHudMouseClipActive_v65 || !VHudSameRect_v65(gVHudMouseLastClip_v65, clip)) {
            if (!ClipCursor(&clip)) {
                VHudReleaseMouseClip_v63();
                return false;
            }
            gVHudMouseLastClip_v65 = clip;
            gVHudMouseClipActive_v65 = true;
        }

        gVHudMouseLastHwnd_v65 = hwnd;
        VHudSoftRecenterIfNeeded_v65(clip);
        return true;
    }

    void VHudMouseCaptureThreadMain_v68() {
        while (!gVHudMouseThreadStop_v68.load()) {
            const bool active = VHudApplyMouseLockOnce_v68(false);
            std::this_thread::sleep_for(std::chrono::milliseconds(active ? 1 : 25));
        }
        VHudReleaseMouseClip_v63();
    }

    void VHudStartMouseCaptureThread_v68() {
        if (gVHudMouseThreadStarted_v68.load())
            return;

        bool expected = false;
        if (!gVHudMouseThreadStarted_v68.compare_exchange_strong(expected, true))
            return;

        gVHudMouseThreadStop_v68.store(false);
        gVHudMouseThread_v68 = std::thread(VHudMouseCaptureThreadMain_v68);
        VHudMouseClipLog_v65("MouseCaptureGuard v100: legacy DirectInput mouse-lock thread started");
    }

    void VHudStopMouseCaptureThread_v68() {
        gVHudMouseThreadStop_v68.store(true);
        if (gVHudMouseThread_v68.joinable())
            gVHudMouseThread_v68.join();
        gVHudMouseThreadStarted_v68.store(false);
        VHudReleaseMouseClip_v63();
    }

    void VHudUpdateMouseClip_v63() {
        VHudStartMouseCaptureThread_v68();
        VHudApplyMouseLockOnce_v68(true);
    }
}

extern "C" {

    __declspec(dllexport) void __cdecl VHudAPI_SetMouseCaptureSuspended(int suspended) {
        gVHudMouseCaptureSuspendedByApi_v69.store(suspended != 0);
        if (suspended)
            VHudReleaseMouseClip_v63();
    }

    __declspec(dllexport) int __cdecl VHudAPI_GetMouseCaptureSuspended() {
        return gVHudMouseCaptureSuspendedByApi_v69.load() ? 1 : 0;
    }

}

bool HelpTripSkipShown;
bool ShowTripSkipMessage;

void CHudNew::Draw() {
    VHudUpdateMouseClip_v63();

    if (CTimer::m_UserPause || CTimer::m_CodePause || MenuNew.bMenuActive)
        return;

    if (CReplay::Mode != 1 && !CWeapon::ms_bTakePhoto) {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)(rwFILTERLINEARMIPLINEAR));
        RwRenderStateSet(rwRENDERSTATETEXTUREPERSPECTIVE, (void*)FALSE);

        CFontNew::SetClipX(SCREEN_WIDTH);
        CFontNew::SetWrapX(SCREEN_WIDTH);

        if (CHud::m_bDraw3dMarkers && !TheCamera.m_bWideScreenOn) {
            CRadar::Draw3dMarkers();
            MarkersNew.DrawArrows();
        }

        if (!TheCamera.m_bWideScreenOn && TheCamera.GetScreenFadeStatus() != 2 && !m_bFailedMission) {
            if (VHudFeatureWeaponBarEnabled()) {
                CWeaponSelector::ProcessWeaponSelector();
                CWeaponSelector::DrawWheel();
            }
            if (VHudFeatureCrosshairEnabled())
                DrawCrosshairs();
            else
                CHud::DrawCrossHairs();

            if (MenuNew.Settings.showRadar && !CHud::bScriptDontDisplayRadar) {
                if (VHudFeatureRadarEnabled())
                    DrawRadar();
                else
                    CHud::DrawRadar();
            }

            if (MenuNew.Settings.showHUD) {
                if (CTheScripts::bDisplayHud) {
                    if (VHudFeatureWeaponBarEnabled()) {
                        DrawWanted();
                        DrawPlayerInfo();
                    }
                    else {
                        CHud::DrawWanted();
                        CHud::DrawPlayerInfo();
                    }
                }

                if (!CHud::bDrawingVitalStats && !CellPhone.bActive) {
                    if (!CUserDisplay::OnscnTimer.m_bDisplay && !m_bShowMissionText) {
                        if (!CHud::bScriptDontDisplayVehicleName)
                            DrawVehicleName();

                        if (!CHud::bScriptDontDisplayAreaName) {
                            DrawZoneName();
                            DrawLevelName();
                        }
                    }

                    DrawMissionTimers();
                }
            }
            DrawStats();
        }

        if (MenuNew.Settings.showHUD && !m_bFailedMission) {
            DrawHelpText();
        }

        ShowTripSkipMessage = false;
        if (!CGameLogic::SkipCanBeActivated()) {
            HelpTripSkipShown = false;
        }
        else {
            DrawTripSkip();

            if (!HelpTripSkipShown) {
                CHud::SetHelpMessage(TheText.Get("SKIP_1"), 1, 0, 0);
                HelpTripSkipShown = true;
            }
        }

        if (!m_bFailedMission && CTheScripts::bDrawSubtitlesBeforeFade)
            DrawSubtitles();

        DrawOddJobMessage();
        DrawSuccessFailedMessage();
        DrawWastedBustedText();

        CMenuPanels::Process(-99);

        CPed* playa = CWorld::Players[0].m_pPed;
        if (TheCamera.m_bWideScreenOn
            || CHud::bDrawingVitalStats
            || CWeaponSelector::bShowWeaponWheel
            || m_bShowWastedBusted
            || CMenuPanels::bActive
            || MenuNew.bMenuActive
            || playa->bFallenDown
            || playa->bIsTalking
            || playa->bIsInTheAir
            || (playa->m_pIntelligence && playa->m_pIntelligence->GetUsingParachute())
            || (playa->m_pIntelligence && playa->m_pIntelligence->GetTaskUseGun())
            || playa->m_ePedState == PEDSTATE_ON_FIRE
            || playa->m_ePedState == PEDSTATE_FALL
            || playa->m_ePedState == PEDSTATE_GETUP
            || playa->m_ePedState == PEDSTATE_ARREST_PLAYER
            || playa->m_ePedState == PEDSTATE_DIE
            || playa->m_ePedState == PEDSTATE_DEAD
            || playa->m_ePedState == PEDSTATE_CARJACK
            || playa->m_ePedState == PEDSTATE_DRAGGED_FROM_CAR
            || playa->m_ePedState == PEDSTATE_ENTER_CAR
            || playa->m_ePedState == PEDSTATE_EXIT_CAR
            || playa->m_ePedState == PEDSTATE_STEAL_CAR
            || playa->m_ePedState == PEDSTATE_AIMGUN
            || playa->m_ePedState == PEDSTATE_FIGHT
            || playa->m_ePedState == PEDSTATE_ROCKETLAUNCHER_MODE
            || playa->m_ePedState == PEDSTATE_SNIPER_MODE
            || IsAimingWeapon()
            || CEntryExitManager::ms_exitEnterState > 0) {
            CellPhone.bRequestPhoneClose = true;
        }

        if (VHudFeatureCellPhoneEnabled()) {
            CellPhone.Process();
            CellPhone.Draw();
        }
        else {
            CellPhone.bRequestPhoneClose = true;
        }

        DrawScriptText(1);
    }
}


namespace {
    const char* VHudComplexCrosshairFallback(eWeaponType weaponType, const char* configuredName, bool complexMode) {
        if (!complexMode)
            return "dot"; // Simple mode must draw only V-HUD's dot, never configured complex reticles.

        // If weapon_selector.dat was not read yet, or if the per-weapon name is empty/none,
        // fall back to the real GTA weapon type. This fixes Complex target mode silently
        // degrading to the dot-only reticle for all weapons.
        if (configuredName && configuredName[0] != '\0' && faststrcmp(configuredName, "none"))
            return configuredName;

        switch (weaponType) {
        case WEAPONTYPE_CAMERA:
            return "cam";
        case WEAPONTYPE_SNIPERRIFLE:
            return "sniper";
        case WEAPONTYPE_ROCKET:
        case WEAPONTYPE_ROCKET_HS:
        case WEAPONTYPE_RLAUNCHER:
        case WEAPONTYPE_RLAUNCHER_HS:
            return "rocket";
        case WEAPONTYPE_PISTOL:
        case WEAPONTYPE_PISTOL_SILENCED:
        case WEAPONTYPE_DESERT_EAGLE:
            return "pistol";
        case WEAPONTYPE_SHOTGUN:
        case WEAPONTYPE_SAWNOFF:
        case WEAPONTYPE_SPAS12:
            return "shotgun";
        case WEAPONTYPE_MICRO_UZI:
        case WEAPONTYPE_MP5:
        case WEAPONTYPE_TEC9:
            return "smg";
        case WEAPONTYPE_AK47:
        case WEAPONTYPE_M4:
        case WEAPONTYPE_COUNTRYRIFLE:
        case WEAPONTYPE_FTHROWER:
        case WEAPONTYPE_MINIGUN:
            return "assault";
        default:
            return configuredName ? configuredName : "none";
        }
    }

    float VHudDistanceBetweenEntities(CEntity* a, CEntity* b) {
        if (!a || !b)
            return 999999.0f;

        const CVector& pa = a->GetPosition();
        const CVector& pb = b->GetPosition();
        const float dx = pa.x - pb.x;
        const float dy = pa.y - pb.y;
        const float dz = pa.z - pb.z;
        return std::sqrt((dx * dx) + (dy * dy) + (dz * dz));
    }

    float VHudGetCurrentWeaponTargetRange(CPlayerPed* player, eWeaponType weaponType, CPed* target) {
        if (!player)
            return 0.0f;

        unsigned char skill = static_cast<unsigned char>(player->GetWeaponSkill(weaponType));

        CWeaponInfo* info = CWeaponInfo::GetWeaponInfo(weaponType, skill);
        if (!info)
            info = CWeaponInfo::GetWeaponInfo(weaponType, 1);
        if (!info)
            info = CWeaponInfo::GetWeaponInfo(weaponType, 0);
        if (!info)
            return 0.0f;

        float range = info->m_fTargetRange;
        if (range <= 0.01f)
            range = info->m_fWeaponRange;

        if (target)
            range *= CWeapon::TargetWeaponRangeMultiplier(target, player);

        return std::max(0.0f, range + 0.75f);
    }

    bool VHudIsTargetUnderReticle(CPed* target, float reticleX, float reticleY) {
        if (!target)
            return false;

        CVector targetPos = target->GetPosition();
        targetPos.z += 0.65f;

        RwV3d worldPos{};
        worldPos.x = targetPos.x;
        worldPos.y = targetPos.y;
        worldPos.z = targetPos.z;

        RwV3d screenPos{};
        float screenW = 0.0f;
        float screenH = 0.0f;

        if (!CSprite::CalcScreenCoors(worldPos, &screenPos, &screenW, &screenH, true, true))
            return false;

        const float dx = screenPos.x - reticleX;
        const float dy = screenPos.y - reticleY;
        const float dist2 = (dx * dx) + (dy * dy);
        const float tolerance = SCREEN_COORD(42.0f);

        return dist2 <= (tolerance * tolerance);
    }

    bool VHudReticleShouldBeRed(CPlayerPed* player, eWeaponType weaponType, float reticleX, float reticleY, bool selectedTargetDied, bool latestTargetDied) {
        // VHUD_HUDNEW_V90_RED_DOT_MATCHES_SEPARATE_CROSSHAIR_MOD_MARKER
        // Match the separate crosshair mod behaviour: the red dot is based only on
        // GTA's real player ped target, not on generic LOS hits or gCrossHair entity
        // side effects. This prevents red dot on vehicles/objects/world geometry.
        if (!player || latestTargetDied || selectedTargetDied)
            return false;

        CPed* target = player->m_pPlayerTargettedPed;
        if (!target || target == player)
            return false;

        if (target->m_fHealth <= 0.0f)
            return false;

        const float allowedRange = VHudGetCurrentWeaponTargetRange(player, weaponType, target);
        if (allowedRange <= 0.01f)
            return false;

        if (VHudDistanceBetweenEntities(player, target) > allowedRange)
            return false;

        if (!VHudIsTargetUnderReticle(target, reticleX, reticleY))
            return false;

        return true;
    }

    float VHudUpdateComplexShotExpansionPulse(CWeapon* weapon, int weaponId) {
        // VHUD_HUDNEW_V91_COMPLEX_SHOT_EXPANSION_FIX_MARKER
        // Same isolated pulse logic used by the separated crosshair mod.
        // It restores Complex reticle expansion without touching Simple mode.
        static float pulse = 0.0f;
        static int lastWeaponId = -1;
        static int lastAmmoInClip = -1;
        static int lastAmmoTotal = -1;

        if (!weapon)
            return 0.0f;

        const int ammoInClip = static_cast<int>(weapon->m_nAmmoInClip);
        const int ammoTotal = static_cast<int>(weapon->m_nAmmoTotal);

        if (lastWeaponId != weaponId) {
            lastWeaponId = weaponId;
            lastAmmoInClip = ammoInClip;
            lastAmmoTotal = ammoTotal;
            pulse = 0.0f;
            return 0.0f;
        }

        const bool firedShot = (lastAmmoInClip >= 0 && ammoInClip < lastAmmoInClip)
            || (lastAmmoTotal >= 0 && ammoTotal < lastAmmoTotal);

        if (firedShot)
            pulse = std::min(2.50f, pulse + 0.70f);

        lastAmmoInClip = ammoInClip;
        lastAmmoTotal = ammoTotal;

        if (pulse > 0.0f) {
            pulse -= 0.12f * CTimer::ms_fTimeStep;
            if (pulse < 0.0f)
                pulse = 0.0f;
        }

        return pulse;
    }

}

bool CHudNew::IsAimingWeapon() {
    eCamMode mode = TheCamera.m_aCams[TheCamera.m_nActiveCam].m_nMode;

    return mode == MODE_AIMWEAPON
        || mode == MODE_AIMWEAPON_ATTACHED
        || mode == MODE_ROCKETLAUNCHER
        || mode == MODE_ROCKETLAUNCHER_HS
        || mode == MODE_ROCKETLAUNCHER_RUNABOUT_HS
        || mode == MODE_SNIPER
        || mode == MODE_SNIPER_RUNABOUT
        || mode == MODE_CAMERA
        || mode == MODE_SYPHON
        || (mode == MODE_1STPERSON && !FindPlayerPed(0)->bInVehicle)
        || mode == MODE_AIMWEAPON_FROMCAR
        || mode == MODE_AIMWEAPON_ATTACHED
        || mode == MODE_TWOPLAYER_IN_CAR_AND_SHOOTING;
}

bool CHudNew::IsFirstPersonAiming() {
    eCamMode mode = TheCamera.m_aCams[TheCamera.m_nActiveCam].m_nMode;

    return mode == MODE_M16_1STPERSON
        || mode == MODE_M16_1STPERSON_RUNABOUT
        || mode == MODE_1STPERSON_RUNABOUT
        || mode == MODE_HELICANNON_1STPERSON;
}

void CHudNew::DrawCrosshairs() {
    // VHUD_HUDNEW_V89_SIMPLE_SPLIT_EXACT_MARKER
    // Simple mode: normal weapon reticles (assault/pistol/shotgun/smg) are converted to dot.
    // Special reticles (cam/sniper/rocket) keep their own path.
    float x = SCREEN_WIDTH * CCamera::m_f3rdPersonCHairMultX;
    float y = SCREEN_HEIGHT * CCamera::m_f3rdPersonCHairMultY;
    CPlayerPed* playa = FindPlayerPed(-1);
    if (!playa)
        return;

    const unsigned int selectedSlot = playa->m_nSelectedWepSlot;
    const eWeaponType weaponType = static_cast<eWeaponType>(playa->m_aWeapons[selectedSlot].m_eWeaponType);
    int modelId = CWeaponInfo::GetWeaponInfo(weaponType, 1)->m_nModelId;
    float radius = playa->GetWeaponRadiusOnScreen() * 2.0f;
    bool reloading = playa->m_aWeapons[selectedSlot].m_nState == WEAPONSTATE_RELOADING;
    const bool simpleTargetMode = MenuNew.Settings.weaponTarget == 0;

    if (simpleTargetMode) {
        // Hard rule: Simple mode is dot-only. Clear vanilla GTA weapon-effect crosshairs
        // before any return/goto path so SMG/MP5 does not leave its expanding reticle behind.
        CWeaponEffects::ClearCrossHairImmediately(0);
        CWeaponEffects::ClearCrossHairImmediately(1);
    }
    else {
        radius += VHudUpdateComplexShotExpansionPulse(&playa->m_aWeapons[selectedSlot], static_cast<int>(weaponType));
    }

    CRect rect;
    CRGBA col;
    const char* configuredCrosshairName = CWeaponSelector::nCrosshairs[weaponType].name;
    const char* crosshairName = VHudComplexCrosshairFallback(weaponType, configuredCrosshairName, true);
    bool forceForFPS = false;

    unsigned int savedShade;
    unsigned int savedAlpha;
    unsigned int savedFilter;
    unsigned int savedAddr;
    unsigned int savedSrc;
    unsigned int savedDest;
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &savedShade);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &savedAlpha);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &savedFilter);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERMIPLINEAR);
    RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS, &savedAddr);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
    RwRenderStateGet(rwRENDERSTATESRCBLEND, (void*)&savedSrc);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, (void*)&savedDest);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);

    if (!crosshairName)
        crosshairName = "none";

    if (IsFirstPersonAiming() && CTheScripts::bDrawCrossHair != 2) {
        forceForFPS = true;
        x = SCREEN_HALF_WIDTH;
        y = SCREEN_HALF_HEIGHT;
        goto ForcedFPSView;
    }

    if (!IsAimingWeapon())
        return;

    if (playa) {
        bool ik = playa->m_pIntelligence && playa->m_pIntelligence->GetTaskUseGun() && playa->m_pIntelligence->GetTaskUseGun()->m_pWeaponInfo->m_nFlags.bAimWithArm && !playa->m_pIntelligence->GetTaskUseGun()->m_ArmIKInUse;

        if (ik && !playa->bIsDucking && !playa->bInVehicle)
            return;

        static bool haveTargetSelected = false;

        static RwV3d previousTargetPos = {};
        static RwV3d targetPos = {};
        static bool selectedTargetDied = false;
        static bool latestTargetDied = false;

        if (haveTargetSelected) {
            RwV3d pos;
            float w, h;
            if (CSprite::CalcScreenCoors(targetPos, &pos, &w, &h, false, false)) {
                x = pos.x;
                y = pos.y;
            }
        }

        if (playa->m_pPlayerData->m_bHaveTargetSelected) {
            targetPos = RwV3d{ gCrossHair->m_vecPosn.x, gCrossHair->m_vecPosn.y, gCrossHair->m_vecPosn.z };

            if (previousTargetPos.x != targetPos.x &&
                previousTargetPos.y != targetPos.y &&
                previousTargetPos.z != targetPos.z) {
                haveTargetSelected = playa->m_pPlayerData->m_bHaveTargetSelected;

                selectedTargetDied = gCrossHair->m_color == CRGBA(0, 0, 0, 255) ? true : false;
                previousTargetPos = targetPos;
                latestTargetDied = false;
            }
        }
        else {
            haveTargetSelected = false;
            targetPos = { };
            selectedTargetDied = false;
            latestTargetDied = false;
        }

        {
            if (CTheScripts::bDrawCrossHair || !TheCamera.m_bTransitionState) {
                const bool specialCrosshairForSimpleMode =
                    !faststrcmp(crosshairName, "cam") ||
                    !faststrcmp(crosshairName, "sniper") ||
                    !faststrcmp(crosshairName, "rocket");

                if (simpleTargetMode && !specialCrosshairForSimpleMode) {
                    // VHUD_HUDNEW_V89_SIMPLE_NORMAL_TO_DOT_MARKER
                    // In Simple mode, do not draw assault/pistol/shotgun/smg. Only draw the dot.
                    goto ForcedFPSView;
                }

                if (!faststrcmp(crosshairName, "cam")) {
                    const float line = 1.5f;
                    // Vertical left line
                    CSprite2d::DrawRect(CRect(SCREEN_COORD_CENTER_X - SCREEN_COORD(320.0f), 0.0f, SCREEN_COORD_CENTER_X - SCREEN_COORD(320.0f) + SCREEN_COORD(line), SCREEN_WIDTH), CRGBA(255, 255, 255, 255));
                    // Vertical right line
                    CSprite2d::DrawRect(CRect(SCREEN_COORD_CENTER_X + SCREEN_COORD(320.0f), 0.0f, SCREEN_COORD_CENTER_X + SCREEN_COORD(320.0f) + SCREEN_COORD(line), SCREEN_WIDTH), CRGBA(255, 255, 255, 255));

                    // Horizontal top line
                    CSprite2d::DrawRect(CRect(0.0f, SCREEN_COORD_CENTER_Y - SCREEN_COORD(180.0f), SCREEN_WIDTH, SCREEN_COORD_CENTER_Y - SCREEN_COORD(180.0f) + SCREEN_COORD(line)), CRGBA(255, 255, 255, 255));
                    // Horizontal bottom line
                    CSprite2d::DrawRect(CRect(0.0f, SCREEN_COORD_CENTER_Y + SCREEN_COORD(180.0f), SCREEN_WIDTH, SCREEN_COORD_CENTER_Y + SCREEN_COORD(180.0f) + SCREEN_COORD(line)), CRGBA(255, 255, 255, 255));
                }
                else if (!faststrcmp(crosshairName, "sniper")) {
                    COverlayLayer::SetEffect(EFFECT_LENS_DISTORTION);

                    static int shoot = playa->m_aWeapons[playa->m_nSelectedWepSlot].m_nAmmoTotal;
                    static int time = 0;

                    rect.left = (SCREEN_WIDTH / 2) - SCREEN_COORD(960.0f);
                    rect.right = (SCREEN_WIDTH / 2) + SCREEN_COORD(960.0f);
                    rect.top = (SCREEN_HEIGHT / 2) - SCREEN_COORD(960.0f);
                    rect.bottom = (SCREEN_HEIGHT / 2) + SCREEN_COORD(960.0f);

                    CSprite2d::DrawRect(CRect(-5.0f, -5.0f, rect.left, SCREEN_HEIGHT + 5.0f), CRGBA(0, 0, 0, 255));
                    CSprite2d::DrawRect(CRect(rect.right, -5.0f, SCREEN_WIDTH + 5.0f, SCREEN_HEIGHT + 5.0f), CRGBA(0, 0, 0, 255));

                    CrosshairsSprites[CROSSHAIR_SNIPER]->Draw(rect, CRGBA(255, 255, 255, 255));

                    col = HudColourNew.GetRGB(HUD_COLOUR_GREEN, 255);
                    rect.left = (SCREEN_WIDTH / 2) - SCREEN_COORD(96.0f);
                    rect.right = (SCREEN_WIDTH / 2) + SCREEN_COORD(96.0f);
                    rect.top = (SCREEN_HEIGHT / 2) - SCREEN_COORD(96.0f);
                    rect.bottom = (SCREEN_HEIGHT / 2) + SCREEN_COORD(96.0f);

                    if (playa->m_aWeapons[playa->m_nSelectedWepSlot].m_nAmmoTotal != shoot) {
                        shoot = playa->m_aWeapons[playa->m_nSelectedWepSlot].m_nAmmoTotal;
                        time = playa->m_aWeapons[playa->m_nSelectedWepSlot].m_nTimeForNextShot;
                    }

                    if (time > CTimer::m_snTimeInMilliseconds)
                        col = HudColourNew.GetRGB(HUD_COLOUR_RED, 255);

                    CrosshairsSprites[CROSSHAIR_SNIPERTARGET]->Draw(rect, col);
                }
                else if (!faststrcmp(crosshairName, "rocket")) {
                    rect.left = (SCREEN_WIDTH / 2) - SCREEN_COORD(96.0f);
                    rect.right = (SCREEN_WIDTH / 2) + SCREEN_COORD(96.0f);
                    rect.top = (SCREEN_HEIGHT / 2) - SCREEN_COORD(96.0f);
                    rect.bottom = (SCREEN_HEIGHT / 2) + SCREEN_COORD(96.0f);
                    CrosshairsSprites[CROSSHAIR_ROCKET]->Draw(rect, CRGBA(255, 255, 255, 255));
                }
                else if (faststrcmp(crosshairName, "none")) {
                ForcedFPSView:
                    int alpha = 255;
                    CRGBA col;
                    static int dotAlpha;
                    static int alphaTime = 0;

                    if (reloading)
                        alpha = 100;

                    col = GET_SETTING(HUD_CROSSHAIR_DOT).col;

                    if ((playa->m_pPlayerTargettedPed && playa->m_pPlayerTargettedPed->m_fHealth <= 0.0f) ||
                        selectedTargetDied) {
                        nTargettedEntityDeathTime = CTimer::m_snTimeInMilliseconds + 500;
                        playa->m_pPlayerTargettedPed = NULL;
                        playa->m_pPlayerTargettedPed = false;

                        //haveTargetSelected = false;
                        selectedTargetDied = false;
                        latestTargetDied = true;
                    }

                    if (VHudReticleShouldBeRed(playa, weaponType, x, y, selectedTargetDied, latestTargetDied))
                        alphaTime = CTimer::m_snTimeInMilliseconds + 80;

                    if (alphaTime > CTimer::m_snTimeInMilliseconds) {
                        if (!latestTargetDied)
                            col = HudColourNew.GetRGB(HUD_COLOUR_RED, 255);
                        else
                            alpha = 100;
                    }

                    dotAlpha = (int)interpF(dotAlpha, alpha, 0.2f * CTimer::ms_fTimeStep);

                    float w = GET_SETTING(HUD_CROSSHAIR_DOT).w;
                    float h = GET_SETTING(HUD_CROSSHAIR_DOT).h;
                    col.a = dotAlpha;
                    int crosshairType = CROSSHAIR_DOT;
                    bool withDot = true;
                    float simplereticuleSize = (MenuNew.Settings.simpleReticuleSize * 0.8f) + 1.0f;

                    if (simpleTargetMode) {
                        // Simple mode is dot-only. GTA's own CWeaponEffects reticle can remain
                        // alive for weapons like SMG/MP5, drawing an expanding/retracted reticle
                        // behind the V-HUD dot. Clear it after target data was read for this frame.
                        CWeaponEffects::ClearCrossHairImmediately(0);
                        CWeaponEffects::ClearCrossHairImmediately(1);
                    }

                    if (!simpleTargetMode) {
                        simplereticuleSize = 1.0f;
                        radius = clamp(radius, 1.0f, 4.0f);

                        if (!faststrcmp(crosshairName, "assault")) {
                            crosshairType = CROSSHAIR_ASSAULT;
                            w = h = 18.0f * radius;
                            withDot = false;
                        }
                        else if (!faststrcmp(crosshairName, "pistol")) {
                            crosshairType = CROSSHAIR_PISTOL;
                            w = h = 18.0f * radius;
                            withDot = true;
                        }
                        else if (!faststrcmp(crosshairName, "shotgun")) {
                            crosshairType = CROSSHAIR_SHOTGUN;
                            w = h = 34.0f * radius;
                            withDot = true;
                        }
                        else if (!faststrcmp(crosshairName, "smg")) {
                            crosshairType = CROSSHAIR_SMG;
                            w = h = 18.0f * radius;
                            withDot = true;
                        }

                        if (crosshairType != CROSSHAIR_DOT) {
                            // GTA's own CWeaponEffects reticle can still be active for SMGs.
                            // If we let it render together with V-HUD's animated reticle, the
                            // normal/retracted reticle remains visible while the expanded one
                            // grows. Clear only the vanilla weapon-effect crosshair after all
                            // target information has already been read for this frame.
                            if (crosshairType == CROSSHAIR_SMG) {
                                CWeaponEffects::ClearCrossHairImmediately(0);
                                CWeaponEffects::ClearCrossHairImmediately(1);
                            }

                            CrosshairsSprites[crosshairType]->Draw(CRect(x - SCREEN_COORD(w), y - SCREEN_COORD(h), x + SCREEN_COORD(w), y + SCREEN_COORD(h)), CRGBA(255, 255, 255, alpha));
                        }
                    }

                    if (withDot) {
                        w = GET_SETTING(HUD_CROSSHAIR_DOT).w * simplereticuleSize;
                        h = GET_SETTING(HUD_CROSSHAIR_DOT).h * simplereticuleSize;
                        CrosshairsSprites[CROSSHAIR_DOT]->Draw(CRect(x - SCREEN_COORD(w), y - SCREEN_COORD(h), x + SCREEN_COORD(w), y + SCREEN_COORD(h)), col);
                    }

                    if (nTargettedEntityDeathTime > CTimer::m_snTimeInMilliseconds) {
                        w = GET_SETTING(HUD_CROSSHAIR_CROSS).w;
                        h = GET_SETTING(HUD_CROSSHAIR_CROSS).h;

                        CRGBA crossCol = HudColourNew.GetRGB(HUD_COLOUR_WHITE, 255);

                        const int timeremaining = static_cast<int>(nTargettedEntityDeathTime - CTimer::m_snTimeInMilliseconds);

                        if (nTargettedEntityDeathTime < CTimer::m_snTimeInMilliseconds + 400)
                            crossCol = GET_SETTING(HUD_CROSSHAIR_CROSS).col;

                        // VHUD_HUDNEW_V95_JOSE_COMPILE_FIX_MARKER
                        m_bBNWShaderAlphaScale = (static_cast<float>(timeremaining) / 800.0f);
                        COverlayLayer::m_fShaderAlpha = m_bBNWShaderAlphaScale;
                        COverlayLayer::SetEffect(EFFECT_BLACK_N_WHITE_KO);

                        CrosshairsSprites[CROSSHAIR_CROSS]->Draw(CRect(x - SCREEN_COORD(w), y - SCREEN_COORD(h), x + SCREEN_COORD(w), y + SCREEN_COORD(h)), crossCol);
                    }
                }
            }
        }
    }

    if (simpleTargetMode) {
        // Clear again at the end of the V-HUD draw. Some GTA weapon-effect paths update
        // after target calculation, so this prevents the retracted/expanded complex reticle
        // from being visible together with the simple dot.
        CWeaponEffects::ClearCrossHairImmediately(0);
        CWeaponEffects::ClearCrossHairImmediately(1);
    }

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)savedShade);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)savedAlpha);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)savedFilter);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)savedAddr);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)savedSrc);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)savedDest);
}

void CHudNew::DrawPlayerInfo() {
    DrawMoneyCounter();
    DrawAmmo();
}

void CHudNew::DrawMoneyCounter() {
    char str[16];
    CPlayerInfo playa = CWorld::Players[0];

    if (bShowMoney)
        nMoneyFadeAlpha = (int)interpF(nMoneyFadeAlpha, 255, 0.2f * CTimer::ms_fTimeStep);
    else
        nMoneyFadeAlpha = (int)interpF(nMoneyFadeAlpha, 0, 0.2f * CTimer::ms_fTimeStep);

    if (bShowMoneyDifference)
        nMoneyDifferenceFadeAlpha = (int)interpF(nMoneyDifferenceFadeAlpha, 255, 0.2f * CTimer::ms_fTimeStep);
    else
        nMoneyDifferenceFadeAlpha = (int)interpF(nMoneyDifferenceFadeAlpha, 0, 0.2f * CTimer::ms_fTimeStep);

    static float heightLerp = 0.0f;
    heightLerp = interpF(heightLerp, GetShiftOffsetForMoney(), 0.4f * CTimer::ms_fTimeStep);

    CFontNew::SetBackground(false);
    CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
    CFontNew::SetAlignment(CFontNew::ALIGN_RIGHT);
    CFontNew::SetWrapX(SCREEN_COORD(640.0f));
    CFontNew::SetFontStyle(CFontNew::FONT_3);
    CFontNew::SetDropShadow(0.0f);
    CFontNew::SetOutline(SCREEN_MULTIPLIER(2.0f));
    CFontNew::SetDropColor(CRGBA(0, 0, 0, 255));
    CFontNew::SetColor(GET_SETTING(HUD_CASH).col);
    CFontNew::Details.color.a = nMoneyFadeAlpha;
    CFontNew::Details.dropColor.a = nMoneyFadeAlpha;

    CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_CASH).w), SCREEN_MULTIPLIER(GET_SETTING(HUD_CASH).h));

    sprintf_s(str, "$%d", playa.m_nDisplayMoney);
    CFontNew::PrintString(HUD_RIGHT(GET_SETTING(HUD_CASH).x), HUD_Y(GET_SETTING(HUD_CASH).y) + heightLerp, str);

    if (m_nPreviousMoney != playa.m_nMoney) {
        bShowMoney = true;
        bShowMoneyDifference = true;
        nTimeToShowMoney = CTimer::m_snTimeInMilliseconds + 3000;
        nTimeToShowMoneyDifference = CTimer::m_snTimeInMilliseconds + 1500;
        m_nDiffMoney = (playa.m_nMoney - m_nPreviousMoney);
    }

    if (m_nDiffMoney > 0) {
        sprintf_s(str, "+$%d", ABS(m_nDiffMoney));
        CFontNew::SetColor(HudColourNew.GetRGB(HUD_COLOUR_GREEN, 255));
    }
    else if (m_nDiffMoney < 0) {
        sprintf_s(str, "-$%d", ABS(m_nDiffMoney));
        CFontNew::SetColor(HudColourNew.GetRGB(HUD_COLOUR_RED, 255));
    }

    CFontNew::Details.color.a = nMoneyDifferenceFadeAlpha;
    CFontNew::Details.dropColor.a = nMoneyDifferenceFadeAlpha;

    CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_CASH).w * 0.86f), SCREEN_MULTIPLIER(GET_SETTING(HUD_CASH).h * 0.86f));
    CFontNew::PrintString(HUD_RIGHT(GET_SETTING(HUD_CASH).x), HUD_Y(GET_SETTING(HUD_CASH).y + 2.0f) + CFontNew::GetHeightScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_CASH).h)) + heightLerp, str);

    if (nTimeToShowMoneyDifference < CTimer::m_snTimeInMilliseconds || m_nDiffMoney == 0)
        bShowMoneyDifference = false;

    if (nTimeToShowMoney < CTimer::m_snTimeInMilliseconds)
        bShowMoney = false;

    m_nPreviousMoney = playa.m_nMoney;
}

void CHudNew::DrawAmmo() {
    CPed* playa = FindPlayerPed(0);
    int slot = playa->m_nSelectedWepSlot;
    int weaponType = playa->m_aWeapons[slot].m_eWeaponType;
    int totalAmmo = playa->m_aWeapons[slot].m_nAmmoTotal;
    int ammoInClip = playa->m_aWeapons[slot].m_nAmmoInClip;
    int maxAmmoInClip = CWeaponInfo::GetWeaponInfo(playa->m_aWeapons[slot].m_eWeaponType, playa->GetWeaponSkill())->m_nAmmoClip;
    int ammo, clip;
    char str_ammo[16], str_clip[16];

    if (maxAmmoInClip <= 1 || maxAmmoInClip >= 1000) {
        sprintf(str_ammo, "%d", totalAmmo);
        strcpy(str_clip, "");
    }
    else {
        if (weaponType == WEAPONTYPE_FTHROWER) {
            unsigned int total = 9999;
            if ((totalAmmo - ammoInClip) / 10 <= 9999)
                total = (totalAmmo - ammoInClip) / 10;
            sprintf(str_ammo, "%d", total);
            sprintf(str_clip, "%d", ammoInClip / 10);
        }
        else {
            unsigned int total = totalAmmo - ammoInClip;
            if (totalAmmo - ammoInClip > 9999) {
                strcpy(str_ammo, "-");
                strcpy(str_clip, "-");
            }
            else {
                sprintf(str_ammo, "%d", total);
                sprintf(str_clip, "%d", ammoInClip);
            }
        }
    }

    if (bShowAmmo)
        nAmmoFadeAlpha = (int)interpF(nAmmoFadeAlpha, 255, 0.2f * CTimer::ms_fTimeStep);
    else
        nAmmoFadeAlpha = (int)interpF(nAmmoFadeAlpha, 0, 0.2f * CTimer::ms_fTimeStep);

    static int previousTotalAmmo;
    static int previousAmmoInClip;
    if (previousTotalAmmo != (totalAmmo - ammoInClip) || previousAmmoInClip != ammoInClip) {
        bShowAmmo = true;
        nTimeToShowAmmoDifference = CTimer::m_snTimeInMilliseconds + 8000;
    }

    CFontNew::SetBackground(false);
    CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
    CFontNew::SetWrapX(SCREEN_WIDTH);
    CFontNew::SetClipX(SCREEN_WIDTH);
    CFontNew::SetFontStyle(CFontNew::FONT_3);
    CFontNew::SetAlignment(CFontNew::ALIGN_RIGHT);
    CFontNew::SetDropShadow(0.0f);
    CFontNew::SetOutline(SCREEN_MULTIPLIER(2.0f));
    CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_AMMO).w), SCREEN_MULTIPLIER(GET_SETTING(HUD_AMMO).h));

    CFontNew::SetDropColor(CRGBA(0, 0, 0, nAmmoFadeAlpha));

    static float heightLerp = 0.0f;
    heightLerp = interpF(heightLerp, GetShiftOffsetForAmmo(), 0.4f * CTimer::ms_fTimeStep);

    if (CDarkel::FrenzyOnGoing()
        || weaponType == WEAPONTYPE_UNARMED
        || weaponType == WEAPONTYPE_DETONATOR
        || weaponType >= WEAPONTYPE_DILDO1 && weaponType < WEAPONTYPE_GRENADE
        || weaponType == WEAPONTYPE_PARACHUTE
        || CWeaponInfo::GetWeaponInfo((eWeaponType)weaponType, 1)->m_nWeaponFire == 5
        || CWeaponInfo::GetWeaponInfo((eWeaponType)weaponType, 1)->m_nSlot <= 1) {
        nTimeToShowAmmoDifference = 0;
        bShowAmmo = false;
    }
    else {
        CFontNew::SetColor(HudColourNew.GetRGB(HUD_COLOUR_WHITE, nAmmoFadeAlpha));
        CFontNew::PrintString(HUD_RIGHT(GET_SETTING(HUD_AMMO).x + 6.0f) - CFontNew::GetStringWidth(str_clip, false), HUD_Y(GET_SETTING(HUD_AMMO).y) + heightLerp, str_ammo);

        CFontNew::SetColor(HudColourNew.GetRGB(HUD_COLOUR_GREY, nAmmoFadeAlpha));
        CFontNew::PrintString(HUD_RIGHT(GET_SETTING(HUD_AMMO).x), HUD_Y(GET_SETTING(HUD_AMMO).y) + heightLerp, str_clip);
    }

    if (nTimeToShowAmmoDifference < CTimer::m_snTimeInMilliseconds)
        bShowAmmo = false;

    previousTotalAmmo = (totalAmmo - ammoInClip);
    previousAmmoInClip = ammoInClip;
}

void CHudNew::DrawSimpleRect(CRect const& rect, CRGBA const& col) {
    unsigned int savedShade;
    unsigned int savedAlpha;
    unsigned int savedFilter;
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &savedShade);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &savedAlpha);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &savedFilter);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERMIPLINEAR);

    CSprite2d::DrawRect(rect, col);

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)savedShade);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)savedAlpha);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)savedFilter);
}

void CHudNew::DrawSimpleRectGrad(CRect const& rect, CRGBA const& col) {
    unsigned int savedShade;
    unsigned int savedAlpha;
    unsigned int savedFilter;
    unsigned int savedAddr;
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &savedShade);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &savedAlpha);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &savedFilter);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERMIPLINEAR);
    RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS, &savedAddr);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);


    CSprite2d::SetVertices(rect.left, rect.top, rect.right, rect.top,
        rect.left, rect.bottom, rect.right, rect.bottom, col, col, col, col);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(MenuNew.MiscSprites[MISC_RECTGRAD]->m_pTexture));
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, CSprite2d::maVertices, 4);

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)savedShade);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)savedAlpha);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)savedFilter);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)savedAddr);
}

void CHudNew::DrawSimpleRectGradInverted(CRect const& rect, CRGBA const& col) {
    unsigned int savedShade;
    unsigned int savedAlpha;
    unsigned int savedFilter;
    unsigned int savedAddr;
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &savedShade);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &savedAlpha);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &savedFilter);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERMIPLINEAR);
    RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS, &savedAddr);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);

    CSprite2d::SetVertices(rect.right, rect.top, rect.left, rect.top,
        rect.right, rect.bottom, rect.left, rect.bottom, col, col, col, col);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(MenuNew.MiscSprites[MISC_RECTGRAD]->m_pTexture));
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, CSprite2d::maVertices, 4);

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)savedShade);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)savedAlpha);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)savedFilter);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)savedAddr);
}

void CHudNew::DrawSimpleRectGradCentered(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, CRGBA col) {
    unsigned int savedShade;
    unsigned int savedAlpha;
    unsigned int savedFilter;
    unsigned int savedAddr;
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &savedShade);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &savedAlpha);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &savedFilter);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERMIPLINEAR);
    RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS, &savedAddr);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);

    CSprite2d::SetVertices(x1, y1, x2, y2, x3, y3, x4, y4, col, col, col, col);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(MenuNew.MiscSprites[MISC_RECTGRADCENTERED]->m_pTexture));
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, CSprite2d::maVertices, 4);

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)savedShade);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)savedAlpha);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)savedFilter);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)savedAddr);
}

void CHudNew::CheckPlayerPortrait(int id) {
    CPed* playa = FindPlayerPed(id);
    char name[64];
    char col[64];
    char mask[64];

    if (id == CWorld::PlayerInFocus)
        sprintf(col, "%s%d_color", "colors\\player", id + 1);
    else
        sprintf(col, "%s", "colors\\default_color");

    sprintf(mask, "%s%d_mask", "masks\\player", id + 1);

    if (playa) {
        if (previousModelIndex[id] != playa->m_nModelIndex) {
            if (PlayerPortrait[id][0]) {
                PlayerPortrait[id][0]->Delete();
            }
            if (PlayerPortrait[id][1]) {
                PlayerPortrait[id][1]->Delete();
            }

            previousModelIndex[id] = playa->m_nModelIndex;
        }

        if (playa->m_nModelIndex < MODEL_CUTOBJ14 && faststrcmp(PedNameList[playa->m_nModelIndex], "unknown")) {
            if (PlayerPortrait[id][0] && PlayerPortrait[id][0]->m_pTexture == NULL) {
                sprintf(name, "%s%s", "portraits\\", PedNameList[playa->m_nModelIndex]);
                PlayerPortrait[id][0]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\stats"), name, mask, col);
            }
            if (PlayerPortrait[id][1] && PlayerPortrait[id][1]->m_pTexture == NULL) {
                sprintf(name, "%s%s", "portraits\\", PedNameList[playa->m_nModelIndex]);
                PlayerPortrait[id][1]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\stats"), name);
            }
        }
    }

    if (PlayerPortrait[id][0] && PlayerPortrait[id][0]->m_pTexture == NULL)
        PlayerPortrait[id][0]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\stats"), "portraits\\unknown", mask, col);

    if (PlayerPortrait[id][1] && PlayerPortrait[id][1]->m_pTexture == NULL)
        PlayerPortrait[id][1]->m_pTexture = CTextureMgr::LoadPNGTextureCB(PLUGIN_PATH("VHud\\stats"), "portraits\\unknown");
}

void CHudNew::DrawPlayerPortrait(int id, float x, float y, float w, float h) {
    float _x = x + 11.5f;
    float _y = y - 33.25f;
    float _w = w * 0.66f;
    float _h = h * 0.66f;

    CheckPlayerPortrait(id);

    float scale = 0.353f;
    if (PlayerPortrait[id] && PlayerPortrait[id][0]->m_pTexture) {
        switch (id) {
        case 0:
            PlayerPortrait[id][0]->Draw(HUD_RIGHT(_x + (24.0f * scale)), HUD_BOTTOM(_y), SCREEN_COORD(_w), SCREEN_COORD(_h), CRGBA(255, 255, 255, id == CWorld::PlayerInFocus ? 235 : 100));
            break;
        case 1:
            PlayerPortrait[id][0]->Draw(HUD_RIGHT(_x - (_w * scale)), HUD_BOTTOM(_y + (_h * scale)), SCREEN_COORD(_w), SCREEN_COORD(_h), CRGBA(255, 255, 255, id == CWorld::PlayerInFocus ? 235 : 100));
            break;
        case 2:
            PlayerPortrait[id][0]->Draw(HUD_RIGHT(_x - (24.0f * scale) - ((_w * scale) * 2.0f)), HUD_BOTTOM(_y), SCREEN_COORD(_w), SCREEN_COORD(_h), CRGBA(255, 255, 255, id == CWorld::PlayerInFocus ? 235 : 100));
            break;
        case 3:
            PlayerPortrait[id][0]->Draw(HUD_RIGHT(_x - (_w * scale)), HUD_BOTTOM(_y - (_h * scale)), SCREEN_COORD(_w), SCREEN_COORD(_h), CRGBA(255, 255, 255, id == CWorld::PlayerInFocus ? 235 : 100));
            break;
        }
    }

    if (id == CWorld::PlayerInFocus) {
        switch (id) {
        case 0:
            StatsSprites[PLRSTAT_PLAYER1_ACTIVE]->Draw(HUD_RIGHT(x), HUD_BOTTOM(y), SCREEN_COORD(64.0f * 0.75f), SCREEN_COORD(h), HudColourNew.GetRGB(VHud::Settings.UIMainColor, 255));
            break;
        case 1:
            StatsSprites[PLRSTAT_PLAYER2_ACTIVE]->Draw(HUD_RIGHT(x), HUD_BOTTOM(y), SCREEN_COORD(w), SCREEN_COORD(64.0f * 0.75f), HudColourNew.GetRGB(VHud::Settings.UIMainColor, 255));
            break;
        case 2:
            StatsSprites[PLRSTAT_PLAYER3_ACTIVE]->Draw(HUD_RIGHT(x - w + (64.0f * 0.75f)), HUD_BOTTOM(y), SCREEN_COORD(64.0f * 0.75f), SCREEN_COORD(h), HudColourNew.GetRGB(VHud::Settings.UIMainColor, 255));
            break;
        case 3:
            StatsSprites[PLRSTAT_PLAYER4_ACTIVE]->Draw(HUD_RIGHT(x), HUD_BOTTOM(y - h + (64.0f * 0.75f)), SCREEN_COORD(w), SCREEN_COORD(64.0f * 0.75f), HudColourNew.GetRGB(VHud::Settings.UIMainColor, 255));
            break;
        }
    }
}

void CHudNew::DrawStats() {
    // VHUD_HUDNEW_V101_ALT_STATS_SLOWMO_RESTORE_FIX_MARKER
    CPed* playa = FindPlayerPed(-1);

    static float prevTimeScale = 1.0f;
    static bool bJustClosed = false;
    static bool bCapturedTimeScale = false;

    if (CPadNew::GetPad(0)->GetShowPlayerInfo(500)
        && !IsAimingWeapon()
        && !CMenuPanels::bActive
        && !CHudNew::m_bShowWastedBusted
        && !CHudNew::m_bShowSuccessFailed) {
        if (!CHud::bDrawingVitalStats) {
            // Capture only once, before applying the stats slow motion.
            // Capturing every frame stores 0.25 as the previous value and makes the
            // game stay in slow motion after LALT is released.
            prevTimeScale = CTimer::ms_fTimeScale;
            if (prevTimeScale <= 0.0f || prevTimeScale > 10.0f)
                prevTimeScale = 1.0f;
            bCapturedTimeScale = true;

            Audio.PlayChunk(CHUNK_WHEEL_OPEN_CLOSE, 1.0f);

            Audio.SetLoop(true);
            Audio.PlayChunk(CHUNK_STATS_BACKGROUND, 1.0f);
            Audio.SetLoop(false);
        }

        CHud::bDrawingVitalStats = true;
    }
    else {
        if (CHud::bDrawingVitalStats) {
            bJustClosed = true;
            Audio.PlayChunk(CHUNK_WHEEL_OPEN_CLOSE, 1.0f);
            Audio.StopChunk(CHUNK_STATS_BACKGROUND);
        }

        CHud::bDrawingVitalStats = false;
    }

    if (CHud::bDrawingVitalStats) {
        COverlayLayer::SetEffect(EFFECT_BLUR_COLOR);
        bShowMoney = true;
        nTimeToShowMoney = CTimer::m_snTimeInMilliseconds + 50;
        CTimer::ms_fTimeScale = 0.25f;

        if (!playa)
            return;

        float x = GET_SETTING(HUD_VITAL_STATS).x;
        float y = GET_SETTING(HUD_VITAL_STATS).y;
        float w = GET_SETTING(HUD_VITAL_STATS).w;
        float h = GET_SETTING(HUD_VITAL_STATS).h;
        CRGBA col = GET_SETTING(HUD_VITAL_STATS).col;

        DrawSimpleRect(CRect(HUD_RIGHT(x), HUD_BOTTOM(y), HUD_RIGHT(x) + SCREEN_COORD(w), HUD_BOTTOM(y) + SCREEN_COORD(h)), col);

        CFontNew::SetBackground(false);
        CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
        CFontNew::SetWrapX(SCREEN_WIDTH);
        CFontNew::SetClipX(SCREEN_WIDTH);
        CFontNew::SetFontStyle(CFontNew::FONT_4);
        CFontNew::SetAlignment(CFontNew::ALIGN_LEFT);
        CFontNew::SetDropColor(CRGBA(0, 0, 0, 255));
        CFontNew::SetColor(HudColourNew.GetRGB(HUD_COLOUR_WHITE, 255));
        CFontNew::SetDropShadow(0.0f);
        CFontNew::SetOutline(0.0f);
        CFontNew::SetScale(SCREEN_MULTIPLIER(0.52f), SCREEN_MULTIPLIER(1.24f));

        int wepType = playa->m_aWeapons[playa->m_nSelectedWepSlot].m_eWeaponType;
        if (wepType == WEAPONTYPE_TEC9) {
            wepType = WEAPONTYPE_MICRO_UZI;
        }

        int wep_stat_id = wepType < WEAPONTYPE_PISTOL || wepType > WEAPONTYPE_TEC9 ? -1 : wepType <= WEAPONTYPE_M4 ? wepType - WEAPONTYPE_PISTOL + STAT_PISTOL_SKILL : STAT_MACHINE_PISTOL_SKILL;

        unsigned short stat[] = {
            64,
            22,
            wep_stat_id,
            23,
            21,
            25,
            81,
            225,
        };

        float spacing = 0.0f;
        for (int i = 0; i < 8; i++) {
            unsigned int savedFilter;
            RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, (void*)&savedFilter);
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);
            DrawProgressBarWithSprite(StatsSprites[PLRSTAT_PROGRESS_BAR], HUD_RIGHT((x - 12.0f)), HUD_BOTTOM(spacing + (y - 34.0f)), SCREEN_COORD(164.0f), SCREEN_COORD(8.0f), CStats::GetStatValue(stat[i]) / 1000, HudColourNew.GetRGB(VHud::Settings.UIMainColor, 255));
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)savedFilter);

            char buff[16];
            sprintf(buff, "STAT_%d", i + 1);
            CFontNew::PrintString(HUD_RIGHT(x - 12.0f), HUD_BOTTOM(spacing + ((y - 34.0f) + 28.0f)), TextNew.GetText(buff).text);
            spacing -= (34.0f + 8.0f);
        }

        // Player
        x = GetSetting(HUD_PLAYER_WHEEL).x;
        y = GetSetting(HUD_PLAYER_WHEEL).y;
        w = GetSetting(HUD_PLAYER_WHEEL).w;
        h = GetSetting(HUD_PLAYER_WHEEL).h;
        col = GetSetting(HUD_PLAYER_WHEEL).col;

        StatsSprites[PLRSTAT_WHEEL]->Draw(HUD_RIGHT(x), HUD_BOTTOM(y), SCREEN_COORD(w), SCREEN_COORD(h), col);

        for (int i = 0; i < 4; i++)
            DrawPlayerPortrait(i, x, y, w, h);
    }
    else {
        if (bJustClosed) {
            CTimer::ms_fTimeScale = bCapturedTimeScale ? prevTimeScale : 1.0f;
            bCapturedTimeScale = false;
            bJustClosed = false;
        }
    }
}

float CHudNew::GetShiftOffsetForMoney() {
    float y = 0.0f;

    if (FindPlayerWanted(-1)->m_nWantedLevel > 0)
        y += SCREEN_COORD(2.0f) + SCREEN_COORD(GET_SETTING(HUD_WANTED_STARS).h);

    return y;
}

float CHudNew::GetShiftOffsetForAmmo() {
    float y = 0.0f;

    if (FindPlayerWanted(-1)->m_nWantedLevel > 0)
        y += SCREEN_COORD(2.0f) + SCREEN_COORD(GET_SETTING(HUD_WANTED_STARS).h);

    if (CHudNew::IsMoneyCounterDisplaying())
        y += SCREEN_COORD(2.0f) + CFontNew::GetHeightScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_CASH).h));

    if (CHudNew::IsMoneyDifferenceDisplaying())
        y += SCREEN_COORD(2.0f) + CFontNew::GetHeightScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_CASH).h));

    return y;
}

void CHudNew::DrawWanted() {
    if (FindPlayerWanted(-1)->m_nWantedLevel < 1)
        return;

    float x = GET_SETTING(HUD_WANTED_STARS).x;
    float y = GET_SETTING(HUD_WANTED_STARS).y;
    float w = GET_SETTING(HUD_WANTED_STARS).w;
    float h = GET_SETTING(HUD_WANTED_STARS).h;
    float spacing = 0.0f;

    for (int i = 0; i < FindPlayerWanted(-1)->MaximumWantedLevel; i++) {
        WantedSprites[WANTED_STAR_1]->Draw(HUD_RIGHT(x + w + spacing), HUD_Y(y), SCREEN_COORD(w), SCREEN_COORD(h), CRGBA(255, 255, 255, 255));

        CRGBA c = GET_SETTING(HUD_WANTED_STARS).col;
        if (FindPlayerWanted(-1)->m_nWantedLevel > i) {
            if (FindPlayerWanted(-1)->m_nLastTimeWantedLevelChanged + 2000 > CTimer::m_snTimeInMilliseconds || !CRadarNew::m_bCopPursuit)
                c = CTimer::m_snTimeInMilliseconds % (600) < 300 ? c : CRGBA(c.r * 0.5f, c.g * 0.5f, c.b * 0.5f, c.a);

            WantedSprites[WANTED_STAR_2]->Draw(HUD_RIGHT(x + w + spacing), HUD_Y(y), SCREEN_COORD(w), SCREEN_COORD(h), c);
        }
        spacing += w - 2.0f;
    }
}

void CHudNew::DrawVehicleName() {
    if (CHud::m_pVehicleName) {
        int state = CHud::m_VehicleState;
        char* last = CHud::m_pLastVehicleName;
        float alpha = 0.0f;

        if (CHud::m_pVehicleName != CHud::m_pLastVehicleName) {
            if (CHud::m_VehicleState) {
                if (CHud::m_VehicleState > 0 && CHud::m_VehicleState <= 4) {
                    state = 4;
                    CHud::m_VehicleState = 4;
                    CHud::m_VehicleNameTimer = 0;
                }
            }
            else {
                state = 2;
                CHud::m_VehicleState = 2;
                CHud::m_VehicleNameTimer = 0;
                CHud::m_VehicleFadeTimer = 0;
                CHud::m_pVehicleNameToPrint = CHud::m_pVehicleName;
                if (CHud::m_ZoneState == 1 || CHud::m_ZoneState == 2)
                    CHud::m_ZoneState = 3;
            }
            last = CHud::m_pVehicleName;
            CHud::m_pLastVehicleName = CHud::m_pVehicleName;
        }

        if (state) {
            switch (state) {
            case 1:
                if (CHud::m_VehicleNameTimer > 6000) {
                    CHud::m_VehicleFadeTimer = 1000;
                    CHud::m_VehicleState = 3;
                }

                alpha = 255.0f;
                CHud::m_VehicleFadeTimer = 1000;
                break;
            case 2:
                CHud::m_VehicleFadeTimer += CTimer::ms_fTimeStep * 0.02f * 1000.0f;
                if (CHud::m_VehicleFadeTimer > 1000) {
                    CHud::m_VehicleState = 1;
                    CHud::m_VehicleFadeTimer = 1000;
                }
                alpha = CHud::m_VehicleFadeTimer * 0.001f * 255.0f;
                break;
            case 3:
                CHud::m_VehicleFadeTimer += CTimer::ms_fTimeStep * 0.02f * -1000.0f;
                if (CHud::m_VehicleFadeTimer < 0) {
                    CHud::m_VehicleState = 0;
                    CHud::m_VehicleFadeTimer = 0;
                }
                alpha = CHud::m_VehicleFadeTimer * 0.001f * 255.0f;
                break;
            case 4:
                CHud::m_VehicleFadeTimer += CTimer::ms_fTimeStep * 0.02f * -1000.0f;
                if (CHud::m_VehicleFadeTimer < 0) {
                    CHud::m_VehicleFadeTimer = 0;
                    CHud::m_VehicleState = 2;
                    CHud::m_pVehicleNameToPrint = last;
                }
                alpha = CHud::m_VehicleFadeTimer * 0.001f * 255.0f;
                break;
            default:
                break;

            }

            CHud::m_VehicleNameTimer += CTimer::ms_fTimeStep * 0.02f * 1000.0f;

            char* textClass[] = {
                "NORMAL",
                "POORFAM",
                "RICHFAM",
                "EXECUTI",
                "WORKER",
                "BIG",
                "SERVICE",
                "MOPED",
                "MOTORBI",
                "LEISURE",
                "WORKERB",
                "BICYCLE",
                "IGNORE",
            };

            if (CHud::m_pVehicleNameToPrint) {
                char vehicleName[512];
                strcpy(vehicleName, CHud::m_pVehicleNameToPrint);

                if (FindPlayerVehicle(0, true)) {
                    unsigned char vehClass = ((CVehicleModelInfo*)(CModelInfo::GetModelInfo(FindPlayerVehicle(0, true)->m_nModelIndex)))->m_nVehicleClass;
                    if (vehClass == -1 || vehClass > 12)
                        vehClass = 12;

                    const char* c = TextNew.GetText(textClass[vehClass]).text;

                    if (c)
                        sprintf(vehicleName, "%s, %s", CHud::m_pVehicleNameToPrint, c);
                }

                CFontNew::SetBackground(false);
                CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
                CFontNew::SetAlignment(CFontNew::ALIGN_RIGHT);
                CFontNew::SetWrapX(SCREEN_COORD(640.0f));
                CFontNew::SetFontStyle(CFontNew::FONT_2);
                CFontNew::SetOutline(0.0f);
                CFontNew::SetDropShadow(SCREEN_MULTIPLIER(2.0f));
                CFontNew::SetDropColor(CRGBA(0, 0, 0, alpha));

                CRGBA col = GET_SETTING(HUD_VEHICLE_NAME).col;
                CFontNew::SetColor(CRGBA(col.r, col.g, col.b, alpha));
                CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_VEHICLE_NAME).w), SCREEN_MULTIPLIER(GET_SETTING(HUD_VEHICLE_NAME).h));
                CFontNew::PrintString(HUD_RIGHT(GET_SETTING(HUD_VEHICLE_NAME).x), HUD_BOTTOM(GET_SETTING(HUD_VEHICLE_NAME).y), vehicleName);
            }
        }
    }
    else {
        CHud::m_pLastVehicleName = NULL;
        CHud::m_VehicleState = 0;
        CHud::m_VehicleFadeTimer = 0;
        CHud::m_VehicleNameTimer = 0;
    }
}

void CHudNew::DrawMissionTimers() {
    if ((!CHud::m_BigMessage[4][0] || CHud::bScriptForceDisplayWithCounters) && !CGarages::MessageIDString[0]) {
        if (CUserDisplay::OnscnTimer.m_bDisplay) {
            float x = HUD_RIGHT(GET_SETTING(HUD_MISSION_TIMERS).x);
            float y = HUD_BOTTOM(GET_SETTING(HUD_MISSION_TIMERS).y);
            float spacing = SCREEN_COORD(42.0f);
            float w, h, p = 0.0f;
            bool barChart[5] = {};

            CFontNew::SetBackground(false);
            CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
            CFontNew::SetAlignment(CFontNew::ALIGN_RIGHT);
            CFontNew::SetWrapX(SCREEN_COORD(940.0f));
            CFontNew::SetFontStyle(CFontNew::FONT_1);
            CFontNew::SetDropShadow(0.0f);
            CFontNew::SetOutline(0.0f);
            CFontNew::SetDropColor(CRGBA(0, 0, 0, 255));
            CRGBA col = GET_SETTING(HUD_MISSION_TIMERS).col;
            CFontNew::SetColor(CRGBA(col.r, col.g, col.b, 255));
            CFontNew::SetScale(SCREEN_MULTIPLIER(0.6f), SCREEN_MULTIPLIER(1.2f));

            if (CUserDisplay::OnscnTimer.m_Clock.m_bEnabled) {
                MissionTimersString[nTimersCount][0] = CUserDisplay::OnscnTimer.m_Clock.m_szDisplayedText;
                MissionTimersString[nTimersCount][1] = TheText.Get(CUserDisplay::OnscnTimer.m_Clock.m_szDescriptionTextKey);
                barChart[nTimersCount] = false;
                nTimersCount++;
            }

            for (int i = 0; i < 4; i++) {
                if (!CUserDisplay::OnscnTimer.m_aCounters[i].m_bEnabled)
                    continue;

                if (CUserDisplay::OnscnTimer.m_aCounters[i].m_nType == 1)
                    barChart[nTimersCount] = true;
                else
                    barChart[nTimersCount] = false;

                MissionTimersString[nTimersCount][0] = CUserDisplay::OnscnTimer.m_aCounters[i].m_szDisplayedText;
                MissionTimersString[nTimersCount][1] = TheText.Get(CUserDisplay::OnscnTimer.m_aCounters[i].m_szDescriptionTextKey);
                nTimersCount++;
            }

            for (int i = 0; i < nTimersCount; i++) {
                if (!MissionTimersString[i][0] && !MissionTimersString[i][1])
                    continue;

                float rectHeight = SCREEN_COORD(GET_SETTING(HUD_MISSION_TIMERS).h);
                float rectWidth = SCREEN_COORD(GET_SETTING(HUD_MISSION_TIMERS).w);

                CHudNew::DrawSimpleRectGradInverted(CRect(x - rectWidth, y, x, y - rectHeight), CRGBA(0, 0, 0, GET_SETTING(HUD_MISSION_TIMERS).col.a));

                if (MissionTimersString[i][0]) {
                    if (barChart[i]) {
                        w = SCREEN_COORD(156.0f);
                        h = SCREEN_COORD(10.0f);
                        p = ((float)(atoi(MissionTimersString[i][0]))) * 0.01f;
                        DrawProgressBar((x + SCREEN_COORD(-10.0f)) - w, y - ((h * 0.5f) + (rectHeight * 0.52f)), w, h, p, HudColourNew.GetRGB(VHud::Settings.UIMainColor, 255));
                    }
                    else {
                        w = CFontNew::GetStringWidth(MissionTimersString[i][0], true);
                        CFontNew::PrintString(x + SCREEN_COORD(-10.0f), y + SCREEN_COORD(-34.0f), MissionTimersString[i][0]);
                    }

                    w += SCREEN_COORD(24.0f);
                }

                if (MissionTimersString[i][1]) {
                    CFontNew::SetUpperCase(true);
                    CFontNew::PrintString((x + SCREEN_COORD(-10.0f)) - w, y + SCREEN_COORD(-34.0f), MissionTimersString[i][1]);
                    CFontNew::SetUpperCase(false);
                }

                MissionTimersString[i][0] = NULL;
                MissionTimersString[i][1] = NULL;
                barChart[i] = false;
                y -= spacing;
            }

            nTimersCount = 0;
        }
    }
}

void CHudNew::DrawRadar() {
    if (CEntryExitManager::ms_exitEnterState != 1
        && CEntryExitManager::ms_exitEnterState != 2
        && (CHud::m_ItemToFlash != 8 || CTimer::m_FrameCounter & 8)) {
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
        RwRenderStateSet(rwRENDERSTATETEXTUREPERSPECTIVE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEARMIPLINEAR);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEBORDERCOLOR, (void*)RWRGBALONG(0, 0, 0, 255));
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEFOGTYPE, (void*)rwFOGTYPELINEAR);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

        CRadarNew::DrawMap();

        CRadarNew::DrawRadarRectangle();
        CRadarNew::DrawBlips();

        CGPS::DrawDistanceFromWaypoint();

        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
    }
}

void CHudNew::DrawTripSkip() {
    ShowTripSkipMessage = true;
    SetHelpMessage("FEC_TSK", false, false, false);
}

void CHudNew::DrawScriptText(char priority) {
    CHud::DrawScriptText(priority);
}

// VHUD_HUDNEW_V93_JOSE_0945_GXT_LATIN_RENDER_MARKER
void CHudNew::DrawSubtitles() {
    if (CHud::m_Message[0]) {
        CFontNew::SetBackground(false);
        CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
        CFontNew::SetAlignment(CFontNew::ALIGN_CENTER);
        CFontNew::SetWrapX(SCREEN_COORD(940.0f));
        CFontNew::SetFontStyle(CFontNew::FONT_1);
        CFontNew::SetDropShadow(SCREEN_MULTIPLIER(2.0f));
        CFontNew::SetOutline(0.0f);
        CFontNew::SetDropColor(CRGBA(0, 0, 0, 255));
        CFontNew::SetColor(GET_SETTING(HUD_SUBTITLES).col);
        CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_SUBTITLES).w), SCREEN_MULTIPLIER(GET_SETTING(HUD_SUBTITLES).h));

        auto subtitleText = VHud::ConvertCharStreamToUTFString(CHud::m_Message);
        CFontNew::PrintStringFromBottom(SCREEN_COORD_CENTER_LEFT(GET_SETTING(HUD_SUBTITLES).x), HUD_BOTTOM(GET_SETTING(HUD_SUBTITLES).y), subtitleText.c_str());
    }
}

void CHudNew::DrawHelpText() {
    if (CHud::m_pHelpMessage[0]) {
        if (!CMessages::StringCompare(CHud::m_pHelpMessage, CHud::m_pLastHelpMessage, 400)) {
            switch (CHud::m_nHelpMessageState) {
            case 0:
                CHud::m_nHelpMessageState = 2;
                CHud::m_nHelpMessageTimer = 0;
                CHud::m_nHelpMessageFadeTimer = 0;
                CMessages::StringCopy(CHud::m_pHelpMessageToPrint, CHud::m_pHelpMessage, 400);

                CHud::m_fHelpMessageTime = CMessages::GetStringLength(CHud::m_pHelpMessage) / 20.0f + 3.0f;
                break;
            case 1:
            case 2:
            case 3:
            case 4:
                CHud::m_nHelpMessageState = 4;
                CHud::m_nHelpMessageTimer = 5;
                break;
            default:
                break;
            }
            CMessages::StringCopy(CHud::m_pLastHelpMessage, CHud::m_pHelpMessage, 400);
        }

        float alpha = 255.0f;

        if (CHud::m_nHelpMessageState) {
            switch (CHud::m_nHelpMessageState) {
            case 1:
                alpha = 255.0;
                CHud::m_nHelpMessageFadeTimer = 600;
                if (!CHud::m_bHelpMessagePermanent) {
                    if (CHud::m_nHelpMessageTimer > CHud::m_fHelpMessageTime * 1000.0f || CHud::m_bHelpMessageQuick && CHud::m_nHelpMessageTimer > 3000) {
                        CHud::m_nHelpMessageState = 3;
                        CHud::m_nHelpMessageFadeTimer = 600;
                    }
                }
                break;
            case 2:
                if (!TheCamera.m_bWideScreenOn) {
                    CHud::m_nHelpMessageFadeTimer += 2 * (CTimer::ms_fTimeStep / 50.0f * 1000.0f);
                    if (CHud::m_nHelpMessageFadeTimer > 0) {
                        CHud::m_nHelpMessageFadeTimer = 0;
                        CHud::m_nHelpMessageState = 1;
                    }
                    alpha = CHud::m_nHelpMessageFadeTimer / 1000.0f * 255.0f;
                }
                break;
            case 3:
                CHud::m_nHelpMessageFadeTimer -= 2 * (CTimer::ms_fTimeStep / 50.0f * 1000.0f);
                if (CHud::m_nHelpMessageFadeTimer < 0 || TheCamera.m_bWideScreenOn) {
                    CHud::m_nHelpMessageFadeTimer = 0;
                    CHud::m_nHelpMessageState = 0;
                }
                alpha = CHud::m_nHelpMessageFadeTimer / 1000.0f * 255.0f;
                break;
            case 4:
                CHud::m_nHelpMessageFadeTimer -= 2 * (CTimer::ms_fTimeStep / 50.0f * 1000.0f);
                if (CHud::m_nHelpMessageFadeTimer < 0) {
                    CHud::m_nHelpMessageFadeTimer = 0;
                    CHud::m_nHelpMessageState = 2;
                    CMessages::StringCopy(CHud::m_pHelpMessageToPrint, CHud::m_pLastHelpMessage, 400);
                }
                alpha = CHud::m_nHelpMessageFadeTimer / 1000.0f * 255.0f;
                break;
            default:
                break;
            }

            if (!CCutsceneMgr::ms_running) {
                CHud::m_nHelpMessageTimer += CTimer::ms_fTimeStep / 50.0f * 1000.0f;

                CFontNew::SetFontStyle(CFontNew::FONT_1);
                CFontNew::SetScale(SCREEN_MULTIPLIER(0.6f), SCREEN_MULTIPLIER(1.2f));
                if (CFontNew::GetStringWidth(CHud::m_pHelpMessageToPrint, true) < SCREEN_COORD(200.0f)) {//(!CHud::m_nHelpMessageStatId) {
                    PrintSmallHelpText(alpha);
                }
                else {
                    PrintBigHelpText(alpha);
                }
            }
        }
    }
    else {
        CHud::m_nHelpMessageState = 0;
    }
}

void CHudNew::PrintSmallHelpText(int alpha) {
    CRGBA c = GET_SETTING(HUD_HELP_BOX_SMALL_BORDER).col;

    CFontNew::SetBackground(false);
    CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
    CFontNew::SetBackgroundBorder(CRect(0.0f, 0.0f, 0.0f, 0.0f));
    CFontNew::SetAlignment(CFontNew::ALIGN_LEFT);
    CFontNew::SetFontStyle(CFontNew::FONT_1);
    CFontNew::SetDropShadow(0.0f);
    CFontNew::SetOutline(0.0f);
    CFontNew::SetDropColor(CRGBA(0, 0, 0, 0));
    CFontNew::SetWrapX(SCREEN_COORD(264.0f));

    char string[256];
    if (CHud::m_nHelpMessageStatId) {
        if (CHud::m_nHelpMessageStatId >= 10) {
            if (CHud::m_nHelpMessageStatId >= 100)
                sprintf(string, "STAT%d", CHud::m_nHelpMessageStatId);
            else
                sprintf(string, "STAT0%d", CHud::m_nHelpMessageStatId);
        }
        else
            sprintf(string, "STAT00%d", CHud::m_nHelpMessageStatId);

        sprintf(string, "%s %c", TheText.Get(string), CHud::m_pHelpMessageToPrint[0]);

        CRect r;
        r.left = HUD_X(96.0f);
        r.top = HUD_BOTTOM(324.0f);
        r.right = r.left + SCREEN_COORD(270.0f);
        r.bottom = r.top + SCREEN_COORD(69.0f);

        DrawSimpleRectGrad(r, c);

        float progress = 0.0f;
        if (CHud::m_nHelpMessageStatId == 336)
            progress = plugin::CallMethodAndReturn<unsigned int, 0x5F6AA0>(0xC09928 + FindPlayerPed(-1)->m_pPlayerData->m_nPlayerGroup * 0x2D4);
        else
            progress = CStats::GetStatValue(CHud::m_nHelpMessageStatId);

        char percentage[16];
        sprintf(percentage, "%d/100", (int)progress / 10);

        c = GET_SETTING(HUD_HELP_BOX_SMALL_TEXT).col;
        CFontNew::SetColor(CRGBA(c.r, c.g, c.b, clamp(alpha, 0, c.a)));
        CFontNew::SetScale(SCREEN_MULTIPLIER(0.58f), SCREEN_MULTIPLIER(1.14f));
        CFontNew::PrintString(HUD_X(96.0f + 62.0f), HUD_BOTTOM(322.0f), string);
        CFontNew::PrintString(HUD_X(96.0f + 62.0f), HUD_BOTTOM(302.0f), percentage);

        CheckPlayerPortrait(CWorld::PlayerInFocus);
        r.left = HUD_X(96.0f);
        r.top = HUD_BOTTOM(324.0f);
        r.right = r.left + SCREEN_COORD(54.0f);
        r.bottom = r.top + SCREEN_COORD(54.0f);
        DrawSimpleRect(r, HudColourNew.GetRGB(HUD_COLOUR_BLACK, 200));
        PlayerPortrait[CWorld::PlayerInFocus][1]->Draw(r, CRGBA(255, 255, 255, 255));
        unsigned int savedFilter;
        RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, (void*)&savedFilter);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);
        DrawProgressBarWithSprite(StatsSprites[PLRSTAT_PROGRESS_BAR], HUD_X(96.0f), r.bottom, SCREEN_COORD(270.0f), SCREEN_COORD(15.0f), progress / 1000, HudColourNew.GetRGB(VHud::Settings.UIMainColor, 255));
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)savedFilter);
    }
    else if (ShowTripSkipMessage) {
        CRect r;
        r.left = HUD_X(96.0f);
        r.top = HUD_BOTTOM(324.0f);
        r.right = r.left + SCREEN_COORD(270.0f);
        r.bottom = r.top + SCREEN_COORD(64.0f);

        DrawSimpleRectGrad(r, c);

        r.left = HUD_X(104.0f);
        r.top = HUD_BOTTOM(324.0f);
        r.right = r.left + SCREEN_COORD(64.0f);
        r.bottom = r.top + SCREEN_COORD(64.0f);
        MenuNew.MiscSprites[MISC_SKIPICON]->Draw(r, CRGBA(255, 255, 255, 255));

        c = GET_SETTING(HUD_HELP_BOX_SMALL_TEXT).col;
        CFontNew::SetColor(CRGBA(c.r, c.g, c.b, clamp(alpha, 0, c.a)));
        CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_HELP_BOX_SMALL_TEXT).w), SCREEN_MULTIPLIER(GET_SETTING(HUD_HELP_BOX_SMALL_TEXT).h));
        CFontNew::PrintString(HUD_X(96.0f + 50.0f), HUD_BOTTOM(324.0f), "TRIP SKIP");
    }
    else {
        CFontNew::SetBackground(true);
        CFontNew::SetGradBackground(true);
        CFontNew::SetBackgroundColor(CRGBA(c.r, c.g, c.b, clamp(alpha, 0, c.a)));
        CHudSetting hb = GET_SETTING(HUD_HELP_BOX_SMALL_BORDER);
        CFontNew::SetBackgroundBorder(CRect(SCREEN_COORD(hb.x), SCREEN_COORD(hb.y), SCREEN_COORD(hb.w), SCREEN_COORD(hb.h)));

        c = GET_SETTING(HUD_HELP_BOX_SMALL_TEXT).col;
        CFontNew::SetColor(CRGBA(c.r, c.g, c.b, clamp(alpha, 0, c.a)));
        CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_HELP_BOX_SMALL_TEXT).w), SCREEN_MULTIPLIER(GET_SETTING(HUD_HELP_BOX_SMALL_TEXT).h));

        auto smallHelpText = VHud::ConvertCharStreamToUTFString(CHud::m_pHelpMessageToPrint);
        CFontNew::PrintStringFromBottom(HUD_X(GET_SETTING(HUD_HELP_BOX_SMALL_TEXT).x), HUD_BOTTOM(GET_SETTING(HUD_HELP_BOX_SMALL_TEXT).y), smallHelpText.c_str());

        CFontNew::SetGradBackground(false);
    }
}

void CHudNew::PrintBigHelpText(int alpha) {
    CRGBA c = GET_SETTING(HUD_HELP_BOX_BORDER).col;
    CFontNew::SetBackground(true);
    CFontNew::SetBackgroundColor(CRGBA(c.r, c.g, c.b, clamp(alpha, 0, c.a)));
    CHudSetting hb = GET_SETTING(HUD_HELP_BOX_BORDER);
    CFontNew::SetBackgroundBorder(CRect(SCREEN_COORD(hb.x), SCREEN_COORD(hb.y), SCREEN_COORD(hb.w), SCREEN_COORD(hb.h)));
    CFontNew::SetAlignment(CFontNew::ALIGN_LEFT);
    CFontNew::SetFontStyle(CFontNew::FONT_1);
    CFontNew::SetDropShadow(0.0f);
    CFontNew::SetOutline(0.0f);
    CFontNew::SetDropColor(CRGBA(0, 0, 0, 0));
    CFontNew::SetWrapX(SCREEN_COORD(421.0f));

    c = GET_SETTING(HUD_HELP_BOX_TEXT).col;
    CFontNew::SetColor(CRGBA(c.r, c.g, c.b, clamp(alpha, 0, c.a)));

    CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_HELP_BOX_TEXT).w), SCREEN_MULTIPLIER(GET_SETTING(HUD_HELP_BOX_TEXT).h));
    auto helpText = VHud::ConvertCharStreamToUTFString(CHud::m_pHelpMessageToPrint);
    CFontNew::PrintString(HUD_X(GET_SETTING(HUD_HELP_BOX_TEXT).x), HUD_Y(GET_SETTING(HUD_HELP_BOX_TEXT).y), helpText.c_str());
}

void CHudNew::DrawOddJobMessage() {
    if (m_bShowSuccessFailed)
        return;

    SetHUDSafeZone(false);

    m_nMiddleTopMessageIdToSet = 0;
    for (int i = 3; i < 7; i++) {
        if (m_BigMessage[i][0]) {
            switch (i) {
            case 4:
                strcpy(m_MiddleTopSubMessage, m_BigMessage[i]);
                break;
            default:
                strcpy(m_MiddleTopMessage[m_nMiddleTopMessageIdToSet], m_BigMessage[i]);
                break;
            }
            m_nMiddleTopMessageIdToSet++;
            m_BigMessage[i][0] = '\0';
        }
    }

    if (CGarages::MessageIDString[0]) {
        if (CGarages::MessageNumberInString2 >= 0) {
            CMessages::InsertNumberInString(TheText.Get(CGarages::MessageIDString), CGarages::MessageNumberInString, CGarages::MessageNumberInString2, -1, -1, -1, -1, gGxtString);
            strcpy(m_MiddleTopMessage[m_nMiddleTopMessageIdToSet], gGxtString);
            m_nMiddleTopMessageIdToSet++;
        }
        else if (CGarages::MessageNumberInString >= 0) {
            CMessages::InsertNumberInString(TheText.Get(CGarages::MessageIDString), CGarages::MessageNumberInString, -1, -1, -1, -1, -1, gGxtString);
            strcpy(m_MiddleTopMessage[m_nMiddleTopMessageIdToSet], gGxtString);
            m_nMiddleTopMessageIdToSet++;
        }
        else {
            strcpy(m_MiddleTopMessage[m_nMiddleTopMessageIdToSet], TheText.Get(CGarages::MessageIDString));
            m_nMiddleTopMessageIdToSet++;
        }

        CGarages::MessageIDString[0] = '\0';
    }

    if (!m_bShowMiddleTopMessage) {
        for (int i = 0; i < 16; i++) {
            if (m_MiddleTopMessage[i][0]) {
                m_nCurrentMiddleTopMessage = i;
                m_bShowMiddleTopMessage = true;
                m_nMiddleTopMessageTime = CTimer::m_snTimeInMilliseconds + 3000;
                break;
            }
            else if (!m_MiddleTopMessage[i][0] && m_MiddleTopSubMessage[0]) {
                m_nCurrentMiddleTopMessage = i;
                strcpy(m_MiddleTopMessage[i], m_MiddleTopSubMessage);
                m_MiddleTopSubMessage[0] = '\0';
                m_bShowMiddleTopMessage = true;
                m_nMiddleTopMessageTime = CTimer::m_snTimeInMilliseconds + 3000;
            }
        }
    }

    if (m_bShowMiddleTopMessage) {
        CFontNew::SetBackground(false);
        CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
        CFontNew::SetAlignment(CFontNew::ALIGN_CENTER);
        CFontNew::SetWrapX(SCREEN_COORD(1280.0f));
        CFontNew::SetFontStyle(CFontNew::FONT_3);
        CFontNew::SetDropShadow(0.0f);
        CFontNew::SetOutline(0.0f);
        CFontNew::SetDropColor(CRGBA(0, 0, 0, 0));

        CFontNew::SetColor(HudColourNew.GetRGB(HUD_COLOUR_WHITE, 150));
        CFontNew::SetScale(SCREEN_MULTIPLIER(1.8f), SCREEN_MULTIPLIER(3.4f));

        float left = HUD_X(0.0f);
        float right = HUD_RIGHT(0.0f);
        float top1 = HUD_Y(-256.0f) + SCREEN_COORD_CENTER_Y - HUD_Y(101.0f);
        float bottom1 = HUD_Y(-256.0f) + SCREEN_COORD_CENTER_Y + HUD_Y(-60.0f);
        float top2 = HUD_Y(-256.0f) + SCREEN_COORD_CENTER_Y - HUD_Y(143.0f);
        float bottom2 = HUD_Y(-256.0f) + SCREEN_COORD_CENTER_Y + HUD_Y(-15.0f);

        float shiftSub = 0.0f;
        char* header = m_MiddleTopMessage[m_nCurrentMiddleTopMessage];
        char* sub = m_MiddleTopSubMessage;

        if (header && header[0]) {
            int n = CFontNew::GetNumberLines(false, SCREEN_COORD_CENTER_LEFT(0.0f), SCREEN_COORD_CENTER_DOWN(-332.0f), header);

            shiftSub = (CFontNew::GetHeightScale(CFontNew::Details.scale.y) * n);

            if (sub && sub[0])
                shiftSub += SCREEN_COORD(16.0f);

            bottom1 += shiftSub;
            bottom2 += shiftSub;

            DrawSimpleRectGradCentered(left, top1, right, top2, left, bottom1, right, bottom2, CRGBA(0, 0, 0, 150));

            CFontNew::PrintString(SCREEN_COORD_CENTER_LEFT(0.0f), SCREEN_COORD_CENTER_DOWN(-340.0f), header);
        }

        if (sub && sub[0]) {
            CFontNew::SetDropShadow(0.0f);
            CFontNew::SetOutline(0.0f);
            CFontNew::SetFontStyle(CFontNew::FONT_1);
            CFontNew::SetDropColor(CRGBA(0, 0, 0, 255));
            CFontNew::SetColor(HudColourNew.GetRGB(HUD_COLOUR_WHITE, 255));
            CFontNew::SetScale(SCREEN_MULTIPLIER(0.74f), SCREEN_MULTIPLIER(1.5f));
            CFontNew::PrintString(SCREEN_COORD_CENTER_LEFT(0.0f), SCREEN_COORD_CENTER_DOWN(-346.0f) + shiftSub, sub);
        }

        if (m_nMiddleTopMessageTime < CTimer::m_snTimeInMilliseconds) {
            m_bShowMiddleTopMessage = false;
            m_MiddleTopMessage[m_nCurrentMiddleTopMessage][0] = '\0';
            m_MiddleTopSubMessage[0] = '\0';
        }
    }

    SetHUDSafeZone(true);
}

void CHudNew::DrawSuccessFailedMessage() {
    // VHUD_HUDNEW_V94_JOSE_MISSION_SCREEN_MERGE_MARKER
    SetHUDSafeZone(false);

    if (!m_bShowSuccessFailed) {
        if (CHud::m_BigMessage[0][0] && !strncmp(CHud::m_BigMessage[0], TheText.Get("M_PASS"), 5)) {
            m_MissionCreditHeaderText = TextNew.GetText("M_PASS").text;
            m_FailedMissionReason = m_LastMissionName;
            m_BigMessageColor = HudColourNew.GetRGB(HUD_COLOUR_YELLOW, 150);
            m_bShowSuccessFailed = true;
            m_nBigMessageTime = CTimer::m_snTimeInMilliseconds + 5000;
            m_nBigMessageTime2 = CTimer::m_snTimeInMilliseconds + 1500;
            m_nFailThudSoundTime = -1;
            CHud::m_BigMessage[0][0] = '\0';
            Audio.PlayChunk(CHUNK_SCREEN_PULSE1, 1.0f);
        }
        else if (CHud::m_BigMessage[0][0] && strcmp(CHud::m_BigMessage[0], TheText.Get("M_FAIL")) == 0 && !m_bDisplayedMissState) {
            if (m_MissionCreditHeaderText.empty()) {
                m_MissionCreditHeaderText = TextNew.GetText("M_FAIL").text;

                CPed* player = FindPlayerPed(0);
                if (player) {
                    switch (player->m_ePedState) {
                    case PEDSTATE_DEAD:
                        m_MissionCreditHeaderText = TextNew.GetText("WASTED").text;
                        break;
                    case PEDSTATE_ARRESTED:
                        m_MissionCreditHeaderText = TextNew.GetText("BUSTED").text;
                        break;
                    default:
                        if (CHud::m_Message[0]) {
                            auto str = VHud::ConvertCharStreamToUTFString(CHud::m_Message);
                            VHudStringReplaceAll_v95(str, "~r~", "");
                            m_FailedMissionReason = str.c_str();
                        }
                        break;
                    }
                }
            }

            const float rate = 0.5f;
            m_BigMessageColor = HudColourNew.GetRGB(HUD_COLOUR_RED, 150);
            m_bShowSuccessFailed = true;
            m_nBigMessageTime = CTimer::m_snTimeInMilliseconds + static_cast<unsigned int>(5000.0f * rate);
            m_nBigMessageTime2 = -1;
            m_nFailThudSoundTime = CTimer::m_snTimeInMilliseconds + static_cast<unsigned int>(2000.0f * rate);
            m_bFailedMission = true;
            Command<Commands::SET_TIME_SCALE>(rate);
            Audio.PlayChunk(CHUNK_FAIL_BG_SFX, 1.0f);
            m_bDisplayedMissState = true;
        }

        if (strcmp(CHud::m_BigMessage[0], TheText.Get("M_FAIL")))
            m_bDisplayedMissState = false;
    }
    else {
        if (m_nBigMessageTime2 != -1 && static_cast<unsigned int>(m_nBigMessageTime2) < CTimer::m_snTimeInMilliseconds) {
            if (m_fBigMessageOffset > -256.0f)
                m_fBigMessageOffset -= CTimer::ms_fTimeStep * 0.02f * 512.0f;
        }

        if ((static_cast<unsigned int>(m_nFailThudSoundTime) < CTimer::m_snTimeInMilliseconds) && !m_bShowFailedReason) {
            Audio.PlayChunk(CHUNK_FAIL_THUD_SFX, 1.0f);
            m_bShowFailedReason = true;
        }

        if (static_cast<unsigned int>(m_nBigMessageTime) < CTimer::m_snTimeInMilliseconds) {
            m_nBigMessageTime = -1;
            m_nBigMessageTime2 = -1;
            m_nFailThudSoundTime = -1;
            m_bShowSuccessFailed = false;
            m_bShowFailedReason = false;
            m_bFailedMission = false;
            m_FailedMissionReason.clear();
            m_MissionCreditHeaderText.clear();
            Command<Commands::SET_TIME_SCALE>(1.0f);
        }

        if (m_bFailedMission)
            COverlayLayer::SetEffect(EFFECT_BLACK_N_WHITE);

        CFontNew::SetBackground(false);
        CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
        CFontNew::SetAlignment(CFontNew::ALIGN_CENTER);
        CFontNew::SetWrapX(SCREEN_COORD(1920.0f));
        CFontNew::SetFontStyle(CFontNew::FONT_3);
        CFontNew::SetDropShadow(0.0f);
        CFontNew::SetOutline(0.0f);
        CFontNew::SetDropColor(CRGBA(0, 0, 0, 0));
        CFontNew::SetColor(m_BigMessageColor);
        CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_BIG_MESSAGE).w), SCREEN_MULTIPLIER(GET_SETTING(HUD_BIG_MESSAGE).h));

        if (m_bFailedMission && !m_bShowFailedReason) {
            SetHUDSafeZone(true);
            return;
        }

        float left = HUD_X(0.0f);
        float right = HUD_RIGHT(0.0f);
        float top1 = HUD_Y(m_fBigMessageOffset) + SCREEN_COORD_CENTER_Y - HUD_Y(101.0f);
        float bottom1 = HUD_Y(m_fBigMessageOffset) + SCREEN_COORD_CENTER_Y + HUD_Y(72.0f);
        float top2 = HUD_Y(m_fBigMessageOffset) + SCREEN_COORD_CENTER_Y - HUD_Y(143.0f);
        float bottom2 = HUD_Y(m_fBigMessageOffset) + SCREEN_COORD_CENTER_Y + HUD_Y(117.0f);

        int iFadeToBlackAlpha = ((CTimer::m_snTimeInMilliseconds - m_nBigMessageTime) + 1500);
        float fScaleFadeAlpha = (static_cast<float>(iFadeToBlackAlpha) / 1500.0f) * 255.0f;

        if (m_bFailedMission) {
            CRect f;
            f.top = SCREEN_COORD_TOP(0.0f);
            f.left = SCREEN_COORD_LEFT(0.0f);
            f.right = SCREEN_COORD_RIGHT(0.0f);
            f.bottom = SCREEN_COORD_BOTTOM(0.0f);
            DrawSimpleRect(f, CRGBA(0, 0, 0, static_cast<int>(fScaleFadeAlpha)));
        }

        DrawSimpleRectGradCentered(left, top1, right, top2, left, bottom1, right, bottom2, CRGBA(0, 0, 0, 150));

        if (!m_MissionCreditHeaderText.empty())
            CFontNew::PrintString(SCREEN_COORD_CENTER_LEFT(GET_SETTING(HUD_BIG_MESSAGE).x), SCREEN_COORD_CENTER_DOWN(m_fBigMessageOffset + GET_SETTING(HUD_BIG_MESSAGE).y - 10.0f), m_MissionCreditHeaderText.c_str());

        CFontNew::SetDropShadow(0.0f);
        CFontNew::SetOutline(0.0f);
        CFontNew::SetFontStyle(CFontNew::FONT_1);
        CFontNew::SetDropColor(CRGBA(0, 0, 0, 255));
        CFontNew::SetColor(HudColourNew.GetRGB(HUD_COLOUR_WHITE, 255));
        CFontNew::SetScale(SCREEN_MULTIPLIER(0.7f), SCREEN_MULTIPLIER(1.4f));

        if (!m_FailedMissionReason.empty())
            CFontNew::PrintString(SCREEN_COORD_CENTER_LEFT(GET_SETTING(HUD_BIG_MESSAGE).x), SCREEN_COORD_CENTER_DOWN(m_fBigMessageOffset + GET_SETTING(HUD_BIG_MESSAGE).y + 104.0f), m_FailedMissionReason.c_str());
    }

    SetHUDSafeZone(true);
}

void CHudNew::DrawZoneName() {
    if (CHud::m_pZoneName) {
        int state = CHud::m_ZoneState;
        char* last = CHud::m_pLastZoneName;
        float alpha = 0.0f;

        if (CHud::m_pZoneName != CHud::m_pLastZoneName) {
            switch (CHud::m_ZoneState) {
            case 0:
                if (!CTheScripts::bPlayerIsOffTheMap && CTheScripts::bDisplayHud ||
                    CEntryExitManager::ms_exitEnterState == 1 ||
                    CEntryExitManager::ms_exitEnterState == 2) {
                    state = 2;
                    CHud::m_ZoneState = 2;
                    CHud::m_ZoneNameTimer = 0;
                    CHud::m_ZoneFadeTimer = 0;
                    CHud::m_ZoneToPrint = CHud::m_pZoneName;

                    if (CHud::m_VehicleState == 1 || CHud::m_VehicleState == 2)
                        CHud::m_VehicleState = 3;
                }
                break;
            case 1:
            case 2:
            case 3:
                state = 4;
                CHud::m_ZoneState = 4;
            case 4:
                CHud::m_ZoneNameTimer = 0;
                break;
            default:
                break;
            }
            last = CHud::m_pZoneName;
            CHud::m_pLastZoneName = CHud::m_pZoneName;
        }

        alpha = 255.0f;

        if (state) {
            switch (state) {
            case 1:
                if (CHud::m_ZoneNameTimer > 6000) {
                    CHud::m_ZoneFadeTimer = 1000;
                    CHud::m_ZoneState = 3;
                }

                alpha = 255.0f;
                CHud::m_ZoneFadeTimer = 1000;
                break;
            case 2:
                CHud::m_ZoneFadeTimer += CTimer::ms_fTimeStep * 0.02f * 1000.0f;
                if (CHud::m_ZoneFadeTimer > 1000) {
                    CHud::m_ZoneState = 1;
                    CHud::m_ZoneFadeTimer = 1000;
                }
                alpha = CHud::m_ZoneFadeTimer * 0.001f * 255.0f;
                break;
            case 3:
                CHud::m_ZoneFadeTimer += CTimer::ms_fTimeStep * 0.02f * -1000.0f;
                if (CHud::m_ZoneFadeTimer < 0) {
                    CHud::m_ZoneState = 0;
                    CHud::m_ZoneFadeTimer = 0;
                }
                alpha = CHud::m_ZoneFadeTimer * 0.001f * 255.0f;
                break;
            case 4:
                CHud::m_ZoneFadeTimer += CTimer::ms_fTimeStep * 0.02f * -1000.0f;
                if (CHud::m_ZoneFadeTimer < 0) {
                    CHud::m_ZoneFadeTimer = 0;
                    CHud::m_ZoneState = 2;
                    CHud::m_ZoneToPrint = last;
                }
                alpha = CHud::m_ZoneFadeTimer * 0.001f * 255.0f;
                break;
            default:
                break;

            }
            CHud::m_ZoneNameTimer += CTimer::ms_fTimeStep * 0.02f * 1000.0f;

            CFontNew::SetBackground(false);
            CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
            CFontNew::SetAlignment(CFontNew::ALIGN_RIGHT);
            CFontNew::SetWrapX(SCREEN_COORD(640.0f));
            CFontNew::SetFontStyle(CFontNew::FONT_2);
            CFontNew::SetOutline(0.0f);
            CFontNew::SetDropShadow(SCREEN_MULTIPLIER(2.0f));
            CFontNew::SetDropColor(CRGBA(0, 0, 0, alpha));

            CRGBA col = GET_SETTING(HUD_ZONE_NAME).col;
            CFontNew::SetColor(CRGBA(col.r, col.g, col.b, alpha));
            CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_ZONE_NAME).w), SCREEN_MULTIPLIER(GET_SETTING(HUD_ZONE_NAME).h));
            auto zoneText = VHud::ConvertCharStreamToUTFString(CHud::m_ZoneToPrint);
            CFontNew::PrintString(HUD_RIGHT(GET_SETTING(HUD_ZONE_NAME).x), HUD_BOTTOM(GET_SETTING(HUD_ZONE_NAME).y), zoneText.c_str());
        }
    }
    else {
        CHud::m_pLastZoneName = NULL;
        CHud::m_ZoneState = 0;
        CHud::m_ZoneFadeTimer = 0;
        CHud::m_ZoneNameTimer = 0;
    }
}

void CHudNew::DrawLevelName() {
    static bool showText = false;
    static float alpha = 0.0f;
    static int time = 0;
    static int previousLevel = -1;

    if (previousLevel != CTheZones::m_CurrLevel || m_nLevelNameState == 1) {
        sprintf(m_CurrentLevelName, "LEVEL%d", CTheZones::m_CurrLevel);

        time = CTimer::m_snTimeInMilliseconds + (m_nLevelNameState ? 500 : 6000);
        showText = true;
        previousLevel = CTheZones::m_CurrLevel;
    }

    if (showText) {
        if (time < CTimer::m_snTimeInMilliseconds) {
            alpha -= CTimer::ms_fTimeStep * 0.02f * 255.0f;

            if (alpha <= 0.0f)
                showText = false;
        }
        else {
            if (m_nLevelNameState) {
                alpha = 255;
                m_nLevelNameState = 0;
            }
            else
                alpha += CTimer::ms_fTimeStep * 0.02f * 255.0f;
        }

        alpha = clamp(alpha, 0, 255);

        CFontNew::SetBackground(false);
        CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
        CFontNew::SetAlignment(CFontNew::ALIGN_RIGHT);
        CFontNew::SetWrapX(SCREEN_COORD(640.0f));
        CFontNew::SetFontStyle(CFontNew::FONT_2);
        CFontNew::SetOutline(0.0f);
        CFontNew::SetDropShadow(SCREEN_MULTIPLIER(2.0f));
        CFontNew::SetDropColor(CRGBA(0, 0, 0, alpha));

        CRGBA col = GET_SETTING(HUD_LEVEL_NAME).col;
        CFontNew::SetColor(CRGBA(col.r, col.g, col.b, alpha));
        CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_LEVEL_NAME).w), SCREEN_MULTIPLIER(GET_SETTING(HUD_LEVEL_NAME).h));
        CFontNew::PrintString(HUD_RIGHT(GET_SETTING(HUD_LEVEL_NAME).x), HUD_BOTTOM(GET_SETTING(HUD_LEVEL_NAME).y), TextNew.GetText(m_CurrentLevelName).text);
    }
}

void CHudNew::DrawAfterFade() {
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)(rwFILTERLINEARMIPLINEAR));
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);

    if (!CTimer::m_UserPause && CReplay::Mode != 1 && !CWeapon::ms_bTakePhoto) {
        DrawScriptText(0);

        if (!CTheScripts::bDrawSubtitlesBeforeFade)
            DrawSubtitles();

        DrawMissionTitle();
    }
}

void CHudNew::DrawWastedBustedText() {
    if (m_bShowSuccessFailed)
        return;

    SetHUDSafeZone(false);

    char* str = NULL;
    static eHudSettings i;

    switch (FindPlayerPed(-1)->m_ePedState) {
    case PEDSTATE_DEAD:
    case PEDSTATE_DIE:
        str = TextNew.GetText("WASTED").text;
        i = HUD_WASTED_TEXT;
        COverlayLayer::SetEffect(EFFECT_BLACK_N_WHITE);
        if (m_nBigMessageTime == -1 && !m_bShowWastedBusted) {
            Audio.PlayChunk(CHUNK_WASTED_BUSTED, 1.0f);
            m_nBigMessageTime = CTimer::m_snTimeInMilliseconds + 2000;
        }
        break;
    case PEDSTATE_ARRESTED:
        str = TextNew.GetText("BUSTED").text;
        i = HUD_BUSTED_TEXT;
        COverlayLayer::SetEffect(EFFECT_BLACK_N_WHITE);
        if (m_nBigMessageTime == -1 && !m_bShowWastedBusted) {
            Audio.PlayChunk(CHUNK_WASTED_BUSTED, 1.0f);
            m_nBigMessageTime = CTimer::m_snTimeInMilliseconds + 2000;
        }
        break;
    }

    if (m_nBigMessageTime != -1 && m_nBigMessageTime < CTimer::m_snTimeInMilliseconds) {
        m_bShowWastedBusted = true;
        Audio.PlayChunk(CHUNK_SCREEN_PULSE1, 1.0f);
        m_nBigMessageTime = -1;
    }

    if (m_bShowWastedBusted && str) {
        CFontNew::SetBackground(false);
        CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
        CFontNew::SetAlignment(CFontNew::ALIGN_CENTER);
        CFontNew::SetWrapX(SCREEN_COORD(640.0f));
        CFontNew::SetFontStyle(CFontNew::FONT_3);
        CFontNew::SetDropShadow(0.0f);
        CFontNew::SetOutline(0.0f);
        CFontNew::SetDropColor(CRGBA(0, 0, 0, 0));

        CFontNew::SetColor(GET_SETTING(i).col);
        CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(i).w), SCREEN_MULTIPLIER(GET_SETTING(i).h));

        float left = HUD_X(0.0f);
        float right = HUD_RIGHT(0.0f);
        float top1 = SCREEN_COORD_CENTER_Y - HUD_Y(101.0f);
        float bottom1 = SCREEN_COORD_CENTER_Y + HUD_Y(72.0f);
        float top2 = SCREEN_COORD_CENTER_Y - HUD_Y(143.0f);
        float bottom2 = SCREEN_COORD_CENTER_Y + HUD_Y(117.0f);

        DrawSimpleRectGradCentered(left, top1, right, top2, left, bottom1, right, bottom2, CRGBA(0, 0, 0, 150));

        CFontNew::PrintString(SCREEN_COORD_CENTER_LEFT(GET_SETTING(i).x), SCREEN_COORD_CENTER_DOWN(GET_SETTING(i).y), str);
    }

    SetHUDSafeZone(true);
}

void CHudNew::DrawMissionTitle() {
    static float alpha = 0.0f;
    static int time = -1;

    if (CHud::m_BigMessage[1][0]) {
        if (!m_bShowMissionText) {
            m_LastMissionName = CHud::m_BigMessage[1];

            if (time == -1)
                time = CTimer::m_snTimeInMilliseconds + 4000;

            CHud::m_BigMessage[1][0] = NULL;
            m_bShowMissionText = true;
        }
    }

    if (m_bShowMissionText) {
        if (time < CTimer::m_snTimeInMilliseconds) {
            alpha -= CTimer::ms_fTimeStep * 0.02f * 255.0f;

            if (alpha <= 0.0f)
                m_bShowMissionText = false;
        }
        else {
            alpha += CTimer::ms_fTimeStep * 0.02f * 255.0f;
        }

        alpha = clamp(alpha, 0, 255);

        CFontNew::SetBackground(false);
        CFontNew::SetBackgroundColor(CRGBA(0, 0, 0, 0));
        CFontNew::SetAlignment(CFontNew::ALIGN_RIGHT);
        CFontNew::SetWrapX(SCREEN_COORD(640.0f));
        CFontNew::SetFontStyle(CFontNew::FONT_2);
        CFontNew::SetOutline(0.0f);
        CFontNew::SetDropShadow(SCREEN_MULTIPLIER(2.0f));
        CFontNew::SetDropColor(CRGBA(0, 0, 0, alpha));

        CRGBA col = HudColourNew.GetRGB(VHud::Settings.UIMainColor, 255);
        CFontNew::SetColor(CRGBA(col.r, col.g, col.b, alpha));
        CFontNew::SetScale(SCREEN_MULTIPLIER(GET_SETTING(HUD_MISSION_TITLE).w), SCREEN_MULTIPLIER(GET_SETTING(HUD_MISSION_TITLE).h));
        auto missionTitleText = VHud::ConvertCharStreamToUTFString(m_LastMissionName.c_str());
        CFontNew::PrintString(HUD_RIGHT(GET_SETTING(HUD_MISSION_TITLE).x), HUD_BOTTOM(GET_SETTING(HUD_MISSION_TITLE).y), missionTitleText.c_str());
    }
    else {
        time = -1;
        alpha = 0.0f;
    }
}

bool CHudNew::IsMoneyCounterDisplaying() {
    return bShowMoney && nMoneyFadeAlpha > 0;
}

bool CHudNew::IsMoneyDifferenceDisplaying() {
    return bShowMoneyDifference && nMoneyDifferenceFadeAlpha > 0;
}

bool CHudNew::IsAmmoCounterDisplaying() {
    return bShowAmmo && nAmmoFadeAlpha > 0;
}


void CHudNew::TakePhotograph() {
    char file[16];

    const char* path = "VHud\\gallery";
    for (int i = 0; i < 48; i++) {
        sprintf(file, "gallery%d", i);

        char filePath[512];
        strcpy_s(filePath, path);
        strcat_s(filePath, "\\");
        strcat_s(filePath, file);
        strcat_s(filePath, ".bmp");
        puts(filePath);

        if (!FileCheck(PLUGIN_PATH(filePath))) {
            TakeScreenShot(PLUGIN_PATH((char*)path), file);
            break;
        }
    }
}
