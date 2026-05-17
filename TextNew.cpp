#include "VHud.h"
#include "TextNew.h"
#include "Utility.h"
#include "MenuNew.h"

#include "CText.h"
#include "CFileMgr.h"

#include <fstream>
#include <string>
#include <algorithm>
#include <cctype>

using namespace plugin;

// VHUD_TEXTNEW_V99_NO_LOCALE_EMPTY_COMPILE_FIX_MARKER
// This TextNew keeps the safe byte-string parser and intentionally does not use
// std::locale::empty(), because the Visual Studio/STL setup used by this project
// does not expose that non-portable member.

CTextNew TextNew;

namespace {
    void VHudTextDebugLogOnce(const char* text) {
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

    static inline void TrimInPlace(std::string& s) {
        auto notSpace = [](unsigned char ch) { return !std::isspace(ch); };
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
        s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    }

    static inline void StripUtf8Bom(std::string& s) {
        if (s.size() >= 3 &&
            static_cast<unsigned char>(s[0]) == 0xEF &&
            static_cast<unsigned char>(s[1]) == 0xBB &&
            static_cast<unsigned char>(s[2]) == 0xBF) {
            s.erase(0, 3);
        }
    }

    static inline void SafeCopy(char* dst, size_t dstSize, const std::string& src) {
        if (!dst || dstSize == 0)
            return;

        strncpy_s(dst, dstSize, src.c_str(), _TRUNCATE);
    }
}

static LateStaticInit InstallHooks([]() {
    TextNew.ReadLanguagesFromFile();

    CdeclEvent<AddressList<0x6A03E3, H_CALL>, PRIORITY_AFTER, ArgPickNone, void(const char*)> OnTextLoad;

    OnTextLoad += [] {
        TextNew.Load();
    };

    auto openFile = [](const char* a, const char* b) {
        char file[32];
        sprintf(file, "%s.gxt", TextNew.TextSwitch.text[MenuNew.TempSettings.language].gxt);

        if (!FileCheck(file)) {
            sprintf(file, "%s.gxt", "AMERICAN.GXT");
        }

        return CFileMgr::OpenFile(file, b);
    };
    patch::RedirectCall(0x6A0228, (int(__cdecl*)(const char*, const char*))openFile);
    patch::RedirectCall(0x69FD5A, (int(__cdecl*)(const char*, const char*))openFile);
});

void CTextNew::ReadLanguagesFromFile() {
    std::ifstream file(PLUGIN_PATH("VHud\\data\\languages.dat"));

    if (file.is_open()) {
        int id = 0;
        for (std::string line; getline(file, line);) {
            StripUtf8Bom(line);
            TrimInPlace(line);

            if (line.empty() || line[0] == '#' || line[0] == '[' || line[0] == ';')
                continue;

            char name[64]{};
            char gxt[64]{};
            char ini[64]{};

            if (sscanf(line.c_str(), "%63s %63s %63s", name, ini, gxt) != 3)
                continue;

            strcpy_s(TextSwitch.text[id].name, name);
            strcpy_s(TextSwitch.text[id].ini, ini);
            strcpy_s(TextSwitch.text[id].gxt, gxt);

            TextSwitch.count = id;
            id++;

            if (id >= 16)
                break;
        }
        file.close();
    }
}

void CTextNew::Load() {
    std::ifstream file;
    char textFile[512];
    const char* filePtr;
    sprintf(textFile, "VHud\\text\\%s.ini", TextNew.TextSwitch.text[MenuNew.TempSettings.language].ini);

    if (!FileCheck(PLUGIN_PATH(textFile)))
        filePtr = "VHud\\text\\english.ini";
    else
        filePtr = textFile;

    for (int i = 0; i < 512; i++) {
        TextList[i].str[0] = '\0';
        TextList[i].text[0] = '\0';
    }

    file.open(PLUGIN_PATH(filePtr), std::ios::in | std::ios::binary);
    if (file.is_open()) {
        int id = 0;

        for (std::string line; getline(file, line);) {
            StripUtf8Bom(line);

            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            std::string work = line;
            TrimInPlace(work);

            if (work.empty() || work[0] == '#' || work[0] == '[' || work[0] == ';')
                continue;

            size_t eq = work.find('=');
            if (eq == std::string::npos)
                continue;

            std::string key = work.substr(0, eq);
            std::string value = work.substr(eq + 1);
            TrimInPlace(key);
            TrimInPlace(value);

            if (key.empty())
                continue;

            SafeCopy(TextList[id].str, sizeof(TextList[id].str), key);
            SafeCopy(TextList[id].text, sizeof(TextList[id].text), value);
            id++;

            if (id >= 512)
                break;
        }
        file.close();
        VHudTextDebugLogOnce("TextNew: safe INI parser enabled for UTF-8 BOM and PT-BR text files");
    }
}

CTextRead CTextNew::GetText(int s) {
    return TextList[s];
}

CTextRead CTextNew::GetText(const char* str) {
    CTextRead result = CTextRead(str);

    if (*str == '\0')
        return result;

    for (int i = 0; i < 512; i++) {
        if (TextList[i].str[0] == str[0]
            && TextList[i].str[1] == str[1]
            && TextList[i].str[2] == str[2]
            && !faststrcmp(str, TextList[i].str, 3)) {
            result = GetText(i);
            break;
        }
    }
    return result;
}

char CTextNew::GetUpperCase(char c) {
    if (c >= 'a' && c <= 'z') {
       c = c - ('a' - 'A');
    }
    return c;
}

char CTextNew::GetLowerCase(char c) {
    if (c >= 'A' && c <= 'Z') {
        c = c - ('A' - 'a');
    }
    return c;
}

char* CTextNew::UpperCase(const char* s) {
    while (*s) {
        if (*s == '~') {
            s++;
            while (*s && *s != '~') s++;
            if (!*s)
                break;
        }
        *(char*)s = GetUpperCase(*s);
        s++;
    }

    return (char*)s;
}

char* CTextNew::LowerCase(const char* s) {
    while (*s) {
        if (*s == '~') {
            s++;
            while (*s && *s != '~') s++;
            if (!*s)
                break;
        }
        *(char*)s = GetLowerCase(*s);
        s++;
    }
    return (char*)s;
}
