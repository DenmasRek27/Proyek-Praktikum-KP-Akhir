#include <stddef.h>
#include "aksi.h"

/* Semua tabel digabung di sini. Tambah tabel baru cukup dengan satu baris di BAGIAN;
 * jumlahnya dihitung otomatis lewat sizeof. */
static const struct { const Aksi *t; const int *n; } BAGIAN[] = {
    { AKSI_UMUM,    &JUMLAH_AKSI_UMUM },
    { AKSI_PEDANG,  &JUMLAH_AKSI_PEDANG },
    { AKSI_AKAR,    &JUMLAH_AKSI_AKAR },
    { AKSI_KERTAS,  &JUMLAH_AKSI_KERTAS },
    { AKSI_KANTONG, &JUMLAH_AKSI_KANTONG },
    { AKSI_LANGKAH, &JUMLAH_AKSI_LANGKAH },
    { AKSI_LENTERA, &JUMLAH_AKSI_LENTERA },
    { AKSI_TAMBANG, &JUMLAH_AKSI_TAMBANG },
    { AKSI_ACAK,    &JUMLAH_AKSI_ACAK },
    { AKSI_KARMA,   &JUMLAH_AKSI_KARMA },
};
#define NB ((int)(sizeof BAGIAN / sizeof BAGIAN[0]))

const Aksi *aksiBagian(int b, int *jumlah) {
    if (b < 0 || b >= NB) { if (jumlah) *jumlah = 0; return NULL; }
    if (jumlah) *jumlah = *BAGIAN[b].n;
    return BAGIAN[b].t;
}

int aksiTotal(void) {
    int b, t = 0;
    for (b = 0; b < NB; b++) t += *BAGIAN[b].n;
    return t;
}

const Aksi *aksiKe(int i) {
    int b;
    if (i < 0) return NULL;
    for (b = 0; b < NB; b++) {
        if (i < *BAGIAN[b].n) return &BAGIAN[b].t[i];
        i -= *BAGIAN[b].n;
    }
    return NULL;
}

const Aksi *aksiCariId(int id) {
    int b, i;
    for (b = 0; b < NB; b++)
        for (i = 0; i < *BAGIAN[b].n; i++)
            if (BAGIAN[b].t[i].id == id) return &BAGIAN[b].t[i];
    return NULL;
}

/* ---------- Batas umur ----------
 * Aksi di sini TIDAK muncul lagi begitu umur pemain MELEBIHI batasnya (umur <= batas masih muncul).
 * Umur yang benar-benar dimainkan: 1, 6, 11, 16, 26, 36, 46, 56, 66, 76, 86, 96, 106.
 * Aksi yang tidak tercantum di sini tidak punya batas (tetap seperti sebelumnya).
 * Untuk mengubah jendela umur sebuah aksi cukup ubah satu baris di tabel ini. */
static const struct { int id; int maks; } BATAS_UMUR[] = {
    /* Kegiatan anak-anak: hilang setelah masa kecil */
    {   1,  6 },   /* mengamati tepi hutan yang "masih asing": hanya di awal */
    {   3,  6 },   /* meniru gerakan orang dewasa */
    {   2, 11 },   /* bermain kejar-kejaran */
    {   4, 11 },   /* menggambar di kertas bekas */
    {  11, 16 },   /* mengumpulkan ranting */
    {  12, 16 },   /* menimba air untuk warga */
    {  13, 16 },   /* menggiring kambing tetangga */
    {  31, 16 },   /* ranting yang "mudah dijangkau" */
    {  42, 16 },   /* menangkap ikan dengan tangan kosong */
    /* Pekerjaan kasar: terlalu berat untuk umur lanjut */
    {  17, 36 },   /* upah harian di pasar (setelah itu ada pekerjaan tetap, id 18) */
    {  10, 56 },   /* membantu memanen */
    {  60, 56 },   /* membangun bagian rumah */
    {  43, 56 },   /* berenang menyeberang */
    {  32, 66 },   /* menebang pohon di lereng curam */
    {  36, 66 },   /* menerobos rawa berkabut */
    { 105, 66 },   /* berpatroli perbatasan */
    { 106, 66 },   /* menghadang pencuri ternak */
    { 506, 66 },   /* jalan pintas lembah curam */
    {  34, 76 },   /* menguntit buruan */
    { 110, 76 },   /* memburu beruang tua */
    { 111, 76 },   /* duel dengan penjaga muda */
    { 510, 76 },   /* membuka rute lintas pegunungan */
    { 511, 76 },   /* mendaki puncak baru */
    /* Pintu masuk tingkat pemula tiap jalur: yang belum memulai sampai umur 36 tidak lagi disambut sebagai murid */
    { 100, 36 }, { 200, 36 }, { 300, 36 }, { 400, 36 }, { 500, 36 }, { 600, 36 }, { 900, 36 },
    { 906, 66 },   /* menggali kantong bijih di dinding retak */
};
#define N_BATAS ((int)(sizeof BATAS_UMUR / sizeof BATAS_UMUR[0]))

int aksiBatasUmur(int id) {
    int i;
    for (i = 0; i < N_BATAS; i++) if (BATAS_UMUR[i].id == id) return BATAS_UMUR[i].maks;
    return 0;
}
