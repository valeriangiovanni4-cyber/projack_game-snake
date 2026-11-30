#include <ncurses.h>
#include <cstdlib>
#include <ctime>

const int LEBAR = 40;
const int TINGGI = 20;

int ularX[LEBAR * TINGGI];
int ularY[LEBAR * TINGGI];
int panjang = 3;

int makananX;
int makananY;

int skor = 0;

int arahX = 1;
int arahY = 0;

bool selesai = false;

// Membuat makanan
void buatMakanan() {
    makananX = rand() % LEBAR + 1;
    makananY = rand() % TINGGI + 1;
}

// Menggambar game
void gambar() {
    clear();

    // Dinding atas dan bawah
    for (int x = 0; x <= LEBAR + 1; x++) {
        mvaddch(0, x, '#');
        mvaddch(TINGGI + 1, x, '#');
    }

    // Dinding kiri dan kanan
    for (int y = 0; y <= TINGGI + 1; y++) {
        mvaddch(y, 0, '#');
        mvaddch(y, LEBAR + 1, '#');
    }

    // Menggambar ular
    mvaddch(ularY[0], ularX[0], 'O');

    for (int i = 1; i < panjang; i++) {
        mvaddch(ularY[i], ularX[i], 'o');
    }

    // Menggambar makanan
    mvaddch(makananY, makananX, '*');

    // Menampilkan skor
    mvprintw(TINGGI + 3, 0, "SKOR: %d", skor);
    mvprintw(TINGGI + 4, 0,
             "W/A/S/D atau panah: gerak | Q: keluar");

    refresh();
}

// Membaca keyboard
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
    }
}

// Menggerakkan ular
void gerakUlar() {
    int kepalaX = ularX[0] + arahX;
    int kepalaY = ularY[0] + arahY;

    // Mengecek tabrakan dengan dinding
    if (kepalaX < 1 || kepalaX > LEBAR ||
        kepalaY < 1 || kepalaY > TINGGI) {
        selesai = true;
        return;
    }

    // Mengecek apakah ular makan
    bool makan = (kepalaX == makananX &&
                  kepalaY == makananY);

    // Mengecek tabrakan dengan tubuh sendiri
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

    // Menggeser tubuh ular
    if (makan) {
        panjang++;
        skor += 10;
    }

    for (int i = panjang - 1; i > 0; i--) {
        ularX[i] = ularX[i - 1];
        ularY[i] = ularY[i - 1];
    }

    // Memindahkan kepala ular
    ularX[0] = kepalaX;
    ularY[0] = kepalaY;

    // Membuat makanan baru
    if (makan) {
        buatMakanan();
    }
}

// Menampilkan Game Over
void gameOver() {
    clear();

    mvprintw(5, 12, "===== GAME OVER =====");
    mvprintw(7, 12, "SKOR AKHIR: %d", skor);
    mvprintw(9, 12, "TERIMA KASIH SUDAH BERMAIN!");

    refresh();

    timeout(-1);
    getch();
}

// Program utama
int main() {
    srand(time(NULL));

    initscr();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    timeout(120);

    // Posisi awal ular
    ularX[0] = 10;
    ularY[0] = 10;

    ularX[1] = 9;
    ularY[1] = 10;

    ularX[2] = 8;
    ularY[2] = 10;

    buatMakanan();

    // Perulangan permainan
    while (!selesai) {
        gambar();
        input();

        if (!selesai) {
            gerakUlar();
        }
    }

    gameOver();

    endwin();

    return 0;
}