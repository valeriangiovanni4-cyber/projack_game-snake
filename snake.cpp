#include <ncurses.h>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <cstdio>

const int LEBAR  = 64;
const int TINGGI = 32;

const int LEBAR_PANEL = 26;                       
const int JARAK_PANEL = 3;                        
const int LEBAR_TOTAL = LEBAR + 2 + JARAK_PANEL + LEBAR_PANEL;

const int MIN_KOLOM = 100;
const int MIN_BARIS = 36;

const int KARTU_W = 34;                           
const int KARTU_H = 4;
const int PRATINJAU_W = 22;
const int PRATINJAU_H = 12;          
const int MENU_W = KARTU_W + 4 + PRATINJAU_W;    
const int MENU_H = 22;

enum Level { EASY = 0, MEDIUM = 1, HARD = 2, JUMLAH_LEVEL = 3 };

const char* NAMA_LEVEL[JUMLAH_LEVEL] = {
    "EASY", "MEDIUM", "HARD"
};

const char* DESKRIPSI_LEVEL[JUMLAH_LEVEL] = {
    "2 sekat lurus", "3 sekat lurus", "4 sekat berlekuk"
};

enum Pasangan {
    P_DASAR = 1,
    P_REDUP,
    P_TERANG,
    P_TEKS_JUDUL,
    P_BINGKAI,
    P_DINDING,
    P_LATAR_A,
    P_LATAR_B,
    P_KEPALA,
    P_BADAN_A,
    P_BADAN_B,
    P_MAKANAN,
    P_AKSEN_EASY, P_AKSEN_MEDIUM, P_AKSEN_HARD,          // teks aksen level
    P_LENCANA_EASY, P_LENCANA_MEDIUM, P_LENCANA_HARD,    // lencana level
    P_METER_REDUP,
    P_METER_KOSONG,
    P_JUDUL0, P_JUDUL1, P_JUDUL2, P_JUDUL3, P_JUDUL4,    // gradasi judul
    P_BAHAYA,
    P_EMAS
};

int ularX[LEBAR * TINGGI];
int ularY[LEBAR * TINGGI];
int panjang = 3;

int makananX;
int makananY;

int skor = 0;

int arahX = 1;
int arahY = 0;

bool selesai = false;

typedef bool Peta[TINGGI + 2][LEBAR + 2];
Peta dinding;

int  levelAktif   = EASY;     // level yang sedang dimainkan
int  levelDipilih = EASY;     // posisi kursor di menu
int  rekor[JUMLAH_LEVEL] = {0, 0, 0};
bool rekorBaru = false;

int maks(int a, int b) { return a > b ? a : b; }

int tengahX(int lebar) {
    int baris, kolom;
    getmaxyx(stdscr, baris, kolom);
    (void)baris;
    return maks(0, (kolom - lebar) / 2);
}

int tengahY(int tinggi) {
    int baris, kolom;
    getmaxyx(stdscr, baris, kolom);
    (void)kolom;
    return maks(0, (baris - tinggi) / 2);
}

bool ukuranCukup() {
    int baris, kolom;
    getmaxyx(stdscr, baris, kolom);
    return baris >= MIN_BARIS && kolom >= MIN_KOLOM;
}

// Gambar hanya pada area terminal yang sedang terlihat.
void titik(int y, int x, int pasangan, chtype ch = ' ', int atribut = 0) {
    int baris, kolom;
    getmaxyx(stdscr, baris, kolom);

    if (y < 0 || y >= baris || x < 0 || x >= kolom) return;

    attron(COLOR_PAIR(pasangan) | atribut);
    mvaddch(y, x, ch);
    attroff(COLOR_PAIR(pasangan) | atribut);
}

void teks(int y, int x, int pasangan, const char* s, int atribut = 0) {
    int baris, kolom;
    getmaxyx(stdscr, baris, kolom);

    if (y < 0 || y >= baris || x < 0 || x >= kolom) return;

    int sisa = kolom - x;
    if (sisa <= 0) return;

    attron(COLOR_PAIR(pasangan) | atribut);
    mvaddnstr(y, x, s, sisa);
    attroff(COLOR_PAIR(pasangan) | atribut);
}

// Sinkronkan ulang ukuran ncurses dan paksa terminal menggambar ulang layar.
void tanganiResize() {
    // 0,0 meminta ncurses membaca ukuran terminal yang terbaru.
    resizeterm(0, 0);
    clearok(stdscr, TRUE);
    touchwin(stdscr);
    werase(stdscr);
    wrefresh(stdscr);
}

void teksTengah(int y, int pasangan, const char* s, int atribut = 0) {
    teks(y, tengahX((int)strlen(s)), pasangan, s, atribut);
}

// teks yang berpusat pada kolom pusatX
void teksPusat(int y, int pusatX, int pasangan, const char* s, int atribut = 0) {
    teks(y, maks(0, pusatX - (int)strlen(s) / 2), pasangan, s, atribut);
}

void garisLayar(int y, int x, int panjangGaris, int pasangan) {
    for (int i = 0; i < panjangGaris; i++) {
        titik(y, x + i, pasangan, ACS_HLINE);
    }
}

void kotak(int y, int x, int tinggi, int lebar, int pasangan, int atribut = 0) {
    if (tinggi < 2 || lebar < 2) return;

    // Gunakan titik() agar koordinat di luar layar otomatis diabaikan.
    titik(y, x, pasangan, ACS_ULCORNER, atribut);
    titik(y, x + lebar - 1, pasangan, ACS_URCORNER, atribut);
    titik(y + tinggi - 1, x, pasangan, ACS_LLCORNER, atribut);
    titik(y + tinggi - 1, x + lebar - 1, pasangan, ACS_LRCORNER, atribut);

    for (int i = 1; i < lebar - 1; i++) {
        titik(y, x + i, pasangan, ACS_HLINE, atribut);
        titik(y + tinggi - 1, x + i, pasangan, ACS_HLINE, atribut);
    }
    for (int j = 1; j < tinggi - 1; j++) {
        titik(y + j, x, pasangan, ACS_VLINE, atribut);
        titik(y + j, x + lebar - 1, pasangan, ACS_VLINE, atribut);
    }
}

void lencana(int y, int x, int level) {
    char buf[32];
    snprintf(buf, sizeof(buf), " %s ", NAMA_LEVEL[level]);
    teks(y, x, P_LENCANA_EASY + level, buf, A_BOLD);
}

void barisPetunjuk(int y, int pusatX, int n, const char* const tombol[],
                   const char* const aksi[]) {
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += (int)strlen(tombol[i]) + 1 + (int)strlen(aksi[i]);
        if (i < n - 1) total += 3;
    }

    int x = maks(0, pusatX - total / 2);
    for (int i = 0; i < n; i++) {
        teks(y, x, P_TERANG, tombol[i], A_BOLD);
        x += (int)strlen(tombol[i]) + 1;
        teks(y, x, P_REDUP, aksi[i]);
        x += (int)strlen(aksi[i]) + 3;
    }
}

void pesanTerlaluKecil() {
    int baris, kolom;
    getmaxyx(stdscr, baris, kolom);

    char buf[64];
    snprintf(buf, sizeof(buf), "Butuh minimal %dx%d, sekarang %dx%d",
             MIN_KOLOM, MIN_BARIS, kolom, baris);

    teksTengah(baris / 2 - 1, P_BAHAYA, "Terminal terlalu kecil", A_BOLD);
    teksTengah(baris / 2, P_REDUP, buf);
}

void tetapkan(short id, short fg, short bg, short fg8, short bg8) {
    if (COLORS >= 256) {
        init_pair(id, fg, bg);
    } else {
        init_pair(id, fg8, bg8);
    }
}

void siapkanWarna() {
    start_color();

    tetapkan(P_DASAR,       250, 233, COLOR_WHITE,  COLOR_BLACK);
    tetapkan(P_REDUP,       245, 233, COLOR_WHITE,  COLOR_BLACK);
    tetapkan(P_TERANG,      253, 233, COLOR_WHITE,  COLOR_BLACK);
    tetapkan(P_TEKS_JUDUL,   79, 233, COLOR_CYAN,   COLOR_BLACK);

    tetapkan(P_BINGKAI,      60,  60, COLOR_BLUE,    COLOR_BLUE);
    tetapkan(P_DINDING,     138, 138, COLOR_MAGENTA, COLOR_MAGENTA);
    tetapkan(P_LATAR_A,     234, 234, COLOR_BLACK,   COLOR_BLACK);
    tetapkan(P_LATAR_B,     235, 235, COLOR_BLACK,   COLOR_BLACK);

    tetapkan(P_KEPALA,       23,  86, COLOR_BLACK,   COLOR_CYAN);
    tetapkan(P_BADAN_A,      72,  72, COLOR_GREEN,   COLOR_GREEN);
    tetapkan(P_BADAN_B,      65,  65, COLOR_GREEN,   COLOR_GREEN);
    tetapkan(P_MAKANAN,      94, 179, COLOR_BLACK,   COLOR_YELLOW);

    tetapkan(P_AKSEN_EASY,   108, 233, COLOR_GREEN,  COLOR_BLACK);
    tetapkan(P_AKSEN_MEDIUM, 179, 233, COLOR_YELLOW, COLOR_BLACK);
    tetapkan(P_AKSEN_HARD,   174, 233, COLOR_RED,    COLOR_BLACK);

    tetapkan(P_LENCANA_EASY,   233, 108, COLOR_BLACK, COLOR_GREEN);
    tetapkan(P_LENCANA_MEDIUM, 233, 179, COLOR_BLACK, COLOR_YELLOW);
    tetapkan(P_LENCANA_HARD,   233, 174, COLOR_BLACK, COLOR_RED);

    tetapkan(P_METER_REDUP,  240, 240, COLOR_BLUE,  COLOR_BLUE);
    tetapkan(P_METER_KOSONG, 236, 236, COLOR_BLACK, COLOR_BLACK);

    tetapkan(P_JUDUL0, 79, 79, COLOR_CYAN, COLOR_CYAN);
    tetapkan(P_JUDUL1, 73, 73, COLOR_CYAN, COLOR_CYAN);
    tetapkan(P_JUDUL2, 67, 67, COLOR_CYAN, COLOR_CYAN);
    tetapkan(P_JUDUL3, 61, 61, COLOR_BLUE, COLOR_BLUE);
    tetapkan(P_JUDUL4, 60, 60, COLOR_BLUE, COLOR_BLUE);

    tetapkan(P_BAHAYA, 174, 233, COLOR_RED,    COLOR_BLACK);
    tetapkan(P_EMAS,   179, 233, COLOR_YELLOW, COLOR_BLACK);

    bkgd(' ' | COLOR_PAIR(P_DASAR));
}

void sekatH(Peta p, int y, int x1, int x2) {
    for (int x = x1; x <= x2; x++) p[y][x] = true;
}

void sekatV(Peta p, int x, int y1, int y2) {
    for (int y = y1; y <= y2; y++) p[y][x] = true;
}

void isiRintangan(Peta p, int level) {
    memset(p, 0, sizeof(Peta));

    // Arena diperbesar lagi menjadi 64 x 32. Sekat disebar ke area tambahan.
    switch (level) {
        case EASY:
            sekatH(p, 7, 8, 24);
            sekatV(p, 48, 5, 14);
            sekatH(p, 25, 39, 57);
            sekatV(p, 20, 19, 28);
            sekatH(p, 15, 31, 39);
            break;

        case MEDIUM:
            sekatH(p, 6, 6, 22);
            sekatV(p, 32, 6, 15);
            sekatH(p, 15, 41, 59);
            sekatV(p, 13, 20, 28);
            sekatH(p, 26, 25, 44);
            sekatV(p, 52, 20, 29);
            sekatH(p, 9, 43, 51);
            break;

        case HARD:
            sekatH(p, 5, 5, 20);
            sekatV(p, 20, 5, 12);
            sekatH(p, 12, 20, 34);

            sekatV(p, 47, 6, 18);
            sekatH(p, 19, 34, 59);
            sekatV(p, 34, 19, 28);

            sekatH(p, 27, 8, 25);
            sekatV(p, 8, 21, 27);
            sekatH(p, 8, 38, 45);
            sekatV(p, 57, 23, 29);
            sekatH(p, 23, 49, 57);
            break;
    }
}

bool ditempatiUlar(int x, int y) {
    for (int i = 0; i < panjang; i++) {
        if (ularX[i] == x && ularY[i] == y) return true;
    }
    return false;
}

void buatMakanan() {
    do {
        makananX = rand() % LEBAR + 1;
        makananY = rand() % TINGGI + 1;
    } while (dinding[makananY][makananX] || ditempatiUlar(makananX, makananY));
}

void mulaiBaru(int level) {
    levelAktif = level;

    panjang = 3;
    skor = 0;
    arahX = 1;
    arahY = 0;
    selesai = false;
    rekorBaru = false;

    ularX[0] = LEBAR / 2;      ularY[0] = TINGGI / 2;
    ularX[1] = LEBAR / 2 - 1;  ularY[1] = TINGGI / 2;
    ularX[2] = LEBAR / 2 - 2;  ularY[2] = TINGGI / 2;

    isiRintangan(dinding, level);
    buatMakanan();
}

void input() {
    int tombol = getch();

    switch (tombol) {
        case 'w':
        case 'W':
        case KEY_UP:
            if (arahY != 1) {
                arahX = 0;
                arahY = -1;
            }
            break;

        case 's':
        case 'S':
        case KEY_DOWN:
            if (arahY != -1) {
                arahX = 0;
                arahY = 1;
            }
            break;

        case 'a':
        case 'A':
        case KEY_LEFT:
            if (arahX != 1) {
                arahX = -1;
                arahY = 0;
            }
            break;

        case 'd':
        case 'D':
        case KEY_RIGHT:
            if (arahX != -1) {
                arahX = 1;
                arahY = 0;
            }
            break;

        case 'q':
        case 'Q':
            selesai = true;
            break;

        case KEY_RESIZE:
            tanganiResize();
            break;
    }
}

void gerakUlar() {
    int kepalaX = ularX[0] + arahX;
    int kepalaY = ularY[0] + arahY;

    if (kepalaX < 1 || kepalaX > LEBAR ||
        kepalaY < 1 || kepalaY > TINGGI) {
        selesai = true;
        return;
    }

    if (dinding[kepalaY][kepalaX]) {
        selesai = true;
        return;
    }

    bool makan = (kepalaX == makananX &&
                  kepalaY == makananY);

    int batas = panjang;

    if (!makan) {
        batas--;
    }

    for (int i = 0; i < batas; i++) {
        if (kepalaX == ularX[i] &&
            kepalaY == ularY[i]) {
            selesai = true;
            return;
        }
    }

    if (makan) {
        panjang++;
        skor += 10;

        if (skor > rekor[levelAktif]) {
            rekor[levelAktif] = skor;
            rekorBaru = true;
        }
    }

    for (int i = panjang - 1; i > 0; i--) {
        ularX[i] = ularX[i - 1];
        ularY[i] = ularY[i - 1];
    }

    ularX[0] = kepalaX;
    ularY[0] = kepalaY;

    if (makan) {
        buatMakanan();
    }
}

void gambarPanel(int px, int py) {
    char buf[32];

    teks(py + 1, px, P_TEKS_JUDUL, "S N A K E", A_BOLD);
    teks(py + 2, px, P_REDUP, "permainan ular klasik");
    garisLayar(py + 3, px, LEBAR_PANEL, P_REDUP);

    teks(py + 5, px, P_REDUP, "LEVEL");
    lencana(py + 5, px + 11, levelAktif);

    snprintf(buf, sizeof(buf), "%d", skor);
    teks(py + 7, px, P_REDUP, "SKOR");
    teks(py + 7, px + 11, P_TERANG, buf, A_BOLD);

    snprintf(buf, sizeof(buf), "%d", rekor[levelAktif]);
    teks(py + 9, px, P_REDUP, "REKOR");
    teks(py + 9, px + 11, P_EMAS, buf, A_BOLD);

    snprintf(buf, sizeof(buf), "%d", panjang);
    teks(py + 11, px, P_REDUP, "PANJANG");
    teks(py + 11, px + 11, P_TERANG, buf);

    garisLayar(py + 13, px, LEBAR_PANEL, P_REDUP);

    teks(py + 15, px, P_REDUP, "KONTROL");
    teks(py + 16, px, P_TERANG, "W A S D", A_BOLD);
    teks(py + 16, px + 11, P_REDUP, "gerak");
    teks(py + 17, px, P_TERANG, "Panah", A_BOLD);
    teks(py + 17, px + 11, P_REDUP, "gerak");
    teks(py + 18, px, P_TERANG, "Q", A_BOLD);
    teks(py + 18, px + 11, P_REDUP, "keluar");

    titik(py + 20, px, P_MAKANAN, '*', A_BOLD);
    teks(py + 20, px + 2, P_REDUP, "makanan  +10 poin");
}

void gambarArena() {
    erase();
    clearok(stdscr, TRUE);

    if (!ukuranCukup()) {
        pesanTerlaluKecil();
        return;
    }

    int ox = tengahX(LEBAR_TOTAL);
    int oy = tengahY(TINGGI + 2);

    for (int x = 0; x <= LEBAR + 1; x++) {
        titik(oy, ox + x, P_BINGKAI);
        titik(oy + TINGGI + 1, ox + x, P_BINGKAI);
    }
    for (int y = 0; y <= TINGGI + 1; y++) {
        titik(oy + y, ox, P_BINGKAI);
        titik(oy + y, ox + LEBAR + 1, P_BINGKAI);
    }

    for (int y = 1; y <= TINGGI; y++) {
        for (int x = 1; x <= LEBAR; x++) {
            int p = dinding[y][x]
                        ? P_DINDING
                        : (((x + y) % 2 == 0) ? P_LATAR_A : P_LATAR_B);
            titik(oy + y, ox + x, p);
        }
    }

    for (int i = panjang - 1; i >= 1; i--) {
        titik(oy + ularY[i], ox + ularX[i],
              (i % 2 == 0) ? P_BADAN_A : P_BADAN_B);
    }
    titik(oy + ularY[0], ox + ularX[0], P_KEPALA, 'O', A_BOLD);

    titik(oy + makananY, ox + makananX, P_MAKANAN, '*', A_BOLD);

    gambarPanel(ox + LEBAR + 2 + JARAK_PANEL, oy);
}

void gambar() {
    gambarArena();
    refresh();
}

const char* FONT_JUDUL[5][5] = {
    { ".####", "#....", ".###.", "....#", "####." },   // S
    { "#...#", "##..#", "#.#.#", "#..##", "#...#" },   // N
    { ".###.", "#...#", "#####", "#...#", "#...#" },   // A
    { "#...#", "#..#.", "###..", "#..#.", "#...#" },   // K
    { "#####", "#....", "####.", "#....", "#####" }    // E
};

const int LEBAR_JUDUL = (5 * 5 + 4) * 2;   // 58 kolom

void gambarJudul(int y, int x) {
    for (int baris = 0; baris < 5; baris++) {
        for (int huruf = 0; huruf < 5; huruf++) {
            for (int kol = 0; kol < 5; kol++) {
                if (FONT_JUDUL[huruf][baris][kol] == '#') {
                    int px = x + (huruf * 6 + kol) * 2;
                    titik(y + baris, px,     P_JUDUL0 + baris);
                    titik(y + baris, px + 1, P_JUDUL0 + baris);
                }
            }
        }
    }
}

void gambarPratinjau(int y0, int x0, int level) {
    Peta tmp;
    isiRintangan(tmp, level);

    int aksen = P_AKSEN_EASY + level;

    kotak(y0, x0, PRATINJAU_H, PRATINJAU_W, aksen);
    teks(y0, x0 + 2, aksen, " PRATINJAU ", A_BOLD);

    // Pratinjau menu tetap berukuran sama; isinya mengambil sampel
    // dari arena permainan yang sekarang lebih besar.
    const int PREVIEW_KOLOM = PRATINJAU_W - 2;
    const int PREVIEW_BARIS = PRATINJAU_H - 2;
    for (int py = 0; py < PREVIEW_BARIS; py++) {
        for (int px = 0; px < PREVIEW_KOLOM; px++) {
            int x = 1 + px * (LEBAR - 1) / (PREVIEW_KOLOM - 1);
            int y = 1 + py * (TINGGI - 1) / (PREVIEW_BARIS - 1);
            bool tembok = tmp[y][x];

            int p = tembok
                        ? P_DINDING
                        : (((px + py) % 2 == 0) ? P_LATAR_A : P_LATAR_B);
            titik(y0 + 1 + py, x0 + 1 + px, p);
        }
    }

    int sy = PREVIEW_BARIS / 2;
    int sx = PREVIEW_KOLOM / 2;
    for (int i = 2; i >= 0; i--) {
        titik(y0 + 1 + sy, x0 + 1 + sx - i,
              i == 0 ? P_KEPALA : P_BADAN_A);
    }
}

void gambarKartu(int i, bool aktif, int y, int x) {
    int aksen = P_AKSEN_EASY + i;
    int warnaTeks = aktif ? aksen : P_REDUP;
    char buf[32];

    kotak(y, x, KARTU_H, KARTU_W, warnaTeks, aktif ? A_BOLD : 0);

    // baris 1: penunjuk, nama level, meter kesulitan
    if (aktif) teks(y + 1, x + 1, aksen, ">", A_BOLD);
    teks(y + 1, x + 3, warnaTeks, NAMA_LEVEL[i], aktif ? A_BOLD : 0);

    for (int b = 0; b < 3; b++) {
        int p = (b <= i)
                    ? (aktif ? P_LENCANA_EASY + i : P_METER_REDUP)
                    : P_METER_KOSONG;
        int mx = x + KARTU_W - 11 + b * 3;
        titik(y + 1, mx, p);
        titik(y + 1, mx + 1, p);
    }

    teks(y + 2, x + 3, aktif ? P_TERANG : P_REDUP, DESKRIPSI_LEVEL[i]);

    snprintf(buf, sizeof(buf), "Rekor %4d", rekor[i]);
    teks(y + 2, x + KARTU_W - 13, aktif ? P_EMAS : P_REDUP, buf);
}

void gambarMenu(int pilih) {
    erase();
    clearok(stdscr, TRUE);

    if (!ukuranCukup()) {
        pesanTerlaluKecil();
        refresh();
        return;
    }

    int oy = tengahY(MENU_H);
    int ox = tengahX(MENU_W);

    // judul
    gambarJudul(oy, tengahX(LEBAR_JUDUL));

    // subjudul
    int sx = tengahX(39);
    garisLayar(oy + 6, sx, 8, P_REDUP);
    teks(oy + 6, sx + 9, P_REDUP, "P I L I H   L E V E L");
    garisLayar(oy + 6, sx + 31, 8, P_REDUP);

    // kartu level + pratinjau
    int cy = oy + 8;
    for (int i = 0; i < JUMLAH_LEVEL; i++) {
        gambarKartu(i, i == pilih, cy + i * KARTU_H, ox);
    }
    gambarPratinjau(cy, ox + KARTU_W + 4, pilih);

    // petunjuk
    const char* const tombol[] = { "Panah", "Enter", "1-3", "Q" };
    const char* const aksi[]   = { "pilih", "mulai", "cepat", "keluar" };
    barisPetunjuk(oy + MENU_H - 1, tengahX(0), 4, tombol, aksi);

    refresh();
}

int pilihLevel() {
    timeout(-1);

    while (true) {
        gambarMenu(levelDipilih);

        int tombol = getch();

        switch (tombol) {
            case KEY_UP:
            case 'w':
            case 'W':
                levelDipilih = (levelDipilih + JUMLAH_LEVEL - 1) % JUMLAH_LEVEL;
                break;

            case KEY_DOWN:
            case 's':
            case 'S':
                levelDipilih = (levelDipilih + 1) % JUMLAH_LEVEL;
                break;

            case '1': levelDipilih = EASY;   return levelDipilih;
            case '2': levelDipilih = MEDIUM; return levelDipilih;
            case '3': levelDipilih = HARD;   return levelDipilih;

            case '\n':
            case '\r':
            case KEY_ENTER:
            case ' ':
                return levelDipilih;

            case KEY_RESIZE:
                tanganiResize();
                break;

            case 'q':
            case 'Q':
                return -1;
        }
    }
}


enum Aksi { AKSI_MENU, AKSI_ULANG, AKSI_KELUAR };

void gambarOverlay() {
    if (!ukuranCukup()) return;

    const int W = 36;
    const int H = 12;

    
    int x = tengahX(LEBAR_TOTAL) + (LEBAR + 2 - W) / 2;
    int y = tengahY(TINGGI + 2) + (TINGGI + 2 - H) / 2;
    int pusat = x + W / 2;
    char buf[32];

    // latar kotak
    for (int j = 0; j < H; j++) {
        for (int i = 0; i < W; i++) {
            titik(y + j, x + i, P_DASAR);
        }
    }
    kotak(y, x, H, W, P_BAHAYA);

    teksPusat(y + 2, pusat, P_BAHAYA, "G A M E   O V E R", A_BOLD);

    teks(y + 4, x + 8, P_REDUP, "LEVEL");
    lencana(y + 4, x + 18, levelAktif);

    snprintf(buf, sizeof(buf), "%d", skor);
    teks(y + 5, x + 8, P_REDUP, "SKOR");
    teks(y + 5, x + 19, P_TERANG, buf, A_BOLD);

    snprintf(buf, sizeof(buf), "%d", rekor[levelAktif]);
    teks(y + 6, x + 8, P_REDUP, "REKOR");
    teks(y + 6, x + 19, P_EMAS, buf, A_BOLD);

    if (rekorBaru) {
        teksPusat(y + 8, pusat, P_EMAS, "* REKOR BARU *", A_BOLD);
    }

    const char* const tombol[] = { "Enter", "R", "Q" };
    const char* const aksi[]   = { "menu", "ulangi", "keluar" };
    barisPetunjuk(y + 10, pusat, 3, tombol, aksi);
}

int gameOver() {
    flushinp();       
    timeout(-1);

    while (true) {
        gambarArena();
        gambarOverlay();
        refresh();

        int tombol = getch();

        if (tombol == '\n' || tombol == '\r' || tombol == KEY_ENTER) {
            return AKSI_MENU;
        }
        if (tombol == 'r' || tombol == 'R') {
            return AKSI_ULANG;
        }
        if (tombol == 'q' || tombol == 'Q') {
            return AKSI_KELUAR;
        }
        if (tombol == KEY_RESIZE) {
            tanganiResize();
        }
    }
}


void mainkan(int level) {
    mulaiBaru(level);
    timeout(120);

    while (!selesai) {
        gambar();
        input();

        if (!selesai) {
            gerakUlar();
        }
    }
}

int main() {
    srand(time(NULL));

    initscr();

    if (!has_colors()) {
        endwin();
        printf("Terminal ini tidak mendukung warna.\n");
        return 1;
    }

    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    intrflush(stdscr, FALSE);
    siapkanWarna();
    resizeterm(0, 0);

    int level = pilihLevel();

    while (level >= 0) {
        mainkan(level);

        int aksi = gameOver();

        if (aksi == AKSI_ULANG) {
            continue;                
        } else if (aksi == AKSI_MENU) {
            level = pilihLevel();
        } else {
            level = -1;
        }
    }

    endwin();

    return 0;
}