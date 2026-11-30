# ✨ AURA: Luxury Smart Fragrance & Ambient Ecosystem

> **Marmara Üniversitesi - Elektrik-Elektronik Mühendisliği**  
> *Geliştirici:* **Feyza Öztürk**

---

## 💎 Proje Vizyonu
**AURA**, Tesla'nın minimalist kabin kokpiti estetiğini lüks parfümeri sanatı ve giyilebilir teknolojiyle birleştiren yeni nesil bir **Beauty-Tech (Güzellik Teknolojisi)** ekosistemidir.

Sistem iki tamamlayıcı donanımdan oluşur:
1. **Aura Base Station (Masaüstü Akıllı Konsol):** Temassız el jestleriyle koku profillerini yöneten ve dinamik ambiyans aydınlatması sağlayan minimalist cam istasyon.
2. **Aura Smart Jewel (Giyilebilir Akıllı Takı):** Konsolla kablosuz (BLE) senkronize olan, nabız ve vücut ısısına göre mikro koku salımı yapan akıllı mücevher.

---

## 🌸 Lüks Koku ve Ambiyans Profilleri

| Profil | Koku Notaları | Ambiyans Rengi | PWM Difüzyon Gücü | Hedef Mod |
| :--- | :--- | :---: | :---: | :--- |
| **Solstice Gold** | Bergamot, Beyaz Çay, Mandalina | Şampanya Sarısı | %65 | Gündüz & Yüksek Enerji |
| **Velvet Amber** | Madagaskar Vanilyası, Amber, Sandal Ağacı | Sıcak Gül Kurusu | %80 | Akşam & Sofistike Lüks |
| **Midnight Silk** | Fransız Lavantası, Kaşmir, İris Çiçeği | Ametist Moru | %45 | Gece & Derin Rahatlama |

---

## ⚡ Donanım ve Devre Bağlantıları

| Modül / Bileşen | Mikrodenetleyici Pini | Arayüz Türü | Fonksiyon |
| :--- | :---: | :---: | :--- |
| **Piezo Mikro-Difüzör** | Pin 9 | PWM (Timer1) | Buhar yoğunluğunu milisaniyelik darbe ile ayarlama |
| **Ambiyans RGB (Kırmızı)** | Pin 6 | PWM Çıkış | Renk doygunluğu kontrolü |
| **Ambiyans RGB (Yeşil)** | Pin 5 | PWM Çıkış | Renk doygunluğu kontrolü |
| **Ambiyans RGB (Mavi)** | Pin 3 | PWM Çıkış | Renk doygunluğu kontrolü |
| **Jest Sensörü (APDS-9960)** | SDA / SCL | I2C Veri Yolu | Temassız el hareketi yönü okuma |

---

## 👩‍💻 Tasarımcı & Geliştirici
* **Feyza Öztürk**
* Marmara Üniversitesi - Elektrik-Elektronik Mühendisliği
