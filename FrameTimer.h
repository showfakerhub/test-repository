#pragma once
#include <chrono>
//该.h文件旨在完成帧数计时器，用来计算帧数完成程序
class FrameTimer {
private:
    using Clock = std::chrono::high_resolution_clock;
    Clock::time_point mStartTime;            // 程序启动时刻
    Clock::time_point mLastFrame;            // 上一帧时刻
    float mDeltaTime = 0.0f;                 // 当前帧耗时
    float mTotalTime = 0.0f;                 // 总时长
    int mFrameCount = 0;                     // 帧计数
    int mFPS = 0;                            // 每秒帧数
    float mFPSAccumulator = 0.0f;            // FPS统计累加器 
public:
    //Clock::now是一个静态函数，返回启动帧的时刻，然后让上一帧的时刻等于启动帧的时刻
    FrameTimer() {
        mStartTime = Clock::now();
        mLastFrame = mStartTime;
    }
    //一秒刷新一下FPS
    void Tick() {
        auto now = Clock::now();
        std::chrono::duration<float> elapsed = now - mLastFrame;
        mLastFrame = now;
        mDeltaTime = elapsed.count();
        if (mDeltaTime > 0.1f) mDeltaTime = 0.1f;
        mTotalTime += mDeltaTime;
        mFrameCount++;
        mFPSAccumulator += mDeltaTime;
        if (mFPSAccumulator >= 1.0f) {
            mFPS = mFrameCount;
            mFrameCount = 0;
            mFPSAccumulator -= 1.0f;
        }
    }

    float getDeltaTime() const { return mDeltaTime; }
    float getTotalTime() const { return mTotalTime; }
    int getFPS() const { return mFPS; }
};