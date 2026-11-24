#include "paths/PathGenerator.h"
#include "paths/HeightMap.h"
#include "paths/Machine.h"
#include "paths/PathWriter.h"
#include "Scene.h"
#include "ParametricSurface.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>
#include <vector>

namespace paths {

namespace {

// Etap 1: obróbka zgrubna frezem K16 - dwie warstwy, zygzak wzdłuż osi X.
// Z = max(poziom warstwy, kulka opuszczona na mapę + naddatek).
// Zjazdy i przejścia między liniami są poza klockiem.
PathWriter roughingK16(const HeightMap& hm, const Machine& m) {
    const double r = 8.0;          // promień K16
    const double allowance = 1.0;  // naddatek nad modelem; daje też 1 mm nad podstawką
    const double dx = 1.0;         // odstęp punktów wzdłuż linii
    const double half = 0.5 * m.blockSize;
    const double edge = half + r + 2.0; // X, przy którym kulka jest całkiem poza klockiem
    const int lines = (int)std::ceil(m.blockSize / r); // odstęp linii <= r
    const double layerZ[2] = { 0.5 * (m.blockHeight + m.baseZ + allowance), m.baseZ + allowance };

    PathWriter w;
    w.add(0.0, 0.0, m.safeZ);           // start nad środkiem klocka
    w.add(-edge, -half, m.safeZ);       // nad pierwszą linią, poza klockiem

    const int n = (int)std::ceil(2.0 * edge / dx);
    double side = -1.0; // po której stronie klocka (w X) jest frez
    for (int layer = 0; layer < 2; ++layer) {
        for (int k = 0; k <= lines; ++k) {
            // druga warstwa wraca w Y, żeby zacząć tam, gdzie skończyła pierwsza
            int kk = layer == 0 ? k : lines - k;
            double y = -half + kk * m.blockSize / lines;
            for (int i = 0; i <= n; ++i) {
                double x = side * edge - side * i * (2.0 * edge / n);
                double z = std::max(layerZ[layer], hm.ballTipZ(x, y, r) + allowance);
                w.add(x, y, z);
            }
            side = -side;
        }
    }
    w.add(side * edge, -half, m.safeZ); // uniesienie poza klockiem (koniec 2. warstwy jest w y = -half)
    return w;
}

// Etap 2: frez płaski F10 na wysokości podstawki - najpierw cała podstawka, potem obwiednia modelu.
// Frez schodzi w dół tylko poza klockiem, do materiału wchodzi z boku.
PathWriter flatF10(const HeightMap& hm, const Machine& m) {
    const double R = 5.0;               // promień F10
    const double gap = R + 0.75;        // frez nie podchodzi bliżej modelu (zapas na rozmiar komórki mapy)
    const double half = 0.5 * m.blockSize;
    const double edge = half + R + 2.0; // frez całkiem poza klockiem
    const double z = m.baseZ;
    // Czy frez płaski w (x, y) byłby za blisko modelu?
    auto nearModel = [&](double x, double y) { return hm.flatTipZ(x, y, gap) > m.baseZ + 1e-6; };

    PathWriter w;
    w.add(0.0, 0.0, m.safeZ);

    // 1) Podstawka: linie wzdłuż X co 2R - eps (eps = R/10).
    //    Każda linia: wjazd z boku aż do modelu i powrót. Najpierw od lewej, potem od prawej strony.
    const int lines = (int)std::ceil(m.blockSize / (2.0 * R - 0.1 * R));
    for (int pass = 0; pass < 2; ++pass) {
        double s = pass == 0 ? -1.0 : 1.0; // strona klocka, z której wjeżdżamy
        w.add(s * edge, -half, m.safeZ);
        for (int k = 0; k <= lines; ++k) {
            double y = -half + k * m.blockSize / lines;
            double x = s * edge;
            while (-s * x < edge && !nearModel(x - s * hm.cell, y)) x -= s * hm.cell;
            if (pass == 1 && -s * x >= edge) continue; // linia bez modelu - przejechana już od lewej
            w.add(s * edge, y, z);
            w.add(x, y, z);
            w.add(s * edge, y, z);
        }
        w.add(s * edge, half, m.safeZ); // uniesienie poza klockiem
    }

    // 2) Obwiednia: na mapie zaznaczamy komórki, w których frez byłby za blisko modelu,
    //    i obchodzimy brzeg tego obszaru komórka po komórce (śledzenie konturu Moore'a).
    const int n = hm.n;
    auto cx = [&](int i) { return hm.minXY + (i + 0.5) * hm.cell; };
    std::vector<char> blocked((size_t)n * n);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i)
            blocked[(size_t)j * n + i] = nearModel(cx(i), cx(j));
    auto isBlocked = [&](int i, int j) { return i >= 0 && j >= 0 && i < n && j < n && blocked[(size_t)j * n + i]; };

    // Start: najniższy wiersz z modelem, pierwsza komórka od lewej
    int si = -1, sj = -1;
    for (int j = 0; j < n && si < 0; ++j)
        for (int i = 0; i < n && si < 0; ++i)
            if (isBlocked(i, j)) { si = i; sj = j; }
    if (si < 0) return w;

    // 8 sąsiadów zgodnie z ruchem wskazówek zegara: W, NW, N, NE, E, SE, S, SW
    const int di[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
    const int dj[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    auto dirTo = [&](int dx, int dy) { for (int d = 0; d < 8; ++d) if (di[d] == dx && dj[d] == dy) return d; return 0; };

    // Wjazd od dołu (pod startem nie ma modelu), obejście konturu, powrót tą samą drogą
    w.add(cx(si), -edge, m.safeZ);
    w.add(cx(si), -edge, z);
    int ci = si, cj = sj, back = 0; // back: sąsiad, z którego "przyszliśmy" (na początku W - wolny)
    do {
        w.add(cx(ci), cx(cj), z);
        int t = 1;
        for (; t <= 8; ++t) { // pierwszy zajęty sąsiad zgodnie z ruchem wskazówek zegara
            int d = (back + t) % 8;
            if (isBlocked(ci + di[d], cj + dj[d])) break;
        }
        if (t > 8) break; // pojedyncza komórka
        int d = (back + t) % 8, p = (back + t - 1) % 8;
        int ni = ci + di[d], nj = cj + dj[d];
        back = dirTo(ci + di[p] - ni, cj + dj[p] - nj); // wolny sąsiad sprawdzony tuż przed nim
        ci = ni; cj = nj;
    } while (ci != si || cj != sj);
    w.add(cx(si), cx(sj), z);
    w.add(cx(si), -edge, z);
    w.add(cx(si), -edge, m.safeZ);
    return w;
}

} // namespace

std::string generatePaths(Scene& scene) {
    const std::string outputDir = "../paths";

    // Płaty modelu
    std::vector<std::unique_ptr<ParametricSurface>> owned;
    std::vector<const ParametricSurface*> surfaces;
    for (auto& [id, obj] : scene.objects) {
        auto t = obj->getType();
        if (t != objects::ObjectType::BezierSurfaceC0 && t != objects::ObjectType::BezierSurfaceC2) continue;
        if (auto s = makeParametricSurface(obj.get())) {
            surfaces.push_back(s.get());
            owned.push_back(std::move(s));
        }
    }
    if (surfaces.empty()) return "Brak platow Beziera w scenie - wczytaj model.\n";

    // Model na środku klocka i jego mapa wysokości
    Machine m;
    centerModel(surfaces, m);
    HeightMap hm;
    hm.build(surfaces, m);

    std::error_code ec;
    std::filesystem::create_directories(outputDir, ec);

    std::string log;
    auto save = [&](const PathWriter& w, const std::string& name) {
        log += (w.save(outputDir + "/" + name) ? "Zapisano " : "Blad zapisu ") + name + "\n";
    };
    save(roughingK16(hm, m), "1.k16");
    save(flatF10(hm, m), "2.f10");
    return log;
}

} // namespace paths
