# Generator ścieżek frezowania (PUSN, zadanie 2): wyjaśnienie kodu i stan prac

Stan na 2026-12-04, po wygenerowaniu plików o 9:17. Dokładna obwiednia F10 jest zrobiona i przetestowana w lab1.

Plik jest po to, żeby na innym komputerze, w nowej sesji, odtworzyć kontekst:
- co robimy,
- jak działa kod, część po części,
- co zostało sprawdzone,
- co jest jeszcze otwarte.

Ścieżki plików podaję względem folderu `cad/`.

## Spis treści
1. [Kontekst zadania](#1-kontekst-zadania)
2. [Zasady pracy (dla nowej sesji Claude)](#2-zasady-pracy-dla-nowej-sesji-claude)
3. [Struktura kodu](#3-struktura-kodu)
4. [Plan tłumaczenia: części 0–7](#4-plan-tłumaczenia-części-07)
5. [Część 0: zmiany w etapach 3–5](#część-0-zmiany-w-etapach-35)
6. [Część 1: BallPath, czyli przejazdy kulki](#część-1-ballpath-czyli-przejazdy-kulki)
7. [Część 2: K08 po parametryzacji](#część-2-k08-po-parametryzacji)
8. [Część 3: obrót kulki wokół ostrej krawędzi](#część-3-obrót-kulki-wokół-ostrej-krawędzi)
9. [Część 4: idea krzywych przecięć i OffsetPiece](#część-4-idea-krzywych-przecięć-i-offsetpiece)
10. [Część 5: budowa kawałków odsuniętych płatów](#część-5-budowa-kawałków-odsuniętych-płatów)
11. [Część 6: szukanie krzywych i filtrowanie punktów](#część-6-szukanie-krzywych-i-filtrowanie-punktów)
12. [Część 7: kolejność odcinków i generatePaths](#część-7-kolejność-odcinków-i-generatepaths)
13. [Wyniki sprawdzeń](#13-wyniki-sprawdzeń)
14. [Decyzje do obrony przed prowadzącym](#14-decyzje-do-obrony-przed-prowadzącym)
15. [Otwarte sprawy](#15-otwarte-sprawy)
16. [Dodatek: przypomnienie etapów 3–5](#16-dodatek-przypomnienie-etapów-35)

---

## 1. Kontekst zadania

### Zadanie (2.pdf)
- **Co trzeba zrobić:** ścieżki 3C dla modelu z MG1 (statek), co najmniej 3 pliki.
- **Materiał i frezy:**
  - klocek 150 × 150 × 50 mm;
  - podstawka co najmniej 15 mm (u nas dokładnie 15);
  - frezy K16, K08, K01 i F10.
- **Zgrubna K16:**
  - dwie warstwy;
  - wysokości z mapy wysokości;
  - linie wzdłuż osi;
  - frez nie może dotknąć podstawki.
- **Podstawka i obwiednia F10:**
  - wjazd z boku;
  - linie co 2R − ε;
  - obwiednia „według krzywej przecięcia obiektu z podstawką”.
- **Dokładna frezem kulistym:**
  - linie wzdłuż parametryzacji, gdzie środek kulki to punkt + r · normalna;
  - do tego dodatkowe etapy oparte o krzywe przecięć w miejscach, gdzie powierzchnie się przecinają.
- **Pozostałe wymagania:**
  - pierwszy punkt bezpiecznie nad materiałem;
  - ścieżki nie mogą być „zbyt gęste bez uzasadnienia”.
- **Błędy wykrywane w symulatorze lab1:**
  - frezowanie częścią nieskrawającą;
  - zbyt głębokie zanurzenie (w podstawkę);
  - frezowanie pionowo w dół. lab1 sprawdza to tylko dla freza płaskiego, ale my pilnujemy tego też przy kulistym.
- **Podpis** jest opcjonalny i go nie robimy.

### Format plików (1.pdf)
- Każda linia ma postać `N<nr>G01X<x>Y<y>Z<z>`: 3 miejsca po przecinku, koniec linii CRLF, tylko G01, bez linii ustawień maszyny.
- Oś Z idzie w górę, a początek układu leży na spodzie, na środku klocka.
- Punkt referencyjny to koniec freza: czubek kulki albo środek dna freza płaskiego.
- Rozszerzenie pliku to typ freza (`.k16`, `.f10`, `.k08`), a numer w nazwie to kolejność obróbki.

### Uwagi prowadzącego
- **O modelu:** model z MG1 spełnia wymagania („zaliczam”), ale jest kanciasty. Prowadzący sugerował przerobić kadłub, maszt i żagiel na C2 i zostawić jedno ostrze C0. Zostaliśmy przy oryginale C0 (patrz [decyzje](#14-decyzje-do-obrony-przed-prowadzącym)).
- **O frezie płaskim:** „sam z siebie produkuje ostrą krawędź” przy podstawie modelu.
- **O ostrych krawędziach:** trzeba jechać wzdłuż nich. „Jeżeli będziemy ruszać nim w poprzek takiej krawędzi, to ją zaoblimy albo co gorsza ukruszymy”.

### Model: `cad/ship_scene (3).json`
Model ma 4 płaty Béziera C0, a w `CAD/models/` leży identyczna kopia pliku. Każdy płat:
- jest zawinięty w kierunku v, więc tworzy rurę;
- jest wypukłą bryłą o płaskich ściankach;
- ma płaski spód leżący na podstawce, bo cały model to płaskorzeźba.

| Płat | Płaty Béziera (u × v) | Spód (zakres v) |
|---|---|---|
| Kadłub | 2 × 4 | [0,25; 0,5] |
| Maszt + płetwa | 1 × 4 | [0,25; 0,5] |
| Dziób (ostrze C0) | 1 × 3 | [1/3; 2/3] |
| Żagiel | 1 × 4 | [0; 0,25] |

- **Ostre krawędzie** (miejsca, gdzie powierzchnia jest tylko C0) leżą na granicach płatów Béziera.
  - Wszystkie biegną wzdłuż u: krawędzie pokładu, górne krawędzie masztu, grzbiet dziobu i krawędzie żagla.
  - W poprzek biegnie tylko załamanie kadłuba w połowie długości (u = 0,5), łagodne, ok. 12°.
- **Końce rur** są otwarte, ucięte pionowo.
- **Normalne:** u kadłuba wektor du × dv jest skierowany do środka bryły, u pozostałych płatów na zewnątrz. Dlatego potrzebna jest funkcja `outwardSign` (część 2).
- **Wymiary na klocku:** ok. 123 × 126 mm, wysokość 20,9 mm nad podstawką, czyli najwyższy punkt ma Z ≈ 35,9.

### Układ frezarki (`Machine.h`)
- **Model:** oś Y w górę, podstawka to płaszczyzna XZ, 1 jednostka = 1 cm.
- **Frezarka:** oś Z w górę, jednostki w mm.
- **Przeliczenie punktu:** (x, y, z) → (10x + offX, −10z + offY, 15 + 10y). To obrót osi, a nie odbicie lustrzane.
- **Wyśrodkowanie:** `offX` i `offY` liczy `centerModel`, tak żeby środek obrysu modelu wypadł na środku klocka.
- **Stałe:** klocek 150 × 150 × 50, `baseZ` = 15 (wierzch podstawki), `safeZ` = 70 (bezpieczna wysokość).

### Pliki wyjściowe
Pliki trafiają do `CAD/paths/` po kliknięciu przycisku w CAD.

| Plik | Frez | Co robi | Linii | Z | Długość |
|---|---|---|---|---|---|
| `1.k16` | K16 | zgrubna: 2 warstwy (Z 33 i 16), linie wzdłuż X | 6843 | 16–70 | 7,4 m |
| `2.f10` | F10 | podstawka: grzebień z obu stron aż do modelu | 101 | 15–70 | 4,8 m |
| `3.f10` | F10 | obwiednia na Z 15: oś freza w odległości R od krzywej przecięcia modelu z podstawką | 921 | 15–70 | 0,7 m |
| `4.k08` | K08 | dokładna: linie po płatach (3a) i krzywe przecięć (3b) | 36803 | 15–70 | 18,6 m |

Każdy plik zaczyna się w punkcie (0, 0, 70) i kończy na Z 70. Do zipa idą tylko te 4 pliki, a nazwa zipa to login.

---

## 2. Zasady pracy (dla nowej sesji Claude)
- **Git:** żadnych akcji, wolno tylko podglądać. Gałąź to `feature/path-generator`.
- **Budowanie i testy:** Claude nie buduje i nie uruchamia programu. Kompiluje i testuje użytkownik: VS2026, a potem symulator lab1. Python do analiz jest dozwolony.
- **lab1:** zostaje bez zmian.
- **Komentarze w kodzie:** tylko potrzebne, krótkie, po polsku, bez polskich znaków.
- **Metody:** najprostsze, które działają i dają się łatwo wytłumaczyć. Żadnych dodatków „na zapas” (podglądy, raporty, nieużywane funkcje).
- **Tempo:** małe kroki.
  1. Powiedzieć, od czego zaczynam.
  2. Poprawić.
  3. Użytkownik testuje.
  4. Dopiero wtedy następny krok.

  Jeśli coś jest niejasne, najpierw zapytać.
- **Po każdym etapie** wyjaśnić:
  - co zostało zrobione i po co;
  - jaką metodą, z dokładnym opisem;
  - które pliki zmienione, dodane albo usunięte.
- **Najważniejsze przy ścieżkach:** nigdy nie jechać pionowo w dół w materiał (90°), ani frezem płaskim, ani kulistym. Prawie pionowo jest dozwolone. Do tego nie frezować częścią nieskrawającą i nie wchodzić za głęboko w podstawkę.
- **Aktualność plików:** użytkownik sam edytuje pliki między turami, więc przed każdą zmianą trzeba przeczytać aktualną wersję.

---

## 3. Struktura kodu

Folder: `CAD/src/paths/`

| Plik | Zawartość |
|---|---|
| `Machine.h` | `P3` oraz `Machine` (wymiary, `toMachine`, `dirToMachine`) |
| `HeightMap.h/.cpp` | mapa wysokości, `ballTipZ`, `flatTipZ`, `centerModel`, `maxDerivatives`, `mergeMaps` |
| `PathWriter.h/.cpp` | lista punktów i zapis w formacie z 1.pdf |
| `BallPath.h/.cpp` | „kierowca” kulki: wjazd z boku, przejazdy nad modelem, uniesienie na końcu |
| `OffsetPiece.h/.cpp` | kawałek powierzchni odsuniętej: ścianka albo rurka wokół krawędzi |
| `PathGenerator.h` | `flatR`, `nearModel` (w całości) i deklaracje funkcji ścieżek z opisami |
| `PathGenerator.cpp` | `roughingK16`, `baseF10`, `contourF10`, `outwardSign`, `cornersK08`, `finishK08`, `generatePaths` |

Poza folderem `paths` generator korzysta z kodu z MG1:
- `Intersection.h/.cpp`: funkcja `findIntersectionNear`;
- `ParametricSurface.h/.cpp`: powierzchnie Béziera;
- `UI.cpp`: przycisk, który woła `paths::generatePaths`.

Projekt Visual Studio to `CAD/CAD.vcxproj` razem z plikiem `.filters`.

Pliki z `src/paths` dzielą się na dwa okresy:
- **Commit „stage 1,2,3,4,5”:** `Machine.h`, `HeightMap`, `PathWriter` oraz K16 i F10 w `PathGenerator`.
- **Później, jeszcze bez commita:** wszystko, co opisują części 0–7.

---

## 4. Plan tłumaczenia: części 0–7

Etapy ze starego planu:
- **Etap 3:** podstawa modułu, czyli mapa i zapis plików.
- **Etap 4:** K16.
- **Etap 5:** podstawka i obwiednia F10.

Te trzy etapy były już wyjaśnione wcześniej; krótkie przypomnienie jest w [dodatku](#16-dodatek-przypomnienie-etapów-35). Etap 6 (K08) i etap 7 (dawniej K01, teraz krzywe przecięć kulką K08) to części 1–7.

| # | Część | Gdzie | Długość | Trudność |
|---|---|---|---|---|
| 0 | Zmiany w etapach 3–5 + dokładna obwiednia F10 | `Machine.h`, `HeightMap.cpp`, `PathGenerator.h`, `PathGenerator.cpp:72` | krótka (~30 linii) + obwiednia (~75 linii) | łatwa, obwiednia średnia |
| 1 | Przejazdy kulki: `BallPath` | `BallPath.h/.cpp` | krótka (~40 linii) | łatwa |
| 2 | K08 po parametryzacji: `outwardSign` + `finishK08` | `PathGenerator.cpp:149`, `:256` | średnia (~65 linii) | średnia+ |
| 3 | Obrót kulki wokół ostrej krawędzi | `PathGenerator.cpp:311` | krótka (~15 linii) | średnia |
| 4 | Idea krzywych przecięć + `OffsetPiece` | `OffsetPiece.h/.cpp` | średnia (~40 linii) | **trudna** |
| 5 | Budowa kawałków odsuniętych płatów | `PathGenerator.cpp:170` | średnia (~30 linii) | średnia+ |
| 6 | Szukanie krzywych i filtrowanie punktów | `PathGenerator.cpp:205` | średnia (~30 linii) | **trudna** |
| 7 | Kolejność odcinków + `generatePaths` | `PathGenerator.cpp:237`, `:338` | krótka (~35 linii) | łatwa |

Najtrudniejsze są części 4 i 6. Część 4 to głównie geometria: dlaczego przy płatach C0 potrzebne są rurki wokół krawędzi. Część 6 opiera się na algorytmie przecięć z MG1.

---

## Część 0: zmiany w etapach 3–5

| # | Zmiana | Plik | Po co |
|---|---|---|---|
| 1 | `safeZ` i `dirToMachine` | `Machine.h` | bezpieczna wysokość; obracanie normalnych |
| 2 | `maxDerivatives` jako osobna funkcja | `HeightMap.cpp` | potrzebuje jej też K08 |
| 3 | osobne mapy płatów i `mergeMaps` | `HeightMap.cpp`, `generatePaths` | K08 potrzebuje mapy „modelu bez danego płatu” |
| 4 | `ballTipZ` liczy do najbliższego punktu kratki | `HeightMap.cpp` | poprawka wcięcia K08 |
| 5 | F10 w dwóch plikach | `PathGenerator.h/.cpp` | układ plików jak w przykładzie z samolotem |
| 6 | dokładna obwiednia F10 (2026-12-04) | `PathGenerator.h/.cpp` | obwiednia według krzywej przecięcia z podstawką; znika uskok przy podstawie modelu |

K16 się nie zmienił.

### 1. `Machine.h`: `safeZ` i `dirToMachine`

**`safeZ = 70`.** Tę zmianę zrobił użytkownik (wcześniej było 66). Klocek ma 50 mm wysokości, więc 70 to 20 mm nad nim. Na tej wysokości zaczyna się i kończy każdy plik.

**`dirToMachine`** to funkcja obok `toMachine`:

```cpp
P3 toMachine(const pmath::Vec3& p) const {          // PUNKT
    return { scale * p.x + offX, -scale * p.z + offY, baseZ + scale * p.y };
}
P3 dirToMachine(const pmath::Vec3& d) const {       // KIERUNEK
    return { d.x, -d.z, d.y };
}
```

**Dlaczego potrzebne są dwie funkcje:** punkt i kierunek przelicza się inaczej.
- **Punkt** (miejsce na modelu) wymaga trzech operacji:
  - zamiany osi (x, y, z) → (x, −z, y);
  - zamiany cm na mm (× 10);
  - przesunięcia na środek klocka i na podstawkę (+offX, +offY, +15).
- **Kierunek** (np. normalna, czyli strzałka „w którą stronę”) wymaga tylko zamiany osi.
  - Strzałka nie ma położenia, więc się jej nie przesuwa.
  - Ma długość 1, więc się jej nie skaluje.

**Co by się stało, gdyby normalną liczyć jak punkt:**
- Po pomnożeniu przez 10 normalna miałaby długość 10, więc „punkt + r · normalna” odsunąłby kulkę o 40 mm zamiast o 4 mm.
- Po dodaniu offX i offY strzałka wskazywałaby w przypadkowym kierunku.

**Przykład:** normalna (0, 1, 0) to „w górę” w modelu, gdzie górą jest Y. `dirToMachine` zamienia ją na (0, 0, 1), czyli „w górę” we frezarce, gdzie górą jest Z.

**Gdzie się jej używa:**
- w K08, do kierunku odsunięcia środka kulki;
- w `outwardSign`, do sprawdzenia, czy normalna patrzy w górę;
- w krzywych przecięć, do sprawdzenia, czy ścianka jest spodem.

### 2. `maxDerivatives`: tylko wydzielenie

```cpp
void maxDerivatives(const ParametricSurface* s, double& maxDu, double& maxDv) {
    maxDu = maxDv = 0.0;
    for (int a = 0; a <= 32; ++a)
        for (int b = 0; b <= 32; ++b) {
            maxDu = std::max(maxDu, (double)s->du(a / 32.0, b / 32.0).length());
            maxDv = std::max(maxDv, (double)s->dv(a / 32.0, b / 32.0).length());
        }
}
```

To ten sam kod, który wcześniej siedział w środku `build`.
- Sprawdzam długości pochodnych w 33 × 33 punktach (u, v) i biorę największe.
- Wynik to szacunek, jak szybko punkt najszybciej biegnie po płacie, gdy zmieniamy u albo v.

Funkcja jest wydzielona, bo K08 też jej potrzebuje: do liczby punktów na linii (co 0,5 mm) i do rozpoznania punktu zdegenerowanego (pochodna prawie zerowa).

**Przypomnienie z etapu 3:** długość pochodnej to „prędkość”, z jaką punkt biegnie po powierzchni.
- Przy `nu` próbkach sąsiednie leżą ok. |du| · 10 / nu mm od siebie.
- Żeby było to najwyżej 0,25 mm, potrzeba nu ≥ |du| · 10 / 0,25.

### 3. Osobne mapy płatów i `mergeMaps`

**Wcześniej** była jedna mapa całego modelu. **Teraz** w `generatePaths` każdy płat ma własną mapę, a mapę całego modelu się z nich skleja:

```cpp
std::vector<HeightMap> maps(surfaces.size());
for (size_t k = 0; k < surfaces.size(); ++k) maps[k].build({ surfaces[k] }, m); // mapa samego płatu k
HeightMap hm = mergeMaps(maps, -1);                                              // mapa całego modelu
```

**Po co:**
1. K08 jedzie kulką po jednym płacie, np. po kadłubie.
2. Kulkę trzeba podnieść tam, gdzie zahaczyłaby o **inny** płat: maszt, dziób albo żagiel.
3. Nie wolno jej jednak podnosić przez **sam kadłub**, bo właśnie po nim ma jechać.
4. Gdyby podnosić z mapy całego modelu, kadłub podnosiłby kulkę sam nad sobą. Mapa jest zgrubna (kratki 0,5 mm), a do podnoszenia używamy kulki większej o 0,5 mm. Kulka wisiałaby więc trochę nad kadłubem i zostawiała materiał.

Dlatego dla kadłuba biorę mapę „model bez kadłuba”. Krzywe przecięć potrzebują mapy „model bez dwóch płatów”, które kulka akurat dotyka.

```cpp
HeightMap mergeMaps(const std::vector<HeightMap>& maps, int skipA, int skipB) {
    HeightMap out = maps[0];                                // 1
    std::fill(out.h.begin(), out.h.end(), out.baseZ);       // 2
    for (size_t k = 0; k < maps.size(); ++k)                // 3
        if ((int)k != skipA && (int)k != skipB)
            for (size_t i = 0; i < out.h.size(); ++i)
                out.h[i] = std::max(out.h[i], maps[k].h[i]); // 4
    return out;
}
```

1. **Kopia pierwszej mapy.** To tylko sposób na mapę o tym samym rozmiarze, kratce i położeniu (`n`, `cell`, `minXY`, `baseZ`).
2. **Wyzerowanie** wszystkich kratek do wysokości podstawki (15), czyli „pusty klocek”.
3. **Pętla po mapach płatów**, z pominięciem `skipA` i `skipB`.
4. **Maksimum w każdej kratce.** Kratka pamięta najwyższy punkt modelu nad sobą, więc dla kilku płatów bierzemy największą z ich wysokości.

**Przykład:** w jednej kratce kadłub ma 30,2 mm, a maszt 33,5 mm.
- Mapa całego modelu: 33,5.
- Mapa bez masztu: 30,2.
- Mapa bez kadłuba i masztu: 15, czyli sama podstawka.

**Wywołania:**
- `mergeMaps(maps, -1)`: cały model, bo −1 nie jest numerem żadnego płatu;
- `mergeMaps(maps, s)`: model bez płatu `s` (drugi parametr ma domyślnie −1);
- `mergeMaps(maps, A, B)`: model bez dwóch płatów.

Mapa całego modelu `hm` jest dokładnie taka jak dawniej. Maksimum z map płatów to to samo, co jedna mapa ze wszystkich płatów naraz. K16 i F10 widzą więc ten sam model.

### 4. `ballTipZ`: odległość do najbliższego punktu kratki

**Przypomnienie, co robi `ballTipZ`:** dla każdej kratki pod kulką liczy, jak wysoko musi być czubek, żeby kulka tylko dotykała wysokości `h` tej kratki:

  czubek = h − (r − √(r² − d²))

Tu d to odległość w poziomie od osi kulki do punktu. Wynikiem jest maksimum po wszystkich kratkach.

**Problem.** Kratka pamięta tylko **wysokość** najwyższego punktu, a nie **miejsce**, w którym on leży.
- Stary kod zakładał, że ten punkt leży na środku kratki.
- Jeśli naprawdę leży przy brzegu bliżej kulki, prawdziwe d jest mniejsze i kulka musi stać wyżej.
- Stary kod stawiał ją więc za nisko i powstawało wcięcie, do 0,05 mm, najmocniej na ostrzu dziobu.

```
        kratka 0,5 mm
     |------ * -----X|               | oś kulki
            środek   najwyższy punkt (np. ostrze dziobu)
     stary kod mierzył d od *, a punkt X jest bliżej kulki
```

**Poprawka:** zakładam najgorszy przypadek, czyli że najwyższy punkt leży tam, gdzie kratka jest **najbliżej osi kulki**. Wtedy d nigdy nie wyjdzie za duże, więc kulka nigdy nie stanie za nisko.

```cpp
// odleglosc do najblizszego punktu kratki
double dx = std::max(0.0, std::abs(center(i) - x) - 0.5 * cell);
double dy = std::max(0.0, std::abs(center(j) - y) - 0.5 * cell);
double d2 = dx * dx + dy * dy;
```

Krok po kroku dla osi X:
- `std::abs(center(i) - x)` to odległość od osi kulki do **środka** kratki.
- `- 0.5 * cell`, czyli minus 0,25 mm, daje odległość do **bliższego brzegu** kratki.
- `std::max(0.0, ...)` obsługuje przypadek, gdy oś kulki leży nad tą kolumną kratek. Najbliższy punkt jest wtedy na wysokości osi, więc odległość w X wynosi 0.

Dla osi Y jest tak samo.

**Przykład.** Kulka ma r = 4,5 mm, a środek kratki leży 2,75 mm od osi (w X).

| | d | o ile czubek jest niżej niż h | czubek |
|---|---|---|---|
| stary kod | 2,75 | 4,5 − √(4,5² − 2,75²) = 0,938 | h − 0,938 |
| nowy kod | 2,50 | 4,5 − √(4,5² − 2,50²) = 0,758 | h − 0,758 |

Kulka stoi o 0,18 mm wyżej.

**Skutki:**
- **K08:** wcięć głębszych niż 0,01 mm już nie ma; wcześniej dochodziły do 0,05 mm.
- **Koszt:** przy stromych ścianach innych płatów kulka jest podnoszona bardziej, bo na stromej ścianie 0,25 mm w bok to kilka milimetrów w pionie. Przy stykach płatów zostaje więc trochę więcej materiału: ponad 0,5 mm na 1,2 mm², najwyżej 0,84 mm.
- **K16:** jedzie najwyżej kilka dziesiątych milimetra wyżej, co przy naddatku 1 mm nie ma znaczenia.
- **`flatTipZ` (grzebień F10) bez zmian.** Grzebień sprawdza model z zapasem 0,75 mm (`flatR + 0.75`). Liczenie od środka kratki myli się najwyżej o pół jej przekątnej, czyli ok. 0,35 mm, więc ten zapas to pokrywa.

### 5. F10 w dwóch plikach

**Wcześniej** jedna funkcja `flatF10` robiła po kolei start, grzebień i kontur, a wynik szedł do jednego pliku `2.f10`. **Teraz** kod wygląda tak:

```cpp
// PathGenerator.h
const double flatR = 5.0; // promien F10

// czy F10 wchodzi w model
inline bool nearModel(const HeightMap& hm, const Machine& m, double x, double y) {
    return hm.flatTipZ(x, y, flatR + 0.75) > m.baseZ + 1e-6;
}
```

- **`nearModel`** odpowiada na pytanie: czy frez F10 postawiony na podstawce w (x, y) wchodzi w model (z zapasem 0,75 mm)? Wcześniej była to lambda w `flatF10`. Przy rozdzieleniu plików potrzebowały jej dwie funkcje, więc stała się krótką funkcją w nagłówku. Od zmiany obwiedni (punkt 6) używa jej już tylko grzebień.
- **`baseF10`:** start (0, 0, 70) i grzebień, zapis do `2.f10`.
- **`contourF10`:** start (0, 0, 70) i obwiednia, zapis do `3.f10`. Przy rozdzieleniu plików był to jeszcze stary kontur po kratkach mapy. Obecną, dokładną wersję opisuje punkt 6.
- **`generatePaths`** zapisuje teraz `1.k16`, `2.f10`, `3.f10` i `4.k08`.

### 6. Dokładna obwiednia F10 (`contourF10`, `PathGenerator.cpp:72`)

**Co było źle.** Stara obwiednia jechała po brzegu kratek mapy, w których `nearModel` mówił „frez wchodzi w model” (kontur Moore'a).
- Przez kratki 0,5 mm i zapas 0,75 mm oś freza była 5,25–6,5 mm od modelu, a nie 5 mm.
- Przy samym modelu zostawał więc na podstawce pasek materiału szerokości 0,5–1,5 mm i wysokości zwykle 1–2 mm.
- K08 go nie zbierał: kulka r = 4 nie wchodzi w ostry kąt ściana–podstawka.
- W lab1 było to widać jako uskok przy podstawie kadłuba (test użytkownika 2026-12-04). Krawędź była też schodkowa, bo szła po kratkach.

**Idea.** 2.pdf mówi, że obwiednia ma iść „według krzywej przecięcia obiektu z podstawką”.
- Model to płaskorzeźba: każdy płat ma płaski spód na Z 15. Krzywa przecięcia z podstawką to po prostu **obrys spodu modelu**.
- Oś freza ma jechać **dokładnie w odległości R = 5 od tej krzywej**. Wtedy bok freza dotyka modelu przy samej podstawce i nie zostaje żaden pasek.
- Obrazowo: frez toczy się wokół modelu jak moneta obtaczana wokół drugiej monety, cały czas jej dotykając.

```
   widok z góry, Z = 15

            ________________
           /                \          o   oś freza
          |   obrys spodu    |<--R-->  o   zawsze R od najbliższego
          |     modelu       |         o   punktu obrysu
           \________________/
                   ^
                   R
                   o  p0 (start, pod najniższym punktem)
```

**Krok 1: punkty obrysu.** Najpierw zbieram punkty modelu, które leżą na podstawce.

```cpp
std::map<std::pair<int, int>, std::vector<P3>> grid;
P3 low{ 0.0, 1e30, 0.0 };
for (size_t s = 0; s < surfaces.size(); ++s) {
    double maxDu, maxDv;
    maxDerivatives(surfaces[s], maxDu, maxDv);
    const int pu = patchesU[s], pv = patchesV[s];
    const int nu = (int)std::ceil(maxDu * m.scale / pu / 0.25), nv = (int)std::ceil(maxDv * m.scale / pv / 0.25);
    for (int i = 0; i < pu; ++i) // osobno kazdy plat Beziera
        for (int a = 0; a <= nu; ++a)
            for (int j = 0; j < pv; ++j)
                for (int b = 0; b <= nv; ++b) {
                    P3 p = m.toMachine(surfaces[s]->eval((i + (double)a / nu) / pu, (j + (double)b / nv) / pv));
                    if (p.z > z + 1e-3) continue;
                    grid[{ (int)std::floor(p.x), (int)std::floor(p.y) }].push_back(p);
                    if (p.y < low.y) low = p;
                }
}
```

- **Próbkowanie** jest takie jak w mapie wysokości (`maxDerivatives`): sąsiednie punkty leżą najwyżej 0,25 mm od siebie.
- **Każdy płat Béziera osobno, razem z brzegami** (a = 0…nu, b = 0…nv). Brzegi płatów Béziera to właśnie krawędzie spodu (np. styk spód–burta przy v = 0,25), więc punkty wypadają dokładnie na krawędzi, a nie obok niej.
- **Na podstawce** to Z ≤ 15,001. Biorę cały spód, a nie tylko jego brzeg. Nie trzeba go wydzielać, bo dla freza stojącego na zewnątrz najbliższy punkt spodu i tak leży na brzegu.
- **Kubełki 1 mm** (`grid`): klucz to (floor x, floor y). Szukając najbliższego punktu, przeglądam tylko kilka kubełków wokół freza, a nie wszystkie punkty.
- **`low`:** punkt o najmniejszym Y, potrzebny do startu.

**Krok 2: dwie pomocnicze lambdy.**
- **`nearest(p)`:** najbliższy (w XY) punkt obrysu. Przegląda kubełki w kwadracie ±(R + 1,5) mm wokół p. To wystarcza, bo frez zawsze stoi ok. R od modelu.
- **`onEnvelope(c)`:** przesuwa punkt c wzdłuż prostej od najbliższego punktu q tak, żeby |c − q| = R + 0,01.
  - Po przesunięciu najbliższy może być już inny punkt, więc powtarzam to 3 razy.
  - 0,01 mm zapasu chroni przed wcięciem przez zaokrąglenia (plik ma 3 miejsca po przecinku).

```
   q = najbliższy punkt obrysu
   c = punkt po kroku       c'= q + (R + 0.01) * (c - q) / |c - q|

   obrys ----*q------------
              \
               \  R + 0.01
                \
                 c'    (c leżał bliżej albo dalej na tej samej prostej)
```

**Krok 3: obchodzenie modelu.**

```cpp
const P3 p0{ low.x, low.y - R, z };
w.add(p0.x, -edge, m.safeZ);
w.add(p0.x, -edge, z);
w.add(p0.x, p0.y, z);
P3 p = p0;
double len = 0.0;
for (int it = 0; it < 20000; ++it) {
    P3 q = nearest(p);
    double d = std::hypot(p.x - q.x, p.y - q.y);
    // krok wzdluz stycznej
    P3 c = onEnvelope({ p.x - step * (p.y - q.y) / d, p.y + step * (p.x - q.x) / d, z });
    len += std::hypot(c.x - p.x, c.y - p.y);
    p = c;
    w.add(p.x, p.y, z);
    if (len > 10.0 && std::hypot(p.x - p0.x, p.y - p0.y) < step) break; // obwiednia zamknieta
}
w.add(p0.x, p0.y, z);
w.add(p0.x, -edge, z);
w.add(p0.x, -edge, m.safeZ);
```

1. **Start p0:** R pod najniższym punktem modelu. Tam frez na pewno stoi poza modelem i go dotyka.
2. **Kierunek od modelu:** n = (p − q) / d, gdzie q = `nearest(p)`.
3. **Kierunek jazdy:** t = (−n.y, n.x), czyli n obrócone o 90° w lewo. Model jest zawsze po lewej, a frez obchodzi go przeciwnie do ruchu wskazówek zegara. Na starcie n = (0, −1), więc t = (1, 0): frez rusza w prawo pod modelem.
4. **Krok:** c = p + 0,5 · t, a potem `onEnvelope(c)`, czyli powrót na odległość R. Dalej to nowe p.
5. **Koniec:** gdy po ponad 10 mm drogi frez jest bliżej niż 0,5 mm od startu. Te 10 mm są po to, żeby pętla nie skończyła się zaraz po wyjeździe ze startu. Limit 20 000 kroków (10 m) to tylko zabezpieczenie.

**Co się dzieje na narożach obrysu:**
- **Naroże wypukłe:** najbliższy punkt q stoi w miejscu, a kierunek n się obraca. Frez obtacza się po łuku o promieniu R wokół naroża.
- **Kąt wklęsły:** frez R = 5 się w nim nie mieści. Dotyka obu ścian kąta i przechodzi dalej. Materiał w głębi kąta zostaje, ale żaden frez płaski R = 5 go nie zbierze.

**Krok 4: wjazd i wyjazd** są takie jak w starej wersji:
- (p0.x, −82, 70), zjazd na 15 poza klockiem, poziomo do p0;
- po obiegu powrót do p0, tą samą drogą do (p0.x, −82, 15) i w górę na 70.

Nad klockiem frez jedzie tylko poziomo na Z 15, więc nie ma ruchu w dół w materiał.

**Co się nie zmieniło:** grzebień `2.f10` (dalej `nearModel` z zapasem 0,75), K16 i K08. Grzebień zatrzymuje się, zanim frez z zapasem 0,75 mm dotknąłby modelu, a obwiednia zbiera pas 0–10 mm od modelu (średnica freza). Pasy się więc nakładają. Symulacja w Pythonie potwierdza, że dalej niż 1,5 mm od modelu nic nie zostaje.

**Wynik:** `3.f10` ma 921 linii, sama obwiednia ok. 455 mm. Sprawdzenia są w [sekcji 13](#13-wyniki-sprawdzeń).

---

## Część 1: BallPath, czyli przejazdy kulki

Kod: `BallPath.h` (pola, deklaracje) i `BallPath.cpp` (ciała funkcji).

### Po co
Ścieżka K08 to nie jedna linia, tylko setki kawałków:
- linie na każdej ściance każdego płatu;
- przerwy w liniach, gdzie punkty są pomijane (np. spód);
- na końcu kilkadziesiąt odcinków krzywych przecięć.

Między kawałkami kulka musi przejechać z końca jednego na początek następnego.

| Sposób | Problem |
|---|---|
| prosto z punktu A do B | po drodze może przeciąć model, np. maszt stojący między A i B |
| w górę na `safeZ`, nad B, w dół | zjazd pionowo w dół (zakazany) i ogromna strata czasu przy setkach kawałków |
| **po modelu, „przyklejony” do niego** | brak problemu, ten sposób wybrałem |

`BallPath` to mały „kierowca” kulki. Pamięta, gdzie kulka jest, i umie dojechać do następnego punktu prosto albo przejazdem nad modelem. To struktura, a nie funkcja, bo musi pamiętać stan między wywołaniami: ostatni punkt i to, czy już wjechała na klocek.

### Pola

```cpp
struct BallPath {
    const HeightMap& all; // mapa calego modelu
    const Machine& m;
    double big;           // wieksza kulka, ten sam czubek - zapas na niedokladnosc mapy
    double edge;          // kulka calkiem poza klockiem
    PathWriter w;         // zapisywane punkty
    P3 last;              // gdzie jest teraz czubek kulki
    bool started = false; // czy byl juz wjazd na klocek
    ...
};
```

- **`all`:** mapa całego modelu. Przy przejeździe kulka nie obrabia żadnego konkretnego płatu, więc omija wszystkie.
- **`big = r + 0.5`**, czyli 4,5 mm dla K08. Kulkę opuszczam na mapę tak, jakby była o 0,5 mm większa, ale z tym samym czubkiem. Większa kulka zahacza o model wcześniej, więc staje trochę wyżej. To zapas na zgrubną mapę i przy przejazdach kulka nie rysuje modelu.
- **`edge = 75 + r + 2`**, czyli 81 mm. Przy |y| = 81 kulka o promieniu 4 jest całkiem poza klockiem, z 2 mm zapasu (75 + 4 = 79 < 81).
- **`last`:** ostatni dodany punkt, czyli aktualne położenie czubka.

### Konstruktor: punkt startowy

```cpp
BallPath::BallPath(const HeightMap& all, const Machine& m, double r)
    : all(all), m(m), big(r + 0.5), edge(0.5 * m.blockSize + r + 2.0) {
    w.add(0.0, 0.0, m.safeZ);   // (0, 0, 70) - start nad srodkiem klocka
}
```

### `moveTo(p, jump)`: dojazd do następnego punktu
`p` to następne położenie czubka. `jump` mówi, jak tam dojechać:
- **`jump = false`:** prosto. To kolejny punkt tej samej linii, 0,5 mm dalej, więc oba punkty są już poprawnymi położeniami kulki.
- **`jump = true`:** przejazd nad modelem. To początek nowego kawałka.

**Krok 1: pierwszy wjazd na klocek (tylko raz)**

```cpp
if (!started) { // wjazd z boku: zjazd poza klockiem
    w.add(p.x, -edge, m.safeZ);          // nad miejscem przed klockiem, na 70
    last = { p.x, -edge, m.baseZ };      // zjazd na 15, ale poza klockiem
    w.add(last.x, last.y, last.z);
    started = true;
    jump = true;                         // dalej: przejazd od brzegu do p
}
```

Przy pierwszym punkcie ścieżki kulka:
1. jedzie na wysokości 70 nad miejsce (p.x, −81), czyli przed przednią krawędzią klocka;
2. zjeżdża pionowo na 15, ale **poza klockiem**, 2 mm od niego, gdzie nie ma materiału. To jedyny ruch pionowo w dół w `4.k08` (linia 3);
3. przejazdem (`jump = true`) wjeżdża w klocek z boku i dojeżdża do pierwszego punktu.

```
  70 ─────────┐                          widok z boku
              │ zjazd poza klockiem
  15          └──── przejazd ──→ ╱╲ model
              ↑                ┌────────────
           y = −81           y = −75 (krawędź klocka)
```

**Krok 2: przejazd nad modelem (gdy `jump`)**

```cpp
if (jump) {
    int k = (int)std::ceil(std::hypot(p.x - last.x, p.y - last.y) / 0.5);   // ile krokow co 0,5 mm
    for (int i = 1; i < k; ++i) {
        double t = (double)i / k;                                             // 0 < t < 1
        double x = last.x + t * (p.x - last.x), y = last.y + t * (p.y - last.y);
        w.add(x, y, std::max(last.z + t * (p.z - last.z), all.ballTipZ(x, y, big)));
    }
}
```

1. **`k`:** odległość w poziomie od `last` do `p` dzielę na kroki nie dłuższe niż 0,5 mm (`hypot` to √(dx² + dy²)).
2. **`x`, `y`:** punkty pośrednie leżą na prostej od `last` do `p`, patrząc z góry.
3. **`z`:** wyższa z dwóch wartości:
   - `last.z + t · (p.z − last.z)`, czyli wysokość na prostej od `last` do `p` (równe wznoszenie albo opadanie);
   - `all.ballTipZ(x, y, big)`, czyli kulka opuszczona na mapę całego modelu, najniżej jak się da bez wchodzenia w model.

   Razem znaczy to: „jedź prosto, chyba że po drodze jest model; wtedy przejedź tuż nad nim”.

**Przykład:** kulka kończy linię na kadłubie w (0, 10, 30), a następny kawałek zaczyna się w (0, 20, 30). Pomiędzy, przy y ≈ 15, stoi maszt i kulka musi tam być na wysokości 34.
- Odległość to 10 mm, więc k = 20, czyli 19 punktów pośrednich.
- Prosta daje wszędzie z = 30, a mapa przy maszcie ok. 34.
- Kulka wjeżdża więc na maszt, przejeżdża nad nim i zjeżdża po drugiej stronie.

```
           ╭──╮   ← kulka nad masztem (z mapy)
  ────────╯ ▓▓ ╰────────
  A (z=30)  ▓▓     B (z=30)
```

**Dlaczego co 0,5 mm:**
- W każdym kroku kulka przesuwa się w bok, więc ruch w dół nigdy nie jest pionowy.
- 0,5 mm to rozmiar kratki mapy, więc żadna kratka nie zostaje przeskoczona.

**Stromość.** Ostatni krok przed `p` może być stromy.
- Mapa trzyma kulkę wysoko do ostatniego punktu pośredniego, więc na zejście zostaje jej najwyżej 0,5 mm w bok.
- Stąd zjazdy do 86° na początkach krzywych przecięć.
- Ruch pionowy (90°) wymagałby, żeby `p` leżał dokładnie pod `last`. Sprawdziliśmy, że takiego ruchu nad klockiem nie ma.

**Naddatek po K16.** Przejazd jedzie po modelu, a nie po pozostałym materiale. Jeśli na modelu jest jeszcze naddatek po K16, kulka go zbiera. To zwykłe frezowanie kulką, nigdy niżej niż model.

**Krok 3: sam punkt**

```cpp
w.add(p.x, p.y, p.z);
last = p;
```

### `finish()`: koniec

```cpp
PathWriter BallPath::finish() {
    if (started) w.add(last.x, last.y, m.safeZ); // uniesienie
    return w;
}
```

Na końcu kulka jedzie pionowo w górę na 70. Ruch w górę jest dozwolony, zakaz dotyczy tylko ruchu w dół.

### Jak się tego używa
- **Linie po płatach:** na początku linii i po przerwie `moveTo(punkt, true)`, dla kolejnych punktów `moveTo(punkt, false)`.
- **Krzywe przecięć:** pierwszy punkt odcinka z `true`, reszta z `false`.
- **Na końcu:** `path.finish()` zwraca ścieżkę do zapisu w `4.k08`.

W zygzaku następna linia zaczyna się tuż obok końca poprzedniej (linie są co najwyżej 1 mm od siebie), więc większość przejazdów to 1–2 punkty pośrednie. Długie przejazdy nad modelem zdarzają się tylko między płatami i między odcinkami krzywych przecięć.

---

## Część 2: K08 po parametryzacji

Kod: `outwardSign` w `PathGenerator.cpp:149` oraz `finishK08` w `PathGenerator.cpp:256`, z wyjątkiem fragmentu z łukiem, który opisuje część 3.

### Idea z 2.pdf
Kulka o promieniu r dotyka powierzchni w punkcie P, w którym normalna zewnętrzna (długości 1) to n.
- **Środek kulki** leży wtedy w odległości r od P, wzdłuż normalnej: **C = P + r · n**.
- **Do pliku zapisujemy czubek kulki**, czyli najniższy punkt kulki: **T = C − (0, 0, r)**.
- **Przesuwając P po liniach parametryzacji** (u zmienia się, v stałe), środek kulki jedzie po powierzchni odsuniętej o r. To jest ścieżka.

```
            n ↑
              C        ← środek kulki: P + r·n
             (·)
          ───P───      ← powierzchnia, P = punkt styku
              T        ← czubek (C − r w pionie), to idzie do pliku
```

W płaskim miejscu (n w górę) czubek pokrywa się z P. Na pochyłości czubek leży niżej niż środek i obok punktu styku.

### Kierunek normalnej: `outwardSign`

```cpp
double outwardSign(const ParametricSurface* S, const Machine& m) {
    double topZ = -1e30, sgn = 1.0;
    for (int a = 0; a < 32; ++a)
        for (int b = 0; b < 32; ++b) {
            double u = (a + 0.5) / 32, v = (b + 0.5) / 32;
            P3 p = m.toMachine(S->eval(u, v));
            if (p.z > topZ) { topZ = p.z; sgn = m.dirToMachine(S->du(u, v).cross(S->dv(u, v))).z < 0 ? -1.0 : 1.0; }
        }
    return sgn;
}
```

- **Problem:** normalna liczona jako du × dv może wskazywać na zewnątrz bryły albo do środka. Zależy to od tego, w którą stronę biegną u i v. W naszym modelu kadłub ma ją skierowaną do środka. Gdyby jej nie odwrócić, kulka wjechałaby w kadłub.
- **Pomysł:** bryła leży na podstawce, więc w jej najwyższym punkcie normalna zewnętrzna na pewno patrzy w górę.
- **Kod:**
  1. sprawdzam 32 × 32 punkty (środki kratek siatki u, v);
  2. zapamiętuję najwyższy z nich;
  3. patrzę, czy du × dv w tym punkcie (po przeliczeniu na frezarkę) ma Z ujemne. Jeśli tak, zwracam −1 i wszystkie normalne tego płatu się odwraca; jeśli nie, zwracam +1.

### Dlaczego linie wzdłuż u i osobno dla każdej ścianki
- **Ostre krawędzie modelu leżą na granicach płatów Béziera.** Prawie wszystkie biegną wzdłuż u. Prowadzący wymaga, żeby przy ostrych krawędziach jechać wzdłuż nich, więc linie idą wzdłuż u.
- **„Ścianka” to jeden rząd płatów w kierunku v**, czyli v ∈ [j/pv, (j+1)/pv]. Na przykład kadłub (pv = 4) ma 4 ścianki: burtę, spód, burtę i pokład.
- **Każda ścianka ma swoje linie.** Pierwsza i ostatnia linia leżą **dokładnie na krawędziach ścianki**, każda z normalną swojej ścianki.
  - Przy krawędzi pokład–burta są więc dwie linie w tym samym miejscu: jedna z normalną pokładu, druga z normalną burty. Kulka dotyka krawędzi z obu stron i krawędź zostaje ostra.
  - Gdyby rozłożyć linie równo po całym v, żadna mogłaby nie trafić w krawędź. Przy krawędzi zostałby wtedy pasek materiału i krawędź by się stępiła.

**Po co `eps = 1e-4`:** program ustala płat dla danego u (i tak samo dla v) jako `floor(u · pu)`.
- Dla dokładnie u = 1/pu wychodzi już następny płat.
- Dlatego punkty brzegowe biorę minimalnie do środka ścianki: `(j + eps)/pv` oraz `(j + 1 − eps)/pv`. Wtedy normalna na pewno należy do tej ścianki.
- Na modelu to przesunięcie o ułamek mikrometra, więc nie ma znaczenia.

### Ile linii na ściankę

```cpp
double w = 0.0;
for (int a = 0; a <= 32; ++a)
    for (int b = 0; b <= 8; ++b)
        w = std::max(w, (double)S->dv(a / 32.0, (j + eps + (1.0 - 2.0 * eps) * b / 8) / pv).length());
int lines = std::max(1, (int)std::ceil(w * m.scale / pv / stepV));
```

1. **`w`:** największa długość dv na tej ściance, sprawdzana w 33 × 9 punktach. To „prędkość” w poprzek ścianki.
2. **Szerokość ścianki w mm** to w przybliżeniu `w · 10 / pv`, bo ścianka zajmuje 1/pv zakresu v.
3. **`lines = ceil(szerokość / stepV)`** przy `stepV = 1 mm`. Sąsiednie linie są więc najwyżej 1 mm od siebie w najszerszym miejscu, a gdzie indziej bliżej.
4. **Linii jest `lines + 1`**, bo k idzie od 0 do `lines` i obie krawędzie są wliczone.

**Dlaczego 1 mm:** kulka r = 4 przy odstępie linii 1 mm zostawia grzbieciki wysokości 4 − √(4² − 0,5²) ≈ **0,031 mm**. To niewidoczne, a ścieżka nie jest „zbyt gęsta bez uzasadnienia”. Wychodzi 18,6 m, a przykład prowadzącego (samolot) ma 20,1 m.

### Punkty na linii

```cpp
const int nu = (int)std::ceil(maxDu * m.scale / (stepU * pu));
std::vector<double> us;
for (int i = 0; i < pu; ++i)
    for (int a = 0; a <= nu; ++a) us.push_back((i + eps + (1.0 - 2.0 * eps) * a / nu) / pu);
```

- **Odstęp:** w każdym płacie w kierunku u biorę nu + 1 punktów od jednego brzegu płatu do drugiego, co najwyżej co `stepU = 0.5 mm`. Wzór na nu jest taki jak w mapie wysokości (prędkość · 10 / odstęp), tylko liczony na jeden płat.
- **Kadłub (pu = 2):** lista ma dwa kawałki, u od ~0 do ~0,5 i od ~0,5 do ~1. Na załamaniu u = 0,5 są więc dwa punkty tuż obok siebie, każdy z normalną swojego płatu. Co się dzieje między nimi, opisuje część 3.

### Główna pętla

```cpp
BallPath path(all, m, r);
for (size_t s = 0; s < surfaces.size(); ++s) {
    HeightMap others = mergeMaps(maps, (int)s);   // model bez obrabianego platu
    ... maxDerivatives, outwardSign, tipAt, us ...
    bool fwd = true;                               // zygzak
    for (int j = 0; j < pv; ++j) {                 // scianki
        ... lines ...
        for (int k = 0; k <= lines; ++k) {         // linie scianki
            double v = (j + eps + (1.0 - 2.0 * eps) * k / lines) / pv;
            bool jump = true;                      // poczatek linii -> przejazd
            bool any = false;
            for (size_t a = 0; a < us.size(); ++a) {
                double u = us[fwd ? a : us.size() - 1 - a];
                pmath::Vec3 du = S->du(u, v), dv = S->dv(u, v);
                if (du.length() < 1e-3 * maxDu || dv.length() < 1e-3 * maxDv) { jump = true; continue; }
                P3 n = m.dirToMachine(du.cross(dv).normalize() * (float)sgn);
                if (n.z < -0.1) { jump = true; continue; } // spod - normalna w dol
                P3 p = m.toMachine(S->eval(u, v));
                ... (czesc 3: luk na ostrej krawedzi) ...
                path.moveTo(tipAt(p, n), jump);
                jump = false;
                any = true;
            }
            if (any) fwd = !fwd;
        }
    }
}
cornersK08(path, ...);    // czesci 4-7
return path.finish();
```

Po kolei:
1. **`others`:** mapa „modelu bez tego płatu” (część 0, punkt 3).
2. **Punkt zdegenerowany:** jeśli `du` albo `dv` jest prawie zerowe (poniżej 1/1000 maksimum), iloczyn wektorowy nie wyznacza normalnej. Punkt pomijam i ustawiam `jump = true`, więc następny dobry punkt dostanie przejazd.
3. **Normalna:** `du × dv`, znormalizowana, pomnożona przez `sgn` z `outwardSign` i przeliczona na frezarkę przez `dirToMachine`.
4. **Spód:** jeśli `n.z < -0.1`, normalna patrzy w dół, czyli to spód leżący na podstawce. Kulka musiałaby być pod podstawką, więc punkt pomijam z `jump = true`.
5. **`moveTo(tipAt(p, n), jump)`:** pierwszy punkt linii (i pierwszy po przerwie) idzie przejazdem nad modelem, a kolejne prosto (część 1).
6. **Zygzak:** po każdej linii, która miała choć jeden punkt (`any`), odwracam kierunek `fwd`. Następna linia zaczyna się więc tam, gdzie skończyła się poprzednia, a przejazd jest krótki.

### `tipAt`: czubek kulki i podniesienie

```cpp
auto tipAt = [&](const P3& p, const P3& n) {
    P3 c{ p.x + r * n.x, p.y + r * n.y, p.z + r * n.z - r };   // czubek = P + r*n - r w pionie
    c.z = std::max(c.z, others.ballTipZ(c.x, c.y, big));       // nad podstawka i innymi platami
    return c;
};
```

- **Pierwsza linijka** to wzór z 2.pdf: środek P + r · n, czubek o r niżej.
- **Druga linijka** to bezpiecznik: kulkę opuszczoną na mapę „modelu bez tego płatu” biorę wyżej, jeśli trzeba. Działa w dwóch sytuacjach.
  - **Przy podstawce.** Mapa zaczyna od wysokości podstawki (15), więc czubek nigdy nie zejdzie poniżej 15.
    - Przykład: u dołu burty normalna ma Z ≈ 0,14, więc czubek wyszedłby na 15 + 4 · 0,14 − 4 ≈ 11,6, czyli w podstawce.
    - Po podniesieniu na 15 kulka jedzie po podstawce wzdłuż podnóża ściany.
  - **Przy innym płacie.** Np. przy linii kadłuba obok masztu kulka zahaczyłaby o maszt, więc idzie w górę, tuż nad niego.
    - Wtedy jednak nie dotyka już kadłuba i w kącie kadłub–maszt zostaje materiał.
    - Ten kąt wybierają krzywe przecięć (części 4–7).
- **`big = r + 0.5`:** ten sam zapas co w `BallPath`.

### Kolejność w pliku
Płaty są obrabiane w kolejności ze sceny:
1. kadłub (ok. linie 0–23000 pliku `4.k08`),
2. maszt (do ~28000),
3. dziób (do ~29600),
4. żagiel (do ~35900).

Potem w tym samym pliku idą krzywe przecięć (część 7), a na końcu `finish()`.

---

## Część 3: obrót kulki wokół ostrej krawędzi

Kod: `PathGenerator.cpp:311`, wewnątrz pętli z części 2.

### Problem
Na załamaniu kadłuba (u = 0,5, ok. 12°) dwa kolejne punkty linii leżą tuż obok siebie, ale mają różne normalne n₁ i n₂. Środki kulki to C₁ = P + r · n₁ i C₂ = P + r · n₂. Kulka jedzie między nimi **prosto**, a prosta (cięciwa) przechodzi bliżej krawędzi niż r, więc kulka ścina krawędź:

  ścięcie = r · (1 − cos(θ/2)) = 4 · (1 − cos 6°) ≈ **0,022 mm**

Wychodzi to samo, przed czym ostrzegał prowadzący (zaoblenie krawędzi), tylko w małej skali. Python pokazał w tym miejscu wcięcie 0,016 mm.

Linie muszą przecinać to załamanie: model ma ostre krawędzie w obu kierunkach (wzdłuż u i w poprzek), więc jednym kierunkiem linii nie da się ich ominąć.

### Rozwiązanie: kulka obraca się wokół krawędzi

```cpp
if (!jump) {
    double cosA = prevN.x * n.x + prevN.y * n.y + prevN.z * n.z;           // cos kata miedzy normalnymi
    int steps = (int)std::ceil(std::acos(std::min(1.0, cosA)) / 0.05);    // co 0.05 rad (~3 st)
    for (int i = 1; i < steps; ++i) {
        double t = (double)i / steps;
        P3 d{ prevN.x + t * (n.x - prevN.x), ... };                       // normalna posrednia
        double len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        P3 q{ prevP.x + t * (p.x - prevP.x), ... };                       // punkt posredni
        path.moveTo(tipAt(q, { d.x / len, d.y / len, d.z / len }), false);
    }
}
path.moveTo(tipAt(p, n), jump);
prevP = p;
prevN = n;
```

1. **Kąt** między poprzednią a obecną normalną to `acos(prevN · n)`. Funkcja `std::min(1.0, ...)` chroni przed wartością minimalnie większą od 1, która wynika z zaokrągleń.
2. **Liczba kroków:** `steps = ceil(kąt / 0.05 rad)`. Przy 12° = 0,209 rad wychodzi 5 kroków, czyli 4 punkty pośrednie.
3. **Punkt pośredni:**
   - normalna `d` to średnia ważona n₁ i n₂, znormalizowana do długości 1;
   - punkt `q` leży między poprzednim a obecnym punktem, ale oba są praktycznie w tym samym miejscu na krawędzi;
   - środek kulki q + r · d leży więc na łuku o promieniu r wokół krawędzi, czyli kulka **toczy się po krawędzi**, cały czas jej dotykając.
4. **Ścięcie po poprawce:** kąt jednego kroku to 2,4°, więc ścięcie wynosi 4 · (1 − cos 1,2°) ≈ 0,0009 mm, czyli nic.

**Kiedy to działa:**
- **Tylko w środku linii (`!jump`).** Na początku linii i po przerwie nie ma poprzedniego punktu.
- **Zawsze, gdy normalna skręca o więcej niż 0,05 rad między sąsiednimi punktami.** Na tym modelu to w praktyce tylko załamanie kadłuba. Na gładkiej, ale mocno wygiętej powierzchni (promień krzywizny poniżej ok. 10 mm) też dołożyłoby punkty, co tylko pomaga.

**Wynik:** w kadłubie przybyło 301 punktów, a symulacja w Pythonie nie pokazuje żadnego wcięcia ponad 0,01 mm. Krawędź zostaje ostra: linie przechodzą przez nią, ale jej nie ścinają.

---

## Część 4: idea krzywych przecięć i `OffsetPiece`

Kod: `OffsetPiece.h` i `OffsetPiece.cpp`. Krótki opis idei jest też w komentarzu nad `cornersK08` w `PathGenerator.h`.

### Po co drugi etap K08
2.pdf wymaga, żeby po liniach parametryzacji dodać etapy oparte o krzywe przecięć w miejscach, gdzie powierzchnie się przecinają. Jest też powód praktyczny.

- **Co robi 3a przy styku dwóch płatów,** np. kadłuba z masztem:
  - linia na kadłubie dochodzi do masztu, a `tipAt` podnosi kulkę, żeby nie weszła w maszt;
  - to podniesienie liczy się **z mapy i z kulką większą o 0,5 mm** (zapas);
  - kulka zatrzymuje się więc trochę przed masztem i nie wjeżdża w sam kąt;
  - linie na maszcie przy kadłubie zachowują się tak samo.
- **Skutek:** w kącie między płatami zostaje pasek materiału.
- **Co robi 3b:** krzywe przecięć są liczone **dokładnie z powierzchni, bez mapy**. Kulka wjeżdża w kąt i dotyka obu płatów naraz.

### Gdzie jest środek kulki w kącie
- **Kulka dotyka płatu A,** gdy jej środek leży w odległości r od A, czyli na powierzchni A **odsuniętej o r**.
- **Kulka dotyka naraz A i B,** gdy jej środek leży na obu odsuniętych powierzchniach, czyli na ich **przecięciu**. To przecięcie jest krzywą.
- **Tę krzywą liczy algorytm przecięć z MG1** (część 6). Do pliku idzie czubek: środek − (0, 0, r).

```
   przekrój przez kąt kadłub–maszt

        maszt │   ¦ ← maszt odsunięty o r
              │   ¦
              │   C  ← środek kulki = przecięcie odsunięć
              │   ¦· · · · · · · · ·  ← kadłub odsunięty o r
              └──────────────────────  kadłub
```

### Odsunięcie płatu C0: ścianki i rurki
- **Płat gładki:** odsunięcie to po prostu S(u, v) + r · n(u, v).
- **Płat C0:** na ostrej krawędzi normalna skacze z n₁ na n₂.
  - Ścianka 1 odsunięta o r kończy się w P + r · n₁, a ścianka 2 w P + r · n₂. Między nimi jest **dziura**.
  - Kulka przetaczająca się przez krawędź ma środek na **łuku o promieniu r wokół krawędzi**. Ten łuk ciągnięty wzdłuż krawędzi daje **rurkę**, która zatyka dziurę.

```
   przekrój przez wypukłą krawędź P

                 rurka (łuk r wokół P)
                    .-'''-.
   P + r·n1  ->  .'         '.  <-  P + r·n2
               .'      P      '.      odsunięte ścianki
             .'       / \       '.
                     /   \
         ścianka 1  /     \  ścianka 2
```

**Bez rurek** krzywa przecięcia z innym płatem urywałaby się przy każdej krawędzi. Przykład: kulka w kącie przy krawędzi pokładu dotyka samej krawędzi, a nie ścianki, więc jej środek leży właśnie na rurce.

### Dlaczego ważne jest, że każdy płat to bryła wypukła
- **Odległość od bryły:** dla bryły wypukłej punkt P + r · n (n na zewnątrz) leży w odległości **dokładnie r od całej bryły**, bo cała bryła jest pod płaszczyzną styczną w P. Tak samo punkty rurki leżą dokładnie r od krawędzi, a bryła jest po drugiej stronie.
- **Wniosek 1:** ścianki i rurki razem dają dokładnie zbiór punktów w odległości r od bryły, bez kawałków, które wchodzą w nią samą.
- **Wniosek 2:** kulka ze środkiem na takim kawałku nigdy nie wcina się we własny płat. Trzeba sprawdzić tylko pozostałe płaty i podstawkę (część 6).
- **Krawędzie wklęsłe:** przy takiej krawędzi odsunięte ścianki nachodziłyby na siebie i część z nich leżałaby bliżej niż r. W naszych bryłach takich krawędzi nie ma, a test wypukłości z części 5 jest zabezpieczeniem.

### `OffsetPiece`: jeden kawałek jako powierzchnia parametryczna
`OffsetPiece` dziedziczy po `ParametricSurface` z MG1. Dzięki temu algorytm przecięć z CAD-a przyjmuje go bez zmian. Parametry kawałka to (a, b) ∈ [0, 1]².

```cpp
pmath::Vec3 OffsetPiece::eval(double a, double b) const {
    if (kind == Face) {
        double u = u0 + (u1 - u0) * a, v = v0 + (v1 - v0) * b;
        return s.eval(u, v) + normal(u, v) * (float)r;
    }
    // krawedz: a wzdluz krawedzi, b przechodzi od normalnej jednej scianki do drugiej
    double u = kind == EdgeU ? u0 + (u1 - u0) * a : u0;
    double v = kind == EdgeV ? v0 + (v1 - v0) * a : v0;
    double eu = kind == EdgeV ? side : 0.0, ev = kind == EdgeU ? side : 0.0;
    pmath::Vec3 n = (normal(u - eu, v - ev) * (float)(1.0 - b) + normal(u + eu, v + ev) * (float)b).normalize();
    return s.eval(u, v) + n * (float)r;
}
```

| Rodzaj | Co to jest | Rola `a` | Rola `b` |
|---|---|---|---|
| `Face` | ścianka (jeden płat Béziera) odsunięta o r | u od u0 do u1 | v od v0 do v1 |
| `EdgeU` | rurka wokół krawędzi wzdłuż u (v = v0) | u wzdłuż krawędzi | od normalnej ścianki „przed” (v0 − side) do ścianki „za” (v0 + side) |
| `EdgeV` | rurka wokół krawędzi wzdłuż v (u = u0) | v wzdłuż krawędzi | jak wyżej, ale w kierunku u |

- **Normalna rurki:** `n` to średnia ważona dwóch normalnych, znormalizowana do długości 1. Przy b = 0 to normalna pierwszej ścianki, przy b = 1 drugiej, a pomiędzy obraca się po łuku. Punkt S + r · n leży więc zawsze dokładnie r od krawędzi. Kąt nie rośnie równo z b, ale do śledzenia przecięcia wystarczy gładka powierzchnia.
- **Przykład (kadłub, krawędź pokładu przy v0 = 0,75):** `a` biegnie wzdłuż krawędzi. Dla b = 0 jest normalna burty (v = 0,74999), dla b = 1 normalna pokładu (v = 0,75001), a dla b = 0,5 kierunek pośredni.
- **`side = 1e-5`:** na samej krawędzi `floor()` wybrałby normalną tylko jednej ścianki. Krok o 1e-5 w każdą stronę daje normalne obu.
- **Krawędź przy v = 0:** dla płatu zawiniętego w v punkt v − 1e-5 jest liczony jako 0,99999 (`ParametricSurface.cpp:124`), czyli w ostatniej ściance.
- **`r / m.scale`:** płaty są w jednostkach modelu (cm), więc odsunięcie to 4 / 10 = 0,4 cm. `toMachine` to obrót plus skala 10, więc daje to dokładnie 4 mm na frezarce.
- **`sgn`:** ten sam znak z `outwardSign` co w 3a. Liczony jest na frezarce, ale `toMachine` nie odbija lustrzanie, więc w modelu znak jest ten sam.
- **Prywatne `normal(u, v)`:** to `du × dv`, znormalizowane i pomnożone przez `sgn`.

### Pochodne liczone numerycznie

```cpp
pmath::Vec3 OffsetPiece::du(double a, double b) const {
    double a0 = std::max(a - h, 0.0), a1 = std::min(a + h, 1.0);
    return (eval(a1, b) - eval(a0, b)) * (float)(1.0 / (a1 - a0));
}
```

- **Po co pochodne:** algorytm przecięć potrzebuje `du` i `dv`, żeby liczyć normalne i robić kroki Newtona.
- **Czemu numerycznie:** dokładna pochodna odsunięcia wymaga pochodnej normalnej, czyli drugich pochodnych płatu. Iloraz różnicowy jest prostszy.
- **Wzór:** (eval(a + h) − eval(a − h)) / 2h, przy h = 1e-3.
- **Na brzegu jednostronnie:** przy a = 0 wychodzi (eval(0,001) − eval(0)) / 0,001, bo poza [0, 1] kawałek nie istnieje.
- **`wrapU()` i `wrapV()` zwracają false:** każdy kawałek to zwykły prostokąt (a, b), nawet jeśli płat jest zawinięty. Śledzenie przecięcia zatrzymuje się na jego brzegu (część 6).

**Uproszczenie:** w wierzchołkach, gdzie spotykają się dwie krawędzie (np. załamanie kadłuba z krawędzią pokładu), brakuje kawałka kuli. Zostaje tam mała dziura, w której krzywa może się na chwilę urwać.

---

## Część 5: budowa kawałków odsuniętych płatów

Kod: `PathGenerator.cpp:170–203`, początek `cornersK08`.

```cpp
const double step = 0.02; // krok po krzywej [cm] (0.2 mm)
const double eps = 1e-4;  // jak w finishK08
const double d = 1e-5;    // tuz obok krawedzi

struct Piece { int owner; std::unique_ptr<OffsetPiece> surf; std::vector<pmath::Vec3> grid; };
std::vector<Piece> pieces;
for (size_t s = 0; s < surfaces.size(); ++s) {
    const ParametricSurface* S = surfaces[s];
    const double sgn = outwardSign(S, m);
    const int pu = patchesU[s], pv = patchesV[s];
    auto n = [&](double u, double v) { return S->du(u, v).cross(S->dv(u, v)).normalize() * (float)sgn; };
    auto bottom = [&](int i, int j) { return m.dirToMachine(n((i + 0.5) / pu, (j + 0.5) / pv)).z < -0.1; };
    auto convex = [](const pmath::Vec3& n1, const pmath::Vec3& n2, const pmath::Vec3& into2) {
        return n1.dot(n2) < 0.9999f && n1.dot(into2) < 0.0f;
    };
    auto add = [&](OffsetPiece::Kind k, double u0, double u1, double v0, double v1) { ... };
    for (int i = 0; i < pu; ++i)
        for (int j = 0; j < pv; ++j) {
            if (bottom(i, j)) continue; // spod lezy na podstawce
            add(OffsetPiece::Face, (i + eps) / pu, (i + 1 - eps) / pu, (j + eps) / pv, (j + 1 - eps) / pv);
            double uc = (i + 0.5) / pu, vc = (j + 0.5) / pv, ui = (double)i / pu, vj = (double)j / pv;
            // krawedz wzdluz u miedzy scianka j-1 i j
            if ((S->wrapV() || j > 0) && !bottom(i, (j + pv - 1) % pv) && convex(n(uc, vj - d), n(uc, vj + d), S->dv(uc, vj + d)))
                add(OffsetPiece::EdgeU, (i + eps) / pu, (i + 1 - eps) / pu, vj, vj);
            // krawedz wzdluz v miedzy platem i-1 i i
            if (i > 0 && convex(n(ui - d, vc), n(ui + d, vc), S->du(ui + d, vc)))
                add(OffsetPiece::EdgeV, ui, ui, (j + eps) / pv, (j + 1 - eps) / pv);
        }
}
```

### `Piece`
- **`owner`:** numer płatu (kadłub 0, maszt 1, …). Służy do tego, żeby nie przecinać kawałków tego samego płatu i żeby zbudować mapę „reszty modelu”.
- **`surf`:** sam kawałek (`OffsetPiece`), trzymany w `unique_ptr`, bo algorytm przecięć dostaje referencję do niego.
- **`grid`:** 11 × 11 punktów kawałka (a, b = 0; 0,1; …; 1), w cm. Służy tylko do szybkiego szukania par kawałków blisko siebie (część 6).

```cpp
auto add = [&](OffsetPiece::Kind k, double u0, double u1, double v0, double v1) {
    Piece p{ (int)s, std::make_unique<OffsetPiece>(*S, sgn, r / m.scale, k, u0, u1, v0, v1), {} };
    for (int a = 0; a <= 10; ++a)
        for (int b = 0; b <= 10; ++b) p.grid.push_back(p.surf->eval(a / 10.0, b / 10.0));
    pieces.push_back(std::move(p));
};
```

### Spód: `bottom(i, j)`
- **Test:** normalna w środku płatu Béziera (i, j), przeliczona na frezarkę, ma Z < −0,1, czyli patrzy w dół. To ten sam próg co w 3a.
- **Dlaczego pomijam spód:** leży na podstawce, więc jego odsunięcie jest 4 mm pod nią i dałoby tylko punkty pod podstawką. Odrzuciłby je i tak filtr z części 6, ale tak jest szybciej i mniej par.
- **Z tego samego powodu** pomijam krawędź między ścianką a spodem (warunek `!bottom(...)` sąsiada). Ta krawędź leży na podstawce.

### Ścianka (`Face`)
Każdy płat Béziera, który nie jest spodem, daje jedną ściankę. Zakres u i v jest zwężony o `eps` z każdej strony, tak jak w 3a, żeby normalna należała do tej ścianki.

### Krawędź wzdłuż u (`EdgeU`), czyli między ścianką j − 1 i j, przy v = j/pv
1. **`S->wrapV() || j > 0`:** krawędź przy v = 0 (j = 0) istnieje tylko, gdy płat jest zawinięty w v. Wtedy poprzednia ścianka to ostatnia (pv − 1), stąd `(j + pv - 1) % pv`.
2. **`!bottom(i, poprzednia)`:** sąsiad nie jest spodem.
3. **`convex(...)`:** krawędź jest ostra i wypukła.

Zakres u jest ten sam co ścianki: od (i + eps)/pu do (i + 1 − eps)/pu. Rurka wzdłuż długiej krawędzi kadłuba składa się więc z dwóch kawałków, po jednym na płat w kierunku u.

### Krawędź wzdłuż v (`EdgeV`), czyli między płatem i − 1 i i, przy u = i/pu
- **`i > 0`:** w kierunku u żaden płat nie jest zawinięty, bo końce rur są otwarte.
- **W praktyce:** tylko kadłub ma pu = 2, więc to jedyne takie miejsce, załamanie przy u = 0,5. Rurka powstaje tam, jeśli test wypukłości przejdzie.

### Test wypukłości `convex(n1, n2, into2)`

```
   wypukła (dach)                 wklęsła (dolina)
        n1                             n1
        ↑                              ↑
  ──────P                        ──────P
         ╲  into2                       ╱  into2
          ╲                            ╱
   n1 · into2 < 0                 n1 · into2 > 0
```

- **`n1`, `n2`:** normalne tuż przed krawędzią i tuż za nią (±1e-5).
- **`into2`:** kierunek od krawędzi w głąb drugiej ścianki. To pochodna (`dv` albo `du`) tuż za krawędzią, w stronę rosnącego parametru.
- **`n1 · n2 < 0,9999`:** normalne różnią się o więcej niż ok. 0,8°, czyli krawędź jest naprawdę ostra. Na gładkim połączeniu rurka miałaby zerową szerokość (pochodna po b ≈ 0) i tylko psułaby śledzenie.
- **`n1 · into2 < 0`:** druga ścianka „ucieka w dół” od płaszczyzny pierwszej, czyli krawędź jest wypukła (dach). Przy wklęsłej (dolina) iloczyn byłby dodatni.

### Przykład: kadłub (pu = 2, pv = 4)
Ścianki to j = 0 burta, j = 1 spód, j = 2 burta, j = 3 pokład. Dla każdego i = 0, 1:
- **ścianki:** j = 0, 2, 3 (spód pominięty);
- **`EdgeU` przy j = 0:** krawędź pokład–burta (z zawinięcia: ścianka 3 i 0);
- **`EdgeU` przy j = 3:** krawędź burta–pokład (ścianka 2 i 3);
- **bez rurek** przy j = 1 (to spód) i j = 2 (sąsiad j = 1 to spód).

Dodatkowo przy i = 1 rurki `EdgeV` na załamaniu dla j = 0, 2, 3, jeśli test wypukłości przejdzie.

---

## Część 6: szukanie krzywych i filtrowanie punktów

Kod: `PathGenerator.cpp:205–235`, a algorytm przecięć w `Intersection.cpp` (z MG1).

```cpp
std::vector<std::vector<P3>> segs; // odcinki krzywych (czubek kulki)
for (size_t x = 0; x < pieces.size(); ++x)
    for (size_t y = x + 1; y < pieces.size(); ++y) {
        const Piece& A = pieces[x];
        const Piece& B = pieces[y];
        if (A.owner == B.owner) continue;
        double best = 1e30;
        pmath::Vec3 hint;
        for (const pmath::Vec3& p : A.grid)
            for (const pmath::Vec3& q : B.grid) {
                double dd = (p - q).length();
                if (dd < best) { best = dd; hint = (p + q) * 0.5f; }
            }
        if (best > 1.0) continue; // kawalki dalej niz 1 cm od siebie
        IntersectionResult res = findIntersectionNear(*A.surf, *B.surf, hint, 2000, step);
        if (!res.ok) continue;

        HeightMap others = mergeMaps(maps, A.owner, B.owner); // reszta modelu
        std::vector<P3> seg;
        auto flush = [&]() { if (seg.size() > 1) segs.push_back(seg); seg.clear(); };
        for (size_t k = 0; k < res.points.size(); ++k) {
            P3 c = m.toMachine(res.points[k]);
            c.z -= r; // czubek kulki
            if (k > 0 && (res.points[k] - res.points[k - 1]).length() > 3 * step) flush(); // przeskok
            if (c.z < m.baseZ || others.ballTipZ(c.x, c.y, r + 0.5) > c.z) { flush(); continue; }
            seg.push_back(c);
        }
        flush();
    }
```

### Krok 1: pary kawałków
- **Każdy kawałek z każdym** (x < y, żeby para nie liczyła się dwa razy), ale tylko z **różnych płatów** (`owner`). Kawałki tego samego płatu nie tworzą kąta wklęsłego, bo płat to bryła wypukła (część 4).
- **Odległość siatek:** dla pary sprawdzam 121 × 121 odległości punktów i biorę najmniejszą. Jeśli przekracza 1 cm (10 mm), para odpada. Siatka jest rzadka, więc próg jest hojny. Fałszywa para kosztuje tylko czas, bo przecięcie się nie znajdzie (`!res.ok`).
- **`hint`:** środek najbliższej pary punktów. Tam zaczyna się szukanie przecięcia.

### Krok 2: `findIntersectionNear` (z MG1)
To ta sama funkcja, której CAD używa do przecięć „w pobliżu kursora”.

1. **`nearestParam` (osobno dla A i B):** szuka (a, b) kawałka, którego punkt leży najbliżej `hint`.
   - Losuje 2000 punktów (a, b) i bierze najbliższy. Ziarno losowania jest stałe (777), więc każde uruchomienie daje ten sam wynik.
   - Potem robi 200 losowych prób w promieniu 0,05 wokół najlepszego punktu i zmniejsza promień o 1% po każdej nieudanej.
2. **`refinePoint`:** metoda Gaussa–Newtona doprowadza oba punkty do jednego, czyli A(a) = B(b).
   - To 3 równania (x, y, z) i 4 niewiadome (u i v na A oraz u i v na B). Krok ma najmniejszą normę: δ = −Jᵀ(JJᵀ)⁻¹F.
   - Wykonuje najwyżej 30 iteracji. Sukces, gdy |A − B| < 1e-3 cm (0,01 mm); inaczej `res.ok = false`.
3. **`traceFromSeed`:** idzie od punktu startowego w jedną stronę (`marchDir` z +1), a jeśli krzywa się nie zamknęła, także w drugą (−1). Punkty z drugiej strony wstawia na początek w odwrotnej kolejności, więc lista idzie po kolei wzdłuż krzywej.
4. **`marchDir`:** jeden krok po krzywej.
   - **Kierunek:** nA × nB, czyli prostopadły do obu normalnych, a więc styczny do przecięcia.
   - **Przewidywanie:** przesunięcie o `step` w tym kierunku, przeliczone na zmiany (u, v) obu powierzchni (`projectParam`).
   - **Korekta:** metoda Newtona na 4 równaniach: A = B (3 równania) plus warunek, że nowy punkt leży dokładnie `step` dalej wzdłuż kierunku. Najwyżej 12 iteracji.
   - **Stop, gdy:**
     - korekta się nie zbiegła;
     - krzywa wróciła do startu (bliżej niż step/2 po co najmniej 3 krokach);
     - punkt doszedł do brzegu A albo B;
     - minęło 10000 kroków.

**`step = 0.02` cm (0,2 mm):** gęściej niż punkty linii w 3a (0,5 mm), bo krzywe są krótkie i często mocno wygięte.

**Ważne:** kawałki nie są zawinięte, więc śledzenie zatrzymuje się na brzegu kawałka. Cała linia styku, np. kadłuba z masztem, składa się więc z kilku odcinków:
- ścianka kadłuba × ścianka masztu;
- potem ścianka kadłuba × rurka masztu;
- i tak dalej.

Odcinki stykają się końcami, a część 7 łączy je w kolejności.

**Uproszczenie:** z jednej pary kawałków biorę tylko jedną krzywą, tę przy `hint`. Gdyby para przecinała się w dwóch oddzielnych miejscach, drugie by przepadło.

### Krok 3: punkty na frezarkę i filtry
Każdy punkt krzywej to środek kulki w cm, w układzie modelu.
1. **`toMachine`** przelicza na mm, w układzie frezarki.
2. **`c.z -= r`:** z środka robi się czubek.
3. **Przeskok:** jeśli dwa kolejne punkty krzywej są dalej niż 3 · step (0,6 mm), odcinek jest przerywany (`flush`). To zabezpieczenie: gdyby korekta przeskoczyła w inne miejsce, nie łączymy tego prostą.
4. **Filtr, punkt pomijany i odcinek przerywany:**
   - **`c.z < baseZ`:** czubek pod wierzchem podstawki. Krzywe przecięć ciągną się dalej w dół, pod podstawkę, bo odsunięte powierzchnie przecinają się także tam.
   - **`others.ballTipZ(c.x, c.y, r + 0.5) > c.z`:** kulka zahaczyłaby o **trzeci płat**. `others` to mapa modelu bez obu płatów pary (`mergeMaps(maps, A, B)`). Przykład: krzywa kadłub–maszt przechodzi pod żaglem, więc ten kawałek odpada. Zapas 0,5 mm jest ten sam co w `BallPath`.

   `others` ma w sobie podstawkę (15), więc drugi warunek łapie też punkty pod podstawką. Pierwszy zostawiłem dla czytelności.
5. **`flush`:** zapisuje bieżący odcinek, o ile ma co najmniej 2 punkty.

**Dlaczego nie sprawdzam A i B:** kulka ze środkiem na odsunięciu bryły wypukłej jest dokładnie r od niej, więc jej nie wcina (część 4). Sprawdzić trzeba tylko resztę modelu i podstawkę.

---

## Część 7: kolejność odcinków i `generatePaths`

### Kolejność odcinków (`PathGenerator.cpp:237–253`)

```cpp
std::vector<bool> used(segs.size(), false);
for (size_t t = 0; t < segs.size(); ++t) {
    size_t bi = 0;
    bool rev = false;
    double bd = 1e30;
    for (size_t i = 0; i < segs.size(); ++i) {
        if (used[i]) continue;
        double d0 = std::hypot(segs[i].front().x - path.last.x, segs[i].front().y - path.last.y);
        double d1 = std::hypot(segs[i].back().x - path.last.x, segs[i].back().y - path.last.y);
        if (d0 < bd) { bd = d0; bi = i; rev = false; }
        if (d1 < bd) { bd = d1; bi = i; rev = true; }
    }
    used[bi] = true;
    if (rev) std::reverse(segs[bi].begin(), segs[bi].end());
    for (size_t k = 0; k < segs[bi].size(); ++k) path.moveTo(segs[bi][k], k == 0);
}
```

To metoda **zachłanna („najbliższy sąsiad”)**:
1. Kulka stoi tam, gdzie skończyła 3a (`path.last`).
2. Spośród nieużytych odcinków szukam tego, którego **początek albo koniec** jest najbliżej, patrząc z góry (XY).
3. Jeśli bliżej jest koniec, odwracam odcinek.
4. Pierwszy punkt odcinka idzie przejazdem (`moveTo(..., true)`), a reszta prosto.
5. Powtarzam, aż wszystkie odcinki zostaną użyte.

Odcinki jednej linii styku stykają się końcami (część 6), więc metoda łączy je po kolei, a przejazd między nimi jest bardzo krótki. To nie jest najkrótsza możliwa trasa, ale jest prosta i wystarcza.

### `generatePaths` (`PathGenerator.cpp:338`)
Tę funkcję woła przycisk w `UI.cpp`. Zwraca tekst (log) do wyświetlenia.

```cpp
std::string generatePaths(Scene& scene) {
    const std::string outputDir = "../paths";
    std::vector<std::unique_ptr<ParametricSurface>> owned;
    std::vector<const ParametricSurface*> surfaces;
    std::vector<int> patchesU, patchesV; // liczba platow Beziera w u i v
    for (auto& [id, obj] : scene.objects) {
        auto t = obj->getType();
        if (t != objects::ObjectType::BezierSurfaceC0 && t != objects::ObjectType::BezierSurfaceC2) continue;
        if (auto s = makeParametricSurface(obj.get())) {
            auto* so = static_cast<objects::SurfaceObject*>(obj.get());
            patchesU.push_back(std::max(1, so->patchesU));
            patchesV.push_back(std::max(1, so->patchesV));
            surfaces.push_back(s.get());
            owned.push_back(std::move(s));
        }
    }
    if (surfaces.empty()) return "Brak platow Beziera w scenie.\n";

    Machine m;
    centerModel(surfaces, m);
    std::vector<HeightMap> maps(surfaces.size());
    for (size_t k = 0; k < surfaces.size(); ++k) maps[k].build({ surfaces[k] }, m);
    HeightMap hm = mergeMaps(maps, -1);
    ... create_directories, save x 4 ...
}
```

1. **Płaty:**
   - Z obiektów sceny biorę tylko płaty Béziera (C0 albo C2).
   - `makeParametricSurface` (z MG1) robi z nich powierzchnię z `eval`, `du` i `dv`.
   - `owned` trzyma te obiekty przy życiu, a `surfaces` to zwykłe wskaźniki do przekazywania dalej.
   - `patchesU/V` to liczby płatów Béziera z `SurfaceObject` (najmniej 1). Są potrzebne do ścianek i krawędzi.
2. **`centerModel`:** liczy `offX` i `offY`, tak żeby model stał na środku klocka.
3. **Mapy:**
   - osobna mapa każdego płatu (`maps[k]`, część 0);
   - `hm`, czyli wspólna mapa całego modelu (`mergeMaps` z −1 nic nie pomija).
4. **Folder `../paths`:** ścieżka względem katalogu roboczego programu, u Ciebie wychodzi `CAD/paths/`. `create_directories` tworzy go, jeśli go nie ma.
5. **Zapis:** cztery wywołania `save`, każde dopisuje do logu „Zapisano …” albo „Blad zapisu …”.

```cpp
save(roughingK16(hm, m), "1.k16");
save(baseF10(hm, m), "2.f10");
save(contourF10(surfaces, patchesU, patchesV, m), "3.f10");
save(finishK08(surfaces, patchesU, patchesV, maps, hm, m), "4.k08");
```

**3a i 3b w jednym pliku `4.k08`:** to ten sam frez, a `cornersK08` dopisuje się do tej samej ścieżki (`BallPath`). Kulka po liniach po płatach jedzie od razu w kąty, bez wyjeżdżania i drugiego wjazdu.

---

## 13. Wyniki sprawdzeń

Sprawdzenia robiłem skryptami w Pythonie. Skrypty czytały wygenerowane pliki i model z JSON-a. Leżały w tymczasowym folderze sesji, **nie ma ich w projekcie**. W nowej sesji trzeba by je napisać od nowa, jeśli będą potrzebne.

### Wcięcia K08 w model
Metoda: kulka r = 4 przesuwana po wszystkich punktach `4.k08`, porównana z dokładnymi punktami modelu.

| Stan | Najgłębsze wcięcie |
|---|---|
| przed poprawkami | 0,05 mm: grzbiet dziobu (X ≈ 43, Y ≈ 10), przy maszcie i żaglu, przy kadłubie i maszcie; 0,016 mm na załamaniu kadłuba |
| po poprawkach | **0 punktów ponad 0,01 mm** |

Poprawki to `ballTipZ` z najbliższym punktem kratki (część 0, punkt 4) i obrót kulki na krawędzi (część 3). Użytkownik przetestował je w lab1.

### Materiał na modelu po K08
- Ponad 0,1 mm zostaje na 9,5 mm², a ponad 0,5 mm na **1,2 mm²**.
- Najgorzej jest w (32,5; 8,5), przy podstawie: 0,84 mm. To kąt, do którego kulka r = 4 nie sięga.

### Ruchy pionowo w dół (najważniejszy wymóg)
Wszystkie ruchy pionowo w dół (90°) to zjazdy **poza klockiem, 2 mm od niego**.

| Plik | Ile | Gdzie |
|---|---|---|
| `1.k16` | 2 | linie 3 i 3423 |
| `2.f10` | 1 | zjazd przed grzebieniem |
| `3.f10` | 1 | zjazd przed wjazdem na obwiednię |
| `4.k08` | 1 | linia 3 |

### Najbardziej strome zjazdy nad klockiem

| Plik | Najbardziej stromy zjazd |
|---|---|
| K16 | 67° |
| F10 | brak, nad klockiem frez jedzie tylko poziomo na Z 15 |
| K08 | 86,2°, na początkach krzywych przecięć (część 1, „Stromość”) |

Przy zjazdach K08 bardziej stromych niż 80°:
- pod osią kulki jest najwyżej 0,011 mm materiału;
- kulka bierze materiał bokiem na głębokość najwyżej 0,9 mm, raz 2,5 mm (linia 6392).

Jest to więc prawie pionowo, ale nie pionowo, czyli dozwolone.

### Materiał na podstawce przy modelu (obwiednia F10)
Metoda:
- **Wysokość materiału** na podstawce w kratkach 0,5 mm, w pasie 0–12 mm od rzutu modelu, po wszystkich plikach: K16, oba F10 i K08.
- **Wcięcie F10:** najmniejsza odległość w poziomie od osi F10 na Z 15 do punktów modelu nad podstawką. Mniej niż 5 mm oznacza wcięcie.
- Dla dokładnej obwiedni sprawdzone na plikach wygenerowanych przez program 2026-12-04 o 9:17.

| | Stara obwiednia (kratki, Moore) | Dokładna obwiednia (obecna) |
|---|---|---|
| zostaje ponad 0,5 mm | 152 mm² | **18,5 mm²** |
| pasek przy modelu | 0,5–1,5 mm szeroki, zwykle 1–2 mm wysoki, na końcach kadłuba do 4,6 mm | brak |
| 1,5–2 mm od modelu | do 2,75 mm wysokości | nic |
| wcięcie F10 w model | brak (oś ≥ 5,27 mm od modelu) | **brak** (oś ≥ 5,000 mm) |
| krawędź | schodkowa | gładka |
| `3.f10` | 877 linii | 921 linii, obwiednia ok. 455 mm |

- **Gdzie zostaje te 18,5 mm²:** tylko w kątach wklęsłych obrysu, np. (32,5; 8,5) do 4,98 mm i (51; 15,5) do 4,61 mm. Frez R = 5 fizycznie tam nie wejdzie.
- **Test w lab1 (2026-12-04):** uskok przy podstawie kadłuba zniknął, użytkownik potwierdził.

**Odrzucona prostsza wersja:** zamiast nowej obwiedni można było zmienić jeden parametr, czyli zapas w `nearModel` (stara obwiednia i grzebień):

| Zapas | Ponad 0,5 mm | F10 wcina się w model |
|---|---|---|
| 0,75 (obecny w grzebieniu) | 152 mm² | nie |
| 0,5 | 75,75 mm² | 0,18 mm |
| 0,25 | 24 mm² | 0,23 mm |
| 0 | 18,75 mm² | 0,67 mm |

Każdy mniejszy zapas wcinał F10 w model, a dopiero zapas 0 zbierał tyle co dokładna obwiednia. Dlatego zrobiona jest dokładna obwiednia, a zapas 0,75 został tylko dla grzebienia.

### Gęstość K08 względem przykładu prowadzącego (samolot)

| | Nasz `4.k08` | Przykład |
|---|---|---|
| długość ścieżki | 18,6 m | 20,1 m |
| mediana odstępu linii | 0,41 mm | 0,60 mm |

Nasze linie są gęstsze w medianie, ale cała ścieżka jest krótsza. Nie jest więc „zbyt gęsta bez uzasadnienia”.

---

## 14. Decyzje do obrony przed prowadzącym

| Decyzja | Uzasadnienie |
|---|---|
| **Model C0 z MG1, a nie przerobiony na C2** | Prowadzący napisał, że model spełnia wymagania. Wersja C2 (`CAD/models/ship_c2.json`) była zrobiona, ale porzucona 2026-12-03, bo model robiony pod zadanie mógłby nie zostać przyjęty. Ostre krawędzie obsługujemy liniami wzdłuż nich (części 2–3). |
| **Kąty wybiera K08 (krzywe przecięć), a nie osobny K01** | To decyzja użytkownika po teście starej wersji z K01, która dała dziwną ścieżkę i wgłębienie przy dziobie. Skutek: w kątach wklęsłych zostaje zaokrąglenie o promieniu 4 mm, takie jak po kulce K08. Kawałki krzywych zasłonięte trzecim płatem są pomijane. |
| **F10 w dwóch plikach** (`2.f10` podstawka, `3.f10` obwiednia) | Decyzja użytkownika. Układ plików jak w przykładzie z samolotem, a każdy plik można osobno sprawdzić w symulatorze. |
| **Obwiednia F10 dokładnie R od krzywej przecięcia z podstawką** | Wymóg 2.pdf. Stara obwiednia po kratkach zostawiała przy modelu pasek materiału (uskok w lab1). Mniejszy zapas w `nearModel` wcinał F10 w model (sekcja 13). W kątach wklęsłych obrysu zostaje materiał, bo frez R = 5 tam nie wejdzie. Decyzja użytkownika z 2026-12-04, przetestowane w lab1. |
| **Bez podpisu** | W 2.pdf jest opcjonalny. |
| **Spód płatów pomijany** | Leży na podstawce, kulka i tak by tam nie weszła. |
| **Linie K08 przecinają załamanie kadłuba** | Model ma ostre krawędzie w obu kierunkach, więc jednym kierunkiem linii nie da się ich ominąć. Załamanie jest łagodne (12°), a obrót kulki (część 3) nie ścina krawędzi. Użytkownik zgodził się na to. |
| **Zjazdy prawie pionowe (do 86°) są dozwolone** | Zakaz dotyczy tylko 90°, co potwierdził użytkownik. Pod osią jest najwyżej 0,011 mm materiału. |
| **Linie co najwyżej 1 mm, punkty co 0,5 mm** | Grzbieciki ok. 0,03 mm, ścieżka krótsza niż w przykładzie. |
| **Przejazdy po modelu zamiast podnoszenia na `safeZ`** | Bez pionowych zjazdów i bez straty czasu (część 1). |

---

## 15. Otwarte sprawy

### A. Sprzątanie (do decyzji użytkownika, nic nie usunięte)
- **`CAD/models/ship_c2.json` i `CAD/tools/make_ship_c2.py`:** pozostałości po porzuconej wersji C2.
- **`CAD/models/ship_scene (3).json`:** kopia identyczna z `cad/ship_scene (3).json`.
- **`.vscode/tasks.json`:** nie ma w nim `src\paths\*.cpp`. Nie przeszkadza to, bo budujemy w VS2026 z `CAD.vcxproj`, ale budowanie z VS Code by nie przeszło.
- **Stare pliki w `CAD/paths/`:** jeśli zostały `3.k08` albo `4.k01` z poprzednich wersji, nie należą do wyniku.

### B. Oddanie
Do zipa idą tylko 4 pliki: `1.k16`, `2.f10`, `3.f10` i `4.k08`. Nazwa zipa to login.

---

## 16. Dodatek: przypomnienie etapów 3–5

### Mapa wysokości (`HeightMap.cpp`)
- **Siatka:** 300 × 300 kratek po 0,5 mm, czyli cały klocek 150 × 150. W każdej kratce jest najwyższe Z modelu w tej kratce, a na początku baseZ (15).
- **`build`:**
  - Każdy płat próbkuję gęsto: nu = ceil(max|du| · 10 / 0,25), tak samo dla v. Sąsiednie próbki leżą więc najwyżej 0,25 mm od siebie, czyli pół kratki.
  - Każda próbka podnosi swoją kratkę do swojego Z.
- **`ballTipZ(x, y, r)`:** najniższe Z czubka kulki w (x, y), przy którym kulka nie wchodzi w żadną kratkę.
  - Dla każdej kratki w promieniu r liczę d, czyli odległość w poziomie od osi kulki do **najbliższego punktu kratki**.
  - Kulka dotyka słupka kratki, gdy czubek jest na wysokości h − (r − √(r² − d²)). Biorę maksimum z tych wartości i z baseZ.
- **`flatTipZ(x, y, r)`:** to samo dla freza płaskiego. Liczy się najwyższa kratka, której **środek** leży w promieniu r, a nierówności pokrywa zapas 0,75 mm w `nearModel`.

### K16 (`roughingK16`, `1.k16`)
- **Kulka r = 8, naddatek 1 mm.**
- **Linie wzdłuż X:**
  - lines = ceil(150 / 8) = 19, czyli 20 linii co 150/19 ≈ 7,9 mm;
  - punkty co 1 mm;
  - od x = −85 do +85 (edge = 75 + 8 + 2), żeby zaczynać i kończyć poza klockiem.
- **Dwie warstwy:** Z = (50 + 15 + 1)/2 = 33 i Z = 15 + 1 = 16. Druga warstwa idzie w odwrotnej kolejności linii, więc zaczyna tam, gdzie skończyła pierwsza.
- **Wysokość punktu:** z = max(warstwa, ballTipZ(x, y, 8) + 1). Kulka nigdy nie schodzi niżej niż 1 mm nad model ani poniżej 16, więc nie dotyka podstawki.
- **Zygzak:** `side` zmienia się po każdej linii.

### Podstawka F10 (`baseF10`, `2.f10`)
- **Frez płaski R = 5, Z = 15.**
- **Linie:** lines = ceil(150 / (10 − 0,5)) = 16, czyli 17 linii co 150/16 = 9,375 mm. To mniej niż 2R − ε = 9,5, więc pasy na siebie nachodzą.
- **Grzebień, przejście 1 (od lewej, x = −82):** na każdej linii frez jedzie w prawo co 0,5 mm, dopóki następny krok nie byłby `nearModel`. Potem wraca tą samą drogą.
- **Przejście 2 (od prawej):** to samo w lewo. Pomija linie, na których nie ma modelu, bo przejście 1 przejechało je w całości.
- **`nearModel`:** `flatTipZ(x, y, R + 0,75) > baseZ`, czyli frez z zapasem 0,75 mm dotknąłby modelu.

### Obwiednia F10 (`contourF10`, `3.f10`)
Od 2026-12-04 jest to dokładna obwiednia, a pełny opis jest w [części 0, punkt 6](#6-dokładna-obwiednia-f10-contourf10-pathgeneratorcpp72). W skrócie:
1. **Punkty modelu na podstawce** (Z ≤ 15,001), co najwyżej co 0,25 mm, w kubełkach 1 mm. To krzywa przecięcia modelu z podstawką.
2. **Start:** p0 = R pod najniższym punktem modelu.
3. **Obchodzenie co 0,5 mm:** krok wzdłuż stycznej (model po lewej), potem dosunięcie na odległość R + 0,01 od najbliższego punktu. Koniec po powrocie do startu.
4. **Wjazd i wyjazd:** (p0.x, −82, 70), zjazd na 15 poza klockiem, do p0; po obiegu powrót tą samą drogą i uniesienie na 70.

Wcześniej (do 2026-12-03) obwiednia była konturem Moore'a po kratkach mapy, w których `nearModel` mówił „frez wchodzi w model”. Była schodkowa i zostawiała przy modelu pasek materiału.

