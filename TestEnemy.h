#pragma once
#pragma once
#include "Object.h"

class TestEnemy : public GameObject {
public:
    TestEnemy(float x, float y) : GameObject(x, y) {
        mSize = { 40, 40 };
        mLayer = 5;  // 敌人在较低层（渲染在玩家下面）
        mDirection = (rand() % 2 == 0) ? 1.0f : -1.0f;
    }

    void Update(float deltaTime) override {
        // 左右巡逻
        mPosition.x += mDirection * mPatrolSpeed * deltaTime;

        // 碰墙回头
        if (mPosition.x < 20 || mPosition.x > 940) {
            mDirection *= -1.0f;
        }
    }

    void Draw() override {
        RECT r = GetWorldRect();

        // 红色方块
        setfillcolor(RGB(220, 70, 50));
        setlinecolor(RGB(255, 180, 100));
        fillrectangle(r.left, r.top, r.right, r.bottom);

        // 眼睛
        setfillcolor(RGB(255, 255, 255));
        int eyeOffset = (mDirection > 0) ? 10 : -10;
        solidcircle((int)(mPosition.x + eyeOffset), (int)(mPosition.y - 5), 5);
        setfillcolor(RGB(0, 0, 0));
        solidcircle((int)(mPosition.x + eyeOffset + 2), (int)(mPosition.y - 5), 2);
    }

private:
    float mPatrolSpeed = 200.0f;
    float mDirection = 1.0f;
};