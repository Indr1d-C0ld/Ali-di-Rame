#include "suono/aria.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace kots {

double velocita_suono(double g) { return 331.3 * std::sqrt(1 + g / 273.15); }
double decibel(double pa) { return 20 * std::log10(std::max(1e-9, pa) / 2e-5); }
double pascal(double db) { return 2e-5 * std::pow(10.0, db / 20); }

double assorbe(double f, double gradi, double umido, double atm) {
    const double T = gradi + 273.15, t = T / 293.15;
    const double h = 100 * umido * std::pow(10.0, -6.8346 * std::pow(273.16 / T, 1.261) + 4.6151) / atm;   // vapore, % di molecole
    const double fo = atm * (24 + 4.04e4 * h * (0.02 + h) / (0.391 + h)), fn = atm / std::sqrt(t) * (9 + 280 * h * std::exp(-4.170 * (std::cbrt(1 / t) - 1)));
    return 8.686 * f * f * (1.84e-11 / atm * std::sqrt(t) + std::pow(t, -2.5) * (0.01275 * std::exp(-2239.1 / T) / (fo + f * f / fo) + 0.1068 * std::exp(-3352.0 / T) / (fn + f * f / fn)));
}

double taglio_aria(double r, double gradi, double umido, double atm) {
    if (r * assorbe(20000, gradi, umido, atm) < 3) return 20000;
    double lo = 20, hi = 20000;
    for (int i = 0; i < 14; ++i) {
        const double f = std::sqrt(lo * hi);
        (r * assorbe(f, gradi, umido, atm) < 3 ? lo : hi) = f;
    }
    return lo;
}

namespace {
double bessel(int n, double x) {        // J_n, serie: qui x < n, bastano pochi termini
    double t = 1;
    for (int i = 1; i <= n; ++i) t *= x / 2 / i;
    double s = t;
    for (int k = 1; k < 24; ++k) {
        t *= -(x * x / 4) / (k * (n + k)), s += t;
        if (std::abs(t) < 1e-12 * std::abs(s)) break;
    }
    return s;
}
}  // namespace

double gutin(int o, double T, double P, double R, double giri, double c, double S, double coseno) {
    const double M = giri * R / c;
    if (M < 0.02 || S <= 0) return 0;
    const double A = std::numbers::pi * R * R, seno = std::sqrt(std::max(0.0, 1 - coseno * coseno));
    return std::abs(M * R * o / (2 * std::numbers::sqrt2 * S * A) * (P / (0.64 * c * M * M) - T * coseno) * bessel(o, 0.8 * M * o * seno));
}

Eolico eolico(double u, double d, double lungo, double r, double rho, double c) {
    const double Re = rho * u * d / 1.81e-5;
    if (Re < 60 || r <= 0) return {};
    const double l = Re < 180 ? 0.2684 : Re < 360 ? 0.2470 : Re < 1300 ? 0.2257 : Re < 5000 ? 0.2040 : 0.1776;
    const double t = Re < 180 ? -1.0356 : Re < 360 ? -0.8750 : Re < 1300 ? -0.4402 : Re < 5000 ? 0.3364 : 2.2023;
    const double St = l + t / std::sqrt(Re), f = St * u / d;
    const double insieme = std::min(lungo, std::pow(10.0, 1.536) * std::pow(Re, -0.245) * d);   // il tratto che stacca vortici tutto insieme
    const double I = std::sqrt(2 * std::numbers::pi) * St * St * insieme * lungo * rho * std::pow(u, 6) / (32 * c * c * c * r * r);
    return {f, std::sqrt(I * rho * c), f * (4.624e-5 * std::min(Re, 1.9e5) + 0.9797) / 100};
}

Onda scoppio_in_aria(double r, double kg) {
    const double w3 = std::cbrt(kg), Z = std::max(0.4, r / w3);
    const double presto = std::min(r, 12 * w3), poi = r > 12 * w3 ? 1 + 0.15 * std::log(r / (12 * w3)) : 1.0;   // l'onda si allunga in fretta vicino, poi piano
    return {1e5 * (0.84 / Z + 2.7 / (Z * Z) + 7.0 / (Z * Z * Z)), 1.5e-3 * std::sqrt(w3 * presto) * poi};
}

Onda onda_di_testa(double M, double b, double d, double l, double c, double p0) {
    if (M <= 1.01) return {};
    const double q = M * M - 1;
    b = std::max(b, 0.15);
    return {0.53 * p0 * std::pow(q, 0.125) * d / (std::pow(b, 0.75) * std::pow(l, 0.25)), 1.82 * M * std::pow(b, 0.25) * d / (c * std::pow(q, 0.375) * std::pow(l, 0.25))};
}

}  // namespace kots
