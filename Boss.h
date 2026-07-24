#pragma once
#include "Object.h"
#include "Animator.h"
#include <cmath>
#include "audio.h"

enum class BossState {
    Idle,
    DownAttack,
    DashAttack,
    Hurt,
    Dead
};

class Boss : public GameObject {
private:
    BossState mState = BossState::Idle;
    bool mFacingRight = false;
    Animator mAnim;
    bool mHasSprites = false;

    GameObject* mTarget = nullptr;
    float mAITimer = 0.0f;
    float mAttackCD = 0.0f;
    float mAttackCDMax = 2.5f;
    int mNextAttack = 0;

    float mMoveSpeed = 160.0f;
    float mVelX = 0.0f, mVelY = 0.0f;
    float mGravity = 1500.0f;
    float mGroundY = 620.0f;
    bool mOnGround = true;

    float mDownTimer = 0.0f;
    float mDownActiveDur = 0.2f;     
    float mDownTotalDur = 1.5f; 
    bool  mDownHit = false;
    bool  mDownHasLanded = false;
    float mDownLandTimer = 0.0f;
    Vector2 mDownTarget;

    float mDashTimer = 0.0f;
    float mDashWarnDur = 0.25f;
    float mDashActiveDur = 0.30f;
    float mDashTotalDur = 0.55f;
    float mDashSpeed = 750.0f;
    bool  mDashHit = false;

    float mHP = 12.0f;
    float mMaxHP = 12.0f;
    bool  mInv = false;
    float mInvTimer = 0.0f;
    float mHurtTimer = 0.0f;
    float mHurtDur = 0.35f;

    void UpdateAI(float dt);
    void ApplyPhysics(float dt);
    void StartDownAttack();
    void UpdateDownAttack(float dt);
    void StartDashAttack();
    void UpdateDashAttack(float dt);
    void UpdateHurt(float dt);
    void UpdateAnim(float dt);
    void DrawFallback(int camX, int camY);

public:
    Boss(float x, float y) : GameObject(x, y) {
        mSize = { 80, 100 };
        mGroundY = y;
        mLayer = 4;
    }

    void SetTarget(GameObject* t) { mTarget = t; }
    void SetGroundY(float y)     { mGroundY = y; }

    void LoadSprites() {
        if (auto* a = Animator::LoadFrames(L"img/Boss/downattack", 2, 0.15f, false))
            mAnim.AddClip("downattack", a);

        if (auto* a = Animator::LoadFrames(L"img/Boss/dashattack", 2, 0.15f, false))
            mAnim.AddClip("dashattack", a);

        mHasSprites = mAnim.HasAnyClip();
    }

    void BeginPlay() override {
        mPosition = mOriginPosition;
    }

    void Update(float dt) override {
        if (mState == BossState::Dead) return;

        if (mInvTimer > 0) {
            mInvTimer -= dt;
            if (mInvTimer <= 0) mInv = false;
        }
        if (mAttackCD > 0) mAttackCD -= dt;

        if (mState == BossState::Hurt){ UpdateHurt(dt); return; }
        if (mState == BossState::DownAttack) { UpdateDownAttack(dt); return; }
        if (mState == BossState::DashAttack) { UpdateDashAttack(dt); return; }

        UpdateAI(dt);
        ApplyPhysics(dt);
        UpdateAnim(dt);
    }

    void Draw(int camX, int camY) override {
        if (mInv && ((int)(mInvTimer * 30) % 2 == 0)) return;

        if (mHasSprites) {
            mAnim.Render(mPosition, mFacingRight, camX, camY, 1.5f);
        } else {
            DrawFallback(camX, camY);
        }
    }

    RECT GetAttackBox() const {
        if (mState == BossState::DownAttack && mDownHasLanded &&
            mDownLandTimer < mDownActiveDur) {
            float cx = mPosition.x;
            float hw = 50.0f; 
            float hh = 124.0f;               
            return {
                (long)(cx - hw), (long)(mGroundY - hh * 2),
                (long)(cx + hw), (long)(mGroundY)
            };
        }
        if (mState == BossState::DashAttack &&
            mDashTimer >= mDashWarnDur &&
            mDashTimer <= mDashWarnDur + mDashActiveDur) {
            float cx = mPosition.x;
            float cy = mPosition.y;
            float hw = mSize.x * 0.5f;
            float hh = mSize.y * 0.5f;
            return {
                (long)(cx - hw), (long)(cy - hh),
                (long)(cx + hw), (long)(cy + hh)
            };
        }
        return { 0, 0, 0, 0 };
    }
    bool IsAttacking() const {
        if (mState == BossState::DownAttack)
            return mDownHasLanded && mDownLandTimer < mDownActiveDur;
        if (mState == BossState::DashAttack)
            return mDashTimer >= mDashWarnDur && mDashTimer <= mDashWarnDur + mDashActiveDur;
        return false;
    }

    void TakeDamage(float dmg) {
        if (mInv || mState == BossState::Dead) return;
        mHP -= dmg;
        mInv = true;
        mInvTimer = 0.6f;
        if (mHP <= 0) {
            mHP = 0;
            mState = BossState::Dead;
            return;
        }
        if (mState == BossState::DownAttack || mState == BossState::DashAttack) {
            mDownHit = false;
            mDashHit = false;
            mVelX = 0;
        }
        mState = BossState::Hurt;
        mHurtTimer = mHurtDur;
        mVelX = (mFacingRight ? -120.0f : 120.0f);
        mVelY = -200.0f;
        mOnGround = false;
    }

    bool IsDead()       const { return mState == BossState::Dead; }
    float GetHP()       const { return mHP; }
    float GetMaxHP()    const { return mMaxHP; }
    BossState GetState() const { return mState; }
};

inline void Boss::UpdateAI(float dt) {
    mAITimer += dt;
    if (!mTarget) return;

    float dx = mTarget->GetPosition().x - mPosition.x;
    mFacingRight = (dx > 0);

    if (mAttackCD <= 0 && mAITimer > 1.2f) {
        if (mNextAttack == 0) {
            StartDownAttack();
            mNextAttack = 1;
        } else {
            StartDashAttack();
            mNextAttack = 0;
        }
        mAttackCD = mAttackCDMax;
        mAITimer = 0;
        return;
    }

    if (mOnGround && std::abs(dx) > 100.0f) {
        mVelX = (dx > 0 ? 1.0f : -1.0f) * mMoveSpeed;
    } else {
        mVelX = 0;
    }
}

inline void Boss::ApplyPhysics(float dt) {
    if (!mOnGround) {
        mVelY += mGravity * dt;
        if (mVelY > 1200.0f) mVelY = 1200.0f;
    }
    mPosition.x += mVelX * dt;
    mPosition.y += mVelY * dt;

    if (mPosition.y >= mGroundY) {
        mPosition.y = mGroundY;
        mVelY = 0;
        mOnGround = true;
    } else {
        mOnGround = false;
    }

    if (mPosition.x < 30)  mPosition.x = 30;
    if (mPosition.x > 1250) mPosition.x = 1250;
}

inline void Boss::StartDownAttack() {
    Audio::PlaySFX(L"music/mantis_lord_down_slash.wav");
    mState = BossState::DownAttack;
    mDownTimer = 0;
    mDownHit = false;
    mDownHasLanded = false;
    mDownLandTimer = 0.0f;
    mVelX = 0;
    mVelY = 0;

    mPosition.y = 30.0f; 
    mOnGround = false;
    if (mTarget)
        mDownTarget = mTarget->GetPosition();
    mAnim.Play("downattack");
}

inline void Boss::UpdateDownAttack(float dt) {
    mDownTimer += dt;
    mAnim.Update(dt);

    if (!mDownHasLanded) {
        mVelY += mGravity * dt;
        mPosition.y += mVelY * dt;


        if (mPosition.y >= mGroundY) {
            mPosition.y = mGroundY;
            mVelY = 0;
            mOnGround = true;
            mDownHasLanded = true;
            mDownLandTimer = 0.0f;
        }
    } else {

        mDownLandTimer += dt;
        if (mDownLandTimer >= mDownActiveDur) {
            mDownHit = false;
            mPosition.y = mGroundY;
            mVelY = 0;
            mOnGround = true;
            mState = BossState::Idle;
            return;
        }
    }

    if (mDownTimer >= mDownTotalDur) {
        mDownHit = false;
        mPosition.y = mGroundY;
        mVelY = 0;
        mOnGround = true;
        mState = BossState::Idle;
    }
}

inline void Boss::StartDashAttack() {
    Audio::PlaySFX(_T("mantis_lord_horizontal_dash.wav"));
    mState = BossState::DashAttack;
    mDashTimer = 0;
    mDashHit = false;
    mVelX = (mFacingRight ? 1.0f : -1.0f) * mDashSpeed;
    mVelY = 0;
    mAnim.Play("dashattack");
}

inline void Boss::UpdateDashAttack(float dt) {
    mDashTimer += dt;
    mPosition.x += mVelX * dt;
    mAnim.Update(dt);

    if (!mOnGround) {
        mVelY += mGravity * dt;
        mPosition.y += mVelY * dt;
        if (mPosition.y >= mGroundY) {
            mPosition.y = mGroundY;
            mVelY = 0;
            mOnGround = true;
        }
    }

    if (mPosition.x < 30)  { mPosition.x = 30;  mVelX = 0; }
    if (mPosition.x > 1250) { mPosition.x = 1250; mVelX = 0; }

    if (mDashTimer >= mDashTotalDur) {
        mVelX = 0;
        mState = BossState::Idle;
    }
}

inline void Boss::UpdateHurt(float dt) {
    mHurtTimer -= dt;
    mVelY += mGravity * dt;
    mVelX *= 0.85f;
    mPosition.x += mVelX * dt;
    mPosition.y += mVelY * dt;

    if (mPosition.y >= mGroundY) {
        mPosition.y = mGroundY;
        mVelY = 0;
        mVelX = 0;
        mOnGround = true;
    }

    if (mHurtTimer <= 0) {
        mState = BossState::Idle;
    }
}

inline void Boss::UpdateAnim(float dt) {
    switch (mState) {
    case BossState::DownAttack:
    case BossState::DashAttack:
        return;
    default:
        mAnim.Update(dt);
        return;
    }
}
inline void Boss::DrawFallback(int camX, int camY) {
    int sx = (int)(mPosition.x - camX);
    int sy = (int)(mPosition.y - camY);
    int hw = (int)(mSize.x * 0.5f);
    int hh = (int)(mSize.y * 0.5f);

    COLORREF col;
    switch (mState) {
    case BossState::DownAttack: col = RGB(255, 80, 20);  break;
    case BossState::DashAttack: col = RGB(255, 200, 20); break;
    case BossState::Hurt: col = RGB(255, 60, 60);  break;
    case BossState::Dead: col = RGB(80, 80, 80);   break;
    default: col = RGB(180, 40, 40);  break;
    }

    setfillcolor(col);
    setlinecolor(RGB(255, 200, 100));
    fillrectangle(sx - hw, sy - hh, sx + hw, sy + hh);

    setfillcolor(RGB(255, 255, 200));
    int eyeDir = mFacingRight ? 18 : -18;
    solidcircle(sx + eyeDir, sy - 20, 7);
    setfillcolor(RGB(0, 0, 0));
    solidcircle(sx + eyeDir + (mFacingRight ? 3 : -3), sy - 20, 3);

}
