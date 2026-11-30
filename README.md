# Tugas Week 3 IoT — Smart Home Security & Lighting (ESP32 + Firebase + Blynk)

## Deskripsi Singkat

Proyek ini merupakan pengembangan lanjutan dari sistem **Smart Home IoT** berbasis **ESP32** menggunakan sensor **PIR (Passive Infrared)** untuk mendeteksi gerakan, sensor **LDR (Photoresistor)** untuk mendeteksi intensitas cahaya, dan aktuator **Buzzer** sebagai alarm otomatis.

Data hasil pembacaan sensor dikirim secara berkala (setiap 5 detik) ke **Firebase Realtime Database** (`/smart_home_iot`) untuk penyimpanan riwayat data, sekaligus ditampilkan secara real-time pada dashboard **Blynk**. Alarm buzzer akan menyala otomatis ketika kondisi ruangan **GELAP** (`nilai ADC LDR < 1500`) **dan** terdeteksi **GERAKAN** (`PIR = HIGH`), serta mendukung kontrol manual melalui Virtual Pin `V4` di Blynk.

> **Catatan Keamanan:** Seluruh kredensial (password WiFi, API Key/email/password Firebase, dan Auth Token Blynk) pada [`src/main.cpp`](src/main.cpp) menggunakan **placeholder**. Ganti placeholder tersebut dengan kredensial Anda sebelum melakukan kompilasi dan pengujian.

---

## Sensor, Aktuator, dan Konfigurasi Pin

### 1. Pin Hardware (ESP32 DevKit v1)

| Komponen | Pin Komponen | Pin ESP32 | Fungsi |
| :--- | :--- | :--- | :--- |
| **PIR Motion Sensor** (`pir1`) | `VCC` / `OUT` / `GND` | `3V3` / `GPIO 27` / `GND` | Mendeteksi gerakan (`HIGH` = TERDETEKSI, `LOW` = AMAN) |
| **LDR Photoresistor** (`ldr1`) | `VCC` / `AO` / `GND` | `3V3` / `GPIO 34` / `GND` | Membaca intensitas cahaya (ADC 12-bit: `0–4095`) |
| **Buzzer** (`bz1`) | `+ (2)` / `- (1)` | `GPIO 26` / `GND` | Alarm otomatis (1000 Hz) saat gelap & ada gerakan |

### 2. Virtual Pin Blynk

| Virtual Pin | Tipe Data | Keterangan |
| :--- | :--- | :--- |
| `V0` | Integer (`0–4095`) | Nilai ADC sensor LDR |
| `V1` | String | Status gerakan PIR (`TERDETEKSI` / `AMAN`) |
| `V2` | String | Status kondisi cahaya (`GELAP` / `TERANG`) |
| `V3` | Integer (`0` / `1`) | Indikator status alarm Buzzer (`0` = OFF, `1` = ON) |
| `V4` | Integer (`0` / `1`) | Switch kontrol manual Buzzer (`1` = ON Manual, `0` = Mode Otomatis) |

---

## Simulasi Wokwi

- **Link Wokwi:** `https://wokwi.com/projects/YOUR_WOKWI_PROJECT_ID` *(ganti dengan link proyek Wokwi Anda)*
- File simulasi lokal juga tersedia di repositori ini: [`diagram.json`](diagram.json) dan [`wokwi.toml`](wokwi.toml).

---

## Screenshot Dokumentasi

> Simpan file screenshot hasil pengujian Anda ke dalam folder `assets/` dengan nama file berikut agar otomatis tampil di README.

### 1. Rangkaian Wokwi
![Rangkaian Wokwi](assets/rangkaian-wokwi.png)

### 2. Firebase Realtime Database
![Firebase Realtime Database](assets/firebase-rtdb.png)

### 3. Dashboard Blynk
![Dashboard Blynk](assets/dashboard-blynk.png)

---

## Bukti Pengujian

Ubah kondisi sensor **LDR** (slider lux/cahaya) dan **PIR** (tombol *Simulate motion*) di Wokwi. Tunggu satu siklus pengiriman (5 detik) setelah setiap perubahan, lalu cocokkan field pada record terbaru `/smart_home_iot/<push_id>/sensor_value` di **Firebase Realtime Database** dengan nilai pada widget **Blynk** (`V0`–`V3`).

| Kondisi | Input di Wokwi | Hasil di Firebase (`sensor_value`) | Hasil di Blynk (`V0`–`V3`) | Status Alarm Buzzer |
| :--- | :--- | :--- | :--- | :--- |
| **1 (Aman & Terang)** | LDR Terang (`ADC >= 1500`, misal `3200`), PIR Tidak Ada Gerakan (`LOW`) | `ldr_adc`: `3200`<br>`kondisi_cahaya`: `"TERANG"`<br>`gerakan`: `"AMAN"`<br>`alarm_buzzer`: `"OFF"` | `V0`: `3200`<br>`V1`: `"AMAN"`<br>`V2`: `"TERANG"`<br>`V3`: `0` | **OFF** |
| **2 (Gelap & Ada Gerakan)** | LDR Gelap (`ADC < 1500`, misal `800`), PIR Gerakan Terdeteksi (`HIGH`) | `ldr_adc`: `800`<br>`kondisi_cahaya`: `"GELAP"`<br>`gerakan`: `"TERDETEKSI"`<br>`alarm_buzzer`: `"ON"` | `V0`: `800`<br>`V1`: `"TERDETEKSI"`<br>`V2`: `"GELAP"`<br>`V3`: `1` | **ON** |

*(Catatan: Sesuaikan angka aktual `ldr_adc` pada tabel di atas dengan nilai yang muncul saat Anda menjalankan simulasi.)*

---

## Cara Menjalankan Proyek (PlatformIO + Wokwi)

1. Buka folder proyek ini di **VS Code** dengan ekstensi **PlatformIO** dan **Wokwi Simulator**.
2. Buka [`src/main.cpp`](src/main.cpp) dan isi placeholder berikut:
   - `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, `BLYNK_AUTH_TOKEN`
   - `WIFI_PASSWORD` (kosongkan `""` jika memakai `Wokwi-GUEST`)
   - `FIREBASE_API_KEY`, `FIREBASE_DATABASE_URL`, `FIREBASE_USER_EMAIL`, `FIREBASE_USER_PASSWORD`
3. Build firmware dengan PlatformIO (`pio run`).
4. Jalankan simulasi Wokwi (`F1` → `Wokwi: Start Simulator`).
5. Uji dua kondisi sensor dan ambil screenshot rangkaian, Firebase Realtime Database, serta Dashboard Blynk.
6. Sebelum commit/push ke GitHub, **pastikan semua password dan token dikembalikan ke placeholder**.
