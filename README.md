# Responsi-II-kelompok-III
Tugas responsi dua mengenai simulasi netflix kak, untuk anggota kita ada

| Anggota | NIM |
|---------|-----|
| (Fitri Nur Hasanah) | (21114022610017) |
| (Irsyad Amannullah) | (21114022610021) | 
| (Meinaldo Bagas Santoso) | (21114022610027) | 
| (Nadira Galih Anggraeni) | (21114022610031) |
| (Pio Raguel Senaru) | (21114022610041) |

# Simulasi Netflix (Bahasa C)

Ini Program simulasi layanan streaming video sederhana yang dijalankan di terminal kak, mirip Netflix. Pengguna bisa login, melihat katalog film/series, membuat daftar tontonan (watchlist), memutar video (simulasi), melihat riwayat, mencari video, dan memberi rating. Seluruh kode ada dalam **satu file: `main.c`**.

Proyek ini dibuat untuk **Tugas Projek kelompok berbasis bahasa C** 

---

## Daftar Isi

1. [Tentang Proyek](#1-tentang-proyek)
2. [Fitur](#2-fitur)
3. [Cara Compile dan Menjalankan](#3-cara-compile-dan-menjalankan)
4. [Akun Bawaan dan Data Awal](#4-akun-bawaan-dan-data-awal)
5. [Panduan Penggunaan](#5-panduan-penggunaan)
6. [Struktur Data](#6-struktur-data)
7. [Penyimpanan Data (File .txt)](#7-penyimpanan-data-file-txt)
8. [Penjelasan Kode per Bagian](#8-penjelasan-kode-per-bagian)
9. [Keputusan Desain](#9-keputusan-desain)
10. [Batas dan Validasi Input](#10-batas-dan-validasi-input)
11. [Pengujian](#11-pengujian)

---

## 1. Tentang Proyek

### Latar belakang

Tugas ini meminta kelompok membuat program C yang mensimulasikan fitur dasar layanan streaming: menambah video, membuat watchlist, menampilkan video, memutar dan menghentikan video, serta mengelola watchlist. Fitur bonus yang disebutkan adalah riwayat tontonan, pencarian, dan pemberian rating.

### Gambaran singkat

- Tidak ada video sungguhan. "Memutar video" ditampilkan sebagai kotak informasi dan progress bar di terminal.
- Tidak memakai GUI, internet, atau database. Data hidup di memori (array), lalu disimpan ke file `.txt` agar tidak hilang saat program ditutup.
- Ada dua jenis akun: **user** (menonton dan mengatur watchlist) dan **admin** (mengelola katalog video).

### Sistem yang kami gunakan kak

| Item | Keterangan |
|------|------------|
| Bahasa | C  |
| Library | hanya library standar (`stdio`, `stdlib`, `string`, `ctype`, `time`) |
| Khusus Windows | `windows.h`, `conio.h` |
| Khusus Linux/Mac | `unistd.h`, `termios.h`, `sys/select.h` |
| Tampilan | warna ANSI di terminal |

---

## 2. Fitur

### Fitur wajib (sesuai soal)

| No | Fitur | Di mana |
|----|-------|---------|
| 1 | Menambah video baru ke program | Menu Admin > Tambah Video |
| 2 | Membuat watchlist baru dan menambahkan video ke dalamnya | Menu 3 dan Menu 4 |
| 3 | Menampilkan semua video beserta kategori dan rating | Menu 1 |
| 4 | Memilih video dari watchlist lalu memutarnya (simulasi), dengan info video yang sedang ditonton | Menu 5 |
| 5 | Menghentikan simulasi pemutaran | Tekan tombol `S` saat video diputar |
| 6 | Mengelola watchlist (edit dan hapus) | Menu 6 |

### Fitur bonus

| Fitur | Di mana |
|-------|---------|
| Riwayat video yang sudah ditonton (judul, waktu, durasi yang ditonton) | Menu 7 |
| Pencarian video berdasarkan judul atau kategori | Menu 2 |
| Memberi rating pada video yang sudah ditonton (boleh desimal) | Menu 8, dan tawaran otomatis setelah video selesai |

### Fitur kreatif tambahan

- Registrasi dan login dengan username dan password (password disamarkan di file).
- Peran **admin** dan **user** dengan hak akses berbeda.
- Data pengguna terpisah: watchlist, riwayat, dan rating masing-masing akun.
- Data tersimpan otomatis ke file `.txt`.
- Tampilan berwarna ala Netflix dengan kotak ASCII dan progress bar.
- Rating video adalah rata-rata dari rating semua pengguna.
- Watchlist otomatis ikut diperbarui saat admin mengedit atau menghapus video.
- Berjalan di Windows, Linux, dan Mac dari satu kode.

---

## 3. Cara Compile dan Menjalankan

Pastikan `gcc` sudah terpasang (di Windows, bisa lewat MinGW).

**Windows**

```
gcc main.c -o netflix.exe
.\netflix.exe
```

**Linux / Mac**

```
gcc main.c -o netflix
./netflix
```

Catatan:

- Jalankan perintah `gcc` di **folder yang sama dengan `main.c`**. Kalau muncul error `No such file or directory`, artinya terminal sedang berada di folder lain.
- File `videos.txt` dan `users.txt` dibuat otomatis di folder tempat program dijalankan.
- Hasil compile (`netflix.exe` atau `netflix`) bisa dibagikan sebagai aplikasi. Data tersimpan di folder yang sama dengan programnya.
- Sebaiknya jalankan di terminal modern (PowerShell, Windows Terminal, terminal VS Code, atau terminal Linux/Mac) agar warna tampil benar.

---

## 4. Akun Bawaan dan Data Awal

Saat program pertama kali dijalankan (belum ada file data), program otomatis membuat:

- **Akun admin**: username `admin`, password `admin123`
- **10 film/series contoh**:

| Judul | Kategori | Durasi (menit) | Rating awal |
|-------|----------|----------------|-------------|
| Squid Game | Thriller | 60 | 8.0 |
| Stranger Things | Sci-Fi | 50 | 8.7 |
| The Dark Knight | Aksi | 152 | 9.0 |
| Inception | Sci-Fi | 148 | 8.8 |
| Parasite | Drama | 132 | 8.5 |
| Interstellar | Sci-Fi | 169 | 8.7 |
| Your Name | Anime | 106 | 8.4 |
| Spirited Away | Anime | 125 | 8.6 |
| Money Heist | Aksi | 70 | 8.2 |
| Laskar Pelangi | Drama | 124 | 7.8 |

Untuk **mengembalikan data ke kondisi awal**, tutup program lalu hapus `videos.txt` dan `users.txt`. Semua akun, watchlist, dan riwayat akan hilang, dan data awal dibuat ulang saat program dijalankan lagi.

---

## 5. Panduan Penggunaan

### Alur program

```
Mulai
 |
 v
Menu Awal --- 1. Login --------> Menu Utama (user/admin)
          |-- 2. Daftar Akun
          |-- 0. Keluar
```

### Menu awal

| Pilihan | Fungsi |
|---------|--------|
| 1. Login | Masuk dengan username dan password (3 kali kesempatan) |
| 2. Daftar Akun Baru | Membuat akun user baru |
| 0. Keluar | Menyimpan data lalu menutup program |

Aturan akun baru: username 3-31 karakter (huruf, angka, atau `_`) dan password 4-30 karakter.

### Menu utama

```
1. Lihat Semua Video
2. Cari Video
3. Buat Watchlist Baru
4. Tambah Video ke Watchlist
5. Putar Video dari Watchlist
6. Kelola Watchlist (Edit / Hapus)
7. Riwayat Tontonan
8. Beri Rating Video
9. Menu Admin (Kelola Katalog)      <-- hanya tampil untuk admin
0. Logout
```

### Penjelasan tiap menu

**1. Lihat Semua Video**
Menampilkan tabel seluruh video: ID, judul, kategori, durasi, dan rating.

**2. Cari Video**
Pilih mode (judul atau kategori), lalu ketik kata kunci. Pencarian memakai kecocokan sebagian kata, tidak membedakan huruf besar/kecil, dan **mengabaikan spasi serta tanda baca**. Contoh: `squidgame` menemukan "Squid Game", dan `sci fi` menemukan kategori "Sci-Fi".

**3. Buat Watchlist Baru**
Masukkan nama watchlist (tidak boleh sama dengan watchlist milik akun yang sama). Setelah itu program menawarkan untuk langsung menambahkan video.

**4. Tambah Video ke Watchlist**
Pilih watchlist, lihat daftar video, lalu masukkan ID video. Video yang sama tidak bisa dimasukkan dua kali ke satu watchlist.

**5. Putar Video dari Watchlist**
Pilih watchlist, lalu pilih nomor video. Program menampilkan kotak informasi (judul, kategori, durasi, rating) dan progress bar yang berjalan sekitar 10 detik. Tekan **`S`** kapan saja untuk menghentikan. Menit yang sempat "ditonton" dicatat di riwayat. Jika video selesai sampai akhir, program menawarkan pemberian rating.

**6. Kelola Watchlist**
Pilih watchlist, lalu:

| Opsi | Fungsi |
|------|--------|
| 1 | Ganti nama watchlist |
| 2 | Tambah video |
| 3 | Hapus video dari watchlist |
| 4 | Hapus watchlist (dengan konfirmasi) |

**7. Riwayat Tontonan**
Daftar tontonan terbaru di atas: judul, waktu ditonton, dan menit yang ditonton.

**8. Beri Rating Video**
Hanya video yang sudah ditonton yang bisa dinilai. Rating 1.0 sampai 10.0, boleh desimal (titik atau koma, misalnya `9.5` atau `9,2`). Menilai ulang video yang sama akan **mengganti** rating lama, jadi setiap pengguna hanya punya satu rating per video.

**9. Menu Admin** (hanya untuk admin)

| Opsi | Fungsi |
|------|--------|
| 1 | Tambah video baru (judul, kategori, durasi, rating awal) |
| 2 | Edit video (tekan Enter untuk mempertahankan nilai lama) |
| 3 | Hapus video dari katalog (dengan konfirmasi) |
| 4 | Lihat semua video |

---

## 6. Struktur Data

Dua struct utama sesuai soal, ditambah struct pendukung.

### `Video` (data satu video di katalog)

| Field | Tipe | Keterangan |
|-------|------|------------|
| `id` | int | ID unik video |
| `judul` | char[80] | Judul |
| `kategori` | char[40] | Kategori (diketik bebas oleh admin) |
| `durasi` | int | Durasi dalam menit |
| `ratingAwal` | float | Rating awal dari admin (1.0 - 10.0) |
| `rating` | float | Rating yang ditampilkan |

`rating` dihitung otomatis: kalau sudah ada pengguna yang menilai, nilainya **rata-rata semua rating pengguna**; kalau belum, dipakai `ratingAwal`.

### `Watchlist` (daftar tontonan)

| Field | Tipe | Keterangan |
|-------|------|------------|
| `nama` | char[40] | Nama watchlist |
| `jumlah` | int | Jumlah video di dalamnya |
| `isi` | Video[100] | Koleksi video (salinan data video) |

### Struct pendukung

| Struct | Isi | Fungsi |
|--------|-----|--------|
| `Riwayat` | `idVideo`, `judul`, `waktu`, `menit` | Satu catatan tontonan |
| `RatingUser` | `idVideo`, `nilai` (float) | Rating satu pengguna untuk satu video |
| `User` | `username`, `passHex`, `isAdmin`, array `Watchlist`, `Riwayat`, `RatingUser` beserta jumlahnya | Satu akun beserta seluruh datanya |

### Variabel global

| Variabel | Fungsi |
|----------|--------|
| `katalog[]`, `jumlahVideo`, `nextVideoId` | Katalog video dan ID berikutnya |
| `pengguna[]`, `jumlahUser` | Semua akun |
| `sedangMemutar`, `idVideoDiputar` | Status pemutaran video |

---

## 7. Penyimpanan Data (File .txt)

Data disimpan ke dua file teks. Setiap perubahan (tambah video, buat watchlist, memberi rating, dan seterusnya) langsung disimpan. Pemisah antar kolom adalah tanda `|` (karena itu karakter `|` pada input otomatis diganti `/`).

### `videos.txt`

```
id|judul|kategori|durasi|ratingAwal
1|Squid Game|Thriller|60|8.0
```

### `users.txt`

Setiap akun ditulis sebagai satu blok baris:

| Awalan baris | Isi | Contoh |
|--------------|-----|--------|
| `USER` | username, password tersamar, 1 jika admin | `USER\|budi\|3C2724393D2F2D69\|0` |
| `RATING` | id video, nilai | `RATING\|1\|9.5` |
| `WL` | nama watchlist | `WL\|Maraton Akhir Pekan` |
| `WV` | id video di watchlist terakhir | `WV\|3` |
| `HIST` | id video, judul, waktu, menit ditonton | `HIST\|3\|The Dark Knight\|2026-12-11 06:30\|152` |

Yang disimpan di file untuk watchlist hanya **ID video**. Saat program dimuat, data lengkap video diambil dari katalog, sehingga watchlist selalu sinkron dengan katalog.

### Penyamaran password

Password tidak disimpan sebagai teks biasa. Fungsi `samarkan()` meng-XOR tiap karakter dengan kunci `NFLX` lalu mengubahnya ke teks heksadesimal. Saat login, password yang diketik disamarkan dengan cara yang sama lalu dibandingkan. Ini hanya penyamaran sederhana untuk keperluan tugas, **bukan keamanan sungguhan** (untuk aplikasi nyata dipakai hash seperti bcrypt).

---

## 8. Penjelasan Kode per Bagian

Kode dibagi menjadi 9 bagian yang bisa dicari lewat komentar `BAGIAN n` di `main.c`.

### Bagian 1: Utilitas terminal (lintas Windows / Linux / Mac)

Bagian ini memakai `#ifdef _WIN32` supaya satu kode bisa dipakai di semua sistem operasi.

| Fungsi | Penjelasan |
|--------|------------|
| `setupTerminal()` | Mengaktifkan warna ANSI di Windows. Di Linux/Mac tidak perlu |
| `delayMs(ms)` | Jeda dalam milidetik (`Sleep` di Windows, `usleep` di Linux/Mac) |
| `tombolDitekan()` | Membaca satu tombol **tanpa menunggu Enter** (`_kbhit`/`_getch` di Windows, `termios` dan `select` di Linux/Mac). Dipakai untuk tombol `S` saat memutar video |
| `bersihLayar()` | Membersihkan layar dengan kode ANSI |
| `bacaTeks()` | Membaca satu baris dengan aman (tanpa overflow) menggunakan `fgets`. Jika input habis, data disimpan lalu program keluar |
| `bersihkanTeks()` | Mengganti `\|` menjadi `/` agar tidak merusak format file |
| `bacaAngka()` | Membaca bilangan bulat dalam rentang tertentu, mengulang sampai valid |
| `bacaAngkaOpsional()` | Sama seperti di atas, tetapi Enter berarti "pakai nilai lama" |
| `bacaDesimal()` | Membaca bilangan desimal (titik atau koma diterima), dibulatkan ke 1 angka di belakang koma |
| `bacaTeksWajib()` | Membaca teks yang tidak boleh kosong |
| `konfirmasi()` | Pertanyaan ya/tidak (`y`/`n`) |
| `tekanEnter()` | Jeda sampai pengguna menekan Enter |
| `tampilBanner()` | Menampilkan banner NETFLIX dan judul halaman |
| `keKecilTanpaSpasi()` | Mengubah teks ke huruf kecil dan membuang spasi/tanda baca (untuk pencarian) |
| `waktuSekarang()` | Mengambil waktu sekarang format `YYYY-MM-DD HH:MM` |

### Bagian 2: Penyamaran password

| Fungsi | Penjelasan |
|--------|------------|
| `samarkan()` | XOR dengan kunci `NFLX` lalu diubah ke heksadesimal |

### Bagian 3: Pencarian dan perhitungan data

| Fungsi | Penjelasan |
|--------|------------|
| `cariIndexVideo(id)` | Mencari posisi video di katalog berdasarkan ID (-1 jika tidak ada) |
| `cariUser(username)` | Mencari akun berdasarkan username |
| `hitungRating(video)` | Menghitung rata-rata rating semua pengguna untuk satu video |
| `sinkronWatchlist(video)` | Menyalin data terbaru sebuah video ke semua watchlist yang memuatnya |
| `hapusVideoDariSemuaUser(id)` | Menghapus video dari semua watchlist dan rating pengguna |

### Bagian 4: Penyimpanan ke file

| Fungsi | Penjelasan |
|--------|------------|
| `pecah()` | Memecah satu baris berpemisah `\|` menjadi beberapa field |
| `simpanData()` | Menulis seluruh katalog dan data pengguna ke file |
| `muatVideo()` | Membaca `videos.txt` |
| `muatUser()` | Membaca `users.txt` (akun, rating, watchlist, riwayat) |
| `isiVideoContoh()` | Mengisi 10 film/series contoh |
| `buatAdminBawaan()` | Membuat akun `admin` |
| `muatAtauIsiAwal()` | Memuat data, atau mengisi data awal jika file belum ada |

### Bagian 5: Tampilan daftar video

| Fungsi | Penjelasan |
|--------|------------|
| `cetakHeaderTabel()` / `cetakBaris()` | Mencetak tabel video yang rapi |
| `tampilSemuaVideo()` | **Fitur wajib**: menampilkan semua video |
| `cariVideo()` | **Bonus**: mencari video berdasarkan judul atau kategori |

### Bagian 6: Menu admin

| Fungsi | Penjelasan |
|--------|------------|
| `adminTambahVideo()` | **Fitur wajib**: menambah video baru |
| `adminEditVideo()` | Mengubah data video lalu menyinkronkan ke watchlist |
| `adminHapusVideo()` | Menghapus video dari katalog dan semua watchlist |
| `menuAdmin()` | Menu pilihan khusus admin |

### Bagian 7: Watchlist

| Fungsi | Penjelasan |
|--------|------------|
| `pilihWatchlist()` | Menampilkan watchlist milik pengguna dan meminta pilihan |
| `cetakIsiWatchlist()` | Menampilkan isi satu watchlist |
| `tambahVideoKeWatchlist()` | Menambahkan video dari katalog ke watchlist (menolak duplikat dan watchlist penuh) |
| `buatWatchlist()` | **Fitur wajib**: membuat watchlist baru lalu mengisinya |
| `menuTambahKeWatchlist()` | Menambah video ke watchlist yang sudah ada |
| `kelolaWatchlist()` | **Fitur wajib**: ganti nama, tambah/hapus video, hapus watchlist |

### Bagian 8: Rating, riwayat, dan pemutaran

| Fungsi | Penjelasan |
|--------|------------|
| `catatRiwayat()` | Mencatat tontonan ke riwayat (catatan terlama dibuang jika sudah penuh) |
| `aturRating()` | **Bonus**: memberi atau mengganti rating, lalu menghitung ulang rata-rata dan menyinkronkan watchlist |
| `menuBeriRating()` | Menu rating, hanya untuk video yang pernah ditonton |
| `tampilRiwayat()` | **Bonus**: menampilkan riwayat tontonan |
| `hentikanPemutaran()` | **Fitur wajib**: menghentikan pemutaran dan mereset status |
| `barisKotak()` | Mencetak satu baris di kotak informasi video |
| `putarVideo()` | **Fitur wajib**: menjalankan simulasi pemutaran dengan progress bar |
| `menuPutarVideo()` | Memilih video dari watchlist lalu memutarnya |

**Cara kerja `putarVideo()`**

1. `sedangMemutar` diatur ke 1 dan kotak informasi video ditampilkan.
2. Loop berjalan 100 langkah. Tiap langkah menggambar progress bar (`\r` kembali ke awal baris), menghitung menit yang sudah "ditonton" (`durasi x langkah / 100`), menunggu 100 ms, lalu memeriksa apakah tombol `S` ditekan.
3. Jika `S` ditekan, `hentikanPemutaran()` dipanggil dan loop berhenti. Jika tidak, video selesai di langkah ke-100 (sekitar 10 detik, berapa pun durasi videonya).
4. Status direset, tontonan dicatat ke riwayat, dan data disimpan.

### Bagian 9: Login, registrasi, dan menu utama

| Fungsi | Penjelasan |
|--------|------------|
| `usernameValid()` | Memeriksa aturan username |
| `daftarAkun()` | Membuat akun user baru |
| `login()` | Memeriksa username dan password, maksimal 3 kali percobaan |
| `menuUtama()` | Menu utama untuk user atau admin (menu 9 hanya muncul untuk admin) |
| `main()` | Memuat data, menampilkan menu awal, menyimpan data saat keluar |

---

## 9. Keputusan Desain

Keputusan berikut disepakati kelompok sebelum kode ditulis.

| Topik | Keputusan | Alasan singkat |
|-------|-----------|----------------|
| Penyimpanan di memori | Array statis dengan batas tetap | Sederhana dan aman, tanpa `malloc` |
| Penyimpanan permanen | File `.txt` | Mudah dibaca dan dicek |
| Isi watchlist | Salinan data video | Sesuai spesifikasi struct "koleksi video" |
| Sinkronisasi | Salinan di watchlist diperbarui otomatis oleh `sinkronWatchlist()` | Agar rating dan data video selalu konsisten |
| Hapus video | Ikut terhapus dari semua watchlist | Menghindari video "hantu" |
| Hak akses | Hanya admin yang mengelola katalog | Meniru layanan streaming sungguhan |
| Data pengguna | Watchlist, riwayat, dan rating dipisah per akun | Tiap pengguna punya data sendiri |
| Rating | Skala 1-10, boleh desimal, rata-rata semua pengguna | Lebih realistis |
| Kategori | Bebas diketik admin | Fleksibel |
| Pemutaran | Progress bar dengan delay, bisa dihentikan | Terasa seperti memutar video |
| Pencarian | Sebagian kata, tidak peka huruf besar/kecil, abaikan spasi dan tanda baca | Ramah pengguna |
| Satu file `main.c` | Tidak dipecah per modul | Mudah digabung dan dikumpulkan |
| Lintas OS | `#ifdef _WIN32` | Anggota kelompok memakai sistem berbeda |

---

## 10. Batas dan Validasi Input

### Batas maksimal

| Item | Batas |
|------|-------|
| Video di katalog | 200 |
| Akun | 50 |
| Watchlist per akun | 20 |
| Video per watchlist | 100 |
| Riwayat per akun | 100 (yang terlama dibuang jika penuh) |
| Durasi video | 1-1000 menit |

### Validasi input

- Semua input angka diulang sampai valid, jadi program tidak crash walau diketik huruf atau angka di luar rentang.
- Input teks dibaca dengan `fgets` sehingga tidak ada buffer overflow, dan baris terlalu panjang dibuang sisanya.
- Judul, kategori, dan nama watchlist tidak boleh kosong.
- Nama watchlist tidak boleh kembar dalam satu akun, dan username tidak boleh kembar.
- Tindakan yang merusak data (hapus video, hapus watchlist) meminta konfirmasi.
- Pengguna hanya bisa menilai video yang sudah ditonton.
- Login dibatasi 3 kali percobaan.

---

## 11. Pengujian

Program dikompilasi dengan opsi `-Wall -Wextra -std=c99 -pedantic` tanpa warning, dan skenario berikut diuji:

- Daftar akun, login benar dan salah.
- Lihat semua video, cari berdasarkan judul dan kategori (termasuk tanpa spasi dan huruf besar/kecil berbeda).
- Buat watchlist, tambah video, tolak video duplikat.
- Putar video sampai selesai dan hentikan dengan tombol `S`.
- Riwayat tontonan dan pemberian rating desimal (`9.5`, `9,2`, serta penolakan `abc`, `11`, `0.5`).
- Ganti nama, hapus video, dan hapus watchlist.
- Admin: tambah, edit, hapus video, dan sinkronisasi ke watchlist.
- Data tetap ada setelah program ditutup dan dibuka lagi.

---
### output filenya kak seperti ini
[users.txt](https://github.com/user-attachments/files/36202368/users.txt)
[videos.txt](https://github.com/user-attachments/files/36202369/videos.txt)
