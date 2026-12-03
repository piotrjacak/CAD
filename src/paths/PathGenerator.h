#pragma once
#include "paths/BallPath.h"
#include "paths/HeightMap.h"
#include "paths/Machine.h"
#include "paths/PathWriter.h"
#include "ParametricSurface.h"
#include <string>
#include <vector>

class Scene;

namespace paths {

const double flatR = 5.0; // promien F10

// czy F10 postawiony na podstawce w (x, y) wchodzi w model (zapas 0.75 mm)
inline bool nearModel(const HeightMap& hm, const Machine& m, double x, double y) {
    return hm.flatTipZ(x, y, flatR + 0.75) > m.baseZ + 1e-6;
}

// obrobka zgrubna
PathWriter roughingK16(const HeightMap& hm, const Machine& m);

// podstawka: linie wzdluz X co 2R - R/10 (eps), z obu stron klocka az do modelu
PathWriter baseF10(const HeightMap& hm, const Machine& m);

// obwiednia: blokada komorek z modelem i kontur wokol nich na wysokosci podstawki
PathWriter contourF10(const HeightMap& hm, const Machine& m);

// orientacja platu: w najwyzszym punkcie normalna ma isc w gore (+1 albo -1)
double outwardSign(const ParametricSurface* S, const Machine& m);

// krzywe przeciec: kulka dotyka naraz dwoch platow, wiec jej srodek lezy na przecieciu ich powierzchni odsunietych o r.
// Kazdy plat to wypukla bryla - odsuniecie = scianki odsuniete o r + rurki wokol ostrych krawedzi.
// Przecinamy kazdy kawalek jednego platu z kazdym kawalkiem drugiego (sledzenie przeciecia z CAD-a).
void cornersK08(BallPath& path, double r, const std::vector<const ParametricSurface*>& surfaces,
                const std::vector<int>& patchesU, const std::vector<int>& patchesV,
                const std::vector<HeightMap>& maps, const Machine& m);

// obrobka dokladna: linie wzdluz u (wzdluz ostrych krawedzi), srodek kulki = punkt + r * normalna
// ostre krawedzie C0 leza tylko na granicach platow, wiec kazdy plat (scianka) ma osobne linie,
// a pierwsza i ostatnia linia scianki idzie dokladnie po jej krawedzi; na koniec krzywe przeciec
PathWriter finishK08(const std::vector<const ParametricSurface*>& surfaces,
                     const std::vector<int>& patchesU, const std::vector<int>& patchesV,
                     const std::vector<HeightMap>& maps, const HeightMap& all, const Machine& m);

// wszystkie pliki sciezek do ../paths
std::string generatePaths(Scene& scene);

} // namespace paths
