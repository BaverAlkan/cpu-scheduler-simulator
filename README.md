# CPU Süreç Zamanlayıcı Simülasyonu

C ile yazılmış, metin tabanlı bir CPU süreç zamanlayıcı simülasyonu. Aynı süreç listesini **FCFS**, **SJF (kesintisiz)** ve **Round Robin** algoritmalarıyla sırayla çalıştırır. Her algoritma için Gantt şeması, sonuç tablosu ve özet yazar; sonunda üç algoritmayı ortalama bekleme süresine göre karşılaştırır. Gerçek süreç çalışmaz: zaman bir sayaçla (`saat`) ilerletilir.

Algoritma ve Programlama dersi grup ödevi (tek kişilik grup)
**Baver Alkan** — 1260505077

## Ödev kriterlerine uyum

- Yalnızca `stdio.h` kullanıldı; `struct`, `malloc` ve `free` yok. Süreç bilgileri paralel dizilerde tutulur (aynı indeks = aynı süreç).
- Global değişkenler (hocanın onayıyla) yalnızca simülatörün ortak durumudur: `saat`, `gSurec[]`, `gBas[]`, `gBit[]`, `gSayi`, `baglamSayaci`, `sonSurec`. Her algoritmadan önce `sistemSifirla()` bunları sıfırlar.
- Süreç verileri (`gelis`, `cpu`, `bitis`) global değildir; `main` içinde lokal durur ve fonksiyonlara adresle geçer.
- Her fonksiyonun üstünde yazanın adı ve görevini anlatan bir yorum vardır.
- Girdi `scanf` ile okunur; dosyadan yönlendirmeyle de verilebilir.

## Derleme ve çalıştırma

```
gcc -std=c99 -Wall -Wextra -pedantic -o scheduler scheduler.c
```

Çalıştırma:

```
./scheduler                          # klavyeden (Mac / Linux)
./scheduler < ornekler/ornek1.txt    # dosyadan (Mac / Linux / Windows cmd)
.\scheduler.exe                      # klavyeden (Windows)
Get-Content ornekler\ornek1.txt | .\scheduler.exe    # dosyadan (Windows PowerShell)
```

## Girdi biçimi

Sırasıyla: süreç sayısı, zaman dilimi (quantum), ardından her süreç için `geliş_zamanı CPU_süresi`. Değerler boşluk veya satır sonuyla ayrılabilir. Süreç numarası giriş sırasıdır (P1, P2, ...).

```
5        <- süreç sayısı (1-10)
3        <- quantum (Round Robin zaman dilimi)
0 5      <- P1: geliş 0, CPU 5
1 3      <- P2
2 8      <- P3
3 2      <- P4
20 4     <- P5
```

Sınırlar (dizi boyutları): en fazla 10 süreç, CPU süresi 1-1000, geliş zamanı 0-100000, quantum 1-100000. Geçersiz değer tekrar sorulur.

## Algoritma kuralları

| Algoritma | Kural |
|---|---|
| **FCFS** | Süreçler geliş zamanına göre sıralanır (eşitse küçük numara önce) ve kesintisiz çalışır. |
| **SJF (kesintisiz)** | CPU boşaldığında gelmiş ve bitmemiş süreçlerden CPU süresi en kısa olan seçilir. Eşitlikte önce erken gelen, o da eşitse küçük numaralı. |
| **Round Robin** | Süreçler P1, P2, ..., Pn, P1, ... sırasıyla dolaşılır. Sırası gelen süreç gelmişse ve bitmemişse en fazla quantum kadar çalışır, değilse atlanır. Bir turda hiçbir süreç çalışmadıysa boşta kuralı uygulanır ve yeni tur P1'den başlar. |

Ortak kurallar:

- **Boşta:** Hiçbir süreç gelmemişse saat, bitmemiş süreçlerin en erken geliş zamanına ilerler ve Gantt'a `[BOS 18-20]` gibi bir blok eklenir.
- **Bağlam değişimi:** Gantt'a eklenen bir süreç bloğu, kendinden önceki son süreç bloğundan farklı bir sürece aitse sayaç 1 artar. İlk süreç ve boşta blokları sayılmaz; aynı süreç art arda çalışırsa sayaç artmaz.
- **Süreler:** dönüş = bitiş − geliş, bekleme = dönüş − CPU süresi.
- **Çıktı:** Gantt şeması (satır başına en fazla 6 blok), sonuç tablosu (süreç numarası sırasıyla), ortalama bekleme ve dönüş (virgülden sonra 2 basamak), bağlam değişimi sayısı.
- **Karşılaştırma:** Üç algoritmanın ortalama bekleme süreleri yan yana yazılır, en düşük olan belirtilir. Eşitlikte FCFS, SJF, Round Robin sırasıyla ilk olan seçilir.

## Örnek çalıştırma

`ornekler/ornek1.txt` ile (yukarıdaki girdi):

```
CPU SUREC ZAMANLAYICI SIMULASYONU
Surec sayisi: 5, zaman dilimi (quantum): 3

--- Sistem sifirlandi (calisma no: 1) ---
==== FCFS ====
Gantt semasi:
[P1 0-5] [P2 5-8] [P3 8-16] [P4 16-18] [BOS 18-20] [P5 20-24]

Sonuc tablosu:
Surec   Gelis   CPU  Bitis  Donus  Bekleme
P1          0     5      5      5        0
P2          1     3      8      7        4
P3          2     8     16     14        6
P4          3     2     18     15       13
P5         20     4     24      4        0

Ortalama bekleme suresi : 4.60
Ortalama donus suresi   : 9.00
Baglam degisimi sayisi  : 4

--- Sistem sifirlandi (calisma no: 2) ---
==== SJF (kesintisiz) ====
Gantt semasi:
[P1 0-5] [P4 5-7] [P2 7-10] [P3 10-18] [BOS 18-20] [P5 20-24]

Sonuc tablosu:
Surec   Gelis   CPU  Bitis  Donus  Bekleme
P1          0     5      5      5        0
P2          1     3     10      9        6
P3          2     8     18     16        8
P4          3     2      7      4        2
P5         20     4     24      4        0

Ortalama bekleme suresi : 3.20
Ortalama donus suresi   : 7.60
Baglam degisimi sayisi  : 4

--- Sistem sifirlandi (calisma no: 3) ---
==== Round Robin ====
Gantt semasi:
[P1 0-3] [P2 3-6] [P3 6-9] [P4 9-11] [P1 11-13] [P3 13-16]
[P3 16-18] [BOS 18-20] [P5 20-23] [P5 23-24]

Sonuc tablosu:
Surec   Gelis   CPU  Bitis  Donus  Bekleme
P1          0     5     13     13        8
P2          1     3      6      5        2
P3          2     8     18     16        8
P4          3     2     11      8        6
P5         20     4     24      4        0

Ortalama bekleme suresi : 4.80
Ortalama donus suresi   : 9.20
Baglam degisimi sayisi  : 6

==== KARSILASTIRMA (ortalama bekleme suresi) ====
FCFS: 4.60 | SJF: 3.20 | Round Robin: 4.80
En dusuk ortalama bekleme: SJF (3.20)
```

Diğer örnekler: `ornek2.txt` (eşit geliş ve eşit CPU süresinde numara kuralı), `ornek3.txt` (başlangıçta boşta ve karşılaştırmada eşitlik).

## Yorum kararları

Ödev metninde açık yazmayan noktalarda şu yorumlar kullanıldı:

- "Gelmiş" süreç: geliş zamanı ≤ saat.
- Art arda çalışan aynı sürecin blokları birleştirilmez (`[P3 13-16] [P3 16-18]`); bu durumda bağlam sayacı artmaz.
- Bağlam değişiminde boşta bloğu atlanır ve önceki süreç bloğuyla karşılaştırılır (P1, BOS, P2: sayaç 1 artar).
- Round Robin'de bir tur içinde sırası geçmiş küçük numaralı süreç sonradan gelirse bir sonraki turu bekler.
- Süreç numarası giriş sırasıdır.

## Dosyalar

```
scheduler.c          tüm program
ornekler/ornek1.txt  5 süreçli örnek (boşta ve bağlam değişimi içerir)
ornekler/ornek2.txt  eşitlik kuralları
ornekler/ornek3.txt  başlangıçta boşta
```

## English summary

A text-based CPU scheduling simulator in C (only `stdio.h`; no `struct`, `malloc`, or `free`). It reads one process list, runs it through FCFS, non-preemptive SJF and Round Robin, prints a Gantt chart, a result table and a summary for each, then compares the average waiting times. Build with `gcc -std=c99 -o scheduler scheduler.c`; input is read with `scanf` (or redirected from a file): process count, quantum, then arrival and burst time per process. Course project for Algoritma ve Programlama, by Baver Alkan.
