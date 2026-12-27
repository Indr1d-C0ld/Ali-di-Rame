#include "tavolo.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

#include "grafica/rumore.hpp"

namespace kots {

using namespace rampa;

std::uint8_t tono(Rampa r, double l, int x, int y) { return r.in(static_cast<int>(std::floor(l * r.gradini + (retino(x, y) - 0.5) * 0.95))); }

Tavolozza colori_di(const Meteo& m) { return Tavolozza::col_tempo(m.nubi, m.pioggia, m.t0, m.umido, m.sole.z, m.neve, m.spenta(), m.buio(), m.lunare()); }
void ombra(Tela& t, Rettangolo r, int dx, int dy) {
    for (int y = r.y + dy; y < r.y + r.h + dy; ++y)
        for (int x = r.x + dx; x < r.x + r.w + dx; ++x) {
            if (x < 0 || y < 0 || x >= t.larghezza() || y >= t.altezza() || (x < r.x + r.w && y < r.y + r.h && x >= r.x && y >= r.y)) continue;
            const int o = std::min({x - r.x - dx, r.x + r.w + dx - 1 - x, y - r.y - dy, r.y + r.h + dy - 1 - y});
            if (retino(x, y) < 0.35 + 0.16 * o) t.pixel(x, y, NERO.in(0));
        }
}

void foglio_bianco(Tela& t, Rettangolo r, double l0, std::uint32_t seme) {
    ombra(t, r, 4, 4);
    for (int y = r.y; y < r.y + r.h; ++y)
        for (int x = r.x; x < r.x + r.w; ++x) {
            const int o = std::min({x - r.x, y - r.y, r.x + r.w - 1 - x, r.y + r.h - 1 - y});
            t.pixel(x, y, tono(TELA, l0 + 0.10 * (trama(x / 70.0 + seme, y / 70.0, seme) - 0.5) + 0.04 * (trama(x / 2.0, y / 5.0, seme + 1) - 0.5) - (o == 0 ? 0.18 : o < 3 ? 0.04 : 0.0), x, y));
        }
}

void legno(Tela& t) {
    for (int y = 0; y < ALTEZZA_TELA; ++y) {
        const int asse = y / 68;
        for (int x = 0; x < LARGHEZZA_TELA; ++x) {
            const double vena = trama(x / 210.0 + 7 * asse, y / 9.0 + asse, 430, 4), pori = trama(x / 24.0, y / 1.6, 431), l = 0.30 + 0.34 * (vena - 0.5) + 0.12 * (pori - 0.5) - (y % 68 == 0 ? 0.20 : y % 68 == 1 ? -0.05 : 0.0);
            const double lume = 0.14 * (1 - std::hypot((x - 420.0) / 620, (y - 210.0) / 420));   // la lampada sopra la carta
            t.pixel(x, y, tono(LEGNO, l + lume, x, y));
        }
    }
}

std::string taglia(const Carattere& c, std::string s, int largo) {
    if (c.misura(s) <= largo) return s;
    const std::string punti = c.ha(U'…') ? "…" : "...";
    while (!s.empty() && (s.back() == ' ' || c.misura(s + punti) > largo)) {
        while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back();
        if (!s.empty()) s.pop_back();
    }
    return s + punti;
}

std::vector<std::string> a_capo(const Carattere& c, const std::string& s, int largo) {
    std::vector<std::string> r;
    std::string riga;
    for (std::size_t i = 0; i < s.size();) {
        std::size_t j = s.find(' ', i);
        if (j == std::string::npos) j = s.size();
        const std::string parola = s.substr(i, j - i), con = riga.empty() ? parola : riga + " " + parola;
        if (!riga.empty() && c.misura(con) > largo) r.push_back(riga), riga = parola;
        else riga = con;
        i = j + 1;
    }
    if (!riga.empty()) r.push_back(riga);
    return r;
}

void timbro(Tela& t, const Carattere& c, int x_destra, int y, const std::string& s, std::uint8_t col, std::uint32_t seme) {
    const int w = c.misura(s) + 16, x = x_destra - w;
    Tela st(w, 26);
    st.riempi(0), st.cornice(0, 0, w, 26, 1), st.cornice(1, 1, w - 2, 24, 1), c.disegna(st, 8, 6, s, 1);
    for (int j = 0; j < 26; ++j)
        for (int i = 0; i < w; ++i)
            if (st.at(i, j) && trama(i / 5.0, j / 5.0, seme) > 0.27) t.pixel(x + i, y + j, col);
}

Viraggio::Viraggio(const Tavolozza& pal) {
    for (int i = 0; i < 256; ++i) {
        const auto c = pal.rgb(i);
        luce[static_cast<std::size_t>(i)] = (0.22 * c[0] + 0.55 * c[1] + 0.23 * c[2]) / 255;   // lastre ortocromatiche: il rosso è quasi nero
    }
    // la rampa della stampa: dal bruno del viraggio alla gelatina
    const std::array<std::uint8_t, 13> stampa{NERO.in(0), NERO.in(1), CUOIO.in(0), CUOIO.in(1), CUOIO.in(2), TERRA.in(4), TERRA.in(5), TERRA.in(6), TERRA.in(7), TELA.in(5), TELA.in(7), TELA.in(9), TELA.in(10)};
    for (std::size_t i = 0; i < 13; ++i) scala[i] = {luce[stampa[i]], stampa[i]};
    std::sort(scala.begin(), scala.end());
}
std::uint8_t Viraggio::tono(double l, int x, int y) const {
    return scala[static_cast<std::size_t>(std::clamp(std::lround(std::clamp(l, 0.0, 1.0) * 12 + (retino(x, y) - 0.5) * 0.9), 0L, 12L))].second;
}

void in_seppia(Tela& q, const Tavolozza& pal, std::uint32_t seme) {
    const Viraggio v(pal);
    const int w = q.larghezza(), h = q.altezza();
    // il contrasto si tira su quello che c'è, come in camera oscura
    std::array<int, 64> conta{};
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) ++conta[static_cast<std::size_t>(std::min(63.0, v.luce[q.at(x, y)] * 64))];
    double basso = 0, alto = 1;
    for (int k = 0, n = 0; k < 64; ++k) if ((n += conta[static_cast<std::size_t>(k)]) > w * h * 0.02) { basso = k / 64.0; break; }
    for (int k = 63, n = 0; k >= 0; --k) if ((n += conta[static_cast<std::size_t>(k)]) > w * h * 0.02) { alto = (k + 1) / 64.0; break; }
    alto = std::max(alto, basso + 0.18);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const int o = std::min({x, y, w - 1 - x, h - 1 - y});
            const double l = std::clamp((v.luce[q.at(x, y)] - basso) / (alto - basso), 0.0, 1.0);
            q.pixel(x, y, v.tono(0.07 + 0.84 * std::pow(l, 0.92) + 0.05 * (trama(x / 1.3, y / 1.3, seme) - 0.5) + 0.05 * (trama(x / 40.0, y / 40.0, seme + 1) - 0.5) + (o < 5 ? 0.02 * (5 - o) : 0.0), x, y));
        }
}

void disegna_tappe(Tela& t, const Inquadratura& v, const std::vector<Missione::Punto>& tappe, V3 casa, const Carattere& c, int fatte) {
    if (tappe.empty()) return;
    const std::uint8_t blu = CIELO.in(1), rosso = ROSSO.in(3), alone = TELA.in(11);
    auto tratto = [&](V3 a, V3 b, std::uint8_t col, bool rado) {
        const double x0 = v.x(a.x), y0 = v.y(a.y), x1 = v.x(b.x), y1 = v.y(b.y), L = std::hypot(x1 - x0, y1 - y0);
        for (double s = 0; s < L; s += 9) {
            const double u = s / L, w = std::min(1.0, (s + (rado ? 4 : 6)) / L);
            linea_spessa(t, x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, x0 + (x1 - x0) * w, y0 + (y1 - y0) * w, col, 1, &v.r);
        }
    };
    V3 p = casa;
    for (const auto& q : tappe) tratto(p, q.p, blu, false), p = q.p;
    tratto(p + V3{v.mpp * 3, 0, 0}, casa + V3{v.mpp * 3, 0, 0}, blu, true);
    // chi scrive a matita cerca il bianco: fra otto posti attorno al segno, quello che copre meno inchiostro
    auto scritta = [&](double cx, double cy, double r, const std::string& s, std::uint8_t col) {
        const int w = c.misura(s), h = c.altezza();
        int x = -1, y = 0;
        double meno = 1e9;
        for (int k = 0; k < 8; ++k) {
            static constexpr double DX[]{1, 1, 0, 0, -1, -1, 1, -1}, DY[]{-0.7, 0.7, -1, 1, -0.7, 0.7, 0, 0};
            const int px = static_cast<int>(cx + (DX[k] > 0 ? r + 5 : DX[k] < 0 ? -r - 5 - w : -w / 2.0)), py = static_cast<int>(cy - h / 2.0 + DY[k] * (DX[k] == 0 ? r + 3 + h / 2.0 : 8));
            if (px < v.r.x + 3 || px + w > v.r.x + v.r.w - 4 || py < v.r.y + 3 || py + h > v.r.y + v.r.h - 3) continue;
            double costo = k * 1.5;
            for (int j = py - 1; j <= py + h; ++j)
                for (int i = px - 2; i <= px + w + 1; ++i) {
                    const std::uint8_t q = t.at(i, j);
                    bool segno = q == 0;     // nero, blu e rosso sono inchiostro; il resto è carta, acqua, bosco
                    for (int m = 0; m < 5; ++m) segno |= q == CIELO.in(m) || q == ROSSO.in(m) || q == TELA.in(m);
                    costo += segno ? 1 : 0;
                }
            if (costo < meno) meno = costo, x = px, y = py;
        }
        if (x < 0) return;
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) c.disegna(t, x + dx, y + dy, s, alone);
        c.disegna(t, x, y, s, col);
    };
    for (std::size_t i = 0; i < tappe.size(); ++i) {
        const bool ultima = i + 1 == tappe.size();
        const double x = v.x(tappe[i].p.x), y = v.y(tappe[i].p.y);
        const double r = ultima ? 10 : 5;
        for (int k = 0; k < 40; ++k) {       // un cerchio a mano: non chiude mai proprio bene
            const double a = k * 2 * PI / 38 + 0.6, b = (k + 1) * 2 * PI / 38 + 0.6, ra = r + 0.05 * k, rb = r + 0.05 * (k + 1);
            linea_spessa(t, x + ra * std::cos(a), y + ra * std::sin(a), x + rb * std::cos(b), y + rb * std::sin(b), ultima ? rosso : blu, ultima ? 2 : 1, &v.r);
        }
        if (static_cast<int>(i) < fatte) linea_spessa(t, x - 3, y, x, y + 3, blu, 1, &v.r), linea_spessa(t, x, y + 3, x + 5, y - 5, blu, 1, &v.r);
        if (ultima || tappe[i].nome != tappe[i + 1].nome) scritta(x, y, r, tappe[i].nome, ultima ? rosso : blu);       // due volte lo stesso posto si scrive una volta
    }
}

Occhio dall_alto(V3 p, double prua, int w, int h, double metri) {
    Occhio o;
    o.pos = p, o.q = Quat::asse({0, 0, 1}, prua) * Quat::asse({0, 1, 0}, PI / 2);
    o.f = w * std::max(20.0, p.z) / metri, o.cx = w / 2.0, o.cy = h / 2.0;
    return o;
}

std::string maiuscole(const std::string& s) {
    std::string r;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c == 0xC3 && i + 1 < s.size()) { const auto d = static_cast<unsigned char>(s[++i]); r += s[i - 1], r += static_cast<char>(d >= 0xA0 && d != 0xB7 ? d - 0x20 : d); }   // le accentate latine
        else r += static_cast<char>(c < 128 ? std::toupper(c) : c);
    }
    return r;
}

}  // namespace kots
