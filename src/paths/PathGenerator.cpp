#include "paths/PathGenerator.h"
#include "paths/OffsetPiece.h"
#include "Scene.h"
#include "objects/SurfaceObject.h"
#include "Intersection.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <memory>

namespace paths {

// K16: obrobka zgrubna, dwie warstwy, linie wzdluz X, zygzakiem
PathWriter roughingK16(const HeightMap& hm, const Machine& m) {
    const double r = 8.0;                              // promien kulki K16
    const double allowance = 1.0;                      // naddatek: kulka zostaje 1 mm nad modelem
    const double dx = 1.0;                             // odstep punktow na linii
    const double half = 0.5 * m.blockSize;             // pol klocka
    const double edge = half + r + 2.0;                // x, przy ktorym kulka jest juz poza klockiem (2 mm zapasu)
    const int lines = (int)std::ceil(m.blockSize / r); // liczba odstepow miedzy liniami
    // wysokosci warstw: polowa materialu nad podstawka (33) i tuz nad podstawka (16)
    const double layerZ[2] = { 0.5 * (m.blockHeight + m.baseZ + allowance), m.baseZ + allowance };

    PathWriter w;                 // punkty sciezki
    w.add(0.0, 0.0, m.safeZ);     // start nad srodkiem klocka
    w.add(-edge, -half, m.safeZ); // nad pierwsza linia, poza klockiem

    const int n = (int)std::ceil(2.0 * edge / dx); // liczba odcinkow na linii
    double side = -1.0;                            // z ktorej strony zaczyna sie linia (-1 lewa, 1 prawa)
    for (int layer = 0; layer < 2; ++layer) {      // warstwy
        for (int k = 0; k <= lines; ++k) {         // linie
            int kk = layer == 0 ? k : lines - k;         // druga warstwa w odwrotnej kolejnosci linii
            double y = -half + kk * m.blockSize / lines; // Y linii
            for (int i = 0; i <= n; ++i) {               // punkty linii
                double x = side * edge - side * i * (2.0 * edge / n);                // od brzegu side do drugiego brzegu
                double z = std::max(layerZ[layer], hm.ballTipZ(x, y, r) + allowance); // wysokosc warstwy albo 1 mm nad modelem
                w.add(x, y, z);                                                     // punkt linii
            }
            side = -side; // zygzak: nastepna linia od drugiej strony
        }
    }
    w.add(side * edge, -half, m.safeZ); // uniesienie na koniec ostatniej linii, poza klockiem
    return w;
}

// podstawka F10: zygzak po liniach wzdluz X na Z 15, frez dojezdza az do modelu
void baseF10(const HeightMap& hm, const Machine& m, PathWriter& w) {
    const double R = flatR;                // promien F10
    const double half = 0.5 * m.blockSize; // pol klocka
    const double edge = half + R + 2.0;    // frez poza klockiem (2 mm zapasu)
    const double z = m.baseZ;              // frez jedzie po wierzchu podstawki
    const double c = hm.cell;              // krok sprawdzania: kratka mapy (0.5 mm)

    const int lines = (int)std::ceil(m.blockSize / (2.0 * R - 0.1 * R));            // liczba odstepow; odstep linii < 2R - eps
    std::vector<double> ys;                                                         // Y kolejnych linii
    for (int k = 0; k <= lines; ++k) ys.push_back(-half + k * m.blockSize / lines); // od dolnej do gornej krawedzi klocka

    double px = -edge, py = -edge; // polozenie freza
    // dopisanie punktu (x, y) i zapamietanie polozenia freza
    auto go = [&](double x, double y) {
        if (std::abs(x - px) < 1e-9 && std::abs(y - py) < 1e-9) return; // frez juz tu stoi
        w.add(x, y, z); // punkt na wysokosci podstawki
        px = x;         // nowe polozenie
        py = y;
    };
    // dokad frez dojedzie po linii y od strony s (-1 lewa, 1 prawa)
    auto reach = [&](double y, double s) {
        double x = s * edge; // start poza klockiem
        // krok do srodka, dopoki nastepny krok nie wchodzi w model (najdalej do drugiego brzegu)
        while (-s * x < edge && !nearModel(hm, m, x - s * c, y)) x -= s * c;
        return x;
    };
    // czy krok w Y na wysokosci x nie wchodzi w model
    auto freeY = [&](double x, double y0, double y1) {
        int n = std::max(1, (int)std::ceil(std::abs(y1 - y0) / c));             // liczba sprawdzen co kratke
        for (int i = 0; i <= n; ++i)                                             // kazdy punkt kroku
            if (nearModel(hm, m, x, y0 + (y1 - y0) * i / n)) return false;       // tu frez wszedlby w model
        return true;
    };
    // przejazd poza klockiem na bok x, dookola przez gore albo dol
    auto outside = [&](double x, double y) {
        if (std::abs(px - x) > 1e-9) {               // frez jest po drugiej stronie
            double yy = py + y > 0.0 ? edge : -edge; // blizsza krawedz klocka: gorna albo dolna
            go(px, yy);                              // poza klocek w Y
            go(x, yy);                               // wzdluz krawedzi na druga strone
        }
        go(x, y); // do celu
    };
    // zygzak po liniach ks od strony s: na zmiane do modelu i z powrotem
    auto zigzag = [&](const std::vector<int>& ks, double s) {
        for (int k : ks) {                         // kolejne linie
            double y = ys[k], a = reach(y, s);     // Y linii i dokad frez na niej dojedzie
            if (std::abs(px - s * edge) < 1e-9) { // poza klockiem: krok w Y i do modelu
                go(s * edge, y); // krok w Y poza klockiem
                go(a, y);        // wjazd do modelu
                continue;
            }
            // przy modelu: krok w Y blizej brzegu z dwoch koncow, cofany az nie wchodzi w model
            double x = s * px > s * a ? px : a;                  // koniec blizej brzegu
            while (s * x < edge && !freeY(x, py, y)) x += s * c; // cofanie w strone brzegu
            go(x, py);       // dojazd do miejsca kroku
            go(x, y);        // krok w Y na nowa linie
            go(a, y);        // do modelu na nowej linii
            go(s * edge, y); // wyjazd poza klocek
        }
        if (std::abs(px) < edge) go(s * edge, py); // wyjazd poza klocek
    };

    // wjazd: poza klockiem w lewy dolny rog na wysokosci poprzedniego etapu i zjazd na z
    w.add(-edge, -edge, w.last().z); // lewy dolny rog, na wysokosci poprzedniego etapu
    w.add(-edge, -edge, z);          // zjazd na z poza klockiem
    std::vector<int> left, right; // linie przejscia z lewej i z prawej
    for (int k = 0; k <= lines; ++k) { // kazda linia
        left.push_back(k);                                              // z lewej: wszystkie linie, od dolu
        if (reach(ys[k], -1.0) < edge) right.insert(right.begin(), k); // z prawej: linie z modelem, od gory
    }
    zigzag(left, -1.0);              // przejscie 1, z lewej
    if (!right.empty()) {            // sa linie z modelem
        outside(edge, ys[right[0]]); // poza klockiem na prawy bok
        zigzag(right, 1.0);          // przejscie 2, z prawej
    }
    outside(edge, -edge); // prawy dolny rog
}

// obwiednia F10 na wysokosci z: os freza w odleglosci R od modelu
void contourF10(const std::vector<const ParametricSurface*>& surfaces,
                const std::vector<int>& patchesU, const std::vector<int>& patchesV,
                double z, const Machine& m, PathWriter& w) {
    const double R = flatR;                          // promien F10
    const double step = 0.5;                         // krok po obwiedni
    const double edge = 0.5 * m.blockSize + R + 2.0; // frez poza klockiem (2 mm zapasu)

    // punkty modelu nie nizej niz dno freza - nizsze frez mija gora
    // (0.25 mm zapasu w dol: punkty sa co 0.25 mm, wiec na pochylym pokladzie zaden nie wypada dokladnie na z)
    std::map<std::pair<int, int>, std::vector<P3>> grid; // punkty w kubelkach 1 mm (klucz: floor x, floor y)
    P3 low{ 0.0, 1e30, 0.0 };                            // punkt o najmniejszym Y
    for (size_t s = 0; s < surfaces.size(); ++s) {       // kazdy plat
        double maxDu, maxDv;                             // najwieksze pochodne platu
        maxDerivatives(surfaces[s], maxDu, maxDv);       // z probek platu
        const int pu = patchesU[s], pv = patchesV[s];    // liczba platow Beziera
        // liczba probek na plat Beziera: co najwyzej co 0.25 mm
        const int nu = (int)std::ceil(maxDu * m.scale / pu / 0.25), nv = (int)std::ceil(maxDv * m.scale / pv / 0.25);
        for (int i = 0; i < pu; ++i)                  // osobno kazdy plat Beziera
            for (int a = 0; a <= nu; ++a)             // probki w u, razem z brzegami
                for (int j = 0; j < pv; ++j)          // plat Beziera w v
                    for (int b = 0; b <= nv; ++b) {   // probki w v, razem z brzegami
                        // punkt modelu w ukladzie frezarki
                        P3 p = m.toMachine(surfaces[s]->eval((i + (double)a / nu) / pu, (j + (double)b / nv) / pv));
                        if (p.z < z - 0.25) continue;                                  // nizej niz dno freza - nie przeszkadza
                        grid[{ (int)std::floor(p.x), (int)std::floor(p.y) }].push_back(p); // do kubelka
                        if (p.y < low.y) low = p;                                     // nowy najnizszy w Y
                    }
    }
    if (grid.empty()) return; // nic nie siega do tej wysokosci - nie ma obwiedni

    // najblizszy punkt (patrzac z gory)
    auto nearest = [&](const P3& p) {
        P3 best = p;      // najblizszy znaleziony punkt
        double bd = 1e30; // jego odleglosc
        // kubelki w kwadracie +-(R + 1.5) mm wokol p
        for (int i = (int)std::floor(p.x - R - 1.5); i <= (int)std::floor(p.x + R + 1.5); ++i)
            for (int j = (int)std::floor(p.y - R - 1.5); j <= (int)std::floor(p.y + R + 1.5); ++j) {
                auto it = grid.find({ i, j });     // kubelek
                if (it == grid.end()) continue;    // pusty
                for (const P3& q : it->second) {   // punkty kubelka
                    double d = std::hypot(q.x - p.x, q.y - p.y); // odleglosc w XY
                    if (d < bd) { bd = d; best = q; }            // blizszy punkt
                }
            }
        return best;
    };
    // punkt przesuniety na odleglosc R od najblizszego punktu
    auto onEnvelope = [&](P3 c) {
        for (int k = 0; k < 3; ++k) {                    // 3 razy, bo po przesunieciu najblizszy moze byc inny
            P3 q = nearest(c);                           // najblizszy punkt modelu
            double d = std::hypot(c.x - q.x, c.y - q.y); // odleglosc od niego
            // na prostej od q do c, w odleglosci R + 0.01 od q
            c = { q.x + (R + 0.01) * (c.x - q.x) / d, q.y + (R + 0.01) * (c.y - q.y) / d, z };
        }
        return c;
    };

    // wjazd z boku: poza klockiem na wysokosci poprzedniego etapu, zjazd na z i poziomo do najnizszego w Y punktu obwiedni
    const P3 p0{ low.x, low.y - R, z }; // start: R pod punktem o najmniejszym Y
    w.add(p0.x, -edge, w.last().z);     // przed klockiem, na wysokosci poprzedniego etapu
    w.add(p0.x, -edge, z);              // zjazd na z poza klockiem
    w.add(p0.x, p0.y, z);               // poziomo do startu
    P3 p = p0;                          // polozenie freza
    double len = 0.0;                   // przejechana droga
    for (int it = 0; it < 20000; ++it) {             // najwyzej 10 m - zabezpieczenie
        P3 q = nearest(p);                           // najblizszy punkt modelu
        double d = std::hypot(p.x - q.x, p.y - q.y); // odleglosc od niego
        // krok wzdluz stycznej (model po lewej) i powrot na odleglosc R
        P3 c = onEnvelope({ p.x - step * (p.y - q.y) / d, p.y + step * (p.x - q.x) / d, z });
        len += std::hypot(c.x - p.x, c.y - p.y); // droga
        p = c;                                   // nowe polozenie
        w.add(p.x, p.y, z);                      // punkt obwiedni
        if (len > 10.0 && std::hypot(p.x - p0.x, p.y - p0.y) < step) break; // obwiednia zamknieta
    }
    w.add(p0.x, p0.y, z);  // z powrotem do startu
    w.add(p0.x, -edge, z); // wyjazd poza klocek - stad zaczyna nastepny etap
}

// znak normalnej du x dv: 1, gdy w najwyzszym punkcie platu normalna idzie w gore, inaczej -1
double outwardSign(const ParametricSurface* S, const Machine& m) {
    double topZ = -1e30, sgn = 1.0; // najwyzszy punkt i znak
    for (int a = 0; a < 32; ++a)    // siatka 32 x 32 probek
        for (int b = 0; b < 32; ++b) {
            double u = (a + 0.5) / 32, v = (b + 0.5) / 32; // srodek komorki siatki
            P3 p = m.toMachine(S->eval(u, v));             // punkt na frezarce
            if (p.z > topZ) {                              // wyzej niz dotad
                topZ = p.z; // nowy najwyzszy
                sgn = m.dirToMachine(S->du(u, v).cross(S->dv(u, v))).z < 0 ? -1.0 : 1.0; // normalna w dol - trzeba odwrocic
            }
        }
    return sgn;
}

// kawalki po kolei: nastepny ma koniec najblizej kulki (patrzac z gory)
static void nearestOrder(BallPath& path, std::vector<std::vector<P3>>& segs) {
    std::vector<bool> used(segs.size(), false); // czy kawalek jest juz w sciezce
    for (size_t t = 0; t < segs.size(); ++t) {  // tyle razy, ile kawalkow
        size_t bi = 0;                          // najblizszy kawalek
        bool rev = false;                       // czy jechac go od konca
        double bd = 1e30;                       // odleglosc do niego
        for (size_t i = 0; i < segs.size(); ++i) { // wszystkie kawalki
            if (used[i]) continue;                 // juz uzyty
            double d0 = std::hypot(segs[i].front().x - path.last.x, segs[i].front().y - path.last.y); // kulka - poczatek kawalka
            double d1 = std::hypot(segs[i].back().x - path.last.x, segs[i].back().y - path.last.y);   // kulka - koniec kawalka
            if (d0 < bd) { bd = d0; bi = i; rev = false; } // blizej poczatek
            if (d1 < bd) { bd = d1; bi = i; rev = true; }  // blizej koniec - jazda od konca
        }
        used[bi] = true;                                                 // kawalek zajety
        if (rev) std::reverse(segs[bi].begin(), segs[bi].end());         // odwrocenie kawalka
        for (size_t k = 0; k < segs[bi].size(); ++k) path.moveTo(segs[bi][k], k == 0); // punkty kawalka; do pierwszego przejazd
    }
}

// krzywe przeciec: kulka jedzie w katach miedzy platami
void cornersK08(BallPath& path, double r, const std::vector<const ParametricSurface*>& surfaces,
                const std::vector<int>& patchesU, const std::vector<int>& patchesV,
                const std::vector<HeightMap>& maps, const Machine& m) {
    const double step = 0.02; // krok sledzenia krzywej (0.02 modelu = 0.2 mm)
    const double eps = 1e-4;  // odsuniecie od brzegu platu Beziera
    const double d = 1e-5;    // przesuniecie do normalnych po obu stronach krawedzi

    // kawalki odsunietych platow i siatka ich punktow
    struct Piece { int owner; std::unique_ptr<OffsetPiece> surf; std::vector<pmath::Vec3> grid; }; // plat-wlasciciel, kawalek, siatka
    std::vector<Piece> pieces;                     // wszystkie kawalki
    for (size_t s = 0; s < surfaces.size(); ++s) { // kazdy plat
        const ParametricSurface* S = surfaces[s];     // plat
        const double sgn = outwardSign(S, m);         // znak normalnej zewnetrznej
        const int pu = patchesU[s], pv = patchesV[s]; // liczba platow Beziera
        auto n = [&](double u, double v) { return S->du(u, v).cross(S->dv(u, v)).normalize() * (float)sgn; };   // normalna zewnetrzna
        auto bottom = [&](int i, int j) { return m.dirToMachine(n((i + 0.5) / pu, (j + 0.5) / pv)).z < -0.1; }; // czy plat Beziera to spod
        // ostra krawedz wypukla
        auto convex = [](const pmath::Vec3& n1, const pmath::Vec3& n2, const pmath::Vec3& into2) {
            return n1.dot(n2) < 0.9999f && n1.dot(into2) < 0.0f; // normalne rozne i druga scianka schodzi pod pierwsza
        };
        // nowy kawalek: fragment platu odsuniety o r i siatka jego punktow
        auto add = [&](OffsetPiece::Kind k, double u0, double u1, double v0, double v1) {
            Piece p{ (int)s, std::make_unique<OffsetPiece>(*S, sgn, r / m.scale, k, u0, u1, v0, v1), {} }; // r w jednostkach modelu
            for (int a = 0; a <= 10; ++a)                                                    // siatka 11 x 11
                for (int b = 0; b <= 10; ++b) p.grid.push_back(p.surf->eval(a / 10.0, b / 10.0)); // punkt kawalka
            pieces.push_back(std::move(p)); // do listy
        };
        for (int i = 0; i < pu; ++i)         // platy Beziera w u
            for (int j = 0; j < pv; ++j) {   // i w v
                if (bottom(i, j)) continue; // spod
                add(OffsetPiece::Face, (i + eps) / pu, (i + 1 - eps) / pu, (j + eps) / pv, (j + 1 - eps) / pv); // scianka odsunieta o r
                double uc = (i + 0.5) / pu, vc = (j + 0.5) / pv, ui = (double)i / pu, vj = (double)j / pv;     // srodek i brzegi platu

                // krawedz wzdluz u miedzy scianka j-1 i j: jest sasiad, nie jest spodem, krawedz wypukla
                if ((S->wrapV() || j > 0) && !bottom(i, (j + pv - 1) % pv) && convex(n(uc, vj - d), n(uc, vj + d), S->dv(uc, vj + d)))
                    add(OffsetPiece::EdgeU, (i + eps) / pu, (i + 1 - eps) / pu, vj, vj); // rurka wokol krawedzi

                // krawedz wzdluz v miedzy platem i-1 i i: jest sasiad, krawedz wypukla
                if (i > 0 && convex(n(ui - d, vc), n(ui + d, vc), S->du(ui + d, vc)))
                    add(OffsetPiece::EdgeV, ui, ui, (j + eps) / pv, (j + 1 - eps) / pv); // rurka wokol krawedzi
            }
    }

    // pary kawalkow z roznych platow
    std::vector<std::vector<P3>> segs;             // odcinki krzywych
    for (size_t x = 0; x < pieces.size(); ++x)     // kazda para kawalkow
        for (size_t y = x + 1; y < pieces.size(); ++y) {
            const Piece& A = pieces[x];
            const Piece& B = pieces[y];
            if (A.owner == B.owner) continue; // ten sam plat - pomijam
            double best = 1e30;               // najmniejsza odleglosc siatek
            pmath::Vec3 hint;                 // punkt startowy szukania krzywej
            for (const pmath::Vec3& p : A.grid)       // punkty siatki A
                for (const pmath::Vec3& q : B.grid) { // i siatki B
                    double dd = (p - q).length();                               // odleglosc
                    if (dd < best) { best = dd; hint = (p + q) * 0.5f; }        // blizsza para - start w polowie miedzy nimi
                }
            if (best > 1.0) continue; // kawalki dalej niz 1 cm - nie przecinaja sie
            IntersectionResult res = findIntersectionNear(*A.surf, *B.surf, hint, 2000, step); // krzywa przeciecia zaczynana przy hint
            if (!res.ok) continue; // brak krzywej

            HeightMap others = mergeMaps(maps, A.owner, B.owner); // reszta modelu
            std::vector<P3> seg;                                  // biezacy odcinek
            auto flush = [&]() { if (seg.size() > 1) segs.push_back(seg); seg.clear(); }; // koniec odcinka (zostaje, jesli ma 2+ punkty)
            for (size_t k = 0; k < res.points.size(); ++k) { // punkty krzywej
                P3 c = m.toMachine(res.points[k]); // srodek kulki na frezarce
                c.z -= r;                          // czubek kulki
                if (k > 0 && (res.points[k] - res.points[k - 1]).length() > 3 * step) flush(); // dziura w krzywej - nowy odcinek

                if (c.z < m.baseZ || others.ballTipZ(c.x, c.y, r + 0.5) > c.z) { flush(); continue; } // pod podstawka albo zaslonieta trzecim platem
                seg.push_back(c); // punkt odcinka
            }
            flush(); // ostatni odcinek
        }

    nearestOrder(path, segs); // odcinki po kolei do sciezki
}

// K08: linie wzdluz u po kazdym placie, potem krzywe przeciec
PathWriter finishK08(const std::vector<const ParametricSurface*>& surfaces,
                     const std::vector<int>& patchesU, const std::vector<int>& patchesV,
                     const std::vector<HeightMap>& maps, const HeightMap& all, const Machine& m) {
    const double r = 4.0;       // promien kulki K08
    const double big = r + 0.5; // wieksza kulka na mapie innych platow - zapas na niedokladnosc mapy
    const double stepU = 0.5;   // odstep punktow na linii
    const double stepV = 1.0;   // najwiekszy odstep linii
    const double eps = 1e-4;    // odsuniecie od brzegu platu Beziera
    const double lift = 0.5;    // o ile inny plat moze podniesc kulke

    BallPath path(all, m, r);                      // sciezka kulki z przejazdami
    for (size_t s = 0; s < surfaces.size(); ++s) { // kazdy plat
        const ParametricSurface* S = surfaces[s];   // plat
        HeightMap others = mergeMaps(maps, (int)s); // mapa modelu bez tego platu
        double maxDu, maxDv;                        // najwieksze pochodne
        maxDerivatives(S, maxDu, maxDv);            // z probek platu

        const double sgn = outwardSign(S, m); // znak normalnej zewnetrznej

        // czubek kulki dla punktu p i normalnej n
        auto tipAt = [&](const P3& p, const P3& n) {
            P3 c{ p.x + r * n.x, p.y + r * n.y, p.z + r * n.z - r }; // srodek P + r * n, czubek r nizej
            c.z = std::max(c.z, others.ballTipZ(c.x, c.y, big));    // nie nizej niz podstawka i inne platy
            return c;
        };

        // punkty na linii
        const int pu = patchesU[s], pv = patchesV[s];                  // liczba platow Beziera
        const int nu = (int)std::ceil(maxDu * m.scale / (stepU * pu)); // odcinkow na plat Beziera: co najwyzej co stepU
        std::vector<double> us;                                        // wartosci u punktow linii
        for (int i = 0; i < pu; ++i)                                   // kazdy plat Beziera w u
            for (int a = 0; a <= nu; ++a) us.push_back((i + eps + (1.0 - 2.0 * eps) * a / nu) / pu); // od brzegu do brzegu (eps do srodka)

        std::vector<std::vector<P3>> segs; // kawalki linii calego platu
        for (int j = 0; j < pv; ++j) {     // scianki (rzedy platow Beziera w v)
            // pionowa scianka stojaca na podstawce - robi ja F10
            bool vertical = true;            // czy scianka pionowa
            double low = 1e30;               // najnizsz y punkt scianki
            for (int a = 0; a <= 8; ++a)     // probki 9 x 9
                for (int b = 0; b <= 8; ++b) {
                    double u = (a + 0.5) / 9.0, v = (j + b / 8.0) / pv; // u: srodki 9 przedzialow, v: od krawedzi do krawedzi
                    low = std::min(low, m.toMachine(S->eval(u, v)).z);  // najnizszy punkt
                    // wewnatrz scianki normalna nie jest pozioma (albo jej nie ma) - scianka nie jest pionowa
                    if (b > 0 && b < 8 && !(std::abs(m.dirToMachine(S->du(u, v).cross(S->dv(u, v)).normalize()).z) < 0.01))
                        vertical = false;
                }
            if (vertical && low < m.baseZ + 0.01) continue; // pionowa i stoi na podstawce - pomijam

            // liczba linii z najwiekszej szerokosci scianki
            double w = 0.0;                   // najwieksza dlugosc dv
            for (int a = 0; a <= 32; ++a)     // probki 33 x 9
                for (int b = 0; b <= 8; ++b)
                    w = std::max(w, (double)S->dv(a / 32.0, (j + eps + (1.0 - 2.0 * eps) * b / 8) / pv).length()); // dluzsze dv
            int lines = std::max(1, (int)std::ceil(w * m.scale / pv / stepV)); // odstep linii najwyzej stepV w najszerszym miejscu

            for (int k = 0; k <= lines; ++k) { // linie scianki
                double v = (j + eps + (1.0 - 2.0 * eps) * k / lines) / pv; // k = 0 i k = lines: krawedzie scianki
                bool jump = true; // poczatek linii albo przerwa
                P3 prevP, prevN;  // poprzedni punkt linii
                for (double u : us) { // punkty linii
                    pmath::Vec3 du = S->du(u, v), dv = S->dv(u, v); // pochodne
                    // brak normalnej: pochodna prawie zero - przerwa
                    if (du.length() < 1e-3 * maxDu || dv.length() < 1e-3 * maxDv) { jump = true; continue; }
                    P3 n = m.dirToMachine(du.cross(dv).normalize() * (float)sgn); // normalna zewnetrzna na frezarce
                    if (n.z < -0.1) { jump = true; continue; }                    // spod - normalna w dol
                    P3 p = m.toMachine(S->eval(u, v));                             // punkt platu na frezarce
                    P3 c = tipAt(p, n);                                            // czubek kulki
                    if (c.z > p.z + r * n.z - r + lift) { jump = true; continue; } // kulka wjezdza na inny plat - przerwa

                    if (jump) segs.emplace_back(); // nowy kawalek
                    else { // ciag dalszy linii; na ostrej krawedzi kulka obraca sie wokol krawedzi
                        double cosA = prevN.x * n.x + prevN.y * n.y + prevN.z * n.z;      // cos kata miedzy normalnymi
                        int steps = (int)std::ceil(std::acos(std::min(1.0, cosA)) / 0.05); // obrot co 0.05 rad (ok. 3 st.)
                        for (int i = 1; i < steps; ++i) {                                  // punkty posrednie obrotu
                            double t = (double)i / steps; // czesc obrotu
                            // normalna posrednia (przed normalizacja)
                            P3 d{ prevN.x + t * (n.x - prevN.x), prevN.y + t * (n.y - prevN.y), prevN.z + t * (n.z - prevN.z) };
                            double len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z); // jej dlugosc
                            // punkt posredni miedzy prevP i p
                            P3 q{ prevP.x + t * (p.x - prevP.x), prevP.y + t * (p.y - prevP.y), prevP.z + t * (p.z - prevP.z) };
                            segs.back().push_back(tipAt(q, { d.x / len, d.y / len, d.z / len })); // czubek kulki z normalna dlugosci 1
                        }
                    }
                    segs.back().push_back(c); // punkt do kawalka
                    prevP = p;                // zapamietanie punktu
                    prevN = n;                // i normalnej
                    jump = false;             // dalej ciagla linia
                }
            }
        }
        // kawalki po kolei, np. maszt: najpierw cala jedna strona kadluba, potem druga
        nearestOrder(path, segs);
    }
    cornersK08(path, r, surfaces, patchesU, patchesV, maps, m); // krzywe przeciec
    return path.finish(); // uniesienie na koniec i gotowa sciezka
}


// glowna funkcja (przycisk w CAD): 3 pliki sciezek z platow sceny; zwraca tekst do wyswietlenia
std::string generatePaths(Scene& scene) {
    const std::string outputDir = "../paths"; // folder plikow, wzgledem katalogu roboczego

    // Platy modelu
    std::vector<std::unique_ptr<ParametricSurface>> owned; // trzyma powierzchnie przy zyciu
    std::vector<const ParametricSurface*> surfaces;        // wskazniki do powierzchni
    std::vector<int> patchesU, patchesV;                   // liczba platow Beziera w u i v
    for (auto& [id, obj] : scene.objects) {                // obiekty sceny
        auto t = obj->getType();                           // typ obiektu
        if (t != objects::ObjectType::BezierSurfaceC0 && t != objects::ObjectType::BezierSurfaceC2) continue; // tylko platy Beziera
        if (auto s = makeParametricSurface(obj.get())) {             // powierzchnia z eval, du, dv
            auto* so = static_cast<objects::SurfaceObject*>(obj.get()); // obiekt jako plat
            patchesU.push_back(std::max(1, so->patchesU));             // platy Beziera w u (co najmniej 1)
            patchesV.push_back(std::max(1, so->patchesV));             // platy Beziera w v
            surfaces.push_back(s.get());                               // wskaznik
            owned.push_back(std::move(s));                             // wlasnosc
        }
    }
    if (surfaces.empty()) return "Brak platow Beziera w scenie.\n"; // nie ma czego frezowac


    // Model
    Machine m;                // uklad frezarki
    centerModel(surfaces, m); // przesuniecie: model na srodku klocka i na podstawce
    // osobna mapa kazdego platu i wspolna mapa modelu
    std::vector<HeightMap> maps(surfaces.size());                                           // mapy platow
    for (size_t k = 0; k < surfaces.size(); ++k) maps[k].build({ surfaces[k] }, m); // mapa jednego platu
    HeightMap hm = mergeMaps(maps, -1);                                                     // mapa calego modelu

    std::error_code ec;                                 // blad tworzenia folderu (pomijany)
    std::filesystem::create_directories(outputDir, ec); // folder na pliki

    std::string log; // tekst dla uzytkownika
    // zapis jednego pliku i wpis do logu
    auto save = [&](const PathWriter& w, const std::string& name) {
        log += (w.save(outputDir + "/" + name) ? "Zapisano " : "Blad zapisu ") + name + "\n";
    };
    save(roughingK16(hm, m), "1.k16"); // zgrubna K16
    PathWriter f10; // jednym plikiem: obwiednia na 3 poziomach od gory, potem podstawka; miedzy etapami frez zostaje poza klockiem
    f10.add(0.0, 0.0, m.safeZ); // start nad srodkiem klocka
    for (double z : { 27.0, 19.5, m.baseZ }) // burta kadluba (do 35.9) po <= 9 mm; 19.5 tuz nad masztem
        contourF10(surfaces, patchesU, patchesV, z, m, f10); // obwiednia na wysokosci z
    baseF10(hm, m, f10);                                     // podstawka
    f10.add(f10.last().x, f10.last().y, m.safeZ);            // uniesienie na koniec
    save(f10, "2.f10");                                      // zapis F10
    save(finishK08(surfaces, patchesU, patchesV, maps, hm, m), "3.k08"); // dokladna K08
    return log;
}

} // namespace paths
