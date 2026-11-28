/*
 * Algoritma ve Programlama - Grup Ödevi
 * CPU Süreç Zamanlayıcı Simülasyonu (FCFS, SJF, Round Robin)
 *
 * Yazar     : Baver Alkan (tek kişilik grup)
 * Kütüphane : yalnızca stdio.h (struct, malloc/free kullanılmaz)
 *
 * Program süreçleri bir kez okur, aynı veriyi sırayla FCFS, SJF ve Round Robin
 * ile çalıştırır. Her algoritma için Gantt şeması, sonuç tablosu ve özet yazar;
 * sonunda üç algoritmanın ortalama bekleme süresini karşılaştırır.
 * Gerçek süreç çalışmaz: zaman, 'saat' adlı bir sayaçla ilerletilir.
 */

#include <stdio.h>

/* ---------- Sistem sınırları ve sabitler ---------- */
#define MAX_SUREC   10      /* en fazla süreç sayısı (dizi boyutu) */
#define MAX_CPU     1000    /* bir sürecin en fazla CPU süresi */
#define MAX_ZAMAN   100000  /* geliş zamanı ve quantum için üst sınır (int taşmasını önler) */
#define MAX_BLOK    (MAX_SUREC * MAX_CPU + MAX_SUREC)
                            /* en kötü durum: her süreç bloğu en az 1 birim sürer (toplam
                               en fazla MAX_SUREC*MAX_CPU blok) + en fazla MAX_SUREC boşta bloğu */
#define SATIR_BLOK  6       /* Gantt'ta bir satırdaki en fazla blok sayısı */
#define BOSTA       0       /* Gantt'ta boşta bloğunun "süreç numarası" (süreçler 1'den başlar) */

/* ---------- Global değişkenler: simülatörün ortak durumu ----------
 * Birçok fonksiyon aynı saati ve aynı Gantt kaydını kullandığı için global.
 * Her algoritmadan önce sistemSifirla() ile sıfırlanmazsa bir algoritmanın
 * artığı ötekini bozar (globalin tehlikesi). Süreç verileri (gelis, cpu, ...)
 * ise global DEĞİL: main'de lokal durur, fonksiyonlara adresle geçer.
 */
int saat;                   /* simülasyon saati */
int gSurec[MAX_BLOK];       /* Gantt: bloktaki süreç numarası (BOSTA = boşta) */
int gBas[MAX_BLOK];         /* Gantt: bloğun başlangıç zamanı */
int gBit[MAX_BLOK];         /* Gantt: bloğun bitiş zamanı */
int gSayi;                  /* Gantt'taki blok sayısı */
int baglamSayaci;           /* bağlam değişimi sayısı */
int sonSurec;               /* Gantt'a eklenen son SÜREÇ bloğunun numarası (boşta hariç); 0 = henüz yok */

/* ---------- Fonksiyon prototipleri ---------- */
/* sistem ve Gantt */
void sistemSifirla(void);
void blokEkle(int surec, int bas, int bit);
void calistir(int surec, int sure);
void bostaBekle(int hedef);
void ganttYaz(void);
/* yardımcılar */
void yerDegistir(int *a, int *b);
void sirala(const int gelis[], int n, int sira[]);
int  enKisaSec(const int gelis[], const int cpu[], const int kalan[], int n, int simdi);
int  enErkenGelis(const int gelis[], const int kalan[], int n);
/* algoritmalar */
void fcfs(const int gelis[], const int cpu[], int n, int bitis[]);
void sjf(const int gelis[], const int cpu[], int n, int bitis[]);
void roundRobin(const int gelis[], const int cpu[], int n, int quantum, int bitis[]);
/* sonuç ve rapor */
void sonucHesapla(const int gelis[], const int cpu[], const int bitis[], int n,
                  int donus[], int bekleme[]);
void ortalamalar(const int bekleme[], const int donus[], int n,
                 double *ortBekleme, double *ortDonus);
void sonucTablosuYaz(const int gelis[], const int cpu[], const int bitis[],
                     const int donus[], const int bekleme[], int n);
void algoritmaRaporu(const char ad[], const int gelis[], const int cpu[],
                     const int bitis[], int n, double *ortBekleme);
void karsilastir(const double ortBek[]);
/* girdi */
int  intOku(const char mesaj[], int min, int max);
int  girdiOku(int gelis[], int cpu[], int *n, int *quantum);

/* ====================================================================
 *  SİSTEM VE GANTT FONKSİYONLARI
 * ==================================================================== */

/*
 * Yazan : Baver Alkan
 * Görev : Her algoritmadan önce sistemi sıfırlar: saati, Gantt sayaçlarını ve
 *         bağlam değişimi sayacını 0'a çeker. İçindeki static calismaNo
 *         sıfırlanmaz; kapsamı yalnızca bu fonksiyon, ömrü ise program boyunca
 *         sürer (kaçıncı çalışma olduğunu hatırlar).
 */
void sistemSifirla(void)
{
    static int calismaNo = 0;

    calismaNo++;
    saat = 0;
    gSayi = 0;
    baglamSayaci = 0;
    sonSurec = 0;
    printf("\n--- Sistem sifirlandi (calisma no: %d) ---\n", calismaNo);
}

/*
 * Yazan : Baver Alkan
 * Görev : Gantt kaydına bir blok ekler. Üç paralel diziye (gSurec, gBas, gBit)
 *         yalnızca bu fonksiyon yazar; böylece diziler hep tutarlı kalır.
 *         Süreç bloğu, son süreç bloğundan farklı bir sürece aitse bağlam
 *         değişimi sayacını artırır (ilk süreç ve boşta blokları sayılmaz).
 */
void blokEkle(int surec, int bas, int bit)
{
    if (gSayi >= MAX_BLOK) {            /* dizi taşmasına karşı emniyet */
        printf("HATA: Gantt kapasitesi doldu!\n");
        return;
    }

    gSurec[gSayi] = surec;
    gBas[gSayi]   = bas;
    gBit[gSayi]   = bit;
    gSayi++;

    if (surec != BOSTA) {
        if (sonSurec != 0 && sonSurec != surec)
            baglamSayaci++;
        sonSurec = surec;
    }
}

/*
 * Yazan : Baver Alkan
 * Görev : Verilen süreci şu anki saatte 'sure' birim çalıştırır: Gantt'a
 *         [surec saat - saat+sure] bloğunu ekler ve saati ilerletir.
 */
void calistir(int surec, int sure)
{
    blokEkle(surec, saat, saat + sure);
    saat += sure;
}

/*
 * Yazan : Baver Alkan
 * Görev : CPU boşta kalınca saati 'hedef' zamanına ilerletir ve Gantt'a
 *         [BOS saat-hedef] bloğunu ekler.
 */
void bostaBekle(int hedef)
{
    blokEkle(BOSTA, saat, hedef);
    saat = hedef;
}

/*
 * Yazan : Baver Alkan
 * Görev : Gantt şemasını yazar: süreç blokları [P1 0-5], boşta blokları
 *         [BOS 18-20] biçiminde, her satırda en fazla SATIR_BLOK blok.
 */
void ganttYaz(void)
{
    int i;

    for (i = 0; i < gSayi; i++) {
        if (gSurec[i] == BOSTA)
            printf("[BOS %d-%d]", gBas[i], gBit[i]);
        else
            printf("[P%d %d-%d]", gSurec[i], gBas[i], gBit[i]);

        if ((i + 1) % SATIR_BLOK == 0 || i == gSayi - 1)
            printf("\n");
        else
            printf(" ");
    }
}

/* ====================================================================
 *  YARDIMCI FONKSİYONLAR
 * ==================================================================== */

/*
 * Yazan : Baver Alkan
 * Görev : Adresleri verilen iki tamsayının değerini birbiriyle değiştirir
 *         (adresle aktarım: fonksiyon çağıranın değişkenlerini değiştirir).
 */
void yerDegistir(int *a, int *b)
{
    int gecici = *a;

    *a = *b;
    *b = gecici;
}

/*
 * Yazan : Baver Alkan
 * Görev : FCFS için süreç indekslerini geliş zamanına göre sıralayıp sira[]
 *         dizisine yazar. Geliş eşitse küçük numara önce kalır (baloncuk sıralama
 *         yalnızca ">" ile yer değiştirdiği için eşitlerin sırası bozulmaz).
 *         gelis[] değişmez; yalnızca indeks dizisi sıralanır, böylece paralel
 *         diziler (gelis, cpu, bitis) tutarlı kalır.
 */
void sirala(const int gelis[], int n, int sira[])
{
    int i, j;

    for (i = 0; i < n; i++)
        sira[i] = i;

    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (gelis[sira[j]] > gelis[sira[j + 1]])
                yerDegistir(&sira[j], &sira[j + 1]);
}

/*
 * Yazan : Baver Alkan
 * Görev : SJF için, simdi anında gelmiş (gelis <= simdi) ve bitmemiş (kalan > 0)
 *         süreçler arasından CPU süresi en kısa olanın indeksini döndürür.
 *         Eşitlikte geliş zamanı erken olan, o da eşitse numarası küçük olan
 *         seçilir. Uygun süreç yoksa -1 döndürür.
 */
int enKisaSec(const int gelis[], const int cpu[], const int kalan[], int n, int simdi)
{
    int i, secilen = -1;

    for (i = 0; i < n; i++) {
        if (kalan[i] > 0 && gelis[i] <= simdi) {
            if (secilen == -1 || cpu[i] < cpu[secilen] ||
                (cpu[i] == cpu[secilen] && gelis[i] < gelis[secilen]))
                secilen = i;
        }
    }
    return secilen;
}

/*
 * Yazan : Baver Alkan
 * Görev : Bitmemiş (kalan > 0) süreçlerin en erken geliş zamanını döndürür.
 *         CPU boşta kalınca saatin nereye ilerleyeceğini bulmak için kullanılır.
 *         Bitmemiş süreç yoksa -1 döndürür.
 */
int enErkenGelis(const int gelis[], const int kalan[], int n)
{
    int i, enErken = -1;

    for (i = 0; i < n; i++)
        if (kalan[i] > 0 && (enErken == -1 || gelis[i] < enErken))
            enErken = gelis[i];
    return enErken;
}

/* ====================================================================
 *  ZAMANLAMA ALGORİTMALARI
 * ==================================================================== */

/*
 * Yazan : Baver Alkan
 * Görev : FCFS (ilk gelen ilk çalışır). Süreçleri geliş zamanına göre sıralar
 *         (eşitse küçük numara önce) ve kesintisiz çalıştırır. Sıradaki süreç
 *         henüz gelmediyse önce boşta bloğu ekler. Bitiş zamanlarını çağıranın
 *         bitis[] dizisine yazar (dizi adresle geldiği için çağıranın verisi değişir).
 */
void fcfs(const int gelis[], const int cpu[], int n, int bitis[])
{
    int sira[MAX_SUREC];        /* süreç indeksleri, geliş sırasına göre */
    int k, i;

    sirala(gelis, n, sira);
    for (k = 0; k < n; k++) {
        i = sira[k];
        if (gelis[i] > saat)
            bostaBekle(gelis[i]);
        calistir(i + 1, cpu[i]);        /* Gantt'ta süreç numarası i+1 */
        bitis[i] = saat;
    }
}

/*
 * Yazan : Baver Alkan
 * Görev : SJF (en kısa iş önce, kesintisiz). CPU her boşaldığında gelmiş ve
 *         bitmemiş süreçlerden CPU süresi en kısa olanı seçip sonuna kadar
 *         çalıştırır. Hiçbiri gelmemişse saati en erken gelişe ilerletip boşta
 *         bloğu ekler. kalan[] yalnızca "bitti mi" bilgisini tutar (0 = bitti).
 */
void sjf(const int gelis[], const int cpu[], int n, int bitis[])
{
    int kalan[MAX_SUREC];       /* kalan CPU süresi; 0 ise süreç bitti */
    int kalanSurec = n;         /* bitmemiş süreç sayısı */
    int i, secilen;

    for (i = 0; i < n; i++)
        kalan[i] = cpu[i];

    while (kalanSurec > 0) {
        secilen = enKisaSec(gelis, cpu, kalan, n, saat);
        if (secilen == -1) {
            bostaBekle(enErkenGelis(gelis, kalan, n));
        } else {
            calistir(secilen + 1, cpu[secilen]);
            kalan[secilen] = 0;
            bitis[secilen] = saat;
            kalanSurec--;
        }
    }
}

/*
 * Yazan : Baver Alkan
 * Görev : Round Robin (tur tabanlı). Süreçler P1, P2, ..., Pn, P1, ... sırasıyla
 *         dolaşılır. Sırası gelen süreç gelmişse ve bitmemişse en fazla quantum
 *         kadar çalışır, değilse atlanır. Bir turda hiçbir süreç çalışmadıysa
 *         saat en erken gelişe ilerletilir (boşta bloğu) ve yeni tur P1'den başlar.
 *         Azaltılan değer cpu[] değil kendi kopyamız kalan[]'dır; cpu[] bozulursa
 *         bekleme süresi yanlış hesaplanırdı.
 */
void roundRobin(const int gelis[], const int cpu[], int n, int quantum, int bitis[])
{
    int kalan[MAX_SUREC];       /* kalan CPU süresi (cpu[]'nun kopyası) */
    int kalanSurec = n;         /* bitmemiş süreç sayısı */
    int i, sure, calisti;

    for (i = 0; i < n; i++)
        kalan[i] = cpu[i];

    while (kalanSurec > 0) {
        calisti = 0;                    /* bu turda çalışan süreç oldu mu? */
        for (i = 0; i < n; i++) {
            if (kalan[i] > 0 && gelis[i] <= saat) {
                sure = (kalan[i] < quantum) ? kalan[i] : quantum;
                calistir(i + 1, sure);
                kalan[i] -= sure;
                calisti = 1;
                if (kalan[i] == 0) {
                    bitis[i] = saat;
                    kalanSurec--;
                }
            }
        }
        if (calisti == 0 && kalanSurec > 0)
            bostaBekle(enErkenGelis(gelis, kalan, n));
    }
}

/* ====================================================================
 *  SONUÇ HESABI VE RAPOR
 * ==================================================================== */

/*
 * Yazan : Baver Alkan
 * Görev : Her süreç için dönüş süresini (bitiş - geliş) ve bekleme süresini
 *         (dönüş - CPU süresi) hesaplayıp donus[] ve bekleme[] dizilerine yazar.
 *         Tüm diziler aynı indeksle aynı sürece aittir (paralel diziler).
 */
void sonucHesapla(const int gelis[], const int cpu[], const int bitis[], int n,
                  int donus[], int bekleme[])
{
    int i;

    for (i = 0; i < n; i++) {
        donus[i]   = bitis[i] - gelis[i];
        bekleme[i] = donus[i] - cpu[i];
    }
}

/*
 * Yazan : Baver Alkan
 * Görev : Ortalama bekleme ve ortalama dönüş süresini hesaplar. İki sonuç
 *         döndüreceği için return yetmez; sonuçlar pointer parametreler
 *         (ortBekleme, ortDonus) üzerinden çağıranın değişkenlerine yazılır.
 */
void ortalamalar(const int bekleme[], const int donus[], int n,
                 double *ortBekleme, double *ortDonus)
{
    int i, toplamBekleme = 0, toplamDonus = 0;

    for (i = 0; i < n; i++) {
        toplamBekleme += bekleme[i];
        toplamDonus   += donus[i];
    }
    *ortBekleme = (double) toplamBekleme / n;
    *ortDonus   = (double) toplamDonus / n;
}

/*
 * Yazan : Baver Alkan
 * Görev : Sonuç tablosunu yazar: her süreç için numara, geliş, CPU süresi,
 *         bitiş, dönüş ve bekleme; süreç numarası sırasıyla.
 */
void sonucTablosuYaz(const int gelis[], const int cpu[], const int bitis[],
                     const int donus[], const int bekleme[], int n)
{
    int i;

    printf("%-6s %6s %5s %6s %6s %8s\n",
           "Surec", "Gelis", "CPU", "Bitis", "Donus", "Bekleme");
    for (i = 0; i < n; i++)
        printf("P%-5d %6d %5d %6d %6d %8d\n",
               i + 1, gelis[i], cpu[i], bitis[i], donus[i], bekleme[i]);
}

/*
 * Yazan : Baver Alkan
 * Görev : Bir algoritmanın çalışması bittikten sonra raporunu yazar: Gantt
 *         şeması, sonuç tablosu ve özet (ortalamalar, bağlam değişimi). Ortalama
 *         bekleme süresini, karşılaştırmada kullanılmak üzere ortBekleme
 *         pointer'ı ile çağırana geri verir.
 */
void algoritmaRaporu(const char ad[], const int gelis[], const int cpu[],
                     const int bitis[], int n, double *ortBekleme)
{
    int donus[MAX_SUREC], bekleme[MAX_SUREC];
    double ortDonus;

    sonucHesapla(gelis, cpu, bitis, n, donus, bekleme);
    ortalamalar(bekleme, donus, n, ortBekleme, &ortDonus);

    printf("==== %s ====\n", ad);
    printf("Gantt semasi:\n");
    ganttYaz();

    printf("\nSonuc tablosu:\n");
    sonucTablosuYaz(gelis, cpu, bitis, donus, bekleme, n);

    printf("\nOrtalama bekleme suresi : %.2f\n", *ortBekleme);
    printf("Ortalama donus suresi   : %.2f\n", ortDonus);
    printf("Baglam degisimi sayisi  : %d\n", baglamSayaci);
}

/*
 * Yazan : Baver Alkan
 * Görev : Üç algoritmanın ortalama bekleme sürelerini (ortBek[0]=FCFS,
 *         ortBek[1]=SJF, ortBek[2]=Round Robin) yan yana yazar ve en düşük
 *         olanı belirtir. Eşitlikte FCFS, SJF, Round Robin sırasıyla ilk olan
 *         seçilir (yalnızca "<" ile karşılaştırıldığı için).
 */
void karsilastir(const double ortBek[])
{
    int en = 0;

    if (ortBek[1] < ortBek[en])
        en = 1;
    if (ortBek[2] < ortBek[en])
        en = 2;

    printf("\n==== KARSILASTIRMA (ortalama bekleme suresi) ====\n");
    printf("FCFS: %.2f | SJF: %.2f | Round Robin: %.2f\n",
           ortBek[0], ortBek[1], ortBek[2]);

    printf("En dusuk ortalama bekleme: ");
    if (en == 0)
        printf("FCFS");
    else if (en == 1)
        printf("SJF");
    else
        printf("Round Robin");
    printf(" (%.2f)\n", ortBek[en]);
}

/* ====================================================================
 *  GİRDİ
 * ==================================================================== */

/*
 * Yazan : Baver Alkan
 * Görev : Klavyeden (ya da yönlendirilmiş dosyadan) [min, max] aralığında bir
 *         tamsayı okur; geçersizse tekrar sorar. Girdi biterse -1 döndürür.
 */
int intOku(const char mesaj[], int min, int max)
{
    int deger, sonuc, c;

    while (1) {
        printf("%s (%d-%d): ", mesaj, min, max);
        sonuc = scanf("%d", &deger);
        if (sonuc == EOF)
            return -1;
        if (sonuc == 1 && deger >= min && deger <= max)
            return deger;
        printf("Gecersiz deger, tekrar deneyin.\n");
        while ((c = getchar()) != '\n' && c != EOF)
            ;                           /* hatalı satırın kalanını at */
    }
}

/*
 * Yazan : Baver Alkan
 * Görev : Süreç sayısını, quantum'u ve her sürecin geliş zamanı ile CPU
 *         süresini okur. gelis[] ve cpu[] dizileri adresle geldiği için çağıranın
 *         dizileri dolar; n ve quantum pointer parametreleriyle geri verilir.
 *         Başarılıysa 1, girdi erken biterse 0 döndürür.
 */
int girdiOku(int gelis[], int cpu[], int *n, int *quantum)
{
    int i;

    *n = intOku("Surec sayisi", 1, MAX_SUREC);
    if (*n < 0)
        return 0;
    *quantum = intOku("Zaman dilimi (quantum)", 1, MAX_ZAMAN);
    if (*quantum < 0)
        return 0;

    for (i = 0; i < *n; i++) {
        printf("--- P%d ---\n", i + 1);
        gelis[i] = intOku("  Gelis zamani", 0, MAX_ZAMAN);
        if (gelis[i] < 0)
            return 0;
        cpu[i] = intOku("  CPU suresi", 1, MAX_CPU);
        if (cpu[i] < 0)
            return 0;
    }
    return 1;
}

/* ====================================================================
 *  ANA PROGRAM
 * ==================================================================== */

/*
 * Yazan : Baver Alkan
 * Görev : Süreçleri bir kez okur; her algoritmadan önce sistemi sıfırlayıp aynı
 *         veriyi sırayla FCFS, SJF ve Round Robin ile çalıştırır, her birinin
 *         raporunu yazar; sonunda üç algoritmayı karşılaştırır.
 */
int main(void)
{
    int gelis[MAX_SUREC], cpu[MAX_SUREC], bitis[MAX_SUREC];
    double ortBek[3];           /* sırayla FCFS, SJF, Round Robin ortalama bekleme */
    int n, quantum;

    if (!girdiOku(gelis, cpu, &n, &quantum)) {
        printf("Girdi eksik, program sonlandi.\n");
        return 1;
    }

    printf("\nCPU SUREC ZAMANLAYICI SIMULASYONU\n");
    printf("Surec sayisi: %d, zaman dilimi (quantum): %d\n", n, quantum);

    sistemSifirla();
    fcfs(gelis, cpu, n, bitis);
    algoritmaRaporu("FCFS", gelis, cpu, bitis, n, &ortBek[0]);

    sistemSifirla();
    sjf(gelis, cpu, n, bitis);
    algoritmaRaporu("SJF (kesintisiz)", gelis, cpu, bitis, n, &ortBek[1]);

    sistemSifirla();
    roundRobin(gelis, cpu, n, quantum, bitis);
    algoritmaRaporu("Round Robin", gelis, cpu, bitis, n, &ortBek[2]);

    karsilastir(ortBek);
    return 0;
}
