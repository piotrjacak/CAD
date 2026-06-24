#pragma once
#include "ParametricSurface.h"
#include <vector>
#include <cstdint>

// One barrier polyline in parameter space.
struct TrimCurve { const std::vector<UV>* pts; bool closed; };

// Build an N x N region mask
std::vector<uint8_t> buildTrimMask(const std::vector<TrimCurve>& curves,
                                   bool wrapU, bool wrapV, int N);
