#include "VHud.h"
#include "Audio.h"
#include "CellPhone.h"
#include "HudColoursNew.h"
#include "PadNew.h"
#include "FontNew.h"
#include "GPS.h"
#include "HudNew.h"
#include "MenuNew.h"
#include "MenuPanels.h"
#include "OverlayLayer.h"
#include "RadarNew.h"
#include "RadioHud.h"
#include "TextureMgr.h"
#include "Utility.h"
#include "WeaponSelector.h"
#include "3dMarkersNew.h"
#include "VHudConfig.h"

#include "VHudAPI.h"

#include "pugixml.hpp"

#include <fstream>
#include <string>

using namespace plugin;
using namespace pugi;

namespace {
    void VHudDebugLog(const char* text) {
        char logPath[MAX_PATH]{};
        strcpy_s(logPath, PLUGIN_PATH("VHud_debug.log"));

        std::ofstream log(logPath, std::ios::app);
        if (log.is_open()) {
            log << text << "\n";
        }
    }

    void VHudDebugLogValue(const char* prefix, int value) {
        char buffer[256]{};
        sprintf_s(buffer, "%s%d", prefix, value);
        VHudDebugLog(buffer);
    }

    void VHudDebugLogState(const char* prefix, int state, bool samp) {
        char buffer[256]{};
        sprintf_s(buffer, "%s%d, bSAMP=%d", prefix, state, samp ? 1 : 0);
        VHudDebugLog(buffer);
    }

    int& VHudRawGameState() {
        return *reinterpret_cast<int*>(0xC8D4C0);
    }

    bool VHudFileExistsLogged(const char* relativePath) {
        char fullPath[MAX_PATH]{};
        strcpy_s(fullPath, PLUGIN_PATH(relativePath));

        const DWORD attrs = GetFileAttributesA(fullPath);
        const bool ok = attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);

        char line[MAX_PATH + 64]{};
        sprintf_s(line, "%s: %s", ok ? "OK" : "MISSING", fullPath);
        VHudDebugLog(line);

        return ok;
    }

    bool VHudCheckRequiredResources() {
        VHudDebugLog("=== V-HUD resource check ===");
        bool ok = true;

        ok = VHudFileExistsLogged("VHud\\data\\plugin.xml") && ok;
        ok = VHudFileExistsLogged("VHud\\data\\fonts.xml") && ok;
        ok = VHudFileExistsLogged("VHud\\data\\languages.dat") && ok;
        ok = VHudFileExistsLogged("VHud\\data\\hud.dat") && ok;
        ok = VHudFileExistsLogged("VHud\\data\\hudcolor.dat") && ok;
        ok = VHudFileExistsLogged("VHud\\menus\\menu_selector.png") && ok;
        ok = VHudFileExistsLogged("VHud\\frontend\\front.png") && ok;
        ok = VHudFileExistsLogged("VHud\\frontend\\back.png") && ok;
        ok = VHudFileExistsLogged("VHud\\fonts\\Chalet-LondonNineteenSixty.ttf") && ok;

        if (!ok) {
            MessageBoxA(
                nullptr,
                "V-HUD: arquivos da pasta VHud nao foram encontrados no caminho do ASI.\n\n"
                "Coloque a pasta VHud completa no mesmo diretorio do VHud.asi.\n"
                "Veja o arquivo VHud_debug.log para o caminho exato que foi testado.",
                "V-HUD - recursos ausentes",
                MB_ICONERROR | MB_OK
            );
        }

        return ok;
    }
}


// gGameState is provided by the current DK22Pac/plugin-sdk (plugin.lib/CGame.obj).
// Keep only the extern declaration from VHud.h to avoid LNK2005.

bool VHud::bInitialised = false;
HANDLE VHud::pThread = NULL;
volatile bool VHud::bRwInitialized = false;
volatile bool VHud::bRwQuit = false;
bool VHud::bSAMP = false;
bool VHud::bUG = false;
bool VHud::bENB = false;
bool VHud::bModLoader = false;

VHudSettings VHud::Settings;

bool VHud::Init() {
    if (bInitialised)
        return false;

    ReadPluginSettings();
    VHudDebugLog("VHud::Init started");

    if (!VHudCheckRequiredResources()) {
        bRwInitialized = false;
        bRwQuit = true;
        return false;
    }

#ifdef DEBUG
    OpenConsole();
#endif
    
    if (!CheckCompatibility()) {
        bRwInitialized = false;
        bRwQuit = true;
        return false;
    }
    else {
        std::function<bool()> b([] { return true; });
        VHudDebugLog("Applying original V-HUD LateStaticInit hooks");
        LateStaticInit::TryApplyWithPredicate(b);
        VHudDebugLogValue("After LateStaticInit raw gGameState: ", VHudRawGameState());

        auto init = []() {
            VHudDebugLog("initRwEvent: begin");
            Audio.Init();
            HudColourNew.ReadColorsFromFile();
            CFontNew::Init();
            CRadarNew::InitBeforeGame();
            if (VHudConfig::NewMenuEnabled())
                MenuNew.Init();
            if (VHudConfig::RadioEnabled())
                CRadioHud::Init();
            COverlayLayer::Init();
            MarkersNew.Init();

            bRwInitialized = true;
            VHudDebugLog("initRwEvent: done");
        };

        if (bUG) {
            CdeclEvent<AddressList<0x619D4E, H_CALL>, PRIORITY_AFTER, ArgPickNone, void()> initRw;
            initRw += init;
        }
        else {
            Events::initRwEvent += init;
        }

        auto initAfterRw = []() {
            VHudDebugLog("initGameEvent: begin");
            CGPS::Init();
            CHudNew::Init();
            if (VHudConfig::CellPhoneEnabled())
                CellPhone.Init();
            CRadarNew::Init();
            if (VHudConfig::WeaponBarEnabled())
                CWeaponSelector::Init();
            CMenuPanels::Init();
            VHudDebugLog("initGameEvent: done");
        };

        if (bUG) {
            UG_RegisterEventCallback(UG_EVENT_AFTER_GAMEINIT1, (void(__cdecl*)())initAfterRw);
        }
        else {
            Events::initGameEvent += initAfterRw;
        }

        auto reInitForRestart = []() {
            CHudNew::ReInit();
            CWeaponSelector::ReInit();
        };

        if (bUG) {
            UG_RegisterEventCallback(UG_EVENT_SHUTDOWNFORRESTART, (void(__cdecl*)())reInitForRestart);
        }
        else {
            Events::reInitGameEvent += reInitForRestart;
        }

        Events::d3dLostEvent += [] {
            CFontNew::Lost();
        };

        Events::d3dResetEvent += [] {
            CFontNew::Reset();
        };

        auto shutdown = []() {
            if (VHudConfig::NewMenuEnabled())
                MenuNew.Shutdown();
            CGPS::Shutdown();
            CRadarNew::Shutdown();
            CHudNew::Shutdown();
            if (VHudConfig::CellPhoneEnabled())
                CellPhone.Shutdown();
            if (VHudConfig::RadioEnabled())
                CRadioHud::Shutdown();
            COverlayLayer::Shutdown();
            CFontNew::Shutdown();
            if (VHudConfig::WeaponBarEnabled())
                CWeaponSelector::Shutdown();
            CMenuPanels::Shutdown();
            Audio.Shutdown();
            MarkersNew.Shutdown();
            CPadNew::Shutdown();

            bRwQuit = true;
        };

        if (bUG) {
            UG_RegisterEventCallback(UG_EVENT_SHUTDOWNGAME, (void(__cdecl*)())shutdown);
        }
        else {
            Events::shutdownRwEvent += shutdown;
        }
    
        bInitialised = true;
    }

    return true;
}

void VHud::Shutdown() {
    if (!bInitialised)
        return;

    bInitialised = false;
}

void VHud::Run() {
    VHudDebugLog("Run thread: begin");
    CPadNew::Init();
    VHudDebugLog("Run thread: CPadNew::Init done");

    while (!bRwQuit) {
        CheckForENB();
        CheckForMP();
        CheckForUG();
        CheckForModLoader();

        if (bRwInitialized) {
            static bool loggedRwReady = false;
            if (!loggedRwReady) {
                loggedRwReady = true;
                VHudDebugLog("Run thread: bRwInitialized observed");
            }

            int& rawGameState = VHudRawGameState();
            static int lastLoggedGameState = -9999;
            static bool lastLoggedSamp = false;
            if (lastLoggedGameState != rawGameState || lastLoggedSamp != bSAMP) {
                lastLoggedGameState = rawGameState;
                lastLoggedSamp = bSAMP;
                VHudDebugLogState("raw gGameState changed: ", rawGameState, bSAMP);
            }

            if (VHudConfig::NewMenuEnabled() && rawGameState && !bSAMP) {
                switch (rawGameState) {
                case 7:
                    if (MenuNew.ProcessMenuToGameSwitch(false)) {
                        VHudDebugLog("ProcessMenuToGameSwitch(false) returned true; switching gGameState to 8");
                        rawGameState = 8;
                        MenuNew.OpenCloseMenu(false);
                    }
                    break;
                case 8:
                    MenuNew.fLoadingPercentage = 100.0f;
                    VHudDebugLog("switching gGameState 8 -> 9");
                    rawGameState = 9;
                    break;
                case 9:
                    if (MenuNew.ProcessMenuToGameSwitch(true)) {
                        VHudDebugLog("ProcessMenuToGameSwitch(true) returned true; closing menu");
                        MenuNew.OpenCloseMenu(false);
                    }
                    break;
                }
            }

            Audio.Update();
            CPadNew::GInputUpdate();
        }

        Sleep(1);
    }
    VHudDebugLog("Run thread: leaving loop");
    CPadNew::GInputRelease();
    Shutdown();

    CloseHandle(pThread);
};

void VHud::CheckForENB() {
    if (bENB)
        return;

    if (const HMODULE h = ModuleList().Get(L"enbseries")) {
        printf("ENB detected.\n");
        printf("Windowed modes unavailable.\n");
        VHudDebugLog("Module detected: enbseries");
        bENB = true;
    }
}

void VHud::CheckForModLoader() {
    if (bModLoader)
        return;

    if (const HMODULE h = ModuleList().Get(L"modloader")) {
        printf("Mod Loader detected.\n");
        VHudDebugLog("Module detected: modloader");
        bModLoader = true;
    }
}

void VHud::CheckForMP() {
    if (bSAMP)
        return;

    if (const HMODULE h = ModuleList().Get(L"SAMP")) {
        printf("SAMP detected.\n");
        VHudDebugLog("Module detected: SAMP");
        bSAMP = true;
    }
}

void VHud::CheckForUG() {
    if (bUG)
        return;

    if (HMODULE h = ModuleList().Get(L"Underground_Core")) {
        printf("GTA Underground detected.\n");
        VHudDebugLog("Module detected: Underground_Core");
        bUG = true;
    }
}

void VHud::UG_RegisterEventCallback(int e, void* func) {
    if (HMODULE h = ModuleList().Get(L"Underground_Core")) {
        const char* eventsNamesList[] = {
            "EVENT_BEFORE_RENDER2DSTUFF", "EVENT_AFTER_RENDER2DSTUFF",
            "EVENT_BEFORE_RENDERSCENE", "EVENT_AFTER_RENDERSCENE",
            "EVENT_SHUTDOWNFORRESTART", "EVENT_BEFORE_PROCESSGAME",
            "EVENT_AFTER_PROCESSGAME", "EVENT_SHUTDOWNGAME",
            "EVENT_BEFORE_GAMEINIT1", "EVENT_AFTER_GAMEINIT1",
            "EVENT_BEFORE_GAMEINIT2", "EVENT_AFTER_GAMEINIT2",
            "EVENT_BEFORE_GAMEINIT3", "EVENT_AFTER_GAMEINIT3",
            "EVENT_STARTTESTSCRIPT", "EVENT_UPDATEPOPULATION",
            "EVENT_INITPOSTEFFECTS", "EVENT_CLOSEPOSTEFFECTS",
            "EVENT_PROCESSCARGENERATORS", "EVENT_BEFORE_RENDERFADINGINENTITIES",
            "EVENT_AFTER_RENDERFADINGINENTITIES",
        };

        auto a = (void* (*)())GetProcAddress(h, "RegisterEventCallback");
        reinterpret_cast<void(__cdecl*)(const char*, void*)>(a)(eventsNamesList[e], func);
    }
}

bool VHud::CheckCompatibility() {
    if (!IsSupportedGameVersion()) {
        Error("This version of GTA: San Andreas is not supported by this plugin.");
        return false;
    }

    CheckForENB();
    CheckForMP();
    CheckForUG();
    CheckForModLoader();

    CRadarNew::GetRadarTrace() = patch::Get<tRadarTrace*>(0x5838B0 + 2);
    CRadarNew::GetRadarBlipsSprites() = patch::Get<CSprite2d*>(0x5827EA + 1);
    CRadarNew::GetRadarTexturesSlot() = patch::Get<int*>(0x584C5B + 1);
    CRadarNew::GetTxdStreamingShiftValue() = patch::Get<int>(0x408858 + 2);
    CRadarNew::GetMaxRadarTrace() = patch::Get<int>(0x5D53CD + 1);
    return true;
}

bool VHud::OpenConsole() {
    AllocConsole();
    freopen("conin$", "r", stdin);
    freopen("conout$", "w", stdout);
    freopen("conout$", "w", stderr);

    return true;
}

void VHud::ReadPluginSettings() {
    xml_document doc;
    xml_parse_result file = doc.load_file(PLUGIN_PATH("VHud\\data\\plugin.xml"));
    VHudSettings& s = Settings;

    if (file) {
        if (auto plugin = doc.child("Plugin")) {
            strcpy(s.UIMainColor, plugin.child("UIMainColor").attribute("value").as_string());
        }
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID lpReserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        if (VHud::Init())
            VHud::pThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)(void(__cdecl*)())VHud::Run, 0, 0, 0);
    }
    return TRUE;
}


// VHUD_V93_JOSE_0945_LATIN_GXT_SAFE_MERGE_MARKER
// Based on JoseVarelaP/v-hud 0.945 Latin/GXT conversion idea, but implemented
// defensively for this build: output remains single-byte Windows-1252, because
// FontNew uses ID3DXFont::DrawTextA one byte at a time.
char VHud::GetConvertedSymbolForChar(char c) {
    const signed char op = static_cast<signed char>(c);
    switch (op) {
    case -86: return static_cast<char>(0xFA); // ú
    case -94: return static_cast<char>(0xED); // í
    case -90: return static_cast<char>(0xF3); // ó
    case -98: return static_cast<char>(0xE9); // é
    case -81: return static_cast<char>(0xBF); // ¿
    case -82: return static_cast<char>(0xF1); // ñ
    case -104: return static_cast<char>(0xE1); // á
    case 94: return static_cast<char>(0xA1); // ¡
    default: return c;
    }
}

std::string VHud::ConvertCharStreamToUTFString(const char* str) {
    std::string out;
    if (!str)
        return out;

    out.reserve(strlen(str));
    for (const char* p = str; *p; ++p)
        out.push_back(GetConvertedSymbolForChar(*p));
    return out;
}

std::string VHud::ConvertCharStreamToUTFString(char* stream) {
    std::string out;
    if (!stream)
        return out;

    out.reserve(400);
    for (unsigned int i = 0; i < 400 && stream[i]; ++i)
        out.push_back(GetConvertedSymbolForChar(stream[i]));
    return out;
}
