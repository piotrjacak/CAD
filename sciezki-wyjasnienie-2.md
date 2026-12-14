# Funkcje z `PathGenerator.cpp` krok po kroku

Stan na 2026-12-14. Plik `src/paths/PathGenerator.cpp` ma 468 linii.

**Jak czytać odwołania:**
- „l. 37” to linia 37 w `PathGenerator.cpp`.
- Linie innych plików piszę z nazwą, np. `HeightMap.cpp:64`.
- „N1794” to numer linii w pliku ścieżki (`1.k16`, `2.f10`, `3.k08`).
- Po każdej zmianie kodu numery linii się przesuwają.

**Skąd liczby w przykładach:**
- z plików `CAD/paths/1.k16`, `2.f10`, `3.k08` z 2026-12-14 (te same są w `jacakp3.zip`);
- z przeliczenia modelu `ship-model-paths.json` w Pythonie, tą samą matematyką co w kodzie. Takie liczby oznaczam „(Python)”. Program liczy część rzeczy na `float`, więc ostatnie cyfry mogą się trochę różnić.

## Spis treści
- [0. Podstawy](#0-podstawy)
- [1. Kto kogo woła](#1-kto-kogo-woła)
- [2. `generatePaths` (l. 419–466)](#2-generatepaths-l-419466)
- [3. `roughingK16` (l. 15–45)](#3-roughingk16-l-1545)
- [4. `contourF10` (l. 127–203)](#4-contourf10-l-127203)
- [5. `baseF10` (l. 48–124)](#5-basef10-l-48124)
- [6. `outwardSign` (l. 206–218)](#6-outwardsign-l-206218)
- [7. `finishK08` (l. 320–415)](#7-finishk08-l-320415)
- [8. `nearestOrder` (l. 221–238)](#8-nearestorder-l-221238)
- [9. `cornersK08` (l. 241–317)](#9-cornersk08-l-241317)
- [10. Ściąga: wszystkie stałe](#10-ściąga-wszystkie-stałe)

---

## 0. Podstawy

Bez tych kilku rzeczy reszta jest niezrozumiała. Wszystkie siedzą w małych plikach obok `PathGenerator.cpp`.

### 0.1 Klocek i frezarka (`Machine.h:15–28`)
- Klocek ma 150 × 150 × 50 mm. Środek klocka to X = 0, Y = 0, więc klocek sięga od −75 do 75 w X i w Y.
- Z rośnie w górę, a wierzch klocka jest na Z = 50.
- Model stoi na podstawce, której wierzch jest na **Z = 15** (`baseZ`). Pod modelem zostaje 15 mm materiału.
- **`safeZ` = 70** to wysokość, na której frez na pewno nic nie zahaczy (20 mm nad klockiem).
- Każdy punkt w pliku ścieżki to położenie **czubka** freza, czyli jego najniższego punktu. Dla kulki to nie jest jej środek, tylko punkt o r niżej.
- Frezarka jedzie po prostej od punktu do punktu (rozkaz G01).

### 0.2 Model → frezarka: `toMachine` i `dirToMachine` (`Machine.h:23–27`)
Model ma jednostkę 1 cm i oś Y w górę. Frezarka ma milimetry i oś Z w górę. Przeliczenie punktu modelu (x, y, z):

```
X = 10·x + offX
Y = −10·z + offY
Z = 15 + 10·y + offZ
```

- **×10** zamienia cm na mm.
- **y modelu → Z frezarki**, bo oba wskazują w górę. Do tego +15, bo model stoi na podstawce.
- **z modelu → −Y frezarki.** Minus robi z tego obrót osi, a nie lustrzane odbicie.
- **`offX`, `offY`, `offZ`** liczy `centerModel` (`HeightMap.cpp:6–19`), wywołany w l. 442. Dla naszego modelu (Python): offX = −13,253, offY = 22,961, offZ = −0,519.
  - Dzięki nim środek obrysu modelu wypada na środku klocka.
  - Najniższy punkt modelu leży dokładnie na Z = 15. Przykład: najniższy punkt modelu ma y = 0,0519, więc Z = 15 + 0,519 − 0,519 = 15.

`dirToMachine` (`Machine.h:27`) robi to samo dla **kierunków**, np. normalnych: (x, y, z) → (x, −z, y). Bez ×10 i bez przesunięć, bo kierunek nie ma położenia, a mnożenie przez 10 nie zmienia kierunku.

### 0.3 Płat, u, v i płaty Béziera
- **Płat** (`ParametricSurface`) to funkcja: dajesz dwie liczby u, v z przedziału [0, 1], dostajesz punkt 3D.
  - `eval(u, v)` zwraca punkt.
  - `du(u, v)` to pochodna po u: w którą stronę i jak szybko przesuwa się punkt, gdy rośnie u. `dv(u, v)` to samo dla v.
- **Płat C0** w CAD składa się z pu × pv małych **płatów Béziera** (każdy ma 4 × 4 punkty kontrolne). Płat Béziera nr i w kierunku u zajmuje u od i/pu do (i + 1)/pu.
  - Przykład: kadłub ma pu = 2, więc pierwszy płat Béziera to u ∈ [0; 0,5], a drugi u ∈ [0,5; 1].
- Wszystkie 4 płaty modelu są **zawinięte w v** (`wrapV`), czyli tworzą rurę: v = 0 i v = 1 to ta sama linia.
- Rząd płatów Béziera o tym samym j nazywam **ścianką** (j = 0 … pv − 1). Przy v = j/pv są granice ścianek.
- Na granicach płatów Béziera powierzchnia może mieć **ostrą krawędź** (tylko C0). Tam normalna skacze.

Płaty naszego modelu (Python):

| Indeks s | Płat | pu × pv | Ścianki j | maxDu | maxDv |
|---|---|---|---|---|---|
| 0 | Kadłub | 2 × 4 | 0 burta (pionowa), 1 spód, 2 burta (pionowa), 3 pokład | 13,271 | 17,600 |
| 1 | Maszt + płetwa | 1 × 4 | 0 bok, 1 spód, 2 bok, 3 góra | 12,603 | 3,600 |
| 2 | Dziób | 1 × 3 | 0 bok, 1 spód, 2 bok | 2,930 | 3,300 |
| 3 | Żagiel | 1 × 4 | 0 spód, 1 brzeg (pionowy), 2 góra, 3 brzeg (pionowy) | 7,567 | 14,000 |

`maxDu` i `maxDv` wyjaśnia [punkt 0.5](#05-mapa-wysokości-heightmap). Indeks s to kolejność w `surfaces` (l. 424).

### 0.4 Normalna i jej znak
- `du × dv` (iloczyn wektorowy) jest prostopadły do płata, więc to **normalna**.
- Może jednak wskazywać na zewnątrz bryły albo do jej środka. To zależy od tego, jak ktoś ułożył punkty kontrolne.
- `outwardSign` ([sekcja 6](#6-outwardsign-l-206218)) mówi, czy trzeba ją odwrócić: zwraca 1 albo −1. Dla kadłuba wychodzi −1, dla pozostałych płatów +1.
- **Normalna zewnętrzna** = (du × dv) / |du × dv| · sgn, czyli wektor długości 1 skierowany w powietrze.

### 0.5 Mapa wysokości (`HeightMap`)
Mapa to tabela 300 × 300 kratek po 0,5 mm, nad całym klockiem (`HeightMap.cpp:40–43`).
- n = 150 / 0,5 = 300. Lewy dolny róg mapy to (−75, −75).
- W każdej kratce zapisane jest najwyższe Z modelu nad tą kratką, a jeśli nic tam nie ma, to 15 (`HeightMap.cpp:53–60`).
- Punkty modelu do mapy próbkowane są co ≤ 0,25 mm (`HeightMap.cpp:50–51`).
- Numer kratki: i = floor((x + 75) / 0,5). Przykład: x = 0 → 150, x = −75 → 0, x = 74,9 → 299.

**`ballTipZ(x, y, r)`** (`HeightMap.cpp:64–77`): najniższa wysokość czubka kulki o promieniu r nad (x, y), przy której kulka nie wchodzi w model.
- Dla każdej kratki w odległości d ≤ r: kulka dotyka jej górnego punktu (wysokość h), gdy czubek jest na h − (r − √(r² − d²)).
- Wynik to największa z tych wartości, ale nie mniej niż 15.
- d liczone jest do najbliższego punktu kratki, a nie do jej środka (wychodzi bezpieczniej).
- Przykład dla r = 8 i kratki o wysokości 35:
  - kratka pod samym środkiem kulki (d = 0): czubek ≥ 35;
  - kratka 4 mm obok: 8 − √(64 − 16) = 1,07, więc czubek ≥ 33,93;
  - kratka 8 mm obok: czubek ≥ 35 − 8 = 27 (kulka dotyka bokiem na wysokości swojego środka).

**`flatTipZ(x, y, r)`** (`HeightMap.cpp:79–89`): to samo dla freza płaskiego. Wynik to najwyższa kratka, której środek leży w kole o promieniu r. Płaskie dno opiera się od razu całym kołem, więc nie ma tu pierwiastka.

**`nearModel(hm, m, x, y)`** (`PathGenerator.h:17–19`): czy F10 z osią w (x, y), stojący na Z 15, wszedłby w model.
- Liczy flatTipZ(x, y, 5,75) > 15.
- 5,75 = R (5) + 0,75 mm zapasu, bo mapa ma kratki 0,5 mm i środek kratki to nie dokładnie punkt modelu.
- Przykład: kratka modelu ze środkiem 5,5 mm od osi daje true, a 6 mm od osi daje false.

**`mergeMaps(maps, skipA, skipB)`** (`HeightMap.cpp:30–37`): skleja mapy płatów. W każdej kratce bierze największą wysokość, pomijając płaty skipA i skipB. Gdzie jest używana:
- l. 446: `mergeMaps(maps, -1)` daje cały model (−1 to żaden płat);
- l. 333: `mergeMaps(maps, s)` daje wszystko oprócz płatu s;
- l. 302: `mergeMaps(maps, A, B)` daje wszystko oprócz płatów A i B.

**`maxDerivatives(s, maxDu, maxDv)`** (`HeightMap.cpp:21–28`): największa długość `du` i `dv` na siatce 33 × 33 punktów.
- Po co: |du| mówi, ile jednostek modelu przesuwa się punkt, gdy u rośnie o 1. Z tego wynika, ile próbek potrzeba, żeby punkty były gęsto.
- Przykład: kadłub ma maxDu = 13,271. Całe u od 0 do 1 to najwyżej 132,7 mm (×10), a jeden płat Béziera (pół u) najwyżej 66,4 mm.

### 0.6 `PathWriter`: lista punktów i zapis
- **`add(x, y, z)`** (`PathWriter.h:11–14`) dopisuje punkt na koniec. Jeśli jest identyczny z ostatnim, nic nie robi. Dzięki temu kod może bez obaw „dopisać to samo” drugi raz.
- **`last()`** (`PathWriter.h:15`) zwraca ostatni punkt.
- **`save(plik)`** (`PathWriter.cpp:6–14`) zapisuje linie w formacie `N1G01X0.000Y0.000Z70.000`: numer, G01, 3 miejsca po przecinku, koniec linii CRLF. Zwraca false, gdy pliku nie da się otworzyć.

### 0.7 `BallPath`: ścieżka kulki z bezpiecznymi przejazdami (tylko K08)
- **Konstruktor** (`BallPath.cpp:7–10`): edge = 75 + 4 + 2 = 81, pierwszy punkt to (0, 0, 70).
- **`last`** to ostatni punkt kulki. Na samym początku jest równy (0, 0, 0), bo nic go jeszcze nie ustawiło.
- **`moveTo(p, jump)`** (`BallPath.cpp:12–41`) dopisuje punkt p:
  - **pierwszy raz w ogóle:** z (p.x, −81, 70) zjeżdża na (p.x, −81, 15), czyli przed klockiem, i stamtąd jedzie do p jak przy przejeździe;
  - **jump = false** (zwykły ruch po linii): prosto do p;
  - **jump = true i do p jest ≤ 1 mm** (w XY): prosto;
  - **jump = true i dalej:** co ≤ 0,5 mm sprawdza (`ballTipZ` całego modelu), czy kulka na prostej zahaczy o model:
    - nie zahaczy: jedzie prosto;
    - zahaczy: **most**. Pionowo w górę na h (0,5 mm nad najwyższą przeszkodą), poziomo, potem w dół do punktu 0,5 mm za p albo przed p, i na końcu do p. Zjazd do p nie jest pionowy.
- **`finish()`** (`BallPath.cpp:43–46`): uniesienie na Z 70 nad ostatnim punktem. Zwraca gotowy `PathWriter`.

Przykład z `3.k08`, czyli pierwsze linie pliku:
```
N1 X0.000  Y0.000   Z70.000   konstruktor
N2 X54.968 Y-81.000 Z70.000   pierwszy moveTo: nad punktem, przed klockiem
N3 X54.968 Y-81.000 Z15.000   zjazd przed klockiem (w powietrzu)
N4 X54.968 Y-81.000 Z20.310   most: w górę, bo na prostej do p jest model
N5 X54.968 Y17.499  Z20.310   poziomo do miejsca 0,5 mm za p
N6 X54.968 Y16.999  Z19.560   w dół do p, czyli pierwszego punktu ścieżki
```

### 0.8 Frezy
| Frez | Rodzaj | Promień w kodzie | Funkcje |
|---|---|---|---|
| K16 | kulowy ⌀16 | r = 8 (l. 16) | `roughingK16` |
| F10 | płaski ⌀10 | R = `flatR` = 5 (`PathGenerator.h:14`) | `contourF10`, `baseF10` |
| K08 | kulowy ⌀8 | r = 4 (l. 323) | `finishK08`, `cornersK08` |

---

## 1. Kto kogo woła

```
przycisk „Generuj sciezki” (UI.cpp:608–609)
└─ generatePaths (l. 419)
   ├─ roughingK16 (l. 15)                          → 1.k16
   ├─ contourF10 (l. 127), 3 razy: z = 27; 19,5; 15  ┐
   ├─ baseF10 (l. 48)                               ┘→ 2.f10 (jeden PathWriter)
   └─ finishK08 (l. 320)                           → 3.k08
      ├─ outwardSign (l. 206)    dla każdego płatu
      ├─ nearestOrder (l. 221)   dla każdego płatu
      └─ cornersK08 (l. 241)
         ├─ outwardSign
         └─ nearestOrder
```

| Funkcja | Linie | Co robi w jednym zdaniu |
|---|---|---|
| `roughingK16` | 15–45 | zgrubnie: dwie warstwy linii wzdłuż X, zostawia 1 mm nad modelem |
| `baseF10` | 48–124 | frez płaski czyści wierzch podstawki dookoła modelu |
| `contourF10` | 127–203 | frez płaski objeżdża model dookoła na jednej wysokości |
| `outwardSign` | 206–218 | czy normalną płatu trzeba odwrócić (1 albo −1) |
| `nearestOrder` | 221–238 | układa kawałki ścieżki: zawsze następny ten, który jest najbliżej |
| `cornersK08` | 241–317 | kulka K08 jedzie w kątach, gdzie stykają się dwa płaty |
| `finishK08` | 320–415 | dokładnie: kulka K08 jedzie liniami po każdym płacie, potem kąty |
| `generatePaths` | 419–466 | zbiera płaty ze sceny i zapisuje 3 pliki |

---

## 2. `generatePaths` (l. 419–466)

**Po co:** to główna funkcja. Woła ją przycisk „Generuj sciezki” w CAD (`UI.cpp:608–609`). Bierze płaty ze sceny, robi trzy pliki i zwraca tekst „Zapisano 1.k16 …”, który CAD pokazuje w okienku.

**Wejście:** scena CAD. **Wyjście:** tekst do okienka. Pliki trafiają na dysk.

### Krok 1: folder (l. 420)
`outputDir = "../paths"` to ścieżka względem katalogu roboczego programu. U nas pliki lądują w `CAD/paths`.

### Krok 2: płaty ze sceny (l. 422–437)
- **l. 423, `owned`:** tu leżą obiekty powierzchni (`unique_ptr`), żeby nie zniknęły z pamięci przed końcem funkcji.
- **l. 424, `surfaces`:** zwykłe wskaźniki do tych samych powierzchni. Tych używają wszystkie inne funkcje.
- **l. 425, `patchesU`, `patchesV`:** pu i pv każdego płatu, w tej samej kolejności co `surfaces`.
- **l. 426:** pętla po obiektach sceny. `scene.objects` to `std::map` po id (`Scene.h:10`), więc kolejność jest według id. U nas: kadłub, maszt, dziób, żagiel.
- **l. 427–428:** wszystko, co nie jest płatem Béziera C0 ani C2 (punkty, krzywe, torusy), jest pomijane.
- **l. 429:** `makeParametricSurface` (`ParametricSurface.cpp:183`) robi z obiektu sceny powierzchnię z `eval`, `du` i `dv`.
- **l. 430:** to samo jako `SurfaceObject`, żeby dostać `patchesU` i `patchesV`.
- **l. 431–432:** `max(1, …)`, żeby nigdy nie było 0 płatów Béziera (dzielimy przez to).
- **l. 433–434:** wskaźnik do `surfaces`, własność do `owned`.
- **l. 437:** jeśli płatów nie ma, funkcja zwraca komunikat i nic nie zapisuje.

Przykład dla naszego modelu: `surfaces` = [kadłub, maszt + płetwa, dziób, żagiel], `patchesU` = [2, 1, 1, 1], `patchesV` = [4, 4, 3, 4].

### Krok 3: model na klocku i mapy (l. 441–446)
- **l. 441:** `Machine m` ze stałymi z [punktu 0.1](#01-klocek-i-frezarka-machineh1528).
- **l. 442:** `centerModel` liczy `offX`, `offY`, `offZ` ([punkt 0.2](#02-model--frezarka-tomachine-i-dirtomachine-machineh2327)).
- **l. 444–445:** osobna mapa wysokości dla każdego płatu (`maps[0]` to kadłub itd.).
- **l. 446:** `hm` to mapa całego modelu, czyli sklejone wszystkie mapy.

Osobne mapy są potrzebne dla K08: „mapa wszystkiego oprócz płatu, po którym jadę” (l. 333) i „oprócz dwóch płatów” (l. 302).

### Krok 4: folder na dysku (l. 448–449)
Tworzy `../paths`, jeśli go nie ma. Błąd jest ignorowany. Gdyby folderu nie dało się zrobić, w logu pojawi się „Blad zapisu”.

### Krok 5: zapis z logiem (l. 451–455)
`save` zapisuje `PathWriter` do pliku i dopisuje do logu „Zapisano 1.k16” albo „Blad zapisu 1.k16”.

### Krok 6: trzy pliki (l. 456–465)
- **l. 456:** K16 w całości robi `roughingK16`, a wynik od razu idzie do `1.k16`.
- **l. 457–463:** F10 to jeden `PathWriter` `f10`, do którego dopisują kolejne funkcje:
  - **l. 458:** start nad środkiem klocka (0, 0, 70);
  - **l. 459–460:** obwiednia (`contourF10`) na trzech wysokościach po kolei: 27, potem 19,5, potem 15;
  - **l. 461:** podstawka (`baseF10`);
  - **l. 462:** uniesienie na 70 nad ostatnim punktem. Ostatni punkt to (82, −82, 15), więc dopisuje (82, −82, 70);
  - **l. 463:** zapis do `2.f10`.
- **l. 464:** K08 w całości robi `finishK08`, a wynik idzie do `3.k08`.
- **l. 465:** zwraca log.

**Dlaczego wysokości 27 i 19,5** (uwaga prowadzącego z 2026-12-10, szczegóły w części 9.1 pliku `sciezki-wyjasnienie.md`):
- Burta kadłuba sięga Z 35,9, czyli 20,9 mm nad podstawką. Bok freza nie powinien brać jej na całej wysokości naraz, więc frez schodzi na raty po ≤ 9 mm:
  - na 27 bierze burtę od 35,9 do 27, czyli 8,9 mm;
  - na 19,5 od 27 do 19,5, czyli 7,5 mm;
  - na 15 resztę, czyli 4,5 mm.
- 19,5 jest tuż nad masztem (przy burcie do 18,5 i 19,2) i żaglem (do 16,2). Na tym poziomie frez mija je dnem, więc podjeżdża do burty także nad nimi. Na samym dole (Z 15) maszt i żagiel by mu przeszkadzały.
- Na wysokości z przeszkodą są tylko punkty ≥ z − 0,25. Na 19,5 z masztu wchodzi więc tylko ok. 350 próbek z samego czubka (najwyższy punkt 19,25, Python).

**Między etapami F10 frez się nie podnosi.** Każdy etap kończy się poza klockiem (l. 202). Następny zaczyna się od `w.add(x, -edge, w.last().z)` (l. 186 i l. 111), czyli poziomo poza klockiem na tej samej wysokości, i dopiero wtedy zjeżdża.

---

## 3. `roughingK16` (l. 15–45)

**Po co:** zdjąć większość materiału kulką ⌀16. Nad modelem zostaje 1 mm, który zdejmą potem F10 i K08.

**Jak:** dwie warstwy. Najpierw cały klocek na Z 33, potem cały na Z 16. Każda warstwa to 20 linii wzdłuż X, jeżdżonych zygzakiem (tam i z powrotem). Gdzie model wystaje, kulka podnosi się nad niego.

**Wejście:** `hm` (mapa całego modelu), `m`. **Wyjście:** gotowy `PathWriter`.

### Stałe (l. 16–23, 29)
| Nazwa | Wartość | Skąd |
|---|---|---|
| `r` | 8 | promień K16 |
| `allowance` | 1 | naddatek: kulka zostaje 1 mm nad modelem |
| `dx` | 1 | co ile mm punkt na linii |
| `half` | 75 | pół klocka |
| `edge` | 75 + 8 + 2 = 85 | przy x = ±85 kulka jest całkiem poza klockiem, z 2 mm zapasu |
| `lines` | ceil(150 / 8) = 19 | liczba **odstępów** między liniami, więc linii jest 20 |
| odstęp linii | 150 / 19 = 7,895 mm | nie więcej niż r, żeby między liniami nie zostawały wysokie grzbiety |
| `layerZ[0]` | 0,5 · (50 + 15 + 1) = 33 | połowa między 16 a wierzchem klocka (50) |
| `layerZ[1]` | 15 + 1 = 16 | 1 mm nad podstawką |
| `n` (l. 29) | ceil(170 / 1) = 170 | odcinków na linii, czyli 171 punktów: x = −85, −84, …, 85 |

### Krok po kroku
- **l. 25–27:** start (0, 0, 70), potem nad (−85, −75), dalej na 70. To nad pierwszą linią, poza klockiem.
- **l. 30:** `side = -1`, czyli pierwsza linia startuje z lewej.
- **l. 31:** warstwa 0, potem warstwa 1.
- **l. 32:** k = 0 … 19, czyli 20 linii.
- **l. 33:** `kk` to numer linii, którą jedziemy.
  - Warstwa 0: kk = k, więc linie idą od dołu (y = −75) do góry (y = 75).
  - Warstwa 1: kk = 19 − k, więc od góry do dołu.
  - Dzięki temu druga warstwa zaczyna się dokładnie tam, gdzie skończyła się pierwsza, i nie trzeba przejeżdżać przez klocek.
- **l. 34:** y = −75 + kk · 7,895.
- **l. 35–39:** 171 punktów linii:
  - **l. 36:** x = side · 85 − side · i. Dla side = −1 wychodzi x = −85 + i (od lewej do prawej), dla side = 1 wychodzi x = 85 − i.
  - **l. 37:** z = max(wysokość warstwy, ballTipZ(x, y, 8) + 1). Gdzie model jest nisko, kulka jedzie na wysokości warstwy. Gdzie wystaje, kulka podnosi się tak, żeby zostać 1 mm nad nim.
  - **l. 38:** dopisanie punktu.
- **l. 40:** `side = -side`, czyli następna linia w drugą stronę (zygzak).
- **l. 43:** koniec: uniesienie na 70. Po ostatniej linii `side` już się zmienił, więc `side · 85` wskazuje miejsce, gdzie ta linia się skończyła. Ostatnia linia ma kk = 0, czyli y = −75.

### Przykład z `1.k16`
```
N1    X0.000   Y0.000   Z70.000   start (l. 26)
N2    X-85.000 Y-75.000 Z70.000   nad pierwszą linią (l. 27)
N3    X-85.000 Y-75.000 Z33.000   pierwszy punkt linii 0: zjazd poza klockiem
N4    X-84.000 Y-75.000 Z33.000   co 1 mm w prawo
...
N173  X85.000  Y-75.000 Z33.000   koniec linii 0 (N3–N173 to 171 punktów)
N174  X85.000  Y-67.105 Z33.000   linia 1 startuje z prawej, y = −75 + 7,895
```

**Kulka podnosi się nad modelem** na linii y = −3,947 (warstwa 0):
```
N1618 X9.000 Y-3.947 Z33.253
N1622 X5.000 Y-3.947 Z34.474
N1627 X0.000 Y-3.947 Z35.487
```
Najwyżej jest N1794: (−4; 3,947; 36,889). Pod kulką jest tam najwyższe miejsce kadłuba (ok. 35,9), a czubek jest 1 mm wyżej. W warstwie 0 podniesionych jest 295 punktów, w warstwie 1 jest ich 991.

**Przejście między warstwami i koniec:**
```
N3422 X-85.000 Y75.000  Z33.000   koniec warstwy 0 (linia y = 75, z prawej do lewej)
N3423 X-85.000 Y75.000  Z16.000   warstwa 1 zaczyna tę samą linię: zjazd poza klockiem
...
N6842 X-85.000 Y-75.000 Z16.000   koniec ostatniej linii
N6843 X-85.000 Y-75.000 Z70.000   uniesienie (l. 43)
```

**Sprawdzenie liczby linii pliku:** 2 (start) + 2 · 20 · 171 + 1 (uniesienie) = 6843. Zgadza się z plikiem. Pionowe zjazdy są tylko poza klockiem (N3, N3423). Nad klockiem najbardziej stromy zjazd ma ok. 84,7°, więc nie jest pionowy.

---

## 4. `contourF10` (l. 127–203)

**Po co:** frez płaski ⌀10 objeżdża model dookoła na jednej wysokości z. Jego oś jest 5 mm (R) od modelu, czyli bok freza dotyka modelu. Wyrównuje to boki modelu i zbiera materiał tuż przy nim. Wołana 3 razy, dla z = 27, 19,5 i 15 (l. 459–460).

**Wejście:** płaty, pu, pv, wysokość z, `m`, `w` (wspólny `PathWriter` F10, do którego dopisuje). **Wyjście:** punkty dopisane do `w`.

### Stałe (l. 130–132)
| Nazwa | Wartość | Skąd |
|---|---|---|
| `R` | 5 | promień F10 |
| `step` | 0,5 | co ile mm punkt obwiedni |
| `edge` | 75 + 5 + 2 = 82 | frez całkiem poza klockiem, z 2 mm zapasu |

### Krok 1: punkty modelu, które przeszkadzają na tej wysokości (l. 136–155)
**Idea:** weź bardzo dużo punktów z powierzchni modelu (co ≤ 0,25 mm). Zostaw tylko te, które są na wysokości dna freza albo wyżej. Niższe frez minie górą, więc nie przeszkadzają. Patrząc z góry, zostawione punkty tworzą „przeszkodę”, którą frez objeżdża.

- **l. 136, `grid`:** kubełki 1 × 1 mm. Klucz to (floor(x), floor(y)), np. punkt (−3,7; 12,2) trafia do kubełka (−4, 12).
  - Po co: szukając najbliższego punktu, sprawdzamy tylko kilka kubełków dookoła, a nie setki tysięcy punktów.
- **l. 137, `low`:** punkt o najmniejszym Y, od którego zacznie się obwiednia. Na start y = 1e30, więc pierwszy prawdziwy punkt na pewno go zastąpi.
- **l. 140:** `maxDerivatives` ([punkt 0.5](#05-mapa-wysokości-heightmap)).
- **l. 143:** liczba próbek na jeden płat Béziera, tak żeby były co ≤ 0,25 mm:
  - nu = ceil(maxDu · 10 / pu / 0,25), czyli długość płatu Béziera w mm podzielona przez 0,25;
  - przykład dla kadłuba: 13,271 · 10 / 2 / 0,25 = 265,4, więc nu = 266. Na każdy z dwóch płatów Béziera w u wychodzi 267 próbek (a = 0 … 266);
  - nv liczone tak samo (dla kadłuba ok. 177). Razem kadłub daje ok. 380 tys. próbek (Python).
- **l. 144–147:** cztery pętle: płat Béziera i, próbka a w u, płat Béziera j, próbka b w v. Każdy płat Béziera jest próbkowany osobno, **razem z brzegami** (a = 0 i a = nu). Dzięki temu ostre krawędzie (granice płatów Béziera) na pewno są wśród próbek.
- **l. 149:** u = (i + a/nu)/pu. Przykład dla kadłuba: i = 1, a = 133 daje u = (1 + 0,5)/2 = 0,75. Punkt od razu idzie na frezarkę (`toMachine`).
- **l. 150:** jeśli p.z < z − 0,25, punkt jest pomijany.
  - 0,25 mm zapasu w dół jest potrzebne, bo punkty są co 0,25 mm. Na pochyłym pokładzie (ok. 16°) może nie być punktu dokładnie na wysokości z, a zapas łapie te najbliższe.
- **l. 151:** punkt do kubełka.
- **l. 152:** jeśli punkt jest niżej w Y niż dotychczasowy `low`, zostaje nowym `low`.
- **l. 155:** jeśli żaden punkt nie sięga tej wysokości, funkcja nic nie dopisuje.

Ile punktów zostaje (Python):
- z = 27: ok. 102 tys., tylko z kadłuba;
- z = 19,5: kadłub ok. 218 tys., dziób ok. 3 tys., maszt 351;
- z = 15: wszystkie płaty.

### Krok 2: `nearest`, czyli najbliższy punkt przeszkody (l. 158–172)
- Odległość liczona jest **patrząc z góry**: tylko X i Y, bez Z.
- Sprawdzane są kubełki w kwadracie ±(R + 1,5) = ±6,5 mm wokół p, czyli ok. 14 × 14 kubełków (l. 162–163).
  - To wystarcza, bo frez jest zawsze ok. 5 mm od modelu, a 1,5 mm to zapas na krok.
- l. 164–169: dla każdego punktu w tych kubełkach liczy odległość i zapamiętuje najmniejszą.
- Przykład: dla p = (−4, −5) w kubełku (−4, 0) leży punkt (−4, 0), w odległości 5.

### Krok 3: `onEnvelope`, czyli dosunięcie na odległość R (l. 174–182)
Przesuwa punkt c tak, żeby był dokładnie 5,01 mm (R + 0,01) od najbliższego punktu modelu.
- **l. 176–177:** q to najbliższy punkt, d to odległość c od q.
- **l. 179:** c = q + 5,01 · (c − q) / d. To punkt na tej samej prostej od q przez c, ale w odległości 5,01. 0,01 mm zapasu jest po to, żeby frez nie dotykał modelu na styk.
- **l. 175:** robi to 3 razy, bo po przesunięciu najbliższy może być już inny punkt (np. w kącie modelu).

Przykład (to jest linia N5 w `2.f10`):
- c = (−3,5; −5), q = (−4, 0);
- c − q = (0,5; −5), d = 5,025;
- nowe c = (−4, 0) + 5,01 · (0,0995; −0,995) = (−3,501; −4,985).

### Krok 4: wjazd z boku (l. 185–188)
- **l. 185:** p0 = (low.x, low.y − 5, z), czyli 5 mm pod najniższym (w Y) punktem przeszkody. Tam frez na pewno dotyka modelu bokiem i nic innego go nie blokuje, bo żaden punkt przeszkody nie leży niżej w Y.
- **l. 186:** (p0.x, −82, `w.last().z`): przed klockiem, na wysokości, na której skończył się poprzedni etap. Ruch jest poziomy.
- **l. 187:** zjazd na z, nadal poza klockiem.
- **l. 188:** poziomo w Y do p0.

```
N1 X0.000  Y0.000   Z70.000   start (l. 458)
N2 X-4.000 Y-82.000 Z70.000   l. 186: przed klockiem, na wysokości startu (70)
N3 X-4.000 Y-82.000 Z27.000   l. 187: zjazd na 27 poza klockiem
N4 X-4.000 Y-5.000  Z27.000   l. 188: do p0; low = (−4, 0) to najniższy w Y punkt kadłuba nad Z 26,75
```

### Krok 5: objazd dookoła (l. 189–200)
- **l. 189–190:** p = p0, przejechana droga len = 0.
- **l. 191:** najwyżej 20 000 kroków (10 m). To tylko zabezpieczenie przed nieskończoną pętlą.
- **l. 192–193:** q to najbliższy punkt modelu, d to odległość (ok. 5).
- **l. 195:** krok wzdłuż modelu, a potem `onEnvelope`:
  - wektor od modelu do freza (p − q) obrócony o 90° w lewo daje (−(p.y − q.y), p.x − q.x), czyli kierunek wzdłuż modelu;
  - krok ma długość 0,5 mm;
  - model zostaje po lewej stronie kierunku jazdy, więc frez objeżdża model przeciwnie do wskazówek zegara;
  - przykład: p = (−4, −5), q = (−4, 0), p − q = (0, −5). Po obrocie wychodzi kierunek (5, 0)/5 = (1, 0), więc c = (−3,5; −5). `onEnvelope` poprawia to na (−3,501; −4,985), jak w kroku 3.
- **l. 196–198:** dolicza drogę, przesuwa p, dopisuje punkt.
- **l. 199:** koniec, gdy przejechał więcej niż 10 mm i jest bliżej niż 0,5 mm od startu, czyli obwiednia się zamknęła. Warunek „> 10 mm” jest po to, żeby nie skończyć zaraz po starcie.
- **l. 201:** wraca dokładnie do p0.
- **l. 202:** wyjazd w Y poza klocek, do (p0.x, −82, z). Stąd następny etap jedzie poziomo, bez podnoszenia.

### Przejścia między etapami w `2.f10`
```
N486  X-4.000   Y-5.000  Z27.000   l. 201: obwiednia na 27 zamknięta, z powrotem w p0
N487  X-4.000   Y-82.000 Z27.000   l. 202: wyjazd poza klocek
N488  X-4.000   Y-82.000 Z19.500   etap 19,5, l. 187: zjazd. Punkt z l. 186 był taki sam jak N487, więc add go pominął
N489  X-4.000   Y-5.000  Z19.500   l. 188: p0. Na 19,5 najniższy jest ten sam punkt (−4, 0)
...
N1083 X-4.000   Y-5.000  Z19.500   obwiednia na 19,5 zamknięta
N1084 X-4.000   Y-82.000 Z19.500   wyjazd
N1085 X-10.007  Y-82.000 Z19.500   etap 15, l. 186: poziomo poza klockiem do nowego x
N1086 X-10.007  Y-82.000 Z15.000   l. 187: zjazd
N1087 X-10.007  Y-68.000 Z15.000   l. 188: p0; low = (−10,007; −63), czyli dół płetwy
```

Długości obwiedni: na 27 ok. 0,24 m (N4–N486), na 19,5 ok. 0,30 m, na 15 ok. 0,45 m. Pionowe zjazdy są tylko poza klockiem (N3, N488, N1086).

---

## 5. `baseF10` (l. 48–124)

**Po co:** wyczyścić wierzch podstawki (Z 15) dookoła modelu. Po K16 zostaje tam 1 mm. Frez płaski jeździ liniami wzdłuż X: od brzegu klocka aż do modelu (z zapasem) i z powrotem.

**Wejście:** `hm`, `m`, `w` (wspólny `PathWriter` F10). Funkcja jest wołana po trzech obwiedniach, więc frez stoi wtedy poza klockiem na Z 15.

### Stałe (l. 49–57)
| Nazwa | Wartość | Skąd |
|---|---|---|
| `R` | 5 | promień F10 |
| `half` | 75 | pół klocka |
| `edge` | 82 | frez całkiem poza klockiem |
| `z` | 15 | frez jedzie po wierzchu podstawki |
| `c` | 0,5 | krok sprawdzania, równy kratce mapy |
| `lines` | ceil(150 / (10 − 0,5)) = ceil(15,79) = 16 | liczba odstępów, więc linii jest 17 |
| odstęp | 150 / 16 = 9,375 mm | mniej niż średnica (10), więc pasy freza zachodzą na siebie o 0,625 mm i nie zostają paski materiału |
| `ys` (l. 56–57) | −75; −65,625; −56,25; …; 65,625; 75 | Y kolejnych linii, od dolnej do górnej krawędzi klocka |

**l. 59:** `px`, `py` to miejsce, gdzie stoi frez. Na start (−82, −82), bo tam postawi go l. 111.

### Pomocnicze funkcje (lambdy)
**`go(x, y)` (l. 61–66):** dopisuje punkt (x, y, 15), chyba że frez już tam stoi. Zapamiętuje nowe px, py.

**`reach(y, s)` (l. 68–73):** dokąd frez dojedzie po linii y, startując z boku s (−1 to lewy, +1 to prawy).
- Zaczyna od x = s · 82, czyli poza klockiem.
- Robi kroki po 0,5 mm do środka, dopóki **następny** krok nie wchodzi w model (`nearModel`) i dopóki nie dojdzie do drugiego brzegu.
- Przykład: y = 0 i s = −1. x idzie −82, −81,5, … Krok do −32,5 wszedłby w model (nearModel daje true), więc reach zwraca −33. W pliku to N2015 X-33.000 Y0.000.
- Na linii bez modelu (y = −75) frez dochodzi aż do x = 82, czyli drugiego brzegu.

**`freeY(x, y0, y1)` (l. 75–80):** czy można przejechać w Y z y0 do y1 przy stałym x i nie wejść w model. Sprawdza co ≤ 0,5 mm. Przy odstępie 9,375 mm to 19 odcinków, czyli 20 sprawdzeń.

**`outside(x, y)` (l. 82–89):** przejazd poza klockiem na bok x.
- Jeśli frez jest po drugiej stronie, jedzie najpierw w Y poza klocek, do bliższej krawędzi (górnej y = 82 albo dolnej −82, l. 84). Potem wzdłuż tej krawędzi na drugą stronę (l. 86), a na koniec do (x, y) (l. 88). Dzięki temu nigdy nie przecina modelu.
- W naszym modelu objazd nie jest potrzebny. Przy obu wywołaniach frez stoi już po prawej (x = 82), więc wykonuje się tylko l. 88.

**`zigzag(ks, s)` (l. 91–108):** przejazd po liniach z listy `ks` od strony s. Dla każdej linii k:
- **l. 93:** y linii i a = reach(y, s), czyli dokąd frez na niej dojedzie.
- **Przypadek A (l. 94–98): frez stoi poza klockiem po stronie s** (px = s · 82):
  - l. 95: krok w Y poza klockiem na nową linię;
  - l. 96: wjazd do a (do modelu).
- **Przypadek B (l. 100–105): frez stoi przy modelu**, na końcu poprzedniej linii. Trzeba przejść na nową linię:
  - l. 100: krok w Y robimy w miejscu **bliżej brzegu** z dwóch: px (gdzie frez dojechał na starej linii) albo a (gdzie dojedzie na nowej). Bliżej brzegu znaczy dalej od modelu, więc krok w Y raczej w niego nie wejdzie. Przy s = −1 warunek `s*px > s*a` znaczy px < a, czyli px jest bardziej na lewo;
  - l. 101: dla pewności, dopóki krok w Y przy tym x wchodzi w model (`freeY`), x cofa się o 0,5 mm w stronę brzegu. W pliku z 2026-12-14 ta pętla nigdy niczego nie przesunęła: x zawsze wychodzi równe px albo a;
  - l. 102: po starej linii do miejsca kroku;
  - l. 103: krok w Y;
  - l. 104: do modelu na nowej linii;
  - l. 105: wyjazd poza klocek po nowej linii.
- Efekt: linie idą parami. Jedna linia „tam” (przypadek A: od brzegu do modelu), następna „z powrotem” (przypadek B: krok, do modelu, na zewnątrz).
- **l. 107:** na koniec, jeśli frez jest w klocku, wyjeżdża poza klocek po bieżącej linii.

### Główna część (l. 111–123)
- **l. 111:** (−82, −82, `last().z`), czyli lewy dolny róg poza klockiem na wysokości poprzedniego etapu. Po obwiedni na 15 to już 15, więc ruch jest poziomy.
- **l. 112:** zjazd na 15. Tu to ten sam punkt, więc `add` go pomija.
- **l. 113–117:** dwie listy linii:
  - `left`: wszystkie linie 0 … 16, od dołu;
  - `right`: tylko linie, na których jest model, czyli te, na których frez z lewej nie dojechał do prawego brzegu (`reach < 82`). Kolejność od góry, bo `insert` na początek odwraca listę;
  - przykład: linie 0 (y = −75) i 16 (y = 75) nie mają modelu, więc `right` = [15, 14, …, 1].
- **l. 118:** przejście 1, z lewej, po wszystkich liniach. Linie bez modelu frez przejeżdża w całości, do x = 82.
- **l. 119–122:** przejście 2, z prawej. `outside` na prawy bok na linię `right[0]`, potem zygzak.
- **l. 123:** na koniec prawy dolny róg (82, −82), poza klockiem.

Linia z modelem jest więc odwiedzana dwa razy: lewa część w przejściu 1, prawa w przejściu 2. Linia bez modelu raz, na całej szerokości.

### Przykład: cała podstawka w `2.f10` (N1993–N2075)
```
N1993 X-10.007 Y-82.000   koniec obwiedni na 15 (l. 202)
N1994 X-82.000 Y-82.000   l. 111: lewy dolny róg, poziomo na Z 15
--- przejście 1, z lewej (s = −1)
N1995 X-82.000 Y-75.000   k = 0, przypadek A: krok w Y poza klockiem (l. 95)
N1996 X82.000  Y-75.000   reach = 82, bo na y = −75 nie ma modelu (l. 96)
N1997 X-19.000 Y-75.000   k = 1, B: px = 82, a = −19, bliżej lewego brzegu jest a; l. 102
N1998 X-19.000 Y-65.625   l. 103: krok w Y (l. 104 pominięte: frez już stoi w a)
N1999 X-82.000 Y-65.625   l. 105: wyjazd na lewo
N2000 X-82.000 Y-56.250   k = 2, A
N2001 X-20.500 Y-56.250   do modelu
N2002 X-20.500 Y-46.875   k = 3, B: px = −20,5, a = −20, bliżej brzegu jest px; krok w Y (l. 102 pominięte)
N2003 X-20.000 Y-46.875   l. 104: do modelu
N2004 X-82.000 Y-46.875   l. 105: wyjazd
...
N2014 X-82.000 Y0.000     k = 8, A
N2015 X-33.000 Y0.000     reach(0, −1) = −33
N2016 X-59.000 Y0.000     k = 9, B: px = −33, a = −59, więc x = −59. Frez cofa się po starej linii,
                          bo nowa linia kończy się dalej od środka
N2017 X-59.000 Y9.375     krok w Y
N2018 X-82.000 Y9.375     wyjazd (l. 104 pominięte)
...
N2034 X-82.000 Y75.000    k = 16, A
N2035 X82.000  Y75.000    na y = 75 nie ma modelu, więc aż na drugi brzeg; l. 107 nic nie robi (|px| = 82)
--- przejście 2, z prawej (s = +1), right = [15, 14, …, 1]
N2036 X82.000  Y65.625    l. 120, outside: frez już po prawej, więc tylko l. 88
N2037 X-2.000  Y65.625    k = 15, A: z prawej frez dochodzi aż do x = −2
N2038 X-1.000  Y65.625    k = 14, B: px = −2, a = −1, bliżej prawego brzegu jest a; l. 102
N2039 X-1.000  Y56.250    l. 103
N2040 X82.000  Y56.250    l. 105
...
N2071 X82.000  Y-65.625   k = 1, A
N2072 X-4.000  Y-65.625   do modelu
N2073 X82.000  Y-65.625   l. 107: lista się skończyła, wyjazd poza klocek
N2074 X82.000  Y-82.000   l. 123: prawy dolny róg
N2075 X82.000  Y-82.000  Z70.000   l. 462 w generatePaths: uniesienie
```

---

## 6. `outwardSign` (l. 206–218)

**Po co:** zdecydować, czy `du × dv` wskazuje na zewnątrz bryły (wynik +1), czy do środka (wynik −1).

**Pomysł:** w najwyższym punkcie bryły normalna zewnętrzna musi iść w górę, bo nad najwyższym punktem jest już tylko powietrze.

- **l. 207:** `topZ = -1e30`, żeby każdy punkt był wyżej. `sgn = 1` na start.
- **l. 208–210:** siatka 32 × 32, w środkach komórek: u = (a + 0,5)/32, czyli 0,016; 0,047; …; 0,984. Środki, a nie brzegi, bo na brzegach płatów Béziera (ostre krawędzie) normalna jest niepewna.
- **l. 211:** punkt na frezarce.
- **l. 212–214:** jeśli punkt jest wyżej niż dotychczasowy najwyższy:
  - zapamiętuje jego Z;
  - liczy `du × dv`, przelicza na frezarkę (`dirToMachine`) i patrzy na składową Z. Jeśli jest ujemna (normalna w dół), znak wynosi −1, w przeciwnym razie +1.
- **l. 217:** zwraca znak z najwyższego punktu.

Wyniki (Python):

| Płat | Najwyższy punkt (u, v) | Z | Znak |
|---|---|---|---|
| Kadłub | (0,484; 0,766) | 35,71 | −1 |
| Maszt + płetwa | (0,016; 0,766) | 19,25 | +1 |
| Dziób | (0,016; 0,016) | 22,62 | +1 |
| Żagiel | (0,016; 0,516) | 16,2 | +1 |

Gdzie jest używana: l. 253 (`cornersK08`) i l. 337 (`finishK08`).

---

## 7. `finishK08` (l. 320–415)

**Po co:** dokładna obróbka kulką ⌀8. Ma dwa etapy:
1. **Linie po płatach (l. 331–412).** Dla każdego płatu linie wzdłuż u (od jednego końca rury do drugiego), kilka linii na każdą ściankę. Kulka dotyka powierzchni w każdym punkcie: środek kulki = punkt + 4 · normalna.
2. **Kąty (l. 413):** `cornersK08` prowadzi kulkę tam, gdzie stykają się dwa płaty.

**Wejście:** płaty, pu, pv, mapy płatów `maps`, mapa całego modelu `all`, `m`. **Wyjście:** gotowy `PathWriter`.

### Stałe (l. 323–328)
| Nazwa | Wartość | Skąd |
|---|---|---|
| `r` | 4 | promień K08 |
| `big` | 4,5 | kulka do sprawdzania innych płatów, o 0,5 mm większa jako zapas na niedokładność mapy (kratki 0,5 mm) |
| `stepU` | 0,5 | co ile mm punkt na linii |
| `stepV` | 1,0 | największy odstęp linii w mm |
| `eps` | 1e-4 | odsunięcie od brzegu płatu Béziera |
| `lift` | 0,5 | o ile inny płat może podnieść kulkę, zanim uznamy to za przerwę |

**l. 330:** `BallPath path(all, m, 4)`: ścieżka kulki z bezpiecznymi przejazdami ([punkt 0.7](#07-ballpath-ścieżka-kulki-z-bezpiecznymi-przejazdami-tylko-k08)). Przejazdy sprawdza na mapie całego modelu.

### Dla każdego płatu (l. 331–412)
- **l. 333, `others`:** mapa modelu **bez** tego płatu. Przykład: dla kadłuba to maszt, dziób, żagiel i podstawka.
- **l. 334–335:** `maxDu`, `maxDv`.
- **l. 337:** znak normalnej (`outwardSign`).

### `tipAt(p, n)`: gdzie jest czubek kulki (l. 340–344)
Kulka dotyka punktu p płatu, a n to normalna zewnętrzna w tym punkcie.
- **l. 341:** środek kulki = p + 4n. Czubek jest 4 mm niżej od środka.
- **l. 342:** jeśli inny płat albo podstawka jest pod kulką wyżej, czubek idzie w górę: c.z = max(c.z, others.ballTipZ(c.x, c.y, 4,5)). `ballTipZ` zwraca co najmniej 15, więc kulka nigdy nie zejdzie pod podstawkę.

Przykłady:
- **płaska góra**, n = (0, 0, 1): środek = p + (0, 0, 4), więc czubek = p. Kulka stoi czubkiem na punkcie;
- **pionowa ściana patrząca w +X**, n = (1, 0, 0): środek = (p.x + 4, p.y, p.z), czubek = (p.x + 4, p.y, p.z − 4). Kulka dotyka ściany bokiem;
- **pokład kadłuba (Python):** p = (−32,75; 22,0; 29,962), n = (−0,285; 0; 0,959). Środek (−33,89; 22,0; 33,797), czubek (−33,89; 22,0; 29,797).

### Punkty na linii: `us` (l. 347–351)
- **l. 348:** nu = ceil(maxDu · 10 / (0,5 · pu)), czyli tyle odcinków na płat Béziera, żeby każdy miał ≤ 0,5 mm.
- **l. 350–351:** dla każdego płatu Béziera i: u od (i + eps)/pu do (i + 1 − eps)/pu, w sumie nu + 1 wartości.
  - `eps` jest po to, żeby nie trafić dokładnie w granicę płatów Béziera. Wtedy wiadomo, z której strony ostrej krawędzi jest punkt i którą normalną wziąć.
  - Przy granicy u = 0,5 kadłuba są więc dwa punkty: u = 0,49995 i u = 0,50005.
- Ile punktów ma jedna linia (Python): kadłub nu = 133, czyli 2 · 134 = 268 punktów. Maszt 254, dziób 60, żagiel 153.

### Ścianki (l. 354–409)
**Pionowa ścianka stojąca na podstawce jest pomijana (l. 356–366):**
- Funkcja sprawdza 9 × 9 punktów ścianki. u to środki 9 przedziałów, v idzie od krawędzi do krawędzi ścianki (l. 360).
- **l. 361, `low`:** najniższy punkt ścianki.
- **l. 363–364:** ścianka przestaje być pionowa, jeśli w którymkolwiek wewnętrznym punkcie (b = 1 … 7, bez krawędzi) normalna nie jest pozioma (|n.z| ≥ 0,01).
  - Zapis `!(… < 0.01)` zamiast `>= 0.01` jest celowy. Gdy normalnej nie ma (NaN), porównanie daje false, więc taka ścianka też nie jest uznana za pionową.
- **l. 366:** pionowa i stoi na podstawce (low < 15,01), więc pomijamy. Tę ściankę zrobił już bokiem frez płaski w obwiedni F10.
- Wynik (Python): pomijane są **burty kadłuba** (j = 0 i 2) oraz **brzegi żagla** (j = 1 i 3). Zostają pokład, boki masztu (n.z = 0,47), boki dziobu (0,56) i góra żagla.

**Liczba linii (l. 369–373):**
- `w` to największa długość `dv` na ściance (33 × 9 próbek).
- Szerokość ścianki w mm ≈ w · 10 / pv. Liczba odstępów = ceil(szerokość / 1,0), więc linie są co ≤ 1 mm w najszerszym miejscu.
- Przykłady (Python):
  - góra masztu (j = 3): w = 1,8, 1,8 · 10 / 4 = 4,5, czyli 5 odstępów i 6 linii;
  - bok dziobu (j = 0): w = 2,913, 2,913 · 10 / 3 = 9,71, czyli 10 odstępów i 11 linii;
  - pokład kadłuba (j = 3): w = 17,6, 17,6 · 10 / 4 = 44,0, czyli dokładnie na granicy zaokrąglenia. W Pythonie wychodzi 44 odstępy, a program, który liczy na `float`, daje 45.

**Jedna linia (l. 375–408):**
- **l. 376:** v = (j + eps + (1 − 2eps) · k/lines)/pv. Dla k = 0 linia leży tuż przy jednej krawędzi ścianki, dla k = lines tuż przy drugiej.
- **l. 377:** `jump = true`, więc pierwszy punkt linii będzie przejazdem.
- **l. 379:** po wszystkich u z `us`.
- **l. 382:** du albo dv prawie zerowe (< 0,001 największej) oznacza brak normalnej, np. tam, gdzie płat zwęża się w punkt. Przerwa.
- **l. 383:** normalna zewnętrzna na frezarce.
- **l. 384:** n.z < −0,1 oznacza spód (normalna patrzy w dół), do którego kulka z góry nie dojdzie. Przerwa. Tak odpadają całe ścianki spodu (np. kadłub j = 1).
- **l. 385–386:** punkt p i czubek c.
- **l. 387:** czy inny płat podniósł kulkę o więcej niż 0,5 mm.
  - `p.z + r·n.z − r` to czubek bez podnoszenia. Jeśli c.z jest wyżej o więcej niż 0,5 mm, kulka jechałaby już po innym płacie, więc przerwa.
  - Ten fragment zrobi tamten płat albo krzywa przecięcia. Przykład: linia po kadłubie dochodzi do masztu, który wystaje nad kadłub.
- **l. 389:** po przerwie (`jump`) zaczyna się nowy kawałek (`segs.emplace_back()`).
- **l. 390–402: obrót kulki wokół ostrej krawędzi.**
  - Problem: dwa sąsiednie punkty leżą po dwóch stronach ostrej krawędzi i mają różne normalne. Prosta między dwoma środkami kulki przechodzi bliżej krawędzi niż 4 mm, więc kulka ścięłaby krawędź. Po łuku odległość zostaje równa 4 mm.
  - **l. 391:** cosA to iloczyn skalarny poprzedniej i obecnej normalnej, czyli cosinus kąta między nimi.
  - **l. 392:** steps = ceil(kąt / 0,05), czyli punkt co ok. 3°.
  - Wewnątrz płatu Béziera sąsiednie normalne różnią się o ok. 0,1°, więc steps = 1 i pętla nic nie dodaje.
  - Na granicy u = 0,5 pokładu kadłuba kąt wynosi 11,3° = 0,198 rad (Python), więc steps = 4 i powstają 3 punkty pośrednie (t = 0,25; 0,5; 0,75).
  - **l. 396–397:** normalna pośrednia d = prevN + t · (n − prevN) i jej długość.
  - **l. 399:** punkt pośredni q między prevP a p. Tu to prawie ten sam punkt, bo u różni się tylko o 0,0001.
  - **l. 400:** czubek kulki dla q i normalnej d/len (długość 1).
- **l. 403–406:** c do kawałka, zapamiętanie p i n, `jump = false`.

### Koniec płatu i całości (l. 411–414)
- **l. 411:** `nearestOrder` dopisuje wszystkie kawałki tego płatu do ścieżki, zawsze najbliższy następny ([sekcja 8](#8-nearestorder-l-221238)). Kolejność liczona jest na cały płat, a nie na ściankę. Przykład: kadłub dzieli linie masztu na kawałki po dwóch stronach. Najpierw idą wszystkie kawałki z jednej strony kadłuba, potem z drugiej, więc kulka przechodzi nad kadłubem tylko raz.
- **l. 413:** kąty (`cornersK08`).
- **l. 414:** `finish()`: uniesienie na 70 i gotowa ścieżka.

**Kolejność w `3.k08`:** kadłub N2–N12471, maszt do N14063, dziób do N14333, żagiel do N16724, krzywe przecięć do N17383, uniesienie N17384.

---

## 8. `nearestOrder` (l. 221–238)

**Po co:** ułożyć kawałki (listy punktów) w takiej kolejności, żeby przejazdy między nimi były krótkie. Działa zachłannie: zawsze bierze najbliższy koniec.

**Wejście:** `path` (tam dopisuje), `segs` (kawałki). Kawałek może zostać odwrócony.

- **l. 222, `used`:** które kawałki już są w ścieżce.
- **l. 223:** tyle rund, ile kawałków. W każdej rundzie do ścieżki trafia jeden kawałek.
- **l. 227–233:** dla każdego nieużytego kawałka:
  - d0 to odległość (patrząc z góry) od kulki do początku kawałka, d1 do jego końca;
  - wygrywa najmniejsza odległość ze wszystkich. Jeśli wygrał koniec, `rev = true`, czyli kawałek będzie jechany od końca.
- **l. 234–235:** kawałek oznaczony jako użyty, w razie potrzeby odwrócony.
- **l. 236:** `moveTo` dla każdego punktu kawałka:
  - pierwszy punkt z `jump = true`: to przejazd, a `BallPath` sam sprawdzi, czy można prosto, czy trzeba mostem;
  - reszta z `jump = false`: ruch po powierzchni.

**Przykład.** Kulka stoi w (0, 0). Są trzy kawałki:
- A od (10, 0) do (50, 0);
- B od (60, 5) do (12, 5);
- C od (−30, 0) do (−5, 0).

Przebieg:
1. Odległości: A początek 10, A koniec 50, B początek 60,2, B koniec 13, C początek 30, **C koniec 5**. Wygrywa C od końca: kulka jedzie (−5, 0) → (−30, 0).
2. Kulka w (−30, 0): **A początek 40**, A koniec 80, B początek 90,1, B koniec 42,3. Wygrywa A od początku: (10, 0) → (50, 0).
3. Kulka w (50, 0): **B początek 11,2**, B koniec 38,3. Wygrywa B od początku.

**W prawdziwym pliku:** na samym początku `path.last` = (0, 0, 0), więc pierwszy kawałek kadłuba to ten, którego któryś koniec jest najbliżej środka klocka. W `3.k08` wypadło (54,968; 16,999), czyli N6.

---

## 9. `cornersK08` (l. 241–317)

**Po co:** wyfrezować kąty, w których stykają się dwa płaty (np. maszt z kadłubem). Linie z `finishK08` tego nie zrobią, bo urywają się, gdy kulka dotknie innego płatu (l. 387).

**Pomysł:**
- Kulka K08, która dotyka jednocześnie płatu A i płatu B, ma środek w odległości 4 mm od obu.
- Czyli jej środek leży na przecięciu „płatu A odsuniętego o 4 mm” z „płatem B odsuniętym o 4 mm”.
- Szukamy krzywej przecięcia tych dwóch odsuniętych powierzchni (kodem z MG1) i prowadzimy po niej środek kulki.

```
  przekrój w poprzek kąta (płat A poziomy, płat B pionowy)

                     |   <- płat B
       odsunięty B : |
                   : |
   odsunięty A ....o |    o = środek kulki: 4 mm nad A i 4 mm od B
                     |
   __________________|
        płat A
```

To jest przekrój, więc środek kulki widać jako jeden punkt `o`. Wzdłuż całego kąta takie punkty tworzą linię i to jest właśnie krzywa przecięcia odsuniętego A z odsuniętym B.

Odsunięty płat C0 ma ostre krawędzie, więc składa się z kawałków (`OffsetPiece`, `OffsetPiece.cpp:6–17`):
- **Face:** ścianka (jeden płat Béziera) odsunięta o 4 mm wzdłuż normalnej;
- **EdgeU / EdgeV:** „rurka” wokół ostrej, wypukłej krawędzi. To łuk o promieniu 4 mm od normalnej jednej ścianki do normalnej drugiej. Bez niej między odsuniętymi ściankami byłaby dziura.

### Stałe (l. 244–246)
| Nazwa | Wartość | Skąd |
|---|---|---|
| `step` | 0,02 | krok śledzenia krzywej w jednostkach modelu, czyli 0,2 mm |
| `eps` | 1e-4 | odsunięcie od brzegu płatu Béziera |
| `d` | 1e-5 | o ile przesunąć się na obie strony krawędzi, żeby wziąć dwie normalne |

### Krok 1: kawałki odsuniętych płatów (l. 249–282)
- **l. 249, `Piece`:** `owner` (numer płatu, z którego jest kawałek), `surf` (odsunięty kawałek), `grid` (121 punktów kawałka, do szybkiego sprawdzania odległości).
- **l. 252–254:** płat, znak normalnej, pu, pv.
- **l. 255, `n(u, v)`:** normalna zewnętrzna, długości 1.
- **l. 256, `bottom(i, j)`:** czy płat Béziera to spód (normalna w środku patrzy w dół, n.z < −0,1).
- **l. 258–260, `convex(n1, n2, into2)`:** czy krawędź jest ostra i wypukła.
  - `n1 · n2 < 0,9999`: normalne różnią się o więcej niż ok. 0,8°, więc krawędź jest naprawdę ostra;
  - `n1 · into2 < 0`: druga ścianka schodzi „w dół” od płaszczyzny pierwszej. To dach (wypukła), a nie dolina (wklęsła). `into2` to pochodna tuż za krawędzią, czyli kierunek w głąb drugiej ścianki.
- **l. 262–267, `add`:** tworzy `OffsetPiece` i jego siatkę 11 × 11 punktów (a, b = 0; 0,1; …; 1).
  - Odsunięcie podawane jest jako `r / m.scale` = 0,4, bo `OffsetPiece` liczy w jednostkach modelu (cm).
- **l. 268–281:** dla każdego płatu Béziera (i, j), który nie jest spodem (l. 270):
  - **l. 271, Face:** ścianka, z `eps` od brzegów.
  - **l. 275–276, EdgeU:** krawędź przy v = j/pv, między ścianką j − 1 a j. Warunki:
    - jest sąsiad: rura zawinięta albo j > 0;
    - sąsiad nie jest spodem. Dla j = 0 sąsiadem jest (j + pv − 1) % pv = pv − 1, bo rura się zawija;
    - krawędź jest wypukła.
  - **l. 279–280, EdgeV:** krawędź przy u = i/pu, między płatem Béziera i − 1 a i. W naszym modelu tylko kadłub ma pu = 2, więc to tylko krawędź u = 0,5.

Wynik (Python): **26 kawałków**.

| Płat | Face | EdgeU | EdgeV |
|---|---|---|---|
| Kadłub | 6 (j = 0, 2, 3 dla i = 0, 1) | 4 | 3 |
| Maszt + płetwa | 3 | 2 | 0 |
| Dziób | 2 | 1 | 0 |
| Żagiel | 3 | 2 | 0 |

### Krok 2: pary kawałków i krzywe (l. 285–314)
- **l. 286–287:** każda para kawałków (x < y, więc każda para raz).
- **l. 290:** kawałki z tego samego płatu są pomijane. Krawędzie wewnątrz płatu robi już `finishK08`.
- **l. 291–297:** najbliższa para punktów z obu siatek. `hint` to punkt w połowie między nimi, czyli miejsce, gdzie zaczniemy szukać krzywej.
- **l. 298:** jeśli siatki są dalej niż 1,0 (jednostka modelu, czyli 1 cm), kawałki się nie przecinają i para jest pomijana. Wynik (Python): 224 pary z różnych płatów, z nich 71 jest bliżej niż 1 cm.
- **l. 299:** `findIntersectionNear(A, B, hint, 2000, 0,02)` (`Intersection.cpp:257–265`):
  - na każdym kawałku 2000 losowych punktów i wybór najbliższego `hint`, potem dokładniejsze poszukiwanie wokół niego (`nearestParam`, `Intersection.cpp:196–216`);
  - Newton dopracowuje punkt wspólny (`refinePoint`);
  - marsz krokiem 0,02 w obie strony, aż do brzegu kawałka albo zamknięcia pętli (`traceFromSeed`, `Intersection.cpp:219–246`).
- **l. 300:** jeśli krzywej nie ma, para jest pomijana.
- **l. 302, `others`:** mapa bez płatów A i B. Krzywa leży na nich i ma ich dotykać, więc nie mogą jej blokować.
- **l. 303–304:** `seg` to bieżący kawałek krzywej. `flush` zapisuje go do `segs`, jeśli ma co najmniej 2 punkty, i zaczyna nowy.
- **l. 305–312:** każdy punkt krzywej:
  - **l. 306:** `toMachine`. To jest **środek** kulki, bo powierzchnie są odsunięte o r;
  - **l. 307:** czubek = środek − 4;
  - **l. 308:** jeśli dwa sąsiednie punkty krzywej są dalej niż 3 · 0,02 = 0,06 (0,6 mm), w krzywej jest dziura, więc zaczyna się nowy kawałek;
  - **l. 310:** czubek pod podstawką (< 15) albo zasłonięty trzecim płatem (`others.ballTipZ(x, y, 4,5) > c.z`) oznacza, że punkt jest wyrzucany, a kawałek zamykany. Przykład: krzywa kadłub–maszt przy samej podstawce schodzi poniżej Z 15, więc te punkty odpadają;
  - **l. 311:** punkt do kawałka.
- **l. 313:** zapis ostatniego kawałka.

### Krok 3: kolejność (l. 316)
`nearestOrder` dopisuje wszystkie krzywe do ścieżki, zawsze najbliższą następną. W `3.k08` to N16725–N17383.

---

## 10. Ściąga: wszystkie stałe

| Stała | Wartość | Gdzie | Po co |
|---|---|---|---|
| `scale` | 10 | `Machine.h:16` | 1 cm modelu = 10 mm |
| `blockSize` | 150 | `Machine.h:17` | bok klocka |
| `blockHeight` | 50 | `Machine.h:18` | wysokość klocka |
| `baseZ` | 15 | `Machine.h:19` | wierzch podstawki |
| `safeZ` | 70 | `Machine.h:20` | bezpieczna wysokość |
| `cell` | 0,5 | `HeightMap.h:12` | kratka mapy wysokości |
| `flatR` | 5 | `PathGenerator.h:14` | promień F10 |
| zapas w `nearModel` | 0,75 | `PathGenerator.h:18` | kratki mapy |
| K16 `r` | 8 | l. 16 | promień |
| K16 `allowance` | 1 | l. 17 | naddatek nad modelem |
| K16 `dx` | 1 | l. 18 | punkt co 1 mm |
| K16 `edge` | 85 | l. 20 | poza klockiem |
| K16 warstwy | 33 i 16 | l. 23 | wysokości warstw |
| F10 `edge` | 82 | l. 51, l. 132 | poza klockiem |
| F10 odstęp linii podstawki | 9,375 | l. 55 | < 2R |
| F10 krok podstawki `c` | 0,5 | l. 53 | jak kratka mapy |
| F10 krok obwiedni `step` | 0,5 | l. 131 | punkt co 0,5 mm |
| F10 próbki modelu | ≤ 0,25 mm | l. 143 | gęstość punktów przeszkody |
| F10 zapas w dół | 0,25 | l. 150 | punkty co 0,25 mm |
| F10 kubełki | 1 mm | l. 151 | szybkie szukanie |
| F10 obszar szukania | R + 1,5 | l. 162 | ±6,5 mm |
| F10 odległość obwiedni | R + 0,01 | l. 179 | bok freza tuż przy modelu |
| F10 wysokości obwiedni | 27; 19,5; 15 | l. 459 | ≤ 9 mm naraz |
| K08 `r` | 4 | l. 323 | promień |
| K08 `big` | 4,5 | l. 324 | zapas przy innych płatach |
| K08 `stepU` | 0,5 | l. 325 | punkt co 0,5 mm |
| K08 `stepV` | 1,0 | l. 326 | linie co ≤ 1 mm |
| K08 `eps` | 1e-4 | l. 327, l. 245 | nie trafiać w granicę płatów Béziera |
| K08 `lift` | 0,5 | l. 328 | próg przerwy |
| K08 próg spodu | n.z < −0,1 | l. 256, l. 384 | spód |
| K08 próg pionu | \|n.z\| < 0,01 | l. 363 | pionowa ścianka |
| K08 obrót | 0,05 rad | l. 392 | punkt co ok. 3° |
| krzywe `step` | 0,02 | l. 244 | 0,2 mm |
| krzywe `d` | 1e-5 | l. 246 | normalne po obu stronach krawędzi |
| krzywe próg odległości | 1,0 | l. 298 | 1 cm |
| krzywe próbki startu | 2000 | l. 299 | losowe punkty |
| krzywe dziura | 3 · step | l. 308 | 0,6 mm |
| `BallPath` `edge` | 81 | `BallPath.cpp:8` | poza klockiem |
| `BallPath` prosto do | 1 mm | `BallPath.cpp:21` | krótki przejazd zawsze prosto |
| `BallPath` sprawdzanie | co ≤ 0,5 mm | `BallPath.cpp:23` | czy prosta zahaczy |
| `BallPath` most | +0,5 mm | `BallPath.cpp:29` | nad przeszkodą |
