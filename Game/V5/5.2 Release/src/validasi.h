#ifndef SO_VALIDASI_H
#define SO_VALIDASI_H

/* Pemeriksa struktur data cerita. Dijalankan di uji otomatis (dan bisa dipanggil
 * kapan saja): tidak mengubah keadaan permainan. */

/* Memeriksa seluruh pohon aksi: id unik, induk valid, tanpa siklus, kedalaman <= MAXSTK,
 * rentang field, energi terjangkau, pembuka acak/sub punya jalan keluar, flag yang disyaratkan
 * memang bisa diperoleh. Laporan teks ditulis ke `lap` (boleh NULL).
 * Mengembalikan jumlah GALAT (0 = sehat); jumlah peringatan lewat *peringatan (boleh NULL). */
int validasiPohon(char *lap, int kap, int *peringatan);

/* Laporan penggunaan setiap flag: diberi oleh? disyaratkan oleh? dibaca kode? */
int validasiFlag(char *lap, int kap);

#endif
