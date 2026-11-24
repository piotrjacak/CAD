#pragma once
#include <string>

class Scene;

namespace paths {

// Generuje pliki ścieżek dla wszystkich płatów Béziera ze sceny do folderu ../paths
// (względem src/, czyli cad/CAD/paths). Zwraca krótki log (ASCII).
std::string generatePaths(Scene& scene);

} // namespace paths
