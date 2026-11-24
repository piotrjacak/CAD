#include "paths/PathWriter.h"
#include <cstdio>

namespace paths {

bool PathWriter::save(const std::string& file) const {
    FILE* f = std::fopen(file.c_str(), "wb"); // binarnie, żeby CRLF zapisał się dokładnie
    if (!f) return false;
    int n = 1;
    for (const P3& p : pts)
        std::fprintf(f, "N%dG01X%.3fY%.3fZ%.3f\r\n", n++, p.x, p.y, p.z);
    std::fclose(f);
    return true;
}

} // namespace paths
