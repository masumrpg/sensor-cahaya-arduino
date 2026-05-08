# Sistem Monitoring Konsumsi Energi Listrik

Proyek ini adalah sistem monitoring penggunaan daya listrik secara real-time berbasis ESP8266 dan sensor PZEM-004T v3.0. Sistem ini dirancang untuk memantau parameter listrik seperti tegangan, arus, daya, dan total konsumsi energi (kWh), serta dapat mendeteksi kondisi mati lampu (power outage).

## 🚀 Fitur Utama

- **Monitoring Real-time**: Memantau Tegangan (V), Arus (A), Daya (W), Frekuensi (Hz), dan Faktor Daya (PF).
- **Akumulasi Energi**: Menghitung total konsumsi energi dalam kWh dengan fitur fallback (perhitungan manual) jika pembacaan sensor terhambat.
- **Deteksi Mati Lampu**: Memberikan status visual dan log ketika listrik padam atau kembali menyala.
- **Tampilan Lokal**: Menggunakan LCD I2C 16x2 untuk menampilkan data secara bergantian di lokasi perangkat.
- **Dashboard Web**: Antarmuka web responsif yang dapat diakses melalui jaringan WiFi (Mode Access Point) untuk pemantauan jarak jauh.
- **Estimasi Biaya**: Menghitung estimasi biaya listrik berdasarkan total kWh yang digunakan.

## 🛠️ Kebutuhan Perangkat Keras

1. **NodeMCU ESP8266** (atau Wemos D1 Mini)
2. **Sensor PZEM-004T v3.0**
3. **LCD I2C 16x2**
4. **Kabel Jumper**
5. **Sumber Daya AC** (Hati-hati: Bekerja dengan tegangan tinggi!)

## 📌 Pemetaan Pin (Pinout)

| Komponen | Pin ESP8266 | Deskripsi |
| :--- | :--- | :--- |
| **PZEM RX** | D2 (GPIO4) | Komunikasi Serial (SoftwareSerial) |
| **PZEM TX** | D1 (GPIO5) | Komunikasi Serial (SoftwareSerial) |
| **LCD SCL** | D3 (GPIO0) | I2C Clock |
| **LCD SDA** | D4 (GPIO2) | I2C Data |

## 📦 Pustaka (Libraries) yang Dibutuhkan

Pastikan pustaka berikut sudah terinstal di Arduino IDE Anda:
- `ESP8266WiFi`
- `ESP8266WebServer`
- `SoftwareSerial`
- `PZEM004Tv30` (oleh Mandulug)
- `LiquidCrystal_I2C`

## 🖥️ Cara Penggunaan

1. **Persiapan**: Hubungkan semua komponen sesuai dengan pemetaan pin di atas.
2. **Upload**: Unggah file `app/index.ino` ke NodeMCU ESP8266 Anda menggunakan Arduino IDE.
3. **Koneksi WiFi**:
   - Cari jaringan WiFi bernama **"EnergyMonitor"**.
   - Masukkan kata sandi: **"12345678"**.
4. **Akses Dashboard**:
   - Buka browser dan ketik alamat IP: `192.168.4.1`.
   - Dashboard monitoring akan muncul dan diperbarui setiap 500ms.
5. **Reset Data**: Gunakan tombol "Reset Energi" di dashboard jika ingin mengulang perhitungan dari nol.

## 📂 Struktur Proyek

```text
sensor-cahaya/
├── app/
│   ├── index.ino    # File utama (Kode sumber Arduino)
│   └── app.ino      # Backup / Versi alternatif kode
├── index.html       # Template dashboard web (Versi lanjutan/desain)
└── README.md        # Dokumentasi proyek
```

## ⚠️ Peringatan Keselamatan
Proyek ini melibatkan tegangan listrik AC (220V). Pastikan semua sambungan terisolasi dengan baik dan jangan menyentuh bagian sensor atau kabel AC saat perangkat terhubung ke sumber daya.

---
*Proyek ini merupakan bagian dari Implementasi Sistem Monitoring Konsumsi Energi Listrik pada Penerangan Otomatis.*
