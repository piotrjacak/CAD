#pragma once
#include "paths/HeightMap.h"
#include "paths/Machine.h"
#include "paths/PathWriter.h"

namespace paths {

struct BallPath {
    const HeightMap& all;
    const Machine& m;
    double r;             // promien kulki
    double edge;
    PathWriter w;
    P3 last;
    bool started = false;

    BallPath(const HeightMap& all, const Machine& m, double r);

    void moveTo(const P3& p, bool jump);

    PathWriter finish();
};

} // namespace paths
