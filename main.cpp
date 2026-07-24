#include "audio.h"
#include <easyx.h>
#include <thread>
#include <string>
#include "FrameTimer.h"
#include <chrono>
#include <tchar.h>
#include "Player.h"
#include "Boss.h"
enum class GameScene { Title, Help, Boss, win,lose };
IMAGE imgTitle, imgHelp, imgBoss,imgWin,imgLose;
bool goTitle = false;
bool goHelp = false;
bool goBoss = false;
bool goWin = false;
bool goLose = false;
//实现背景的转换
IMAGE imgHpBar;
bool gHpBarOK = false;
Player* gPlayer = nullptr;
Boss* gBoss   = nullptr;
bool Pressed(int vk, bool& prev) {
    bool cur = (GetAsyncKeyState(vk) & 0x8000) != 0;
    bool ret = cur && !prev;
    prev = cur;
    return ret;
}
bool AnyKeyPressed() {
    for(int k = 'A'; k <= 'Z'; ++k)
        if (GetAsyncKeyState(k) & 0x8000) return true;
    if(GetAsyncKeyState(VK_SPACE) & 0x8000) return true;
    if(GetAsyncKeyState(VK_UP) & 0x8000) return true;
    if(GetAsyncKeyState(VK_DOWN) & 0x8000) return true;
    if(GetAsyncKeyState(VK_LEFT) & 0x8000) return true;
    if(GetAsyncKeyState(VK_RIGHT) & 0x8000) return true;
    return false;
}
void EnterPlayScene() {
    const float ground = 620.0f;
    gPlayer = new Player(640.0f, ground);
    gPlayer->SetGroundY(ground);
    gPlayer->LoadSprites();

    gBoss = new Boss(1000.0f, ground - 10.0f);
    gBoss->SetGroundY(ground);
    gBoss->SetTarget(gPlayer);
    gBoss->LoadSprites();
}
void LeavePlayScene() {
    if (gPlayer) { delete gPlayer; gPlayer = nullptr; }
    if (gBoss)   { delete gBoss;   gBoss   = nullptr; }
}
void DrawBossUI(Boss* b) {
    const int barX = 1280 - 320, barY = 20;
    const int barW = 300, barH = 20;
    float ratio = b->GetHP() / b->GetMaxHP();
    if (ratio < 0) ratio = 0;

    //背景
    setfillcolor(RGB(40, 40, 40));
    setlinecolor(RGB(120, 120, 120));
    fillrectangle(barX, barY, barX + barW, barY + barH);

    //血量条
    int fillW = (int)(barW * ratio);
    COLORREF hpColor;
    if (ratio > 0.5f) hpColor = RGB(200, 40, 40);
    else if (ratio > 0.25f) hpColor = RGB(220, 140, 30);
    else hpColor = RGB(220, 50, 20);
    setfillcolor(hpColor);
    setlinecolor(hpColor);
    fillrectangle(barX, barY, barX + fillW, barY + barH);

    //Boss 名称
    settextcolor(RGB(255, 220, 180));
    setbkmode(TRANSPARENT);
    outtextxy(barX, barY - 18, _T("BOSS"));
}

void DrawUI(Player* p) {
    if (p->IsDead()) return;
    const int barX = 20, barY = 20;
    if (gHpBarOK) {
        int imgW = imgHpBar.getwidth();
        int imgH = imgHpBar.getheight();
        int fw = imgW / 5;
        int frame = (int)(p->GetMaxHP() - p->GetHP());
        if (frame < 0) frame = 0;
        if (frame > 4) frame = 4;

        HDC hdcDst = GetImageHDC(GetWorkingImage());
        HDC hdcSrc = GetImageHDC(&imgHpBar);
        BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        DynAlphaBlend(hdcDst, barX, barY, fw, imgH, hdcSrc, frame * fw, 0, fw, imgH, bf);
    }
}
int main() {
    const int w = 1280;
    const int h = 720;

    initgraph(w, h);
    SetWindowText(GetHWnd(), _T("螳螂誓约"));

    BeginBatchDraw();

    loadimage(&imgTitle, _T("img/background/title.png"));
    loadimage(&imgHelp, _T("img/background/help.png"));
    loadimage(&imgBoss, _T("img/background/background.png"));
    loadimage(&imgWin, _T("img/background/win.png"));
    loadimage(&imgLose, _T("img/background/lose.png"));
    goWin = (imgWin.getwidth() > 0);
    goLose = (imgLose.getwidth() > 0);
    goTitle = (imgTitle.getwidth() > 0);
    goHelp = (imgHelp.getwidth() > 0);
    goBoss = (imgBoss.getwidth() > 0);

    loadimage(&imgHpBar, _T("img/knight/blood.png"));
    gHpBarOK = (imgHpBar.getwidth() > 0);
    FrameTimer timer;
    GameScene scene = GameScene::Title;
    bool running = true;
    bool prevESC = false;
    bool prevAny = false;
    Audio::PlayBGM(_T("music/Title.wav"));
    while (running) {
        timer.Tick();
        float dt = timer.getDeltaTime();

        bool pressedESC = Pressed(VK_ESCAPE, prevESC);
        bool curAny = AnyKeyPressed();
        bool pressedAny = curAny && !prevAny;
        prevAny = curAny;

        switch (scene) {
        case GameScene::Title:
            if (pressedAny) scene = GameScene::Help;
            if (pressedESC) running = false;
            break;
        case GameScene::Help:
            if (pressedAny) {
                Audio::StopBGM();
                Audio::PlayBGM(_T("music/mantislords.wav"));
                scene = GameScene::Boss;
                EnterPlayScene();
            }
            if (pressedESC) running = false;
            break;
        case GameScene::Boss:
            if (pressedESC)
            {
                LeavePlayScene();
                scene = GameScene::Title;
                Audio::StopBGM();
                Audio::PlayBGM(_T("music/Title.wav"));
            }
            if(gPlayer && (GetAsyncKeyState('R') & 0x8000)) {
                gPlayer->SetPosition(Vector2(640.0f, 620.0f));
                gPlayer->SetGroundY(620.0f);
            }
            break;
        
        }
        if (scene == GameScene::Boss && gPlayer) {
            gPlayer->Update(dt);
            if (gBoss && !gBoss->IsDead()) {
                gBoss->Update(dt);
                //玩家攻击→Boss 受伤
                if (gPlayer->IsAttacking()) {
                    RECT pa = gPlayer->GetAttackBox();
                    RECT br = gBoss->GetWorldRect();
                    if (pa.right > br.left && pa.left < br.right &&
                        pa.bottom > br.top && pa.top < br.bottom) {
                        gBoss->TakeDamage(1.0f);
                        gPlayer->PogoBounce();  //下劈弹跳，没有下劈是不对的
                    }
                }
                //Boss 攻击→玩家受伤
                //分为两种：下落攻击，冲刺攻击，之后还有接触伤害
                if (gBoss->IsAttacking() && !gPlayer->IsDead()) {
                    RECT ba = gBoss->GetAttackBox();
                    RECT pr = gPlayer->GetWorldRect();
                    if (ba.right > pr.left && ba.left < pr.right &&
                        ba.bottom > pr.top && ba.top < pr.bottom) {
                        float knockDir = (gPlayer->GetPosition().x > gBoss->GetPosition().x) ? 1.0f : -1.0f;
                        gPlayer->TakeDamage(1.0f, knockDir);
                    }
                }
                //Boss 接触伤害（身体碰到碰撞箱就受伤）
                if (!gPlayer->IsDead()) {
                    RECT bBody = gBoss->GetWorldRect();
                    RECT pBody = gPlayer->GetWorldRect();
                    if (pBody.right > bBody.left && pBody.left < bBody.right &&
                        pBody.bottom > bBody.top && pBody.top < bBody.bottom) {
                        float knockDir = (gPlayer->GetPosition().x > gBoss->GetPosition().x) ? 1.0f : -1.0f;
                        gPlayer->TakeDamage(1.0f, knockDir);
                    }
                    if (gPlayer->IsDead()) {
                        Audio::StopBGM();
                        scene = GameScene::lose;
                    }
                    if (gBoss->IsDead()) {
                        Audio::StopBGM();
                        scene = GameScene::win;
                    }
                }
            }
        }
        cleardevice();
        switch (scene) {
        case GameScene::Title:
            if (goTitle) putimage(0, 0, &imgTitle);
            break;
        case GameScene::Help:
            if (goHelp) putimage(0, 0, &imgHelp);
            break;
        case GameScene::Boss:
            if (goBoss) putimage(0, 0, &imgBoss);
            setlinecolor(RGB(80, 70, 60));
            line(0, 620, w, 620);
            //Boss（先画，玩家在 Boss 上面）
            if (gBoss) gBoss->Draw(0, 0);
            //玩家
            if (gPlayer) gPlayer->Draw(0, 0);
            //血量UI
            if (gPlayer) DrawUI(gPlayer);
            if (gBoss && !gBoss->IsDead()) DrawBossUI(gBoss);
            break;
        case GameScene::win:
            if (goWin)
                putimage(0, 0, &imgWin);
            break;

        case GameScene::lose:
            if (goLose)
                putimage(0, 0, &imgLose);
            break;
        }
        FlushBatchDraw();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    LeavePlayScene();
    EndBatchDraw();
    closegraph();
    return 0;
}