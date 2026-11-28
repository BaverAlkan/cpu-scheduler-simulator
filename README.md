# CPU Process Scheduler Simulator

English · [Türkçe](#türkçe)

A text-based CPU scheduling simulator written in C. It reads one process list, runs it through **FCFS**, **non-preemptive SJF** and **Round Robin**, prints a Gantt chart, a result table and a summary for each algorithm, and finally compares the three by average waiting time. No real processes are executed; time is advanced by a simulated clock.

## Features

- Three scheduling algorithms run on the same input: FCFS, SJF (non-preemptive), Round Robin
- Gantt chart per algorithm, including idle periods (`[BOS 18-20]`)
- Per-process table: arrival, burst, completion, turnaround and waiting time
- Average waiting and turnaround time (2 decimals) and context switch count
- Side-by-side comparison of the three algorithms with a deterministic tie-break
- Input validation; input from the keyboard or redirected from a file
- Pure C99, standard library limited to `stdio.h`; no `struct`, `malloc` or `free`

## Build and run

```
gcc -std=c99 -Wall -Wextra -pedantic -o scheduler scheduler.c
```

```
./scheduler                                         # interactive (macOS / Linux)
./scheduler < Ornekler/ornek1.txt                   # from a file (macOS / Linux / Windows cmd)
.\scheduler.exe                                     # interactive (Windows)
Get-Content Ornekler\ornek1.txt | .\scheduler.exe   # from a file (Windows PowerShell)
```

## Input format

The program reads, in this order: the number of processes, the time quantum, then one `arrival burst` pair per process. Values may be separated by spaces or newlines. Processes are numbered in input order (P1, P2, ...).

```
5        number of processes (1-10)
3        time quantum (Round Robin)
0 5      P1: arrival 0, burst 5
1 3      P2
2 8      P3
3 2      P4
20 4     P5
```

Limits (array sizes): up to 10 processes, burst 1-1000, arrival 0-100000, quantum 1-100000. Invalid values are asked again.

## Scheduling rules

| Algorithm | Rule |
|---|---|
| **FCFS** | Processes run in arrival order without interruption. Ties: lower process number first. |
| **SJF (non-preemptive)** | When the CPU becomes free, the arrived and unfinished process with the shortest burst runs to completion. Ties: earlier arrival, then lower process number. |
| **Round Robin** | Processes are visited cyclically (P1, P2, ..., Pn, P1, ...). A process that has arrived and is unfinished runs for at most one quantum; otherwise it is skipped. If a full round runs nothing, the clock jumps to the earliest arrival and a new round starts at P1. |

Common rules:

- **Idle:** if no process has arrived, the clock advances to the earliest arrival of an unfinished process and an idle block is added to the Gantt chart.
- **Context switches:** a process block counts as a switch if it belongs to a different process than the previous *process* block. The first process and idle blocks are not counted; consecutive blocks of the same process do not count.
- **Metrics:** turnaround = completion - arrival; waiting = turnaround - burst.
- **Comparison:** if averages tie, the first of FCFS, SJF, Round Robin wins.

Behavior notes:

- A process counts as arrived when its arrival time is less than or equal to the clock.
- Consecutive slices of the same process are kept as separate Gantt blocks (`[P3 13-16] [P3 16-18]`).
- In Round Robin, a lower-numbered process that arrives after its turn in the current round waits for the next round.

## Example

Input from `Ornekler/ornek1.txt` (shown above).

<details>
<summary>Show full output</summary>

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

</details>

More inputs: `Ornekler/ornek2.txt` (tie-break rules with equal arrival and burst), `Ornekler/ornek3.txt` (idle period at the start, tie in the comparison).

## Design notes

- **Shared state vs. process data.** The clock, the Gantt arrays and the counters are the simulator's shared state and live in a small set of globals (`saat`, `gSurec[]`, `gBas[]`, `gBit[]`, `gSayi`, `baglamSayaci`, `sonSurec`). `sistemSifirla()` resets them before every algorithm. Process data (`gelis[]`, `cpu[]`, `bitis[]`) stays local to `main` and is passed by address.
- **Parallel arrays.** Without `struct`, each process is the same index across several arrays. The three Gantt arrays are written only by `blokEkle()`, so they cannot drift apart.
- **Multiple results.** Functions that return more than one value (`ortalamalar`, `girdiOku`) use pointer parameters.
- **Read-only inputs.** Input arrays are `const`; algorithms write results only into the output array `bitis[]`. Round Robin decrements a private copy `kalan[]`, never the caller's `cpu[]`.
- **Static counter.** `sistemSifirla()` keeps a `static` run counter that survives between calls but is invisible outside the function.
- **Capacity.** `MAX_BLOK = MAX_SUREC * MAX_CPU + MAX_SUREC` is the worst-case number of Gantt blocks, so the Gantt arrays cannot overflow.

## Project structure

```
scheduler.c          the whole program (documented function by function)
Ornekler/ornek1.txt  5 processes with an idle gap and context switches
Ornekler/ornek2.txt  tie-break rules
Ornekler/ornek3.txt  idle period at the start
```

## Türkçe

Metin tabanlı bir CPU zamanlama simülatörü (C). Bir süreç listesini okur, aynı listeyi **FCFS**, **SJF (kesintisiz)** ve **Round Robin** algoritmalarıyla çalıştırır. Her algoritma için Gantt şeması, sonuç tablosu ve özet yazar; sonunda üç algoritmayı ortalama bekleme süresine göre karşılaştırır. Gerçek süreç çalışmaz; zaman, simüle edilmiş bir saatle ilerletilir.

### Özellikler

- Aynı girdiyle çalışan üç zamanlama algoritması: FCFS, SJF (kesintisiz), Round Robin
- Her algoritma için Gantt şeması; boşta dönemleri dahil (`[BOS 18-20]`)
- Süreç tablosu: geliş, CPU süresi, bitiş, dönüş ve bekleme süresi
- Ortalama bekleme ve dönüş süresi (2 ondalık) ve bağlam değişimi sayısı
- Üç algoritmanın yan yana karşılaştırması ve belirli bir eşitlik kuralı
- Girdi doğrulama; klavyeden ya da dosyadan yönlendirmeyle girdi
- Saf C99; standart kütüphaneden yalnızca `stdio.h`; `struct`, `malloc` ve `free` yok

### Derleme ve çalıştırma

```
gcc -std=c99 -Wall -Wextra -pedantic -o scheduler scheduler.c
```

```
./scheduler                                         # klavyeden (macOS / Linux)
./scheduler < Ornekler/ornek1.txt                   # dosyadan (macOS / Linux / Windows cmd)
.\scheduler.exe                                     # klavyeden (Windows)
Get-Content Ornekler\ornek1.txt | .\scheduler.exe   # dosyadan (Windows PowerShell)
```

### Girdi biçimi

Program sırasıyla şunları okur: süreç sayısı, zaman dilimi (quantum), ardından her süreç için bir `geliş CPU` çifti. Değerler boşluk ya da satır sonuyla ayrılabilir. Süreçler giriş sırasıyla numaralanır (P1, P2, ...).

```
5        süreç sayısı (1-10)
3        zaman dilimi (Round Robin quantum)
0 5      P1: geliş 0, CPU süresi 5
1 3      P2
2 8      P3
3 2      P4
20 4     P5
```

Sınırlar (dizi boyutları): en fazla 10 süreç, CPU süresi 1-1000, geliş zamanı 0-100000, quantum 1-100000. Geçersiz değer tekrar sorulur.

### Zamanlama kuralları

| Algoritma | Kural |
|---|---|
| **FCFS** | Süreçler geliş sırasıyla, kesintisiz çalışır. Eşitlikte küçük numaralı süreç önce gelir. |
| **SJF (kesintisiz)** | CPU boşaldığında, gelmiş ve bitmemiş süreçlerden CPU süresi en kısa olan sonuna kadar çalışır. Eşitlikte önce erken gelen, o da eşitse küçük numaralı süreç seçilir. |
| **Round Robin** | Süreçler P1, P2, ..., Pn, P1, ... sırasıyla dairesel dolaşılır. Gelmiş ve bitmemiş süreç en fazla bir quantum kadar çalışır, aksi hâlde atlanır. Bir turda hiçbir süreç çalışmazsa saat en erken gelişe atlar ve yeni tur P1'den başlar. |

Ortak kurallar:

- **Boşta:** Hiçbir süreç gelmemişse saat, bitmemiş süreçlerin en erken geliş zamanına ilerler ve Gantt şemasına bir boşta bloğu eklenir.
- **Bağlam değişimi:** Bir süreç bloğu, kendinden önceki son *süreç* bloğundan farklı bir sürece aitse sayaç 1 artar. İlk süreç ve boşta blokları sayılmaz; aynı sürecin art arda blokları da sayılmaz.
- **Süreler:** dönüş = bitiş − geliş; bekleme = dönüş − CPU süresi.
- **Karşılaştırma:** Ortalamalar eşitse FCFS, SJF, Round Robin sırasındaki ilk olan seçilir.

Davranış notları:

- Geliş zamanı saate eşit ya da saatten küçükse süreç gelmiş sayılır.
- Aynı sürecin art arda dilimleri ayrı Gantt blokları olarak kalır (`[P3 13-16] [P3 16-18]`).
- Round Robin'de, o turdaki sırası geçtikten sonra gelen küçük numaralı süreç bir sonraki turu bekler.

### Örnek

Girdi `Ornekler/ornek1.txt` dosyasından alınır (yukarıdaki girdi biçimi bölümündeki değerler). Tam çıktı İngilizce bölümdeki "Show full output" kısmında bulunur. Özet: ortalama bekleme FCFS 4.60, SJF 3.20, Round Robin 4.80; en düşük SJF. Gantt şemasında `[BOS 18-20]` boşta bloğu görünür.

Diğer girdiler: `Ornekler/ornek2.txt` (eşit geliş ve eşit CPU süresinde eşitlik kuralları), `Ornekler/ornek3.txt` (başlangıçta boşta ve karşılaştırmada eşitlik).

### Tasarım notları

- **Ortak durum ve süreç verisi.** Saat, Gantt dizileri ve sayaçlar simülatörün ortak durumudur ve az sayıda global değişkende tutulur (`saat`, `gSurec[]`, `gBas[]`, `gBit[]`, `gSayi`, `baglamSayaci`, `sonSurec`). `sistemSifirla()` bunları her algoritmadan önce sıfırlar. Süreç verileri (`gelis[]`, `cpu[]`, `bitis[]`) `main` içinde lokal kalır ve fonksiyonlara adresle geçer.
- **Paralel diziler.** `struct` olmadığı için her süreç, birkaç dizide aynı indekstir. Gantt'ın üç dizisine yalnızca `blokEkle()` yazar; böylece diziler birbirinden ayrışmaz.
- **Birden fazla sonuç.** Birden fazla değer döndüren fonksiyonlar (`ortalamalar`, `girdiOku`) pointer parametre kullanır.
- **Salt okunur girdiler.** Girdi dizileri `const`'tur; algoritmalar sonuçları yalnızca çıktı dizisi `bitis[]`'e yazar. Round Robin, çağıranın `cpu[]` dizisini değil kendi kopyası `kalan[]`'ı azaltır.
- **Static sayaç.** `sistemSifirla()`, çağrılar arasında değerini koruyan ama fonksiyon dışından görünmeyen `static` bir çalışma sayacı tutar.
- **Kapasite.** `MAX_BLOK = MAX_SUREC * MAX_CPU + MAX_SUREC` en kötü durumdaki Gantt blok sayısıdır; böylece Gantt dizileri taşmaz.

### Proje yapısı

```
scheduler.c          programın tamamı (fonksiyon fonksiyon yorumlu)
Ornekler/ornek1.txt  boşta aralığı ve bağlam değişimi olan 5 süreç
Ornekler/ornek2.txt  eşitlik kuralları
Ornekler/ornek3.txt  başlangıçta boşta
```

## Author

Baver Alkan — [@BaverAlkan](https://github.com/BaverAlkan)
