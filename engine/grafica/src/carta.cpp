#include "grafica/carta.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "fili.hpp"
#include "grafica/rumore.hpp"
#include "grafica/tavolozza.hpp"
#include "nucleo/campagna.hpp"
#include "nucleo/rilievo.hpp"

namespace kots {

using namespace rampa;

namespace {
std::uint8_t tono(Rampa r, double l, int x, int y) { return r.in(static_cast<int>(std::floor(l * r.gradini + (retino(x, y) - 0.5) * 0.95))); }

// la china di un punto, presa larga quanto un trattino
V3 china(double X, double Y, double d) {
    const Rilievo& r = Rilievo::piave();
    return {(r.quota(X + d, Y) - r.quota(X - d, Y)) / (2 * d), (r.quota(X, Y + d) - r.quota(X, Y - d)) / (2 * d), r.quota(X, Y)};
}

void scritta(Tela& t, const Carattere& c, int x, int y, std::string_view s, std::uint8_t col, Allinea a, std::uint8_t alone) {
    for (const auto& [dx, dy] : {std::pair{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, 1}, {1, -1}, {-1, 1}}) c.disegna(t, x + dx, y + dy, s, alone, a);
    c.disegna(t, x, y, s, col, a);
}
std::string maiuscolo(std::string s) {   // le città, come sulle carte vere
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
    return s;
}
}  // namespace

void linea_spessa(Tela& t, double x0, double y0, double x1, double y1, std::uint8_t c, int grosso, const Rettangolo* d) {
    const int n = static_cast<int>(std::max(std::abs(x1 - x0), std::abs(y1 - y0))) + 1;
    if (n > 20000) return;
    for (int k = 0; k <= n; ++k) {
        const double u = static_cast<double>(k) / n;
        const int x = static_cast<int>(std::floor(x0 + (x1 - x0) * u)), y = static_cast<int>(std::floor(y0 + (y1 - y0) * u));
        for (int j = 0; j < grosso; ++j)
            for (int i = 0; i < grosso; ++i) {
                const int a = x + i - grosso / 2, b = y + j - grosso / 2;
                if (d && (a < d->x || b < d->y || a >= d->x + d->w || b >= d->y + d->h)) continue;
                t.pixel(a, b, c);
            }
    }
}

void coccarda(Tela& t, int x, int y, bool nostra, int r) {
    if (nostra) {                  // verde, bianco, rosso: la coccarda italiana del 1917–18, col verde al centro
        for (int j = -r; j <= r; ++j)
            for (int i = -r; i <= r; ++i) {
                const double d = std::hypot(i, j);
                if (d <= r + 0.3) t.pixel(x + i, y + j, d > r - 0.7 ? NERO.in(1) : d > r * 0.66 ? ROSSO.in(5) : d > r * 0.33 ? BIANCO.in(7) : VERDE.in(4));
            }
        return;
    }
    for (int j = -r; j <= r; ++j)    // croce patente su campo bianco
        for (int i = -r; i <= r; ++i) {
            const int a = std::abs(i), b = std::abs(j);
            const bool croce = (a <= 1 + b * 2 / 5 && b <= r - 1) || (b <= 1 + a * 2 / 5 && a <= r - 1);
            t.pixel(x + i, y + j, std::max(a, b) == r ? NERO.in(1) : croce ? NERO.in(1) : BIANCO.in(7));
        }
}

void disegna_carta(Tela& t, const Inquadratura& q, const Teatro& te, const CaratteriCarta& ca, const Linea* linea) {
    Trama::comune();
    const Rettangolo r = q.r, prima = t.ritaglio();
    const double m = q.mpp;
    // --- il fondo, un punto alla volta
    a_fette(r.h, 8, [&](int y0, int y1) {
        for (int j = y0; j < y1; ++j) {
            std::uint8_t* riga = t.riga(r.y + j);
            for (int i = 0; i < r.w; ++i) {
                const int x = r.x + i, y = r.y + j;
                const double X = q.X(x + 0.5), Y = q.Y(y + 0.5);
                const auto k = te.qui(X, Y);
                const double macchia = trama(x / 90.0, y / 90.0, 301) - 0.5, grana_ = trama(x / 3.0, y / 3.0, 302) - 0.5;
                double l = 0.83 + 0.14 * macchia + 0.05 * grana_;
                Rampa ra = TELA;
                const bool acqua = k.area >= 0 && k.area < 100;
                if (acqua) {
                    const bool laguna = te.acque[static_cast<std::size_t>(k.area)].laguna;
                    ra = ACQUA, l = laguna ? 0.88 : 0.76 + 0.10 * macchia;
                    if (laguna && trama(X / 700, Y / 700, 221) > 0.58) ra = TELA, l = 0.76;
                    else if ((y + static_cast<int>(3 * trama(x / 40.0, y / 9.0, 303))) % (laguna ? 5 : 4) == 0) l -= 0.13;
                } else if (k.fiume < 0 && k.largo > 60) {
                    if (k.intreccio < 0.25 || Teatro::canale(k) < 1.1 + 0.012 * m) ra = ACQUA, l = 0.62;
                    else ra = CAMPO, l = 0.93 - (retino(x * 3, y * 5) < 0.14 ? 0.25 : 0.0);
                    if (k.fiume > -m * 1.1) ra = ACQUA, l = 0.36;       // la riva, a china
                } else if (k.fiume < std::max(6.0, 0.55 * m) && k.largo <= 60) ra = ACQUA, l = 0.42;
                else if (const V3 c = china(X, Y, std::max(110.0, m)); c.z >= 6) {
                    l -= 0.03 + 0.05 * liscio(100, 1800, c.z) + std::clamp(0.30 * (c.x * 0.7 - c.y * 0.7) * -1.0, -0.05, 0.15);       // la luce viene da nord-ovest, come su ogni carta
                    const double vicino = std::abs(c.z - 100 * std::round(c.z / 100)), pende = std::hypot(c.x, c.y);
                    if (m < 70 && vicino < 0.62 * m * pende && c.z > 50) l -= std::fmod(std::round(c.z / 100), 5) == 0 ? 0.20 : m < 45 ? 0.09 : 0.0;       // le curve di livello, ogni cento metri; più scura ogni cinquecento
                    if (versante(X, Y) == Versante::bosco && grana(x / 3, y / 3, 306) > 0.80 && (x % 3 == 1 || y % 3 == 1)) ra = PRATO, l = 0.50;   // il bosco: puntini verdi
                } else if (trama(X / 2600, Y / 2600, 304) > 0.54 && grana(x / 3, y / 3, 305) > 0.965 && (x % 3 == 1 || y % 3 == 1)) ra = PRATO, l = 0.70;   // gli alberi sparsi della pianura, a crocetta
                if (k.paese >= 0 && k.paese_d < 1.0 && !(acqua && !te.paesi[static_cast<std::size_t>(k.paese)].laguna)) {
                    const bool orlo = k.paese_d > 1.0 - 1.6 * m / te.paesi[static_cast<std::size_t>(k.paese)].raggio, rovina = te.paesi[static_cast<std::size_t>(k.paese)].rovina;
                    ra = orlo ? NERO : ROSSO, l = orlo ? 0.25 : rovina ? ((x + y) % 3 == 0 ? 0.55 : 0.95) : 0.70 - ((x + y) % 4 == 0 ? 0.18 : 0.0);
                }
                riga[x] = tono(ra, l, x, y);
            }
        }
    });
    t.imposta_ritaglio(r);
    // --- il rilievo a tratteggio: ogni trattino scende per la china, fitto e scuro dove il sole non batte
    for (int j = -3; j < r.h + 6; j += 4)
        for (int i = -3; i < r.w + 6; i += 4) {
            const int x = r.x + i + static_cast<int>(4 * grana(i, j, 311)), y = r.y + j + static_cast<int>(4 * grana(i, j, 312));
            const double X = q.X(x), Y = q.Y(y);
            const auto k = te.qui(X, Y);
            if ((k.area >= 0 && k.area < 100) || k.fiume < 0 || k.paese_d < 1) continue;
            const double d = std::max(120.0, 2.5 * m), hx = china(X, Y, d).x, hy = china(X, Y, d).y, g = std::hypot(hx, hy), ripido = g * 4.2;
            if (ripido < 0.12 || ripido < 0.42 + 0.5 * grana(i, j, 313)) continue;
            const double ux = -hx / g, uy = hy / g, ombra = -(ux * 0.7 + uy * 0.7), lungo = 3.0 + 3.6 * std::min(1.0, ripido * 0.6);
            linea_spessa(t, x, y, x + ux * lungo, y + uy * lungo, TERRA.in(ombra < -0.3 ? 2 : ombra < 0.35 ? 4 : 6), 1, &r);
        }
    // --- il reticolo geografico, ogni 5 primi
    char s[40];
    const auto [passo, primi] = m > 45 ? std::pair{1.0 / 12, 5} : std::pair{1.0 / 60, 1};
    double la0, lo0, la1, lo1;
    te.in_geo({q.X(r.x), q.Y(r.y + r.h), 0}, la0, lo0), te.in_geo({q.X(r.x + r.w), q.Y(r.y), 0}, la1, lo1);
    for (double a = std::ceil(la0 / passo) * passo; a < la1; a += passo) {
        const int y = static_cast<int>(q.y(te.da_geo(a, lo0).y));
        for (int x = r.x; x < r.x + r.w; x += 2) t.pixel(x, y, TERRA.in(7));
    }
    for (double o = std::ceil(lo0 / passo) * passo; o < lo1; o += passo) {
        const int x = static_cast<int>(q.x(te.da_geo(la0, o).x));
        for (int y = r.y; y < r.y + r.h; y += 2) t.pixel(x, y, TERRA.in(7));
    }
    // --- strade e ferrovie
    auto segue = [&](const Teatro::Linea& l, auto&& fa) {
        for (std::size_t k = 0; k + 1 < l.n.size(); ++k) {
            const double x0 = q.x(l.n[k].x), y0 = q.y(l.n[k].y), x1 = q.x(l.n[k + 1].x), y1 = q.y(l.n[k + 1].y);
            if (std::max(x0, x1) < r.x - 9 || std::min(x0, x1) > r.x + r.w + 9 || std::max(y0, y1) < r.y - 9 || std::min(y0, y1) > r.y + r.h + 9) continue;
            fa(x0, y0, x1, y1);
        }
    };
    for (const auto& l : te.strade) segue(l, [&](double x0, double y0, double x1, double y1) {
        if (m < 45) linea_spessa(t, x0, y0, x1, y1, TERRA.in(4), 3, &r), linea_spessa(t, x0, y0, x1, y1, ROSSO.in(6), 1, &r);
        else linea_spessa(t, x0, y0, x1, y1, ROSSO.in(4), 1, &r);
    });
    for (const auto& l : te.ferrovie) {
        double corsa = 0;
        segue(l, [&](double x0, double y0, double x1, double y1) {
            linea_spessa(t, x0, y0, x1, y1, NERO.in(1), 1, &r);
            const double d = std::max(1e-6, std::hypot(x1 - x0, y1 - y0)), nx = -(y1 - y0) / d, ny = (x1 - x0) / d;
            for (double k = std::fmod(6 - std::fmod(corsa, 6), 6); k < d; k += 6) linea_spessa(t, x0 + (x1 - x0) * k / d - nx * 2, y0 + (y1 - y0) * k / d - ny * 2, x0 + (x1 - x0) * k / d + nx * 2, y0 + (y1 - y0) * k / d + ny * 2, NERO.in(1), 1, &r);
            corsa += d;
        });
    }
    // --- la linea: una riga per parte, coi denti verso il nemico
    const auto& n = te.fronte.n;
    double corsa = 0;
    for (std::size_t k = 0; k + 1 < n.size(); ++k) {
        const double largo = std::max(4.5, (n[k].largo + 90) / m);
        const double x0 = q.x(n[k].x), y0 = q.y(n[k].y), x1 = q.x(n[k + 1].x), y1 = q.y(n[k + 1].y), d = std::max(1e-6, std::hypot(x1 - x0, y1 - y0)), nx = (y1 - y0) / d, ny = -(x1 - x0) / d;   // sullo schermo la y è capovolta: a sinistra di chi va
        if (std::max(x0, x1) < r.x - 60 || std::min(x0, x1) > r.x + r.w + 60 || std::max(y0, y1) < r.y - 60 || std::min(y0, y1) > r.y + r.h + 60) continue;
        if (linea && !linea->ferma_a(n[k].s)) { corsa += d; continue; }      // qui si combatte altrove
        // il greto largo sposta la linea sulla riva
        const Teatro::Qui e = te.qui(n[k].x, n[k].y);
        const double w = e.largo > 60 && e.fiume < 0 ? std::max(4.5, (e.largo + 110) / m) : largo;
        for (int lato : {1, -1}) {
            const std::uint8_t c = lato > 0 ? CIELO.in(2) : ROSSO.in(3);
            linea_spessa(t, x0 + nx * w * lato, y0 + ny * w * lato, x1 + nx * w * lato, y1 + ny * w * lato, c, 2, &r);
            for (double a = std::fmod(9 - std::fmod(corsa, 9), 9); a < d; a += 9) {
                const double bx = x0 + (x1 - x0) * a / d + nx * w * lato, by = y0 + (y1 - y0) * a / d + ny * w * lato;
                linea_spessa(t, bx, by, bx - nx * 4 * lato, by - ny * 4 * lato, c, 1, &r);
            }
        }
        corsa += d;
    }
    // --- e dove si è mossa: la terra presa a tratteggio, e le due righe del giorno
    if (linea && linea->mossa()) {
        for (int y = r.y; y < r.y + r.h; ++y)
            for (int x = r.x + ((y * 3) % 7); x < r.x + r.w; x += 7) {
                const double X = q.cx + (x - r.x - r.w / 2.0) * m, Y = q.cy - (y - r.y - r.h / 2.0) * m, base = te.dal_fronte(X, Y);
                if (std::abs(base) < 70000 && (base > 0) != linea->nostra(X, Y)) t.pixel(x, y, base > 0 ? ROSSO.in(5) : CIELO.in(4));
            }
        const double mx = r.w * m / 2, my = r.h * m / 2;
        double passi = 0;
        for (const auto& [a, b] : linea->tracciato(q.cx - mx, q.cy - my, q.cx + mx, q.cy + my, std::max(5.0 * m, 160.0))) {
            const double x0 = q.x(a.x), y0 = q.y(a.y), x1 = q.x(b.x), y1 = q.y(b.y), d = std::hypot(x1 - x0, y1 - y0);
            if (d < 0.5) continue;
            const double nx = (y1 - y0) / d, ny = -(x1 - x0) / d;
            for (int lato : {1, -1}) {
                const std::uint8_t c = lato > 0 ? CIELO.in(2) : ROSSO.in(3);
                linea_spessa(t, x0 + nx * 2.5 * lato, y0 + ny * 2.5 * lato, x1 + nx * 2.5 * lato, y1 + ny * 2.5 * lato, c, 2, &r);
                if (std::fmod(passi, 9) < d) linea_spessa(t, x0 + nx * 3 * lato, y0 + ny * 3 * lato, x0 + nx * 7 * lato, y0 + ny * 7 * lato, c, 1, &r);
            }
            passi += d;
        }
    }
    // --- campi e nomi: chi arriva prima si prende il posto
    std::vector<Rettangolo> presi;
    auto libero = [&](Rettangolo a) {
        if (a.x < r.x + 3 || a.y < r.y + 3 || a.x + a.w > r.x + r.w - 3 || a.y + a.h > r.y + r.h - 3) return false;
        for (const auto& b : presi)
            if (a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h) return false;
        return true;
    };
    presi.push_back({r.x, r.y + r.h - 34, 150, 34});
    for (const auto& c : te.campi)
        if (q.dentro(q.x(c.x), q.y(c.y), 8)) {
            const int x = static_cast<int>(q.x(c.x)), y = static_cast<int>(q.y(c.y));
            if (linea && linea->nostra(c.x, c.y) != c.nostro) {           // un campo abbandonato: il cerchio vuoto, sbarrato
                for (int k = 0; k < 40; ++k) t.pixel(x + static_cast<int>(std::lround(4.5 * std::cos(k * PI / 20))), y + static_cast<int>(std::lround(4.5 * std::sin(k * PI / 20))), NERO.in(2));
                t.linea(x - 3, y + 3, x + 3, y - 3, NERO.in(2));
            } else coccarda(t, x, y, c.nostro, 5);
            presi.push_back({x - 7, y - 7, 15, 15});
        }
    auto nome = [&](const Carattere& c, double X, double Y, int via, const std::string& s_, std::uint8_t col, bool centro) {
        const int x = static_cast<int>(q.x(X)), y = static_cast<int>(q.y(Y)), w = c.misura(s_), h = c.altezza();
        const std::pair<int, int> posti[]{{via, -h / 2}, {-via - w, -h / 2}, {-w / 2, -via - h}, {-w / 2, via}, {via, via / 2}, {via, -via / 2 - h}};
        if (centro) {
            const Rettangolo a{x - w / 2, y - h / 2, w, h};
            if (libero(a)) scritta(t, c, a.x, a.y, s_, col, Allinea::sinistra, TELA.in(10)), presi.push_back({a.x - 2, a.y - 2, w + 4, h + 4});
            return;
        }
        for (const auto& [dx, dy] : posti) {
            const Rettangolo a{x + dx, y + dy, w, h};
            if (!libero(a)) continue;
            scritta(t, c, a.x, a.y, s_, col, Allinea::sinistra, TELA.in(10)), presi.push_back({a.x - 2, a.y - 2, w + 4, h + 4});
            return;
        }
    };
    for (const auto& a : te.acque) if (!a.lago) if (const V3 p = a.nome == "LAGUNA DI GRADO" ? te.da_geo(45.715, 13.29) : a.laguna ? te.da_geo(45.40, 12.23) : te.da_geo(45.43, 12.76); true) nome(a.nome == "LAGUNA DI GRADO" ? *ca.piccolo : *ca.grande, p.x, p.y, 0, a.nome, ACQUA.in(1), true);
    if (m < 90) for (const auto& a : te.acque) if (a.lago) nome(*ca.piccolo, (a.x0 + a.x1) / 2, (a.y0 + a.y1) / 2, 0, a.nome, ACQUA.in(1), true);
    if (m < 260)
        for (const auto& p : te.paesi)
            if (q.dentro(q.x(p.x), q.y(p.y))) {
                const int rr = static_cast<int>(p.raggio / m);
                if (rr < 3) {
                    const int x = static_cast<int>(q.x(p.x)), y = static_cast<int>(q.y(p.y));
                    for (int j = -2; j <= 2; ++j)
                        for (int i = -2; i <= 2; ++i)
                            if (i * i + j * j <= 5) t.pixel(x + i, y + j, i * i + j * j >= 4 ? NERO.in(1) : p.rovina ? TELA.in(11) : ROSSO.in(5));
                }
                if (m < 75 || p.raggio > (m > 130 ? 550 : 300)) nome(p.raggio > 900 ? *ca.medio : *ca.piccolo, p.x, p.y, std::max(5, rr + 3), p.raggio > 1100 ? maiuscolo(p.nome) : p.nome, NERO.in(1), false);
            }
    for (const auto& c : te.campi)
        if (m < 90) nome(*ca.piccolo, c.x, c.y, 9, c.nome, c.nostro ? CIELO.in(1) : ROSSO.in(2), false);
    for (const auto& c : te.cime) {
        const int x = static_cast<int>(q.x(c.x)), y = static_cast<int>(q.y(c.y));
        if (!q.dentro(x, y, 4)) continue;
        for (int j = 0; j < 4; ++j) t.linea_orizzontale(x - j, x + j, y - 2 + j, TERRA.in(1));
        nome(*ca.piccolo, c.x, c.y, 6, c.nome, TERRA.in(1), false);
    }
    for (const auto& b : te.boschi) {
        double X = 0, Y = 0;
        for (const auto& p : b.n) X += p.x, Y += p.y;
        nome(*ca.piccolo, X / static_cast<double>(b.n.size()), Y / static_cast<double>(b.n.size()), 0, b.nome, TERRA.in(2), true);
    }
    for (const auto& f : te.fiumi)
        if (f.n.front().largo > 9) {
            const auto& p = f.n[f.n.size() * 2 / 5];
            nome(*ca.piccolo, p.x, p.y, static_cast<int>(p.largo / m) + 7, f.nome, ACQUA.in(1), false);
        }
    // --- la scala
    const double km = m > 120 ? 20 : m > 45 ? 5 : 2;
    const int x0 = r.x + 12, yb = r.y + r.h - 13, lungo = static_cast<int>(km * 1000 / m);
    std::snprintf(s, sizeof s, "%.0f km   1:%.0f 000", km, std::round(m * 3780 / 5000) * 5);
    const int largo = std::max(lungo + 1, ca.piccolo->misura(s)) + 12;                 // sul suo cartiglio: sotto può passarci una città
    t.rettangolo_pieno(x0 - 6, yb - 15, largo, 24, TELA.in(10)), t.cornice(x0 - 6, yb - 15, largo, 24, TERRA.in(5));
    for (int k = 0; k < 4; ++k) t.rettangolo_pieno(x0 + lungo * k / 4, yb, lungo / 4 + 1, 4, k % 2 ? TELA.in(11) : NERO.in(1));
    t.cornice(x0, yb, lungo + 1, 4, NERO.in(1));
    scritta(t, *ca.piccolo, x0, yb - 11, s, NERO.in(1), Allinea::sinistra, TELA.in(10));
    (void)primi;
    t.imposta_ritaglio(prima);
}

}  // namespace kots
