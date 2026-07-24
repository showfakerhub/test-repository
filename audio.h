#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <string>
#pragma comment(lib, "winmm.lib")

class Audio {
public:
    static void PlayBGM(const std::wstring& path) {
        std::wstring cmd = L"open \"" + path + L"\" type mpegvideo alias bgm";
        mciSendString(cmd.c_str(), NULL, 0, NULL);
        mciSendString(L"play bgm repeat", NULL, 0, NULL);
    }

    static void StopBGM() {
        mciSendString(L"close bgm", NULL, 0, NULL);
    }
    static void PlaySFX(const std::wstring& path) {
        static int id = 0;
        std::wstring alias = L"sfx" + std::to_wstring(id++);
        std::wstring type = L"mpegvideo";
        if (path.size() >= 4) {
            std::wstring ext = path.substr(path.size() - 4);
            if (ext == L".wav" || ext == L".WAV")
                type = L"waveaudio";
        }
        std::wstring cmd = L"open \"" + path + L"\" type " + type + L" alias " + alias;
        mciSendString(cmd.c_str(), NULL, 0, NULL);
        cmd = L"play " + alias;
        mciSendString(cmd.c_str(), NULL, 0, NULL);
    }

    static void SetVolume(int vol) {
        std::wstring cmd = L"setaudio bgm volume to " + std::to_wstring(vol);
        mciSendString(cmd.c_str(), NULL, 0, NULL);
    }
};