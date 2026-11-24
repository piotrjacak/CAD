#pragma once
#include "paths/Machine.h"
#include <string>
#include <vector>

namespace paths {

// Ścieżka narzędzia: kolejne położenia czubka freza, zapisywane jako ruchy G01.
class PathWriter {
public:
    void add(double x, double y, double z) { pts.push_back(P3{ x, y, z }); }

    // Zapis w formacie z lab1: "N<nr>G01X<x>Y<y>Z<z>", 3 miejsca po przecinku, CRLF
    bool save(const std::string& file) const;

private:
    std::vector<P3> pts;
};

} // namespace paths
