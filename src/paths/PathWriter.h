#pragma once
#include "paths/Machine.h"
#include <string>
#include <vector>

namespace paths {


class PathWriter {
public:
    void add(double x, double y, double z) { pts.push_back(P3{ x, y, z }); }

    // "N<nr>G01X<x>Y<y>Z<z>", CRLF, .3f
    bool save(const std::string& file) const;

private:
    std::vector<P3> pts;
};

} // namespace paths
