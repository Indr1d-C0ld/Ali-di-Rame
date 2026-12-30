#pragma once
// Una strada fatta di segmenti, misurata in metri dal suo capo. Prima del capo e dopo la fine continua dritta.

#include <algorithm>
#include <cmath>
#include <vector>

#include "nucleo/mate.hpp"

namespace kots {

struct Percorso {
    std::vector<V3> n;
    bool vuoto() const { return n.size() < 2; }
    double lungo() const {
        double l = 0;
        for (std::size_t i = 0; i + 1 < n.size(); ++i) l += piano(n[i], n[i + 1]);
        return l;
    }
    V3 a(double s, V3* verso = nullptr) const {
        for (std::size_t i = 0; i + 1 < n.size(); ++i) {
            const double l = piano(n[i], n[i + 1]);
            if (s > l && i + 2 < n.size()) { s -= l; continue; }
            const V3 u = dir(i);
            if (verso) *verso = u;
            return n[i] + u * s;
        }
        return n.empty() ? V3{} : n[0];
    }
    double metri(V3 p) const {                             // a che punto è chi sta in p
        double fatti = 0, meglio = 1e18, dove = 0;
        for (std::size_t i = 0; i + 1 < n.size(); ++i) {
            const double l = piano(n[i], n[i + 1]), t = punto({p.x - n[i].x, p.y - n[i].y, 0}, dir(i));
            const double s = std::clamp(t, i == 0 ? -1e9 : 0.0, i + 2 == n.size() ? 1e9 : l);
            if (const double d = piano(p, n[i] + dir(i) * s); d < meglio) meglio = d, dove = fatti + s;
            fatti += l;
        }
        return dove;
    }
    Percorso da(double s) const {                          // quello che resta a chi parte da lì
        Percorso r;
        r.n.push_back(a(s));
        double fatti = 0;
        for (std::size_t i = 0; i < n.size(); fatti += i + 1 < n.size() ? piano(n[i], n[i + 1]) : 0, ++i) if (fatti > s + 3) r.n.push_back(n[i]);
        if (r.n.size() < 2) { V3 u{1, 0, 0}; a(s, &u), r.n.push_back(r.n[0] + u * 10.0); }
        return r;
    }

private:
    static double piano(V3 x, V3 y) { return std::hypot(x.x - y.x, x.y - y.y); }
    V3 dir(std::size_t i) const { return unita(V3{n[i + 1].x - n[i].x, n[i + 1].y - n[i].y, 0}); }
};

}  // namespace kots
