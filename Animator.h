#pragma once
#include <easyx.h>
#include <string>
#include <map>
#include <vector>
#include <cstring>
#include "Vector2.h"
struct AnimFrame {
    IMAGE* tex = nullptr;
    IMAGE* texFlipped = nullptr;
    int width = 0;
    int height = 0;

    ~AnimFrame() {
        if (tex) { delete tex; tex = nullptr; }
        if (texFlipped) { delete texFlipped; texFlipped = nullptr; }
    }
};
struct Animation {
    std::vector<AnimFrame*> frames;
    float framedur = 0.1f;
    bool  loop = true;

    ~Animation() {
        for (auto* f : frames) delete f;
        frames.clear();
    }
};

inline BOOL WINAPI DynAlphaBlend(
    HDC hdcDst, int xD, int yD, int wD, int hD,
    HDC hdcSrc, int xS, int yS, int wS, int hS,
    BLENDFUNCTION bf)
{
    static decltype(AlphaBlend)* pFn = nullptr;
    if (!pFn) {
        HMODULE m = LoadLibraryW(L"Msimg32.dll");
        if (m) pFn = (decltype(AlphaBlend)*)GetProcAddress(m, "AlphaBlend");
    }
    if (pFn)
        return pFn(hdcDst, xD, yD, wD, hD, hdcSrc, xS, yS, wS, hS, bf);
    return BitBlt(hdcDst, xD, yD, wD, hD, hdcSrc, xS, yS, SRCCOPY);
}

inline void FlipImage(IMAGE* src, IMAGE* dst) {
    int w = src->getwidth(), h = src->getheight();
    dst->Resize(w, h);
    DWORD* s = (DWORD*)GetImageBuffer(src);
    DWORD* d = (DWORD*)GetImageBuffer(dst);
    if (!s || !d) return;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            d[y * w + x] = s[y * w + (w - 1 - x)];
}

class Animator {
public:
    void AddClip(const std::string& name, Animation* clip) {
        auto it = mClips.find(name);
        if (it != mClips.end()) delete it->second;
        mClips[name] = clip;
    }

    void Play(const std::string& name) {
        if (name == mCurName && !mFinished) return;  //如果动画已播完，允许重新触发
        auto it = mClips.find(name);
        if (it == mClips.end()) return;
        mCurName = name;
        mCurClip = it->second;
        mCurFrame = 0;
        mTimer = 0.0f;
        mFinished = false;
    }

    void Update(float dt) {
        if (!mCurClip) return;
        mTimer += dt;
        while (mTimer >= mCurClip->framedur) {
            mTimer -= mCurClip->framedur;
            mCurFrame++;
            if (mCurFrame >= (int)mCurClip->frames.size()) {
                if (mCurClip->loop) {
                    mCurFrame = 0;
                }
                else {
                    mCurFrame = (int)mCurClip->frames.size() - 1;
                    mFinished = true;
                    break;
                }
            }
        }
    }
    //渲染
    void Render(const Vector2& worldPos, bool facingRight,
        int camX, int camY, float scale = 1.0f) const {
        if (!mCurClip || mCurClip->frames.empty()) return;

        auto* frame = mCurClip->frames[mCurFrame];
        IMAGE* src = facingRight ? frame->tex : frame->texFlipped;
        if (!src) src = frame->tex;
        if (!src) return;

        int sw = frame->width;
        int sh = frame->height;
        int dw = (int)(sw * scale);
        int dh = (int)(sh * scale);
        int dx = (int)(worldPos.x - camX - dw * 0.5f);
        int dy = (int)(worldPos.y - camY - dh * 0.5f);

        HDC hdcDst = GetImageHDC(GetWorkingImage());
        HDC hdcSrc = GetImageHDC(src);
        BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        DynAlphaBlend(hdcDst, dx, dy, dw, dh, hdcSrc, 0, 0, sw, sh, bf);
    }

    bool IsFinished() const { return mFinished; }
    bool HasAnyClip() const { return !mClips.empty(); }
    //加载单张的图片作为每一帧
    static Animation* LoadFrames(
        const std::wstring& folderPath,
        int frameCount,
        float framedur,
        bool loop = true,
        const std::wstring& ext = L".png")
    {
        auto* clip = new Animation();
        clip->framedur = framedur;
        clip->loop = loop;

        for (int i = 0; i < frameCount; ++i) {
            std::wstring path = folderPath + L"/" + std::to_wstring(i) + ext;

            IMAGE* img = new IMAGE();
            loadimage(img, path.c_str());
            if (img->getwidth() == 0) {
                delete img;
                continue;
            }

            IMAGE* flipped = new IMAGE();
            FlipImage(img, flipped);

            auto* frame = new AnimFrame();
            frame->tex = img;
            frame->texFlipped = flipped;
            frame->width = img->getwidth();
            frame->height = img->getheight();

            clip->frames.push_back(frame);
        }

        if (clip->frames.empty()) {
            delete clip;
            return nullptr;
        }
        return clip;
    }
    //加载精灵图
    static Animation* LoadStrip(
        const std::wstring& path,
        const std::vector<int>& widths,
        float framedur,
        bool loop = true)
    {
        IMAGE* sheet = new IMAGE();
        loadimage(sheet, path.c_str());
        if (sheet->getwidth() == 0) {
            delete sheet;
            return nullptr;
        }
        int fh = sheet->getheight();
        int sheetW = sheet->getwidth();
        DWORD* sheetBuf = (DWORD*)GetImageBuffer(sheet);
        if (!sheetBuf) {
            delete sheet;
            return nullptr;
        }
        auto* clip = new Animation();
        clip->framedur = framedur;
        clip->loop = loop;
        int x = 0;
        for (int w : widths) {
            if (x + w > sheetW) break;
            IMAGE* frameImg = new IMAGE();
            frameImg->Resize(w, fh);
            DWORD* dstBuf = (DWORD*)GetImageBuffer(frameImg);
            if (!dstBuf) {
                delete frameImg;
                x += w;
                continue;
            }

            for (int y = 0; y < fh; ++y) {
                memcpy(dstBuf + y * w, sheetBuf + y * sheetW + x, w * sizeof(DWORD));
            }

            IMAGE* flipped = new IMAGE();
            FlipImage(frameImg, flipped);
            auto* frame = new AnimFrame();
            frame->tex = frameImg;
            frame->texFlipped = flipped;
            frame->width = w;
            frame->height = fh;
            clip->frames.push_back(frame);
            x += w;
        }
        delete sheet;
        if (clip->frames.empty()) {
            delete clip;
            return nullptr;
        }
        return clip;
    }

private:
    std::map<std::string, Animation*> mClips;
    Animation* mCurClip = nullptr;
    std::string mCurName;
    int   mCurFrame = 0;
    float mTimer = 0.0f;
    bool  mFinished = true;
};