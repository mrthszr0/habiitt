# Habit3DS v7.0 — Japon Kırtasiyesi Sürümü

Nintendo 3DS için **Hobonichi Techo / Japon kırtasiyesi** sıcaklığıyla tasarlanmış, zahmetsiz ve kapsamlı **Alışkanlık Takipçisi, Günlük İngilizce Kelime Defteri, Ajanda + Markdown Not Kasası ve Odak Zamanlayıcısı**.

---

## Öne Çıkan Özellikler

* **4 Ferah Defter Ayracı (Fiziksel İndeks Sekmeleri):** `Bugün` · `Kelime` · `Ajanda` · `Analiz` (Dokunmatik ekran + `ZL`/`ZR` hızlı geçiş).
* **Gerçek Japon Kırtasiyesi Estetiği:**
  * **Noktalı Defter Kâğıdı (Dot-Grid)** ve üst ekranda ince cilt/dikiş detayı (Ayarlar'dan açılıp kapatılabilir).
  * **8 Sıcak Pigment Tema:** *Sakura Mochi, Krem Defter, Matcha Çay, Lavanta, Bal Şeftali, Gece Kütüph., Retro Mono, Yüksek Kontrast* + **10 Mürekkep Vurgu Rengi** ve Ayarlar'da **Canlı Tema Önizlemesi**.
  * **Japon Hanko Kırtasiye Damgaları:** Her alışkanlık için ayrı seçilebilen **Çiçek, Yıldız, Kalp, Yaprak veya Tik** damgaları.
  * **Yaşayan Mini Saksı Bitkisi** ve saate göre kişisel karşılama (*"Günaydın, Nisa"*).
* **Sıfır Zahmetli Alışkanlık Takibi:**
  * **Tek Dokunuşluk Hazır Şablonlar** (*Su İç, Kitap Oku, İngilizce Çalış, Yürüyüş, Cilt Bakımı* veya *Özel Oluştur*).
  * Nicel alışkanlıklarda kart üzerinde doğrudan dokunmatik **`-` / `+`** butonları.
  * İkili, Nicel, Kaçınma türleri; Her gün / Seçili günler / Haftada X gün planları; *Sabah / Öğle / Akşam / Her Zaman* dilimleri; dürüst izin günü (Streak Freeze) ve EWMA tutarlılık skoru.
* **Ajanda & Notlar Ayrılmaz Bütün:**
  * `Ajanda` sekmesinin en üstünde her zaman görünür **`[Görevler | Notlar]`** geçişi ve seçili günün altında doğrudan **`Günün Notu`** kartı.
  * Aylık/Haftalık takvim, saat bloklu & tekrarlı görevler, Dünden Kalanlar (Smart Rollover) ve Obsidian uyumlu blok tabanlı `.md` not kasası.
* **Günlük İngilizce Kelime Defteri & Flashcard (Leitner SRS):**
  * 3 adımda hızlı ekleme (İngilizce → Türkçe anlam → opsiyonel örnek cümle), 5 kategori, favori yıldızlama, `Gün / Tekrar / Favori / Tümü` filtreleri ve Bugün ekranında **Günün Kelimesi** kartı.
  * Üst/alt ekran senkronlu etkileşimli **Flashcard Tekrar Modu** (*Tekrar Et / Zorlandım / Biliyorum*).
* **Ruh Hali, Odak Sayacı ve Veri Güvenliği:** 5 kademeli ruh hali yüzleri + Analiz'de **Alışkanlık × Ruh Hali** korelasyonu, pil korumalı Pomodoro/Kronometre, Türkçe Global Arama, 32 adımlı Geri Al (`B`), otomatik günlük yedekleme, uygulama içi yedek geri yükleme ve CSV + Markdown dışa aktarımı.

---

## GitHub Actions ile Otomatik Derleme (`.3dsx` ve `.cia`)

1. `Habit3DS-v7.0-Final.zip` dosyasını Codespace ana dizinine yükle ve terminale tek seferde şu komutu yapıştır:
   ```bash
   unzip -oq Habit3DS-v7.0-Final.zip -d _tmp_h3ds && \
   cp -a _tmp_h3ds/Habit3DS/. . && \
   rm -rf _tmp_h3ds Habit3DS-v7.0-Final.zip scripts/__pycache__ && \
   make test && make test-clean && \
   git add -A && \
   git commit -m "Habit3DS v7.0" && \
   git push
   ```
2. GitHub reposunda **Actions** sekmesinde **"Build Habit3DS v7.0 (.3dsx & .cia)"** tamamlanınca **Artifacts** bölümünden **`Habit3DS-v7.0-Final`** arşivini indir.

---

## Nintendo 3DS Kurulum Talimatları

* **Ana Menüye Kurulum (`.cia` — Önerilen):** `Habit3DS.cia` dosyasını SD karttaki `cias/` klasörüne at → 3DS'te **FBI** → **SD → cias → `Habit3DS.cia` → Install and delete CIA**.
* **Homebrew Launcher (`.3dsx`):** `Habit3DS.3dsx` dosyasını SD kartta `/3ds/Habit3DS/Habit3DS.3dsx` yoluna kopyala.

> Mevcut v5.0 / v6.0 verileri (`sdmc:/3ds/Habit3DS/`) otomatik ve kayıpsız olarak okunur.
