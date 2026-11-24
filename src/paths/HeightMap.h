#pragma once
#include "paths/Machine.h"
#include "ParametricSurface.h"
#include <cmath>
#include <vector>

namespace paths {

// Mapa wysokości modelu: siatka n x n komórek nad całym klockiem.
// Każda komórka pamięta najwyższe Z modelu nad nią (podstawka = baseZ).
class HeightMap {
public:
    double cell = 0.5;  // rozmiar komórki [mm]
    int n = 0;          // liczba komórek w X i w Y
    double minXY = 0.0; // współrzędna lewego dolnego rogu siatki
    double baseZ = 0.0;
    std::vector<double> h;

    // Gęste próbkowanie powierzchni i zapamiętanie najwyższego punktu w każdej komórce
    void build(const std::vector<const ParametricSurface*>& surfaces, const Machine& m);

    // "Opuszczanie freza na mapę": najniższe Z czubka, przy którym frez w (x, y)
    // nie wchodzi w model ani w podstawkę.
    double ballTipZ(double x, double y, double r) const; // frez kulisty o promieniu r
    double flatTipZ(double x, double y, double r) const; // frez płaski o promieniu r

private:
    int index(double c) const { return (int)std::floor((c - minXY) / cell); }
    double center(int i) const { return minXY + (i + 0.5) * cell; }
    double at(int i, int j) const { return h[(size_t)j * n + i]; }
};

// Środek obrysu modelu -> środek klocka (ustawia m.offX, m.offY)
void centerModel(const std::vector<const ParametricSurface*>& surfaces, Machine& m);

} // namespace paths
