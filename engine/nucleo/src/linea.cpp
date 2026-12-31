// La linea che si muove: quota per quota, giorno per giorno. Fonti e stime in docs/ricerca/36_linea_mobile.md.
#include "nucleo/linea.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/guerra.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
struct Vicino { double d, metro; };
Vicino vicino_(double x, double y) {                   // distanza con segno dal fiume, e a che metro: in un giro solo
    const auto& n = Teatro::piave().fronte.n;
    double m = 1e18, lato = 1, metro = 0;
    for (std::size_t i = 0; i + 1 < n.size(); ++i) {
        const double ux = n[i + 1].x - n[i].x, uy = n[i + 1].y - n[i].y, l2 = std::max(1e-9, ux * ux + uy * uy), t = std::clamp(((x - n[i].x) * ux + (y - n[i].y) * uy) / l2, 0.0, 1.0);
        const double dx = x - n[i].x - ux * t, dy = y - n[i].y - uy * t, d = dx * dx + dy * dy;
        if (d < m) m = d, lato = ux * (y - n[i].y) - uy * (x - n[i].x) > 0 ? 1 : -1, metro = n[i].s + t * std::sqrt(l2);
    }
    return {std::sqrt(m) * lato, metro};
}
}  // namespace

bool Linea::mossa() const { return std::any_of(avanti.begin(), avanti.end(), [](float a) { return std::abs(a) > 1; }); }
double Linea::avanti_a(double metro) const {
    const double u = std::clamp(metro / PASSO, 0.0, NODI - 1.001);
    const int i = static_cast<int>(u);
    return misto(static_cast<double>(avanti[S(i)]), static_cast<double>(avanti[S(i + 1)]), u - i);
}
bool Linea::ferma_a(double metro) const { return std::abs(avanti_a(metro)) < 200; }
double Linea::dal(double x, double y) const {
    if (!mossa()) return Teatro::piave().dal_fronte(x, y);
    const Vicino v = vicino_(x, y);
    return v.d + avanti_a(v.metro);
}
V3 Linea::punto(double metro, double oltre) const { return sulla_linea(metro, avanti_a(metro) + oltre); }

std::vector<std::pair<V3, V3>> Linea::tracciato(double x0, double y0, double x1, double y1, double passo) const {
    std::vector<std::pair<V3, V3>> r;
    if (!mossa()) return r;
    const int nx = static_cast<int>((x1 - x0) / passo) + 2, ny = static_cast<int>((y1 - y0) / passo) + 2;
    std::vector<double> d(S(nx) * S(ny));
    for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) d[S(j) * S(nx) + S(i)] = dal(x0 + i * passo, y0 + j * passo);
    for (int j = 0; j + 1 < ny; ++j)
        for (int i = 0; i + 1 < nx; ++i) {
            const V3 p[4]{{x0 + i * passo, y0 + j * passo, 0}, {x0 + (i + 1) * passo, y0 + j * passo, 0}, {x0 + (i + 1) * passo, y0 + (j + 1) * passo, 0}, {x0 + i * passo, y0 + (j + 1) * passo, 0}};
            const double q[4]{d[S(j) * S(nx) + S(i)], d[S(j) * S(nx) + S(i + 1)], d[S(j + 1) * S(nx) + S(i + 1)], d[S(j + 1) * S(nx) + S(i)]};
            V3 entra, esce;                            // girando in senso antiorario attorno alla casella: dove si passa dal nemico ai nostri, e viceversa
            int e = 0, u = 0;
            for (int k = 0; k < 4; ++k) {
                const int w = (k + 1) % 4;
                if ((q[k] > 0) == (q[w] > 0)) continue;
                const V3 c = p[k] + (p[w] - p[k]) * (q[k] / (q[k] - q[w]));
                q[w] > 0 ? (entra = c, ++e) : (esce = c, ++u);
            }
            if (e != 1 || u != 1) continue;
            const double m = vicino_(entra.x, entra.y).metro, fondo = Teatro::piave().fronte.n.back().s;
            if (ferma_a(m) || ((m < 1 || m > fondo - 1) && std::abs(dal(entra.x, entra.y)) > 1.5 * passo)) continue;      // oltre i capi del fiume il segno salta, e quella non è una linea
            r.push_back({esce, entra});
        }
    return r;
}

namespace linea {

namespace {
struct Riga { int g; std::vector<std::pair<double, double>> q; };     // un giorno: a che metro (km), di quanti metri. Fra un punto e l'altro si va dritti; fuori dai capi, zero
// Quello che si teneva a metà di ogni giorno. Dai paesi presi e lasciati, misurati sulla nostra carta [C]; le profondità senza una fonte e i giorni in mezzo sono stime [S]
const std::vector<Riga>& righe() {
    static const std::vector<Riga> R = [] {
        auto giu = [](int g) { return giorno_di(1918, 6, g); };
        auto ott = [](int g) { return giorno_di(1918, 10, g); };
        auto nov = [](int g) { return giorno_di(1918, 11, g); };
        std::vector<Riga> r{
            // Il Solstizio. Nervesa e il ciglio del Montello il primo giorno; presso San Donà quattro chilometri il sedici, una testa sola di venti chilometri per quattro il diciotto [F]
            {giu(14), {}},
            {giu(15), {{15, 0}, {17, -1500}, {21, -1700}, {26, -1300}, {31, -900}, {35, -600}, {38, -500}, {40, 0}, {51.5, 0}, {54, -1900}, {58, -2600}, {60, -1800}, {62.5, 0}}},
            {giu(16), {{14, 0}, {16.5, -3600}, {22, -3800}, {26, -2300}, {31, -2000}, {35, -1000}, {38, -800}, {40, 0}, {51.5, 0}, {54, -2200}, {58, -3600}, {60, -2600}, {62.5, 0}}},
            {giu(17), {{14, 0}, {16.5, -3800}, {22, -4000}, {26, -3000}, {31, -2800}, {35, -1500}, {38, -1000}, {40, 0}, {51.5, 0}, {54, -2500}, {58, -4200}, {60, -3000}, {62.5, 0}}},
            {giu(18), {{13.5, 0}, {16.5, -4000}, {22, -4000}, {26, -4000}, {31, -3900}, {35, -1800}, {38, -1000}, {40, 0}, {51.5, 0}, {54, -2600}, {58, -4500}, {60, -3000}, {62.5, 0}}},
            {giu(19), {{13.5, 0}, {16.5, -3900}, {22, -4000}, {26, -3900}, {31, -3600}, {35, -1500}, {38, -800}, {40, 0}, {51.5, 0}, {54, -2400}, {58, -4300}, {60, -2800}, {62.5, 0}}},
            {giu(20), {{13.5, 0}, {16.5, -3700}, {22, -3800}, {26, -3700}, {31, -3300}, {35, -1200}, {38, -600}, {40, 0}, {51.5, 0}, {54, -2200}, {58, -4100}, {60, -2600}, {62.5, 0}}},
            {giu(21), {{13.5, 0}, {16.5, -3400}, {22, -3500}, {26, -3300}, {31, -2700}, {35, -800}, {38, 0}, {51.5, 0}, {54, -2000}, {58, -3700}, {60, -2200}, {62.5, 0}}},      // il Montello è sgombrato dalle sette di sera [F]
            {giu(22), {{14, 0}, {16.5, -2000}, {22, -2200}, {26, -1900}, {31, -1200}, {35, 0}}},
            {giu(23), {{15, 0}, {17, -600}, {22, -800}, {26, -600}, {28, 0}}},
            {giu(24), {}},
            // Vittorio Veneto. La piena tiene tutti fermi fino alla notte del ventisei; le teste di ponte all'alba del ventisette [F]
            {ott(26), {}},
            {ott(27), {{37, 0}, {40, 1800}, {43, 2500}, {47, 1200}, {49, 0}, {58, 0}, {60, 1000}, {65, 1900}, {68, 0}, {73, 0}, {76, 800}, {78, 0}}},                     // Cimadolmo; Moriago e Sernaglia; Pederobba [F]
            {ott(28), {{35, 0}, {38, 2500}, {43, 4000}, {48, 1500}, {50, 0}, {56, 0}, {60, 2000}, {65, 3000}, {69, 1200}, {75, 3900}, {78, 800}, {80, 0}}},           // Valdobbiadene la sera [F]
            {ott(29), {{32, 0}, {36, 5000}, {43, 8000}, {50, 6000}, {54, 6500}, {60, 6500}, {65, 5000}, {70, 4000}, {76, 4500}, {80, 1000}, {84, 0}}},              // Susegana, Pieve di Soligo; al Monticano [F]
            {ott(30), {{0, 0}, {7, 600}, {17.5, 1800}, {26, 3000}, {31.5, 6500}, {36, 13000}, {43, 14000}, {54, 15000}, {58, 19600}, {62, 14500}, {66, 9000}, {76, 6000}, {82, 2500}, {92, 500}, {100, 0}}},      // Vittorio, San Donà [F]
            {ott(31), {{0, 4000}, {7, 7000}, {17.5, 9500}, {26, 13500}, {33, 18000}, {39, 23000}, {54, 24000}, {58, 25000}, {66, 17000}, {76, 11000}, {82, 13800}, {92, 5000}, {100, 0}}},      // Motta, Sacile, Feltre [F]
            {nov(1), {{0, 9000}, {7, 14000}, {22, 16500}, {26, 18000}, {37, 27000}, {43, 29000}, {58, 31000}, {76, 22000}, {82, 21000}, {92, 11000}, {104, 6000}, {110, 5000}, {130, 1500}, {160, 0}}},      // oltre la Livenza; Belluno [F]
            {nov(2), {{0, 18000}, {7.5, 26500}, {26, 31000}, {37, 36000}, {43, 38000}, {58, 40000}, {76, 30000}, {82, 28000}, {92, 19000}, {104, 14000}, {110, 13000}, {130, 12000}, {160, 9000}}},      // Portogruaro; la cavalleria al Tagliamento [F]
            {nov(3), {{0, 26000}, {7.5, 36000}, {26, 41000}, {37, 45000}, {58, 50000}, {76, 38000}, {82, 36000}, {92, 27000}, {104, 24000}, {110, 22000}, {130, 26000}, {160, 28000}}},
            {nov(4), {{0, 40000}, {7.5, 50000}, {26, 55000}, {58, 62000}, {76, 46000}, {82, 44000}, {92, 34000}, {104, 32000}, {110, 30000}, {130, 34000}, {160, 38000}}}};
        return r;
    }();
    return R;
}
double nella_riga(const Riga& r, double metro) {
    const double km = metro / 1000;
    if (r.q.empty() || km < r.q.front().first || km > r.q.back().first) return 0;
    for (std::size_t i = 0; i + 1 < r.q.size(); ++i)
        if (km <= r.q[i + 1].first) return misto(r.q[i].second, r.q[i + 1].second, (km - r.q[i].first) / std::max(1e-6, r.q[i + 1].first - r.q[i].first));
    return r.q.back().second;
}
constexpr double A_TIRO = 8000;                        // m: oltre, una batteria si porta avanti [S]
}  // namespace

double vera(int g, double metro) {
    double v = 0;
    for (const auto& r : righe()) if (r.g <= g) v = nella_riga(r, metro);
    return v;
}

Linea del(int g) {
    Linea l;
    for (std::size_t i = 0; i < l.avanti.size(); ++i) l.avanti[i] = static_cast<float>(vera(g, static_cast<double>(i) * Linea::PASSO));
    return l;
}

double chilometri(const Linea& l, bool alleati) {
    double k = 0;
    for (float a : l.avanti) k += std::max(0.0, alleati ? static_cast<double>(a) : -static_cast<double>(a)) * Linea::PASSO / 1e6;
    return k;
}

// Una posizione nuova per chi non può restare dov'è: un campo buono alla distanza giusta dietro la linea di oggi
static bool altrove(Postazione& b, const Linea& l, double metro, Casuale& k) {
    const Teatro& te = Teatro::piave();
    for (int t = 0; t < 30; ++t) {
        const double dietro = b.deposito ? k.uniforme(6000, 11000) : k.uniforme(1900, 4600);
        const V3 p = l.punto(std::clamp(metro + k.uniforme(-2500, 2500), 500.0, Teatro::piave().fronte.n.back().s - 1000), b.nostra ? -dietro : dietro);
        const double d = l.dal(p.x, p.y) * (b.nostra ? 1 : -1);
        if (d < 1000 || p.x < te.ovest || p.x > te.est_guerra || p.y < te.sud_guerra || p.y > te.nord || !campo_libero(te, p, b.deposito ? 80 : 62)) continue;
        b.prima = b.p, b.p = p, b.linea = d, ++b.mosse, b.nota = 0.06, b.saputa = -1, b.settore = -1, b.trovata = -1, b.da = 0;
        const V3 via = l.punto(metro, 0) - p;
        b.prua = std::atan2(via.y, via.x) + k.uniforme(-0.25, 0.25);
        return true;
    }
    return false;
}

void alba(Linee& t, int g, std::uint64_t seme, bool storico, std::vector<Caso>& f) {
    const int giugno = giorno_di(1918, 6, 15), ottobre = giorno_di(1918, 10, 27);
    const Linea prima = t.linea;
    const bool testa = g >= giugno && g < ottobre && (g <= giugno + 9 || prima.mossa()), veneto = g >= ottobre;
    if (!testa && !veneto) return;
    // --- quanto può spingere chi attacca, settore per settore
    const int n = static_cast<int>(Schieramento::piave().settori.size());
    std::vector<double> spinta(S(n), 1);
    for (int s = 0; s < n; ++s) {
        double ho = 0, posso = 0, ne_ha = 0, erano = 0;
        for (const auto& b : t.v) {
            if (b.deposito || b.finta || (b.settore >= 0 ? b.settore : comandi::settore_di(comandi::metro_di(b.p))) != s) continue;
            if (b.nostra == veneto) ho += b.scorta, posso += b.piena();
            else ne_ha += b.in_piedi(), erano += b.quanti;
        }
        // granate di chi attacca, e cannoni messi a tacere di chi si difende [S]
        spinta[S(s)] = (0.70 + 0.45 * (posso > 0 ? ho / posso : 0.6)) * (0.92 + 0.9 * (erano > 0 ? 1 - ne_ha / erano : 0.1));
    }
    auto ponti = [&](double metro) {                   // 0–1: quanto sono state in piedi, ieri, le passerelle lì attorno
        double peso = 0, su = 0;
        for (std::size_t i = 0; i < passaggi().size(); ++i) {
            const auto& p = passaggi()[i];
            if (p.nostro != veneto || !guerra::aperta(t, static_cast<int>(i), g - 1)) continue;
            const double w = std::exp(-std::abs(p.metro - metro) / 5000), giu = i < t.rotto.size() ? std::clamp(t.rotto[i] - (g - 1) * 24.0, 0.0, 24.0) / 24 : 0;
            peso += w, su += w * (1 - giu);
        }
        return peso > 0.25 ? su / peso : 1.0;          // lontano da ogni passerella (i monti, la palude) conta il resto
    };
    for (int i = 0; i < Linea::NODI; ++i) {
        const double m = i * Linea::PASSO, ieri = vera(g - 1, m), oggi = vera(g, m);
        const double forza = spinta[S(comandi::settore_di(m))] * (0.45 + 0.60 * ponti(m));
        double a = static_cast<double>(prima.avanti[S(i)]);
        if (storico) {
            a += (oggi - ieri) * std::clamp(forza, 0.75, 1.2), a += 0.5 * (oggi - a);
            if (oggi == 0) a = 0;
        } else if (testa) {
            if (oggi < ieri) a += (oggi - ieri) * std::clamp(forza * (g > giugno ? misto(0.5, 1.15, std::min(1.0, t.testa)) : 1.0), 0.1, 1.7);
            else if (g > giugno + 3) {                 // finita la spinta: chi mangia e spara resta, e guadagna qualcosa; gli altri ripassano il fiume
                if (t.testa > 0.9) a *= 1 + 0.05 * std::min(2.0, t.testa) * (g < giugno + 12 ? 1.0 : -1.0);
                else if (t.fame == 0) a *= 0.96;
                else {                                 // a digiuno: due giorni si resiste, poi si comincia a ripassare il fiume, e al sesto non c'è più nessuno [S, sui giorni veri fra il 18 e il 23]
                    static constexpr double RESTA[]{0.97, 0.93, 0.88, 0.60, 0.35, 0};
                    a *= RESTA[std::min(t.fame, 6) - 1];
                }
                if (g > giugno + 21) a *= 0.5;         // tre settimane dopo le riserve italiane sono tutte lì [S]
            }
            a = std::clamp(a, -6500.0, 0.0);
            if (g > giugno + 8 && std::abs(a) < 300) a = 0;
        } else a = std::max(a, a + (oggi - ieri) * std::clamp(forza, 0.25, 1.3));
        t.linea.avanti[S(i)] = static_cast<float>(a);
    }
    if (!t.linea.mossa() && !prima.mossa()) return;
    if (!storico)                                      // niente denti di sega: chi sta troppo avanti ha i fianchi scoperti
        for (int volta = 0; volta < 2; ++volta) {
            const auto c = t.linea.avanti;
            for (int i = 1; i + 1 < Linea::NODI; ++i) if (c[S(i)] != 0) t.linea.avanti[S(i)] = 0.25f * c[S(i - 1)] + 0.5f * c[S(i)] + 0.25f * c[S(i + 1)];
        }
    // --- i cannoni: chi è travolto si perde o si tira indietro, chi resta lontano si porta avanti
    auto& conto = t.conti[g];
    std::erase_if(t.v, [&](Postazione& b) {
        const Vicino v = vicino_(b.p.x, b.p.y);
        const double suo = (v.d + t.linea.avanti_a(v.metro)) * (b.nostra ? 1 : -1);
        b.linea = std::abs(suo);
        Casuale k(seme * 7368787 + static_cast<std::uint64_t>(b.chi) * 53 + static_cast<std::uint64_t>(g) * 6007);
        const bool arriva = b.dal == g;
        const double metro = v.metro;
        if (suo < 700) {
            if (b.finta) return true;
            const bool salva = arriva || suo > 0 || k.uniforme() < (b.deposito ? 0.15 : 0.55);        // trainati via di notte, o lasciati lì [S]
            if (salva && altrove(b, t.linea, metro, k)) return false;
            if (!arriva) b.deposito ? ++conto.presi_depositi[b.nostra ? 0 : 1] : conto.presi[b.nostra ? 0 : 1] += static_cast<int>(b.in_piedi() + 0.5);
            return true;
        }
        if (suo > (b.deposito ? 22000 : A_TIRO) && !b.finta && (arriva || k.uniforme() < 0.45)) altrove(b, t.linea, metro, k);
        return false;
    });
    // --- i paesi che cambiano mano
    for (const auto& p : Teatro::piave().paesi) {
        if (p.x > Teatro::piave().est_guerra) continue;      // la costa dell'Istria è della guerra sul mare
        const Vicino v = vicino_(p.x, p.y);
        const bool era = v.d + prima.avanti_a(v.metro) > 0, e = v.d + t.linea.avanti_a(v.metro) > 0;
        if (era == e) continue;
        const bool torna = e == (v.d > 0);
        const std::string nome = p.nome == "Vittorio V." ? "Vittorio" : p.nome;
        conto.paesi[e ? 0 : 1].push_back(nome);
        Casuale k(static_cast<std::uint64_t>(p.x + 90000) * 31 + static_cast<std::uint64_t>(g));
        f.push_back({Caso::Che::linea, k.uniforme(6, 18), {p.x, p.y, 0}, !e, p.raggio, e ? (torna ? std::string("Gli alleati riprendono ") : "Gli alleati entrano a" + std::string(nome[0] == 'A' ? "d " : " ")) + nome + "." : "Gli austro-ungarici " + std::string(torna ? "riprendono " : "prendono ") + nome + "."});
    }
}

}  // namespace linea
}  // namespace kots
