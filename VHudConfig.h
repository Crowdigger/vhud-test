#pragma once

#include <Windows.h>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <string>

// Simple, header-only configuration for V-HUD.
// The INI is always read from the same folder as VHud.asi via PLUGIN_PATH().
namespace VHudConfig {
    struct FeatureState {
        bool loaded = false;
        bool newMenu = true;
        bool radar = true;
        bool crosshair = true;
        bool cellPhone = true;
        bool weaponBar = true;
        bool radio = true;
        bool pauseBackgroundBlur = true;
        bool hideHudOnPause = true;
    };

    inline FeatureState& State() {
        static FeatureState state;
        return state;
    }

    inline std::string Trim(std::string value) {
        while (!value.empty() && (value.front() == ' ' || value.front() == '\t' || value.front() == '\r' || value.front() == '\n'))
            value.erase(value.begin());
        while (!value.empty() && (value.back() == ' ' || value.back() == '\t' || value.back() == '\r' || value.back() == '\n'))
            value.pop_back();
        return value;
    }

    inline std::string LowerAscii(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
            if (c >= 'A' && c <= 'Z')
                return static_cast<char>(c - 'A' + 'a');
            return static_cast<char>(c);
        });
        return value;
    }

    inline bool ParseBool(const std::string& value, bool fallback) {
        const std::string v = LowerAscii(Trim(value));
        if (v == "1" || v == "true" || v == "yes" || v == "on" || v == "sim" || v == "enabled" || v == "enable")
            return true;
        if (v == "0" || v == "false" || v == "no" || v == "off" || v == "nao" || v == "disabled" || v == "disable")
            return false;
        return fallback;
    }

    inline void Log(const char* text) {
        char path[MAX_PATH]{};
        strcpy_s(path, PLUGIN_PATH("VHud_debug.log"));
        std::ofstream log(path, std::ios::app);
        if (log.is_open())
            log << text << "\n";
    }

    inline void EnsureDefaultIni(const char* path) {
        const DWORD attrs = GetFileAttributesA(path);
        if (attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY))
            return;

        std::ofstream ini(path, std::ios::out | std::ios::trunc);
        if (!ini.is_open())
            return;

        ini << "; V-HUD configuration\n";
        ini << "; This file is loaded from the same folder as VHud.asi.\n";
        ini << "; 1 = enabled, 0 = disabled.\n\n";
        ini << "[Features]\n";
        ini << "NewMenu=1\n";
        ini << "Radar=1\n";
        ini << "Crosshair=1\n";
        ini << "CellPhone=1\n";
        ini << "WeaponBar=1\n";
        ini << "Radio=1\n";
        ini << "\n[Pause]\n";
        ini << "BackgroundBlur=1\n";
        ini << "HideHudOnPause=1\n";
    }

    inline void Load() {
        FeatureState& s = State();
        if (s.loaded)
            return;
        s.loaded = true;

        char path[MAX_PATH]{};
        strcpy_s(path, PLUGIN_PATH("VHud.ini"));
        EnsureDefaultIni(path);

        std::ifstream file(path);
        if (!file.is_open()) {
            Log("VHud.ini: could not open config; using defaults");
            return;
        }

        bool inFeatures = false;
        bool inPause = false;
        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty() && line.size() >= 3 &&
                static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }

            const size_t comment = line.find_first_of(";#");
            if (comment != std::string::npos)
                line.erase(comment);

            line = Trim(line);
            if (line.empty())
                continue;

            if (line.front() == '[' && line.back() == ']') {
                const std::string section = LowerAscii(Trim(line.substr(1, line.size() - 2)));
                inFeatures = (section == "features" || section == "funcoes");
                inPause = (section == "pause" || section == "pausa" || section == "visual");
                continue;
            }

            if (!inFeatures && !inPause)
                continue;

            const size_t eq = line.find('=');
            if (eq == std::string::npos)
                continue;

            const std::string key = LowerAscii(Trim(line.substr(0, eq)));
            const std::string value = Trim(line.substr(eq + 1));

            if (inFeatures) {
                if (key == "newmenu" || key == "novomenu" || key == "menu")
                    s.newMenu = ParseBool(value, s.newMenu);
                else if (key == "radar")
                    s.radar = ParseBool(value, s.radar);
                else if (key == "crosshair" || key == "mira")
                    s.crosshair = ParseBool(value, s.crosshair);
                else if (key == "cellphone" || key == "celular" || key == "phone")
                    s.cellPhone = ParseBool(value, s.cellPhone);
                else if (key == "weaponbar" || key == "barradearmas" || key == "weaponwheel" || key == "armas")
                    s.weaponBar = ParseBool(value, s.weaponBar);
                else if (key == "radio")
                    s.radio = ParseBool(value, s.radio);
            }
            else if (inPause) {
                if (key == "backgroundblur" || key == "blur" || key == "fundoblur")
                    s.pauseBackgroundBlur = ParseBool(value, s.pauseBackgroundBlur);
                else if (key == "hidehudonpause" || key == "hidehud" || key == "ocultarhud")
                    s.hideHudOnPause = ParseBool(value, s.hideHudOnPause);
            }
        }

        char msg[256]{};
        sprintf_s(msg,
            "VHud.ini loaded: NewMenu=%d Radar=%d Crosshair=%d CellPhone=%d WeaponBar=%d Radio=%d PauseBlur=%d HideHudOnPause=%d",
            s.newMenu ? 1 : 0,
            s.radar ? 1 : 0,
            s.crosshair ? 1 : 0,
            s.cellPhone ? 1 : 0,
            s.weaponBar ? 1 : 0,
            s.radio ? 1 : 0,
            s.pauseBackgroundBlur ? 1 : 0,
            s.hideHudOnPause ? 1 : 0);
        Log(msg);
    }

    inline bool NewMenuEnabled() { Load(); return State().newMenu; }
    inline bool RadarEnabled() { Load(); return State().radar; }
    inline bool CrosshairEnabled() { Load(); return State().crosshair; }
    inline bool CellPhoneEnabled() { Load(); return State().cellPhone; }
    inline bool WeaponBarEnabled() { Load(); return State().weaponBar; }
    inline bool RadioEnabled() { Load(); return State().radio; }
    inline bool PauseBackgroundBlurEnabled() { Load(); return State().pauseBackgroundBlur; }
    inline bool HideHudOnPauseEnabled() { Load(); return State().hideHudOnPause; }
}
