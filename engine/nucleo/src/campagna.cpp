// Che cosa cresce e che cosa sta in piedi in ogni quadro di campagna. [S] Le misure delle piante e dei fabbricati sono stime; le strade, i paesi e i boschi vengono dalla carta.

#include "nucleo/campagna.hpp"
#include "nucleo/crateri.hpp"

#include <tuple>
#include <utility>

#include "nucleo/rumore.hpp"

namespace kots {

namespace {
double dal_campo(double X, double Y) {     // dal campo di volo più vicino: attorno le piante alte sono state abbattute
    double d = 1e18;
    for (const auto& c : Teatro::piave().campi) d = std::min(d, (c.x - X) * (c.x - X) + (c.y - Y) * (c.y - Y));
    return std::sqrt(d);
}
constexpr double SGOMBRO = 780;            // m
double caso_di(double X, double Y, std::uint32_t s) { return grana(static_cast<int>(std::floor(X * 4)), static_cast<int>(std::floor(Y * 4)), s); }
bool acqua_grande(const Teatro::Qui& q) { return q.area >= 0 && q.area < 100; }
}  // namespace

Appezzamento Appezzamento::in(double X, double Y) {
    Appezzamento a;
    const int bx = static_cast<int>(std::floor(X / 900)), by = static_cast<int>(std::floor(Y / 900));
    const double g = (grana(bx, by, 81) - 0.5) * 1.1;
    a.cx = std::cos(g), a.sx = std::sin(g), a.u = X * a.cx + Y * a.sx, a.v = -X * a.sx + Y * a.cx, a.lv = 60 + 60 * grana(bx, by, 82);
    const int iu = static_cast<int>(std::floor(a.u / a.lu)), iv = static_cast<int>(std::floor(a.v / a.lv));
    a.fu = a.u - iu * a.lu, a.fv = a.v - iv * a.lv, a.k = grana(iu * 7 + bx, iv * 3 + by, 83);
    return a;
}
double strada_bianca(double X, double Y) {   // tracciati torti, che si interrompono
    const double x = std::remainder(X + 420 * std::sin(Y / 1900) + 160 * std::sin(Y / 610 + 2), 3100), y = std::remainder(Y + 380 * std::sin(X / 2300 + 1) + 120 * std::sin(X / 700), 2400);
    return std::min(trama(X / 2600, Y / 1800, 87) > 0.40 ? std::abs(x) : 1e9, trama(X / 1800 + 9, Y / 2600, 88) > 0.44 ? std::abs(y) : 1e9);
}
bool bosco_fitto(double X, double Y) { return trama(X / 260, Y / 260, 258) > 0.40; }
Versante versante(double X, double Y, double quota, double ripido) {      // le quote sono sopra la pianura: il limite del bosco, a 1.700–1.800 metri sul mare, sta un centinaio più in basso [S]
    if (quota < 4) return Versante::coltivo;
    if (ripido < 0.075 && quota < 620) {              // si ara dov'è piano per davvero, non in cima a un dosso
        const Rilievo& r = Rilievo::piave();
        double m = 0;
        for (const auto& [a, b] : {std::pair{220.0, 0.0}, {-220.0, 0.0}, {0.0, 220.0}, {0.0, -220.0}}) m = std::max(m, std::abs(r.quota(X + a, Y + b) - quota));
        if (m < 26) return Versante::coltivo;
    }
    const double n = trama(X / 210, Y / 210, 258), g = trama(X / 1300, Y / 1300, 259);
    if (ripido > 1.05 + 0.7 * (n - 0.5)) return Versante::roccia;
    if (quota > 2050 + 500 * (g - 0.5)) return ripido > 0.62 + 0.5 * (n - 0.5) ? Versante::roccia : n > 0.62 ? Versante::prato : Versante::ghiaione;
    if (quota > 1620 + 420 * (g - 0.5) + 120 * (n - 0.5)) return ripido > 0.85 ? Versante::ghiaione : Versante::prato;
    return n > 0.60 - 0.42 * std::min(1.0, ripido / 0.55) + 0.22 * (g - 0.5) ? Versante::bosco : Versante::prato;
}
Versante versante(double X, double Y) {
    const Rilievo& r = Rilievo::piave();
    const double q = r.quota(X, Y);
    return q < 4 ? Versante::coltivo : versante(X, Y, q, r.ripido(X, Y));
}

// Le fondamenta seguono l'angolo più basso; dov'è troppo ripido non si costruisce
static bool posa(Cosa& c) {
    double giu = 1e9, su = -1e9;
    for (int k = 0; k < 4; ++k) {
        const V3 q = c.pos + c.asse() * (k & 1 ? c.semi.x : -c.semi.x) + c.fianco() * (k & 2 ? c.semi.y : -c.semi.y);
        const double z = quota_vera(q.x, q.y);
        giu = std::min(giu, z), su = std::max(su, z);
    }
    c.pos.z = giu;
    return su - giu < 5.5;
}
double abeti(double X, double Y, double quota) { return std::clamp(liscio(380, 1050, quota) * 0.95 + 1.1 * (trama(X / 420, Y / 420, 266) - 0.5) * liscio(150, 500, quota), 0.0, 1.0); }

// --- cascinali
Cascina Cascina::in(int i, int j) {
    Cascina c;
    const double q = grana(i, j, 84);
    if (q <= 0.45) return c;
    const double X = 300 + 850.0 * i + 300 * (grana(i, j, 841) - 0.5), Y = 200 + 650.0 * j + 220 * (grana(i, j, 842) - 0.5);
    c.aia = {X, Y, 0};
    const Teatro::Qui t = Teatro::piave().qui(X, Y);
    if (t.fiume < 95 || t.strada < 60 || t.ferro < 60 || t.area >= 0 || t.campo >= 0 || (t.paese >= 0 && t.paese_d < 1.4) || versante(X, Y) != Versante::coltivo || strada_bianca(X, Y) < 48 || dal_campo(X, Y) < SGOMBRO) return c;
    c.c_e = true;
    const Appezzamento a = Appezzamento::in(X, Y);
    c.cx = a.cx, c.sx = a.sx;
    if (grana(i, j, 843) > 0.5) c.cx = -c.cx, c.sx = -c.sx;
    const double g = std::atan2(c.sx, c.cx), fr = std::abs(t.fronte);
    auto metti = [&](int n, double x, double y, double giro, V3 semi) {
        Cosa& o = c.case_[n];
        o.pos = {X + x * c.cx - y * c.sx, Y + x * c.sx + y * c.cx, 0}, o.prua = g + giro, o.semi = semi, o.seme = static_cast<std::uint32_t>(q * 65535) * 7u + static_cast<std::uint32_t>(n);
        o.foggia = n == 0 ? Cosa::Foggia::casa : n == 1 ? Cosa::Foggia::stalla : Cosa::Foggia::rustico;
        posa(o);
        o.tipo = fr < 900 || (fr < 2600 && grana(i * 3 + n, j, 844) < 0.70) ? Arredo::rudere : Arredo::casa;
    };
    metti(0, -6, 14.5, 0, {7.2 + 2.0 * grana(i, j, 845), 4.1, 2.9 + 0.5 * grana(i, j, 846)});       // la casa, a mezzogiorno
    metti(1, 19.5, 0.5, PI / 2, {8.6, 4.6, 2.7});                                                    // stalla e fienile
    metti(2, -20, -9, PI / 2 * (grana(i, j, 847) > 0.5), {3.4, 2.5, 1.25});                          // porcile, pollaio, forno
    return c;
}
double Cascina::distanza(double X, double Y) const {
    const double dx = X - aia.x, dy = Y - aia.y, a = std::abs(dx * cx + dy * sx) - 27, b = std::abs(-dx * sx + dy * cx) - 21;
    return std::max(a, b) > 0 ? std::hypot(std::max(a, 0.0), std::max(b, 0.0)) : std::max(a, b);
}
Cascina Cascina::presso(double X, double Y) {
    const int i = static_cast<int>(std::floor((X + 125) / 850)), j = static_cast<int>(std::floor((Y + 125) / 650));
    if (grana(i, j, 84) <= 0.45) return {};
    const double dx = X - (300 + 850.0 * i + 300 * (grana(i, j, 841) - 0.5)), dy = Y - (200 + 650.0 * j + 220 * (grana(i, j, 842) - 0.5));
    if (dx * dx + dy * dy > 40.0 * 40.0) return {};
    return in(i, j);
}

// --- paesi
Borgo::Borgo(const Teatro::Paese& q) : p(&q), seme(static_cast<std::uint32_t>(std::abs(q.x) + 3 * std::abs(q.y))) {
    const double g = 0.6 * grana(static_cast<int>(q.x), static_cast<int>(q.y), 201) - 0.3;
    cx = std::cos(g), sx = std::sin(g);
    // una volta sola per tutti i paesi
    static const std::vector<std::pair<int, int>> chiese = [] {
        std::vector<std::pair<int, int>> r;
        for (const auto& w : Teatro::piave().paesi) {
            r.push_back({0, 0});
            const Borgo b(w, 0, 0);
            Cosa c;
            for (const auto& [i, j] : {std::pair{0, 0}, {1, 0}, {0, 1}, {-1, 0}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}, {2, 0}, {0, 2}, {-2, 0}, {0, -2}})
                if (Borgo t(w, i, j); t.casa(i, j, 10, c) && t.casa(i, j, 11, c)) {
                    r.back() = {i, j};
                    break;
                }
        }
        return r;
    }();
    const auto& paesi = Teatro::piave().paesi;
    if (&q >= paesi.data() && &q < paesi.data() + paesi.size()) std::tie(iu, iv) = chiese[static_cast<std::size_t>(&q - paesi.data())];
}
Borgo::Borgo(const Teatro::Paese& q, int i, int j) : p(&q), seme(static_cast<std::uint32_t>(std::abs(q.x) + 3 * std::abs(q.y))), iu(i), iv(j) {
    const double g = 0.6 * grana(static_cast<int>(q.x), static_cast<int>(q.y), 201) - 0.3;
    cx = std::cos(g), sx = std::sin(g);
}
void Borgo::in_isolato(double X, double Y, double& su, double& sv) const {
    const double u = (X - p->x) * cx + (Y - p->y) * sx, v = -(X - p->x) * sx + (Y - p->y) * cx;
    su = u + 14 * std::sin(v / 95), sv = v + 11 * std::sin(u / 120);
}
namespace {
struct Rett { double u0, u1, v0, v1; bool lungo; };
Rett lotto_di(int n) {
    if (n < 8) {
        const double a = 6.5 + 11.375 * (n % 4);
        return {a, a + 11.375, n < 4 ? 5.7 : 29.3, n < 4 ? 14.3 : 37.9, true};
    }
    return {n == 8 ? 6.7 : 43.3, n == 8 ? 15.3 : 51.9, 15.6, 28.0, false};
}
double caso_lotto(int iu, int iv, int n, std::uint32_t seme) { return grana(iu * 11 + n, iv * 13 - 5 * n, seme + 1); }
}  // namespace
Borgo::Dove Borgo::dove(double X, double Y) const {
    Dove d;
    double su, sv;
    in_isolato(X, Y, su, sv);
    d.iu = static_cast<int>(std::floor(su / LU)), d.iv = static_cast<int>(std::floor(sv / LV));
    const double fu = su - d.iu * LU, fv = sv - d.iv * LV;
    if (fu < 6.5 || fv < 5.5) return d;
    if ((d.iu == iu && d.iv == iv) || grana(d.iu, d.iv, seme) > 0.90) {
        d.che = Che::piazza;
        return d;
    }
    d.che = Che::orto;
    int n = -1;
    if (fv < 14.5 || fv > 29.1) n = std::min(3, static_cast<int>((fu - 6.5) / 11.375)) + (fv > 20 ? 4 : 0);
    else if (fu < 15.5) n = 8;
    else if (fu > 43.1) n = 9;
    if (n < 0) return d;
    const Rett r = lotto_di(n);
    if (fu < r.u0 + 0.25 || fu > r.u1 - 0.25 || fv < r.v0 || fv > r.v1) return d;
    d.lotto = n, d.caso = caso_lotto(d.iu, d.iv, n, seme);
    d.lungo = r.lungo ? fu - (r.u0 + r.u1) / 2 : fv - (r.v0 + r.v1) / 2, d.di_lato = r.lungo ? fv - (r.v0 + r.v1) / 2 : fu - (r.u0 + r.u1) / 2, d.semi_lato = r.lungo ? (r.v1 - r.v0) / 2 : (r.u1 - r.u0) / 2;
    static thread_local struct { const Teatro::Paese* p = nullptr; int iu = 0, iv = 0, n = -1; Che che = Che::vuoto; } ultimo;   // la stessa casa per molti punti di fila
    if (ultimo.p != p || ultimo.iu != d.iu || ultimo.iv != d.iv || ultimo.n != n) {
        Cosa c;
        ultimo = {p, d.iu, d.iv, n, Che::vuoto};
        if (casa(d.iu, d.iv, n, c)) ultimo.che = c.tipo == Arredo::rudere ? Che::rudere : Che::casa;
    }
    d.che = ultimo.che;
    return d;
}
bool Borgo::casa(int a, int b, int n, Cosa& c) const {
    const bool centro = a == iu && b == iv;
    if (centro != (n >= 10) || (!centro && grana(a, b, seme) > 0.90)) return false;
    Rett r = n < 10 ? lotto_di(n) : n == 10 ? Rett{21.5, 44.5, 17, 28.4, true} : Rett{14.6, 19.6, 24.0, 29.0, true};
    const double k = n < 10 ? caso_lotto(a, b, n, seme) : 0.5;
    if (k < (n < 8 ? 0.09 : 0.45)) return false;
    // dal reticolo storto al mondo: due passate bastano e avanzano
    const double su = a * LU + (r.u0 + r.u1) / 2, sv = b * LV + (r.v0 + r.v1) / 2;
    double u = su, v = sv;
    for (int i = 0; i < 12; ++i) u = su - 14 * std::sin(v / 95), v = sv - 11 * std::sin(u / 120);
    const double X = p->x + u * cx - v * sx, Y = p->y + u * sx + v * cx;
    const Teatro::Qui q = Teatro::piave().qui(X, Y);
    if (n < 10 && !Campagna::in_paese(q, X, Y)) return false;
    if (q.fiume < 9 || q.ferro < 9 || (q.strada < 9.5 && !p->laguna) || q.campo >= 0 || (acqua_grande(q) && !p->laguna)) return false;
    const double g = std::atan2(sx, cx), storta = r.lungo ? std::atan(-11.0 / 120 * std::cos(u / 120)) : -std::atan(-14.0 / 95 * std::cos(v / 95));
    c = {};
    c.prua = g + storta + (r.lungo ? 0 : PI / 2), c.pos = {X, Y, 0}, c.seme = static_cast<std::uint32_t>(k * 65535) * 16u + static_cast<std::uint32_t>(n);
    const double piani = grana(a * 5 + n, b * 9 + 2, seme + 2), mezza = r.lungo ? (r.u1 - r.u0) / 2 : (r.v1 - r.v0) / 2, lato = r.lungo ? (r.v1 - r.v0) / 2 : (r.u1 - r.u0) / 2;
    c.semi = {mezza - 0.25, lato, piani < 0.30 ? 2.6 : piani < 0.82 ? 3.3 : 4.6};
    c.tipo = p->rovina && k < 0.85 ? Arredo::rudere : Arredo::casa;
    if (n == 10) c.semi = {11.5, 5.7, 5.0}, c.foggia = Cosa::Foggia::chiesa, c.tipo = p->rovina ? Arredo::rudere : Arredo::casa;
    if (n == 11) c.semi = {2.4, 2.4, p->rovina ? 5.5 + 4 * piani : 12.5 + 5.0 * piani}, c.tipo = Arredo::campanile, c.rotta = p->rovina ? 0.5 : 0.0;   // nelle rovine: mozzato dai cannoni
    return posa(c);
}

bool Campagna::in_paese(const Teatro::Qui& q, double X, double Y) { return q.paese >= 0 && q.paese_d < 0.86 + 0.45 * (trama(X / 170, Y / 170, 199) - 0.35); }

Quadro Campagna::genera(int i, int j, bool minuti) {
    const Teatro& te = Teatro::piave();
    Quadro r;
    const double x0 = i * LATO, y0 = j * LATO, x1 = x0 + LATO, y1 = y0 + LATO, xm = x0 + LATO / 2, ym = y0 + LATO / 2;
    auto dentro = [&](double X, double Y) { return X >= x0 && X < x1 && Y >= y0 && Y < y1; };
    const double campo = dal_campo(xm, ym);
    // --- case di paese
    for (const auto& p : te.paesi) {
        if (std::hypot(p.x - xm, p.y - ym) > p.raggio * 1.25 + LATO) continue;
        const Borgo b(p);
        double u0 = 1e18, u1 = -1e18, v0 = 1e18, v1 = -1e18;
        for (int k = 0; k < 4; ++k) {
            double su, sv;
            b.in_isolato(k & 1 ? x1 : x0, k & 2 ? y1 : y0, su, sv);
            u0 = std::min(u0, su), u1 = std::max(u1, su), v0 = std::min(v0, sv), v1 = std::max(v1, sv);
        }
        for (int iv = static_cast<int>(std::floor(v0 / Borgo::LV)) - 1; iv <= static_cast<int>(std::floor(v1 / Borgo::LV)) + 1; ++iv)
            for (int iu = static_cast<int>(std::floor(u0 / Borgo::LU)) - 1; iu <= static_cast<int>(std::floor(u1 / Borgo::LU)) + 1; ++iu)
                for (int n = 0; n < 12; ++n)
                    if (Cosa c; b.casa(iu, iv, n, c) && dentro(c.pos.x, c.pos.y)) r.case_.push_back(c);
    }
    // --- cascinali
    for (int b = static_cast<int>(std::floor((y0 - 200) / 650)); b <= static_cast<int>(std::floor((y1 + 450) / 650)); ++b)
        for (int a = static_cast<int>(std::floor((x0 - 200) / 850)); a <= static_cast<int>(std::floor((x1 + 550) / 850)); ++a) {
            if (std::abs(300 + 850.0 * a - xm) > 270 || std::abs(200 + 650.0 * b - ym) > 230) continue;
            if (const Cascina c = Cascina::in(a, b); c.c_e)
                for (const Cosa& o : c.case_) if (dentro(o.pos.x, o.pos.y)) r.case_.push_back(o);
        }
    // --- le malghe
    if (const double z = quota_vera(xm, ym); z > 650 && z < 1650 && grana(i, j, 291) < 0.06) {
        Cosa o;
        const double X = xm + 40 * (grana(i, j, 292) - 0.5), Y = ym + 40 * (grana(i, j, 293) - 0.5);
        o.pos = {X, Y, 0}, o.prua = PI * grana(i, j, 294), o.semi = {8.0 + 3 * grana(i, j, 295), 4.2, 1.7}, o.seme = static_cast<std::uint32_t>(grana(i, j, 296) * 65535), o.foggia = Cosa::Foggia::stalla;
        const Teatro::Qui q = te.qui(X, Y);
        o.tipo = std::abs(q.fronte) < 2600 ? Arredo::rudere : Arredo::casa;
        if (versante(X, Y) == Versante::prato && q.fiume > 40 && q.strada > 14 && q.ferro > 20 && q.campo < 0 && !in_paese(q, X, Y) && campo > SGOMBRO && posa(o) && quota_vera(X, Y) - o.pos.z < 1.6) r.case_.push_back(o);
    }
    auto pianta = [&](Verde t, double X, double Y, double raggio, double alta, double verso) {
        if (in_buca_di_linea(X, Y)) return;            // dov'è caduta una granata l'albero non c'è più
        r.piante.push_back({{X, Y, quota_vera(X, Y)}, raggio, alta, verso, t, static_cast<std::uint32_t>(caso_di(X, Y, 850) * 65535)});
    };
    // --- pioppi cipressini lungo le strade maestre, uno ogni undici metri per lato; al fronte, tronchi
    if (campo > SGOMBRO)
        for (const auto& l : te.strade)
            for (std::size_t k = 0; k + 1 < l.n.size(); ++k) {
                const auto &a = l.n[k], &b = l.n[k + 1];
                if (std::max(a.x, b.x) < x0 - 12 || std::min(a.x, b.x) > x1 + 12 || std::max(a.y, b.y) < y0 - 12 || std::min(a.y, b.y) > y1 + 12) continue;
                const double lungo = std::max(1e-6, b.s - a.s), ux = (b.x - a.x) / lungo, uy = (b.y - a.y) / lungo;
                for (double s = std::ceil(a.s / 11) * 11; s < b.s; s += 11)
                    for (double lato : {8.2, -8.2}) {
                        const double X = a.x + ux * (s - a.s) - uy * lato, Y = a.y + uy * (s - a.s) + ux * lato;
                        if (!dentro(X, Y)) continue;
                        const double h = caso_di(X, Y, 851), g = caso_di(X, Y, 852);
                        const Teatro::Qui q = te.qui(X, Y);
                        if (h < 0.10 || versante(X, Y) != Versante::coltivo || dal_campo(X, Y) < 340 || in_paese(q, X, Y) || q.fiume < 12 || q.strada < 7 || q.ferro < 6 || acqua_grande(q)) continue;
                        const double fr = std::abs(q.fronte);
                        if (fr < 2200 && g < 1.15 - fr / 2200) {
                            if (g < 0.75) pianta(Verde::tronco, X, Y, 0.28, 2.5 + 6.5 * h, 0);
                        } else pianta(Verde::pioppo, X, Y, 1.5 + 0.7 * g, 13 + 7 * h, 0);
                    }
            }
    if (!minuti) return r;
    // --- il resto: solo da vicino
    auto libera = [&](const Teatro::Qui& q, double X, double Y) {
        return !in_paese(q, X, Y) && q.fiume > 10 && q.strada > 12 && q.ferro > 5 && q.campo < 0 && !acqua_grande(q) && strada_bianca(X, Y) > 5 && versante(X, Y) == Versante::coltivo && (q.area < 100 || (!te.boschi[static_cast<std::size_t>(q.area - 100)].monte && !bosco_fitto(X, Y)));
    };
    auto cascina = [&](double X, double Y) { const Cascina c = Cascina::presso(X, Y); return c.c_e ? c.distanza(X, Y) : 1e9; };
    for (int by = static_cast<int>(std::floor(y0 / 900)); by <= static_cast<int>(std::floor((y1 - 1e-6) / 900)); ++by)
        for (int bx = static_cast<int>(std::floor(x0 / 900)); bx <= static_cast<int>(std::floor((x1 - 1e-6) / 900)); ++bx) {
            const double bx0 = std::max(x0, bx * 900.0), bx1 = std::min(x1, bx * 900.0 + 900), by0 = std::max(y0, by * 900.0), by1 = std::min(y1, by * 900.0 + 900);
            const Appezzamento m = Appezzamento::in((bx0 + bx1) / 2, (by0 + by1) / 2);
            const double g = std::atan2(m.sx, m.cx);
            double u0 = 1e18, u1 = -1e18, v0 = 1e18, v1 = -1e18;
            for (int k = 0; k < 4; ++k) {
                const double X = k & 1 ? bx1 : bx0, Y = k & 2 ? by1 : by0, u = X * m.cx + Y * m.sx, v = -X * m.sx + Y * m.cx;
                u0 = std::min(u0, u), u1 = std::max(u1, u), v0 = std::min(v0, v), v1 = std::max(v1, v);
            }
            auto qui = [&](double X, double Y) { return X >= bx0 && X < bx1 && Y >= by0 && Y < by1; };
            auto confine = [&](double u, double v, bool lungo) {
                const double X = u * m.cx - v * m.sx, Y = u * m.sx + v * m.cx;
                if (!qui(X, Y)) return;
                const double h = caso_di(X, Y, 853), w = caso_di(X, Y, 854), dx = lungo ? -m.sx : m.cx, dy = lungo ? m.cx : m.sx;
                if (h > 0.90 || std::max(Appezzamento::in(X + 2 * dx, Y + 2 * dy).k, Appezzamento::in(X - 2 * dx, Y - 2 * dy).k) <= 0.25) return;
                const Teatro::Qui q = te.qui(X, Y);
                if (!libera(q, X, Y) || cascina(X, Y) < 4) return;
                const double fr = std::abs(q.fronte), verso = g + (lungo ? 0 : PI / 2);
                if (fr < 1800 && w < 0.85 - fr / 2200) {         // battuto dai cannoni: resta poco
                    if (h < 0.14) pianta(Verde::tronco, X, Y, 0.20, 1.5 + 14 * h, 0);
                    return;
                }
                if (h < 0.20 && campo > 380) pianta(Verde::gelso, X, Y, 1.7 + 0.9 * w, 3.8 + 1.8 * w, 0);
                else if (h < 0.25 && campo > SGOMBRO) pianta(Verde::bosco, X, Y, 2.6 + 1.4 * w, 9 + 5 * w, 0);
                else pianta(Verde::siepe, X, Y, 2.9, 1.3 + 1.2 * w, verso);
            };
            for (double v = std::ceil(v0 / m.lv) * m.lv; v <= v1; v += m.lv)
                for (double u = std::ceil(u0 / 5) * 5; u <= u1; u += 5) confine(u, v, true);
            for (double u = std::ceil(u0 / m.lu) * m.lu; u <= u1; u += m.lu)
                for (double v = std::ceil(v0 / 5) * 5; v <= v1; v += 5) confine(u, v, false);
            // viti maritate agli aceri, filari ogni nove metri
            for (double v = std::ceil(v0 / 9) * 9; v <= v1; v += 9)
                for (double u = std::ceil(u0 / 7) * 7; u <= u1; u += 7) {
                    const double X = u * m.cx - v * m.sx, Y = u * m.sx + v * m.cx;
                    if (!qui(X, Y)) continue;
                    const Appezzamento a = Appezzamento::in(X, Y);
                    if (a.k >= 0.30 || a.bordo() < 4) continue;
                    const Teatro::Qui q = te.qui(X, Y);
                    const double w = caso_di(X, Y, 855);
                    if (!libera(q, X, Y) || cascina(X, Y) < 4 || w < 0.05 + 0.6 * liscio(1800, 500, std::abs(q.fronte))) continue;
                    pianta(Verde::vite, X, Y, 3.6, 2.1 + 0.6 * w, g);
                }
        }
    // il bosco dei colli: un albero per ogni chioma dipinta
    const Teatro::Qui qm = te.qui(xm, ym);
    const auto alta = [](double X, double Y) { return quota_vera(X, Y) >= 4; };
    if (alta(xm, ym) || alta(x0, y0) || alta(x1, y1) || alta(x0, y1) || alta(x1, y0) || qm.area >= 100 || te.qui(x0, y0).area >= 100 || te.qui(x1, y1).area >= 100 || te.qui(x0, y1).area >= 100 || te.qui(x1, y0).area >= 100)
        for (int b = static_cast<int>(std::floor(y0 / 6.5)) - 1; b <= static_cast<int>(std::floor(y1 / 6.5)); ++b)
            for (int a = static_cast<int>(std::floor(x0 / 6.5)) - 1; a <= static_cast<int>(std::floor(x1 / 6.5)); ++a) {
                const double X = (a + 0.2 + 0.6 * grana(a, b, 262)) * 6.5, Y = (b + 0.2 + 0.6 * grana(a, b, 263)) * 6.5;
                if (!dentro(X, Y)) continue;
                const Versante ve = versante(X, Y);
                if (ve != Versante::bosco && (ve != Versante::coltivo || !bosco_fitto(X, Y))) continue;
                const Teatro::Qui q = te.qui(X, Y);
                if ((q.area < 100 && ve != Versante::bosco) || q.fiume < 6 || q.strada < 8 || q.ferro < 6 || q.campo >= 0 || in_paese(q, X, Y) || dal_campo(X, Y) < 420) continue;   // attorno a un campo si taglia
                if (const auto* s = q.area < 100 ? nullptr : &te.boschi[static_cast<std::size_t>(q.area - 100)]; s && (s->colle > 300 && s->nome == "MONTELLO" && std::abs(std::remainder(X + 0.12 * Y, 610)) < 6)) continue;
                const double w = grana(a, b, 264), fr = std::abs(q.fronte);
                if (fr < 1500 && w < 0.8 - fr / 2000) {
                    if (w > 0.35) pianta(Verde::tronco, X, Y, 0.22, 2 + 7 * grana(a, b, 265), 0);
                } else if (grana(a, b, 267) < abeti(X, Y, quota_vera(X, Y))) pianta(Verde::abete, X, Y, 2.3 + 1.1 * grana(a, b, 261), 13 + 9 * w, 0);
                else pianta(Verde::bosco, X, Y, 2.7 + 1.9 * grana(a, b, 261), 8 + 5 * w, 0);
            }
    // i pascoli: abeti da soli, macchie di mugo in alto, e qualche malga di sassi dov'è in piano
    if (alta(xm, ym) || alta(x0, y0) || alta(x1, y1) || alta(x0, y1) || alta(x1, y0)) {
        for (int b = static_cast<int>(std::floor(y0 / 23)); b <= static_cast<int>(std::floor(y1 / 23)); ++b)
            for (int a = static_cast<int>(std::floor(x0 / 23)); a <= static_cast<int>(std::floor(x1 / 23)); ++a) {
                const double w = grana(a, b, 281), X = (a + grana(a, b, 282)) * 23, Y = (b + grana(a, b, 283)) * 23, z = quota_vera(X, Y);
                if (z < 300 || !dentro(X, Y) || w > 0.05 + 0.40 * liscio(0.42, 0.62, trama(X / 160, Y / 160, 284)) || versante(X, Y) != Versante::prato) continue;
                const Teatro::Qui q = te.qui(X, Y);
                if (q.strada < 8 || q.ferro < 6 || q.fiume < 8 || q.campo >= 0 || in_paese(q, X, Y) || dal_campo(X, Y) < 420) continue;
                const double h = grana(a, b, 285);
                if (std::abs(q.fronte) < 1500) { if (h < 0.5) pianta(Verde::tronco, X, Y, 0.18, 1.5 + 5 * h, 0); }
                else if (z > 1450) pianta(Verde::salice, X, Y, 1.0 + 1.3 * h, 0.8 + 1.1 * h, 0);
                else pianta(Verde::abete, X, Y, 1.6 + 1.5 * h, 6 + 11 * h, 0);
            }
    }
    // salici e ontani: sulle isole del greto e sulle rive
    if (qm.fiume < 190)
        for (int b = static_cast<int>(std::floor(y0 / 9)); b <= static_cast<int>(std::floor(y1 / 9)); ++b)
            for (int a = static_cast<int>(std::floor(x0 / 9)); a <= static_cast<int>(std::floor(x1 / 9)); ++a) {
                const double w = grana(a, b, 271), X = (a + grana(a, b, 272)) * 9, Y = (b + grana(a, b, 273)) * 9;
                if (w < 0.45 || !dentro(X, Y)) continue;
                const Teatro::Qui q = te.qui(X, Y);
                if (q.strada < 9 || q.ferro < 6 || acqua_grande(q) || in_paese(q, X, Y) || q.fiume > 60) continue;
                const double riva = Teatro::riva(q, X, Y);
                const bool isola = riva < -5 && q.intreccio >= 0.25 && Teatro::canale(q) > 1.5 && trama(X / 210, Y / 120, 74) + 0.10 * liscio(900, 300, std::abs(q.asse)) * (q.largo > 850 ? 1.0 : 0.0) > 0.64;
                if (isola || (riva > 2.5 && riva < 12 && w > 0.62)) pianta(Verde::salice, X, Y, 1.4 + 1.6 * w, 2.4 + 3.2 * grana(a, b, 274), 0);
            }
    return r;
}

Quadro& Campagna::in(int i, int j) {
    const auto e = q_.find(chiave(i, j));
    return e != q_.end() ? e->second : q_.emplace(chiave(i, j), genera(i, j)).first->second;
}
void Campagna::ritocca(V3 p, const std::function<void(Quadro&)>& f) {
    for (int j = quadro(p.y - 30); j <= quadro(p.y + 30); ++j)
        for (int i = quadro(p.x - 30); i <= quadro(p.x + 30); ++i) f(in(i, j));
}
const Quadro* Campagna::pronto(int i, int j) const {
    const auto e = q_.find(chiave(i, j));
    return e == q_.end() ? nullptr : &e->second;
}
void Campagna::sgombra(V3 a, V3 b, double r) {
    const V3 d{b.x - a.x, b.y - a.y, 0};
    const double l2 = std::max(1e-9, d.x * d.x + d.y * d.y);
    auto preso = [&](V3 p, double raggio) {
        const double t = std::clamp(((p.x - a.x) * d.x + (p.y - a.y) * d.y) / l2, 0.0, 1.0);
        return std::hypot(p.x - a.x - d.x * t, p.y - a.y - d.y * t) < r + raggio;
    };
    for (int j = quadro(std::min(a.y, b.y) - r - 14); j <= quadro(std::max(a.y, b.y) + r + 14); ++j)
        for (int i = quadro(std::min(a.x, b.x) - r - 14); i <= quadro(std::max(a.x, b.x) + r + 14); ++i) {
            Quadro& q = in(i, j);
            std::erase_if(q.piante, [&](const Pianta& p) { return preso(p.p, p.r); });
            std::erase_if(q.case_, [&](const Cosa& c) { return preso(c.pos, std::hypot(c.semi.x, c.semi.y)); });
        }
}

void ostacoli(const Pianta& p, std::vector<Ostacolo>& r) {   // [S] tronchi e rami, dalla resistenza a flessione del legno verde
    auto box = [&](double z, V3 semi, double tenuta, double duro) {
        Ostacolo o;
        o.s.c = p.p + V3{0, 0, z}, o.s.semi = semi, o.tenuta = tenuta, o.duro = duro;
        const double c = std::cos(p.verso), s = std::sin(p.verso);
        o.s.a = {V3{c, s, 0}, V3{-s, c, 0}, V3{0, 0, 1}};
        r.push_back(o);
    };
    switch (p.tipo) {
        case Verde::pioppo: box(p.h * 0.45, {0.22, 0.22, p.h * 0.45}, 4.5e4, 1), box(p.h * 0.56, {p.r * 0.8, p.r * 0.8, p.h * 0.40}, 3.0e3, 0.25); break;
        case Verde::tronco: box(p.h / 2, {p.r, p.r, p.h / 2}, 3.5e4, 1); break;
        case Verde::bosco: box(p.h * 0.35, {0.18, 0.18, p.h * 0.35}, 3.5e4, 1), box(p.h * 0.66, {p.r * 0.75, p.r * 0.75, p.h * 0.27}, 3.0e3, 0.25); break;
        case Verde::abete: box(p.h * 0.45, {0.20, 0.20, p.h * 0.45}, 4.0e4, 1), box(p.h * 0.45, {p.r * 0.6, p.r * 0.6, p.h * 0.33}, 2.8e3, 0.25); break;
        case Verde::gelso: box(p.h * 0.3, {0.16, 0.16, p.h * 0.3}, 2.4e4, 1), box(p.h * 0.65, {p.r * 0.75, p.r * 0.75, p.h * 0.28}, 2.4e3, 0.25); break;
        case Verde::salice: box(p.h * 0.5, {p.r * 0.7, p.r * 0.7, p.h * 0.42}, 2.0e3, 0.2); break;
        case Verde::siepe: box(p.h / 2, {p.r, 0.7, p.h / 2}, 1.8e3, 0.2); break;
        case Verde::abbattuta: box(p.h * 0.35, {p.r, p.h * 0.4, p.h * 0.35}, 6.0e3, 0.35); break;
        case Verde::vite: break;   // il terreno a vigna le conta già sotto le ruote (nucleo/suolo.cpp)
    }
}

}  // namespace kots
