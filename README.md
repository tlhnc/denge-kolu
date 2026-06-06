\# 1-DOF PID Denge Kolu



Fırçasız motor ve MPU6050 sensörü kullanarak tek eksenli bir çubuğu

PID algoritması ile dengede tutan test platformu.



\## 🛠️ Kullanılan Donanımlar

\- \*\*Mikrodenetleyici:\*\* Arduino Uno

\- \*\*Sensör:\*\* MPU6050

\- \*\*Motor:\*\* A2212 1000KV Fırçasız Motor

\- \*\*Sürücü:\*\* 30A ESC

\- \*\*Pervane:\*\* 1045R

\- \*\*Güç:\*\* 3S 11.1V LiPo Batarya



\## ✨ Özellikler

\- Tam PID Kontrolü (PID\_v1.h)

\- Seri Port üzerinden canlı Kp/Ki/Kd ayarı

\- 45° aşımında otomatik motor durdurma

\- Otomatik ESC kalibrasyonu

\- Tamamlayıcı filtre



\## 🎛️ Seri Port Komutları

| Tuş | İşlev |

|-----|-------|

| u/j | Kp artır/azalt |

| i/k | Ki artır/azalt |

| o/l | Kd artır/azalt |

| +/- | Motor gücü artır/azalt |

| r   | İntegral sıfırla |



\## 🚀 Kurulum

1\. `PID\_v1.h` kütüphanesini Arduino IDE'den yükle

2\. `src/main.ino` dosyasını Arduino'ya yükle

3\. Seri port: \*\*115200 baud\*\*

