// I posti dei due idrovolanti austro-ungarici. Il W.18: soli davanti alle ali, un parabrezza lungo e le due Schwarzlose fuori, a portata di mano [F]. Il Lohner: due uomini affiancati, il pilota a sinistra col volante,
// l'osservatore a destra con la sua arma [F]. Dei cruscotti le fonti danno l'elenco degli strumenti del Lohner (altimetro, bussola, orologio, contagiri, flussometro, traguardo per le bombe) e nessuna fotografia:
// forme e posti sono una ricostruzione dichiarata [S], coi quadranti tedeschi e austriaci di quegli anni. Dossier 64 e 65.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr double FONDO_M = 0.76, AVANTI = 0.98;      // gli stessi numeri di dipingi_fondo
constexpr int MEZZA_W = 330, SIN_L = 236, DES_L = 640;
double sotto_w18(double d) { return 540 - 34 * liscio(210, 330, d) - 26 * std::sqrt(std::max(0.0, 1 - std::pow(d / 60, 2))); }
double sotto_lohner(double u) { return 546 - 24 * liscio(150, 236, -u) - 30 * liscio(520, 640, u); }
}  // namespace

void Cabina::acqua_a_bordo(Pittore& p, const Velivolo& v, double luce, int dx, int dy, double sinistra, double destra) const {
    if (v.mare.dentro <= 4) return;
    Tela& t = p.tela();
    const double alta = FONDO_M - 0.02 - std::min(0.34, v.mare.dentro / 2600);
    for (int y = std::max(0, static_cast<int>(208 + 520 * alta / AVANTI) + dy); y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const double vz = (y - dy - 208) / 520.0, s = alta / vz, X = s * (x - dx - CX) / 520.0;
            if (X < -sinistra || X > destra) continue;
            const double increspa = std::sin(38 * s + 3.1 * v.tempo) * std::sin(31 * X - 2.3 * v.tempo);
            t.pixel(x, y, p.scuro(tono(ACQUA, std::clamp(0.22 + 0.10 * increspa + (increspa > 0.86 ? 0.30 : 0.0) + 0.10 * (s - 0.4), 0.02, 0.9), x, y), luce < 0.85 ? 1 : 0));
        }
}

void Cabina::dipingi_w18() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 21;
    for (int y = static_cast<int>(cima_); y < 566; ++y)
        for (int x = CX - MEZZA_W; x <= CX + MEZZA_W; ++x) {
            const double d = std::abs(x - CX), q = y - bordo(x) - rotolo, sotto = sotto_w18(d), giu = sotto - y, lato = MEZZA_W - d;
            if (q < 0) continue;
            if (giu < 0) {
                if (giu > -16 && ret(x, y) > -giu / 16) metti(x, y, NERO.in(0));
                continue;
            }
            // frassino mordenzato come lo scafo: poro lungo e dritto, scuro, con l'orlo battuto da una lista d'ottone
            const double vena = y + 14 * trama(x * 0.004, y * 0.06, 1731, 3);
            double l = 0.27 + 0.07 * std::sin(vena * 0.95) * (0.4 + 0.6 * trama(x * 0.015, y * 0.06, 1732, 2)) + 0.13 * (trama(x * 0.045, y * 1.0, 1733, 2) - 0.5) - 0.17 * std::exp(-q / 9.0) - 0.06 * (y - 430) / 100.0;
            l += 0.10 * std::exp(-std::pow((y - 408 - 0.04 * d) / 8.0, 2));
            Rampa r = CUOIO;
            if (giu < 4) r = OCRA, l = giu < 1.2 ? 0.30 : 0.62 - 0.06 * giu;
            if (lato < 4) l -= 0.12;
            metti(x, y, tono(r, std::clamp(l, 0.03, 0.94), x, y));
        }
    auto vite = [&](int x, int y) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, OCRA.in(i == -j ? 1 : std::clamp(6 - (i + j) / 2, 0, OCRA.gradini - 1)));
    };
    for (int l : {-1, 1}) for (int d : {312, 170, 40}) vite(CX + l * d, static_cast<int>(bordo(CX + l * static_cast<double>(d))) + 31);
    static Tela prova;
    auto targa = [&](const char* testo, int tx, int ty) {
        const int w = targhetta_.misura(testo) + 12;
        for (int y = ty; y <= ty + 14; ++y)
            for (int x = tx - w / 2; x <= tx - w / 2 + w; ++x) {
                const int e = std::min({x - tx + w / 2, tx - w / 2 + w - x, y - ty, ty + 14 - y});
                metti(x, y, e == 0 ? NERO.in(1) : tono(METALLO, 0.58 + 0.10 * (trama(x * 0.05, y * 0.6, 1734, 2) - 0.5) - 0.012 * (y - ty), x, y));
            }
        for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
        targhetta_.disegna(prova, 1, 1, testo, NERO.in(1));
        for (int j = 0; j < 14; ++j)
            for (int i = 0; i < w; ++i)
                if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(tx - w / 2 + 5 + i, ty + 2 + j, k);
    };
    targa("HANSA-BRANDENBURG  A.78", CX, 397);
}

void Cabina::quadro_w18(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = OCRA.in(8)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const BENZ[]{"0", "", "75", "", "150"};
    static const char* const GIRI6[]{"4", "6", "8", "10", "12", "14", "16"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", nullptr};
    static const char* const OLIO[]{"0", "1", "2", "3"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    acqua_a_bordo(p, v, luce, dx, dy, 0.37, 0.37);
    const int nsb = static_cast<int>(v.serbatoi.size());
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0;
    Q(1, CX - 104, 448, 43, {true, -130, 130, 6, 2, GIRI6, "TOUREN", METALLO}, (giri - 400) / 1200, scossa);
    Q(2, CX + 104, 448, 43, {false, 0, -360, 6, 10, QUOTA, "KM", METALLO}, std::clamp(v.pos.z / 6000, 0.0, 0.995));
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = CX + dx, cy = 440.0 + dy;
        Q(3, CX, 440, 24, {false, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 18, cy - std::cos(g) * 18, 0.8, 0.5, NERO.in(0));
    }
    Q(6, CX - 196, 452, 26, {false, -130, 130, 4, 5, GRADI_, nullptr, METALLO}, m.acqua_t / 100, 0.004), targhetta(CX - 196, 483, "WASSER");
    Q(5, CX - 260, 458, 20, {false, -120, 120, 3, 2, OLIO, nullptr, METALLO}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(CX - 260, 483, "OEL");
    Q(0, CX + 196, 452, 26, {false, -120, 120, 4, 2, BENZ, nullptr, METALLO}, livello, 0.012), targhetta(CX + 196, 483, "BENZIN");
    {   // la chiavetta: serbatoio nello scafo, o quello a caduta nell'ala
        const int rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
        const double x = CX + 262.0 + dx, y = 460.0 + dy, g = !v.comandi.benzina ? PI : rub == 0 ? -0.9 : 0.9;
        targhetta(CX + 246, 438, "BOOT"), targhetta(CX + 280, 438, "FALL"), targhetta(CX + 262, 486, "ZU");
        f.push_back({x, y, 8, x, y, 8, 0, METALLO, 0, 0.7}), f.push_back({x, y, 3.4, x + 17 * std::sin(g), y - 17 * std::cos(g), 2.5, 7, OCRA, 0.06, 0.8});
    }
}

void Cabina::dipingi_lohner() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 19;
    for (int y = static_cast<int>(cima_); y < 570; ++y)
        for (int x = CX - SIN_L; x <= CX + DES_L; ++x) {
            const double u = x - CX, q = y - bordo(x) - rotolo, sotto = sotto_lohner(u), giu = sotto - y, lato = std::min(u + SIN_L, DES_L - u);
            if (q < 0) continue;
            if (giu < 0) {
                if (giu > -16 && ret(x, y) > -giu / 16) metti(x, y, NERO.in(0));
                continue;
            }
            // mogano di barca, a due tavole con la giunta in mezzo fra i due uomini
            const double onda_ = 34 * trama(x * 0.006, y * 0.03, 1741, 3), fiamma = std::sin((y + onda_) * 0.36 + 2.4 * trama(x * 0.015, y * 0.02, 1742, 2));
            double l = 0.42 + 0.11 * fiamma * (0.35 + 0.65 * trama(x * 0.02, y * 0.04, 1743, 2)) + 0.12 * (trama(x * 0.08, y * 0.9, 1744, 2) - 0.5) - 0.24 * std::exp(-q / 9.0) - 0.08 * (y - 430) / 100.0;
            l += 0.14 * std::exp(-std::pow((y - 398 - 0.02 * std::abs(u - 200)) / 7.0, 2));
            if (std::abs(u - 232) < 1.2) l -= 0.24;
            else if (std::abs(u - 234.4) < 1.2) l += 0.10;
            Rampa r = CUOIO;
            if (giu < 2.5) l += giu < 1.1 ? -0.14 : 0.18;
            if (lato < 4) l -= 0.16;
            metti(x, y, tono(r, std::clamp(l, 0.03, 0.94), x, y));
        }
    auto vite = [&](int x, int y) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, OCRA.in(i == j ? 1 : std::clamp(6 - (i + j) / 2, 0, OCRA.gradini - 1)));
    };
    for (int u : {-220, -60, 100, 218, 248, 430, 620}) vite(CX + u, static_cast<int>(bordo(CX + u)) + 31);
    static Tela prova;
    auto targa = [&](const char* testo, int tx, int ty) {
        const int w = targhetta_.misura(testo) + 12;
        for (int y = ty; y <= ty + 14; ++y)
            for (int x = tx - w / 2; x <= tx - w / 2 + w; ++x) {
                const int e = std::min({x - tx + w / 2, tx - w / 2 + w - x, y - ty, ty + 14 - y});
                metti(x, y, e == 0 ? OCRA.in(2) : tono(OCRA, 0.62 + 0.10 * (trama(x * 0.05, y * 0.6, 1745, 2) - 0.5) - 0.012 * (y - ty), x, y));
            }
        for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
        targhetta_.disegna(prova, 1, 1, testo, NERO.in(1));
        for (int j = 0; j < 14; ++j)
            for (int i = 0; i < w; ++i)
                if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(tx - w / 2 + 5 + i, ty + 2 + j, k);
    };
    targa("LOHNER  WIEN  L 127", CX + 330, 406);
    // davanti all'osservatore: la carta dell'Alto Adriatico sotto celluloide, col filo della rotta
    for (int y = 430; y <= 520; ++y)
        for (int x = CX + 268; x <= CX + 440; ++x) {
            const int e = std::min({x - CX - 268, CX + 440 - x, y - 430, 520 - y});
            if (e < 3) { metti(x, y, tono(METALLO, 0.55 + (e == 0 ? 0.16 : -0.06), x, y)); continue; }
            const double a = x - CX - 268, b = y - 430, riva = 40 + 16 * std::sin(b * 0.09) + 9 * std::sin(b * 0.23 + 1), istria = 118 + 0.35 * std::abs(b - 34) + 5 * std::sin(b * 0.31);
            const bool terra = a < riva || (a > istria && b > 18) || b < 10 + 5 * std::sin(a * 0.07);
            double l = (terra ? 0.74 : 0.66) + 0.08 * (trama(x * 0.08, y * 0.08, 1746, 3) - 0.5);
            Rampa r = terra ? TELA : ACQUA;
            if (std::abs(a - riva) < 1.1 || (b > 18 && std::abs(a - istria) < 1.1)) r = NERO, l = 0.20;
            if ((static_cast<int>(a) % 28 == 0 || static_cast<int>(b) % 28 == 0) && ret(x, y) > 0.4) l -= 0.14;
            const double k = (a - 128) / (44 - 128);
            if (k > 0 && k < 1 && std::abs(b - misto(56, 40, k)) < 0.9) r = ROSSO, l = 0.55;                    // Parenzo-Venezia: 54 miglia [F]
            if (std::abs((a + b) - 150) < 5 && !terra) l += 0.12;
            metti(x, y, tono(r, std::clamp(l, 0.05, 0.95), x, y));
        }
}

void Cabina::quadro_lohner(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = OCRA.in(8)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const BENZ[]{"0", "", "120", "", "240"};
    static const char* const GIRI6[]{"4", "6", "8", "10", "12", "14", "16"};
    static const char* const QUOTA[]{"0", "1", "2", nullptr};
    static const char* const OLIO[]{"0", "1", "2", "3"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    acqua_a_bordo(p, v, luce, dx, dy, 0.24, 0.74);
    const int nsb = static_cast<int>(v.serbatoi.size());
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0;
    Q(1, CX - 96, 446, 42, {true, -130, 130, 6, 2, GIRI6, "TOUREN", OCRA}, (giri - 400) / 1200, scossa);
    Q(2, CX + 96, 446, 42, {false, 0, -360, 3, 10, QUOTA, "KM", OCRA}, std::clamp(v.pos.z / 3000, 0.0, 0.995));
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = CX + dx, cy = 430.0 + dy;
        Q(3, CX, 430, 22, {false, 0, 360, 4, 3, ORE, nullptr, OCRA}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 16, cy - std::cos(g) * 16, 0.8, 0.5, NERO.in(0));
    }
    Q(6, CX - 182, 452, 24, {false, -130, 130, 4, 5, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(CX - 182, 481, "WASSER");
    Q(5, CX + 172, 422, 19, {false, -120, 120, 3, 2, OLIO, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(CX + 172, 446, "OEL");
    Q(0, CX + 172, 480, 24, {false, -120, 120, 4, 2, BENZ, nullptr, OCRA}, livello, 0.012), targhetta(CX + 172, 509, "BENZIN");
    {   // fra i due uomini: la chiavetta della benzina
        const int rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
        const double x = CX - 182.0 + dx, y = 506.0 + dy, g = !v.comandi.benzina ? PI : rub == 0 ? -0.9 : 0.9;
        targhetta(CX - 204, 497, "BOOT"), targhetta(CX - 158, 497, "FALL");
        f.push_back({x, y, 7, x, y, 7, 0, METALLO, 0, 0.7}), f.push_back({x, y, 3.0, x + 14 * std::sin(g), y - 14 * std::cos(g), 2.3, 6, OCRA, 0.06, 0.8});
    }
    if (!v.scheda().carichi.empty()) targhetta(CX + 520, 530, "BOMBEN"), levette(f, v, CX + 520.0 + dx, 512.0 + dy, 16);      // lo sgancio tocca all'osservatore
}

}  // namespace kots
