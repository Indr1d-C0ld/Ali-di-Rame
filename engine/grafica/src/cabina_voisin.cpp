// Il posto di pilotaggio del Voisin. Le fotografie mostrano un seggiolino di vimini, fianchi di legno e pochissimi strumenti; le lampadine azzurre e la maniglia del silenziatore le racconta De Carlo [F].
// Dove stesse ogni cosa è una ricostruzione dichiarata [S]. Dossier 62.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 384;
double sotto_tavola(double d) { return 536 - 34 * liscio(236, 330, d) - 20 * std::sqrt(std::max(0.0, 1 - std::pow(d / 70, 2))); }
}  // namespace

void Cabina::dipingi_voisin() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 15;
    for (int y = static_cast<int>(cima_); y < 560; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double d = std::abs(x - CX), q = y - bordo(x) - rotolo, sotto = sotto_tavola(d), giu = sotto - y, lato = MEZZA - d;
            if (q < 0) continue;
            if (giu < 0) {
                if (giu > -16 && ret(x, y) > -giu / 16) metti(x, y, NERO.in(0));
                continue;
            }
            // una tavola di noce a olio, d'un pezzo: vene larghe, due nodi, l'orlo smussato
            double vena = y + 26 * trama(x * 0.006, y * 0.05, 1321, 3);
            for (const auto& [nx, ny] : {std::pair{-296.0, 440.0}, std::pair{338.0, 470.0}}) { const double e = std::hypot((x - CX - nx) / 2.4, y - ny); vena += 20 * std::exp(-e / 9.0); }
            double l = 0.40 + 0.11 * std::sin(vena * 0.52) * (0.45 + 0.55 * trama(x * 0.02, y * 0.05, 1322, 2)) + 0.13 * (trama(x * 0.05, y * 0.9, 1323, 2) - 0.5) - 0.24 * std::exp(-q / 9.0) - 0.08 * (y - 430) / 100.0;
            if (giu < 3) l += giu < 1.2 ? -0.14 : 0.20;
            if (lato < 5) l -= 0.18;
            metti(x, y, tono(LEGNO, std::clamp(l, 0.03, 0.94), x, y));
        }
    auto vite = [&](int x, int y) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, OCRA.in(j == 0 ? 1 : std::clamp(6 - (i + j) / 2, 0, OCRA.gradini - 1)));
    };
    for (int l : {-1, 1}) for (int d : {366, 214}) vite(CX + l * d, static_cast<int>(bordo(CX + l * static_cast<double>(d))) + 27);
    static Tela prova;
    auto targa = [&](const char* testo, int tx, int ty) {      // lamierino d'ottone, inciso
        const int w = targhetta_.misura(testo) + 12;
        for (int y = ty; y <= ty + 14; ++y)
            for (int x = tx - w / 2; x <= tx - w / 2 + w; ++x) {
                const int e = std::min({x - tx + w / 2, tx - w / 2 + w - x, y - ty, ty + 14 - y});
                metti(x, y, e == 0 ? OCRA.in(2) : tono(OCRA, 0.62 + 0.10 * (trama(x * 0.05, y * 0.6, 1324, 2) - 0.5) - 0.012 * (y - ty), x, y));
            }
        for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
        targhetta_.disegna(prova, 1, 1, testo, NERO.in(1));
        for (int j = 0; j < 14; ++j)
            for (int i = 0; i < w; ++i)
                if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(tx - w / 2 + 5 + i, ty + 2 + j, k);
    };
    targa("S.I.T.  TORINO", CX, 494);
    // la feritoia della maniglia: una piastra di ferro nera, col taglio per la leva
    for (int y = 428; y <= 500; ++y)
        for (int x = CX + 292; x <= CX + 320; ++x) {
            const int e = std::min({x - CX - 292, CX + 320 - x, y - 428, 500 - y});
            const bool taglio = std::abs(x - CX - 306) <= 3 && y > 436 && y < 492;
            metti(x, y, taglio ? NERO.in(0) : tono(NERO, 0.40 + (e == 0 ? 0.22 : 0.0) + 0.12 * (trama(x * 0.3, y * 0.3, 1325, 2) - 0.5), x, y));
        }
}

void Cabina::quadro_voisin(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = OCRA.in(8)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const BENZ[]{"0", "", "75", "", "150"};
    static const char* const GIRI6[]{"4", "6", "8", "10", "12", "14", "16"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", nullptr};
    static const char* const OLIO[]{"0", "1", "2", "3"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    const int nsb = static_cast<int>(v.serbatoi.size());
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0;
    Q(1, CX - 104, 456, 42, {true, -130, 130, 6, 2, GIRI6, "GIRI", OCRA}, (giri - 400) / 1200, scossa);
    Q(2, CX + 104, 456, 42, {false, 0, -360, 5, 10, QUOTA, nullptr, OCRA, true}, std::clamp(v.pos.z / 5000, 0.0, 0.995));
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = CX - 330.0 + dx, cy = 452.0 + dy;      // l'orologio a sinistra, in alto [F, foto]
        Q(3, CX - 330, 452, 25, {true, 0, 360, 4, 3, ORE, nullptr, OCRA}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 19, cy - std::cos(g) * 19, 0.8, 0.5, BIANCO.in(7));
    }
    Q(6, CX - 192, 462, 25, {false, -130, 130, 4, 5, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(CX - 192, 492, "ACQUA");
    Q(5, CX - 256, 466, 19, {false, -120, 120, 3, 2, OLIO, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(CX - 256, 490, "OLIO");
    Q(0, CX + 192, 462, 25, {false, -120, 120, 4, 2, BENZ, nullptr, OCRA}, livello, 0.012), targhetta(CX + 192, 492, "BENZINA");
    if (v.scheda().bombe.quante > 0) targhetta(CX, 474, "BOMBE"), levette(f, v, CX + 0.0 + dx, 462.0 + dy, 11);
    for (int l : {-1, 0, 1}) {      // le tre lampadine azzurre: la calotta d'ottone e il vetro sotto
        const double x = CX + 104.0 * l + dx, y = (l ? 404.0 : 426.0) + dy;
        f.push_back({x - 5, y, 3.6, x + 5, y, 3.6, 5, OCRA, 0, 0.8}), f.push_back({x - 2.5, y + 5, 3.2, x + 2.5, y + 5, 3.2, 4, CIELO, 0.05 * luce, 0.9});
    }
    {   // la chiavetta dei due serbatoi
        const int rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
        const double x = CX + 254.0 + dx, y = 468.0 + dy, g = !v.comandi.benzina ? PI : rub == 0 ? -0.9 : 0.9;
        targhetta(CX + 238, 446, "NAV"), targhetta(CX + 272, 446, "ALA");
        f.push_back({x, y, 8, x, y, 8, 0, OCRA, 0, 0.7}), f.push_back({x, y, 3.4, x + 17 * std::sin(g), y - 17 * std::cos(g), 2.5, 7, OCRA, 0.06, 0.8});
    }
    {   // la maniglia: in alto lo scarico è libero, in basso passa dal silenziatore
        const double x = CX + 306.0 + dx, y = (v.silenziato ? 484.0 : 444.0) + dy;
        targhetta(CX + 340, 442, "LIBERO"), targhetta(CX + 340, 482, "SILENZ.");
        f.push_back({x, 464.0 + dy, 2.6, x, y, 2.8, 5, METALLO, 0, 0.6}), f.push_back({x - 9, y, 4.6, x + 9, y, 4.6, 10, ROSSO, 0.02, 0.6});
    }
}

}  // namespace kots
