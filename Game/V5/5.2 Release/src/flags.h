#ifndef SO_FLAGS_H
#define SO_FLAGS_H

/* Nomor flag cerita (bitfield di Player.flag). FLG_BOS1..3 = Alfa Serigala, Kepala Bandit, Naga Perbatasan. */
/* Nomor flag cerita */
enum {
    FLG_HUTAN_MASUK = 0, FLG_HUTAN_DALAM,
    FLG_PEDANG1, FLG_PEDANG2, FLG_PEDANG3,
    FLG_AKAR1, FLG_AKAR2, FLG_AKAR3,
    FLG_KERTAS1, FLG_KERTAS2, FLG_KERTAS3,
    FLG_KANTONG1, FLG_KANTONG2, FLG_KANTONG3,
    FLG_LANGKAH1, FLG_LANGKAH2, FLG_LANGKAH3,
    FLG_LENTERA1, FLG_LENTERA2, FLG_LENTERA3,
    FLG_BOS1, FLG_BOS2, FLG_BOS3,
    FLG_KAWAN_DESA, FLG_KAWAN_HUTAN, FLG_KAWAN_PASAR,
    FLG_LUKA_BERAT, FLG_TENAR, FLG_PENGEMBARA,
    FLG_BOS4,        /* Duskit the Fallen Knight (boss pamungkas Kisah; tidak ada di V5.3) */
    FLG_JUMLAH
};


#endif
