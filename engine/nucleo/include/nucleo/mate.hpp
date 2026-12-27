#pragma once
// Vettori, quaternioni, inerzie. Assi del corpo: x avanti, y a sinistra, z in alto. Mondo: x est, y nord, z in alto.
// Tutti e due destrorsi: il quaternione porta dal corpo al mondo senza cambi di segno.

#include <algorithm>
#include <cmath>
#include <numbers>

namespace kots {

inline constexpr double PI = std::numbers::pi;
inline constexpr double GRADI = PI / 180.0;
inline constexpr double G0 = 9.80665;

struct V3 {
    double x = 0.0, y = 0.0, z = 0.0;
    V3& operator+=(V3 b) { x += b.x, y += b.y, z += b.z; return *this; }
    V3& operator-=(V3 b) { x -= b.x, y -= b.y, z -= b.z; return *this; }
    V3& operator*=(double k) { x *= k, y *= k, z *= k; return *this; }
};
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
inline V3 operator*(V3 a, double k) { return {a.x * k, a.y * k, a.z * k}; }
inline V3 operator*(double k, V3 a) { return a * k; }
inline double punto(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 vett(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double norma(V3 a) { return std::sqrt(punto(a, a)); }
inline V3 unita(V3 a) {
    const double n = norma(a);
    return n > 1e-12 ? a * (1.0 / n) : V3{1.0, 0.0, 0.0};
}
inline bool finito(V3 a) { return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z); }

struct Quat {
    double w = 1.0, x = 0.0, y = 0.0, z = 0.0;
    static Quat asse(V3 a, double ang) {
        a = unita(a);
        const double s = std::sin(ang * 0.5);
        return {std::cos(ang * 0.5), a.x * s, a.y * s, a.z * s};
    }
    // prua dall'est in senso antiorario, beccheggio positivo a cabrare, rollio positivo con l'ala destra in basso
    static Quat assetto(double prua, double beccheggio, double rollio);
    Quat coniugato() const { return {w, -x, -y, -z}; }
    V3 ruota(V3 v) const {
        const V3 u{x, y, z};
        const V3 t = vett(u, v) * 2.0;
        return v + t * w + vett(u, t);
    }
    V3 inversa(V3 v) const { return coniugato().ruota(v); }
    void normalizza() {
        const double n = std::sqrt(w * w + x * x + y * y + z * z);
        if (n > 1e-12) w /= n, x /= n, y /= n, z /= n;
        else *this = Quat{};
    }
};
inline Quat operator*(Quat a, Quat b) {
    return {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w};
}
inline Quat Quat::assetto(double prua, double beccheggio, double rollio) {
    return asse({0, 0, 1}, prua) * asse({0, 1, 0}, -beccheggio) * asse({1, 0, 0}, rollio);
}

struct Assetto {
    double prua = 0, beccheggio = 0, rollio = 0;   // radianti
};
inline Assetto assetto_di(Quat q) {
    const V3 a = q.ruota({1, 0, 0}), s = q.ruota({0, 1, 0}), u = q.ruota({0, 0, 1});
    return {std::atan2(a.y, a.x), std::asin(std::clamp(a.z, -1.0, 1.0)), std::atan2(s.z, u.z)};
}

// matrice simmetrica d'inerzia
struct Inerzia {
    double xx = 0, yy = 0, zz = 0, xy = 0, xz = 0, yz = 0;
    V3 per(V3 v) const { return {xx * v.x + xy * v.y + xz * v.z, xy * v.x + yy * v.y + yz * v.z, xz * v.x + yz * v.y + zz * v.z}; }
    void punto_massa(double m, V3 r) {
        xx += m * (r.y * r.y + r.z * r.z), yy += m * (r.x * r.x + r.z * r.z), zz += m * (r.x * r.x + r.y * r.y);
        xy -= m * r.x * r.y, xz -= m * r.x * r.z, yz -= m * r.y * r.z;
    }
    void scatola(double m, V3 semi) {   // parallelepipedo pieno, semilati
        xx += m / 3.0 * (semi.y * semi.y + semi.z * semi.z), yy += m / 3.0 * (semi.x * semi.x + semi.z * semi.z), zz += m / 3.0 * (semi.x * semi.x + semi.y * semi.y);
    }
    V3 risolvi(V3 b) const {   // I · w = b
        const double a = yy * zz - yz * yz, c = xz * yz - xy * zz, d = xy * yz - yy * xz;
        const double det = xx * a + xy * c + xz * d;
        if (std::abs(det) < 1e-12) return {};
        const double e = xx * zz - xz * xz, f = xy * xz - xx * yz, g = xx * yy - xy * xy;
        return {(a * b.x + c * b.y + d * b.z) / det, (c * b.x + e * b.y + f * b.z) / det, (d * b.x + f * b.y + g * b.z) / det};
    }
};

inline double liscio(double a, double b, double v) {
    const double t = std::clamp((v - a) / (b - a), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}
inline double misto(double a, double b, double t) { return a + (b - a) * t; }

// --- atmosfera ISA, bassa quota ---
struct Aria {
    double t = 288.15, p = 101325.0, rho = 1.225;
};
inline Aria isa(double h) {
    h = std::clamp(h, -500.0, 11000.0);
    const double t = 288.15 - 0.0065 * h, p = 101325.0 * std::pow(t / 288.15, 5.25588);
    return {t, p, p / (287.053 * t)};
}

}  // namespace kots
