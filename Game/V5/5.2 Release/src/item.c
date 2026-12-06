#include <stdio.h>
#include "item.h"
#include "util.h"

int ramuanTampil(const Player *p, int idx, int combat) {
    if (!p || idx < 0 || idx >= JUMLAH_RAMUAN) return 0;
    if (p->ramuan[idx] <= 0) return 0;
    if (idx == RAMUAN_DMG) return combat;
    if (idx == RAMUAN_SEGAR) return !combat;
    return 1;
}

PakaiHasil itemPakai(Player *p, int idx, int combat, int tierAkar, int gameOver, int *efek) {
    int n;
    if (efek) *efek = 0;
    if (!p || idx < 0 || idx >= JUMLAH_RAMUAN) return PAKAI_TIDAK_VALID;
    if (gameOver) return PAKAI_GAME_OVER;
    if (p->ramuan[idx] <= 0) { p->ramuan[idx] = 0; return PAKAI_KEHABISAN; }
    tierAkar = batasi(tierAkar, 0, 3);

    /* Semua pemeriksaan dilakukan SEBELUM stok dikurangi. */
    switch (idx) {
    case RAMUAN_HEAL:
        if (p->stat[STAT_KESEHATAN] >= STAT_MAX) return PAKAI_PENUH;
        n = RAMUAN_HEAL_DASAR + RAMUAN_HEAL_PER_AKAR * tierAkar;
        n = batasi(n, 0, STAT_MAX - p->stat[STAT_KESEHATAN]);
        ubahStat(p, STAT_KESEHATAN, n);
        break;
    case RAMUAN_DMG:
        if (!combat) return PAKAI_KONTEKS;
        if (p->buffDmg) return PAKAI_SUDAH_AKTIF;
        p->buffDmg = 1; n = 1;
        break;
    case RAMUAN_KARMA:
        if (p->buffKarma > 0) return PAKAI_SUDAH_AKTIF;
        p->buffKarma = RAMUAN_KARMA_BUFF; n = RAMUAN_KARMA_BUFF;
        break;
    case RAMUAN_SEGAR:
        if (combat) return PAKAI_KONTEKS;
        if (p->energi >= p->energiMaks) return PAKAI_PENUH;
        n = batasi(p->energiMaks - p->energi, 0, RAMUAN_SEGAR_ENERGI);
        p->energi += n;
        break;
    default: /* RAMUAN_TENANG */
        if (p->stat[STAT_MENTAL] >= STAT_MAX) return PAKAI_PENUH;
        n = batasi(RAMUAN_TENANG_MENTAL, 0, STAT_MAX - p->stat[STAT_MENTAL]);
        ubahStat(p, STAT_MENTAL, n);
        break;
    }
    p->ramuan[idx]--;                                     /* hanya di sini stok berkurang */
    if (efek) *efek = n;
    return PAKAI_OK;
}

const char *pesanPakai(PakaiHasil h, int idx) {
    switch (h) {
    case PAKAI_OK:          return "";
    case PAKAI_TIDAK_VALID: return "Aku tidak mengenali ramuan itu.";
    case PAKAI_KEHABISAN:   return "Tasku sudah kosong dari ramuan itu.";
    case PAKAI_GAME_OVER:   return "Semua sudah berakhir; tak ada lagi yang bisa kuminum.";
    case PAKAI_SUDAH_AKTIF: return "Khasiat ramuan yang sama masih bekerja di tubuhku. Aku menyimpannya.";
    case PAKAI_KONTEKS:
        return idx == RAMUAN_DMG ? "Ramuan kekuatan hanya berguna di tengah pertarungan. Aku menyimpannya."
                                 : "Ramuan penyegar tak ada gunanya di tengah pertarungan. Aku menyimpannya.";
    case PAKAI_PENUH:
        switch (idx) {
        case RAMUAN_HEAL:  return "Tubuhku sudah segar bugar; ramuan penyembuh akan terbuang. Aku menyimpannya.";
        case RAMUAN_SEGAR: return "Tenagaku masih penuh; ramuan penyegar akan terbuang. Aku menyimpannya.";
        case RAMUAN_TENANG:return "Pikiranku sudah tenang; ramuan penenang akan terbuang. Aku menyimpannya.";
        default:           return "Ramuan itu tak akan berefek sekarang. Aku menyimpannya.";
        }
    }
    return "";
}
