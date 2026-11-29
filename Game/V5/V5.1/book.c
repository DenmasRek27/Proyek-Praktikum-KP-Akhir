/* Kisah di Tanah Perbatasan (V5) - antarmuka buku diary, Win32 GDI tanpa library tambahan.
 * Mesin permainan ada di game.c; berkas ini hanya menggambar buku dan kartu.
 * Build: lihat build.bat / Makefile. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include "game.h"

#define W 900
#define H 640
#define CH 150                 /* tinggi kartu */
#define GAP 16
#define CARD_Y 440
#define MAXV 5                 /* kartu terlihat sekaligus */
#define PAGE_X 90
#define PAGE_Y 70
#define PAGE_W 475
#define PAGE_H 325
#define MAXPG 4096
#define INK RGB(50, 35, 25)

enum { PH_COVER, PH_OPEN, PH_TYPE, PH_CARDS, PH_PICK, PH_END };

/* ---------- Data tampilan ---------- */
static const COLORREF BG_DESK[JUMLAH_BG] = {
    RGB(46,52,58), RGB(22,40,26), RGB(62,44,26), RGB(70,46,30), RGB(22,44,60), RGB(60,24,14),
    RGB(20,12,14), RGB(44,44,40), RGB(52,62,30), RGB(14,16,36), RGB(50,30,60), RGB(58,66,78) };
static const COLORREF BG_PAPER[JUMLAH_BG] = {
    RGB(236,232,216), RGB(226,230,196), RGB(242,226,186), RGB(244,226,196), RGB(226,238,236), RGB(242,218,182),
    RGB(214,198,190), RGB(224,222,212), RGB(234,238,200), RGB(206,208,226), RGB(236,222,236), RGB(232,238,246) };

/* coretan sisi halaman per lokasi (urutan = enum BG_*) */
static const char *BG_ART[JUMLAH_BG] = {
 /* perbatasan */ " ~ ~  ^   ~ ~\n  ~  /|\\   ~\n ~~ /_|_\\ ~~\n  ~~  |  ~~\n ~ ~  |   ~",
 /* hutan      */ "   ^    ^^\n  /|\\  /||\\\n /_|_\\/_||_\\\n   |    ||",
 /* desa       */ "  /\\    /\\\n /__\\  /__\\\n |[]|  |[]|\n ============",
 /* pasar      */ " _____   _____\n/_____\\ /_____\\\n| $ $ | | # # |\n|_____| |_____|\n ~ ~ ~   o o o",
 /* sungai     */ " ~ ~ ~ ~ ~ ~\n  ~ ~ ~ ~ ~ ~\n ~ ~ o ~ ~ ~\n  ~ ~ ~ ~ ~ ~",
 /* tempaan    */ "   _____    *\n  /_____\\ ! *\n [#######] *\n |_______|\n   ~^^^~",
 /* bahaya     */ " \\  !  /\n  \\ ! /\n --  X --\n  / ! \\\n /  !  \\",
 /* reruntuhan */ " |#|   |#|  _\n |#|___|#| |#|\n |#######| |#|\n |_|   |_|_|_|\n  .  .  .  .",
 /* padang     */ " \\ | /   ~ ~\n  \\|/   ~ ~ ~\n ___O___  ~\n ^ ^ ^ ^ ^ ^\n ' ' ' ' ' '",
 /* malam      */ "   .  *   (\n *    .  (  )\n   .     ( )\n *   .  ~ ~ ~",
 /* altar      */ "    . * .\n     \\|/\n   __/_|_\\__\n  |  _ _ _  |\n  |_|_|_|_|_|",
 /* puncak     */ "      /\\\n     /  \\   *\n    /\\  /\\\n   /  \\/  \\\n  /________\\" };

/* coretan kartu per suasana (urutan = enum VIBE_*) */
static const char *VIBE_ART[JUMLAH_VIBE] = {
 " ~ ~ ~\n  * ~ *", "[#] / \\\n=== ===", "o_o >>>\n  . . .", " /X\\  !\n!  X  !",
 " + * +\n * + *", " .   .\n  . . .", " . . .\n >> >>" };

/* ---------- State tampilan ---------- */
typedef struct { float x, y, a, tx, ty, ta; const char *txt; int vibe, opt; } Card;

static HWND hwnd;
static HFONT fText, fCard, fArt, fDood;
static Card cd[MAXV];
static int ncd, ccw, hover = -1, chosen = -1, optPage;
static int phase = PH_COVER, lastMx = -1, lastMy = -1;
static float acc, openT, cDesk[3], cPaper[3];

static int pgStart[MAXPG] = { 0 }, npg = 1;   /* awal tiap halaman (offset ke jr.teks) */
static int typed;                             /* teks yang sudah "diketik" */
static int view = -1;                         /* -1 = halaman terbaru; selain itu membaca halaman lama */

/* ---------- Pagination ---------- */
/* Apakah teks [a,b) muat dalam satu halaman? Diukur dengan font sebenarnya. */
static int muat(int a, int b) {
    RECT rc;
    HDC dc = GetDC(hwnd);
    HGDIOBJ old = SelectObject(dc, fText);
    SetRect(&rc, 0, 0, PAGE_W, 0);
    DrawTextA(dc, jr.teks + a, b - a, &rc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
    ReleaseDC(hwnd, dc);
    return rc.bottom <= PAGE_H;
}

static int lewatiBaris(int a) {
    while (a < jr.panjang && jr.teks[a] == '\n') a++;
    return a;
}

/* Halaman hanya boleh dipotong di batas baris; sebuah kalimat tidak pernah terpisah dari kalimat pembukanya. */
static void paginasi(void) {
    int s = pgStart[npg - 1], i, best;
    for (;;) {
        if (muat(s, jr.panjang)) break;
        best = -1;
        for (i = s + 1; i < jr.panjang; i++) {
            if (jr.teks[i] == '\n' && jr.teks[i - 1] != '\n') {
                if (muat(s, i)) best = i; else break;
            }
        }
        if (best < 0 || npg >= MAXPG) break;      /* satu baris terlalu panjang: biarkan */
        s = lewatiBaris(best);
        pgStart[npg++] = s;
    }
}

static int halamanKini(void) {                   /* halaman yang sedang terlihat saat mengetik */
    int p = npg - 1;
    while (p > 0 && pgStart[p] > typed) p--;
    return p;
}

static int akhirHalaman(int p) { return p + 1 < npg ? pgStart[p + 1] : jr.panjang; }

/* ---------- Kartu & animasi ---------- */
static COLORREF mix(COLORREF a, COLORREF b, float t) {
    return RGB(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t,
               GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t,
               GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t);
}

static void fade(float *c, COLORREF t) {         /* warna latar menuju target, float agar tidak macet */
    int k;
    for (k = 0; k < 3; k++) c[k] += ((float)((t >> (8 * k)) & 255) - c[k]) * 0.06f;
}

static COLORREF col(const float *c) { return RGB((int)(c[0] + 0.5f), (int)(c[1] + 0.5f), (int)(c[2] + 0.5f)); }

static void spawnCards(void) {
    int i, n, first = 0, show = nopt, pages = nopt > MAXV ? (nopt + 3) / 4 : 1;
    optPage %= pages;
    if (pages > 1) { first = optPage * 4; show = nopt - first < 4 ? nopt - first : 4; }
    n = show + (pages > 1);                       /* kartu terakhir "Lainnya" bila opsi > 5 */
    ccw = n <= 3 ? 220 : n == 4 ? 200 : 160;
    for (i = 0; i < n; i++) {
        Card *c = &cd[i];
        c->opt  = i < show ? first + i : -1;
        c->txt  = i < show ? opts[first + i].label : "Lihat pilihan lainnya...";
        c->vibe = i < show ? opts[first + i].vibe : VIBE_LAIN;
        c->tx = (float)((W - (n * ccw + (n - 1) * GAP)) / 2 + i * (ccw + GAP));
        c->ty = CARD_Y; c->x = c->tx; c->y = 720; c->a = 0; c->ta = 1;
    }
    ncd = n; hover = -1; chosen = -1; phase = PH_CARDS;
}

static int hit(int mx, int my) {
    int i;
    for (i = 0; i < ncd; i++)
        if (mx >= cd[i].tx && mx <= cd[i].tx + ccw && my >= CARD_Y - 25 && my <= CARD_Y + CH) return i;
    return -1;
}

static void pick(int i) {
    int j;
    view = -1;
    chosen = i; phase = PH_PICK;
    for (j = 0; j < ncd; j++) {
        cd[j].ta = 0;
        if (j == i) cd[j].ty = 300;                              /* terangkat ke halaman */
        else cd[j].tx = cd[j].tx < W / 2 ? -300.0f : 1200.0f;    /* tersisih */
    }
}

static void finishPick(void) {
    int oi = cd[chosen].opt;
    if (oi < 0) { optPage++; spawnCards(); return; }             /* kartu "Lainnya" */
    gamePilih(oi);
    paginasi();
    ncd = 0; hover = -1; chosen = -1; optPage = 0;
    phase = gameSelesai() ? PH_END : PH_TYPE;
}

static void bukaBuku(void) {
    gameAwal();
    paginasi();
    typed = 0; acc = 0;
    phase = PH_TYPE;
}

static void gantiHalaman(int d) {
    int cur;
    if (phase != PH_CARDS && phase != PH_END) return;
    cur = view < 0 ? halamanKini() : view;
    cur += d;
    if (cur < 0) cur = 0;
    if (cur >= halamanKini()) view = -1; else view = cur;
}

static void onTick(void) {
    int i, k, done = 1;
    fade(cDesk, BG_DESK[bg]); fade(cPaper, BG_PAPER[bg]);
    if (phase == PH_OPEN) {
        openT += 0.016f;
        if (openT >= 1) bukaBuku();
    }
    if (phase == PH_TYPE || phase == PH_END) {
        acc += 1.0f;
        while (acc >= 1 && typed < jr.panjang) { typed++; acc -= 1; }
        if (typed >= jr.panjang) { acc = 0; if (phase == PH_TYPE) spawnCards(); }
    }
    if (phase == PH_CARDS) {                                     /* hover dihitung tiap tick: tidak basi saat kartu baru muncul */
        k = hit(lastMx, lastMy); hover = k;
        for (i = 0; i < ncd; i++) cd[i].ty = (float)(CARD_Y - (i == k ? 22 : 0));
    }
    for (i = 0; i < ncd; i++) {
        cd[i].x += (cd[i].tx - cd[i].x) * 0.15f;
        cd[i].y += (cd[i].ty - cd[i].y) * 0.15f;
        cd[i].a += (cd[i].ta - cd[i].a) * 0.15f;
        if (cd[i].a > 0.05f) done = 0;
    }
    if (phase == PH_PICK && done) finishPick();
}

/* ---------- Gambar ---------- */
static void txt(HDC dc, HFONT f, COLORREF c, int l, int t, int r, int b, const char *s, int n, UINT fl) {
    RECT rc;
    SetRect(&rc, l, t, r, b);
    SelectObject(dc, f); SetTextColor(dc, c);
    DrawTextA(dc, s, n, &rc, fl | DT_NOPREFIX);
}

static void draw(HDC dc) {
    RECT r = { 0, 0, W, H };
    char buf[256], lb[160];
    int i, w, x, y, p, a, b;
    COLORREF desk = col(cDesk), paper = col(cPaper);
    HGDIOBJ oldF = GetCurrentObject(dc, OBJ_FONT);
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, GetStockObject(DC_BRUSH));       /* objek stok: tidak perlu DeleteObject */
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCBrushColor(dc, desk);
    FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));

    if (phase <= PH_OPEN) {
        w = phase == PH_COVER ? 520 : (openT < 0.5f ? (int)(520 * (1 - 2 * openT)) : (int)(780 * (2 * openT - 1)));
        SetDCBrushColor(dc, phase == PH_OPEN && openT >= 0.5f ? paper : RGB(110, 60, 35));
        SetDCPenColor(dc, RGB(20, 12, 8));
        RoundRect(dc, W / 2 - w / 2, 120, W / 2 + w / 2, 500, 12, 12);
        if (phase == PH_COVER) {
            txt(dc, fText, RGB(230, 200, 140), 0, 250, W, 330, "KISAH DI TANAH PERBATASAN", -1, DT_CENTER | DT_SINGLELINE);
            txt(dc, fArt, RGB(200, 170, 120), 0, 400, W, 440, "[ klik untuk membuka buku ]", -1, DT_CENTER | DT_SINGLELINE);
        }
    } else {
        snprintf(buf, sizeof buf, "Umur %d | Hari %d/5 | %s | Kes %d  Men %d  Emas %dg  Rep %d | Karma %d | Energi %d/%d",
                 pl.umur, hari > 5 ? 5 : hari, namaCuaca(cuaca), pl.stat[STAT_KESEHATAN], pl.stat[STAT_MENTAL],
                 pl.stat[STAT_KEKAYAAN], pl.stat[STAT_REPUTASI], pl.karma, pl.energi, pl.energiMaks);
        txt(dc, fArt, RGB(210, 190, 150), 60, 16, W, 44, buf, -1, DT_SINGLELINE);

        SetDCBrushColor(dc, paper); SetDCPenColor(dc, RGB(120, 90, 60));
        RoundRect(dc, 60, 50, 840, 410, 10, 10);
        MoveToEx(dc, 580, 65, NULL); LineTo(dc, 580, 395);

        /* halaman kiri: teks buku (terbaru atau halaman yang sedang dibaca ulang) */
        p = view >= 0 ? view : halamanKini();
        a = pgStart[p];
        b = view >= 0 ? akhirHalaman(p) : (typed < akhirHalaman(p) ? typed : akhirHalaman(p));
        if (b > a) txt(dc, fText, INK, PAGE_X, PAGE_Y, PAGE_X + PAGE_W, PAGE_Y + PAGE_H + 10, jr.teks + a, b - a, DT_WORDBREAK);
        snprintf(buf, sizeof buf, "%s%d / %d", view >= 0 ? "(dibaca ulang) " : "", p + 1, npg);
        txt(dc, fDood, mix(INK, paper, 0.45f), PAGE_X, 385, PAGE_X + PAGE_W, 405, buf, -1, DT_CENTER | DT_SINGLELINE);
        if (p > 0) txt(dc, fArt, mix(INK, paper, 0.4f), 62, 220, 90, 250, "<", -1, DT_CENTER | DT_SINGLELINE);
        if (p < npg - 1) txt(dc, fArt, mix(INK, paper, 0.4f), 810, 220, 838, 250, ">", -1, DT_CENTER | DT_SINGLELINE);

        /* halaman kanan: coretan lokasi */
        txt(dc, fArt, mix(INK, paper, 0.3f), 605, 100, 830, 390, BG_ART[bg], -1, 0);

        for (i = 0; i < ncd; i++) {
            Card *c = &cd[i];
            float f = 1 - c->a;
            x = (int)c->x; y = (int)c->y;
            SetDCBrushColor(dc, mix(i == hover ? RGB(255, 246, 220) : RGB(235, 218, 180), desk, f));
            SetDCPenColor(dc, mix(RGB(120, 90, 60), desk, f));
            RoundRect(dc, x, y, x + ccw, y + CH, 14, 14);
            snprintf(lb, sizeof lb, "%s", c->txt);
            lb[0] = (char)toupper((unsigned char)lb[0]);
            txt(dc, fCard, mix(INK, desk, f), x + 12, y + 10, x + ccw - 12, y + CH - 44, lb, -1, DT_WORDBREAK);
            txt(dc, fDood, mix(RGB(140, 110, 80), desk, f), x + 12, y + CH - 42, x + ccw - 8, y + CH - 6, VIBE_ART[c->vibe], -1, 0);
        }
        if (phase == PH_END && typed >= jr.panjang)
            txt(dc, fArt, RGB(230, 200, 140), 0, 470, W, 500, "[ klik untuk menutup buku - atau balik halaman dengan panah kiri/kanan ]", -1, DT_CENTER | DT_SINGLELINE);

        snprintf(buf, sizeof buf, "Jalur  Pedang %d  Akar %d  Kertas %d  Kantong %d  Langkah %d  Lentera %d",
                 pl.jalur[0], pl.jalur[1], pl.jalur[2], pl.jalur[3], pl.jalur[4], pl.jalur[5]);
        txt(dc, fDood, RGB(210, 190, 150), 60, 600, W, 618, buf, -1, DT_SINGLELINE);
        snprintf(buf, sizeof buf, "Ramuan %d/%d/%d/%d/%d | Bahan %d/%d/%d | Perlengkapan Lv %d/%d/%d (-1 = belum punya)",
                 pl.ramuan[0], pl.ramuan[1], pl.ramuan[2], pl.ramuan[3], pl.ramuan[4],
                 pl.bahan[0], pl.bahan[1], pl.bahan[2], pl.levelEq[0], pl.levelEq[1], pl.levelEq[2]);
        txt(dc, fDood, RGB(210, 190, 150), 60, 619, W, 637, buf, -1, DT_SINGLELINE);
    }
    SelectObject(dc, oldF);
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    int mx = (short)LOWORD(lp), my = (short)HIWORD(lp);
    switch (m) {
    case WM_CREATE:
        hwnd = h;
        fText = CreateFontA(-20, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, ANTIALIASED_QUALITY, 0, "Segoe Print");
        fCard = CreateFontA(-16, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, ANTIALIASED_QUALITY, 0, "Segoe Print");
        fArt  = CreateFontA(-15, 0, 0, 0, FW_BOLD, 0, 0, 0, 0, 0, 0, ANTIALIASED_QUALITY, FIXED_PITCH, "Consolas");
        fDood = CreateFontA(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, ANTIALIASED_QUALITY, FIXED_PITCH, "Consolas");
        SetTimer(h, 1, 16, NULL);
        return 0;
    case WM_TIMER: onTick(); InvalidateRect(h, NULL, FALSE); return 0;
    case WM_MOUSEMOVE: lastMx = mx; lastMy = my; return 0;
    case WM_MOUSEWHEEL:
        gantiHalaman((short)HIWORD(wp) > 0 ? -1 : 1);
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_LEFT || wp == VK_PRIOR) gantiHalaman(-1);
        else if (wp == VK_RIGHT || wp == VK_NEXT) gantiHalaman(1);
        return 0;
    case WM_LBUTTONDOWN:
        lastMx = mx; lastMy = my;
        if (phase == PH_COVER) { phase = PH_OPEN; openT = 0; }
        else if ((phase == PH_CARDS || phase == PH_END) && my >= 50 && my <= 410 && (mx <= 95 || mx >= 805)) gantiHalaman(mx <= 95 ? -1 : 1);
        else if (phase == PH_TYPE) typed = jr.panjang;
        else if (phase == PH_CARDS) { int k = hit(mx, my); if (k >= 0) pick(k); }
        else if (phase == PH_END) { if (typed >= jr.panjang) DestroyWindow(h); else typed = jr.panjang; }
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(h, &ps);
        HDC mem = CreateCompatibleDC(hdc);
        HBITMAP bm = CreateCompatibleBitmap(hdc, W, H), old = (HBITMAP)SelectObject(mem, bm);
        draw(mem);
        BitBlt(hdc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old); DeleteObject(bm); DeleteDC(mem);
        EndPaint(h, &ps);
        return 0; }
    case WM_DESTROY:
        KillTimer(h, 1);
        DeleteObject(fText); DeleteObject(fCard); DeleteObject(fArt); DeleteObject(fDood);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(h, m, wp, lp);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cl, int sw) {
    WNDCLASSA wc;
    RECT r = { 0, 0, W, H };
    DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    HWND h;
    MSG msg;
    int k;
    (void)hp; (void)cl;
    gameMulai((unsigned)time(NULL));
    for (k = 0; k < 3; k++) {
        cDesk[k]  = (float)((BG_DESK[BG_PERBATASAN] >> (8 * k)) & 255);
        cPaper[k] = (float)((BG_PAPER[BG_PERBATASAN] >> (8 * k)) & 255);
    }
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = proc; wc.hInstance = hi; wc.lpszClassName = "KisahV5";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassA(&wc);
    AdjustWindowRect(&r, st, FALSE);
    h = CreateWindowA("KisahV5", "Kisah di Tanah Perbatasan", st, CW_USEDEFAULT, CW_USEDEFAULT,
                      r.right - r.left, r.bottom - r.top, NULL, NULL, hi, NULL);
    ShowWindow(h, sw);
    while (GetMessage(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    return 0;
}
