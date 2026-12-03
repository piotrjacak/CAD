#include "paths/PathGenerator.h"
#include "paths/OffsetPiece.h"
#include "Scene.h"
#include "objects/SurfaceObject.h"
#include "Intersection.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>

namespace paths {

PathWriter roughingK16(const HeightMap& hm, const Machine& m) {
    const double r = 8.0;
    const double allowance = 1.0;
    const double dx = 1.0;
    const double half = 0.5 * m.blockSize;
    const double edge = half + r + 2.0; // 2 cm zapasu
    const int lines = (int)std::ceil(m.blockSize / r);
    const double layerZ[2] = { 0.5 * (m.blockHeight + m.baseZ + allowance), m.baseZ + allowance };

    PathWriter w;
    w.add(0.0, 0.0, m.safeZ);
    w.add(-edge, -half, m.safeZ);

    const int n = (int)std::ceil(2.0 * edge / dx);
    double side = -1.0;
    for (int layer = 0; layer < 2; ++layer) {
        for (int k = 0; k <= lines; ++k) {
            int kk = layer == 0 ? k : lines - k; // odwrotna kolejnosc
            double y = -half + kk * m.blockSize / lines;
            for (int i = 0; i <= n; ++i) {
                double x = side * edge - side * i * (2.0 * edge / n);
                double z = std::max(layerZ[layer], hm.ballTipZ(x, y, r) + allowance);
                w.add(x, y, z);
            }
            side = -side;
        }
    }
    w.add(side * edge, -half, m.safeZ);
    return w;
}

PathWriter baseF10(const HeightMap& hm, const Machine& m) {
    const double R = flatR;
    const double half = 0.5 * m.blockSize;
    const double edge = half + R + 2.0;
    const double z = m.baseZ;

    PathWriter w;
    w.add(0.0, 0.0, m.safeZ);

    const int lines = (int)std::ceil(m.blockSize / (2.0 * R - 0.1 * R));
    for (int pass = 0; pass < 2; ++pass) {
        double s = pass == 0 ? -1.0 : 1.0; // strona klocka
        w.add(s * edge, -half, m.safeZ);
        for (int k = 0; k <= lines; ++k) {
            double y = -half + k * m.blockSize / lines;
            double x = s * edge;
            while (-s * x < edge && !nearModel(hm, m, x - s * hm.cell, y)) x -= s * hm.cell; // dokad moze dojechac
            if (pass == 1 && -s * x >= edge) continue; // linia bez modelu i przejechana juz od lewej
            w.add(s * edge, y, z);
            w.add(x, y, z);
            w.add(s * edge, y, z);
        }
        w.add(s * edge, half, m.safeZ);
    }
    return w;
}

PathWriter contourF10(const HeightMap& hm, const Machine& m) {
    const double edge = 0.5 * m.blockSize + flatR + 2.0;
    const double z = m.baseZ;

    PathWriter w;
    w.add(0.0, 0.0, m.safeZ);

    const int n = hm.n;
    auto cx = [&](int i) { return hm.minXY + (i + 0.5) * hm.cell; };
    std::vector<char> blocked((size_t)n * n);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i)
            blocked[(size_t)j * n + i] = nearModel(hm, m, cx(i), cx(j)); // czy postawiony frez wchodzi w model w tej komorce
    auto isBlocked = [&](int i, int j) { return i >= 0 && j >= 0 && i < n && j < n && blocked[(size_t)j * n + i]; };

    // start, pierwsza komorka z modelem
    int si = -1, sj = -1;
    for (int j = 0; j < n && si < 0; ++j)
        for (int i = 0; i < n && si < 0; ++i)
            if (isBlocked(i, j)) { si = i; sj = j; }
    if (si < 0) return w;

    // W, NW, N, NE, E, SE, S, SW
    const int di[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
    const int dj[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    auto dirTo = [&](int dx, int dy) { for (int d = 0; d < 8; ++d) if (di[d] == dx && dj[d] == dy) return d; return 0; };


    w.add(cx(si), -edge, m.safeZ);
    w.add(cx(si), -edge, z);
    int ci = si, cj = sj, back = 0;
    do {
        w.add(cx(ci), cx(cj), z);
        int t = 1;
        for (; t <= 8; ++t) { // pierwszy zajety sasiad
            int d = (back + t) % 8;
            if (isBlocked(ci + di[d], cj + dj[d])) break;
        }
        if (t > 8) break;
        int d = (back + t) % 8, p = (back + t - 1) % 8;
        int ni = ci + di[d], nj = cj + dj[d];
        back = dirTo(ci + di[p] - ni, cj + dj[p] - nj);
        ci = ni; cj = nj;
    } while (ci != si || cj != sj);
    w.add(cx(si), cx(sj), z);
    w.add(cx(si), -edge, z);
    w.add(cx(si), -edge, m.safeZ);
    return w;
}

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

void cornersK08(BallPath& path, double r, const std::vector<const ParametricSurface*>& surfaces,
                const std::vector<int>& patchesU, const std::vector<int>& patchesV,
                const std::vector<HeightMap>& maps, const Machine& m) {
    const double step = 0.02; // krok po krzywej [cm] (0.2 mm)
    const double eps = 1e-4;  // jak w finishK08
    const double d = 1e-5;    // tuz obok krawedzi

    // kawalki odsunietych platow i siatka ich punktow (do szukania par blisko siebie)
    struct Piece { int owner; std::unique_ptr<OffsetPiece> surf; std::vector<pmath::Vec3> grid; };
    std::vector<Piece> pieces;
    for (size_t s = 0; s < surfaces.size(); ++s) {
        const ParametricSurface* S = surfaces[s];
        const double sgn = outwardSign(S, m);
        const int pu = patchesU[s], pv = patchesV[s];
        auto n = [&](double u, double v) { return S->du(u, v).cross(S->dv(u, v)).normalize() * (float)sgn; };
        auto bottom = [&](int i, int j) { return m.dirToMachine(n((i + 0.5) / pu, (j + 0.5) / pv)).z < -0.1; };
        // ostra krawedz wypukla: normalne rozne, druga scianka ucieka od normalnej pierwszej
        auto convex = [](const pmath::Vec3& n1, const pmath::Vec3& n2, const pmath::Vec3& into2) {
            return n1.dot(n2) < 0.9999f && n1.dot(into2) < 0.0f;
        };
        auto add = [&](OffsetPiece::Kind k, double u0, double u1, double v0, double v1) {
            Piece p{ (int)s, std::make_unique<OffsetPiece>(*S, sgn, r / m.scale, k, u0, u1, v0, v1), {} };
            for (int a = 0; a <= 10; ++a)
                for (int b = 0; b <= 10; ++b) p.grid.push_back(p.surf->eval(a / 10.0, b / 10.0));
            pieces.push_back(std::move(p));
        };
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

    // pary kawalkow z roznych platow: start sledzenia w polowie najblizszej pary punktow siatek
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
                // pod podstawka albo kulka zahacza o inny plat (np. maszt pod zaglem) -> pomijamy
                if (c.z < m.baseZ || others.ballTipZ(c.x, c.y, r + 0.5) > c.z) { flush(); continue; }
                seg.push_back(c);
            }
            flush();
        }

    // kolejnosc: zawsze najblizszy koniec nieuzytego odcinka, przejazd jak w BallPath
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

PathWriter finishK08(const std::vector<const ParametricSurface*>& surfaces,
                     const std::vector<int>& patchesU, const std::vector<int>& patchesV,
                     const std::vector<HeightMap>& maps, const HeightMap& all, const Machine& m) {
    const double r = 4.0;
    const double big = r + 0.5;   // jak w BallPath
    const double stepU = 0.5;     // odstep punktow na linii
    const double stepV = 1.0;     // najwiekszy odstep sasiednich linii
    const double eps = 1e-4;      // tuz przy granicy platu - normalna wlasnej scianki

    BallPath path(all, m, r);
    for (size_t s = 0; s < surfaces.size(); ++s) {
        const ParametricSurface* S = surfaces[s];
        HeightMap others = mergeMaps(maps, (int)s); // model bez obrabianego platu
        double maxDu, maxDv;
        maxDerivatives(S, maxDu, maxDv);

        const double sgn = outwardSign(S, m);

        // czubek kulki dla punktu p i normalnej n, nad podstawka i innymi platami
        auto tipAt = [&](const P3& p, const P3& n) {
            P3 c{ p.x + r * n.x, p.y + r * n.y, p.z + r * n.z - r };
            c.z = std::max(c.z, others.ballTipZ(c.x, c.y, big));
            return c;
        };

        // punkty na linii: w kazdym placie u od granicy do granicy
        const int pu = patchesU[s], pv = patchesV[s];
        const int nu = (int)std::ceil(maxDu * m.scale / (stepU * pu));
        std::vector<double> us;
        for (int i = 0; i < pu; ++i)
            for (int a = 0; a <= nu; ++a) us.push_back((i + eps + (1.0 - 2.0 * eps) * a / nu) / pu);

        bool fwd = true; // zygzak
        for (int j = 0; j < pv; ++j) {
            // scianka v w [j/pv, (j+1)/pv]: liczba linii z najwiekszej szerokosci scianki
            double w = 0.0;
            for (int a = 0; a <= 32; ++a)
                for (int b = 0; b <= 8; ++b)
                    w = std::max(w, (double)S->dv(a / 32.0, (j + eps + (1.0 - 2.0 * eps) * b / 8) / pv).length());
            int lines = std::max(1, (int)std::ceil(w * m.scale / pv / stepV));

            for (int k = 0; k <= lines; ++k) {
                double v = (j + eps + (1.0 - 2.0 * eps) * k / lines) / pv; // k = 0 i k = lines: krawedzie scianki
                bool jump = true; // poczatek linii albo przerwa -> przejazd
                bool any = false;
                P3 prevP, prevN;  // poprzedni punkt linii i jego normalna
                for (size_t a = 0; a < us.size(); ++a) {
                    double u = us[fwd ? a : us.size() - 1 - a];
                    pmath::Vec3 du = S->du(u, v), dv = S->dv(u, v);
                    // zdegenerowany punkt: pochodna ~0, brak normalnej
                    if (du.length() < 1e-3 * maxDu || dv.length() < 1e-3 * maxDv) { jump = true; continue; }
                    P3 n = m.dirToMachine(du.cross(dv).normalize() * (float)sgn);
                    if (n.z < -0.1) { jump = true; continue; } // spod - normalna w dol
                    P3 p = m.toMachine(S->eval(u, v));
                    // ostra krawedz (normalna skreca o > 0.05 rad): kulka obraca sie wokol krawedzi,
                    // punkty posrednie zamiast prostej, ktora scina krawedz
                    if (!jump) {
                        double cosA = prevN.x * n.x + prevN.y * n.y + prevN.z * n.z;
                        int steps = (int)std::ceil(std::acos(std::min(1.0, cosA)) / 0.05);
                        for (int i = 1; i < steps; ++i) {
                            double t = (double)i / steps;
                            P3 d{ prevN.x + t * (n.x - prevN.x), prevN.y + t * (n.y - prevN.y), prevN.z + t * (n.z - prevN.z) };
                            double len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
                            P3 q{ prevP.x + t * (p.x - prevP.x), prevP.y + t * (p.y - prevP.y), prevP.z + t * (p.z - prevP.z) };
                            path.moveTo(tipAt(q, { d.x / len, d.y / len, d.z / len }), false);
                        }
                    }
                    path.moveTo(tipAt(p, n), jump);
                    prevP = p;
                    prevN = n;
                    jump = false;
                    any = true;
                }
                if (any) fwd = !fwd;
            }
        }
    }
    cornersK08(path, r, surfaces, patchesU, patchesV, maps, m); // krzywe przeciec na koncu tej samej sciezki
    return path.finish();
}

std::string generatePaths(Scene& scene) {
    const std::string outputDir = "../paths";

    // Płaty modelu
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


    // Model 
    Machine m;
    centerModel(surfaces, m);
    // osobna mapa kazdego platu i wspolna mapa modelu
    std::vector<HeightMap> maps(surfaces.size());
    for (size_t k = 0; k < surfaces.size(); ++k) maps[k].build({ surfaces[k] }, m);
    HeightMap hm = mergeMaps(maps, -1);

    std::error_code ec;
    std::filesystem::create_directories(outputDir, ec);

    std::string log;
    auto save = [&](const PathWriter& w, const std::string& name) {
        log += (w.save(outputDir + "/" + name) ? "Zapisano " : "Blad zapisu ") + name + "\n";
    };
    save(roughingK16(hm, m), "1.k16");
    save(baseF10(hm, m), "2.f10");
    save(contourF10(hm, m), "3.f10");
    save(finishK08(surfaces, patchesU, patchesV, maps, hm, m), "4.k08");
    return log;
}

} // namespace paths
