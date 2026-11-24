"""Generuje model statku z gładkimi rurami C2 (kadłub, maszt, żagiel) i dziobem C0.

Jednostka: 1 = 1 cm. Podstawka to płaszczyzna y = 0 (oś Y w górę).
Każda rura ma płaski spód leżący na y = 0 (płaskorzeźba) i kończy się szpicem na podstawce.
Uruchomienie: python make_ship_c2.py [plik_wyjsciowy.json]
"""
import json
import os
import sys

TIP = 0.02  # rozmiar przekroju na czubku rury (0.2 mm)

# ---------------------------------------------------------------- przekroje


def ring(sc, wb, wt, h):
    """12 punktów de Boora przekroju rury C2 z płaskim spodem na y = 0.

    sc - środek przekroju (współrzędna boczna)
    wb - połowa szerokości przy podstawce, wt - połowa szerokości "dachu", h - wysokość
    Narożniki przy podstawce to potrójne punkty -> ostry róg (jak w starym modelu),
    reszta przekroju jest gładka. Zwraca listę (s, y).
    """
    top_r, top_l = (sc + wt, h), (sc - wt, h)
    side_r, side_l = (sc + (wb + wt) / 2, h / 2), (sc - (wb + wt) / 2, h / 2)
    base_r, base_l = (sc + wb, 0.0), (sc - wb, 0.0)
    return [(sc, h), top_r, side_r, base_r, base_r, base_r,
            (sc, 0.0), base_l, base_l, base_l, side_l, top_l]


def tip_ring(sc):
    """Maleńki przekrój czubka - leży na podstawce."""
    return ring(sc, TIP, TIP * 0.8, TIP)


def tube(tip0, stations, tip1):
    """Kolumny rury: czubek x3, przekroje, czubek x3 (potrójny = rura kończy się dokładnie w czubku)."""
    return [tip0] * 3 + stations + [tip1] * 3


def lerp(a, b, t):
    return a + (b - a) * t

# ------------------------------------------------------------- kadłub (C2)
# Oś rury wzdłuż +x, przekrój w płaszczyźnie (z, y). Wartości przekrojów jak w starym modelu.
HULL_ZC = 4.5
HULL_STATIONS = [  # x, wb (szer. przy podstawce), wt (szer. dachu), h (wysokość)
    (2.00, 0.50, 0.42, 0.475),
    (3.92, 1.30, 1.105, 1.24),
    (5.83, 2.00, 1.70, 1.90),
    (7.75, 2.20, 1.87, 2.09),
    (9.67, 2.00, 1.70, 1.90),
    (11.58, 1.30, 1.105, 1.24),
    (13.50, 0.50, 0.42, 0.475),
]


def hull_grid():
    cols = tube((1.6, tip_ring(HULL_ZC)),
                [(x, ring(HULL_ZC, wb, wt, h)) for x, wb, wt, h in HULL_STATIONS],
                (13.9, tip_ring(HULL_ZC)))
    return [[(x, y, s) for s, y in r] for x, r in cols]  # s to z

# ------------------------------------------------------- maszt + płetwa (C2)
# Oś wzdłuż +z, przekrój w (x, y). Stary model: liniowe zwężanie od z = 0.4 do z = 13.


def mast_section(z):
    t = (z - 0.4) / 12.6
    return lerp(0.45, 0.25, t), lerp(0.22, 0.12, t), lerp(0.4275, 0.24, t)


def mast_grid():
    xc = 7.0
    stations = []
    for z in [0.9, 2.5, 4.1, 5.7, 7.3, 8.9, 10.5, 12.1]:
        wb, wt, h = mast_section(z)
        stations.append((z, ring(xc, wb, wt, h)))
    cols = tube((0.4, tip_ring(xc)), stations, (12.9, tip_ring(xc)))
    return [[(s, y, z) for s, y in r] for z, r in cols]

# ------------------------------------------------------------- żagiel (C2)
# Oś wzdłuż +z, przekrój w (x, y): od masztu (x = 7) do tylnej krawędzi L(z).
# Zmiana względem starego modelu: grubość 0.12 -> 0.30..0.20 (żeby było co frezować).


def sail_edge(z):
    return 10.5 - (z - 5.5) * (3.3 / 6.8)


def sail_grid():
    stations = []
    for z in [5.8, 6.8, 7.8, 8.8, 9.8, 10.8, 11.8]:
        w = (sail_edge(z) - 7.0) / 2
        h = lerp(0.30, 0.20, (z - 5.5) / 6.8)
        stations.append((z, ring(7.0 + w, w, w, h)))
    # dolny czubek schowany w kadłubie, górny przy maszcie
    cols = tube((5.0, tip_ring((7.0 + sail_edge(5.0)) / 2)), stations, (12.5, tip_ring(7.1)))
    return [[(s, y, z) for s, y in r] for z, r in cols]

# --------------------------------------------------------------- dziób (C0)
# Jeden płat Béziera wzdłuż x, przekrój trójkąt z płaskim spodem (jak w starym modelu),
# górny grzbiet = ostrze C0. Zmiany: początek schowany głębiej w kadłubie, czubek zwężony do punktu.
BOW_COLS = [  # x, wysokość grzbietu, z_min, z_max
    (9.70, 0.80, 5.05, 6.15),
    (11.50, 0.80, 5.05, 6.15),
    (13.20, 0.50, 5.20, 6.00),
    (14.30, TIP, 5.60 - TIP, 5.60 + TIP),
]


def bow_ring(zmin, zmax, h):
    zc = (zmin + zmax) / 2
    corners = [(zc, h), (zmin, 0.0), (zmax, 0.0)]  # grzbiet, narożnik, narożnik
    pts = []
    for a, b, n in [(0, 1, 3), (1, 2, 3), (2, 0, 3)]:  # 3 boki x 3 punkty, spód 3 punkty
        for k in range(n):
            t = k / n
            pts.append((lerp(corners[a][0], corners[b][0], t), lerp(corners[a][1], corners[b][1], t)))
    return pts  # 9 punktów, 10. (= pierwszy) dokłada zapis


def bow_grid():
    return [[(x, y, s) for s, y in bow_ring(zmin, zmax, h)] for x, h, zmin, zmax in BOW_COLS]

# ------------------------------------------------------------------- zapis


def orient(cols):
    """Normalna du x dv ma patrzeć na zewnątrz, czyli w górę na szczycie rury (punkt 0 przekroju).
    du ~ krok wzdłuż rury, dv ~ krok po obwodzie - liczone z punktów kontrolnych."""
    mid = len(cols) // 2
    du = [cols[mid + 1][0][k] - cols[mid][0][k] for k in range(3)]
    dv = [cols[mid][1][k] - cols[mid][0][k] for k in range(3)]
    ny = du[2] * dv[0] - du[0] * dv[2]  # składowa y iloczynu du x dv
    if ny < 0:
        cols = [[c[0]] + c[1:][::-1] for c in cols]  # odwrócenie kierunku obiegu
    return cols


def build():
    parts = [
        ("Kadlub", hull_grid(), True),
        ("Maszt + pletwa", mast_grid(), True),
        ("Zagiel", sail_grid(), True),
        ("Dziob (ostrze C0)", bow_grid(), False),
    ]
    points, geometry = [], []
    next_id = 1
    for name, cols, c2 in parts:
        cols = orient(cols)
        nu, nv = len(cols), len(cols[0])
        ids = [[0] * nu for _ in range(nv)]
        for j in range(nv):
            for i in range(nu):
                x, y, z = cols[i][j]
                points.append({"id": next_id, "name": f"Point {next_id}",
                               "position": {"x": round(x, 5), "y": round(y, 5), "z": round(z, 5)}})
                ids[j][i] = next_id
                next_id += 1
        overlap = 3 if c2 else 1  # zawinięcie: powtórzone pierwsze wiersze
        rows = ids + ids[:overlap]
        geometry.append({"objectType": "bezierSurfaceC2" if c2 else "bezierSurfaceC0",
                         "id": 0, "name": name,
                         "controlPoints": [{"id": pid} for r in rows for pid in r],
                         "size": {"u": nu, "v": len(rows)},
                         "samples": {"u": 4, "v": 4}})
    for g in geometry:
        g["id"] = next_id
        next_id += 1
    return {"points": points, "geometry": geometry}


if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "..", "models", "ship_c2.json")
    scene = build()
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, "w", encoding="utf-8") as f:
        json.dump(scene, f, indent=2)
    print("zapisano", os.path.abspath(out))
