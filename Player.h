#pragma once
#include "Object.h"
#include "Animator.h"
#include <algorithm>
#include <string>
#include "audio.h"
enum class PlayerState {Idle, Running, Jumping, Falling, Attacking, Dashing, Hurt, Dead};
class Player : public GameObject {
private:
    PlayerState mState = PlayerState::Idle;
    bool mOnGround = true;//是否在地面
    bool mFacingRight = true;//朝向右边
    float mVelX = 0.0f, mVelY = 0.0f;
    float mSpeed = 350.0f, mJumpForce = 520.0f, mGravity = 1500.0f;
    float mGroundY = 580.0f;
    float mDashSpeed = 750.0f, mDashDur = 0.18f;
    float mDashCD = 0.0f, mDashCDMax = 0.6f, mDashTimer = 0.0f;
    float mAtkTimer = 0.0f, mAtkStartup = 0.08f, mAtkActiveEnd = 0.18f, mAtkDuration = 0.35f;
    float mAtkCD = 0.0f, mAtkCDMax = 0.5f;  //攻击冷却，防止长按连发
    bool mAtkActive = false;
    bool mIsDownAttack = false;
    float mAtkOffsetX = 25.0f, mAtkOffsetY = -5.0f;
    Vector2 mAtkBoxSize{ 40, 36 };
    float mHP = 5.0f;
    float mMaxHP = 5.0f;
    bool mInv = false;
    float mInvTimer = 0.0f, mHurtTimer = 0.0f;
    Animator mAnim, mFxAnim;
    bool mHasSprites = false;
    bool mHasFxSprites = false;
    void HandleInput(float dt) {
        float inputX = 0.0f;
        if (GetAsyncKeyState('A') & 0x8000) inputX -= 1.0f;
        if (GetAsyncKeyState('D') & 0x8000) inputX += 1.0f;
        if (inputX > 0) mFacingRight = true;
        if (inputX < 0) mFacingRight = false;
        mVelX = inputX * mSpeed;
        //先设定基础地面状态
        if (mOnGround)
            mState = (inputX != 0.0f) ? PlayerState::Running : PlayerState::Idle;
        //再处理会覆盖状态的动作
        if (mOnGround && (GetAsyncKeyState('K') & 0x8000)) {
            mVelY = -mJumpForce;
            mOnGround = false;
            mState = PlayerState::Jumping;
        }
        if (GetAsyncKeyState('J') & 0x8000) StartAttack();
        if (GetAsyncKeyState('L') & 0x8000) StartDash();
    }
    void ApplyPhysics(float dt) {
        if (!mOnGround) {
            mVelY += mGravity * dt;
            if (mVelY > 1000.0f) mVelY = 1000.0f;
        }
        mPosition.x += mVelX * dt;
        mPosition.y += mVelY * dt;
        if (mPosition.y >= mGroundY) {
            mPosition.y = mGroundY;
            mVelY = 0.0f;
            mOnGround = true;
            if (mState == PlayerState::Jumping || mState == PlayerState::Falling)
                mState = PlayerState::Idle;
        }
        else {
            mOnGround = false;
            //不覆盖攻击/闪避/受伤等战斗状态，防止刚触发的攻击被物理帧取消
            if (mState != PlayerState::Attacking && mState != PlayerState::Dashing && mState != PlayerState::Hurt)
                mState = (mVelY < 0) ? PlayerState::Jumping : PlayerState::Falling;
        }
        if (mPosition.x < 15.0f)  mPosition.x = 15.0f;
        if (mPosition.x > 1265.0f) mPosition.x = 1265.0f;
    }
    void StartAttack() {
        if (mState == PlayerState::Attacking || mAtkCD > 0.0f) return;
        Audio::PlaySFX(_T("music/sword.wav"));
        bool up = GetAsyncKeyState('W') & 0x8000;
        bool down = GetAsyncKeyState('S') & 0x8000;
        mState = PlayerState::Attacking;
        mAtkTimer = 0.0f;
        mAtkCD = mAtkCDMax;  // 开始攻击冷却
        mAtkActive = false;
        mVelX = 0.0f;
        mIsDownAttack = down;
        if (up) {
            mAtkOffsetX = 0.0f;   mAtkOffsetY = -55.0f;
            mAtkBoxSize = { 70, 60 };
        }
        else if (down) {
            mAtkOffsetX = 20.0f;  mAtkOffsetY = 35.0f;
            mAtkBoxSize = { 70, 50 };
            if (!mOnGround) mVelY = 350.0f;
        }
        else {
            mAtkOffsetX = 30.0f;  mAtkOffsetY = -5.0f;
            mAtkBoxSize = { 60, 50 };
        }
        //选择动画
        std::string animName = "attack";
        if (up)   animName = "attack_up";
        if (down) animName = "attack_down";
        mAnim.Play(animName);
        //选择特效
        if (mHasFxSprites) {
            std::string fxName = "attack_fx";
            if (up)   fxName = "attack_up_fx";
            if (down) fxName = "attack_down_fx";
            mFxAnim.Play(fxName);
        }
    }
    void UpdateAttack(float dt) {
        mAtkTimer += dt;
        mAtkActive = (mAtkTimer >= mAtkStartup && mAtkTimer <= mAtkActiveEnd);
        if (!mOnGround) {
            mVelY += mGravity * dt;
            mPosition.y += mVelY * dt;
        }
        if (mPosition.y >= mGroundY) Land(mGroundY);
        mAnim.Update(dt);
        if (mHasFxSprites) mFxAnim.Update(dt);
        if (mAtkTimer >= mAtkDuration) {
            mAtkActive = false;
            mState = mOnGround ? PlayerState::Idle : PlayerState::Falling;
        }
    }
    void StartDash() {
        if (mDashCD > 0.0f || mState == PlayerState::Dashing) return;
        Audio::PlaySFX(_T("music/hero_dash.wav"));
        mDashCD = mDashCDMax;
        mDashTimer = mDashDur;
        mState = PlayerState::Dashing;
        mInv = true;
        mInvTimer = mDashDur + 0.05f;
        mVelX = mFacingRight ? mDashSpeed : -mDashSpeed;
        mVelY = 0.0f;
        mAnim.Play("dash");  //启动冲刺动画
    }
    void UpdateDash(float dt) {
        mDashTimer -= dt;
        mPosition.x += mVelX * dt;
        if (!mOnGround) {
            mVelY += mGravity * 0.3f * dt;
            mPosition.y += mVelY * dt;
        }
        if (mPosition.y >= mGroundY) Land(mGroundY);
        mAnim.Update(dt);  //更新冲刺动画
        if (mDashTimer <= 0.0f) {
            mVelX = 0.0f;
            mState = mOnGround ? PlayerState::Idle : PlayerState::Falling;
        }
    }
    void UpdateHurt(float dt) {
        mHurtTimer -= dt;
        mVelY += mGravity * dt;
        mVelX *= 0.9f;
        mPosition.x += mVelX * dt;
        mPosition.y += mVelY * dt;
        if (mPosition.y >= mGroundY) { Land(mGroundY); mVelX = 0.0f; }
        if (mHurtTimer <= 0.0f)
            mState = mOnGround ? PlayerState::Idle : PlayerState::Falling;
    }
    void UpdateAnim(float dt) {
        std::string name;
        switch (mState) {
        case PlayerState::Idle:      name = "idle";   break;
        case PlayerState::Running:   name = "run";    break;
        case PlayerState::Jumping:
        case PlayerState::Falling:   name = "jump";   break;
        //攻击动画已由StartAttack设置，这里不再覆盖
        case PlayerState::Attacking:
            mAnim.Update(dt);
            return;
        case PlayerState::Dashing:   name = "dash";   break;
        case PlayerState::Hurt:      name = "hurt";   break;
        default: return;
        }
        mAnim.Play(name);
        mAnim.Update(dt);
    }
    void DrawFallback(int camX, int camY) {
        int sx = (int)(mPosition.x - camX);
        int sy = (int)(mPosition.y - camY);
        int hw = 15, hh = 32;
        COLORREF col;
        switch (mState) {
        case PlayerState::Attacking: col = RGB(255, 140, 30); break;
        case PlayerState::Dashing: col = RGB(60, 220, 220); break;
        case PlayerState::Hurt: col = RGB(255, 60, 60);  break;
        case PlayerState::Dead: col = RGB(80, 80, 80);   break;
        default: col = mOnGround ? RGB(60, 140, 240) : RGB(230, 200, 50); break;
        }
        setfillcolor(col);
        setlinecolor(WHITE);
        fillrectangle(sx - hw, sy - hh, sx + hw, sy + hh);
        setfillcolor(WHITE);
        int ex = sx + (mFacingRight ? 10 : -10);
        solidcircle(ex, sy - 10, 4);
        setfillcolor(BLACK);
        solidcircle(ex + (mFacingRight ? 2 : -2), sy - 10, 2);
        if (mAtkActive) {
            RECT ab = GetAttackBox();
            ab.left -= camX; ab.right -= camX;
            ab.top -= camY; ab.bottom -= camY;
            setlinecolor(YELLOW);
            fillrectangle(ab.left, ab.top, ab.right, ab.bottom);
        }
        if (mState == PlayerState::Dashing) {
            setlinecolor(RGB(60, 220, 220));
            for (int i = 1; i <= 3; ++i) {
                int bx = sx - (mFacingRight ? i * 15 : -i * 15);
                line(bx - hw, sy - hh, bx + hw, sy + hh);
            }
        }
    }
public:
    Player(float x, float y) : GameObject(x, y) {
        mSize = { 48, 64 };
        mGroundY = y;//存储地面的y坐标
    }
    void LoadSprites() {
        if (auto* a = Animator::LoadStrip(_T("img/knight/idle/idle.png"), {30, 30, 30, 30}, 0.12f))
            mAnim.AddClip("idle", a);
        if (auto* a = Animator::LoadFrames(_T("img/knight/run"), 6, 0.08f))
            mAnim.AddClip("run", a);
        if (auto* a = Animator::LoadStrip(_T("img/knight/jump/jump.png"), {41, 40, 33, 40, 43, 42}, 0.10f))
            mAnim.AddClip("jump", a);
        if (auto* a = Animator::LoadFrames(_T("img/knight/attack"), 5, 0.06f, false))
            mAnim.AddClip("attack", a);
        if (auto* a = Animator::LoadFrames(_T("img/knight/dash"), 3, 0.06f, false))
            mAnim.AddClip("dash", a);
        if (auto* a = Animator::LoadFrames(_T("img/knight/hurt"), 4, 0.10f, false))
            mAnim.AddClip("hurt", a);

        if (auto* a = Animator::LoadStrip(_T("img/knight/Attack_up/Attack_up.png"), {38, 63, 58, 49, 41}, 0.12f, false))
            mAnim.AddClip("attack_up", a);
        if (auto* a = Animator::LoadStrip(_T("img/knight/Attack_down/Attack_down.png"), {35, 70, 56, 42, 47}, 0.12f, false))
            mAnim.AddClip("attack_down", a);
        if (auto* a = Animator::LoadFrames(_T("img/knight/attackeffect"), 2, 0.12f, false))
            mFxAnim.AddClip("attack_fx", a);
        if (auto* a = Animator::LoadFrames(_T("img/knight/attackeffect_up"), 2, 0.12f, false))
            mFxAnim.AddClip("attack_up_fx", a);
        if (auto* a = Animator::LoadFrames(_T("img/knight/attackeffect_down"), 2, 0.12f, false))
            mFxAnim.AddClip("attack_down_fx", a);

        mHasSprites = mAnim.HasAnyClip();
        mHasFxSprites = mFxAnim.HasAnyClip();
    }
    void BeginPlay() override {
        mPosition = mOriginPosition;
    }

    void Update(float dt) override {
        // 输入移动
        if (mState == PlayerState::Dead) return;
        if (mDashCD > 0) mDashCD -= dt;
        if (mAtkCD > 0) mAtkCD -= dt;
        if (mInvTimer > 0) {
            mInvTimer -= dt;
            if (mInvTimer <= 0) mInv = false;
        }
        if (mState == PlayerState::Hurt) { UpdateHurt(dt); return; }
        if (mState == PlayerState::Dashing) { UpdateDash(dt); return; }
        if (mState == PlayerState::Attacking) { UpdateAttack(dt); return; }
        HandleInput(dt);
        ApplyPhysics(dt);
        UpdateAnim(dt);
    }

    void Draw(int camX, int camY) override {
        if (mInv && ((int)(mInvTimer * 30) % 2 == 0)) return;
        // 先画角色
        if (mHasSprites) {
            mAnim.Render(mPosition, mFacingRight, camX, camY);
        }
        else {
            DrawFallback(camX, camY);
        }
        // 再画刀光特效
        if (mHasFxSprites && mState == PlayerState::Attacking) {
            mFxAnim.Render(mPosition, mFacingRight, camX, camY);
        }
    }
    RECT GetAttackBox() const {
        if (!mAtkActive) return { 0, 0, 0, 0 };
        float cx = mPosition.x + (mFacingRight ? mAtkOffsetX : -mAtkOffsetX);
        float cy = mPosition.y + mAtkOffsetY;
        return {(long)(cx - mAtkBoxSize.x * 0.5f),(long)(cy - mAtkBoxSize.y * 0.5f),(long)(cx + mAtkBoxSize.x * 0.5f),(long)(cy + mAtkBoxSize.y * 0.5f)};
    }
    bool IsAttacking() const { return mAtkActive; }
    void TakeDamage(float dmg, float knockDir) {
        if (mInv || mState == PlayerState::Dead) return;
        mHP -= 1.0f;
        mInv = true;
        mInvTimer = 0.8f;
        mVelX = knockDir * 250.0f;
        mVelY = -200.0f;
        mOnGround = false;
        mState = PlayerState::Hurt;
        mHurtTimer = 0.35f;
        if (mHP <= 0) { mHP = 0; mState = PlayerState::Dead; }
    }
    float GetHP() const { return mHP; }
    bool IsDead() const { return mState == PlayerState::Dead; }
    bool IsOnGround() const { return mOnGround; }
    float GetMaxHP() const { return mMaxHP; }
    PlayerState GetState()   const { return mState; }
    void SetGroundY(float y) { mGroundY = y; }
    void Land(float groundY) {
        mPosition.y = groundY;
        mVelY = 0.0f;
        mOnGround = true;
        if (mState != PlayerState::Attacking && mState != PlayerState::Hurt && mState != PlayerState::Dashing)
            mState = PlayerState::Idle;
    }
    void PogoBounce() {
        if (!mOnGround && mState == PlayerState::Attacking && mIsDownAttack) {
            mVelY = -400.0f;
            mAtkTimer = mAtkDuration;
        }
    }
};