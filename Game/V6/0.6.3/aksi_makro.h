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

/* Baris lengkap. AKZ memberi kendali penuh; AKM = AKZ tanpa sekali/cuaca.
 * E dan BAD diisi dengan FXN / FX1 / FX2 / BD1 / BD2 (daftar dalam kurung).
 *   bob   : poin jalur yang diberikan (0 = tidak ada)
 *   perlu : flag yang harus dimiliki (-1 = bebas)   tolak : flag yang melarang (-1 = bebas)
 *   beri  : flag yang diberikan saat sukses (-1 = tidak ada)
 * Untuk simpul (cerita) pakai mode M_CERITA dan E/BAD = FXN. */
#define AKZ(id, in, j, bob, age, en, mode, vb, bg, enc, sub, kar, loot, perlu, tolak, beri, \
            sekali, cmin, cmax, E, BAD, lb, lj) \
    { id, in, j, bob, age, en, mode, vb, bg, enc, sub, kar, loot, perlu, tolak, beri, \
      sekali, cmin, cmax, { UNP E }, { UNP BAD }, lb, lj }

#define AKM(id, in, j, bob, age, en, mode, vb, bg, enc, sub, kar, loot, perlu, tolak, beri, E, BAD, lb, lj) \
    AKZ(id, in, j, bob, age, en, mode, vb, bg, enc, sub, kar, loot, perlu, tolak, beri, \
        0, 0, (JUMLAH_CUACA - 1), E, BAD, lb, lj)

#define FXN          (NOE, NOE)
#define FX1(s, lo, hi)                     ({s, lo, hi}, NOE)
#define FX2(s, lo, hi, s2, lo2, hi2)       ({s, lo, hi}, {s2, lo2, hi2})
#define BD1(s, v)                          ({s, v, v}, NOE)
#define BD2(s, v, s2, v2)                  ({s, v, v}, {s2, v2, v2})

#endif

