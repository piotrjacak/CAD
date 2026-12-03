#pragma once
#include "paths/HeightMap.h"
#include "paths/Machine.h"
#include "paths/PathWriter.h"

namespace paths {

// sciezka kulki: punkty na modelu + przejazdy nad modelem miedzy nimi
struct BallPath {
    const HeightMap& all; // mapa calego modelu
    const Machine& m;
    double big;           // wieksza kulka, ten sam czubek - zapas na niedokladnosc mapy
    double edge;          // kulka calkiem poza klockiem
    PathWriter w;
    P3 last;
    bool started = false;

    BallPath(const HeightMap& all, const Machine& m, double r);

    // jump: dojazd z last nad modelem (co 0.5 mm, kulka opuszczona na mape), inaczej prosto
    void moveTo(const P3& p, bool jump);

    // uniesienie na koniec
    PathWriter finish();
};

} // namespace paths
