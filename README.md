# CPU rejalashtirish simulyatori (OSS)

| | |
|---|---|
| **Fan** | Operatsion tizimlar — 4-topshiriq (erkin mavzu, C tili) |
| **F.I.Sh.** | Ilxamboyev Ikromjon |
| **Guruh** | 313-24 |
| **O'qituvchi** | Durdona Bekimmetova |
| **Mavzu** | Jarayonlarni rejalashtirish (CPU scheduling) algoritmlari simulyatori |

## Qisqa tavsif

Dastur operatsion tizim rejalashtiruvchisi (scheduler) qaysi jarayonga qachon protsessor berishini simulyatsiya qiladi. Beshta klassik algoritm amalga oshirilgan:

| Kod | Algoritm | Turi |
|---|---|---|
| `fcfs` | First Come First Served | preemptive emas |
| `sjf` | Shortest Job First | preemptive emas |
| `srtf` | Shortest Remaining Time First | preemptive |
| `prio` | Priority (kichik son = yuqori ustuvorlik) | preemptive emas |
| `rr` | Round Robin (vaqt kvanti bilan) | preemptive |

Har bir algoritm uchun dastur quyidagilarni chiqaradi:

- har bir jarayonning tugash, aylanish (turnaround), kutish (waiting) va javob (response) vaqtlari;
- matnli Gantt diagrammasi (CPU bekor turgan vaqt `idle` deb ko'rsatiladi);
- o'rtacha qiymatlar, CPU bandligi va o'tkazuvchanlik;
- barcha algoritmlarni solishtiruvchi jadval va o'rtacha kutish vaqti eng kam bo'lgani.

Formulalar: `aylanish = tugash - kelish`, `kutish = aylanish - bajarilish vaqti`, `javob = birinchi marta CPU olgan vaqt - kelish`.

## Qanday ishga tushiriladi

Kerak: `gcc` va `make` (Linux, macOS, Windows'da MinGW/WSL).

```bash
git clone https://github.com/ikromilhomboyev191-wq/os-a4-ilxamboyev.git
cd os-a4-ilxamboyev
make          # oss dasturini yig'adi
make run      # namunaviy fayl bilan ishga tushiradi
make test     # birlik testlari
make clean    # yig'ilgan fayllarni o'chiradi
```

`make` bo'lmasa, to'g'ridan-to'g'ri kompilyatsiya qiling:

```bash
gcc -std=c11 -Wall -Wextra -O2 -o oss src/main.c src/sched.c
```

## Buyruq satri parametrlari

```
./oss [-a ALG] [-q KVANT] [-s] [fayl]
  -a ALG    fcfs | sjf | srtf | prio | rr | all  (standart: all)
  -q KVANT  Round Robin vaqt kvanti, 1..1000     (standart: 4)
  -s        faqat taqqoslash jadvalini chiqarish
  -h        yordam
  fayl      jarayonlar fayli (berilmasa, namunaviy 4 ta jarayon)
```

Misollar:

```bash
./oss                                      # namunaviy ma'lumot, barcha algoritmlar
./oss -a rr -q 3 examples/processes.txt    # faqat Round Robin, kvant = 3
./oss -a fcfs examples/idle_gap.txt        # CPU bekor turadigan holat
./oss -s examples/processes.txt            # faqat solishtirish jadvali
```

## Kirish fayli formati

Har qatorda `PID KELISH VAQT USTUVORLIK`. `#` bilan boshlangan qatorlar izoh, ustuvorlik ixtiyoriy (standart 1).

```
# PID KELISH VAQT USTUVORLIK
1 0 8 2
2 1 4 3
3 2 9 1
4 3 5 4
```

Cheklovlar: 1..64 ta jarayon, kelish vaqti 0..100000, bajarilish vaqti 1..1000, PID lar takrorlanmasin. Noto'g'ri kirishda dastur qator raqami bilan xato xabarini chiqaradi.

## Namunaviy natija

`./oss -a rr -q 3 examples/processes.txt`:

```
=== Round Robin, kvant = 3 ===

  PID   Kelish   Vaqt   Ustuv  Tugadi   Aylanish    Kutish   Javob
  P1    0        8      2      23       23          15       0
  P2    1        4      3      16       15          11       2
  P3    2        9      1      26       24          15       4
  P4    3        5      4      21       18          13       6

  Gantt diagrammasi:
  | P1 | P2 | P3 | P4 | P1 | P2 | P3 | P4 | P1 | P3 |
  0    3    6    9    12   15   16   19   21   23   26

  O'rtacha kutish vaqti   : 13.50
  O'rtacha aylanish vaqti : 20.00
  O'rtacha javob vaqti    : 3.00
```

`./oss -s examples/processes.txt` (barcha algoritmlar, RR kvanti = 4):

| Algoritm | Kutish | Aylanish | Javob | CPU % |
|---|---|---|---|---|
| FCFS | 8.75 | 15.25 | 8.75 | 100.0 |
| SJF | 7.75 | 14.25 | 7.75 | 100.0 |
| SRTF | **6.50** | 13.00 | 4.25 | 100.0 |
| Priority (preemptive emas) | 10.00 | 16.50 | 10.00 | 100.0 |
| Round Robin | 11.75 | 18.25 | 4.50 | 100.0 |

**Xulosa:** SRTF o'rtacha kutish vaqtini eng kam beradi, Round Robin esa javob vaqti bo'yicha yaxshi (har bir jarayon tez CPU oladi), lekin kutish vaqti kattaroq. FCFS eng oddiy, ammo uzun jarayon orqasida qolgan qisqa jarayonlar ko'p kutadi (convoy effect).

## Loyiha tuzilmasi

```
os-a4-ilxamboyev/
├── Makefile
├── README.md
├── .gitignore
├── src/
│   ├── sched.h      # tuzilmalar va algoritmlar interfeysi
│   ├── sched.c      # rejalashtirish algoritmlari (simulyatsiya yadrosi)
│   └── main.c       # buyruq satri, fayl o'qish, chiqarish (jadval va Gantt)
├── tests/
│   └── test_sched.c # qo'lda hisoblangan natijalar bilan tekshiruv
└── examples/
    ├── processes.txt
    └── idle_gap.txt
```

## Qanday ishlaydi

Simulyatsiya vaqt birligi (tik) bo'yicha yuradi: har bir tikda rejalashtiruvchi tayyor jarayonlardan birini tanlaydi. FCFS, SJF va Priority CPU ni jarayon tugamaguncha ushlab turadi, SRTF har tikda qayta tanlaydi. Round Robin tayyorlar navbatini (aylana bufer) saqlaydi: kvanti tugagan jarayon navbat oxiriga, shu paytda kelgan yangi jarayonlardan keyin qaytadi. Barcha tanlovlarda teng bo'lsa, avval kelgan, keyin kiritish tartibi bo'yicha jarayon olinadi.

## Testlash

`make test` — klassik 4 jarayonli misol uchun 5 ta algoritmning o'rtacha vaqtlari qo'lda hisoblangan qiymatlar bilan taqqoslanadi, shuningdek bekor (idle) vaqt va noto'g'ri kirishlar tekshiriladi (43 ta tekshiruv).

## Operatsion tizimlar mavzulari bilan aloqasi

CPU rejalashtirish, preemption (CPU ni tortib olish), kontekst almashinuvi tartibi, ready queue, starvation va convoy effect tushunchalari, vaqt kvantining javob vaqtiga ta'siri.
