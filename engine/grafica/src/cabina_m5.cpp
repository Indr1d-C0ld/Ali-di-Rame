// Il posto del Macchi M.5: seduti in uno scafo di legno, davanti alle ali, col motore alle spalle e niente davanti al naso. Le fotografie mostrano l'apertura imbottita, un parabrezza basso e le bocche delle armi
// ai lati della prua [F]; del cruscotto non ho trovato né fotografie né disegni: strumenti di fabbrica italiana di quegli anni, e il loro posto è una ricostruzione dichiarata [S]. Dossier 63.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 344;
constexpr double FONDO_M = 0.78, AVANTI = 0.86, LARGO = 0.36;      // gli stessi numeri di dipingi_fondo
double sotto_tavola(double d) { return 538 - 30 * liscio(230, 344, d) - 22 * std::sqrt(std::max(0.0, 1 - std::pow(d / 64, 2))); }
}  // namespace

void Cabina::dipingi_m5() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 17;
    for (int y = static_cast<int>(cima_); y < 560; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double d = std::abs(x - CX), q = y - bordo(x) - rotolo, sotto = sotto_tavola(d), giu = sotto - y, lato = MEZZA - d;
            if (q < 0) continue;
            if (giu < 0) {
                if (giu > -16 && ret(x, y) > -giu / 16) metti(x, y, NERO.in(0));
                continue;
            }
            // mogano verniciato da barca: fiamma stretta e rossa, coperchi lucidi, un filetto chiaro intarsiato lungo l'orlo
            const double onda_ = 30 * trama(x * 0.008, y * 0.03, 1621, 3), fiamma = std::sin((y + onda_) * 0.42 + 2.0 * trama(x * 0.02, y * 0.02, 1622, 2));
            double l = 0.44 + 0.10 * fiamma * (0.4 + 0.6 * trama(x * 0.03, y * 0.04, 1623, 2)) + 0.12 * (trama(x * 0.09, y * 0.9, 1624, 2) - 0.5) - 0.26 * std::exp(-q / 9.0) - 0.08 * (y - 430) / 100.0;
            l += 0.16 * std::exp(-std::pow((y - 416 - 0.05 * d) / 7.0, 2));      // il lustro della vernice
            Rampa r = CUOIO;
            if (const double f = std::min({giu, lato, q + 4}); f > 6 && f < 8.2) r = LEGNO, l = 0.78;
            if (giu < 2.5) l += giu < 1.1 ? -0.14 : 0.20;
            if (lato < 4) l -= 0.18;
            metti(x, y, tono(r, std::clamp(l, 0.03, 0.94), x, y));
        }
    auto vite = [&](int x, int y) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, OCRA.in(i == j ? 1 : std::clamp(6 - (i + j) / 2, 0, OCRA.gradini - 1)));
    };
    for (int l : {-1, 1}) for (int d : {326, 164}) vite(CX + l * d, static_cast<int>(bordo(CX + l * static_cast<double>(d))) + 33);
    static Tela prova;
    const char* const testo = "NIEUPORT-MACCHI  VARESE";
    const int w = targhetta_.misura(testo) + 12, tx = CX, ty = 494;
    for (int y = ty; y <= ty + 14; ++y)
        for (int x = tx - w / 2; x <= tx - w / 2 + w; ++x) {
            const int e = std::min({x - tx + w / 2, tx - w / 2 + w - x, y - ty, ty + 14 - y});
            metti(x, y, e == 0 ? OCRA.in(2) : tono(OCRA, 0.62 + 0.10 * (trama(x * 0.05, y * 0.6, 1625, 2) - 0.5) - 0.012 * (y - ty), x, y));
        }
    for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
    targhetta_.disegna(prova, 1, 1, testo, NERO.in(1));
    for (int j = 0; j < 14; ++j)
        for (int i = 0; i < w; ++i)
            if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(tx - w / 2 + 5 + i, ty + 2 + j, k);
}

void Cabina::quadro_m5(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = OCRA.in(8)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const BENZ[]{"0", "", "80", "", "160"};
    static const char* const GIRI6[]{"4", "6", "8", "10", "12", "14", "16"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", nullptr};
    static const char* const OLIO[]{"0", "1", "2", "3"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    // l'acqua che è entrata sta sul fondo, e si vede: prima quella, il resto le va sopra
    if (v.mare.dentro > 4) {
        const double alta = FONDO_M - 0.02 - std::min(0.34, v.mare.dentro / 2600);
        for (int y = std::max(0, static_cast<int>(208 + 520 * alta / AVANTI) + dy); y < H; ++y)
            for (int x = 0; x < W; ++x) {
                const double vz = (y - dy - 208) / 520.0, s = alta / vz, X = s * (x - dx - CX) / 520.0;
                if (std::abs(X) > LARGO) continue;
                const double increspa = std::sin(38 * s + 3.1 * v.tempo) * std::sin(31 * X - 2.3 * v.tempo);
                t.pixel(x, y, p.scuro(tono(ACQUA, std::clamp(0.22 + 0.10 * increspa + (increspa > 0.86 ? 0.30 : 0.0) + 0.10 * (s - 0.4), 0.02, 0.9), x, y), luce < 0.85 ? 1 : 0));
            }
    }
    const int nsb = static_cast<int>(v.serbatoi.size());
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0;
    Q(1, CX - 100, 458, 42, {true, -130, 130, 6, 2, GIRI6, "GIRI", OCRA}, (giri - 400) / 1200, scossa);
    Q(2, CX + 100, 458, 42, {false, 0, -360, 6, 10, QUOTA, nullptr, METALLO, true}, std::clamp(v.pos.z / 6000, 0.0, 0.995));
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = CX + dx, cy = 438.0 + dy;
        Q(3, CX, 438, 22, {true, 0, 360, 4, 3, ORE, nullptr, OCRA}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 17, cy - std::cos(g) * 17, 0.8, 0.5, BIANCO.in(7));
    }
    Q(6, CX - 190, 464, 25, {false, -130, 130, 4, 5, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(CX - 190, 494, "ACQUA");
    Q(5, CX - 252, 468, 19, {false, -120, 120, 3, 2, OLIO, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(CX - 252, 492, "OLIO");
    Q(0, CX + 190, 464, 25, {false, -120, 120, 4, 2, BENZ, nullptr, OCRA}, livello, 0.012), targhetta(CX + 190, 494, "BENZINA");
    {   // la chiavetta dei due serbatoi
        const int rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
        const double x = CX + 256.0 + dx, y = 472.0 + dy, g = !v.comandi.benzina ? PI : rub == 0 ? -0.9 : 0.9;
        targhetta(CX + 240, 450, "SCAFO"), targhetta(CX + 274, 450, "ALA");
        f.push_back({x, y, 8, x, y, 8, 0, OCRA, 0, 0.7}), f.push_back({x, y, 3.4, x + 17 * std::sin(g), y - 17 * std::cos(g), 2.5, 7, OCRA, 0.06, 0.8});
    }
    for (std::size_t k = 0; k < std::min<std::size_t>(2, v.armi.size()); ++k) {      // le armi stanno sotto il ponte: sulla tavola arrivano le due maniglie che le caricano, col loro cavo [S]
        const auto& a = v.armi[k];
        const double x = CX + (k ? 306.0 : -306.0) + dx, tira = a.inceppata && a.mani > 0 ? 14 * std::abs(std::sin(v.tempo * 6)) : 0, y0 = 458.0 + dy, y = y0 + 14 + tira;
        targhetta(CX + (k ? 306 : -306), 488, "MITR.", a.inceppata ? ROSSO.in(6) : OCRA.in(8));
        f.push_back({x, y0, 6, x, y0, 6, 0, OCRA, -0.10, 0.6}), f.push_back({x, y0, 1.5, x, y, 1.5, 4, METALLO, 0.10, 0.8}), f.push_back({x - 10, y, 3.8, x + 10, y, 3.8, 6, LEGNO, 0.05, 0.6});
    }
}

}  // namespace kots
