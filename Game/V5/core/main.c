#include <stdio.h>
#include "aksi.h"

/* shortcut: hanya uji sambung; ganti dengan loop permainan saat UI dibuat */
int main(void) {
    int i, bad = 0;
    for (i = 0; i < aksiTotal(); i++)
        if (aksiCariId(aksiKe(i)->id) != aksiKe(i)) bad++;
    printf("aksi: %d, id ganda: %d\n", aksiTotal(), bad);
    return bad != 0;
}
