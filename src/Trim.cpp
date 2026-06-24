#include "Trim.h"
#include <cmath>
#include <vector>

namespace {

double fold01(double t, bool wrap) {
    if (wrap) return t - std::floor(t);
    return t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
}

int cellOf(double t, int N) {
    int i = (int)(t * N);
    if (i < 0) i = 0;
    if (i > N - 1) i = N - 1;
    return i;
}

} // namespace

std::vector<uint8_t> buildTrimMask(const std::vector<TrimCurve>& curves,
                                   bool wrapU, bool wrapV, int N) {
    std::vector<uint8_t> barrier(N * N, 0);
    // Mark the curve in the array
    auto mark = [&](int x, int y) {
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                if (dx && dy) continue;
                int xx = x + dx, yy = y + dy;
                if (wrapU) xx = (xx % N + N) % N; else if (xx < 0 || xx >= N) continue;
                if (wrapV) yy = (yy % N + N) % N; else if (yy < 0 || yy >= N) continue;
                barrier[yy * N + xx] = 1;
            }
    };

    // Rasterize each segment by dense sampling along the shortest path.
    auto rasterize = [&](const UV& p0, const UV& p1) {
        double du = p1.u - p0.u, dv = p1.v - p0.v;
        if (wrapU) { if (du > 0.5) du -= 1.0; else if (du < -0.5) du += 1.0; }
        if (wrapV) { if (dv > 0.5) dv -= 1.0; else if (dv < -0.5) dv += 1.0; }
        int steps = (int)(std::max(std::fabs(du), std::fabs(dv)) * N) + 1;
        for (int s = 0; s <= steps; ++s) {
            double t = (double)s / steps;
            double u = fold01(p0.u + du * t, wrapU);
            double v = fold01(p0.v + dv * t, wrapV);
            mark(cellOf(u, N), cellOf(v, N));
        }
    };

    // Snap to boundary if not wrapped
    auto toBoundary = [&](const UV& p) {
        UV e = p; double best = 1e9;
        if (!wrapU) { if (p.u < best)     { best = p.u;     e = {0.0, p.v}; }
                      if (1.0 - p.u < best){ best = 1.0-p.u; e = {1.0, p.v}; } }
        if (!wrapV) { if (p.v < best)     { best = p.v;     e = {p.u, 0.0}; }
                      if (1.0 - p.v < best){ best = 1.0-p.v; e = {p.u, 1.0}; } }
        return e;
    };

    for (const TrimCurve& tc : curves) {
        const std::vector<UV>& curve = *tc.pts;
        for (size_t i = 1; i < curve.size(); ++i) rasterize(curve[i - 1], curve[i]);
        if (tc.closed) {
            if (curve.size() > 1) rasterize(curve.back(), curve.front());
        } else if (curve.size() > 1) {
            rasterize(toBoundary(curve.front()), curve.front());
            rasterize(curve.back(), toBoundary(curve.back()));
        }
    }

    // Flood fill
    std::vector<int> label(N * N, -1);
    int seed = -1;
    for (int i = 0; i < N * N; ++i) if (!barrier[i]) { seed = i; break; }

    if (seed >= 0) {
        std::vector<int> stack{seed};
        label[seed] = 0;
        while (!stack.empty()) {
            int c = stack.back(); stack.pop_back();
            int x = c % N, y = c / N;
            const int dxs[4] = {1, -1, 0, 0}, dys[4] = {0, 0, 1, -1};
            for (int k = 0; k < 4; ++k) {
                int xx = x + dxs[k], yy = y + dys[k];
                if (wrapU) xx = (xx % N + N) % N; else if (xx < 0 || xx >= N) continue;
                if (wrapV) yy = (yy % N + N) % N; else if (yy < 0 || yy >= N) continue;
                int n = yy * N + xx;
                if (barrier[n] || label[n] == 0) continue;
                label[n] = 0;
                stack.push_back(n);
            }
        }
    }

    std::vector<uint8_t> mask(N * N);
    for (int i = 0; i < N * N; ++i) mask[i] = (label[i] == 0) ? 0 : 255;

    // Add the barrier to one side
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x) {
            if (!barrier[y * N + x]) continue;
            const int dxs[4] = {1, -1, 0, 0}, dys[4] = {0, 0, 1, -1};
            for (int k = 0; k < 4; ++k) {
                int xx = x + dxs[k], yy = y + dys[k];
                if (xx < 0 || xx >= N || yy < 0 || yy >= N) continue;
                if (!barrier[yy * N + xx]) { mask[y * N + x] = mask[yy * N + xx]; break; }
            }
        }

    return mask;
}
