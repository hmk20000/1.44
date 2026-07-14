#include <windows.h>
#include <math.h>
#include <stdio.h>
#include "sound.h"

/* ------------------------------------------------------------------ constants */
#define WINDOW_TITLE  "Shrinking Window"
#define INIT_W        800
#define INIT_H        600
#define MIN_W         200
#define MIN_H         150
#define MAX_W         1200
#define MAX_H         900
#define MAX_BULLETS   256
#define MAX_ITEMS     8
#define PLAYER_W      14
#define PLAYER_H      14
#define PLAYER_SPEED  220.0f
#define ITEM_R        12

/* ------------------------------------------------------------------ types */
typedef struct { float x, y; int w, h; } Player;
typedef struct { float x, y, vx, vy; int r; BOOL active; } Bullet;
typedef struct { float x, y;           int r; BOOL active; } Item;

typedef enum { STATE_TITLE, STATE_PLAYING, STATE_DEAD } GamePhase;

typedef struct {
    Player   player;
    Bullet   bullets[MAX_BULLETS];
    Item     items[MAX_ITEMS];

    int      winW, winH;

    double   elapsed;
    double   shrinkTimer;
    double   bulletTimer;
    double   itemTimer;

    float    shrinkInterval;
    float    bulletInterval;
    int      bulletBurst;
    float    bulletSpeed;

    GamePhase phase;
    double    bestTime;
} GameState;

/* ------------------------------------------------------------------ globals */
static GameState g;
static BOOL      g_running = TRUE;

/* ------------------------------------------------------------------ helpers */
static float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

static BOOL rectCircle(float rx, float ry, int rw, int rh,
                        float cx, float cy, int cr)
{
    float nx = clampf(cx, rx, rx + (float)rw);
    float ny = clampf(cy, ry, ry + (float)rh);
    float dx = cx - nx, dy = cy - ny;
    return (dx * dx + dy * dy) <= (float)(cr * cr);
}

static void resizeWindow(HWND hwnd)
{
    DWORD style = (DWORD)GetWindowLong(hwnd, GWL_STYLE);
    RECT  r     = {0, 0, g.winW, g.winH};
    AdjustWindowRect(&r, style, FALSE);
    SetWindowPos(hwnd, NULL, 0, 0,
                 r.right - r.left, r.bottom - r.top,
                 SWP_NOMOVE | SWP_NOZORDER);
}

static void clampPlayer(void)
{
    g.player.x = clampf(g.player.x, 0.0f, (float)(g.winW - g.player.w));
    g.player.y = clampf(g.player.y, 0.0f, (float)(g.winH - g.player.h));
}

/* ------------------------------------------------------------------ reset */
static void resetGame(HWND hwnd)
{
    int i;
    g.winW           = INIT_W;
    g.winH           = INIT_H;
    g.elapsed        = 0.0;
    g.shrinkTimer    = 0.0;
    g.bulletTimer    = 0.0;
    g.itemTimer      = 0.0;
    g.shrinkInterval = 4.0f;
    g.bulletInterval = 1.5f;
    g.bulletBurst    = 3;
    g.bulletSpeed    = 200.0f;

    g.player.x = (INIT_W - PLAYER_W) * 0.5f;
    g.player.y = (INIT_H - PLAYER_H) * 0.5f;
    g.player.w = PLAYER_W;
    g.player.h = PLAYER_H;

    for (i = 0; i < MAX_BULLETS; i++) g.bullets[i].active = FALSE;
    for (i = 0; i < MAX_ITEMS;   i++) g.items[i].active   = FALSE;

    g.phase = STATE_PLAYING;
    resizeWindow(hwnd);
    SoundPlay(SFX_START);
}

/* ------------------------------------------------------------------ spawn */
static void spawnBullets(void)
{
    int   j, slot;
    float ox, oy, dx, dy, len;

    for (j = 0; j < g.bulletBurst; j++)
    {
        slot = -1;
        {
            int i;
            for (i = 0; i < MAX_BULLETS; i++)
                if (!g.bullets[i].active) { slot = i; break; }
        }
        if (slot < 0) return;

        switch (rand() % 4)
        {
        case 0: ox = (float)(rand() % g.winW); oy = -12.0f;               break;
        case 1: ox = (float)(rand() % g.winW); oy = (float)(g.winH + 12); break;
        case 2: ox = -12.0f;               oy = (float)(rand() % g.winH); break;
        default:ox = (float)(g.winW + 12); oy = (float)(rand() % g.winH); break;
        }

        dx  = (g.player.x + g.player.w * 0.5f) - ox;
        dy  = (g.player.y + g.player.h * 0.5f) - oy;
        len = sqrtf(dx * dx + dy * dy);
        if (len < 0.001f) len = 1.0f;

        g.bullets[slot].x      = ox;
        g.bullets[slot].y      = oy;
        g.bullets[slot].vx     = dx / len * g.bulletSpeed;
        g.bullets[slot].vy     = dy / len * g.bulletSpeed;
        g.bullets[slot].r      = 5;
        g.bullets[slot].active = TRUE;
    }
}

static void spawnItem(void)
{
    int slot = -1, i;
    int margin, rangeW, rangeH;

    for (i = 0; i < MAX_ITEMS; i++)
        if (!g.items[i].active) { slot = i; break; }
    if (slot < 0) return;

    margin = 30;
    rangeW = g.winW - margin * 2; if (rangeW < 1) rangeW = 1;
    rangeH = g.winH - margin * 2; if (rangeH < 1) rangeH = 1;

    g.items[slot].x      = (float)(margin + rand() % rangeW);
    g.items[slot].y      = (float)(margin + rand() % rangeH);
    g.items[slot].r      = ITEM_R;
    g.items[slot].active = TRUE;
}

/* ------------------------------------------------------------------ difficulty */
static void updateDifficulty(void)
{
    double t = g.elapsed;
    if      (t >= 90.0) { g.bulletInterval = 0.6f; g.bulletBurst = 10; g.bulletSpeed = 260.0f; g.shrinkInterval = 0.8f; SoundSetTempo(0.09f); }
    else if (t >= 60.0) { g.bulletInterval = 0.9f; g.bulletBurst =  7; g.bulletSpeed = 240.0f; g.shrinkInterval = 1.5f; SoundSetTempo(0.12f); }
    else if (t >= 30.0) { g.bulletInterval = 1.2f; g.bulletBurst =  5; g.bulletSpeed = 220.0f; g.shrinkInterval = 2.5f; SoundSetTempo(0.15f); }
    else                { g.bulletInterval = 1.5f; g.bulletBurst =  3; g.bulletSpeed = 200.0f; g.shrinkInterval = 4.0f; SoundSetTempo(0.18f); }
}

/* ------------------------------------------------------------------ update */
static void update(double dt, HWND hwnd)
{
    int   i;
    float spd;

    if (g.phase != STATE_PLAYING) return;

    g.elapsed += dt;
    updateDifficulty();

    /* --- input --- */
    spd = PLAYER_SPEED * (float)dt;
    if (GetAsyncKeyState(VK_LEFT)  & 0x8000) g.player.x -= spd;
    if (GetAsyncKeyState(VK_RIGHT) & 0x8000) g.player.x += spd;
    if (GetAsyncKeyState(VK_UP)    & 0x8000) g.player.y -= spd;
    if (GetAsyncKeyState(VK_DOWN)  & 0x8000) g.player.y += spd;
    clampPlayer();

    /* --- bullets --- */
    g.bulletTimer += dt;
    if (g.bulletTimer >= g.bulletInterval)
    {
        g.bulletTimer -= g.bulletInterval;
        spawnBullets();
    }
    for (i = 0; i < MAX_BULLETS; i++)
    {
        if (!g.bullets[i].active) continue;
        g.bullets[i].x += g.bullets[i].vx * (float)dt;
        g.bullets[i].y += g.bullets[i].vy * (float)dt;
        if (g.bullets[i].x < -24.0f || g.bullets[i].x > (float)(g.winW + 24) ||
            g.bullets[i].y < -24.0f || g.bullets[i].y > (float)(g.winH + 24))
        {
            g.bullets[i].active = FALSE;
            continue;
        }
        if (rectCircle(g.player.x, g.player.y, g.player.w, g.player.h,
                       g.bullets[i].x, g.bullets[i].y, g.bullets[i].r))
        {
            g.phase = STATE_DEAD;
            if (g.elapsed > g.bestTime) g.bestTime = g.elapsed;
            SoundPlay(SFX_HIT);
            return;
        }
    }

    /* --- items --- */
    g.itemTimer += dt;
    if (g.itemTimer >= 10.0)
    {
        g.itemTimer -= 10.0;
        spawnItem();
    }
    for (i = 0; i < MAX_ITEMS; i++)
    {
        if (!g.items[i].active) continue;
        if (rectCircle(g.player.x, g.player.y, g.player.w, g.player.h,
                       g.items[i].x, g.items[i].y, g.items[i].r))
        {
            int nw = g.winW + 80; if (nw > MAX_W) nw = MAX_W;
            int nh = g.winH + 60; if (nh > MAX_H) nh = MAX_H;
            g.winW = nw;
            g.winH = nh;
            resizeWindow(hwnd);
            g.items[i].active = FALSE;
            SoundPlay(SFX_ITEM);
        }
    }

    /* --- shrink --- */
    g.shrinkTimer += dt;
    if (g.shrinkTimer >= g.shrinkInterval)
    {
        g.shrinkTimer -= g.shrinkInterval;
        g.winW -= 15; if (g.winW < MIN_W) g.winW = MIN_W;
        g.winH -= 12; if (g.winH < MIN_H) g.winH = MIN_H;
        resizeWindow(hwnd);
        clampPlayer();
        SoundPlay(SFX_SHRINK);
    }
}

/* ------------------------------------------------------------------ render */
static void drawStr(HDC hdc, int x, int y, const char *s)
{
    TextOutA(hdc, x, y, s, lstrlenA(s));
}

static void render(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC  hdc = BeginPaint(hwnd, &ps);
    HDC  mdc = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, g.winW, g.winH);
    HBITMAP oldBmp = (HBITMAP)SelectObject(mdc, bmp);

    /* background */
    RECT rc = {0, 0, g.winW, g.winH};
    FillRect(mdc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
    SetBkMode(mdc, TRANSPARENT);

    if (g.phase == STATE_TITLE)
    {
        SetTextColor(mdc, RGB(255, 255, 255));
        drawStr(mdc, g.winW / 2 - 64, g.winH / 2 - 24, "Shrinking Window");
        SetTextColor(mdc, RGB(160, 160, 160));
        drawStr(mdc, g.winW / 2 - 52, g.winH / 2 +  4, "Arrow keys to move");
        drawStr(mdc, g.winW / 2 - 44, g.winH / 2 + 20, "[SPACE] to start");
    }
    else
    {
        int      i;
        char     buf[64];
        HPEN     noPen  = (HPEN)GetStockObject(NULL_PEN);
        HBRUSH   wBr    = CreateSolidBrush(RGB(255, 255, 255));
        HBRUSH   rBr    = CreateSolidBrush(RGB(220,  50,  50));
        HBRUSH   gBr    = CreateSolidBrush(RGB( 50, 210,  80));
        HPEN     oldPen = (HPEN)SelectObject(mdc, noPen);
        HBRUSH   oldBr;

        /* player */
        oldBr = (HBRUSH)SelectObject(mdc, wBr);
        {
            RECT pr = {(int)g.player.x, (int)g.player.y,
                       (int)g.player.x + g.player.w,
                       (int)g.player.y + g.player.h};
            FillRect(mdc, &pr, wBr);
        }

        /* bullets */
        SelectObject(mdc, rBr);
        for (i = 0; i < MAX_BULLETS; i++)
        {
            int bx, by, br;
            if (!g.bullets[i].active) continue;
            bx = (int)g.bullets[i].x; by = (int)g.bullets[i].y; br = g.bullets[i].r;
            Ellipse(mdc, bx - br, by - br, bx + br, by + br);
        }

        /* items */
        SelectObject(mdc, gBr);
        for (i = 0; i < MAX_ITEMS; i++)
        {
            int ix, iy, ir;
            if (!g.items[i].active) continue;
            ix = (int)g.items[i].x; iy = (int)g.items[i].y; ir = g.items[i].r;
            Ellipse(mdc, ix - ir, iy - ir, ix + ir, iy + ir);
        }

        SelectObject(mdc, oldBr);
        SelectObject(mdc, oldPen);
        DeleteObject(wBr);
        DeleteObject(rBr);
        DeleteObject(gBr);

        /* HUD */
        SetTextColor(mdc, RGB(200, 200, 200));
        sprintf(buf, "TIME: %.1fs", g.elapsed);
        drawStr(mdc, 6, 4, buf);
        sprintf(buf, "BEST: %.1fs", g.bestTime);
        drawStr(mdc, 6, 20, buf);

        if (g.phase == STATE_DEAD)
        {
            SetTextColor(mdc, RGB(255, 80, 80));
            drawStr(mdc, g.winW / 2 - 36, g.winH / 2 - 24, "GAME OVER");
            SetTextColor(mdc, RGB(255, 255, 255));
            sprintf(buf, "SCORE: %.1fs", g.elapsed);
            drawStr(mdc, g.winW / 2 - 40, g.winH / 2 -  4, buf);
            SetTextColor(mdc, RGB(160, 160, 160));
            drawStr(mdc, g.winW / 2 - 44, g.winH / 2 + 14, "[SPACE] Retry");
        }
    }

    BitBlt(hdc, 0, 0, g.winW, g.winH, mdc, 0, 0, SRCCOPY);
    SelectObject(mdc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mdc);
    EndPaint(hwnd, &ps);
}

/* ------------------------------------------------------------------ WndProc */
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_PAINT:
        render(hwnd);
        return 0;

    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) { g_running = FALSE; PostQuitMessage(0); return 0; }
        if (wp == VK_SPACE)
        {
            if (g.phase == STATE_TITLE || g.phase == STATE_DEAD)
                resetGame(hwnd);
            return 0;
        }
        break;

    case WM_DESTROY:
        g_running = FALSE;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

/* ------------------------------------------------------------------ WinMain */
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow)
{
    WNDCLASSEX wc  = {0};
    HWND       hwnd;
    RECT       r;
    MSG        msg;
    LARGE_INTEGER freq, t0, t1;

    srand(GetTickCount());

    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = "SWClass";
    RegisterClassEx(&wc);

    r.left = 0; r.top = 0; r.right = INIT_W; r.bottom = INIT_H;
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    hwnd = CreateWindowEx(0, "SWClass", WINDOW_TITLE,
                          WS_OVERLAPPEDWINDOW,
                          CW_USEDEFAULT, CW_USEDEFAULT,
                          r.right - r.left, r.bottom - r.top,
                          NULL, NULL, hInst, NULL);

    /* initial game state */
    g.winW     = INIT_W;
    g.winH     = INIT_H;
    g.phase    = STATE_TITLE;
    g.bestTime = 0.0;

    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    SoundInit();

    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);

    while (g_running)
    {
        double dt, used, rem;

        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        QueryPerformanceCounter(&t1);
        dt = (double)(t1.QuadPart - t0.QuadPart) / (double)freq.QuadPart;
        if (dt > 0.05) dt = 0.05;
        t0 = t1;

        update(dt, hwnd);
        SoundUpdate();
        InvalidateRect(hwnd, NULL, FALSE);

        /* 60 FPS cap */
        QueryPerformanceCounter(&t1);
        used = (double)(t1.QuadPart - t0.QuadPart) / (double)freq.QuadPart;
        rem  = (1.0 / 60.0) - used;
        if (rem > 0.001) Sleep((DWORD)(rem * 1000.0));
    }

    SoundShutdown();
    return 0;
}
