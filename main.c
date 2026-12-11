/*
 *  SIMULASI Netflik (Terminal, Bahasa C)
 * ----------------------------------------------------------------------------
 *  Fitur wajib : tambah video, buat watchlist, lihat video, putar, hentikan,
 *                kelola watchlist (edit/hapus)
 *  Fitur bonus : riwayat tontonan, cari video, beri ratingf
 *  Fitur kreatif: login/registrasi (user & admin), data tersimpan di file .txt,
 *                 tampilan berwarna ala Netflix, progress bar pemutaran
 *
 *  Cara compile:
 *  Windows / Linux / Mac :  gcc main.c -o netflix
 *  Akun admin bawaan        :  username "admin"  |  password "admin123"
 *
 * ini ada akun admin dan akun yang bisa ditambahkan sendiri kak, akun admin punya kuasa khusus yang bisa menambah dan menghapus videonya
 *
 * Datanya disimpan di: videos.txt dan users.txt (satu folder dengan program kak)
 * catatan : ini bisa digunakan oleh pengguna linux dan pengguna windows, jika menggunakan salah satunya akan ada kode yang berwarna
 * abu abu yang berarti kode yang berjalan adalah kode yang berwarna berlaku untuk linux dan windowsnya kak fahri dan kak ikbal
 */

#define _CRT_SECURE_NO_WARNINGS
#ifndef _WIN32
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#else
#include <unistd.h>
#include <termios.h>
#include <sys/select.h>
#endif

/* ------------------------------ KONSTANTA --------------------------------- */
#define MAX_VIDEO 200    /* jumlah video di katalog                        */
#define MAX_USER 50      /* jumlah akun                                    */
#define MAX_WL 20        /* watchlist per user                             */
#define MAX_WL_VIDEO 100 /* video per watchlist                            */
#define MAX_RIWAYAT 100  /* riwayat tontonan per user                      */

#define JUDUL_LEN 80
#define KAT_LEN 40
#define NAMA_WL_LEN 40
#define USER_LEN 32
#define PASS_HEX_LEN 70
#define WAKTU_LEN 20

#define FILE_VIDEO "videos.txt"
#define FILE_USER "users.txt"

#ifndef TICK_MS
#define TICK_MS 100 /* jeda tiap langkah progress bar (milidetik)     */
#endif
#define TOTAL_TICK 100 /* 100 langkah x 100 ms = 10 detik per video      */
#define LEBAR_BAR 40

/* Warna ANSI */
#define MERAH "\033[1;31m"
#define PUTIH "\033[1;37m"
#define ABU "\033[90m"
#define HIJAU "\033[1;32m"
#define KUNING "\033[1;33m"
#define RESET "\033[0m"

/* ------------------------------ STRUCT ------------------------------------ */

/* Data satu video/film/series di katalog */
typedef struct
{
    int id;
    char judul[JUDUL_LEN];
    char kategori[KAT_LEN];
    int durasi;       /* menit                                              */
    float ratingAwal; /* rating dari admin (1.0-10.0)                       */
    float rating;     /* rata-rata rating pengguna (atau ratingAwal)        */
} Video;

/* Daftar tontonan: nama daftar + koleksi video (salinan data video) */
typedef struct
{
    char nama[NAMA_WL_LEN];
    int jumlah;
    Video isi[MAX_WL_VIDEO];
} Watchlist;

/* Satu catatan riwayat tontonan */
typedef struct
{
    int idVideo;
    char judul[JUDUL_LEN];
    char waktu[WAKTU_LEN];
    int menit; /* durasi yang benar-benar ditonton                   */
} Riwayat;

/* Rating yang diberikan satu user pada satu video */
typedef struct
{
    int idVideo;
    float nilai; /* 1.0 - 10.0, boleh desimal                          */
} RatingUser;

/* Akun pengguna beserta seluruh datanya */
typedef struct
{
    char username[USER_LEN];
    char passHex[PASS_HEX_LEN]; /* password yang sudah disamarkan      */
    int isAdmin;
    Watchlist wl[MAX_WL];
    int jumlahWL;
    Riwayat riwayat[MAX_RIWAYAT];
    int jumlahRiwayat;
    RatingUser rating[MAX_VIDEO];
    int jumlahRating;
} User;

/* ------------------------------ DATA GLOBAL ------------------------------- */
static Video katalog[MAX_VIDEO];
static int jumlahVideo = 0;
static int nextVideoId = 1;

static User pengguna[MAX_USER];
static int jumlahUser = 0;

/* Status pemutaran: apakah ada video yang sedang diputar */
static int sedangMemutar = 0;
static int idVideoDiputar = 0;

/* Deklarasi awal */
static void simpanData(void);

/* =========================================================================
 *  BAGIAN 1 : UTILITAS TERMINAL (lintas Windows / Linux / Mac)
 * ========================================================================= */

/* Menyiapkan terminal: mengaktifkan warna ANSI di Windows */
static void setupTerminal(void)
{
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode))
        SetConsoleMode(h, mode | 0x0004); /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */
#endif
}

/* Jeda dalam milidetik */
static void delayMs(int ms)
{
#ifdef _WIN32
    Sleep(ms);
#else
    usleep((useconds_t)ms * 1000);
#endif
}

/* Membaca tombol tanpa menunggu Enter. Mengembalikan kode tombol, atau -1 jika
 * tidak ada tombol yang ditekan. Dipakai untuk menghentikan pemutaran. */
static int tombolDitekan(void)
{
#ifdef _WIN32
    if (_kbhit())
        return _getch();
    return -1;
#else
    struct termios lama, baru;
    struct timeval tv;
    fd_set fds;
    int hasil = -1;

    if (!isatty(STDIN_FILENO))
        return -1;
    if (tcgetattr(STDIN_FILENO, &lama) != 0)
        return -1;
    baru = lama;
    baru.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &baru);

    tv.tv_sec = 0;
    tv.tv_usec = 0;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0)
    {
        unsigned char c;
        if (read(STDIN_FILENO, &c, 1) == 1)
            hasil = c;
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &lama);
    return hasil;
#endif
}

static void bersihLayar(void)
{
    printf("\033[2J\033[H");
}

/* Membaca satu baris teks dengan aman (tanpa overflow) */
static void bacaTeks(const char *prompt, char *buf, int size)
{
    char *nl;
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, size, stdin))
    { /* input habis (EOF): simpan lalu keluar */
        simpanData();
        printf("\n");
        exit(0);
    }
    nl = strpbrk(buf, "\r\n");
    if (nl)
    {
        *nl = '\0';
    }
    else
    { /* baris terlalu panjang: buang sisanya */
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
        {
        }
    }
}

/* Karakter '|' dipakai sebagai pemisah di file, jadi diganti agar aman */
static void bersihkanTeks(char *s)
{
    for (; *s; s++)
        if (*s == '|')
            *s = '/';
}

/* Membaca bilangan bulat dalam rentang [min, max]; mengulang sampai valid */
static int bacaAngka(const char *prompt, int min, int max)
{
    char buf[64], *akhir;
    long v;
    for (;;)
    {
        bacaTeks(prompt, buf, sizeof buf);
        v = strtol(buf, &akhir, 10);
        if (akhir != buf && *akhir == '\0' && v >= min && v <= max)
            return (int)v;
        printf(MERAH "  Input tidak valid. Masukkan angka %d - %d.\n" RESET, min, max);
    }
}

/* Seperti bacaAngka, tetapi menekan Enter berarti "pakai nilai lama" */
static int bacaAngkaOpsional(const char *prompt, int min, int max, int lama)
{
    char buf[64], *akhir;
    long v;
    for (;;)
    {
        bacaTeks(prompt, buf, sizeof buf);
        if (buf[0] == '\0')
            return lama;
        v = strtol(buf, &akhir, 10);
        if (akhir != buf && *akhir == '\0' && v >= min && v <= max)
            return (int)v;
        printf(MERAH "  Input tidak valid. Masukkan angka %d - %d.\n" RESET, min, max);
    }
}

/* Membaca bilangan desimal dalam rentang [min, max]. Titik dan koma sama-sama
 * diterima (9.5 atau 9,5). Hasil dibulatkan ke 1 angka di belakang koma.
 * Jika bolehNol = 1, angka 0 juga diterima (dipakai sebagai "batal").
 * Jika bolehKosong = 1, menekan Enter mengembalikan nilai 'lama'. */
static float bacaDesimal(const char *prompt, float min, float max, int bolehNol,
                         int bolehKosong, float lama)
{
    char buf[64];
    for (;;)
    {
        int ok = 1, titik = 0, digit = 0, i;
        float v;
        bacaTeks(prompt, buf, sizeof buf);
        if (bolehKosong && buf[0] == '\0')
            return lama;
        for (i = 0; buf[i]; i++)
        {
            if (buf[i] == ',')
                buf[i] = '.';
            if (buf[i] == '.')
            {
                if (++titik > 1)
                    ok = 0;
            }
            else if (isdigit((unsigned char)buf[i]))
                digit++;
            else
                ok = 0;
        }
        if (ok && digit > 0)
        {
            v = (float)atof(buf);
            v = (float)((int)(v * 10.0f + 0.5f)) / 10.0f; /* bulatkan 1 desimal */
            if (bolehNol && v == 0.0f)
                return 0.0f;
            if (v >= min && v <= max)
                return v;
        }
        printf(MERAH "  Input tidak valid. Masukkan angka %.1f - %.1f (boleh desimal, contoh 8.5).\n" RESET,
               min, max);
    }
}

/* Membaca teks yang tidak boleh kosong */
static void bacaTeksWajib(const char *prompt, char *buf, int size)
{
    for (;;)
    {
        bacaTeks(prompt, buf, size);
        bersihkanTeks(buf);
        if (buf[0] != '\0')
            return;
        printf(MERAH "  Tidak boleh kosong.\n" RESET);
    }
}

/* Konfirmasi ya/tidak */
static int konfirmasi(const char *pertanyaan)
{
    char buf[16];
    printf("%s (y/n): ", pertanyaan);
    fflush(stdout);
    bacaTeks("", buf, sizeof buf);
    return (buf[0] == 'y' || buf[0] == 'Y');
}

static void tekanEnter(void)
{
    char buf[16];
    bacaTeks(ABU "\n  Tekan Enter untuk lanjut..." RESET, buf, sizeof buf);
}

/* Banner utama dengan judul halaman */
static void tampilBanner(const char *judulHalaman)
{
    bersihLayar();
    printf(MERAH "+==================================================+\n");
    printf("|" PUTIH "            N E T F L I X   S I M U L A S I       " MERAH "|\n");
    printf("+==================================================+\n" RESET);
    if (judulHalaman && judulHalaman[0])
        printf(PUTIH "  >> %s\n" RESET, judulHalaman);
    printf("\n");
}

/* Mengubah teks menjadi huruf kecil dan membuang spasi/tanda baca (untuk pencarian),
 * agar "squidgame" cocok dengan "Squid Game" dan "sci fi" cocok dengan "Sci-Fi" */
static void keKecilTanpaSpasi(const char *src, char *dst, int size)
{
    int i, j = 0;
    for (i = 0; src[i] && j < size - 1; i++)
        if (isalnum((unsigned char)src[i]))
            dst[j++] = (char)tolower((unsigned char)src[i]);
    dst[j] = '\0';
}

/* Waktu sekarang dalam format YYYY-MM-DD HH:MM */
static void waktuSekarang(char *buf, int size)
{
    time_t t = time(NULL);
    strftime(buf, (size_t)size, "%Y-%m-%d %H:%M", localtime(&t));
}

/* =========================================================================
 *  BAGIAN 2 : KEAMANAN SEDERHANA (penyamaran password)
 * ========================================================================= */

/* Menyamarkan password dengan XOR + kunci, hasilnya berupa teks heksadesimal.
 * Catatan: ini hanya penyamaran sederhana untuk keperluan tugas. */
static void samarkan(const char *plain, char *hex)
{
    const char *kunci = "NFLX";
    int n = (int)strlen(plain), k = (int)strlen(kunci), i;
    for (i = 0; i < n; i++)
        sprintf(hex + 2 * i, "%02X", (unsigned)((plain[i] ^ kunci[i % k]) & 0xFF));
    hex[2 * n] = '\0';
}

/* =========================================================================
 *  BAGIAN 3 : PENCARIAN DAN PERHITUNGAN DATA
 * ========================================================================= */

static int cariIndexVideo(int id)
{
    int i;
    for (i = 0; i < jumlahVideo; i++)
        if (katalog[i].id == id)
            return i;
    return -1;
}

static User *cariUser(const char *username)
{
    int i;
    for (i = 0; i < jumlahUser; i++)
        if (strcmp(pengguna[i].username, username) == 0)
            return &pengguna[i];
    return NULL;
}

/* Menghitung ulang rating satu video = rata-rata rating semua pengguna.
 * Jika belum ada yang memberi rating, dipakai rating awal dari admin. */
static void hitungRating(Video *v)
{
    int i, j, jumlah = 0;
    float total = 0.0f;
    for (i = 0; i < jumlahUser; i++)
        for (j = 0; j < pengguna[i].jumlahRating; j++)
            if (pengguna[i].rating[j].idVideo == v->id)
            {
                total += pengguna[i].rating[j].nilai;
                jumlah++;
            }
    v->rating = jumlah > 0 ? total / (float)jumlah : v->ratingAwal;
}

/* Menyalin data terbaru sebuah video ke semua watchlist yang memuatnya
 * (karena watchlist menyimpan salinan data video) */
static void sinkronWatchlist(const Video *v)
{
    int i, j, k;
    for (i = 0; i < jumlahUser; i++)
        for (j = 0; j < pengguna[i].jumlahWL; j++)
            for (k = 0; k < pengguna[i].wl[j].jumlah; k++)
                if (pengguna[i].wl[j].isi[k].id == v->id)
                    pengguna[i].wl[j].isi[k] = *v;
}

/* Menghapus sebuah video dari SEMUA watchlist dan rating pengguna */
static void hapusVideoDariSemuaUser(int id)
{
    int i, j, k, m;
    for (i = 0; i < jumlahUser; i++)
    {
        User *u = &pengguna[i];
        for (j = 0; j < u->jumlahWL; j++)
        {
            Watchlist *w = &u->wl[j];
            for (k = 0, m = 0; k < w->jumlah; k++)
                if (w->isi[k].id != id)
                    w->isi[m++] = w->isi[k];
            w->jumlah = m;
        }
        for (k = 0, m = 0; k < u->jumlahRating; k++)
            if (u->rating[k].idVideo != id)
                u->rating[m++] = u->rating[k];
        u->jumlahRating = m;
    }
}

/* =========================================================================
 *  BAGIAN 4 : PENYIMPANAN DATA KE FILE (.txt)
 * ========================================================================= */

/* Memecah baris berpemisah '|' menjadi beberapa field. Mengembalikan jumlah field */
static int pecah(char *s, char *f[], int maks)
{
    int n = 0;
    char *p;
    f[n++] = s;
    for (p = s; *p && n < maks; p++)
        if (*p == '|')
        {
            *p = '\0';
            f[n++] = p + 1;
        }
    return n;
}

/* Menyimpan seluruh data (video + pengguna) ke file */
static void simpanData(void)
{
    FILE *f;
    int i, j, k;

    f = fopen(FILE_VIDEO, "w");
    if (f)
    {
        for (i = 0; i < jumlahVideo; i++)
            fprintf(f, "%d|%s|%s|%d|%.1f\n", katalog[i].id, katalog[i].judul,
                    katalog[i].kategori, katalog[i].durasi, katalog[i].ratingAwal);
        fclose(f);
    }
    else
    {
        printf(MERAH "  Gagal menyimpan %s\n" RESET, FILE_VIDEO);
    }

    f = fopen(FILE_USER, "w");
    if (f)
    {
        for (i = 0; i < jumlahUser; i++)
        {
            User *u = &pengguna[i];
            fprintf(f, "USER|%s|%s|%d\n", u->username, u->passHex, u->isAdmin);
            for (j = 0; j < u->jumlahRating; j++)
                fprintf(f, "RATING|%d|%.1f\n", u->rating[j].idVideo, u->rating[j].nilai);
            for (j = 0; j < u->jumlahWL; j++)
            {
                fprintf(f, "WL|%s\n", u->wl[j].nama);
                for (k = 0; k < u->wl[j].jumlah; k++)
                    fprintf(f, "WV|%d\n", u->wl[j].isi[k].id);
            }
            for (j = 0; j < u->jumlahRiwayat; j++)
                fprintf(f, "HIST|%d|%s|%s|%d\n", u->riwayat[j].idVideo,
                        u->riwayat[j].judul, u->riwayat[j].waktu, u->riwayat[j].menit);
        }
        fclose(f);
    }
    else
    {
        printf(MERAH "  Gagal menyimpan %s\n" RESET, FILE_USER);
    }
}

/* Memuat katalog video. Mengembalikan 0 jika file belum ada */
static int muatVideo(void)
{
    FILE *f = fopen(FILE_VIDEO, "r");
    char line[512], *fl[6];
    if (!f)
        return 0;
    while (fgets(line, sizeof line, f) && jumlahVideo < MAX_VIDEO)
    {
        Video *v = &katalog[jumlahVideo];
        line[strcspn(line, "\r\n")] = '\0';
        if (pecah(line, fl, 6) < 5)
            continue;
        memset(v, 0, sizeof *v);
        v->id = atoi(fl[0]);
        snprintf(v->judul, JUDUL_LEN, "%s", fl[1]);
        snprintf(v->kategori, KAT_LEN, "%s", fl[2]);
        v->durasi = atoi(fl[3]);
        v->ratingAwal = (float)atof(fl[4]);
        v->rating = v->ratingAwal;
        if (v->id >= nextVideoId)
            nextVideoId = v->id + 1;
        jumlahVideo++;
    }
    fclose(f);
    return 1;
}

/* Memuat akun beserta watchlist, riwayat, dan rating. 0 jika file belum ada */
static int muatUser(void)
{
    FILE *f = fopen(FILE_USER, "r");
    char line[512], *fl[6];
    User *u = NULL;
    Watchlist *w = NULL;
    if (!f)
        return 0;

    while (fgets(line, sizeof line, f))
    {
        int n;
        line[strcspn(line, "\r\n")] = '\0';
        if (!line[0])
            continue;
        n = pecah(line, fl, 6);

        if (strcmp(fl[0], "USER") == 0 && n >= 4 && jumlahUser < MAX_USER)
        {
            u = &pengguna[jumlahUser++];
            memset(u, 0, sizeof *u);
            snprintf(u->username, USER_LEN, "%s", fl[1]);
            snprintf(u->passHex, PASS_HEX_LEN, "%s", fl[2]);
            u->isAdmin = atoi(fl[3]);
            w = NULL;
        }
        else if (!u)
        {
            continue;
        }
        else if (strcmp(fl[0], "RATING") == 0 && n >= 3 && u->jumlahRating < MAX_VIDEO)
        {
            u->rating[u->jumlahRating].idVideo = atoi(fl[1]);
            u->rating[u->jumlahRating].nilai = (float)atof(fl[2]);
            u->jumlahRating++;
        }
        else if (strcmp(fl[0], "WL") == 0 && n >= 2 && u->jumlahWL < MAX_WL)
        {
            w = &u->wl[u->jumlahWL++];
            snprintf(w->nama, NAMA_WL_LEN, "%s", fl[1]);
            w->jumlah = 0;
        }
        else if (strcmp(fl[0], "WV") == 0 && n >= 2 && w && w->jumlah < MAX_WL_VIDEO)
        {
            int idx = cariIndexVideo(atoi(fl[1]));
            if (idx >= 0)
                w->isi[w->jumlah++] = katalog[idx];
        }
        else if (strcmp(fl[0], "HIST") == 0 && n >= 5 && u->jumlahRiwayat < MAX_RIWAYAT)
        {
            Riwayat *r = &u->riwayat[u->jumlahRiwayat++];
            r->idVideo = atoi(fl[1]);
            snprintf(r->judul, JUDUL_LEN, "%s", fl[2]);
            snprintf(r->waktu, WAKTU_LEN, "%s", fl[3]);
            r->menit = atoi(fl[4]);
        }
    }
    fclose(f);
    return 1;
}

/* Mengisi 10 film/series contoh saat program pertama kali dijalankan */
static void isiVideoContoh(void)
{
    static const struct
    {
        const char *judul, *kat;
        int dur;
        float rat;
    } data[] = {
        {"Squid Game", "Thriller", 60, 8.0f},
        {"Stranger Things", "Sci-Fi", 50, 8.7f},
        {"The Dark Knight", "Aksi", 152, 9.0f},
        {"Inception", "Sci-Fi", 148, 8.8f},
        {"Parasite", "Drama", 132, 8.5f},
        {"Interstellar", "Sci-Fi", 169, 8.7f},
        {"Your Name", "Anime", 106, 8.4f},
        {"Spirited Away", "Anime", 125, 8.6f},
        {"Money Heist", "Aksi", 70, 8.2f},
        {"Laskar Pelangi", "Drama", 124, 7.8f}};
    int i, n = (int)(sizeof data / sizeof data[0]);
    for (i = 0; i < n; i++)
    {
        Video *v = &katalog[jumlahVideo++];
        memset(v, 0, sizeof *v);
        v->id = nextVideoId++;
        snprintf(v->judul, JUDUL_LEN, "%s", data[i].judul);
        snprintf(v->kategori, KAT_LEN, "%s", data[i].kat);
        v->durasi = data[i].dur;
        v->ratingAwal = data[i].rat;
        v->rating = data[i].rat;
    }
}

/* Membuat akun admin bawaan */
static void buatAdminBawaan(void)
{
    User *u = &pengguna[jumlahUser++];
    memset(u, 0, sizeof *u);
    snprintf(u->username, USER_LEN, "admin");
    samarkan("admin123", u->passHex);
    u->isAdmin = 1;
}

/* Memuat data; jika file belum ada, isi data awal lalu simpan */
static void muatAtauIsiAwal(void)
{
    int i;
    if (!muatVideo())
        isiVideoContoh();
    if (!muatUser())
        buatAdminBawaan();
    for (i = 0; i < jumlahVideo; i++)
        hitungRating(&katalog[i]);
    for (i = 0; i < jumlahVideo; i++)
        sinkronWatchlist(&katalog[i]);
    simpanData();
}

/* =========================================================================
 *  BAGIAN 5 : TAMPILAN DAFTAR VIDEO
 * ========================================================================= */

static void cetakHeaderTabel(const char *kolomNo)
{
    printf(PUTIH " %-4s %-30s %-12s %8s  %-7s\n" RESET, kolomNo, "Judul", "Kategori", "Durasi", "Rating");
    printf(ABU " ---- ------------------------------ ------------ --------  -------\n" RESET);
}

static void cetakBaris(int no, const Video *v)
{
    printf(" " MERAH "%-4d" RESET " %-30.30s %-12.12s %4d mnt  " KUNING "%4.1f/10" RESET "\n",
           no, v->judul, v->kategori, v->durasi, v->rating);
}

/* FITUR WAJIB: menampilkan semua video yang tersedia */
static void tampilSemuaVideo(void)
{
    int i;
    tampilBanner("Semua Video");
    if (jumlahVideo == 0)
    {
        printf("  Katalog masih kosong.\n");
    }
    else
    {
        cetakHeaderTabel("ID");
        for (i = 0; i < jumlahVideo; i++)
            cetakBaris(katalog[i].id, &katalog[i]);
        printf("\n  Total: %d video\n", jumlahVideo);
    }
    tekanEnter();
}

/* BONUS: mencari video berdasarkan judul atau kategori (sebagian kata,
 * tidak peka huruf besar/kecil, spasi dan tanda baca diabaikan) */
static void cariVideo(void)
{
    char kata[JUDUL_LEN], kataKecil[JUDUL_LEN], target[JUDUL_LEN];
    int mode, i, ketemu = 0;

    tampilBanner("Cari Video");
    printf("  1. Cari berdasarkan judul\n  2. Cari berdasarkan kategori\n  0. Kembali\n\n");
    mode = bacaAngka("  Pilihan: ", 0, 2);
    if (mode == 0)
        return;

    bacaTeksWajib("  Kata kunci: ", kata, sizeof kata);
    keKecilTanpaSpasi(kata, kataKecil, sizeof kataKecil);

    printf("\n");
    cetakHeaderTabel("ID");
    for (i = 0; i < jumlahVideo; i++)
    {
        keKecilTanpaSpasi(mode == 1 ? katalog[i].judul : katalog[i].kategori, target, sizeof target);
        if (strstr(target, kataKecil))
        {
            cetakBaris(katalog[i].id, &katalog[i]);
            ketemu++;
        }
    }
    if (ketemu == 0)
        printf("  Tidak ada video yang cocok dengan \"%s\".\n", kata);
    else
        printf("\n  Ditemukan %d video.\n", ketemu);
    tekanEnter();
}

/* =========================================================================
 *  BAGIAN 6 : MENU ADMIN (kelola katalog video)
 * ========================================================================= */

/* FITUR WAJIB: menambahkan video baru ke katalog (khusus admin) */
static void adminTambahVideo(void)
{
    Video v;
    tampilBanner("Admin: Tambah Video");
    if (jumlahVideo >= MAX_VIDEO)
    {
        printf(MERAH "  Katalog penuh (maksimal %d video).\n" RESET, MAX_VIDEO);
        tekanEnter();
        return;
    }
    memset(&v, 0, sizeof v);
    v.id = nextVideoId;
    bacaTeksWajib("  Judul             : ", v.judul, JUDUL_LEN);
    bacaTeksWajib("  Kategori          : ", v.kategori, KAT_LEN);
    v.durasi = bacaAngka("  Durasi (menit)    : ", 1, 1000);
    v.ratingAwal = bacaDesimal("  Rating awal (1-10): ", 1.0f, 10.0f, 0, 0, 0.0f);
    v.rating = v.ratingAwal;

    katalog[jumlahVideo++] = v;
    nextVideoId++;
    simpanData();
    printf(HIJAU "\n  Video \"%s\" berhasil ditambahkan (ID %d).\n" RESET, v.judul, v.id);
    tekanEnter();
}

/* Admin mengubah data video; tekan Enter untuk mempertahankan nilai lama */
static void adminEditVideo(void)
{
    int id, idx;
    char buf[JUDUL_LEN];
    Video *v;

    tampilBanner("Admin: Edit Video");
    cetakHeaderTabel("ID");
    {
        int i;
        for (i = 0; i < jumlahVideo; i++)
            cetakBaris(katalog[i].id, &katalog[i]);
    }
    printf("\n");
    id = bacaAngka("  ID video yang diedit (0 = batal): ", 0, nextVideoId);
    if (id == 0)
        return;
    idx = cariIndexVideo(id);
    if (idx < 0)
    {
        printf(MERAH "  Video dengan ID %d tidak ditemukan.\n" RESET, id);
        tekanEnter();
        return;
    }
    v = &katalog[idx];
    printf(ABU "\n  (Tekan Enter untuk mempertahankan nilai lama)\n" RESET);

    printf("  Judul [%s]\n", v->judul);
    bacaTeks("  Judul baru: ", buf, sizeof buf);
    bersihkanTeks(buf);
    if (buf[0])
        snprintf(v->judul, JUDUL_LEN, "%s", buf);

    printf("  Kategori [%s]\n", v->kategori);
    bacaTeks("  Kategori baru: ", buf, KAT_LEN);
    bersihkanTeks(buf);
    if (buf[0])
        snprintf(v->kategori, KAT_LEN, "%.*s", KAT_LEN - 1, buf);

    printf("  Durasi [%d menit]\n", v->durasi);
    v->durasi = bacaAngkaOpsional("  Durasi baru: ", 1, 1000, v->durasi);

    printf("  Rating awal [%.1f]\n", v->ratingAwal);
    v->ratingAwal = bacaDesimal("  Rating awal baru: ", 1.0f, 10.0f, 0, 1, v->ratingAwal);

    hitungRating(v);
    sinkronWatchlist(v);
    simpanData();
    printf(HIJAU "\n  Video berhasil diperbarui (juga di semua watchlist).\n" RESET);
    tekanEnter();
}

/* Admin menghapus video dari katalog; video ikut hilang dari semua watchlist */
static void adminHapusVideo(void)
{
    int id, idx, i;
    char judul[JUDUL_LEN];

    tampilBanner("Admin: Hapus Video");
    cetakHeaderTabel("ID");
    for (i = 0; i < jumlahVideo; i++)
        cetakBaris(katalog[i].id, &katalog[i]);
    printf("\n");
    id = bacaAngka("  ID video yang dihapus (0 = batal): ", 0, nextVideoId);
    if (id == 0)
        return;
    idx = cariIndexVideo(id);
    if (idx < 0)
    {
        printf(MERAH "  Video dengan ID %d tidak ditemukan.\n" RESET, id);
        tekanEnter();
        return;
    }
    snprintf(judul, JUDUL_LEN, "%s", katalog[idx].judul);
    if (!konfirmasi("  Yakin menghapus video ini dari katalog dan semua watchlist?"))
        return;

    hapusVideoDariSemuaUser(id);
    for (i = idx; i < jumlahVideo - 1; i++)
        katalog[i] = katalog[i + 1];
    jumlahVideo--;
    simpanData();
    printf(HIJAU "\n  Video \"%s\" dihapus.\n" RESET, judul);
    tekanEnter();
}

static void menuAdmin(void)
{
    int p;
    do
    {
        tampilBanner("Menu Admin");
        printf("  1. Tambah Video\n  2. Edit Video\n  3. Hapus Video\n  4. Lihat Semua Video\n  0. Kembali\n\n");
        p = bacaAngka("  Pilihan: ", 0, 4);
        switch (p)
        {
        case 1:
            adminTambahVideo();
            break;
        case 2:
            adminEditVideo();
            break;
        case 3:
            adminHapusVideo();
            break;
        case 4:
            tampilSemuaVideo();
            break;
        }
    } while (p != 0);
}

/* =========================================================================
 *  BAGIAN 7 : WATCHLIST
 * ========================================================================= */

/* Menampilkan daftar watchlist milik user dan meminta user memilih.
 * Mengembalikan index watchlist, atau -1 jika batal / belum ada. */
static int pilihWatchlist(User *u, const char *prompt)
{
    int i, p;
    if (u->jumlahWL == 0)
    {
        printf("  Kamu belum punya watchlist. Buat dulu lewat menu \"Buat Watchlist Baru\".\n");
        tekanEnter();
        return -1;
    }
    for (i = 0; i < u->jumlahWL; i++)
        printf("  " MERAH "%2d." RESET " %-30s " ABU "(%d video)" RESET "\n",
               i + 1, u->wl[i].nama, u->wl[i].jumlah);
    printf("\n");
    p = bacaAngka(prompt, 0, u->jumlahWL);
    return p - 1; /* 0 (batal) menjadi -1 */
}

/* Menampilkan isi satu watchlist */
static void cetakIsiWatchlist(const Watchlist *w)
{
    int i;
    printf(PUTIH "  Watchlist: %s\n\n" RESET, w->nama);
    if (w->jumlah == 0)
    {
        printf("  (masih kosong)\n");
        return;
    }
    cetakHeaderTabel("No");
    for (i = 0; i < w->jumlah; i++)
        cetakBaris(i + 1, &w->isi[i]);
}

/* Menambahkan satu video dari katalog ke sebuah watchlist */
static void tambahVideoKeWatchlist(User *u, int wi)
{
    Watchlist *w = &u->wl[wi];
    int i, id, idx;

    if (jumlahVideo == 0)
    {
        printf("  Katalog masih kosong.\n");
        tekanEnter();
        return;
    }
    if (w->jumlah >= MAX_WL_VIDEO)
    {
        printf(MERAH "  Watchlist penuh (maksimal %d video).\n" RESET, MAX_WL_VIDEO);
        tekanEnter();
        return;
    }
    cetakHeaderTabel("ID");
    for (i = 0; i < jumlahVideo; i++)
        cetakBaris(katalog[i].id, &katalog[i]);
    printf("\n");
    id = bacaAngka("  ID video yang ditambahkan (0 = batal): ", 0, nextVideoId);
    if (id == 0)
        return;
    idx = cariIndexVideo(id);
    if (idx < 0)
    {
        printf(MERAH "  Video dengan ID %d tidak ditemukan.\n" RESET, id);
        tekanEnter();
        return;
    }
    for (i = 0; i < w->jumlah; i++)
        if (w->isi[i].id == id)
        {
            printf(KUNING "  Video itu sudah ada di watchlist ini.\n" RESET);
            tekanEnter();
            return;
        }
    w->isi[w->jumlah++] = katalog[idx];
    simpanData();
    printf(HIJAU "  \"%s\" ditambahkan ke \"%s\".\n" RESET, katalog[idx].judul, w->nama);
    tekanEnter();
}

/* FITUR WAJIB: membuat watchlist baru dan mengisinya dengan video */
static void buatWatchlist(User *u)
{
    Watchlist *w;
    int i;
    tampilBanner("Buat Watchlist Baru");
    if (u->jumlahWL >= MAX_WL)
    {
        printf(MERAH "  Jumlah watchlist sudah maksimal (%d).\n" RESET, MAX_WL);
        tekanEnter();
        return;
    }
    w = &u->wl[u->jumlahWL];
    memset(w, 0, sizeof *w);
    bacaTeksWajib("  Nama watchlist: ", w->nama, NAMA_WL_LEN);
    for (i = 0; i < u->jumlahWL; i++)
        if (strcmp(u->wl[i].nama, w->nama) == 0)
        {
            printf(MERAH "  Nama watchlist sudah dipakai.\n" RESET);
            tekanEnter();
            return;
        }
    u->jumlahWL++;
    simpanData();
    printf(HIJAU "  Watchlist \"%s\" dibuat.\n\n" RESET, w->nama);

    while (konfirmasi("  Tambahkan video ke watchlist ini sekarang?"))
    {
        tambahVideoKeWatchlist(u, u->jumlahWL - 1);
        tampilBanner("Buat Watchlist Baru");
    }
}

/* Menu: tambah video ke watchlist yang sudah ada */
static void menuTambahKeWatchlist(User *u)
{
    int wi;
    tampilBanner("Tambah Video ke Watchlist");
    wi = pilihWatchlist(u, "  Pilih watchlist (0 = batal): ");
    if (wi < 0)
        return;
    tampilBanner("Tambah Video ke Watchlist");
    printf(PUTIH "  Watchlist: %s\n\n" RESET, u->wl[wi].nama);
    tambahVideoKeWatchlist(u, wi);
}

/* FITUR WAJIB: mengelola watchlist (ganti nama, tambah/hapus video, hapus) */
static void kelolaWatchlist(User *u)
{
    int wi, p, i;
    for (;;)
    {
        tampilBanner("Kelola Watchlist");
        wi = pilihWatchlist(u, "  Pilih watchlist (0 = kembali): ");
        if (wi < 0)
            return;

        for (;;)
        {
            Watchlist *w = &u->wl[wi];
            tampilBanner("Kelola Watchlist");
            cetakIsiWatchlist(w);
            printf("\n  1. Ganti nama watchlist\n  2. Tambah video\n  3. Hapus video dari watchlist\n"
                   "  4. Hapus watchlist ini\n  0. Kembali\n\n");
            p = bacaAngka("  Pilihan: ", 0, 4);

            if (p == 0)
                break;
            if (p == 1)
            {
                char baru[NAMA_WL_LEN];
                int dobel = 0;
                bacaTeksWajib("  Nama baru: ", baru, sizeof baru);
                for (i = 0; i < u->jumlahWL; i++)
                    if (i != wi && strcmp(u->wl[i].nama, baru) == 0)
                        dobel = 1;
                if (dobel)
                {
                    printf(MERAH "  Nama watchlist sudah dipakai.\n" RESET);
                }
                else
                {
                    snprintf(w->nama, NAMA_WL_LEN, "%s", baru);
                    simpanData();
                    printf(HIJAU "  Nama watchlist diganti.\n" RESET);
                }
                tekanEnter();
            }
            else if (p == 2)
            {
                tampilBanner("Tambah Video");
                printf(PUTIH "  Watchlist: %s\n\n" RESET, w->nama);
                tambahVideoKeWatchlist(u, wi);
            }
            else if (p == 3)
            {
                int no;
                if (w->jumlah == 0)
                {
                    printf("  Watchlist masih kosong.\n");
                    tekanEnter();
                    continue;
                }
                no = bacaAngka("  Nomor video yang dihapus (0 = batal): ", 0, w->jumlah);
                if (no > 0)
                {
                    printf(HIJAU "  \"%s\" dihapus dari watchlist.\n" RESET, w->isi[no - 1].judul);
                    for (i = no - 1; i < w->jumlah - 1; i++)
                        w->isi[i] = w->isi[i + 1];
                    w->jumlah--;
                    simpanData();
                    tekanEnter();
                }
            }
            else if (p == 4)
            {
                if (konfirmasi("  Yakin menghapus watchlist ini?"))
                {
                    for (i = wi; i < u->jumlahWL - 1; i++)
                        u->wl[i] = u->wl[i + 1];
                    u->jumlahWL--;
                    simpanData();
                    printf(HIJAU "  Watchlist dihapus.\n" RESET);
                    tekanEnter();
                    break; /* kembali ke daftar watchlist */
                }
            }
        }
    }
}

/* =========================================================================
 *  BAGIAN 8 : RATING, RIWAYAT, DAN PEMUTARAN
 * ========================================================================= */

/* Mencatat satu tontonan ke riwayat user (paling lama dibuang jika penuh) */
static void catatRiwayat(User *u, const Video *v, int menit)
{
    Riwayat *r;
    int i;
    if (u->jumlahRiwayat >= MAX_RIWAYAT)
    {
        for (i = 0; i < MAX_RIWAYAT - 1; i++)
            u->riwayat[i] = u->riwayat[i + 1];
        u->jumlahRiwayat = MAX_RIWAYAT - 1;
    }
    r = &u->riwayat[u->jumlahRiwayat++];
    r->idVideo = v->id;
    snprintf(r->judul, JUDUL_LEN, "%s", v->judul);
    waktuSekarang(r->waktu, WAKTU_LEN);
    r->menit = menit;
}

/* BONUS: memberi/mengubah rating 1-10 untuk satu video.
 * Satu user hanya punya satu rating per video (menilai ulang = mengganti). */
static void aturRating(User *u, Video *v)
{
    int i, ada = -1;
    float nilai;
    for (i = 0; i < u->jumlahRating; i++)
        if (u->rating[i].idVideo == v->id)
            ada = i;

    if (ada >= 0)
        printf("  Rating kamu sebelumnya untuk \"%s\": %.1f/10\n", v->judul, u->rating[ada].nilai);
    nilai = bacaDesimal("  Beri rating (1-10, boleh desimal, 0 = batal): ", 1.0f, 10.0f, 1, 0, 0.0f);
    if (nilai == 0.0f)
        return;

    if (ada >= 0)
    {
        u->rating[ada].nilai = nilai;
    }
    else if (u->jumlahRating < MAX_VIDEO)
    {
        u->rating[u->jumlahRating].idVideo = v->id;
        u->rating[u->jumlahRating].nilai = nilai;
        u->jumlahRating++;
    }
    hitungRating(v);
    sinkronWatchlist(v);
    simpanData();
    printf(HIJAU "  Terima kasih! Rating \"%s\" sekarang %.1f/10.\n" RESET, v->judul, v->rating);
}

/* BONUS: menu beri rating, hanya untuk video yang sudah pernah ditonton */
static void menuBeriRating(User *u)
{
    int i, j, id, idx, ada, jumlah = 0;
    int unik[MAX_RIWAYAT];

    tampilBanner("Beri Rating Video");
    for (i = 0; i < u->jumlahRiwayat; i++)
    {
        ada = 0;
        for (j = 0; j < jumlah; j++)
            if (unik[j] == u->riwayat[i].idVideo)
                ada = 1;
        if (!ada && cariIndexVideo(u->riwayat[i].idVideo) >= 0)
            unik[jumlah++] = u->riwayat[i].idVideo;
    }
    if (jumlah == 0)
    {
        printf("  Belum ada video yang bisa dinilai. Tonton video dulu ya!\n");
        tekanEnter();
        return;
    }
    cetakHeaderTabel("ID");
    for (i = 0; i < jumlah; i++)
        cetakBaris(unik[i], &katalog[cariIndexVideo(unik[i])]);
    printf("\n");
    id = bacaAngka("  ID video yang dinilai (0 = batal): ", 0, nextVideoId);
    if (id == 0)
        return;
    ada = 0;
    for (i = 0; i < jumlah; i++)
        if (unik[i] == id)
            ada = 1;
    idx = cariIndexVideo(id);
    if (!ada || idx < 0)
    {
        printf(MERAH "  Kamu hanya bisa menilai video yang sudah ditonton.\n" RESET);
        tekanEnter();
        return;
    }
    aturRating(u, &katalog[idx]);
    tekanEnter();
}

/* BONUS: menampilkan riwayat tontonan (terbaru di atas) */
static void tampilRiwayat(User *u)
{
    int i, no = 1;
    tampilBanner("Riwayat Tontonan");
    if (u->jumlahRiwayat == 0)
    {
        printf("  Belum ada riwayat tontonan.\n");
    }
    else
    {
        printf(PUTIH " %-3s %-28s %-17s %s\n" RESET, "No", "Judul", "Waktu Ditonton", "Ditonton");
        printf(ABU " --- ---------------------------- ----------------- ---------\n" RESET);
        for (i = u->jumlahRiwayat - 1; i >= 0; i--, no++)
            printf(" %-3d %-28.28s %-17s %d menit\n", no, u->riwayat[i].judul,
                   u->riwayat[i].waktu, u->riwayat[i].menit);
    }
    tekanEnter();
}

/* FITUR WAJIB: menghentikan simulasi pemutaran video.
 * Dipanggil saat user menekan tombol S ketika video sedang diputar. */
static void hentikanPemutaran(void)
{
    if (sedangMemutar)
    {
        sedangMemutar = 0;
        idVideoDiputar = 0;
    }
}

/* Mencetak satu baris di dalam kotak info video */
static void barisKotak(const char *isi)
{
    printf("  " MERAH "|" RESET " %-44.44s " MERAH "|\n" RESET, isi);
}

/* FITUR WAJIB: memutar (simulasi) satu video dengan progress bar.
 * Tekan S kapan saja untuk menghentikan. Mengembalikan 1 jika sampai selesai. */
static int putarVideo(User *u, const Video *v)
{
    int tick, i, menit = 0, selesai = 1;
    char baris[160];

    sedangMemutar = 1;
    idVideoDiputar = v->id;

    tampilBanner("Sedang Memutar");
    printf(MERAH "  +----------------------------------------------+\n" RESET);
    barisKotak(v->judul);
    snprintf(baris, sizeof baris, "Kategori : %s", v->kategori);
    barisKotak(baris);
    snprintf(baris, sizeof baris, "Durasi   : %d menit", v->durasi);
    barisKotak(baris);
    snprintf(baris, sizeof baris, "Rating   : %.1f/10", v->rating);
    barisKotak(baris);
    printf(MERAH "  +----------------------------------------------+\n" RESET);
    printf(ABU "\n  Tekan S untuk menghentikan pemutaran.\n\n" RESET);

    for (tick = 0; tick <= TOTAL_TICK; tick++)
    {
        int isi = tick * LEBAR_BAR / TOTAL_TICK;
        menit = (int)((long)v->durasi * tick / TOTAL_TICK);

        printf("\r  " MERAH "[" RESET);
        for (i = 0; i < LEBAR_BAR; i++)
            printf(i < isi ? MERAH "#" RESET : ABU "-" RESET);
        printf(MERAH "]" RESET " %3d%%  %d/%d mnt ", tick, menit, v->durasi);
        fflush(stdout);

        if (tick == TOTAL_TICK)
            break;

        delayMs(TICK_MS);
        {
            int k = tombolDitekan();
            if (k == 's' || k == 'S')
            {
                hentikanPemutaran();
                selesai = 0;
                break;
            }
        }
    }

    if (selesai)
    {
        printf(HIJAU "\n\n  Selesai menonton \"%s\".\n" RESET, v->judul);
    }
    else
    {
        printf(KUNING "\n\n  Pemutaran dihentikan pada menit ke-%d.\n" RESET, menit);
    }
    sedangMemutar = 0;
    idVideoDiputar = 0;
    catatRiwayat(u, v, menit);
    simpanData();
    return selesai;
}

/* FITUR WAJIB: memilih video dari watchlist lalu memutarnya */
static void menuPutarVideo(User *u)
{
    int wi, no, idx;
    Watchlist *w;

    tampilBanner("Putar Video dari Watchlist");
    wi = pilihWatchlist(u, "  Pilih watchlist (0 = batal): ");
    if (wi < 0)
        return;
    w = &u->wl[wi];

    tampilBanner("Putar Video dari Watchlist");
    cetakIsiWatchlist(w);
    if (w->jumlah == 0)
    {
        printf("\n  Tambahkan video dulu lewat menu \"Tambah Video ke Watchlist\".\n");
        tekanEnter();
        return;
    }
    printf("\n");
    no = bacaAngka("  Nomor video yang diputar (0 = batal): ", 0, w->jumlah);
    if (no == 0)
        return;

    idx = cariIndexVideo(w->isi[no - 1].id);
    if (idx < 0)
    {
        printf(MERAH "  Video sudah tidak ada di katalog.\n" RESET);
        tekanEnter();
        return;
    }
    if (putarVideo(u, &katalog[idx]))
    {
        printf("\n");
        if (konfirmasi("  Mau beri rating untuk video ini?"))
            aturRating(u, &katalog[idx]);
    }
    tekanEnter();
}

/* =========================================================================
 *  BAGIAN 9 : LOGIN, REGISTRASI, DAN MENU UTAMA
 * ========================================================================= */

static int usernameValid(const char *s)
{
    int n = (int)strlen(s);
    if (n < 3 || n >= USER_LEN)
        return 0;
    for (; *s; s++)
        if (!isalnum((unsigned char)*s) && *s != '_')
            return 0;
    return 1;
}

static void daftarAkun(void)
{
    char nama[USER_LEN + 8], pass[64];
    User *u;

    tampilBanner("Daftar Akun Baru");
    if (jumlahUser >= MAX_USER)
    {
        printf(MERAH "  Jumlah akun sudah maksimal (%d).\n" RESET, MAX_USER);
        tekanEnter();
        return;
    }
    bacaTeks("  Username (3-31 karakter, huruf/angka/_): ", nama, sizeof nama);
    if (!usernameValid(nama))
    {
        printf(MERAH "  Username tidak valid.\n" RESET);
        tekanEnter();
        return;
    }
    if (cariUser(nama))
    {
        printf(MERAH "  Username sudah dipakai.\n" RESET);
        tekanEnter();
        return;
    }
    bacaTeks("  Password (4-30 karakter): ", pass, sizeof pass);
    if (strlen(pass) < 4 || strlen(pass) > 30)
    {
        printf(MERAH "  Password harus 4-30 karakter.\n" RESET);
        tekanEnter();
        return;
    }
    u = &pengguna[jumlahUser++];
    memset(u, 0, sizeof *u);
    snprintf(u->username, USER_LEN, "%.*s", USER_LEN - 1, nama);
    samarkan(pass, u->passHex);
    u->isAdmin = 0;
    simpanData();
    printf(HIJAU "\n  Akun \"%s\" berhasil dibuat. Silakan login.\n" RESET, nama);
    tekanEnter();
}

/* Mengembalikan pointer user jika login berhasil, NULL jika gagal / batal */
static User *login(void)
{
    char nama[USER_LEN + 8], pass[64], hex[PASS_HEX_LEN + 64];
    int percobaan;

    for (percobaan = 1; percobaan <= 3; percobaan++)
    {
        User *u;
        tampilBanner("Login");
        bacaTeks("  Username: ", nama, sizeof nama);
        bacaTeks("  Password: ", pass, sizeof pass);
        u = cariUser(nama);
        if (strlen(pass) <= 30)
            samarkan(pass, hex);
        else
            hex[0] = '\0';
        if (u && strcmp(u->passHex, hex) == 0)
            return u;
        printf(MERAH "\n  Username atau password salah (%d/3).\n" RESET, percobaan);
        tekanEnter();
    }
    return NULL;
}

static void menuUtama(User *u)
{
    int p;
    do
    {
        tampilBanner(NULL);
        printf(PUTIH "  Halo, %s" RESET "%s\n\n", u->username, u->isAdmin ? KUNING " [ADMIN]" RESET : "");
        printf("  1. Lihat Semua Video\n");
        printf("  2. Cari Video\n");
        printf("  3. Buat Watchlist Baru\n");
        printf("  4. Tambah Video ke Watchlist\n");
        printf("  5. Putar Video dari Watchlist\n");
        printf("  6. Kelola Watchlist (Edit / Hapus)\n");
        printf("  7. Riwayat Tontonan\n");
        printf("  8. Beri Rating Video\n");
        if (u->isAdmin)
            printf("  9. Menu Admin (Kelola Katalog)\n");
        printf("  0. Logout\n\n");
        p = bacaAngka("  Pilihan: ", 0, u->isAdmin ? 9 : 8);

        switch (p)
        {
        case 1:
            tampilSemuaVideo();
            break;
        case 2:
            cariVideo();
            break;
        case 3:
            buatWatchlist(u);
            break;
        case 4:
            menuTambahKeWatchlist(u);
            break;
        case 5:
            menuPutarVideo(u);
            break;
        case 6:
            kelolaWatchlist(u);
            break;
        case 7:
            tampilRiwayat(u);
            break;
        case 8:
            menuBeriRating(u);
            break;
        case 9:
            menuAdmin();
            break;
        }
    } while (p != 0);
}

int main(void)
{
    int p;
    setupTerminal();
    muatAtauIsiAwal();

    do
    {
        tampilBanner(NULL);
        printf("  1. Login\n  2. Daftar Akun Baru\n  0. Keluar\n\n");
        p = bacaAngka("  Pilihan: ", 0, 2);
        if (p == 1)
        {
            User *u = login();
            if (u)
                menuUtama(u);
        }
        else if (p == 2)
        {
            daftarAkun();
        }
    } while (p != 0);

    simpanData();
    bersihLayar();
    printf(MERAH "Terima kasih sudah memakai Netflix Simulasi!\n" RESET);
    return 0;
}
