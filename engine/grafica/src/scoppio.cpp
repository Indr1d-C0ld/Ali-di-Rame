// Gli scoppi in cielo. Ogni nube è un corpo a tre dimensioni fatto di lobi: la fisica (nucleo, Nube) dice quanto è larga, quanto copre, quanto sale e quanto il vento la strappa;
// il seme dice la forma. Il raggio di ogni pixel attraversa i lobi e somma il fumo che incontra: così la nube si gira attorno, si buca e un aereo ci può stare dentro a metà.

#include <algorithm>
#include <array>

#include "fili.hpp"
#include "grafica/pittore.hpp"
#include "grafica/rumore.hpp"

namespace kots {

namespace {
using namespace rampa;
double norma2(V3 v) { return punto(v, v); }
V3 a_caso(Casuale& c) {
    const double z = c.uniforme(-1, 1), f = c.uniforme(0, 2 * PI), r = std::sqrt(1 - z * z);
    return {r * std::cos(f), r * std::sin(f), z};
}
// rumore a valori in tre dimensioni: sta attaccato alla nube, non allo schermo. I nodi stanno in una tabella di 32 KB che si ripete: resta nella memoria veloce
struct Nodi {
    std::array<std::uint8_t, 32 * 32 * 32> d{};
    Nodi() {
        std::uint32_t h = 2463534242u;
        for (auto& x : d) h ^= h << 13, h ^= h >> 17, h ^= h << 5, x = static_cast<std::uint8_t>(h >> 11);
    }
};
float grumo(V3 p, std::uint32_t s) {
    static const Nodi t;
    const int i = static_cast<int>(p.x) - (p.x < 0), j = static_cast<int>(p.y) - (p.y < 0), k = static_cast<int>(p.z) - (p.z < 0);
    float u = static_cast<float>(p.x - i), v = static_cast<float>(p.y - j), w = static_cast<float>(p.z - k);
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v), w = w * w * (3 - 2 * w);
    const unsigned a = static_cast<unsigned>(i) + s * 7u, b = static_cast<unsigned>(j) + s * 13u, c = static_cast<unsigned>(k) + s * 5u;
    auto fila = [&](unsigned y, unsigned z) {
        const std::size_t r = ((z & 31u) << 10) | ((y & 31u) << 5);
        const float e = t.d[r | (a & 31u)], f = t.d[r | ((a + 1) & 31u)];
        return e + (f - e) * u;
    };
    const float g = fila(b, c), h = fila(b + 1, c), l = fila(b, c + 1), m = fila(b + 1, c + 1), x = g + (h - g) * v, y = l + (m - l) * v;
    return (x + (y - x) * w) * (1.0f / 255);
}
// cavolfiore: gobbe tonde divise da solchi stretti, 0 nel solco e 1 sulla gobba
float gobbe(V3 p, std::uint32_t s, int ottave) {
    float t = 0, n = 0, a = 0.60f;
    for (int k = 0; k < ottave; ++k, a *= 0.48f) t += a * std::min(1.0f, 2.1f * std::abs(2 * grumo(p, s + static_cast<std::uint32_t>(k) * 101u) - 1)), n += a, p = p * 2.17 + V3{11.3, 5.7, 8.1};
    return t / n;
}
}  // namespace

Nuvola Nuvola::nasce(const Scoppio& s, const Meteo& m) {
    Nuvola n;
    n.p = s.p, n.u = norma(s.v) > 1 ? unita(s.v) : V3{0, 0, 1}, n.corsa = norma(s.v), n.nube = Nube::di(s, m), n.carica = s.carica, n.rosso = s.rosso, n.resa = s.resa;
    n.seme = static_cast<std::uint32_t>(s.seme >> 33);
    Casuale c(s.seme);
    const V3 l = unita(std::abs(n.u.z) < 0.9 ? vett(n.u, {0, 0, 1}) : vett(n.u, {1, 0, 0})), q = vett(l, n.u);
    const double storto = c.uniforme(0, 2 * PI), quanto = c.uniforme(0, 0.55);   // nessuna carica scoppia pari: da una parte ne va di più
    auto uno = [&](V3 d, double r, double peso, V3 deriva, V3 gira) { n.lobi.push_back({d, r, peso, 0, deriva, gira, {}, false}); };
    auto lobo = [&](V3 d, double r, double peso) {   // ogni lobo si porta sulla pelle due o tre figli più piccoli: il fumo caldo ribolle a tutte le misure
        const V3 dv = a_caso(c) * c.uniforme(0.4, 1.3), g = a_caso(c) * c.uniforme(0.1, 0.5);
        uno(d, r, peso * 0.62, dv, g);
        for (int k = 1 + static_cast<int>(c.uniforme() * 2.6); k-- > 0;) {
            const double q_ = c.uniforme(0.36, 0.66);
            uno(d + a_caso(c) * (r * c.uniforme(0.60, 0.95)), r * q_, peso * 0.55 * q_ * q_, dv + a_caso(c) * 0.35, g + a_caso(c) * 0.3);
        }
    };
    if (s.tipo == Proietto::shrapnel) {
        // il bossolo fa da cannone: la polvere soffia in avanti, dietro le pallette. Una pera, il grosso alla bocca e una coda che si assottiglia
        const double lungo = c.uniforme(1.5, 2.9), apre = c.uniforme(0.10, 0.24);
        const int testa = 5 + static_cast<int>(c.uniforme() * 4), coda = 5 + static_cast<int>(c.uniforme() * 4);
        for (int i = 0; i < testa; ++i) lobo(a_caso(c) * c.uniforme(0.15, 0.55) + n.u * c.uniforme(-0.1, 0.4), c.uniforme(0.38, 0.68), c.uniforme(0.8, 1.4));
        for (int i = 0; i < coda; ++i) {
            const double k = (i + c.uniforme(0.3, 1.0)) / coda, f = c.uniforme(0, 2 * PI);
            lobo(n.u * (0.5 + lungo * k) + (l * std::cos(f) + q * std::sin(f)) * (apre * lungo * k * c.uniforme(0.2, 1.0)), misto(0.50, 0.24, k) * c.uniforme(0.8, 1.2), misto(0.7, 0.18, k));
        }
    } else {
        // la granata si apre di fianco: la parete è più lunga dell'ogiva. Un anello largo, due soffi in punta e in coda, e la palla di gas in mezzo
        const int anello = 6 + static_cast<int>(c.uniforme() * 5), cuore = 3 + static_cast<int>(c.uniforme() * 3);
        const double piatto = c.uniforme(0.55, 0.85);
        for (int i = 0; i < cuore; ++i) lobo(a_caso(c) * c.uniforme(0.05, 0.35), c.uniforme(0.45, 0.70), c.uniforme(0.9, 1.4));
        for (int i = 0; i < anello; ++i) {
            const double f = 2 * PI * (i + c.uniforme(-0.35, 0.35)) / anello, r = piatto * (1 + quanto * std::cos(f - storto)) * c.uniforme(0.8, 1.15);
            lobo((l * std::cos(f) + q * std::sin(f)) * r + n.u * c.uniforme(-0.30, 0.30), c.uniforme(0.30, 0.55), c.uniforme(0.5, 1.0));
        }
        lobo(n.u * c.uniforme(0.5, 0.9), c.uniforme(0.28, 0.42), 0.45), lobo(n.u * -c.uniforme(0.4, 0.8), c.uniforme(0.24, 0.40), 0.40);
        // le schegge grosse si tirano dietro un filo di fumo che ricade e svanisce per primo
        const int bracci = static_cast<int>(c.uniforme(2.0, 8.5) * (0.4 + 0.6 * s.resa));
        for (int i = 0; i < bracci; ++i) {
            const V3 d = unita(a_caso(c) + (l * std::cos(storto + i * 2.4) + q * std::sin(storto + i * 2.4)) * 0.8);
            const double via = c.uniforme(2.5, 8.0), storta = c.uniforme(-0.5, 0.5);
            const V3 piega = a_caso(c);
            V3 prima = d * 0.5;
            for (int k = 0; k < 4; ++k) {      // quattro tratti che si assottigliano
                const double f = (k + 1.0) / 4;
                const V3 dopo = d * (0.5 + via * f) + V3{0, 0, -0.9 * f * f} + piega * (storta * f * f);
                n.lobi.push_back({dopo, misto(0.40, 0.09, f), misto(0.050, 0.008, f), 0.012 * k, a_caso(c) * 0.8, {}, {}, true});
                n.lobi.back().da = prima, prima = dopo;
            }
        }
    }
    double tutto = 0;
    for (const auto& o : n.lobi) tutto += o.peso;
    for (auto& o : n.lobi) o.peso /= tutto;
    return n;
}

void Nuvola::passo(double dt, V3 vento) {
    t += dt, p += vento * dt;
    for (auto& o : lobi) o.via += o.spinta * dt, o.spinta *= std::max(0.0, 1 - 0.9 * dt);   // ciò che una scia ha smosso si calma da solo
}

// Un aereo che ci passa dentro la taglia: l'elica soffia indietro e avvita, le ali spingono in giù, la fusoliera sposta
void Nuvola::rompi(const Velivolo& v, double dt) {
    if (const V3 d = v.pos - p; std::abs(d.x) > 500 || std::abs(d.y) > 500) return;       // quasi tutte sono lontane: il conto buono costa
    const double raggio = esteso() + 12;
    if (norma(v.pos - centro()) > raggio || v.velocita < 15) return;
    const V3 av = v.q.ruota({1, 0, 0}), su = v.q.ruota({0, 0, 1}), si = v.q.ruota({0, 1, 0});
    for (auto& o : lobi) {
        const V3 q = v.q.inversa(dove(o) - v.pos);
        const double r = largo(o), lato = std::hypot(q.y, q.z);
        if (q.x > 1.5 + r || q.x < -13 - r) continue;
        double elica = 0;
        for (int n = 0; n < v.quanti_motori(); ++n) {      // ogni elica sfila la sua parte
            const double y = v.quanti_motori() > 1 ? q.y - v.sede_n(n).dove.y : q.y;
            elica += std::exp(-(y * y + q.z * q.z) / (2.2 + r * r * 0.5)) * v.motore_n(n).giri / 1300;
        }
        const double ali = std::abs(q.y) < (v.scheda().bimotore() ? 9.2 : v.scheda().grande() ? 11.0 : 4.6) + r && std::abs(q.z) < 1.6 + r ? 1.0 : 0.0;
        const V3 fuori = lato > 0.05 ? (si * q.y + su * q.z) * (1 / lato) : si;
        o.spinta += (av * (-26 * elica) + vett(av, fuori) * (9 * elica) + fuori * (14 * std::exp(-lato * lato / (1.0 + 0.4 * r * r))) + su * (-9 * ali)) * dt;
        o.mescola += dt * (2.6 * elica + 0.9 * ali);
    }
}

V3 Nuvola::centro() const { return p + u * trascorso() + V3{0, 0, nube.sale(t)}; }
double Nuvola::trascorso() const {   // quanto il proietto l'ha portata avanti prima che l'aria la fermasse: il freno è quasi tutto nei primi istanti
    const double r = nube.raggio(0.12);
    return corsa * nube.massa / (nube.massa + nube.rho * 4.19 * r * r * r) * 0.55 * (1 - std::exp(-t / 0.55));
}
V3 Nuvola::dove(const Lobo& o) const {
    const double strappo = nube.strappo(t);
    if (o.braccio) return p + u * trascorso() + o.d + o.deriva * (strappo + 0.10 * t) + o.via;
    const double r = nube.raggio(t);
    return centro() + (o.d + o.gira * (0.16 * std::log1p(t))) * r + o.deriva * (0.75 * strappo) + o.via;
}
double Nuvola::largo(const Lobo& o) const {
    const double s = nube.strappo(t);
    if (o.braccio) return std::sqrt(o.r * o.r + 0.030 * t + 0.10 * s * s) * (1 + o.mescola);
    const double r = o.r * nube.raggio(t);
    return std::sqrt(r * r + 0.22 * s * s) * (1 + o.mescola);
}
double Nuvola::esteso() const {
    double e = 0;
    const V3 c = centro();
    for (const auto& o : lobi) e = std::max(e, norma(dove(o) - c) + largo(o));
    return e;
}
bool Nuvola::svanita() const { return t > 420 || (t > 4 && nube.coperta(t) < 0.05); }

void Nuvola::disegna(Pittore& pt) const {
    const auto& o = pt.occhio();
    Tela& te = pt.tela();
    const V3 cc = o.q.inversa(centro() - o.pos);
    const int W = te.larghezza(), H = te.altezza();
    // da lontano è un punto: si disegna quello che un occhio distingue, un lampo e poi una virgola di fumo
    const double grosso = nube.largo(t) * 1.25 * o.f / std::max(1.0, cc.x);
    if (cc.x < -60 || cc.x > pt.visibile * 1.4) return;
    const double foschia_ = std::clamp(15 * (1 - std::exp(-1.9 * cc.x / pt.visibile)), 0.0, 15.0);
    const bool nera = carica == Carica::nera, chiara = nera || carica == Carica::ammonal;
    const V3 sole = o.q.inversa(pt.sole());
    // il lampo: millesimi di secondo per l'alto esplosivo, un poco di più per l'alluminio dell'ammonal, giallo e lungo per la polvere nera
    const double lampo = nera ? 0.050 : carica == Carica::ammonal ? 0.075 : 0.040, arde = nera ? 0.11 : carica == Carica::ammonal ? 0.38 : 0.26;
    auto vela = [&](std::uint8_t c, int x, int y) { return pt.foschia(c, static_cast<int>(foschia_ + retino(x + 1, y + 2) * 0.9)); };
    if (grosso < 1.6) {
        double x, y, z;
        if (!o.proietta(centro(), x, y, z)) return;
        const int xi = static_cast<int>(std::floor(x)), yi = static_cast<int>(std::floor(y));
        const double copre = std::min(1.0, PI * grosso * grosso) * (1 - std::exp(-1.6 * nube.coperta(t)));
        const bool fuoco = t < lampo * 1.5;
        auto punto_ = [&](int a, int b, std::uint8_t c) {
            if (a >= 0 && b >= 0 && a < W && b < H && z < static_cast<double>(pt.prof(a, b)) + 1) *(te.riga(b) + a) = c;
        };
        if (fuoco) return punto_(xi, yi, VAMPA.in(2)), void();
        if (copre < 0.12) return;
        const std::uint8_t c = vela(chiara ? NUBE.in(sole.x < 0 ? 9 : 6) : rosso ? ROSSO.in(2) : FUMO.in(3), xi, yi);
        punto_(xi, yi, c);
        if (copre > 0.75) punto_(xi + (x - xi > 0.5 ? 1 : -1), yi, c), punto_(xi, yi + (y - yi > 0.5 ? 1 : -1), c);
        return;
    }
    const int S0 = static_cast<int>(seme & 1023u);
    if (t < lampo) {                    // il lampo: raggi disuguali, più lunghi dove la parete ha ceduto prima
        const V3 lu = o.q.inversa(p + u * (nera ? 1.6 : 0.0) - o.pos), avanti = o.q.inversa(u);
        const double raggio = (nera ? 2.4 : carica == Carica::ammonal ? 5.2 : 3.6) * (0.75 + 0.5 * t / lampo);
        if (lu.x > 1) {
            const double x = o.cx - o.f * lu.y / lu.x, y = o.cy - o.f * lu.z / lu.x, r = raggio * o.f / lu.x, vx = -avanti.y, vy = -avanti.z;
            std::array<float, 512> raggi;   // lunghezza dei raggi, angolo per angolo: si calcola una volta
            for (std::size_t k = 0; k < raggi.size(); ++k) {
                const double g = 2 * PI * static_cast<double>(k) / 512 - PI, f = g * 3.2, punta = rumore(f + 40, S0 * 0.37, 91), verso = nera ? 0.75 * std::max(0.0, std::cos(g) * vx + std::sin(g) * vy) : 0.0;
                raggi[k] = static_cast<float>(r * (0.42 + 0.75 * punta * punta + 0.55 * std::pow(rumore(f * 3.1 + 90, S0 * 0.61, 92), 4) + verso));
            }
            const double m = static_cast<double>(*std::max_element(raggi.begin(), raggi.end()));
            const int x0 = std::max(0, static_cast<int>(x - m)), x1 = std::min(W - 1, static_cast<int>(x + m)), y0 = std::max(0, static_cast<int>(y - m)), y1 = std::min(H - 1, static_cast<int>(y + m));
            if (x1 > x0 && y1 > y0) a_fette(y1 - y0 + 1, 24, [&](int da, int a_) {
                for (int j = y0 + da; j < y0 + a_; ++j)
                    for (int i = x0; i <= x1; ++i) {
                        const double a = i + 0.5 - x, b_ = j + 0.5 - y, q = a * a + b_ * b_;
                        if (q > m * m || lu.x > static_cast<double>(pt.prof(i, j)) + 0.5) continue;
                        const double l = std::sqrt(q) / static_cast<double>(raggi[static_cast<std::size_t>((std::atan2(b_, a) + PI) * (511.9 / (2 * PI)))]);
                        if (l > 1 || 1.5 * (1 - l) < retino(i, j) * 0.9) continue;
                        *(te.riga(j) + i) = l < 0.62 ? VAMPA.in(static_cast<int>(3.9 - 4.6 * l + 0.5 * (retino(i + 1, j) - 0.5))) : FUOCO.in(static_cast<int>(11.5 - 9 * (l - 0.62)));
                    }
            });
        }
    }
    struct Palla_ { V3 c, coda; double r2, q, inv, sole; std::uint32_t s; int x0, x1, y0, y1; bool lunga; };   // coda: dall'altro capo di un braccio
    std::vector<Palla_> b;
    b.reserve(lobi.size());
    int gx0 = W, gx1 = -1, gy0 = H, gy1 = -1;
    for (std::size_t i = 0; i < lobi.size(); ++i) {
        const auto& l = lobi[i];
        if (t < l.nasce || (l.braccio && grosso < 7)) continue;
        const double r = largo(l), q = 2.5 * nube.velo * l.peso / (PI * r * r);
        if (q < 0.015) continue;
        Palla_ a{o.q.inversa(dove(l) - o.pos), {}, r * r, q, 1 / r, 0, static_cast<std::uint32_t>(S0) + static_cast<std::uint32_t>(i) * 7u, 0, W - 1, 0, H - 1, l.braccio};
        if (l.braccio) a.coda = o.q.inversa(l.da - l.d), a.q /= 1 + 1.3 * norma(a.coda) * a.inv;
        if (a.c.x < -r) continue;
        if (a.c.x > r * 1.05 + 0.2) {   // la sfera sullo schermo: con margine, perché ai bordi si allunga
            const double z = std::max(0.2, a.c.x - r * 0.35), m = r * o.f / z * 1.12 + 1, x = o.cx - o.f * a.c.y / a.c.x, y = o.cy - o.f * a.c.z / a.c.x;
            if (!a.lunga && (x + m < 0 || x - m > W || y + m < 0 || y - m > H)) continue;
            double sx = x, dx = x, su = y, giu = y;
            if (a.lunga) {
                const V3 e = a.c + a.coda;
                if (e.x < 0.3) continue;
                const double ex = o.cx - o.f * e.y / e.x, ey = o.cy - o.f * e.z / e.x;
                sx = std::min(x, ex), dx = std::max(x, ex), su = std::min(y, ey), giu = std::max(y, ey);
            }
            a.x0 = std::max(0, static_cast<int>(sx - m)), a.x1 = std::min(W - 1, static_cast<int>(dx + m)), a.y0 = std::max(0, static_cast<int>(su - m)), a.y1 = std::min(H - 1, static_cast<int>(giu + m));
        }
        if (a.x1 < a.x0 || a.y1 < a.y0) continue;
        gx0 = std::min(gx0, a.x0), gx1 = std::max(gx1, a.x1), gy0 = std::min(gy0, a.y0), gy1 = std::max(gy1, a.y1);
        b.push_back(a);
    }
    if (b.empty() || gx1 < gx0 || gy1 < gy0) return;
    std::sort(b.begin(), b.end(), [](const Palla_& x, const Palla_& y) { return x.c.x - 0.3 / x.inv < y.c.x - 0.3 / y.inv; });
    for (auto& a : b) {                 // quanto sole arriva a ogni lobo, passati quelli che gli stanno davanti
        double tau = 0;
        for (const auto& c : b) {
            const V3 r = c.c - a.c;
            const double lungo = punto(r, sole);
            if (&a == &c || lungo <= 0) continue;
            const double d2 = norma2(r) - lungo * lungo;
            if (d2 < c.r2) tau += c.q * (1 - d2 / c.r2) * 0.8;
        }
        a.sole = chiara ? 0.35 + 0.65 * std::exp(-0.35 * tau) : 0.25 + 0.75 * std::exp(-0.8 * tau);   // il fumo bianco rimbalza la luce e resta chiaro anche dietro, il carbonio la beve
    }
    const int ottave = grosso > 30 ? 4 : grosso > 12 ? 3 : grosso > 5 ? 2 : 1;
    const double magro = std::clamp(1.15 - 0.45 * nube.coperta(t), 0.0, 1.0);        // diradandosi si sfilaccia
    const double freq = 1.55 / std::max(0.3, nube.largo(t));
    const V3 cen = o.q.inversa(centro() - o.pos), monta{0, 0, 0.30 * std::log1p(t * 2)};
    const double fuoco = t < arde ? 1 - t / arde : 0.0;
    const std::uint32_t S = static_cast<std::uint32_t>(S0);
    a_fette(gy1 - gy0 + 1, std::max(6, 9000 / (gx1 - gx0 + 1)), [&](int da, int a_) {
        std::vector<const Palla_*> qui;
        for (int y = gy0 + da; y < gy0 + a_; ++y) {
            qui.clear();
            for (const auto& a : b) if (y >= a.y0 && y <= a.y1) qui.push_back(&a);
            if (qui.empty()) continue;
            std::uint8_t* riga = te.riga(y);
            for (int x = gx0; x <= gx1; ++x) {
                const V3 d{1, (o.cx - x - 0.5) / o.f, (o.cy - y - 0.5) / o.f};
                const double A = norma2(d), zb = static_cast<double>(pt.prof(x, y));
                double T = 1, L = 0;
                float n = 0.5f;
                int letti = 0;
                for (const Palla_* k : qui) {
                    if (x < k->x0 || x > k->x1) continue;
                    V3 centro_ = k->c;
                    if (k->lunga) {                    // il punto del braccio più vicino al raggio fa da centro
                        const double dd = punto(d, k->coda), ee = norma2(k->coda), den = A * ee - dd * dd;
                        if (den > 1e-9) centro_ += k->coda * std::clamp((dd * punto(d, k->c) - A * punto(k->coda, k->c)) / den, 0.0, 1.0);
                    }
                    const double B = punto(d, centro_), C = norma2(centro_) - k->r2, D = B * B - A * C;
                    if (D <= 0) continue;
                    const double h = std::sqrt(D), s0 = (B - h) / A, s1 = (B + h) / A, da0 = std::max(0.25, s0), a1 = std::min(s1, zb);
                    if (a1 <= da0) continue;
                    double mezzo = D / A / k->r2;                                         // 1 al centro, 0 sull'orlo
                    const V3 P = d * da0;
                    float g = 0.5f, rilievo = 0;
                    if (letti < 2 && T > 0.10) {                                                         // la pelle si legge sui primi lobi: dietro non si vede più
                        const V3 w = o.q.ruota(P - cen) * freq + monta;
                        g = gobbe(w, S, ottave);
                        if (grosso > 5) rilievo = (ottave > 2 ? gobbe(w, S, 2) : g) - gobbe(w + pt.sole() * 0.16, S, std::min(2, ottave));
                        if (++letti == 1) n = g;
                    }
                    const double orlo = 1 - mezzo;
                    mezzo = std::clamp(mezzo + (static_cast<double>(g) - 0.62) * (0.55 + 0.55 * orlo) - 0.38 * magro * orlo, 0.0, 1.0);   // le gobbe sporgono, i solchi rientrano: l'orlo non è mai un cerchio
                    const double tau = k->q * mezzo * std::sqrt(mezzo) * (a1 - da0) / (s1 - s0) * (0.35 + static_cast<double>(g) * (0.9 + 0.6 * magro));
                    if (tau < 0.004) continue;
                    const V3 N = (P - centro_) * k->inv;
                    const double lume = std::clamp(0.50 + 0.42 * punto(N, sole) + 0.85 * static_cast<double>(rilievo), 0.0, 1.0) * k->sole * (0.62 + 0.48 * static_cast<double>(g)), via = std::exp(-tau);
                    L += T * (1 - via) * lume, T *= via;
                    if (T < 0.02) break;
                }
                const double alfa = 1 - T;
                if (alfa < 0.05) continue;
                double luce = L / alfa;
                std::uint8_t& c = riga[x];
                const double ret = retino(x, y), ret2 = retino(x + 1, y + 3) - 0.5;
                if (fuoco > 0) {   // dentro c'è ancora fuoco: prima tutto, poi solo nelle crepe
                    const double f = t < lampo ? 1.0 : fuoco * 1.15 + 1.3 * (0.45 - static_cast<double>(n)) - 0.25;
                    if (t < lampo && alfa > 0.25 + 0.4 * ret) {
                        c = alfa > 0.75 ? VAMPA.in(3 - static_cast<int>(2.4 * t / lampo + (nera ? 0.8 : 0.0) + ret2)) : FUOCO.in(static_cast<int>(8 + 4 * alfa + ret2));
                        continue;
                    }
                    if (f > 0.45 && alfa > 0.5) {
                        c = FUOCO.in(static_cast<int>(2.5 + 9 * std::min(1.0, f) * fuoco + ret2));
                        continue;
                    }
                }
                // verso il sole l'orlo del fumo bianco si accende
                if (chiara && sole.x > 0) luce += 0.35 * std::pow(std::max(0.0, punto(d, sole) / std::sqrt(A)), 6) * (1 - alfa);
                luce = std::clamp(luce, 0.0, 1.0);
                std::uint8_t pieno;
                auto metti = [&](Rampa q, double l) { return q.in(static_cast<int>(std::floor(l * q.gradini + ret2 * 0.75))); };
                switch (carica) {
                    case Carica::nera: pieno = metti(NUBE, 0.20 + 0.86 * luce); break;
                    case Carica::ammonal: pieno = metti(FUMO, 0.44 + 0.56 * luce); break;
                    case Carica::ekrasit: pieno = resa < 0.9 || (alfa < 0.80 && n < 0.55f) ? metti(TERRA, 0.18 + 0.62 * luce) : metti(FUMO, 0.07 + 0.42 * luce); break;   // l'acido picrico tinge di giallo sporco dove non è bruciato tutto
                    default:
                        // il rosso è un colorante mescolato al carbonio: un pixel di fumo e uno di mattone, della stessa luce. Nei solchi resta il nero
                        pieno = metti(FUMO, (rosso ? 0.06 : 0.02) + (rosso ? 0.52 : 0.40) * luce);
                        if (rosso && n > 0.16f && ((x + y) & 1)) pieno = luce > 0.60 ? TERRA.in(static_cast<int>(1.6 + 7.4 * luce + ret2)) : ROSSO.in(static_cast<int>(0.5 + 3.6 * luce + ret2));
                        break;
                }
                pieno = vela(pieno, x, y);
                if (alfa >= 0.80) { c = pieno; continue; }
                // il velo sottile lascia vedere ciò che sta dietro: un tono intermedio, non solo punti sparsi
                const std::uint8_t mezza = chiara ? pt.foschia(c, 9) : pt.scuro(c, alfa > 0.45 ? 2 : 1);
                if (alfa > 0.42) c = (alfa - 0.42) / 0.38 > ret ? pieno : mezza;
                else if (alfa / 0.42 > ret) c = mezza;
            }
        }
    });
}

}  // namespace kots
