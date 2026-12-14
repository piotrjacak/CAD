# Generator ścieżek frezowania (PUSN, zadanie 2): wyjaśnienie kodu i stan prac

Stan na 2026-12-14. Poprawki według 6 uwag prowadzącego z 2026-12-06 są zrobione i przetestowane w lab1 ([część 8](#część-8-poprawki-po-uwagach-prowadzącego-2026-12-06)). Na nie nałożyły się poprawki po uwagach z 2026-12-10 ([część 9](#część-9-poprawki-po-uwagach-prowadzącego-2026-12-10)).
- Pierwszą wersję tych poprawek (pliki z 2026-12-10, 18:59) użytkownik obejrzał: „wygląda już git”, z jedną poprawką. F10 nie ma podnosić się na 70 po każdym etapie.
- Po tej poprawce użytkownik wygenerował pliki 2026-12-14 o 8:28 i spakował je do `CAD/paths/jacakp3.zip`. Liczby w tym pliku pochodzą z tych plików.
- Wynik testu tej ostatniej wersji w lab1 nie jest tu zapisany.
- Od 2026-12-14 `PathGenerator.cpp` ma krótki komentarz przy prawie każdej linii. Kod się przy tym nie zmienił.

Ścieżki generujemy z kopii modelu `CAD/models/ship-model-paths.json`.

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
12. [Część 7: kolejność kawałków i generatePaths](#część-7-kolejność-kawałków-i-generatepaths)
13. [Część 8: poprawki po uwagach prowadzącego (2026-12-06)](#część-8-poprawki-po-uwagach-prowadzącego-2026-12-06)
14. [Część 9: poprawki po uwagach prowadzącego (2026-12-10)](#część-9-poprawki-po-uwagach-prowadzącego-2026-12-10)
15. [Wyniki sprawdzeń](#13-wyniki-sprawdzeń)
16. [Decyzje do obrony przed prowadzącym](#14-decyzje-do-obrony-przed-prowadzącym)
17. [Otwarte sprawy](#15-otwarte-sprawy)
18. [Dodatek: przypomnienie etapów 3–5](#16-dodatek-przypomnienie-etapów-35)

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
- **Po oddaniu ścieżek (2026-12-06), wszystko o skróceniu ścieżek:**
  1. przy obróbce masztu K08 wielokrotnie przechodzi przez obrobiony już kadłub; prowadzący zasugerował podział na dwie części;
  2. „górę i dół” kadłuba (w widoku z góry: dwie pochyłe burty) zrobić pionowe i obrobić frezem płaskim;
  3. sprawdzić, dlaczego linie K08 mocno zagęszczają się przy podstawce;
  4. wsunąć dziób w kadłub, żeby zniknęła szczelina, w którą nie mieści się frez obwiedni;
  5. podstawkę frezować zygzakiem zamiast wjazdu i wyjazdu tą samą drogą;
  6. ten sam frez w jednym pliku (np. jeden `2.f10` zamiast `2.f10` i `3.f10`).

  Co z nimi zrobiliśmy, opisuje [część 8](#część-8-poprawki-po-uwagach-prowadzącego-2026-12-06).
- **Po teście poprawek (2026-12-10):** „jest lepiej, ale wciąż są te fragmenty z frezowaniem w dół i w poprzek kadłuba”.
  - Prowadzący przypuszczał, że te fragmenty są tam, gdzie nie wchodzi frez płaski.
  - Burtę kadłuba (ok. 2,5 cm) trzeba robić raczej na raty, a nie za jednym razem. Przejście 2–3 razy rozwiąże oba problemy, a pozostałości po płaskim usunie obróbka wykańczająca.
  - O pionowych przejazdach K08: „nie bardzo wiadomo, po co one tam są i skąd się biorą”.

  Co z tym zrobiliśmy, opisuje [część 9](#część-9-poprawki-po-uwagach-prowadzącego-2026-12-10).

### Model: `CAD/models/ship-model.json` i kopia `ship-model-paths.json`
- **Oryginał z MG1** to `cad/ship_scene (3).json`.
- **`CAD/models/ship-model.json`** (od użytkownika, 2026-12-06) to ten sam model przesunięty o stały wektor. Program liczy `offZ` (patrz niżej), więc na frezarce model stoi dokładnie tak samo.
- **`CAD/models/ship-model-paths.json`** to kopia `ship-model.json` z dwiema zmianami pod ścieżki: pionowe burty kadłuba i dziób przesunięty o 4 mm ([część 8.3](#83-kopia-modelu-ship-model-pathsjson-uwagi-2-i-4)). **Z tej kopii generujemy ścieżki**, więc przed kliknięciem przycisku trzeba ją wczytać w CAD. Zmiany modelu robimy tylko na kopii.

Model ma 4 płaty Béziera C0. Każdy płat:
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
- **Wymiary na klocku:** ok. 123 × 126 mm, wysokość 20,9 mm nad podstawką, czyli najwyższy punkt ma Z ≈ 35,9. Kopia `ship-model-paths.json` ma ten sam obrys przy podstawce i tę samą wysokość.

### Układ frezarki (`Machine.h`)
- **Model:** oś Y w górę, podstawka to płaszczyzna XZ, 1 jednostka = 1 cm.
- **Frezarka:** oś Z w górę, jednostki w mm.
- **Przeliczenie punktu:** (x, y, z) → (10x + offX, −10z + offY, 15 + 10y + offZ). To obrót osi, a nie odbicie lustrzane.
- **Wyśrodkowanie:** `offX`, `offY` i `offZ` liczy `centerModel`.
  - `offX` i `offY`: środek obrysu modelu wypada na środku klocka.
  - `offZ = −10 · (najmniejsze y modelu)`: najniższy punkt modelu leży na podstawce. Dla starego modelu było to 0; dodał to użytkownik razem z `ship-model.json`.
- **Stałe:** klocek 150 × 150 × 50, `baseZ` = 15 (wierzch podstawki), `safeZ` = 70 (bezpieczna wysokość).

### Pliki wyjściowe
Pliki trafiają do `CAD/paths/` po kliknięciu przycisku w CAD.

| Plik | Frez | Co robi | Linii | Z | Długość |
|---|---|---|---|---|---|
| `1.k16` | K16 | zgrubna: 2 warstwy (Z 33 i 16), linie wzdłuż X | 6843 | 16–70 | 7,46 m |
| `2.f10` | F10 | obwiednia na trzech poziomach od góry (Z 27; 19,5; 15), oś freza w odległości R od modelu; potem podstawka zygzakiem aż do modelu | 2075 | 15–70 | 4,23 m |
| `3.k08` | K08 | dokładna: linie po płatach (3a) bez pionowych burt i krzywe przecięć (3b) | 17384 | 15–70 | 9,09 m |

Liczby są z plików wygenerowanych w CAD 2026-12-14 o 8:28, które są też w `CAD/paths/jacakp3.zip`. `1.k16` jest taki sam jak 2026-12-06. Razem ścieżki mają 20,77 m. Każdy plik zaczyna się w punkcie (0, 0, 70) i kończy na Z 70. Do zipa idą tylko te 3 pliki, a nazwa zipa to login.

---

## 2. Zasady pracy (dla nowej sesji Claude)
- **Git:** żadnych akcji, wolno tylko podglądać. Gałąź to `feature/path-generator`.
- **Budowanie i testy:** Claude nie buduje i nie uruchamia programu. Kompiluje i testuje użytkownik: VS2026, a potem symulator lab1. Python do analiz jest dozwolony.
- **lab1:** zostaje bez zmian.
- **Komentarze w kodzie:** krótkie, po polsku, bez polskich znaków.
  - W `PathGenerator.cpp` (od 2026-12-14, na prośbę użytkownika) komentarz ma prawie każda linia i mówi najprościej, co ta linia robi.
  - W pozostałych plikach są tylko potrzebne komentarze.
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
- **Model:** zmiany tylko na kopii `CAD/models/ship-model-paths.json`, nigdy w `ship-model.json`.

---

## 3. Struktura kodu

Folder: `CAD/src/paths/`

| Plik | Zawartość |
|---|---|
| `Machine.h` | `P3` oraz `Machine` (wymiary, `toMachine`, `dirToMachine`) |
| `HeightMap.h/.cpp` | mapa wysokości, `ballTipZ`, `flatTipZ`, `centerModel`, `maxDerivatives`, `mergeMaps` |
| `PathWriter.h/.cpp` | lista punktów (ten sam punkt dwa razy pod rząd nie trafia na listę), ostatni punkt `last()`, zapis w formacie z 1.pdf |
| `BallPath.h/.cpp` | „kierowca” kulki: wjazd z boku, przejazdy nad modelem, uniesienie na końcu |
| `OffsetPiece.h/.cpp` | kawałek powierzchni odsuniętej: ścianka albo rurka wokół krawędzi |
| `PathGenerator.h` | `flatR`, `nearModel` (w całości) i deklaracje funkcji ścieżek z opisami |
| `PathGenerator.cpp` | `roughingK16`, `baseF10`, `contourF10`, `outwardSign`, `nearestOrder`, `cornersK08`, `finishK08`, `generatePaths`; komentarz przy prawie każdej linii |

Poza folderem `paths` generator korzysta z kodu z MG1:
- `Intersection.h/.cpp`: funkcja `findIntersectionNear`;
- `ParametricSurface.h/.cpp`: powierzchnie Béziera;
- `UI.cpp`: przycisk, który woła `paths::generatePaths`.

Projekt Visual Studio to `CAD/CAD.vcxproj` razem z plikiem `.filters`.

Pliki z `src/paths` dzielą się na cztery okresy:
- **Commit „stage 1,2,3,4,5”:** `Machine.h`, `HeightMap`, `PathWriter` oraz K16 i F10 w `PathGenerator`.
- **Commity „final stages”, „f10, comments” i „old model”:** wszystko, co opisują części 0–7, razem z `offZ` i `ship-model.json`.
- **Poprawki z części 8 (2026-12-06):** w chwili pisania dodane do indeksu gita, ale bez commita (`PathGenerator.h/.cpp`, `BallPath.cpp`, `models/ship-model-paths.json`, pliki w `paths/`).
- **Poprawki z części 9 (2026-12-10):** niedodane do indeksu (`PathGenerator.h/.cpp`, `BallPath.h/.cpp`, `PathWriter.h`).
- **Komentarze 2026-12-14:** w `PathGenerator.cpp` dopisany komentarz do prawie każdej linii. Kod jest ten sam, co sprawdziłem porównaniem plików bez komentarzy. Numery linii w tym pliku są już po tej zmianie.

---

## 4. Plan tłumaczenia: części 0–7

Etapy ze starego planu:
- **Etap 3:** podstawa modułu, czyli mapa i zapis plików.
- **Etap 4:** K16.
- **Etap 5:** podstawka i obwiednia F10.

Te trzy etapy były już wyjaśnione wcześniej; krótkie przypomnienie jest w [dodatku](#16-dodatek-przypomnienie-etapów-35). Etap 6 (K08) i etap 7 (dawniej K01, teraz krzywe przecięć kulką K08) to części 1–7. Część 8 to poprawki po uwagach prowadzącego z 2026-12-06, a część 9 po uwagach z 2026-12-10. Części 0–7 opisują kod w obecnej wersji, czyli już z poprawkami z części 8 i 9.

| # | Część | Gdzie | Długość | Trudność |
|---|---|---|---|---|
| 0 | Zmiany w etapach 3–5 + dokładna obwiednia F10 | `Machine.h`, `HeightMap.cpp`, `PathGenerator.h`, `PathGenerator.cpp:127` | krótka (~30 linii) + obwiednia (~75 linii) | łatwa, obwiednia średnia |
| 1 | Przejazdy kulki: `BallPath` | `BallPath.h/.cpp` | krótka (~40 linii) | łatwa |
| 2 | K08 po parametryzacji: `outwardSign` + `finishK08` | `PathGenerator.cpp:206`, `:320` | średnia (~90 linii) | średnia+ |
| 3 | Obrót kulki wokół ostrej krawędzi | `PathGenerator.cpp:390` | krótka (~15 linii) | średnia |
| 4 | Idea krzywych przecięć + `OffsetPiece` | `OffsetPiece.h/.cpp` | średnia (~40 linii) | **trudna** |
| 5 | Budowa kawałków odsuniętych płatów | `PathGenerator.cpp:249` | średnia (~30 linii) | średnia+ |
| 6 | Szukanie krzywych i filtrowanie punktów | `PathGenerator.cpp:285` | średnia (~30 linii) | **trudna** |
| 7 | Kolejność kawałków (`nearestOrder`) + `generatePaths` | `PathGenerator.cpp:221`, `:419` | krótka (~35 linii) | łatwa |
| 8 | Poprawki po uwagach prowadzącego (2026-12-06) | `PathGenerator.cpp:48`, `:355`, `:387`, kopia modelu | średnia | średnia |
| 9 | Poprawki po uwagach prowadzącego (2026-12-10) | `contourF10`, `finishK08`, `generatePaths`, `BallPath.cpp:21` | krótka | łatwa |

Najtrudniejsze są części 4 i 6. Część 4 to głównie geometria: dlaczego przy płatach C0 potrzebne są rurki wokół krawędzi. Część 6 opiera się na algorytmie przecięć z MG1.

---

## Część 0: zmiany w etapach 3–5

| # | Zmiana | Plik | Po co |
|---|---|---|---|
| 1 | `safeZ` i `dirToMachine` | `Machine.h` | bezpieczna wysokość; obracanie normalnych |
| 2 | `maxDerivatives` jako osobna funkcja | `HeightMap.cpp` | potrzebuje jej też K08 |
| 3 | osobne mapy płatów i `mergeMaps` | `HeightMap.cpp`, `generatePaths` | K08 potrzebuje mapy „modelu bez danego płatu” |
| 4 | `ballTipZ` liczy do najbliższego punktu kratki | `HeightMap.cpp` | poprawka wcięcia K08 |
| 5 | F10 w dwóch plikach (od 2026-12-06 znowu jeden plik, część 8.1) | `PathGenerator.h/.cpp` | układ plików jak w przykładzie z samolotem |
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
- **`flatTipZ` (podstawka F10) bez zmian.** Podstawka (dawniej grzebień, od 2026-12-06 zygzak) sprawdza model z zapasem 0,75 mm (`flatR + 0.75`). Liczenie od środka kratki myli się najwyżej o pół jej przekątnej, czyli ok. 0,35 mm, więc ten zapas to pokrywa.

### 5. F10 w dwóch plikach

> **Od 2026-12-06 nieaktualne:** po uwadze 6 prowadzącego podstawka i obwiednia są znowu w jednym pliku `2.f10`, a podstawka jedzie zygzakiem (część 8.1 i 8.2). `flatR` i `nearModel` zostały bez zmian.

**Wcześniej** jedna funkcja `flatF10` robiła po kolei start, grzebień i kontur, a wynik szedł do jednego pliku `2.f10`. **Potem (do 2026-12-06)** kod wyglądał tak:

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
- **`generatePaths`** zapisywał wtedy `1.k16`, `2.f10`, `3.f10` i `4.k08`. Obecne pliki to `1.k16`, `2.f10` i `3.k08` (część 7).

### 6. Dokładna obwiednia F10 (`contourF10`)

Kod: `PathGenerator.cpp:127`. Funkcja nie tworzy własnego pliku, tylko dopisuje obwiednię do `2.f10` (część 8.1). Od 2026-12-10 ma parametr `z`, czyli wysokość dna freza. `generatePaths` woła ją trzy razy: na Z 27, 19,5 i 15 (część 9.1). Na każdym poziomie obchodzenie modelu jest takie samo. Różni się tylko tym, które punkty modelu są przeszkodą (krok 1).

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

**Krok 1: punkty obrysu.** Najpierw zbieram punkty modelu, które są przeszkodą dla freza z dnem na wysokości `z`.

```cpp
// punkty modelu nie nizej niz dno freza - nizsze frez mija gora
// (0.25 mm zapasu w dol: punkty sa co 0.25 mm, wiec na pochylym pokladzie zaden nie wypada dokladnie na z)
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
                    if (p.z < z - 0.25) continue;
                    grid[{ (int)std::floor(p.x), (int)std::floor(p.y) }].push_back(p);
                    if (p.y < low.y) low = p;
                }
}
if (grid.empty()) return;
```

- **Próbkowanie** jest takie jak w mapie wysokości (`maxDerivatives`): sąsiednie punkty leżą najwyżej 0,25 mm od siebie.
- **Każdy płat Béziera osobno, razem z brzegami** (a = 0…nu, b = 0…nv). Brzegi płatów Béziera to właśnie krawędzie płatów (np. krawędź pokładu albo styk spód–burta przy v = 0,25), więc punkty wypadają dokładnie na krawędzi, a nie obok niej.
- **Które punkty są przeszkodą.** Frez płaski ma dno na wysokości `z`. Punkty modelu niższe niż dno frez mija górą, więc ich nie biorę. Punkty nie niższe niż dno to przeszkoda, w którą frez nie może wejść bokiem.
  - Na Z 15 to cały model, bo nic nie leży niżej niż podstawka. Model nigdzie nie wystaje poza obrys spodu, więc najbliższe punkty i tak leżą na obrysie spodu, czyli na krzywej przecięcia z podstawką. Wychodzi ta sama obwiednia co do 2026-12-10, kiedy brane były tylko punkty spodu (0,45 m).
  - Na Z 27 to tylko kadłub powyżej 27 (maszt, żagiel i dziób są niżej), więc frez obchodzi górną część burty.
- **Zapas 0,25 mm w dół** (`z − 0.25` zamiast `z`): punkty leżą co 0,25 mm. Na pochyłym pokładzie żaden punkt nie wypada dokładnie na wysokości `z`, więc bez zapasu skraj przeszkody byłby trochę za wąski. Emulacja w Pythonie bez zapasu dała oś freza 4,83 mm od modelu (frez ociera o model na 0,003 mm wysokości). Z zapasem, w prawdziwym pliku, oś jest 4,999 mm od modelu.
- **`grid.empty()`:** jeśli nic nie sięga do wysokości `z`, obwiedni na tym poziomie nie ma.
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
// wjazd z boku: poza klockiem na wysokosci poprzedniego etapu, zjazd na z i poziomo do najnizszego w Y punktu obwiedni
const P3 p0{ low.x, low.y - R, z };
w.add(p0.x, -edge, w.last().z);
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
w.add(p0.x, -edge, z); // wyjazd poza klocek - stad zaczyna nastepny etap
```

1. **Start p0:** R pod najniższym punktem modelu. Tam frez na pewno stoi poza modelem i go dotyka.
2. **Kierunek od modelu:** n = (p − q) / d, gdzie q = `nearest(p)`.
3. **Kierunek jazdy:** t = (−n.y, n.x), czyli n obrócone o 90° w lewo. Model jest zawsze po lewej, a frez obchodzi go przeciwnie do ruchu wskazówek zegara. Na starcie n = (0, −1), więc t = (1, 0): frez rusza w prawo pod modelem.
4. **Krok:** c = p + 0,5 · t, a potem `onEnvelope(c)`, czyli powrót na odległość R. Dalej to nowe p.
5. **Koniec:** gdy po ponad 10 mm drogi frez jest bliżej niż 0,5 mm od startu. Te 10 mm są po to, żeby pętla nie skończyła się zaraz po wyjeździe ze startu. Limit 20 000 kroków (10 m) to tylko zabezpieczenie.

**Co się dzieje na narożach obrysu:**
- **Naroże wypukłe:** najbliższy punkt q stoi w miejscu, a kierunek n się obraca. Frez obtacza się po łuku o promieniu R wokół naroża.
- **Kąt wklęsły:** frez R = 5 się w nim nie mieści. Dotyka obu ścian kąta i przechodzi dalej. Materiał w głębi kąta zostaje, ale żaden frez płaski R = 5 go nie zbierze.

**Krok 4: wjazd i wyjazd** (od 2026-12-10 tak samo na każdym poziomie):
- frez stoi albo poza klockiem (koniec poprzedniego etapu), albo na 70 (początek pliku);
- na tej samej wysokości (`w.last().z`) jedzie nad (p0.x, −82), czyli przed klockiem, zjeżdża pionowo na `z` **poza klockiem** i poziomo dojeżdża do p0;
- po obiegu wraca do p0 i tą samą drogą do (p0.x, −82, `z`), czyli poza klocek. Na 70 już nie jedzie, bo następny etap zaczyna się stąd.

`w.last()` to ostatni punkt dopisany do pliku (`PathWriter`). Przykład: po obwiedni na Z 27 frez stoi w (p0.x, −82, 27); obwiednia na Z 19,5 jedzie na Z 27 do swojego (p0.x, −82) i zjeżdża na 19,5, cały czas przed klockiem.

Nad klockiem frez jedzie tylko poziomo na wysokości `z`, więc nie ma ruchu w dół w materiał. Historia: do 2026-12-06 obwiednia była osobnym plikiem `3.f10` ze zjazdem z 70 poza klockiem. Od 2026-12-06 do 2026-12-10 zaczynała się na Z 15 tam, gdzie kończyła się podstawka.

**Co się nie zmieniło:** `nearModel` z zapasem 0,75 dla podstawki, K16 i K08. Podstawka zatrzymuje się, zanim frez z zapasem 0,75 mm dotknąłby modelu, a obwiednia zbiera pas 0–10 mm od modelu (średnica freza). Pasy się więc nakładają. Symulacja w Pythonie potwierdza, że dalej niż 1,5 mm od modelu nic nie zostaje.

**Wynik (pliki z 2026-12-14, kopia modelu):** obwiednia na Z 27 ma 0,24 m, na Z 19,5 0,30 m, a na Z 15 0,45 m (tyle co wcześniej). Sprawdzenia są w [sekcji 13](#13-wyniki-sprawdzeń).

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
| zawsze prosto z punktu A do B | po drodze może przeciąć model, np. maszt stojący między A i B |
| zawsze w górę na `safeZ`, nad B, w dół | zjazd pionowo w dół (zakazany) i ogromna strata czasu przy setkach kawałków |
| po modelu, „przyklejony” do niego (do 2026-12-10) | kulka jechała w górę po burcie, po pokładzie i w dół po drugiej burcie; prowadzący pytał, skąd te ruchy (część 9.3) |
| **prosto, a jeśli prosta zahacza o model, to „mostem”: pionowo w górę, poziomo tuż nad modelem, w dół do B** | brak problemu, ten sposób wybrałem (od 2026-12-10) |

`BallPath` to mały „kierowca” kulki. Pamięta, gdzie kulka jest, i umie dojechać do następnego punktu prosto albo mostem nad modelem. To struktura, a nie funkcja, bo musi pamiętać stan między wywołaniami: ostatni punkt i to, czy już wjechała na klocek.

### Pola

```cpp
struct BallPath {
    const HeightMap& all; // mapa calego modelu
    const Machine& m;
    double r;             // promien kulki
    double edge;          // kulka calkiem poza klockiem
    PathWriter w;         // zapisywane punkty
    P3 last;              // gdzie jest teraz czubek kulki
    bool started = false; // czy byl juz wjazd na klocek
    ...
};
```

- **`all`:** mapa całego modelu. Przy przejeździe kulka nie obrabia żadnego konkretnego płatu, więc omija wszystkie.
- **`r`:** promień kulki, 4 mm dla K08. Do 2026-12-10 było tu `big = r + 0.5`, czyli kulka powiększona o 0,5 mm jako zapas na mapę. Teraz zapas jest prostszy: most idzie 0,5 mm nad kulką opuszczoną na mapę (krok 2).
- **`edge = 75 + r + 2`**, czyli 81 mm. Przy |y| = 81 kulka o promieniu 4 jest całkiem poza klockiem, z 2 mm zapasu (75 + 4 = 79 < 81).
- **`last`:** ostatni dodany punkt, czyli aktualne położenie czubka.

### Konstruktor: punkt startowy

```cpp
BallPath::BallPath(const HeightMap& all, const Machine& m, double r)
    : all(all), m(m), r(r), edge(0.5 * m.blockSize + r + 2.0) {
    w.add(0.0, 0.0, m.safeZ);   // (0, 0, 70) - start nad srodkiem klocka
}
```

### `moveTo(p, jump)`: dojazd do następnego punktu
`p` to następne położenie czubka. `jump` mówi, jak tam dojechać:
- **`jump = false`:** prosto. To kolejny punkt tej samej linii, 0,5 mm dalej, więc oba punkty są już poprawnymi położeniami kulki.
- **`jump = true`:** przejazd, czyli początek nowego kawałka. Prosto albo mostem, jeśli prosta zahacza o model.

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
2. zjeżdża pionowo na 15, ale **poza klockiem**, 2 mm od niego, gdzie nie ma materiału. To jedyny ruch pionowo w dół w `3.k08` (linia 3);
3. przejazdem (`jump = true`) wjeżdża w klocek z boku i dojeżdża do pierwszego punktu.

```
  70 ─────────┐                          widok z boku
              │ zjazd poza klockiem
  15          └──── przejazd ──→ ╱╲ model
              ↑                ┌────────────
           y = −81           y = −75 (krawędź klocka)
```

**Krok 2: przejazd prosto albo mostem (gdy `jump`)**

Kod: `BallPath.cpp:20–38`.

```cpp
double dx = p.x - last.x, dy = p.y - last.y, len = std::hypot(dx, dy);
if (jump && len > 1.0) { // przejazd prosto do p (do 1 mm zawsze prosto)
    // czy kulka na prostej zahaczy o model; h - 0.5 mm nad najwyzszym takim miejscem
    int k = (int)std::ceil(len / 0.5);
    double h = std::max(last.z, p.z);
    bool hit = false;
    for (int i = 1; i < k; ++i) {
        double t = (double)i / k;
        double z = all.ballTipZ(last.x + t * dx, last.y + t * dy, r);
        if (z > last.z + t * (p.z - last.z)) { hit = true; h = std::max(h, z + 0.5); }
    }
    if (hit) { // gora: pionowo w gore, poziomo na wysokosci h, zjazd do p
        if (h > last.z) w.add(last.x, last.y, h);
        if (h > p.z) { // zjazd z punktu 0.5 mm za p, jesli tam luzniej (przeszkoda z tylu), inaczej sprzed p
            double s = all.ballTipZ(p.x + 0.5 * dx / len, p.y + 0.5 * dy / len, r) < h ? 0.5 : -0.5;
            w.add(p.x + s * dx / len, p.y + s * dy / len, h);
        }
    }
}
```

1. **Do 1 mm zawsze prosto.** Tak jest między sąsiednimi liniami zygzaka (linie są co najwyżej 1 mm od siebie). Na tak krótkim odcinku kulka nie ma czego ominąć.
2. **Sprawdzenie prostej.** Odcinek od `last` do `p` dzielę na kroki nie dłuższe niż 0,5 mm (`k`). W każdym punkcie pośrednim porównuję dwie wysokości:
   - `last.z + t · (p.z − last.z)`, czyli gdzie byłby czubek kulki na prostej;
   - `all.ballTipZ(x, y, r)`, czyli najniżej, gdzie może stać kulka, żeby nie wejść w model.

   Jeśli druga jest wyżej, prosta zahacza o model (`hit`).
3. **Wysokość mostu `h`:** 0,5 mm nad najwyższym takim miejscem, ale nie niżej niż oba końce. Te 0,5 mm to zapas na niedokładność mapy (kratki 0,5 mm).
4. **Prosto:** jeśli nic nie zahacza, nie dopisuję żadnego punktu pośredniego. Kulka jedzie od `last` do `p` jednym odcinkiem (krok 3).
5. **Most:** jeśli zahacza, kulka robi trzy ruchy:
   - pionowo w górę nad `last` na wysokość `h` (ruch w górę jest dozwolony);
   - poziomo na wysokości `h` prawie do `p`;
   - w dół do `p` z punktu odsuniętego o 0,5 mm w bok od `p`, więc zjazd nigdy nie jest pionowy.
6. **Z której strony zjazd:** punkt zjazdu leży na prostej `last`–`p`, 0,5 mm **za** `p` albo 0,5 mm **przed** `p`.
   - Najpierw sprawdzam punkt za `p`. Jeśli mapa jest tam niżej niż `h`, kulka może tam stanąć, czyli przeszkoda (np. burta, nad którą był most) jest z tyłu. Zjazd idzie wtedy od przeszkody.
   - W przeciwnym razie przeszkoda jest z przodu i zjazd idzie z punktu przed `p`.
   - Na zjeździe kulka przesuwa się tylko o 0,5 mm w bok, a mapa pilnuje kulki tylko w punktach. Dlatego zjazd jest po tej stronie, po której przeszkody nie ma, inaczej kulka ociera o krawędź pokładu (część 8.7).

**Przykład:** kulka kończy linię masztu po jednej stronie kadłuba w (−18,5; 47,5; 15), a następny kawałek zaczyna się po drugiej stronie w (−17,6; −3,3; 15). Prosta przecina kadłub, którego pokład jest na wysokości ok. 34.
- Kulka jedzie pionowo w górę do h = 34,5 (0,5 mm nad kulką opuszczoną na pokład).
- Przejeżdża poziomo nad kadłubem, 51 mm.
- Zjeżdża do (−17,6; −3,3; 15) z punktu 0,5 mm za nim, czyli dalej od burty.

```
       h ┌───────────────────────┐
         │      ▓▓▓▓▓▓▓▓▓▓▓      │   kadłub
         │      ▓▓▓▓▓▓▓▓▓▓▓      ╲  zjazd 0,5 mm w bok
   last  ●      ▓▓▓▓▓▓▓▓▓▓▓       ● p
```

**Stromość.** Zjazd mostu to np. 19 mm w dół na 0,5 mm w bok, czyli ok. 88,5°. To prawie pionowo, ale nigdy pionowo (90°), a takie zjazdy są dozwolone. Ruch pionowo w dół w materiał byłby tylko wtedy, gdyby `p` leżał dokładnie pod `last`. Sprawdziliśmy, że takiego ruchu nad klockiem nie ma.

**Dlaczego tak, a nie „po modelu”:** do 2026-12-10 przejazd szedł punkt po punkcie po mapie, tuż nad modelem. Długi przejazd wyglądał wtedy tak, jakby kulka frezowała: w górę po burcie, w poprzek pokładu, w dół po drugiej burcie. Prowadzący nie wiedział, skąd te ruchy (część 9.3). Most jest prostszy w kodzie i w lab1 od razu widać, że to przejazd: pionowo w górę, poziomo, w dół. Do tego w poprzek kadłuba nie frezuje, bo jedzie 0,5 mm nad nim.

**Naddatek po K16.** Prosty przejazd i most mogą przejść przez resztę naddatku po K16 (do 1 mm nad modelem), jeśli dany płat nie jest jeszcze obrobiony. To zwykłe frezowanie kulką, nigdy niżej niż model. Nad kadłubem tego nie ma, bo kadłub jest obrabiany pierwszy.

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
- **Linie po płatach i krzywe przecięć:** `nearestOrder` (część 7) woła `moveTo(punkt, true)` dla pierwszego punktu każdego kawałka, a `moveTo(punkt, false)` dla reszty.
- **Na końcu:** `path.finish()` zwraca ścieżkę do zapisu w `3.k08`.

Następny kawałek zaczyna się zwykle tuż obok końca poprzedniego (linie są co najwyżej 1 mm od siebie), więc większość przejazdów idzie prosto i ma do 1 mm. W `3.k08` z 2026-12-14 jest ok. 124 przejazdów: 96 do 1 mm, 7 dłuższych prosto i 21 mostów. Wysokich mostów (ponad 3 mm nad końcami) jest 8. Są między płatami, raz na maszcie (przejście nad kadłubem na drugą stronę), raz nad grzbietem dziobu i między odcinkami krzywych przecięć po różnych stronach kadłuba (część 9.3).

---

## Część 2: K08 po parametryzacji

Kod: `outwardSign` w `PathGenerator.cpp:206` oraz `finishK08` w `PathGenerator.cpp:320`, z wyjątkiem fragmentu z łukiem, który opisuje część 3. Zmiany z 2026-12-06 i 2026-12-10 (pionowe ścianki, przerwy w liniach, kolejność kawałków) są tu tylko zaznaczone; szczegóły w częściach 8 i 9.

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

**Dlaczego 1 mm:** kulka r = 4 przy odstępie linii 1 mm zostawia grzbieciki wysokości 4 − √(4² − 0,5²) ≈ **0,031 mm**. To niewidoczne, a ścieżka nie jest „zbyt gęsta bez uzasadnienia”. Cały `3.k08` ma teraz 9,09 m (pliki z 2026-12-14; przed poprawkami z części 8: 18,6 m), a przykład prowadzącego (samolot) ma 20,1 m.

**Skutek uboczny:** liczba linii wynika z najszerszego miejsca ścianki, więc tam, gdzie ścianka się zwęża, linie zbiegają się bliżej niż 1 mm (końce pokładu, czubek żagla). Zmierzone w części 8.6.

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
    std::vector<std::vector<P3>> segs;             // kawalki linii calego platu
    for (int j = 0; j < pv; ++j) {                 // scianki
        ... vertical, low: pionowa scianka na podstawce - pomijana (czesc 9.2) ...
        ... lines ...
        for (int k = 0; k <= lines; ++k) {         // linie scianki
            double v = (j + eps + (1.0 - 2.0 * eps) * k / lines) / pv;
            bool jump = true;                      // poczatek linii albo przerwa
            P3 prevP, prevN;                       // poprzedni punkt linii
            for (double u : us) {
                pmath::Vec3 du = S->du(u, v), dv = S->dv(u, v);
                if (du.length() < 1e-3 * maxDu || dv.length() < 1e-3 * maxDv) { jump = true; continue; }
                P3 n = m.dirToMachine(du.cross(dv).normalize() * (float)sgn);
                if (n.z < -0.1) { jump = true; continue; } // spod - normalna w dol
                P3 p = m.toMachine(S->eval(u, v));
                P3 c = tipAt(p, n);
                if (c.z > p.z + r * n.z - r + lift) { jump = true; continue; } // inny plat podnosi kulke (czesc 8.5)
                if (jump) segs.emplace_back();     // nowy kawalek
                else { ... (czesc 3: luk na ostrej krawedzi) ... }
                segs.back().push_back(c);
                prevP = p;
                prevN = n;
                jump = false;
            }
        }
    }
    nearestOrder(path, segs);                      // kolejnosc kawalkow calego platu (czesc 7)
}
cornersK08(path, ...);    // czesci 4-7
return path.finish();
```

Po kolei:
1. **`others`:** mapa „modelu bez tego płatu” (część 0, punkt 3).
2. **Pionowa ścianka na podstawce:** K08 ją pomija w całości (`continue` przed liniami ścianki), bo robi ją obwiednia F10 na trzech poziomach (część 9.2). Warunek „pionowa i stoi na podstawce” opisuje część 8.4.
3. **Punkt zdegenerowany:** jeśli `du` albo `dv` jest prawie zerowe (poniżej 1/1000 maksimum), iloczyn wektorowy nie wyznacza normalnej. Punkt pomijam i ustawiam `jump = true`, czyli w linii jest przerwa.
4. **Normalna:** `du × dv`, znormalizowana, pomnożona przez `sgn` z `outwardSign` i przeliczona na frezarkę przez `dirToMachine`.
5. **Spód:** jeśli `n.z < -0.1`, normalna patrzy w dół, czyli to spód leżący na podstawce. Kulka musiałaby być pod podstawką, więc punkt pomijam z `jump = true`.
6. **Inny płat podnosi kulkę o więcej niż `lift` = 0,5 mm:** kulka nie dotyka tu swojego płatu, tylko jechałaby po innym. Punkt pomijam z `jump = true` (część 8.5).
7. **Kawałki:** linia rozpada się na kawałki w miejscach przerw. Każdy kawałek to lista czubków kulki (`segs`), a pierwszy punkt kawałka zaczyna się przy `jump = true`.
8. **`nearestOrder(path, segs)`:** po zebraniu kawałków **całego płatu** (wszystkich ścianek) układam je w kolejności „najbliższy koniec” i dopisuję do ścieżki (część 7). Na ściance bez przerw daje to zwykły zygzak: koniec następnej linii leży tuż obok końca poprzedniej. Historia: do 2026-12-06 był stały zygzak (`fwd`), a linie szły w całości; od 2026-12-06 do 2026-12-10 `nearestOrder` działał osobno dla każdej ścianki (część 9.3).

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
- **`big = r + 0.5`:** kulkę opuszczam na mapę tak, jakby była o 0,5 mm większa, ale z tym samym czubkiem. To zapas na zgrubną mapę: przy innym płacie kulka staje trochę wyżej i go nie rysuje. (W `BallPath` od 2026-12-10 zapas jest inny: most 0,5 mm wyżej, część 1.)

### Kolejność w pliku
Płaty są obrabiane w kolejności ze sceny. W `3.k08` z 2026-12-14:
1. kadłub (linie 2–12471),
2. maszt (do 14063),
3. dziób (do 14333),
4. żagiel (do 16724).

Potem w tym samym pliku idą krzywe przecięć (do linii 17383, część 7), a na końcu `finish()` (linia 17384).

---

## Część 3: obrót kulki wokół ostrej krawędzi

Kod: `PathGenerator.cpp:390`, wewnątrz pętli z części 2.

### Problem
Na załamaniu kadłuba (u = 0,5, ok. 12°) dwa kolejne punkty linii leżą tuż obok siebie, ale mają różne normalne n₁ i n₂. Środki kulki to C₁ = P + r · n₁ i C₂ = P + r · n₂. Kulka jedzie między nimi **prosto**, a prosta (cięciwa) przechodzi bliżej krawędzi niż r, więc kulka ścina krawędź:

  ścięcie = r · (1 − cos(θ/2)) = 4 · (1 − cos 6°) ≈ **0,022 mm**

Wychodzi to samo, przed czym ostrzegał prowadzący (zaoblenie krawędzi), tylko w małej skali. Python pokazał w tym miejscu wcięcie 0,016 mm.

Linie muszą przecinać to załamanie: model ma ostre krawędzie w obu kierunkach (wzdłuż u i w poprzek), więc jednym kierunkiem linii nie da się ich ominąć.

### Rozwiązanie: kulka obraca się wokół krawędzi

```cpp
if (jump) segs.emplace_back();
else { // ostra krawedz, kulka obraca sie wokol krawedzi
    double cosA = prevN.x * n.x + prevN.y * n.y + prevN.z * n.z;           // cos kata miedzy normalnymi
    int steps = (int)std::ceil(std::acos(std::min(1.0, cosA)) / 0.05);    // co 0.05 rad (~3 st)
    for (int i = 1; i < steps; ++i) {
        double t = (double)i / steps;
        P3 d{ prevN.x + t * (n.x - prevN.x), ... };                       // normalna posrednia
        double len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        P3 q{ prevP.x + t * (p.x - prevP.x), ... };                       // punkt posredni
        segs.back().push_back(tipAt(q, { d.x / len, d.y / len, d.z / len }));
    }
}
segs.back().push_back(c);
prevP = p;
prevN = n;
```

Od 2026-12-06 punkty łuku nie idą od razu do `path.moveTo`, tylko do bieżącego kawałka linii (`segs.back()`), tak jak zwykłe punkty. Kolejność kawałków wybiera potem `nearestOrder`.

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

Kod: `PathGenerator.cpp:249–282`, początek `cornersK08`.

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

Kod: `PathGenerator.cpp:285–316`, a algorytm przecięć w `Intersection.cpp` (z MG1).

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

## Część 7: kolejność kawałków i `generatePaths`

### Kolejność kawałków: `nearestOrder` (`PathGenerator.cpp:221–238`)

Do 2026-12-06 ten kod był na końcu `cornersK08` i układał tylko odcinki krzywych przecięć. Teraz jest osobną funkcją, bo tak samo układa kawałki linii w 3a: od 2026-12-10 wszystkie kawałki całego płatu naraz (części 8.5 i 9.3). `cornersK08` kończy się wywołaniem `nearestOrder(path, segs);`.

```cpp
// kawalki po kolei: nastepny ma koniec najblizej kulki (patrzac z gory)
static void nearestOrder(BallPath& path, std::vector<std::vector<P3>>& segs) {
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
}
```

To metoda **zachłanna („najbliższy sąsiad”)**:
1. Kulka stoi tam, gdzie właśnie skończyła (`path.last`): po poprzednim płacie albo, dla krzywych przecięć, po całej 3a.
2. Spośród nieużytych kawałków szukam tego, którego **początek albo koniec** jest najbliżej, patrząc z góry (XY).
3. Jeśli bliżej jest koniec, odwracam kawałek.
4. Pierwszy punkt kawałka idzie przejazdem (`moveTo(..., true)`), a reszta prosto.
5. Powtarzam, aż wszystkie kawałki zostaną użyte.

- **Krzywe przecięć:** odcinki jednej linii styku stykają się końcami (część 6), więc metoda łączy je po kolei, a przejazd między nimi jest bardzo krótki.
- **Linie płatu:** na ściance bez przerw wychodzi zwykły zygzak, a z końca ścianki kulka przechodzi na najbliższą ściankę. Na maszcie, którego linie przerywa kadłub, kulka robi najpierw wszystkie kawałki po jednej stronie kadłuba (ze wszystkich ścianek), przejeżdża nad nim raz i robi kawałki po drugiej stronie (część 9.3).
- **Remisy:** gdy dwa końce są dokładnie tak samo daleko (np. sąsiednie linie po obu stronach, po 0,45 mm), wygrywa pierwszy na liście. Obliczenia w `float` mogą wtedy dać inny wybór niż kopia w Pythonie; długość ścieżki prawie się nie zmienia.

To nie jest najkrótsza możliwa trasa, ale jest prosta i wystarcza.

### `generatePaths` (`PathGenerator.cpp:419`)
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
    ... create_directories, save x 3 ...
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
5. **Zapis:** trzy pliki, każdy `save` dopisuje do logu „Zapisano …” albo „Blad zapisu …”.

```cpp
save(roughingK16(hm, m), "1.k16");
PathWriter f10; // jednym plikiem: obwiednia na 3 poziomach od gory, potem podstawka; miedzy etapami frez zostaje poza klockiem
f10.add(0.0, 0.0, m.safeZ);
for (double z : { 27.0, 19.5, m.baseZ }) // burta kadluba (do 35.9) po <= 9 mm; 19.5 tuz nad masztem
    contourF10(surfaces, patchesU, patchesV, z, m, f10);
baseF10(hm, m, f10);
f10.add(f10.last().x, f10.last().y, m.safeZ); // uniesienie na koniec
save(f10, "2.f10");
save(finishK08(surfaces, patchesU, patchesV, maps, hm, m), "3.k08");
```

**Jeden plik na frez (uwaga 6, część 8.1):** obwiednie i podstawka F10 dopisują się do jednego `PathWriter` i idą do `2.f10`. Każdy etap (obwiednia na jednym poziomie, podstawka) zaczyna się i kończy poza klockiem, a między etapami frez jedzie poza klockiem bez podnoszenia. Na 70 jest tylko początek i koniec pliku (część 9.1). Tak samo 3a i 3b to ten sam frez, a `cornersK08` dopisuje się do tej samej ścieżki (`BallPath`) w `3.k08`. Kulka po liniach po płatach jedzie od razu w kąty, bez wyjeżdżania i drugiego wjazdu.

---

## Część 8: poprawki po uwagach prowadzącego (2026-12-06)

Po oddaniu ścieżek prowadzący dał 6 uwag i wszystkie dotyczą skrócenia ścieżek. Robiliśmy je małymi krokami, a użytkownik testował każdy krok w lab1.

> **Od 2026-12-10 część z tego jest zmieniona (część 9):** kolejność w `2.f10` (8.1, 8.2), pionowe ścianki (8.4), kolejność kawałków (8.5) i przejazdy `BallPath` (8.7). Opisy niżej zostają jako historia; co jest teraz, mówi część 9 i części 0–7. Kolumna „Gdzie” w tabeli podaje obecne miejsca w kodzie (2026-12-14).

| Uwaga | Co zrobione | Gdzie | Opis |
|---|---|---|---|
| 6: ten sam frez w jednym pliku | `2.f10` = podstawka + obwiednia, dokładna to `3.k08` | `generatePaths`, `baseF10`, `contourF10` | 8.1 |
| 5: podstawka zygzakiem | nowy `baseF10` | `PathGenerator.cpp:48` | 8.2 |
| 2: pionowe burty kadłuba i frez płaski | burty pionowe w kopii modelu; robi je obwiednia F10, a K08 tylko najniższą linię tam, gdzie F10 nie dojdzie | `ship-model-paths.json`, `PathGenerator.cpp:355–366` (od 2026-12-10 K08 pomija całą ściankę, 9.2) | 8.3, 8.4 |
| 4: dziób wsunięty w kadłub | dziób przesunięty o 4 mm w kopii modelu | `ship-model-paths.json` | 8.3 |
| 1: maszt przechodzi przez kadłub | linia K08 przerwana tam, gdzie inny płat podnosi kulkę; kawałki układa `nearestOrder` | `PathGenerator.cpp:387`, `:221` | 8.5 |
| 3: gęste linie K08 przy podstawce | przyczyna znaleziona i zmierzona; skracania linii nie robimy | — | 8.6 |
| (kontrola końcowa) wcięcia na przejazdach obok pionowych burt | stromy start i koniec przejazdu poprawione | od 2026-12-10 most, `BallPath.cpp:31–37` (9.3) | 8.7 |

Uwagę 1 („podzielić na dwie części”) zrobiliśmy w kodzie, a nie w modelu: model zostaje, a linie masztu dzielą się same tam, gdzie przechodzą pod kadłubem. To samo usuwa jazdę po kadłubie i maszcie z linii żagla i dziobu.

### 8.1 Jeden plik na frez (uwaga 6)

Kod jest w `generatePaths` (część 7):
- `baseF10` i `contourF10` nie zwracają już własnego `PathWriter`, tylko dopisują punkty do wspólnego `f10`;
- `f10` zaczyna się w (0, 0, 70), potem idzie podstawka, a zaraz po niej obwiednia;
- podstawka kończy się w prawym dolnym rogu poza klockiem, (82, −82, 15), a obwiednia zaczyna dokładnie tam (część 0, punkt 6, krok 4). Między nimi frez nie podnosi się na 70 i nie zjeżdża drugi raz.
- **Od 2026-12-10:** najpierw obwiednie na trzech poziomach, a na końcu podstawka. Między etapami frez przejeżdża poza klockiem, bez podnoszenia na 70 (część 9.1).

Pliki to teraz `1.k16`, `2.f10` i `3.k08`.

### 8.2 Podstawka zygzakiem (uwaga 5, `baseF10`)

**Co było:** grzebień. Na każdej linii frez wjeżdżał od brzegu do modelu i wracał **tą samą drogą**, z lewej i z prawej strony. Każdy odcinek przy modelu był więc przejechany dwa razy (4,81 m).

**Co jest:** każdy odcinek tylko raz. Linie są te same co wcześniej: 17 linii y = −75 + k · 9,375 (odstęp 150/16 < 2R − ε = 9,5).

Pomocnicze lambdy:
- **`go(x, y)`:** dopisuje punkt na Z 15 i pamięta położenie freza (`px`, `py`); ten sam punkt dwa razy nie trafia do pliku.
- **`reach(y, s)`:** dokąd frez dojedzie po linii y od strony s (−1 lewa, +1 prawa). Startuje z x = s · 82 i idzie co 0,5 mm do środka, dopóki następny krok nie jest `nearModel`. Na linii bez modelu dojeżdża do drugiego brzegu, x = −s · 82.
- **`freeY(x, y0, y1)`:** czy krok w Y z y0 do y1 przy stałym x nie wchodzi w model (`nearModel` co 0,5 mm wzdłuż kroku).
- **`outside(x, y)`:** przejazd poza klockiem na bok x. Jeśli frez jest po drugiej stronie, objeżdża klocek przez y = ±82 (bliższa krawędź), a potem jedzie do (x, y).
- **`zigzag(ks, s)`:** jedzie po liniach z listy `ks` od strony s, na zmianę do modelu i z powrotem.

```cpp
for (int k : ks) {
    double y = ys[k], a = reach(y, s);
    if (std::abs(px - s * edge) < 1e-9) { // poza klockiem: krok w Y i do modelu
        go(s * edge, y);
        go(a, y);
        continue;
    }
    // przy modelu: krok w Y blizej brzegu z dwoch koncow, cofany az nie wchodzi w model
    double x = s * px > s * a ? px : a;
    while (s * x < edge && !freeY(x, py, y)) x += s * c;
    go(x, py);
    go(x, y);
    go(a, y);
    go(s * edge, y);
}
if (std::abs(px) < edge) go(s * edge, py); // wyjazd poza klocek
```

Na każdej linii są dwa przypadki:
1. **Frez stoi poza klockiem** (po wyjeździe z poprzedniej linii): krok w Y poza klockiem i wjazd do modelu, do `a`.
2. **Frez stoi przy modelu** (po wjeździe na poprzedniej linii): krok w Y przy modelu, wjazd na nowej linii do jej `a` i wyjazd poza klocek.
   - Krok w Y robię przy tym z dwóch końców (`px` i `a`), który jest bliżej brzegu, bo tam jest wolne miejsce.
   - Jeśli krok i tak zahacza o model (`freeY`), cofam go o 0,5 mm w stronę brzegu, aż przestanie.

Linia bez modelu wychodzi przy tym w całości: frez przejeżdża ją z jednego brzegu na drugi, a następną z powrotem.

```
   widok z góry, przejście 1 (od lewej, s = −1)

        x = −82                         model
   y3   ←──────────────────────┐        ▓▓▓▓
                               │ krok przy modelu (freeY)
   y2   ┌─────────────────────→┘       ▓▓▓▓▓▓
        │ krok poza klockiem
   y1   └←─────────────────┐          ▓▓▓▓▓▓▓
                           │ krok przy modelu (freeY)
   y0   ──────────────────→┘         ▓▓▓▓▓▓▓▓
```

**Całość:**
1. Start (0, 0, 70) → (−82, −75, 70) → zjazd na 15 poza klockiem.
2. **Przejście 1 (z lewej):** wszystkie linie od dołu do góry (`left` = 0…16).
3. **Przejście 2 (z prawej):** tylko linie, na których jest model, czyli te, na których przejście 1 nie dojechało do prawego brzegu (`reach(y, −1) < edge`), od góry do dołu (`right`). Do prawej strony frez dojeżdża poza klockiem (`outside`).
4. Koniec w prawym dolnym rogu (82, −82, 15), poza klockiem. Stąd do 2026-12-10 startowała obwiednia (8.1). Teraz podstawka jest ostatnia w `2.f10`. Zaczyna w lewym dolnym rogu (−82, −82) poza klockiem, a po niej `generatePaths` podnosi frez na 70 (część 9.1).

**Bezpieczeństwo:** frez jedzie tylko poziomo na Z 15. Jedyny ruch w dół to zjazd na początku, poza klockiem. Każdy ruch przy modelu (wjazd, krok w Y) jest sprawdzony przez `nearModel` z zapasem 0,75 mm, tak jak w starym grzebieniu.

**Wynik (Python, sprawdzony na pliku):** podstawka 4,81 → 2,79 m, cały F10 5,60 → 3,42 m. Oś F10 jest co najmniej 5,000 mm od modelu, a cała podstawka jest pokryta.

### 8.3 Kopia modelu `ship-model-paths.json` (uwagi 2 i 4)

Zmiany modelu robimy tylko na kopii `CAD/models/ship-model-paths.json`. Kopię zrobił skrypt w Pythonie (`make_paths_model.py`, w folderze tymczasowym sesji, **nie ma go w projekcie**). Skrypt czyta `ship-model.json`, zmienia współrzędne x i z wybranych punktów kontrolnych (y, czyli wysokość, zostaje), zachowuje resztę pliku bez zmian (także końce linii CRLF) i zapisuje kopię. Zmienione są 92 punkty.

**Kadłub (siatka punktów 7 × 13, zawinięta w v).** Rzędy v siatki:

| Rzędy v | Ścianka | Uwagi |
|---|---|---|
| 0–3 | burta sc0 | rząd 0 to krawędź pokładu, rząd 3 to krawędź spodu (na podstawce) |
| 3–6 | spód sc1 | leży na podstawce |
| 6–9 | burta sc2 | rząd 6 na podstawce, rząd 9 to krawędź pokładu |
| 9–12 | pokład sc3 | rząd 12 to ten sam punkt co rząd 0 |

Zmiany (56 punktów, każdy z 7 punktów w kierunku u osobno):
- rzędy 0, 1, 2 dostają x i z rzędu 3 → burta sc0 stoi pionowo nad krawędzią spodu;
- rzędy 7, 8, 9 dostają x i z rzędu 6 → burta sc2 stoi pionowo;
- rzędy 10 i 11 (środek pokładu) leżą w 1/3 i 2/3 drogi między nowymi krawędziami pokładu (rząd 9 i rząd 0).

Skutki:
- **obrys przy podstawce się nie zmienia** (decyzja użytkownika), więc obwiednia F10 i podstawka dalej pasują;
- burty były pochylone o ok. 9° (3,3 mm na 20,9 mm wysokości), teraz są pionowe, a pokład jest do 3,3 mm szerszy z każdej strony;
- pionowe burty robi obwiednia F10 bokiem freza (8.4).

**Dziób (uwaga 4).** Wszystkie 36 punktów kontrolnych: z (model) − 0,4, czyli +4 mm w Y frezarki, w stronę kadłuba.
- Wcześniej między dziobem a czołem kadłuba był wąski klin, do którego frez F10 (R = 5) nie wchodził, więc zostawał tam materiał na podstawce.
- Po przesunięciu lewy dolny róg dziobu chowa się 0,36 mm w kadłubie, a górna krawędź dziobu wychodzi z czoła kadłuba (X 53,5). Klin znika.
- Miejsce na podstawce poza zasięgiem F10 przy dziobie: 12,2 → 2,3 mm² (cały model: 21,4 → 11,5 mm²). Przesunięcie o 4,5 albo 5 mm nic więcej nie daje.
- Zostają tylko kąty wklęsłe, w które frez R = 5 fizycznie nie wejdzie: kąt ok. 98° przy wyjściu dziobu z czoła kadłuba i kąty 90° maszt–kadłub.

### 8.4 Pionowe ścianki: F10, a K08 tylko tam, gdzie F10 nie dojdzie (uwaga 2)

> **Od 2026-12-10 zmienione (część 9.2):** K08 pomija pionowe ścianki w całości, a do burty nad innymi płatami dochodzi F10 na wyższych poziomach (9.1). Warunek „pionowa na podstawce” został; `flip`, `taken` i `nearModel` w `finishK08` są usunięte.

Kod (stan z 2026-12-06): `PathGenerator.cpp:341–354` (czy ścianka jest pionowa) i `:379–382` (warunek w pętli, część 2).

```cpp
// pionowa scianka stojaca na podstawce - robi ja F10, K08 tylko tam, gdzie F10 nie dojdzie
bool vertical = true;
double low = 1e30;
for (int a = 0; a <= 8; ++a)
    for (int b = 0; b <= 8; ++b) {
        double u = (a + 0.5) / 9.0, v = (j + b / 8.0) / pv;
        low = std::min(low, m.toMachine(S->eval(u, v)).z);
        if (b > 0 && b < 8 && !(std::abs(m.dirToMachine(S->du(u, v).cross(S->dv(u, v)).normalize()).z) < 0.01))
            vertical = false;
    }
const bool f10 = vertical && low < m.baseZ + 0.01;
// czy v rosnie w dol scianki - wtedy linie od k = lines, zeby isc od dolu
const bool flip = f10 && m.toMachine(S->eval(0.5, (j + eps) / pv)).z > m.toMachine(S->eval(0.5, (j + 1 - eps) / pv)).z;
std::vector<bool> taken(us.size(), false); // pionowa scianka: punkt u ma juz nizsza linie
...
// w petli po punktach linii, po sprawdzeniu lift:
if (f10) { // tylko najnizszy punkt, do ktorego F10 nie dojdzie - wyzej burte zbiera bok freza
    if (taken[iu] || !nearModel(others, m, p.x + flatR * n.x, p.y + flatR * n.y)) { jump = true; continue; }
    taken[iu] = true;
}
```

**Kiedy ścianka jest „pionowa na podstawce” (`f10`):**
- **Próbki:** 9 × 9 punktów ścianki j. W u środki dziewięciu przedziałów, w v od krawędzi do krawędzi.
- **Pionowa:** normalna ma |Z| < 0,01 we wszystkich punktach wewnątrz ścianki (b = 1…7). Na samych krawędziach (b = 0 i 8) normalnej nie sprawdzam, bo tam liczy się już sąsiednia ścianka.
  - `!(... < 0.01)` zamiast `>= 0.01`: gdy normalnej nie da się policzyć (NaN), ścianka nie jest uznana za pionową.
- **Stoi na podstawce:** najniższy punkt ma Z < 15,01.
- Takie ścianki to obie burty kadłuba (sc0, sc2) i oba boki żagla (sc1, sc3), które były pionowe już w oryginale.

**Dlaczego robi ją F10:** obwiednia jedzie na Z 15 dokładnie R od podstawy ścianki, a ścianka jest pionowa, więc bok freza dotyka jej na całej wysokości. Przy ścianie zostaje po K16 najwyżej ok. 21,9 mm materiału, mniej niż długość części skrawającej w lab1 (40 mm).

**Gdzie F10 nie dojdzie:** tam, gdzie przed ścianką leży inny płat (dziób, żagiel, maszt). F10 stoi na Z 15 i trzyma się co najmniej R + 0,75 mm od modelu, więc do ścianki nie podjedzie.
- `nearModel(others, m, p + flatR · n)` sprawdza dokładnie to: czy F10 postawiony R od ścianki (n jest poziome) wszedłby w **inny** płat (mapa `others`, bez obrabianego płatu).
- Jeśli nie wszedłby, ten punkt zrobi F10 i K08 go pomija.

**Co robi wtedy K08:** w każdej kolumnie u bierze tylko **najniższy** punkt, którego inny płat nie podnosi o więcej niż 0,5 mm (warunek `lift` z 8.5).
- `flip`: linie ścianki idą od dołu. W kadłubie v na burcie sc0 rośnie w dół, a na sc2 w górę.
- `taken[iu]`: w tej kolumnie jest już niższy punkt, więc wyższe pomijam.
- Ścianki nad tą linią nie trzeba robić kulką: kulka jedzie R od niej, więc część walcowa freza nad kulką (skrawająca do 40 mm) zbiera ją bokiem, tak jak F10.

**Historia:**
- **Krok 2 (2026-12-06):** K08 pomijał takie ścianki w całości. Linie K08 (szacunek w Pythonie) 15,8 → 11,0 m.
- **Uskok przy dziobie (zauważony w lab1 wieczorem 2026-12-06):** przy X ≈ 35–39, Y ≈ 9,6–11 zostawał przy burcie pasek materiału prawie do wysokości pokładu, do 11,4 mm nad modelem. W lab1 wyglądało to jak burta wypchnięta do krawędzi dziobu. Przyczyny:
  - tuż przed burtą leży tam wąski, niski pas dziobu, więc F10 nie dojdzie;
  - krzywej przecięcia kadłub–dziób tam nie ma, bo pas dziobu jest węższy niż kulka: kulka dotykająca burty stoi już za krawędzią dziobu;
  - K08 burtę pomijał.

  Przy żaglu i maszcie tego problemu nie było, bo tam burtę zbierają krzywe przecięć.
- **Rozważone warianty** (Python, linie 3a): wszystkie linie ścianki tam, gdzie F10 nie dojdzie: +2,0 m; to samo, ale tylko gdy pod środkiem kulki nie ma innego płatu: +1,1 m; tylko najniższy punkt (wybrany): +0,47 m. Wszystkie trzy usuwają uskok tak samo, a przy maszcie i żaglu nic nie zmieniają.
- **Wynik** (pliki z 21:44, sekcja 13): pasek przy dziobie 11,4 → 2,4 mm, czyli zwykłe zaokrąglenie kulki r = 4. Przy maszcie i żaglu bez zmian (przy samej burcie do 5,8 i 4,5 mm, kąty, do których nie wejdzie ani F10, ani kulka). `3.k08` 9,16 → 9,66 m. Wcięć ponad 0,01 mm nie ma, pionowo w dół nad klockiem nic. Użytkownik przetestował w lab1 (2026-12-06).

### 8.5 Przerwy w liniach i kolejność kawałków (uwaga 1)

**Problem.** Linia K08 idzie wzdłuż u przez cały płat. Maszt z płetwą leży częściowo pod kadłubem, więc każda linia masztu przechodzi pod kadłubem. Tam `tipAt` podnosi kulkę na kadłub (mapa `others`) i kulka jedzie po już obrobionym kadłubie, raz na każdą linię. Tak samo linie żagla i dziobu jeździły po kadłubie i maszcie.

**Rozwiązanie w dwóch częściach.**

1. **Przerwa w linii** (`finishK08`, część 2):

   ```cpp
   const double lift = 0.5; // o ile inny plat moze podniesc kulke
   ...
   P3 c = tipAt(p, n);
   if (c.z > p.z + r * n.z - r + lift) { jump = true; continue; } // kulka wjezdza na inny plat - przerwa
   ```

   - `p.z + r · n.z − r` to czubek kulki dotykającej swojego płatu, czyli przed podniesieniem przez `others`.
   - Jeśli inny płat podniósł kulkę o więcej niż 0,5 mm, kulka w tym miejscu **nie dotyka** swojego płatu, tylko jedzie po innym. Taki punkt niczego nie obrabia na swoim płacie, więc go pomijam i robię w linii przerwę.
   - Do 0,5 mm punkt zostaje. `tipAt` opuszcza kulkę na mapę `others` z promieniem `big = r + 0.5`, więc przy kącie z innym płatem kulka bywa trochę podniesiona, choć nadal obrabia swój płat. Przy progu 0 linia kończyłaby się za wcześnie przed kątem. Sam kąt robią krzywe przecięć (części 4–7).
2. **Kolejność kawałków** (`nearestOrder`, część 7): po zebraniu kawałków całej ścianki kulka zawsze jedzie do kawałka, którego koniec jest najbliżej. Na maszcie wychodzi z tego: najpierw zygzakiem wszystkie kawałki po jednej stronie kadłuba, jeden przejazd nad kadłubem, potem kawałki po drugiej stronie.

**Ile przejazdów nad kadłubem zostało:** maszt ma 3 przejazdy, po jednym na ściankę (kolejność jest liczona osobno dla każdej ścianki). Kolejność liczona dla całego płatu dałaby 1 przejazd i 0,12 m krócej, ale użytkownik zdecydował zostawić wersję ze ściankami (2026-12-06). **Od 2026-12-10 kolejność jest liczona dla całego płatu** i maszt ma 1 przejazd nad kadłubem (część 9.3).

**Wynik (Python, kopia `finishK08`, część 3a):**

| Płat | Skrawanie przed | Skrawanie teraz |
|---|---|---|
| kadłub | 5,89 m | 5,89 m |
| maszt + płetwa | 2,85 m | 0,77 m |
| dziób | 0,74 m | 0,12 m |
| żagiel | 3,20 m | 1,12 m |
| **cała 3a z przejazdami** | **13,07 m** | **8,64 m** |

W pliku z C++ 3a ma 8,61 m, a cały `3.k08` 9,14 m (po poprawce przejazdów z 8.7: 9,16 m, po najniższej linii przy burtach z 8.4: 9,66 m).

### 8.6 Zagęszczenie linii K08 przy podstawce (uwaga 3)

**Przyczyny:**
1. **Pochyłe burty kadłuba.** Linie leżały na nich co ok. 1 mm w 3D, ale burta była stroma, więc z góry (tak jak widać w lab1) wyglądały na odległe o ok. 0,15 mm, w pasie ok. 3 mm przy podstawce. Ta przyczyna zniknęła razem z burtami (8.3, 8.4).
2. **Liczba linii z najszerszego miejsca ścianki** (część 2, „Ile linii na ściankę”). Tam, gdzie ścianka się zwęża, linie zbiegają się bliżej niż 1 mm.

**Pomiar po poprawkach 8.1–8.5** (Python, długość skrawania, przy której sąsiednia linia jest bliżej niż 0,5 mm w 3D):

| Gdzie | Linii na ściance | Odstęp < 0,5 mm |
|---|---|---|
| pokład kadłuba, oba końce (nisko, przy podstawce) | 46 | 1,60 m |
| żagiel, czubek | 37 | 0,55 m |
| dziób | 11 | 0,07 m |

Boki masztu wyglądają gęsto tylko z góry, bo są strome. W 3D linie są tam co 0,5–1 mm, czyli tak, jak trzeba.

**Rozważone skracanie linii:** linia k byłaby pomijana tam, gdzie linie k ± 2^t (t to liczba dzielników 2 w k) są bliżej niż 1 mm. Odstęp zostałby najwyżej 1,000 mm, a 3a skróciłaby się z 8,54 do 7,49 m. **Decyzja użytkownika (2026-12-06): nie robimy.** Odstęp linii i tak nigdzie nie przekracza 1 mm, a cały `3.k08` (9,66 m) jest już ponad dwa razy krótszy od przykładu prowadzącego (20,1 m).

### 8.7 Przejazdy obok pionowych burt (kontrola końcowa)

> **Od 2026-12-10 zastąpione mostem (część 1, krok 2, i część 9.3).** Z tej poprawki została zasada zjazdu z punktu 0,5 mm za `p`, jeśli tam luźniej.

Kontrola końcowa plików z 15:46 znalazła w `3.k08` 5 wcięć kulki w model. Wszystkie były na początku albo na końcu przejazdu (`BallPath`) do odcinka krzywej przecięcia. Najgłębsze miało 0,41 mm, w krawędź pokładu przy maszcie (linia 18684 → 18685), pozostałe najwyżej 0,02 mm.

- **Przyczyna:** przejazd kończył się nad kadłubem, a kulka zjeżdżała do `p` ok. 17 mm w dół na 0,5 mm w bok. Od kiedy burty są pionowe (8.3), punkt krzywej przecięcia przy podstawie burty leży dokładnie r od burty, a ostatni punkt pośredni o 0,5 mm bliżej niej, nad pokładem. Ukośny zjazd między nimi przechodzi przez krawędź pokładu.
- **Dlaczego tylko krzywe przecięć:** punkty linii po płatach mają zapas od innych płatów (`tipAt` z kulką `big`), a punkty krzywych przecięć dotykają obu płatów dokładnie.
- **Poprawka** w `BallPath::moveTo` (w wersji z 2026-12-06 `BallPath.cpp:28` i `:31–34`):
  - stromo w górę: najpierw pionowo w górę nad punktem startu, potem w bok;
  - stromo w dół: zjazd do `p` z punktu 0,5 mm za `p`, ale tylko gdy tam jest luźniej, czyli przeszkoda jest z tyłu.
- **Wynik** (pliki z 20:15): wcięć ponad 0,01 mm w `3.k08` już nie ma (najbliżej 0,002 mm), ścieżka 9,14 → 9,16 m, pionowo w dół nad klockiem nic, najbardziej stromy zjazd 88,5°. Użytkownik przetestował w lab1 (2026-12-06).

### 8.8 Długości przed i po

| Plik | Przed (pliki z commita „old model”) | Po (2026-12-06) |
|---|---|---|
| K16 | `1.k16`: 7,42 m | `1.k16`: 7,46 m |
| F10 | `2.f10` + `3.f10`: 4,81 + 0,68 m | `2.f10`: 3,42 m |
| K08 | `4.k08`: 18,62 m | `3.k08`: 9,66 m |
| **razem** | **31,5 m** | **20,5 m** |

K16 zmienił się tylko przez kopię modelu (szerszy pokład przy pionowych burtach).

---

## Część 9: poprawki po uwagach prowadzącego (2026-12-10)

Uwagi są w [sekcji 1](#uwagi-prowadzącego). W skrócie: w lab1 wciąż widać fragmenty K08 jadące w dół i w poprzek kadłuba i nie wiadomo, skąd się biorą, a burtę kadłuba (ok. 2,5 cm) trzeba robić frezem płaskim na raty.

**Skąd się brały te fragmenty (diagnoza na plikach z 2026-12-06, 21:44).** Były to przejazdy `BallPath`, które szły „po modelu”: w górę po burcie, po pokładzie, w dół po drugiej burcie. W `3.k08` było ich 15 (ok. 1 m drogi):

| Skąd | Ile |
|---|---|
| najniższe linie K08 przy pionowych burtach (8.4), w tym 2 „szpilki”: ruch 1 mm wzdłuż burty, a nad nią 17 mm w górę i w dół | 5 |
| maszt: przejścia nad kadłubem na drugą stronę, po jednym na ściankę (8.5) | 4 |
| przejścia między płatami | 2 |
| krzywe przecięć (3b), w tym 1 szpilka | 4 |

Szpilki brały się z zapasu `big = r + 0.5` i ze zgrubnej mapy: punkty linii przy burcie leżą dokładnie r od burty, a mapa z większą kulką widziała burtę już w odległości 4,5 mm.

Zrobione są trzy zmiany, opisane niżej.

| # | Co | Gdzie | Po co |
|---|---|---|---|
| 9.1 | obwiednia F10 na trzech poziomach: Z 27, 19,5 i 15, potem podstawka | `contourF10` (parametr `z`), `generatePaths`, wjazd `baseF10`, `PathWriter` | burta na raty (≤ 9 mm na przejście) i F10 dochodzi do burty nad dziobem, masztem i żaglem |
| 9.2 | K08 pomija pionowe burty w całości | `finishK08` | znikają najniższe linie przy burtach i ich szpilki |
| 9.3 | przejazd prosto albo mostem; kolejność kawałków na cały płat | `BallPath::moveTo`, `finishK08` | nie ma jazdy po modelu; maszt przechodzi nad kadłubem raz |

### 9.1 Obwiednia F10 na trzech poziomach

**Problem.** Do 2026-12-10 obwiednia jechała tylko na Z 15. Bok freza zbierał burtę na całej wysokości naraz (do ok. 21 mm materiału po K16). Do tego tam, gdzie przed burtą leży niższy płat (dziób, maszt, żagiel), F10 na Z 15 nie podjeżdżał do burty, więc robiła ją kulka (8.4). Stąd linie K08 przy burtach i ich przejazdy.

**Rozwiązanie.** Ta sama obwiednia (część 0, punkt 6) na kilku wysokościach, od góry. Na wysokości `z` przeszkodą są tylko punkty modelu nie niższe niż `z`. Niższe płaty frez mija dnem, więc może podjechać do burty nad nimi.

```cpp
for (double z : { 27.0, 19.5, m.baseZ }) // burta kadluba (do 35.9) po <= 9 mm; 19.5 tuz nad masztem
    contourF10(surfaces, patchesU, patchesV, z, m, f10);
baseF10(hm, m, f10);
```

**Dlaczego te poziomy:**
- **27:** pokład ma najwyżej Z 35,9, więc pierwsze przejście bierze najwyżej ok. 9 mm burty.
- **19,5:** tuż nad masztem (przy burcie do 18,5 i 19,2) i żaglem (do 16,2), więc na tym poziomie frez podjeżdża do burty nad nimi. To też ≤ 9 mm poniżej 27.
- **15:** podstawka, jak wcześniej. Tu bierze ostatnie ≤ 4,5 mm burty i obchodzi cały model po krzywej przecięcia z podstawką.

Rozważone (symulacja materiału przy burcie w Pythonie, 0,3 mm od burty):

| Poziomy | Maszt i żagiel, burta sc0 | Dziób, X 35–39 | Burta sc2 przy maszcie |
|---|---|---|---|
| tylko 15 (bez linii K08 przy burcie) | 4,5 mm | 11,4 mm | 5,8 mm |
| 29 i 22 | 4,5 mm | 6,9 mm | 5,8 mm |
| 28 i 20 | 3,8 mm | 4,9 mm | 5,0 mm |
| **27 i 19,5 (wybrane)** | **3,7 mm** | **4,4 mm** | **3,9–4,5 mm** |

Dodatkowy poziom (np. 29, 22 i 19,5) nic więcej nie daje. Wybrane są więc 3 przejścia, tak jak sugerował prowadzący.

**Co zostaje przy burcie** (symulacja materiału w Pythonie na ścieżkach z emulacji, 0,3 mm od burty; prawdziwy `3.k08` różni się od nich tylko kilkoma punktami dziobu i dwoma niskimi mostami na żaglu, więc pomiaru nie powtarzałem): przy maszcie i żaglu 3,7 mm, przy dziobie (X 35–39) 4,4 mm, przy maszcie po stronie sc2 3,9–4,5 mm, przy czubku dziobu (X 50–53) 2,1 mm. To kąty wklęsłe burta–inny płat, w które nie wejdzie ani F10 (R = 5), ani kulka r = 4 po krzywej przecięcia. Prowadzący sam zakłada, że takie pozostałości zbierze obróbka wykańczająca. Przy dziobie jest gorzej niż 2,4 mm z 8.4, ale bez linii K08 przy burcie, które były źródłem dziwnych przejazdów.

**Wjazd i wyjazd.** Każdy etap `2.f10` zaczyna się i kończy poza klockiem, przed jego przednią krawędzią (y = −82, czyli 2 mm od klocka razem z promieniem freza).
- Etap zaczyna się przejazdem na wysokości poprzedniego etapu (`w.last().z`) do swojego punktu przed klockiem, a potem zjeżdża pionowo na swoją wysokość, wciąż poza klockiem.
- Podstawka zaczyna się tak samo, w lewym dolnym rogu (−82, −82).
- Na 70 frez jest tylko na początku pliku (0, 0, 70) i na końcu, po podstawce (`f10.add(f10.last().x, f10.last().y, m.safeZ)` w `generatePaths`).
- Nad klockiem F10 jedzie tylko poziomo.

Pierwsza wersja (pliki z 18:59) podnosiła frez na 70 po każdym etapie i zjeżdżała w tym samym miejscu. Było to zbędne, bo frez i tak stał poza klockiem (uwaga użytkownika). Teraz przejścia między etapami to krótki ruch poziomy i zjazd poza klockiem.

`PathWriter::add` nie dopisuje punktu identycznego z poprzednim. Dzięki temu np. wjazd podstawki zaraz po obwiedni na Z 15 nie daje ruchu o zerowej długości. W `1.k16` i `3.k08` takich punktów nie było, więc te pliki się nie zmieniają.

**Wynik (plik z 2026-12-14):** obwiednie 0,24 + 0,30 + 0,45 m, cały `2.f10` 3,42 → 4,23 m, 2075 linii (pliki z 18:59, z podnoszeniem po każdym etapie: 4,52 m). Oś freza na każdym poziomie jest co najmniej 4,999 mm od punktów modelu nie niższych niż dno freza (zaokrąglenie do 3 miejsc), a nad klockiem nie ma żadnego ruchu w dół.

### 9.2 K08 pomija pionowe burty w całości

```cpp
// pionowa scianka stojaca na podstawce - robi ja F10
bool vertical = true;
double low = 1e30;
... (te same próbki co w 8.4) ...
if (vertical && low < m.baseZ + 0.01) continue;
```

Warunek „pionowa i stoi na podstawce” jest taki sam jak w 8.4. Nie ma już `f10`, `flip`, `taken` ani `nearModel` w `finishK08`: ścianka jest albo cała obrabiana kulką, albo cała pominięta. Kod jest taki jak w kroku 2 z 2026-12-06 (8.4, „Historia”), zanim doszła najniższa linia.

Pominięte są obie burty kadłuba i oba boki żagla. Robi je obwiednia F10 z 9.1. Kąty burta–maszt i burta–żagiel dalej robią krzywe przecięć (3b), bo `cornersK08` nic tu nie zmienia.

### 9.3 Przejazdy prosto albo mostem, kolejność na cały płat

**Przejazdy (`BallPath::moveTo`, część 1, krok 2).** Do 1 mm zawsze prosto. Dłuższy przejazd: jeśli kulka na prostej nie zahacza o model, to prosto; jeśli zahacza, to most: pionowo w górę na h (0,5 mm nad najwyższym miejscem, gdzie zahacza), poziomo i zjazd do `p` z punktu 0,5 mm obok `p`, po tej stronie, gdzie nie ma przeszkody. Kulka opuszczana na mapę ma teraz zwykły promień r, a nie `big = r + 0.5`. Zapas na mapę daje 0,5 mm nad mostem.

Stara wersja liczyła wysokość w każdym punkcie pośrednim i miała dwie poprawki stromości (8.7). Nowa ma jedną pętlę sprawdzającą i najwyżej 2 dodatkowe punkty.

**Kolejność (`finishK08`).** Lista kawałków `segs` jest teraz wspólna dla całego płatu, a `nearestOrder` jest wołany raz, po wszystkich ściankach. Na maszcie kulka robi najpierw wszystkie kawałki po jednej stronie kadłuba i przechodzi nad kadłubem raz, a nie 3 razy.

**Przegląd przejazdów po zmianach.** Zrobiony na emulacji `3.k08`, która zna granice kawałków: 124 kawałki i tyle samo przejazdów. Prawdziwy plik z 2026-12-14 różni się w jednym miejscu: dwa dłuższe proste przejazdy na żaglu są w nim niskimi mostami. To linie 14558 i 14989, Z 16,2 → 16,7. Kulka na prostej ledwo dotyka tam mapy, a obliczenia w `float` dają inny wynik niż kopia w Pythonie (`double`). W prawdziwym pliku jest więc:
- 96 przejazdów do 1 mm (sąsiednie linie zygzaka);
- 7 dłuższych prosto (np. między kawałkami masztu i wzdłuż krzywej przecięcia przy żaglu);
- 21 mostów, z czego 8 wyższych niż 3 mm nad końcami, tych samych co w emulacji:

| Most | Długość w poziomie | Wysokość h | Dlaczego |
|---|---|---|---|
| kadłub → maszt | 63 mm | 34,9 | zmiana płatu, przejście nad kadłubem |
| maszt: jedna strona kadłuba → druga | 51 mm | 34,5 | jedyne przejście masztu nad kadłubem (uwaga 1 z 2026-12-06) |
| dziób: nad grzbietem dziobu | 15 mm | 21,0 | kawałki dziobu po obu stronach grzbietu |
| dziób → żagiel | 48 mm | 29,4 | zmiana płatu |
| 3b: wzdłuż burty sc0, obok masztu | 12 mm | 34,2 | prosta wzdłuż wypukłej burty zbliża się do niej na mniej niż r, a po drodze stoi maszt |
| 3b: wzdłuż burty sc0, od żagla do dziobu | 21 mm | 29,8 | jw. |
| 3b: przejście na drugą stronę kadłuba | 66 mm | 32,3 | krzywe przecięć po różnych stronach kadłuba |
| 3b: przejście na drugą stronę kadłuba | 103 mm | 35,3 | jw. |

Zjazdy mostów są prawie pionowe: 7 zjazdów powyżej 85°, najbardziej stromy 88,6°, pionowych 0. Wcześniej takich zjazdów było 16. Każdy most to w lab1 trzy proste odcinki: w górę, poziomo tuż nad modelem i w dół. Nie ma już jazdy po modelu w poprzek kadłuba.

**Inne rzeczy z przeglądu (emulacja):** jest tylko 1 kawałek krótszy niż 3 mm (czubek dziobu przy podstawce, 1,9 mm). Wjazd K08 zjeżdża poza klockiem na 15, a potem robi most poza klockiem (w górę do ok. 20 i poziomo nad dziób). To zwykła reguła mostu, a ruch jest poza materiałem.

**Wynik (plik z 2026-12-14):** `3.k08` 9,66 → 9,09 m, 17384 linii. Wcięć kulki w model ponad 0,01 mm nie ma (sprawdzone dokładnie, odcinek po odcinku), pionowo w dół nad klockiem nic.

### 9.4 Długości

| Plik | Po 2026-12-06 (pliki z 21:44) | Po 2026-12-10 (pliki z 2026-12-14) |
|---|---|---|
| `1.k16` | 7,46 m | 7,46 m (bez zmian) |
| `2.f10` | 3,42 m | 4,23 m |
| `3.k08` | 9,66 m | 9,09 m |
| **razem** | **20,5 m** | **20,8 m** |

---

## 13. Wyniki sprawdzeń

Sprawdzenia robiłem skryptami w Pythonie. Skrypty czytały wygenerowane pliki i model z JSON-a. Leżały w tymczasowym folderze sesji, **nie ma ich w projekcie**. W nowej sesji trzeba by je napisać od nowa, jeśli będą potrzebne.

### Pliki z 2026-12-14 (po części 9)

Pliki wygenerował użytkownik w CAD 2026-12-14 o 8:28; te same są w `CAD/paths/jacakp3.zip`.
- Przed zbudowaniem programu `2.f10` i `3.k08` odtworzyłem w Pythonie kopią nowego kodu C++ (emulacja). Krzywe przecięć wziąłem wtedy z pliku z 21:44, bo `cornersK08` się nie zmienił.
- Prawdziwy `2.f10` ma tyle samo linii i tę samą długość co emulacja.
- Prawdziwy `3.k08` ma 4 linie mniej i 2 niskie mosty więcej (część 9.3).
- `1.k16` i `3.k08` są bajt w bajt takie same jak w plikach z 2026-12-10, 18:59, więc sprawdzenia z tamtych plików ich dotyczą.

| Plik | Linii | Format | Pierwszy / ostatni punkt | Długość | Ruch w dół nad klockiem | Najbliżej modelu |
|---|---|---|---|---|---|---|
| `1.k16` | 6843 | OK | (0, 0, 70) / Z 70 | 7,46 m | nie pionowy, max 84,7° | brak wcięć (dokładnie) |
| `2.f10` | 2075 | OK | (0, 0, 70) / (82, −82, 70) | 4,23 m | żaden | oś ≥ 4,999 mm od punktów nie niższych niż dno |
| `3.k08` | 17384 | OK | (0, 0, 70) / Z 70 | 9,09 m | 0 pionowych, max 88,6°, 7 ponad 85° | brak wcięć ponad 0,01 mm (najbliżej 0,002 mm) |

- **`2.f10`:** zjazdy pionowe są 3 (z 70 na 27, z 27 na 19,5, z 19,5 na 15), wszystkie poza klockiem w y = −82. Podstawka zaczyna się już na Z 15. Na 70 frez jest tylko na początku i na końcu pliku.
- **`3.k08`:** ok. 124 przejazdy, w tym 21 mostów (8 wysokich). Przegląd jest w części 9.3.
- **Format:** we wszystkich trzech plikach kolejne numery, 3 miejsca po przecinku i CRLF w każdej linii.
- **Materiał przy burtach** (emulacja, 0,3 mm od burty): maszt i żagiel 3,7 mm, dziób X 35–39 4,4 mm, czubek dziobu 2,1 mm, burta sc2 przy maszcie 3,9–4,5 mm (część 9.1).
- **Wcześniejszy wynik −1,6 mm dla K16** (sprawdzenie z mapy 0,25 mm przy pionowej burcie) to błąd przybliżenia mapy. Dokładne sprawdzenie odcinek po odcinku nie daje żadnego wcięcia.

Tabele niżej dotyczą plików z 2026-12-06, 21:44.

### Kontrola końcowa (2026-12-06, pliki z 21:44, model `ship-model-paths.json`)

| Plik | Linii | Format (`N<nr>G01X..Y..Z..`, 3 miejsca, kolejne numery, CRLF, ASCII) | Pierwszy punkt | Z | Długość |
|---|---|---|---|---|---|
| `1.k16` | 6843 | OK | (0, 0, 70) | 16–70 | 7,46 m |
| `2.f10` | 991 | OK | (0, 0, 70) | 15–70 | 3,42 m |
| `3.k08` | 19467 | OK | (0, 0, 70) | 15–70 | 9,66 m |

- **K16:** dwie warstwy (Z 33 i 16), linie wzdłuż X. Najniżej Z 16, więc frez nie dotyka podstawki.
- **F10:** linie podstawki co 9,375 mm (< 2R − ε = 9,5), wjazd z boku, obwiednia po krzywej przecięcia z podstawką. Nad klockiem frez jedzie tylko poziomo na Z 15.
- **K08:** linie po parametryzacji i krzywe przecięć, nigdy niżej niż Z 15. Linie najwyżej co 1 mm.

### Wcięcia w model
Metoda: frez przesuwany po całej ścieżce co 0,25 mm i porównany z dokładnymi punktami modelu.

| Plik | Wynik |
|---|---|
| `1.k16` (kulka r = 8) | brak wcięć |
| `2.f10` (oś na Z 15) | brak, oś co najmniej 5,000 mm od modelu |
| `3.k08` (kulka r = 4) | brak wcięć ponad 0,01 mm (najbliżej 0,002 mm) |

Historia K08:
- przed poprawkami z części 0 i 3: do 0,05 mm (grzbiet dziobu, styki maszt–żagiel i kadłub–maszt, załamanie kadłuba); po `ballTipZ` z najbliższym punktem kratki (część 0, punkt 4) i obrocie kulki na krawędzi (część 3): nic;
- po pionowych burtach (część 8.3) wróciło 5 wcięć na końcach przejazdów, najgłębsze 0,41 mm; po poprawce przejazdów (część 8.7): nic;
- po najniższej linii przy burtach (część 8.4, pliki z 21:44): dalej nic.

### Materiał na modelu po K08
Pomiar ze starego modelu (pliki z 2026-12-04), na kopii modelu nie powtarzany:
- ponad 0,1 mm zostawało na 9,5 mm², a ponad 0,5 mm na **1,2 mm²**;
- najgorzej było w (32,5; 8,5), przy podstawie: 0,84 mm. To kąt, do którego kulka r = 4 nie sięga.

### Materiał przy pionowych burtach kadłuba
Metoda: punkty 0,3 i 0,8 mm na zewnątrz od podstawy burty, co ok. 0,25 mm wzdłuż burty; wysokość materiału po wszystkich plikach minus wysokość modelu w tym punkcie.

| Gdzie | Przy burcie (0,3 mm) | 0,8 mm od burty | Dlaczego |
|---|---|---|---|
| przy dziobie, X 35–39 | 2,4 mm (przed 8.4: 11,4 mm) | 1,5 mm | zaokrąglenie kulki r = 4 nad pasem dziobu |
| żagiel i maszt, burta sc0, X −17,5…20,5 | do 4,5 mm | do 3,5 mm | kąty burta–żagiel i burta–maszt: F10 (R = 5) się nie zmieści, kulka zostawia zaokrąglenie |
| maszt, burta sc2, X −18…−4,3 | do 5,8 mm | do 4,2 mm | jw., kąty 90° burta–maszt |
| reszta burt | poniżej 0,5 mm | | robi ją F10 |

### Ruchy pionowo w dół (najważniejszy wymóg)
Wszystkie ruchy pionowo w dół (90°) to zjazdy **poza klockiem**, co najmniej 2 mm od niego (z promieniem freza).

| Plik | Ile | Gdzie |
|---|---|---|
| `1.k16` | 2 | linie 3 i 3423, x = −85 |
| `2.f10` | 1 | linia 3, zjazd przed podstawką w (−82, −75) |
| `3.k08` | 1 | linia 3, y = −81 |

### Najbardziej strome zjazdy nad klockiem

| Plik | Najbardziej stromy zjazd |
|---|---|
| K16 | 84,7° |
| F10 | brak, nad klockiem frez jedzie tylko poziomo na Z 15 |
| K08 | 88,5°; ponad 85° jest 16 zjazdów, wszystkie na końcach przejazdów, 8–19 mm w dół na ok. 0,5 mm w bok (część 1, „Stromość”) |

Jest to prawie pionowo, ale nie pionowo, czyli dozwolone. lab1 nie zgłasza błędu.

### Materiał na podstawce przy modelu (obwiednia F10)
Metoda:
- **Wysokość materiału** na podstawce w kratkach 0,5 mm, w pasie 0–12 mm od rzutu modelu, po wszystkich plikach: K16, oba F10 i K08.
- **Wcięcie F10:** najmniejsza odległość w poziomie od osi F10 na Z 15 do punktów modelu nad podstawką. Mniej niż 5 mm oznacza wcięcie.
- Dla dokładnej obwiedni sprawdzone na plikach wygenerowanych przez program 2026-12-04 o 9:17 (stary model, obwiednia w osobnym `3.f10`). Na kopii modelu (2026-12-06): oś F10 co najmniej 5,000 mm od modelu, a miejsce na podstawce poza zasięgiem F10 to 11,5 mm² (część 8.3).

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

| | `4.k08` (przed częścią 8) | `3.k08` (2026-12-06, 21:44; po części 9: 9,09 m) | Przykład |
|---|---|---|---|
| długość ścieżki | 18,6 m | 9,66 m | 20,1 m |
| mediana odstępu linii | 0,41 mm | nie mierzona | 0,60 mm |

Linie są najwyżej co 1 mm, a cała ścieżka jest ponad dwa razy krótsza od przykładu. Nie jest więc „zbyt gęsta bez uzasadnienia”. Gęste miejsca przy podstawce opisuje część 8.6.

---

## 14. Decyzje do obrony przed prowadzącym

| Decyzja | Uzasadnienie |
|---|---|
| **Model C0 z MG1, a nie przerobiony na C2** | Prowadzący napisał, że model spełnia wymagania. Wersja C2 (`CAD/models/ship_c2.json`) była zrobiona, ale porzucona 2026-12-03, bo model robiony pod zadanie mógłby nie zostać przyjęty. Ostre krawędzie obsługujemy liniami wzdłuż nich (części 2–3). |
| **Kąty wybiera K08 (krzywe przecięć), a nie osobny K01** | To decyzja użytkownika po teście starej wersji z K01, która dała dziwną ścieżkę i wgłębienie przy dziobie. Skutek: w kątach wklęsłych zostaje zaokrąglenie o promieniu 4 mm, takie jak po kulce K08. Kawałki krzywych zasłonięte trzecim płatem są pomijane. |
| **Jeden plik na frez** (`2.f10` = obwiednie + podstawka, `3.k08` = linie po płatach + krzywe przecięć) | Uwaga 6 prowadzącego (2026-12-06). Wcześniej F10 był w dwóch plikach, jak w przykładzie z samolotem (część 8.1). |
| **Kopia modelu `ship-model-paths.json`: pionowe burty kadłuba, dziób przesunięty o 4 mm** | Uwagi 2 i 4. Obrys przy podstawce bez zmian, więc obwiednia i podstawka dalej pasują; pokład jest do 3,3 mm szerszy z każdej strony. Oryginał `ship-model.json` zostaje bez zmian (część 8.3). |
| **Pionowe ścianki stojące na podstawce robi tylko F10, na trzech poziomach (Z 27; 19,5; 15)** | Uwaga 2 z 2026-12-06 i uwagi z 2026-12-10: burtę ok. 2,5 cm robić na 2–3 razy. Jedno przejście bierze najwyżej ok. 9 mm burty. Na wyższych poziomach F10 dochodzi do burty nad masztem, żaglem i dziobem, więc K08 nie robi burt wcale i znikają jego dziwne przejazdy. W kątach burta–inny płat zostaje 2–4,5 mm, które według prowadzącego zbiera obróbka wykańczająca (części 9.1, 9.2). |
| **Przerwy w liniach K08 przy innych płatach, kolejność `nearestOrder` na cały płat** | Uwaga 1 z 2026-12-06, zrobiona w kodzie zamiast dzielenia modelu. Od 2026-12-10 kolejność jest na cały płat, a nie na ściankę: maszt przechodzi nad kadłubem raz, a nie 3 razy (części 8.5, 9.3). |
| **Bez skracania gęstych linii K08** | Uwaga 3: przyczyna zmierzona (zwężenia ścianek). Odstęp linii nigdzie nie przekracza 1 mm, a `3.k08` jest ponad dwa razy krótszy od przykładu. Decyzja użytkownika (część 8.6). |
| **Obwiednia F10 dokładnie R od krzywej przecięcia z podstawką** | Wymóg 2.pdf. Stara obwiednia po kratkach zostawiała przy modelu pasek materiału (uskok w lab1). Mniejszy zapas w `nearModel` wcinał F10 w model (sekcja 13). W kątach wklęsłych obrysu zostaje materiał, bo frez R = 5 tam nie wejdzie. Decyzja użytkownika z 2026-12-04, przetestowane w lab1. |
| **Bez podpisu** | W 2.pdf jest opcjonalny. |
| **Spód płatów pomijany** | Leży na podstawce, kulka i tak by tam nie weszła. |
| **Linie K08 przecinają załamanie kadłuba** | Model ma ostre krawędzie w obu kierunkach, więc jednym kierunkiem linii nie da się ich ominąć. Załamanie jest łagodne (12°), a obrót kulki (część 3) nie ścina krawędzi. Użytkownik zgodził się na to. |
| **Zjazdy prawie pionowe (do ok. 88,6°) są dozwolone** | Zakaz dotyczy tylko 90°, co potwierdził użytkownik. Takie zjazdy są tylko na końcach mostów `BallPath` (7 zjazdów ponad 85°, część 1, „Stromość”), a test w lab1 nie zgłaszał błędu. |
| **Linie co najwyżej 1 mm, punkty co 0,5 mm** | Grzbieciki ok. 0,03 mm, ścieżka krótsza niż w przykładzie. |
| **Przejazdy prosto albo mostem tuż nad modelem zamiast podnoszenia na `safeZ`** | Bez pionowych zjazdów i bez straty czasu. Od 2026-12-10 most zamiast jazdy po modelu, bo jazda po modelu wyglądała jak frezowanie w poprzek kadłuba (części 1, 9.3). |

---

## 15. Otwarte sprawy

### A. Sprzątanie (do decyzji użytkownika, nic nie usunięte)
- **`CAD/models/ship_c2.json` i `CAD/tools/make_ship_c2.py`:** pozostałości po porzuconej wersji C2.
- **`CAD/models/ship_scene (3).json`:** kopia identyczna z `cad/ship_scene (3).json`.
- **`.vscode/tasks.json`:** nie ma w nim `src\paths\*.cpp`. Nie przeszkadza to, bo budujemy w VS2026 z `CAD.vcxproj`, ale budowanie z VS Code by nie przeszło.
- **Stare pliki w `CAD/paths/`:** `3.f10` i `4.k08` z commita „old model” już nie powstają (w gicie widać je jako usunięte). `CAD/paths/jacakp.zip` (2026-12-06, 14:40) to stary zip z tamtymi plikami, a `jacakp2.zip` (2026-12-07) to zip z plikami po części 8.
- **`make_paths_model.py`:** skrypt, który zrobił `ship-model-paths.json`, leżał w folderze tymczasowym sesji i nie ma go w projekcie. Kopia modelu jest gotowa, więc nie jest potrzebny.

### B. Poprawki z 2026-12-10: test
- Pliki są wygenerowane (2026-12-14). Format, ruchy w dół, wcięcia i mosty są na nich sprawdzone w Pythonie (sekcja 13).
- Materiał przy burtach jest zmierzony tylko na emulacji (część 9.1).
- Jeśli tej wersji (F10 bez podnoszenia między etapami) nie było jeszcze w lab1, trzeba ją tam przetestować.

### C. Oddanie
Do zipa idą tylko 3 pliki: `1.k16`, `2.f10` i `3.k08`, a nazwa zipa to login. `CAD/paths/jacakp3.zip` (2026-12-14) ma dokładnie te 3 pliki, takie same jak w `CAD/paths/`. `jacakp.zip` i `jacakp2.zip` to stare wersje.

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

### Podstawka F10 (`baseF10`, koniec `2.f10`)
- **Frez płaski R = 5, Z = 15.**
- **Linie:** lines = ceil(150 / (10 − 0,5)) = 16, czyli 17 linii co 150/16 = 9,375 mm. To mniej niż 2R − ε = 9,5, więc pasy na siebie nachodzą.
- **Od 2026-12-06 zygzak** (uwaga 5, [część 8.2](#82-podstawka-zygzakiem-uwaga-5-basef10)): przejście 1 od lewej po wszystkich liniach, przejście 2 od prawej tylko po liniach z modelem. Każdy odcinek frez przejeżdża raz.
- **Wcześniej grzebień:** na każdej linii frez jechał od brzegu do modelu i wracał tą samą drogą, z obu stron.
- **Od 2026-12-10** jest ostatnia w `2.f10`, po obwiedniach. Zaczyna się w lewym dolnym rogu poza klockiem (dojazd na wysokości poprzedniego etapu), a kończy w prawym dolnym rogu, skąd frez idzie na 70.
- **`nearModel`:** `flatTipZ(x, y, R + 0,75) > baseZ`, czyli frez z zapasem 0,75 mm dotknąłby modelu.

### Obwiednia F10 (`contourF10`, początek `2.f10`)
Od 2026-12-04 jest to dokładna obwiednia, a pełny opis jest w [części 0, punkt 6](#6-dokładna-obwiednia-f10-contourf10). Do 2026-12-06 była osobnym plikiem `3.f10`. Od 2026-12-10 jest na trzech poziomach: Z 27, 19,5 i 15 (część 9.1). W skrócie, dla poziomu `z`:
1. **Punkty modelu nie niższe niż `z` − 0,25**, co najwyżej co 0,25 mm, w kubełkach 1 mm. Na Z 15 to cały model, a najbliższe punkty leżą na krzywej przecięcia modelu z podstawką.
2. **Start:** p0 = R pod punktem o najmniejszym Y.
3. **Obchodzenie co 0,5 mm:** krok wzdłuż stycznej (model po lewej), potem dosunięcie na odległość R + 0,01 od najbliższego punktu. Koniec po powrocie do startu.
4. **Wjazd i wyjazd:** na wysokości poprzedniego etapu nad (p0.x, −82), zjazd na `z` poza klockiem i poziomo do p0; po obiegu powrót tą samą drogą poza klocek, bez podnoszenia.

Wcześniej (do 2026-12-03) obwiednia była konturem Moore'a po kratkach mapy, w których `nearModel` mówił „frez wchodzi w model”. Była schodkowa i zostawiała przy modelu pasek materiału.

