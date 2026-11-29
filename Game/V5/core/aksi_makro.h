#ifndef V5_AKSI_MAKRO_H
#define V5_AKSI_MAKRO_H

/* Penyingkat baris Aksi. Sertakan SETELAH aksi.h.
 * Urutan field Aksi: id, induk, jalur, bobot, minAge, energi, mode, vibe, bg,
 * enc, sub, karma, loot, perluFlag, tolakFlag, beriFlag, sekali,
 * cuacaMin, cuacaMaks, e[2], bad[2], label, lanjut.
 * Koma di dalam {} tetap memecah argumen makro, jadi E dan BAD dikirim dalam
 * tanda kurung lalu dibuka lagi oleh UNP. */

#define UNP(...)     __VA_ARGS__
#define NOE          {-1, 0, 0}
#define BOBOT_DEF    2

#define AKSI_BASE(id, in, j, age, en, mode, vb, bg, enc, loot, flag, E, BAD, lb, lj) \
    { id, in, j, BOBOT_DEF, age, en, mode, vb, bg, enc, 0, 0, loot, \
      -1, -1, flag, 0, 0, (JUMLAH_CUACA - 1), { UNP E }, { UNP BAD }, lb, lj }

#define AK1(id, in, j, age, en, vb, bg, s, lo, hi, lb, lj) \
    AKSI_BASE(id, in, j, age, en, M_NORMAL, vb, bg, 0, L_NONE, -1, \
              ({s, lo, hi}, NOE), (NOE, NOE), lb, lj)

#define AK2(id, in, j, age, en, vb, bg, s, lo, hi, s2, lo2, hi2, lb, lj) \
    AKSI_BASE(id, in, j, age, en, M_NORMAL, vb, bg, 0, L_NONE, -1, \
              ({s, lo, hi}, {s2, lo2, hi2}), (NOE, NOE), lb, lj)

#define AKR(id, in, j, age, en, vb, bg, s, lo, hi, s2, lo2, hi2, b1s, b1, b2s, b2, lb, lj) \
    AKSI_BASE(id, in, j, age, en, M_RISIKO, vb, bg, 0, L_NONE, -1, \
              ({s, lo, hi}, {s2, lo2, hi2}), ({b1s, b1, b1}, {b2s, b2, b2}), lb, lj)

#define AKL(id, in, j, age, en, vb, bg, enc, loot, lb, lj) \
    AKSI_BASE(id, in, j, age, en, M_NORMAL, vb, bg, enc, loot, -1, \
              (NOE, NOE), (NOE, NOE), lb, lj)

#define AKE(id, in, j, age, en, vb, bg, enc, s, lo, hi, lb, lj) \
    AKSI_BASE(id, in, j, age, en, M_NORMAL, vb, bg, enc, L_NONE, -1, \
              ({s, lo, hi}, NOE), (NOE, NOE), lb, lj)

#define AKF(id, in, j, age, vb, bg, flag, lb, lj) \
    AKSI_BASE(id, in, j, age, 0, M_CERITA, vb, bg, 0, L_NONE, flag, \
              (NOE, NOE), (NOE, NOE), lb, lj)

#define AKC(id, in, j, age, vb, bg, lb, lj) \
    AKSI_BASE(id, in, j, age, 0, M_CERITA, vb, bg, 0, L_NONE, -1, \
              (NOE, NOE), (NOE, NOE), lb, lj)

#endif

