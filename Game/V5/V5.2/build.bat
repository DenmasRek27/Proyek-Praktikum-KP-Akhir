@echo off
rem Kisah di Tanah Perbatasan V5 - butuh MinGW-w64 (gcc) di PATH
gcc -O2 -Wall -Wextra -std=gnu99 book.c game.c ending.c jalur.c journal.c outcome.c player.c util.c ^
    aksi_registry.c aksi_umum.c aksi_pedang.c aksi_akar.c aksi_kertas.c aksi_kantong.c ^
    aksi_langkah.c aksi_lentera.c aksi_acak.c -o kisah.exe -lgdi32 -mwindows
if errorlevel 1 (echo BUILD GAGAL) else (echo OK: kisah.exe)
