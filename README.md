# BR TIMER — V0.2.1 Beta

Source FFGL transparan untuk Countdown, Stopwatch, Real Clock, dan
Presentation/Matador Timer di Resolume Arena/Avenue Windows.

**Original effect by BELAJAR RESOLUME.**

## Fitur utama

- Countdown dan Stopwatch.
- Slider angka langsung di Resolume: Jam 0–99, Menit 0–60, dan Detik 0–60.
- Tombol Apply Time, Start, Pause, Resume, Stop, Reset, dan Restart.
- Keep Running When Hidden agar timer tetap mengikuti waktu komputer saat source tidak dirender.
- Format HH:MM:SS, MM:SS, SS, MM.SS, millisecond, dan Days/Hours/Minutes/Seconds.
- End behavior: Hold 00:00, Blink 00:00, End Text, Blink End Text, Hide, atau Overtime.
- Warna normal, warning, critical, dan end.
- Layout Timer Only, Text Above, Text Below, Above+Below, dan Presentation/Matador.
- Current Slide dan Total Slides bernilai nyata 1–100, dilengkapi Previous, Next, dan Reset Slide.
- Jam aktual dan progress bar terintegrasi durasi.
- Font Solid, Gradient 2 warna, dan Gradient 3 warna.
- Font DS-Digital Regular/Bold/Italic/Bold Italic tertanam di DLL; tidak perlu instalasi font.
- Warna Top Text dan Bottom Text dapat diatur terpisah.
- Ukuran End Text dapat diatur agar tulisan panjang tidak terpotong.
- Animasi dapat dimainkan ulang setiap angka detik berubah.
- Opsi mempertahankan gradient utama saat memasuki 30 dan 10 detik terakhir.
- Stroke serta glow untuk penggunaan tanpa box.
- Timer Box dengan opacity, rounded corner, dan stroke.
- Background transparan, solid, atau gradient 2 warna.
- Animasi None, Fade, Scale Pop, Slide X/Y, Pulse, dan Blink.
- Performance Mode Lite 10 FPS, Standard 30 FPS, dan High 60 FPS.

## Build melalui GitHub Actions

1. Buat repository GitHub kosong khusus BR TIMER.
2. Upload **seluruh isi folder ini**, bukan folder pembungkusnya.
3. Pastikan folder `.github/workflows` ikut ter-upload.
4. Buka tab **Actions** dan pilih **Build BR TIMER**.
5. Klik **Run workflow**.
6. Setelah selesai, unduh artifact `BR-TIMER-Windows-v0.2.1-beta`.

### Perubahan v0.2.0

- Fader waktu dan slide menggunakan rentang integer nyata, bukan 0–1.
- Progress bar default mati dan hanya dirender pada mode Presentation/Matador.
- Menambahkan End Text Size, warna Top/Bottom Text, DS-Digital embedded, Box Opacity,
  animasi per detik, serta opsi mempertahankan gradient pada warning/critical.
- Pengelompokan parameter disusun ulang agar lebih mudah digunakan saat live.

### Perbaikan v0.2.1

- Memperbaiki Configure error `Cannot find source file: src/BRTimer.rc`.
- Resource font sekarang dibuat otomatis oleh CMake saat Configure, sehingga
  tidak bergantung pada file `.rc` terpisah di repository.

Artifact berisi `BR TIMER.dll` dan README, tanpa memerlukan Visual Studio pada
komputer pengguna.

## Instalasi

1. Tutup Resolume.
2. Salin `BR TIMER.dll` ke:
   `Documents\Resolume Arena\Extra Effects`
3. Buka Resolume kembali.
4. Cari **BR TIMER** pada Sources, kemudian tarik ke clip.

## Cara menggunakan Countdown

1. Pilih `Timer Mode: Countdown`.
2. Atur slider Hours, Minutes, dan Seconds.
3. Tekan `Apply Time`.
4. Tekan `Start`.
5. Tentukan pilihan `At Zero` dan warna peringatan.

`Apply Time` mencegah timer berubah ketika slider waktu tidak sengaja tersentuh
saat live.

## Keep Running When Hidden

- **On:** waktu dihitung memakai jam monotonic komputer. Jika source tidak
  dirender beberapa saat, timer langsung mengejar waktu sebenarnya ketika
  tampil kembali.
- **Off:** jeda render yang panjang dibatasi, sehingga timer praktis berhenti
  saat source tidak diproses.

Resolume harus tetap terbuka. Menutup Resolume menghentikan instance timer.

## Stopwatch

1. Pilih `Timer Mode: Stopwatch`.
2. Tekan `Start` untuk mulai dari nol.
3. Gunakan Pause, Resume, Stop, Reset, atau Restart.
4. Pilih format millisecond jika diperlukan.

## Presentation / Matador

1. Pilih `Timer Mode: Presentation / Matador`.
2. Pilih `Layout Preset: Presentation / Matador`.
3. Aktifkan progress bar dan real clock bila dibutuhkan.
4. Atur Current Slide dan Total Slides.
5. Gunakan tombol Previous/Next Slide secara manual.

## Catatan Beta

- Target awal: Windows 10/11 x64 dan Resolume 7.23.2 atau lebih baru.
- Renderer teks menggunakan GDI+ dan font Windows yang tersedia.
- Preset font awal: Segoe UI, Arial, Bahnschrift, Consolas, dan Impact.
- Mode animasi meningkatkan frekuensi render. Gunakan None/Lite pada komputer terbatas.
- Uji pada resolusi composition dan GPU yang dipakai sebelum live show penting.

## Credit

**Effect by Belajar Resolume**
