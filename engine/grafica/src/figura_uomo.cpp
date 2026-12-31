// Un uomo, dal cranio alle suole: ogni membro è un manicotto che segue le ossa. Coordinate di disegno: u lungo il membro (m), v attorno (rad, 0 davanti).

#include "nucleo/anatomia.hpp"
#include "grafica/figura.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
V3 mix(V3 a, V3 b, double t) { return a + (b - a) * t; }
V3 orto(V3 v, V3 asse) { return v - asse * punto(v, asse); }

enum Linea : int { L_BUSTO = 200, L_BRACCIO, L_BRACCIO_D, L_GAMBA, L_GAMBA_D, L_TESTA, L_ELMO, L_ARMA, L_CARICO };

struct Anello {
    V3 c, x, y;                    // centro, davanti, sinistra
    double a, b, u;                // semiassi, posto lungo il membro
};

struct Sarto {
    Figura& f;
    const Uomo& u;
    int d;                         // dettaglio
    double k;
    std::int16_t chi;
    bool con_testa = true;

    void tri(int a, int b, int c, Membro m, Stoffa s, int linea) {
        Triangolo t;
        t.v[0] = a, t.v[1] = b, t.v[2] = c, t.parte = static_cast<std::int16_t>(m), t.stoffa = static_cast<std::uint8_t>(s), t.chi = chi, t.contorno = static_cast<std::int16_t>(linea);
        f.t.push_back(t);
    }
    // griglia già posata: normali dalle differenze, coordinate di disegno a scelta
    template <class P, class C>
    void rete(int nu, int nv, Membro m, Stoffa s, int linea, const P& p, const C& c, bool chiusa = false, bool rovescia = false) {
        const int base = static_cast<int>(f.pos.size());
        std::vector<V3> q(static_cast<std::size_t>((nu + 1) * (nv + 1)));
        for (int j = 0; j <= nv; ++j)
            for (int i = 0; i <= nu; ++i) q[S(j * (nu + 1) + i)] = p(static_cast<double>(i) / nu, static_cast<double>(j) / nv);
        auto in = [&](int i, int j) {
            if (chiusa) i = i < 0 ? i + nu : i > nu ? i - nu : i;
            return q[S(std::clamp(j, 0, nv) * (nu + 1) + std::clamp(i, 0, nu))];
        };
        for (int j = 0; j <= nv; ++j)
            for (int i = 0; i <= nu; ++i) {
                V3 n = vett(in(i + 1, j) - in(i - 1, j), in(i, j + 1) - in(i, j - 1));
                if (norma(n) < 1e-12) n = j * 2 < nv ? vett(in(nu / 4, 1) - in(0, 1), in(nu / 2, 1) - in(0, 1)) : vett(in(nu / 4, nv - 1) - in(0, nv - 1), in(nu / 2, nv - 1) - in(0, nv - 1));
                f.pos.push_back({in(i, j) - f.origine, unita(n) * (rovescia ? -1.0 : 1.0)});
                f.can.push_back({c(static_cast<double>(i) / nu, static_cast<double>(j) / nv), {}});
            }
        for (int j = 0; j < nv; ++j)
            for (int i = 0; i < nu; ++i) {
                const int a = base + j * (nu + 1) + i, b = a + 1, e = a + nu + 1, g = e + 1;
                tri(a, b, g, m, s, linea), tri(a, g, e, m, s, linea);
            }
    }
    void manicotto(const std::vector<Anello>& r, int lati, Membro m, Stoffa s, int linea, bool tappo0 = false, bool tappo1 = false, double quadro = 2.0) {
        std::vector<Anello> a;
        if (tappo0) a.push_back(r.front()), a.back().a = a.back().b = 1e-4;
        a.insert(a.end(), r.begin(), r.end());
        if (tappo1) a.push_back(r.back()), a.back().a = a.back().b = 1e-4;
        const int nv = static_cast<int>(a.size()) - 1;
        rete(lati, nv, m, s, linea, [&](double x, double y) {
            const auto& q = a[S(static_cast<int>(std::lround(y * nv)))];
            const double g = 2 * PI * x - PI, c = std::cos(g), e = std::sin(g), w = quadro == 2.0 ? 1.0 : std::pow(std::pow(std::abs(c), quadro) + std::pow(std::abs(e), quadro), -1 / quadro);
            return q.c + q.x * (q.a * c * w) + q.y * (q.b * e * w);
        }, [&](double x, double y) { return V3{a[S(static_cast<int>(std::lround(y * nv)))].u, 2 * PI * x - PI, 0}; }, true);
    }
    void scatola(V3 c, V3 x, V3 y, V3 z, V3 s, Membro m, Stoffa st, int linea) {   // disegno: posizione dentro la scatola, in metri
        const V3 e[3]{x * s.x, y * s.y, z * s.z}, h[3]{{s.x, 0, 0}, {0, s.y, 0}, {0, 0, s.z}};
        for (int i = 0; i < 3; ++i)
            for (int g : {1, -1}) {
                const V3 n = e[i] * g, a = e[(i + 1) % 3], b = e[(i + 2) % 3] * g, cn = h[i] * g, ca = h[(i + 1) % 3], cb = h[(i + 2) % 3] * g;
                rete(1, 1, m, st, linea, [&](double p, double q) { return c + n + a * (2 * p - 1) + b * (2 * q - 1); }, [&](double p, double q) { return cn + ca * (2 * p - 1) + cb * (2 * q - 1); });
            }
    }
    void tubo(V3 a, V3 b, double ra, double rb, int n, Membro m, Stoffa s, int linea, bool tappi = true) {
        const V3 z = unita(b - a), x = unita(std::abs(z.z) > 0.9 ? orto({1, 0, 0}, z) : orto({0, 0, 1}, z)), y = vett(z, x);
        manicotto({{a, x, y, ra, ra, 0}, {b, x, y, rb, rb, norma(b - a)}}, n, m, s, linea, tappi, tappi);
    }

    // Due ossa e una piega: gli anelli attorno allo snodo girano a metà, così il panno non si strozza
    std::vector<Anello> arto(V3 A, V3 B, V3 C, V3 davanti, const std::vector<std::array<double, 3>>& su, const std::vector<std::array<double, 3>>& giu) const {
        const V3 d1 = unita(B - A), d2 = unita(C - B);
        const double c = punto(d1, d2), piegato = liscio(0.02, 0.20, 1 - c);
        const V3 f1 = unita(orto(d2, d1) * piegato + orto(davanti, d1) * (0.15 + (1 - piegato))), f2 = unita(orto(-d1, d2) * piegato + orto(davanti, d2) * (0.15 + (1 - piegato)));
        const double l1 = norma(B - A), l2 = norma(C - B);
        std::vector<Anello> r;
        for (const auto& [t, a, b] : su) {
            const double m = 0.5 * liscio(0.80, 1.0, t);
            const V3 z = unita(mix(d1, d2, m)), x = unita(orto(mix(f1, f2, m), z));
            r.push_back({A + d1 * (l1 * t), x, vett(z, x), a * k, b * k, l1 * t});
        }
        for (const auto& [t, a, b] : giu) {
            const double m = 0.5 + 0.5 * liscio(0.0, 0.20, t);
            const V3 z = unita(mix(d1, d2, m)), x = unita(orto(mix(f1, f2, m), z));
            r.push_back({B + d2 * (l2 * t), x, vett(z, x), a * k, b * k, l1 + l2 * t});
        }
        return r;
    }

    // Un arto perduto finisce lì: il panno strappato, e sotto il moncone. Niente di più [S]
    void moncone(std::vector<Anello>& r, double a_, int lati, Membro m, int linea) {
        std::size_t n = 0;
        while (n < r.size() && r[n].u < a_) ++n;
        if (n == 0 || n >= r.size()) return;
        const Anello &p = r[n - 1], &q = r[n];
        const double w = (a_ - p.u) / std::max(1e-6, q.u - p.u);
        Anello o{mix(p.c, q.c, w), p.x, p.y, misto(p.a, q.a, w), misto(p.b, q.b, w), a_};
        const V3 z = unita(q.c - p.c);
        r.resize(n), r.push_back(o);
        Anello b = o, c = o;
        b.a *= 0.88, b.b *= 0.88, c.a *= 0.62, c.b *= 0.62, c.c += z * (0.022 * k), b.c += z * (0.006 * k);
        manicotto({b, c}, lati, m, Stoffa::sangue, linea, false, true);
    }
    bool manca(Membro m, int l) const { return ferite_viste >= 2 && u.corpo.persi && perduto(u.corpo, m, l ? -1 : 1); }

    void uomo() {
        const Posa& p = u.posa;
        const bool it = italiana(u.divisa), vola = u.divisa == Divisa::pilota_it || u.divisa == Divisa::pilota_au;
        const int nb = d == 0 ? 16 : d == 1 ? 10 : 6, na = d == 0 ? 11 : d == 1 ? 7 : 5;
        const V3 B = p.s[BACINO], P = p.s[PETTO], T = p.s[TESTA];
        const V3 xb = p.bacino.ruota({1, 0, 0}), yb = p.bacino.ruota({0, 1, 0}), zb = p.bacino.ruota({0, 0, 1}), xp = p.petto.ruota({1, 0, 0}), yp = p.petto.ruota({0, 1, 0}), zp = p.petto.ruota({0, 0, 1});
        // ---- busto: il bacino e il petto sono due sistemi, la schiena passa dall'uno all'altro
        {
            const V3 cosce = unita(unita(p.s[GINOCCHIO] - p.s[ANCA]) + unita(p.s[GINOCCHIO_D] - p.s[ANCA_D]) + zb * -0.02);
            const double H = norma(P - B) / k;
            std::vector<std::array<double, 3>> q;
            if (vola) q = {{-0.23, 0.172, 0.226}, {-0.10, 0.154, 0.204}, {0.0, 0.140, 0.186}, {0.11, 0.130, 0.172}, {0.22, 0.135, 0.184}, {0.34, 0.143, 0.200}, {0.43, 0.131, 0.202}, {0.475, 0.114, 0.186}, {0.50, 0.096, 0.148}, {0.522, 0.082, 0.104}, {0.545, 0.076, 0.080}, {0.575, 0.078, 0.080}};
            else q = {{-0.20, 0.156, 0.210}, {-0.10, 0.143, 0.196}, {0.0, 0.129, 0.178}, {0.075, 0.113, 0.160}, {0.10, 0.108, 0.155}, {0.13, 0.114, 0.162}, {0.23, 0.121, 0.172}, {0.34, 0.127, 0.187}, {0.42, 0.117, 0.192}, {0.465, 0.101, 0.180}, {0.490, 0.086, 0.146}, {0.510, 0.069, 0.100}, {0.53, 0.060, 0.064}, {0.572, 0.059, 0.060}};
            std::vector<Anello> r;
            for (const auto& [h, a, b] : q) {
                if (d == 2 && (h == 0.10 || h == 0.13 || h == 0.510)) continue;
                const double t = liscio(0.0, 0.36, h);
                V3 z = unita(mix(zb, zp, t)), x = unita(orto(mix(xb, xp, t), z)), c = h <= 0 ? B + zb * (h * k) : h < H ? mix(B, P, h / H) + (zb - zp) * (0.10 * k * (h / H) * (1 - h / H)) : P + zp * ((h - H) * k);
                if (h < 0) {   // la falda segue le cosce
                    const V3 g = unita(mix(-zb, cosce, 0.72));
                    c = B + g * (-h * k), z = -g, x = unita(orto(xb, z));
                    if (norma(orto(xb, z)) < 0.2) x = unita(orto(zb, z));
                }
                r.push_back({c, x, vett(z, x), a * k, b * k, h});
            }
            manicotto(r, nb, Membro::torace, Stoffa::giubba, L_BUSTO, false, true, 2.35);
            if (d < 2 && (u.divisa == Divisa::fante_it || u.divisa == Divisa::artigliere_it))   // rotolini di spalla
                for (int l = 0; l < 2; ++l) {
                    const V3 s = p.s[S(SPALLA + l)] + zp * (0.052 * k) + yp * ((l ? -1 : 1) * -0.012 * k);
                    tubo(s - xp * (0.055 * k), s + xp * (0.050 * k), 0.016 * k, 0.016 * k, 6, Membro::torace, Stoffa::spallina, L_BUSTO);
                }
        }
        // ---- braccia e mani
        for (int l = 0; l < 2; ++l) {
            const double seg = l == 0 ? 1 : -1;
            const V3 A = p.s[S(SPALLA + l)], E = p.s[S(GOMITO + l)], W = p.s[S(POLSO + l)];
            const double g = vola ? 1.18 : 1.0;
            std::vector<std::array<double, 3>> su{{-0.20, 0.018, 0.017}, {-0.17, 0.036 * g, 0.033 * g}, {-0.11, 0.053 * g, 0.048 * g}, {-0.03, 0.064 * g, 0.057 * g}, {0.06, 0.067 * g, 0.060 * g}, {0.28, 0.062 * g, 0.056 * g}, {0.62, 0.054 * g, 0.051 * g}, {0.92, 0.052 * g, 0.049 * g}}, giu{{0.08, 0.052 * g, 0.049 * g}, {0.35, 0.051 * g, 0.048 * g}, {0.70, 0.043 * g, 0.042 * g}, {0.94, 0.040 * g, 0.039 * g}};
            if (d == 2) su = {{-0.12, 0.040, 0.038}, {0.0, 0.058, 0.055}, {0.90, 0.052, 0.050}}, giu = {{0.95, 0.042, 0.040}};
            auto manica = arto(A, E, W, xp, su, giu);
            const double l1 = norma(E - A), l2 = norma(W - E);
            if (manca(Membro::braccio, l)) moncone(manica, 0.42 * l1, na, Membro::braccio, L_BRACCIO + l);
            else if (manca(Membro::avambraccio, l)) moncone(manica, l1 + 0.30 * l2, na, Membro::avambraccio, L_BRACCIO + l);
            else if (manca(Membro::mano, l)) moncone(manica, l1 + 0.90 * l2, na, Membro::mano, L_BRACCIO + l);
            manicotto(manica, na, l ? Membro::avambraccio : Membro::braccio, Stoffa::manica, L_BRACCIO + l, true, true);   // spalla tonda e chiusa: a braccio alzato si vede da dietro
            if (!manca(Membro::mano, l)) mano(W, unita(W - E), l, seg);
        }
        // ---- gambe
        for (int l = 0; l < 2; ++l) {
            const V3 A = p.s[S(ANCA + l)], G = p.s[S(GINOCCHIO + l)], C = p.s[S(CAVIGLIA + l)], Q = p.s[S(PUNTA + l)];
            const V3 av = unita(orto(Q - C, unita(C - G)) + xb * 0.05);
            const int li = L_GAMBA + l;
            std::vector<std::array<double, 3>> su{{-0.06, 0.070, 0.070}, {0.06, 0.092, 0.088}, {0.35, 0.094, 0.088}, {0.70, 0.084, 0.080}, {0.93, 0.069, 0.067}}, giu{{0.07, 0.066, 0.064}, {0.16, 0.058, 0.057}, {0.20, 0.050, 0.050}};
            if (d == 2) su = {{0.0, 0.088, 0.085}, {0.92, 0.068, 0.066}}, giu = {{0.18, 0.054, 0.053}};
            // davanti è dalla parte del ginocchio: l'arto piega all'indietro
            auto calzone = arto(A, G, C, -av, su, giu);
            const bool senza_coscia = manca(Membro::coscia, l), senza_gamba = manca(Membro::gamba, l), senza_piede = manca(Membro::piede, l);
            if (senza_coscia) moncone(calzone, 0.45 * norma(G - A), na, Membro::coscia, li);
            manicotto(calzone, na + 1, l ? Membro::gamba : Membro::coscia, Stoffa::calzoni, li, true, true);
            if (!senza_coscia) {   // fasce mollettiere, o gambali per chi guida e chi vola
                const V3 z = unita(C - G), x = unita(orto(av, z)), y = vett(z, x);
                const double L = norma(C - G);
                std::vector<Anello> r;
                for (const auto& [t, a, dietro] : std::vector<std::array<double, 3>>{{0.12, 0.054, 0.0}, {0.30, 0.059, 0.010}, {0.50, 0.055, 0.008}, {0.75, 0.044, 0.002}, {0.98, 0.041, 0.0}})
                    if (d < 2 || t == 0.12 || t == 0.30 || t == 0.98) r.push_back({G + z * (L * t) - x * (dietro * k), x, y, a * k, a * 0.94 * k, L * t});
                if (senza_gamba) moncone(r, 0.36 * L, na, Membro::gamba, li);
                else if (senza_piede) moncone(r, 0.90 * L, na, Membro::piede, li);
                const bool cuoio = vola || u.divisa == Divisa::autiere_it;
                manicotto(r, na, l ? Membro::gamba : Membro::coscia, cuoio ? Stoffa::gambali : Stoffa::fasce, li, true, false);
            }
            if (!senza_piede) {   // scarpone
                const V3 z = unita(Q - C - unita(C - G) * (0.085 * k * 0.62)), su_ = unita(orto(G - C, z)), y = vett(su_, z);
                const V3 suola = C - su_ * (0.085 * k);
                std::vector<Anello> r;
                for (const auto& [t, alto, largo] : std::vector<std::array<double, 3>>{{-0.072, 0.030, 0.022}, {-0.058, 0.044, 0.034}, {-0.01, 0.062, 0.038}, {0.045, 0.056, 0.038}, {0.10, 0.042, 0.044}, {0.155, 0.035, 0.047}, {0.190, 0.032, 0.045}, {0.212, 0.026, 0.036}, {0.222, 0.016, 0.022}})
                    if (d == 0 || t == -0.058 || t == 0.045 || t == 0.155 || t == 0.212) r.push_back({suola + z * (t * k) + su_ * (alto * k), su_, y, alto * k, largo * k, t});
                manicotto(r, d == 0 ? 10 : 6, Membro::piede, Stoffa::scarpa, li, true, true, 2.6);
            }
        }
        if (u.fare == Fare::portato) {      // la barella: due stanghe di frassino, la tela, i quattro piedini
            const V3 x{std::cos(u.prua), std::sin(u.prua), 0}, y{-x.y, x.x, 0}, z{0, 0, 1}, o = u.pos;
            for (int l : {1, -1}) {
                tubo(o - x * 1.20 + y * (0.27 * l), o + x * 1.20 + y * (0.27 * l), 0.019, 0.019, d == 0 ? 8 : 5, Membro::nessuno, Stoffa::fucile_legno, L_ARMA);
                if (d < 2) for (double w : {-0.80, 0.80}) tubo(o + x * w + y * (0.27 * l), o + x * w + y * (0.27 * l) - z * 0.11, 0.012, 0.012, 5, Membro::nessuno, Stoffa::fucile_ferro, L_ARMA);
            }
            rete(8, 6, Membro::nessuno, Stoffa::barella, L_ARMA, [&](double a, double b) { return o + x * (1.84 * a - 0.92) + y * (0.54 * b - 0.27) - z * (0.055 * std::sin(PI * b)); }, [&](double a, double b) { return V3{a, b, 0}; });
        }
        if (con_testa) testa(p, T, P, zp, it, vola);
        carico(p, B, P, xb, yb, zb, xp, yp, zp, it, vola);
        if (p.fucile && u.ha_fucile) fucile(p.arma_p, unita(p.arma_dir), unita(orto(p.arma_su, unita(p.arma_dir))), it);
        if (u.in_mano == 3 && d < 2) {
            const V3 m = (p.s[POLSO] + p.s[POLSO_D]) * 0.5, z = p.testa.ruota({1, 0, 0}), y = p.testa.ruota({0, 1, 0});
            if (norma(m - T) < 0.28)
                for (int s : {1, -1}) tubo(T + z * (0.095 * k) + y * (s * 0.032) + p.testa.ruota({0, 0, 0.018}), T + z * (0.20 * k) + y * (s * 0.040) + p.testa.ruota({0, 0, 0.018}), 0.017, 0.025, 8, Membro::testa, Stoffa::binocolo, L_ARMA);
        }
    }

    void mano(V3 W, V3 z, int l, double seg) {
        const Posa& p = u.posa;
        const V3 altra = p.s[S(POLSO + (1 - l))];
        V3 palmo = orto(altra - W, z);   // i palmi si guardano
        if (norma(palmo) < 0.02) palmo = orto(p.petto.ruota({0.2, -seg, -0.2}), z);
        const int come = l == 0 ? u.gesto : 0;
        if (come == 1) palmo = orto(p.petto.ruota({1, 0.25 * seg, 0}), z);       // chi saluta mostra il palmo
        palmo = unita(palmo);
        const V3 lat = vett(z, palmo);
        const Membro m = Membro::mano;
        const int li = L_BRACCIO + l;
        const V3 o = W - z * (0.012 * k);
        std::vector<Anello> r{{o, palmo, lat, 0.024 * k, 0.029 * k, 0}, {o + z * (0.035 * k), palmo, lat, 0.018 * k, 0.041 * k, 0.035}, {o + z * (0.072 * k) + palmo * (0.004 * k), palmo, lat, 0.017 * k, 0.043 * k, 0.072}, {o + z * (0.098 * k) + palmo * (0.018 * k), unita(palmo - z * 0.5), lat, 0.014 * k, 0.040 * k, 0.105}, {o + z * (0.105 * k) + palmo * (0.042 * k), unita(palmo * 0.3 - z), lat, 0.011 * k, 0.034 * k, 0.135}};
        if (come == 1) r[3] = {o + z * (0.125 * k) + palmo * (0.005 * k), palmo, lat, 0.012 * k, 0.041 * k, 0.105}, r[4] = {o + z * (0.182 * k) + palmo * (0.010 * k), palmo, lat, 0.008 * k, 0.028 * k, 0.135};
        if (come >= 2) r[3] = {o + z * (0.100 * k) + palmo * (0.022 * k), unita(palmo - z * 0.6), lat, 0.015 * k, 0.041 * k, 0.105}, r[4] = {o + z * (0.070 * k) + palmo * (0.040 * k), unita(palmo * 0.1 - z), lat, 0.013 * k, 0.038 * k, 0.135};
        if (come == 2 && d < 2) tubo(o + z * (0.080 * k) + lat * (0.028 * seg * k), o + z * (0.182 * k) + lat * (0.028 * seg * k), 0.011 * k, 0.008 * k, 6, m, u.divisa == Divisa::pilota_it || u.divisa == Divisa::pilota_au ? Stoffa::cuoio : Stoffa::mano, li);
        if (d == 2) r = {r[0], r[2], r[3]};
        manicotto(r, d == 0 ? 10 : 6, m, u.divisa == Divisa::pilota_it || u.divisa == Divisa::pilota_au ? Stoffa::cuoio : Stoffa::mano, li, true, true);
        if (d == 0) {
            const V3 b = o + z * (0.030 * k) + lat * (0.030 * seg * k), c = o + z * (0.066 * k) + lat * (0.044 * seg * k) + palmo * (0.026 * k);
            tubo(b, c, 0.014 * k, 0.010 * k, 6, m, u.divisa == Divisa::pilota_it || u.divisa == Divisa::pilota_au ? Stoffa::cuoio : Stoffa::mano, li);
        }
    }

    // la testa: un ellissoide scolpito. Disegno: azimut e altezza sulla sfera
    static double cranio(double az, double el) {
        const double c = std::cos(el), x = c * std::cos(az), y = c * std::sin(az), z = std::sin(el);
        const double sx = 0.093 - (x < 0 ? 0.004 : 0.0), sy = 0.074 * (z < 0 ? 1 + 0.30 * z : 1.0), sz = z < 0 ? 0.118 : 0.112;
        double r = 1 / std::sqrt(x * x / (sx * sx) + y * y / (sy * sy) + z * z / (sz * sz));
        auto gobba = [&](double a, double e, double la, double le) { const double p = std::remainder(az - a, 2 * PI) / la, q = (el - e) / le; return std::exp(-p * p - q * q); };
        r += 0.024 * gobba(0, -0.10, 0.13, 0.15) + 0.010 * gobba(0, 0.06, 0.09, 0.14);   // naso
        r += 0.006 * gobba(0, 0.27, 0.55, 0.09) - 0.007 * (gobba(0.36, 0.10, 0.16, 0.10) + gobba(-0.36, 0.10, 0.16, 0.10));   // arcate, orbite
        r += 0.010 * gobba(0, -0.78, 0.32, 0.17) - 0.004 * gobba(0, -0.52, 0.30, 0.07) + 0.004 * (gobba(0.62, -0.14, 0.25, 0.18) + gobba(-0.62, -0.14, 0.25, 0.18));   // mento, zigomi
        return r;
    }
    void testa(const Posa& p, V3 T, V3 P, V3 zp, bool it, bool vola) {
        const Membro m = Membro::testa;
        const Quat& q = p.testa;
        auto loc = [&](V3 v) { return T + q.ruota(v * k); };
        const int nu = d == 0 ? 26 : d == 1 ? 14 : 8, nv = d == 0 ? 18 : d == 1 ? 9 : 5;
        tubo(P + zp * (0.045 * k), loc({-0.012, 0, -0.045}), 0.056 * k, 0.050 * k, d == 0 ? 10 : 6, Membro::collo, vola ? Stoffa::sciarpa : Stoffa::collo, L_TESTA, false);
        auto pelle = [&](double fuori, Stoffa s, int linea) {
            rete(nu, nv, m, s, linea, [&](double a, double b) {
                const double az = 2 * PI * a - PI, el = PI * (b - 0.5) * 0.999, r = cranio(az, el) + fuori;
                return loc({r * std::cos(el) * std::cos(az), r * std::cos(el) * std::sin(az), r * std::sin(el)});
            }, [&](double a, double b) { return V3{2 * PI * a - PI, PI * (b - 0.5), 0}; }, true);
        };
        pelle(0, Stoffa::viso, L_TESTA);
        if (d == 0 && !vola)
            for (int s : {1, -1}) {   // orecchie: in volo le copre il casco
                const V3 c = loc({-0.004, s * 0.074, 0.002});
                rete(8, 5, m, Stoffa::viso, L_TESTA, [&](double a, double b) {
                    const double g = 2 * PI * a, e = PI * (b - 0.5);
                    return c + q.ruota(V3{0.018 * std::cos(e) * std::cos(g), s * 0.007 * std::sin(e), 0.030 * std::cos(e) * std::sin(g)} * k);
                }, [&](double, double) { return V3{1.6 * s, 0.05, 0}; }, true, s < 0);
            }
        if (vola) {
            pelle(0.010, Stoffa::casco_volo, L_ELMO);
            for (int s : {1, -1}) {   // occhialoni, calati in volo
                const V3 a = u.occhiali_su ? loc({0.066, s * 0.033, 0.072}) : loc({0.074, s * 0.034, 0.016}), b = u.occhiali_su ? loc({0.086, s * 0.035, 0.092}) : loc({0.106, s * 0.037, 0.016});
                tubo(a, b, 0.031 * k, 0.029 * k, d == 0 ? 12 : 7, m, Stoffa::occhiali, L_ELMO);
            }
            {   // la sciarpa: un giro al collo e il capo al vento
                const V3 c = P + zp * (0.088 * k), x = p.petto.ruota({1, 0, 0}), y = p.petto.ruota({0, 1, 0});
                std::vector<Anello> r;
                for (const auto& [h, a] : std::vector<std::array<double, 2>>{{-0.032, 0.074}, {-0.015, 0.093}, {0.008, 0.096}, {0.030, 0.080}}) r.push_back({c + zp * (h * k), x, y, a * k, a * k, h});
                manicotto(r, d == 0 ? 12 : 7, Membro::collo, Stoffa::sciarpa, L_BUSTO);
            }
            return;
        }
        if (u.elmetto) {
            const int eu = d == 0 ? 28 : d == 1 ? 14 : 8;
            // cupola e falda in un pezzo: raggio per azimut e quota
            auto orlo = [&](double az) {   // la falda scende dietro e davanti
                const double c = std::cos(az);
                return it ? V3{0.030 + 0.012 * std::pow(std::abs(c), 3), -0.010 - 0.012 * c * c * c * (c < 0 ? -1 : 1), 0} : V3{0.024 + 0.008 * std::max(0.0, c) + 0.008 * std::max(0.0, -c), c > 0.25 ? -0.018 : -0.062 + 0.010 * std::max(0.0, -c), 0};
            };
            const double ax = it ? 0.119 : 0.126, ay = it ? 0.098 : 0.108, alto = it ? 0.118 : 0.112, base = it ? 0.034 : 0.036;
            const int ev = d == 0 ? 9 : d == 1 ? 6 : 4;
            rete(eu, ev + 2, m, Stoffa::elmetto, L_ELMO, [&](double a, double b) {
                const double az = 2 * PI * a - PI, w = b * (ev + 2);
                const V3 o = orlo(az);
                if (w < 2) {   // dalla falda alla cupola
                    const double t = 1 - w / 2, e = it ? t : liscio(0, 1, t);
                    return loc({(ax + o.x * e) * std::cos(az) - 0.006, (ay + o.x * e * 0.8) * std::sin(az), base + o.y * (it ? t : t * t)});
                }
                const double el = PI / 2 * (w - 2) / ev, c = std::pow(std::cos(el), it ? 1.0 : 0.82);
                return loc({ax * c * std::cos(az) - 0.006, ay * c * std::sin(az), base + alto * std::sin(el)});
            }, [&](double a, double b) { return V3{2 * PI * a - PI, b * (ev + 2), 0}; }, true);
            if (u.bersagliere) {   // il piumetto, a destra: una ciocca che ricade di fianco e indietro
                const int n = d == 0 ? 9 : d == 1 ? 5 : 2;
                for (int i = 0; i < n; ++i) {
                    const double h = n == 1 ? 0 : static_cast<double>(i) / (n - 1) - 0.5, s = std::sin(i * 12.9898 + static_cast<double>(u.seme % 7)), l = 0.8 + 0.2 * s;
                    V3 a{0.015 + 0.03 * h, -0.108, 0.075}, dir = unita(V3{-0.35 + 0.9 * h, -0.75, 0.75 - 0.3 * std::abs(h)});
                    double r0 = d == 2 ? 0.030 : 0.013;
                    for (int j = 0, nj = d == 2 ? 2 : 4; j < nj; ++j) {
                        const V3 b = a + dir * (0.30 * l / nj);
                        tubo(loc(a), loc(b), r0 * k, (j == nj - 1 ? 0.004 : r0 * 1.15) * k, d == 0 ? 6 : 4, m, Stoffa::piume, L_ELMO);
                        a = b, r0 *= 1.15, dir = unita(dir + V3{-0.22, -0.10, -2.0 / nj});
                    }
                }
            }
            if (it && d < 2)   // la cresta dell'Adrian
                for (int s : {1, -1})
                    rete(12, 2, m, Stoffa::cresta, L_ELMO, [&](double a, double b) {
                        const double g = misto(0.16, PI - 0.10, a), e = 0.017 * std::sin(PI * std::clamp(a * 1.05, 0.0, 1.0)) * b;
                        return loc({(ax + e) * std::cos(g) - 0.006, s * (0.011 - 0.007 * b), base + (alto + e) * std::sin(g)});
                    }, [&](double a, double b) { return V3{a, b, 1}; }, false, s < 0);
            if (!it && d < 2)
                for (int s : {1, -1}) tubo(loc({0.030, s * 0.098, 0.088}), loc({0.030, s * 0.122, 0.088}), 0.011 * k, 0.009 * k, 7, m, Stoffa::elmetto, L_ELMO);   // i perni cavi
        } else if (!u.caduto) {   // berretto da fatica, se l'elmetto non l'ha mai avuto: chi lo perde resta a capo scoperto
            if (u.divisa == Divisa::borghese) {          // la coppola: bassa, floscia, che pende sulla visiera
                const V3 x = q.ruota({1, 0, 0}), y = q.ruota({0, 1, 0});
                manicotto({{loc({-0.004, 0, 0.034}), x, y, 0.103 * k, 0.085 * k, 0}, {loc({0.004, 0, 0.058}), x, y, 0.126 * k, 0.106 * k, 0.024}, {loc({0.006, 0, 0.080}), x, y, 0.122 * k, 0.102 * k, 0.046}, {loc({0.002, 0, 0.100}), x, y, 0.080 * k, 0.066 * k, 0.066}}, d == 0 ? 18 : 9, m, Stoffa::berretto, L_ELMO, false, true);
                rete(8, 2, m, Stoffa::visiera, L_ELMO, [&](double a, double b) {
                    const double g = (a - 0.5) * 1.9;
                    return loc({(0.100 + 0.040 * b * std::cos(g * 0.75)) * std::cos(g * (1 - 0.15 * b)) - 0.002, (0.083 + 0.014 * b) * std::sin(g), 0.040 - 0.012 * b});
                }, [&](double a, double b) { return V3{a, b, 0}; });
            } else if (u.divisa == Divisa::marinaio_it) {      // il berretto bianco, tondo e floscio, senza visiera
                const V3 x = q.ruota({1, 0, 0}), y = q.ruota({0, 1, 0});
                manicotto({{loc({-0.004, 0, 0.036}), x, y, 0.103 * k, 0.085 * k, 0}, {loc({-0.004, 0, 0.066}), x, y, 0.104 * k, 0.086 * k, 0.030}, {loc({-0.010, 0, 0.078}), x, y, 0.124 * k, 0.106 * k, 0.044}, {loc({-0.012, 0, 0.096}), x, y, 0.118 * k, 0.100 * k, 0.064}, {loc({-0.010, 0, 0.106}), x, y, 0.066 * k, 0.056 * k, 0.082}}, d == 0 ? 18 : 9, m, Stoffa::berretto, L_ELMO, false, true);
            } else if (u.divisa == Divisa::marinaio_au) {      // il berretto piatto: la fascia col nastro, e il piatto largo e teso
                const V3 x = q.ruota({1, 0, 0}), y = q.ruota({0, 1, 0});
                manicotto({{loc({-0.004, 0, 0.036}), x, y, 0.103 * k, 0.085 * k, 0}, {loc({-0.004, 0, 0.066}), x, y, 0.104 * k, 0.086 * k, 0.030}, {loc({-0.006, 0, 0.080}), x, y, 0.132 * k, 0.114 * k, 0.046}, {loc({-0.007, 0, 0.090}), x, y, 0.130 * k, 0.112 * k, 0.058}, {loc({-0.007, 0, 0.094}), x, y, 0.070 * k, 0.060 * k, 0.090}}, d == 0 ? 18 : 9, m, Stoffa::berretto, L_ELMO, false, true);
            } else if (u.divisa == Divisa::autiere_it || (!it && u.seme % 5 == 0)) {
                const V3 x = q.ruota({1, 0, 0}), y = q.ruota({0, 1, 0}), z = q.ruota({0, 0, 1});
                const double alto = it ? 0.082 : 0.090;
                manicotto({{loc({-0.004, 0, 0.032}), x, y, 0.104 * k, 0.085 * k, 0}, {loc({-0.004, 0, 0.032 + alto * 0.5}), x, y, 0.105 * k, 0.086 * k, alto * 0.5}, {loc({-0.002, 0, 0.032 + alto * 0.94}), x, y, (it ? 0.104 : 0.094) * k, (it ? 0.085 : 0.078) * k, alto * 0.94}, {loc({0, 0, 0.032 + alto}), x, y, 0.090 * k, 0.072 * k, alto}}, d == 0 ? 18 : 9, m, Stoffa::berretto, L_ELMO, false, true);
                rete(8, 2, m, Stoffa::visiera, L_ELMO, [&](double a, double b) {
                    const double g = (a - 0.5) * 2.1;
                    return loc({(0.100 + 0.052 * b * std::cos(g * 0.75)) * std::cos(g * (1 - 0.15 * b)) - 0.002, (0.083 + 0.020 * b) * std::sin(g), 0.034 - 0.020 * b});
                }, [&](double a, double b) { return V3{a, b, 0}; });
                (void)z;
            }
        }
    }

    void carico(const Posa& p, V3 B, V3 P, V3 xb, V3 yb, V3 zb, V3 xp, V3 yp, V3 zp, bool it, bool vola) {
        if (u.fare == Fare::portato) return;      // lo zaino resta per terra
        if (vola || d == 2) {
            if (d == 2 && u.zaino) scatola(P - xp * (0.20 * k) - zp * (0.14 * k), xp, yp, zp, V3{0.07, 0.15, 0.17} * k, Membro::torace, Stoffa::zaino, L_CARICO);
            return;
        }
        const V3 vita = mix(B, P, 0.21), xv = unita(mix(xb, xp, 0.4)), zv = unita(mix(zb, zp, 0.4)), yv = vett(zv, xv);
        const bool fante = u.divisa == Divisa::fante_it || u.divisa == Divisa::fante_au;
        if (fante) {
            for (int s : {1, -1}) {   // giberne
                const double y = it ? 0.066 : 0.085;
                const V3 c = vita + xv * (0.116 * k) + yv * (s * y * k) - zv * (0.012 * k);
                const V3 x = unita(xv + yv * (s * 0.45)), yy = vett(zv, x);
                scatola(c, x, yy, zv, V3{0.024, 0.048, 0.040} * k, Membro::addome, Stoffa::cuoio, L_BUSTO);
            }
            {   // baionetta e tascapane
                const V3 h = vita + yv * (0.165 * k) - xv * (0.02 * k) - zv * 0.02;
                tubo(h, h - zv * (0.36 * k) - xv * (0.05 * k) + yv * 0.02, 0.016 * k, 0.010 * k, 6, Membro::addome, Stoffa::cuoio, L_CARICO);
                const V3 t = B - yb * (0.185 * k) - xb * (0.05 * k) - zb * (0.045 * k);
                scatola(t, xb, yb, zb, V3{0.13, 0.042, 0.115} * k, Membro::addome, Stoffa::tascapane, L_CARICO);
                const V3 bo = B + yb * (0.180 * k) - xb * (0.11 * k) - zb * (0.02 * k);
                tubo(bo - yb * (0.034 * k), bo + yb * (0.040 * k), 0.072 * k, 0.072 * k, 12, Membro::addome, Stoffa::borraccia, L_CARICO);
            }
        }
        if (u.zaino) {
            const V3 c = P - xp * (0.205 * k) - zp * (0.135 * k);
            scatola(c, xp, yp, zp, V3{0.075, 0.150, 0.165} * k, Membro::torace, Stoffa::zaino, L_CARICO);
            const V3 r = c + zp * (0.200 * k) + xp * (0.012 * k);   // la coperta arrotolata, a ferro di cavallo
            tubo(r - yp * (0.180 * k), r + yp * (0.180 * k), 0.052 * k, 0.052 * k, 9, Membro::torace, Stoffa::coperta, L_CARICO);
            for (int s : {1, -1}) tubo(r + yp * (s * 0.180 * k), c + yp * (s * 0.192 * k) - zp * (0.10 * k), 0.050 * k, 0.042 * k, 8, Membro::torace, Stoffa::coperta, L_CARICO);
        }
        (void)p;
    }

    // Carcano 91 o Mannlicher 95: 1,29 e 1,27 m [F]
    void fucile(V3 o, V3 x, V3 z, bool it) {
        const V3 y = vett(z, x);
        const Membro m = Membro::nessuno;
        auto sez = [&](double a, double c, double alto, double largo) { return Anello{o + x * a + z * c, z, y, alto, largo, a}; };
        if (u.corto) {                 // il moschetto: 92 centimetri il nostro, un metro il loro [F]
            const double L = it ? 0.92 : 1.003, F = it ? 0.63 : 0.80, b = std::sin(PI * liscio(0.30, 0.74, u.ciclo_colpo)) * 0.085;
            if (d == 2) { manicotto({sez(0, -0.03, 0.055, 0.02), sez(0.34, 0, 0.022, 0.02), sez(L, 0.012, 0.010, 0.010)}, 4, m, Stoffa::fucile_legno, L_ARMA, true, true); return; }
            const int n_ = d == 0 ? 9 : 6;
            manicotto({sez(0.0, -0.055, 0.060, 0.021), sez(0.02, -0.053, 0.061, 0.022), sez(0.16, -0.038, 0.050, 0.021), sez(0.27, -0.020, 0.036, 0.018), sez(0.32, -0.014, 0.024, 0.017), sez(0.38, -0.006, 0.026, 0.021), sez(0.52, -0.004, 0.023, 0.021), sez(F, 0.000, 0.018, 0.016)}, n_, m, Stoffa::fucile_legno, L_ARMA, true, true);
            tubo(o + x * 0.35 + z * 0.020, o + x * 0.51 + z * 0.020, 0.016, 0.015, n_, m, Stoffa::fucile_ferro, L_ARMA), tubo(o + x * 0.51 + z * 0.020, o + x * L + z * 0.016, 0.011, 0.008, n_, m, Stoffa::fucile_ferro, L_ARMA);
            scatola(o + x * 0.45 - z * 0.045, x, y, z, {0.042, 0.011, 0.030}, m, Stoffa::fucile_ferro, L_ARMA);
            if (d) return;
            const V3 leva = o + x * (0.375 - b) + z * 0.020;
            tubo(leva - y * 0.012, leva - y * 0.055 - z * (it ? 0.012 : 0.0), 0.006, 0.006, 5, m, Stoffa::fucile_ferro, L_ARMA), tubo(leva - y * 0.052 - z * (it ? 0.012 : 0.0), leva - y * 0.068 - z * (it ? 0.016 : 0.0), 0.010, 0.010, 6, m, Stoffa::fucile_ferro, L_ARMA);
            scatola(o + x * 0.55 + z * 0.038, x, y, z, {0.026, 0.009, 0.007}, m, Stoffa::fucile_ferro, L_ARMA), scatola(o + x * (L - 0.015) + z * 0.030, x, y, z, {0.005, 0.0025, 0.010}, m, Stoffa::fucile_ferro, L_ARMA);
            tubo(o + x * (F - 0.09) + z * 0.002, o + x * (F - 0.07) + z * 0.002, 0.024, 0.023, 9, m, Stoffa::fucile_ferro, L_ARMA);
            if (it) scatola(o + x * 0.74 - z * 0.004, x, y, z, {0.140, 0.003, 0.007}, m, Stoffa::acciaio, L_ARMA);      // la baionetta ripiegata sotto la canna
            return;
        }
        if (d == 2) {
            manicotto({sez(0, -0.03, 0.055, 0.02), sez(0.40, 0, 0.022, 0.02), sez(1.27, 0.012, 0.010, 0.010)}, 4, m, Stoffa::fucile_legno, L_ARMA, true, true);
            return;
        }
        const int n = d == 0 ? 9 : 6;
        manicotto({sez(0.0, -0.055, 0.062, 0.021), sez(0.02, -0.053, 0.063, 0.022), sez(0.18, -0.038, 0.052, 0.021), sez(0.30, -0.020, 0.036, 0.018), sez(0.36, -0.014, 0.024, 0.017), sez(0.42, -0.006, 0.026, 0.021), sez(0.60, -0.004, 0.024, 0.022), sez(0.85, 0.0, 0.020, 0.019), sez(it ? 1.10 : 1.06, 0.003, 0.016, 0.015)}, n, m, Stoffa::fucile_legno, L_ARMA, true, true);
        tubo(o + x * 0.40 + z * 0.020, o + x * 0.56 + z * 0.020, 0.016, 0.015, n, m, Stoffa::fucile_ferro, L_ARMA);            // culatta
        tubo(o + x * 0.56 + z * 0.020, o + x * (it ? 1.289 : 1.272) + z * 0.016, 0.011, 0.008, n, m, Stoffa::fucile_ferro, L_ARMA);   // canna
        scatola(o + x * 0.50 - z * 0.045, x, y, z, {0.042, 0.011, 0.030}, m, Stoffa::fucile_ferro, L_ARMA);                       // serbatoio sporgente
        if (d == 0) {
            const double b = u.fare == Fare::spara ? std::sin(PI * liscio(0.25, 1.0, u.ciclo_colpo)) * 0.09 : 0;
            tubo(o + x * (0.43 - b) + z * 0.020 - y * 0.012, o + x * (0.425 - b) + z * (it ? 0.018 : 0.030) - y * 0.055, 0.006, 0.006, 5, m, Stoffa::fucile_ferro, L_ARMA);
            tubo(o + x * (0.425 - b) + z * (it ? 0.018 : 0.030) - y * 0.052, o + x * (0.425 - b) + z * (it ? 0.018 : 0.030) - y * 0.068, 0.010, 0.010, 6, m, Stoffa::fucile_ferro, L_ARMA);
            scatola(o + x * 0.60 + z * 0.040, x, y, z, {0.030, 0.009, 0.007}, m, Stoffa::fucile_ferro, L_ARMA), scatola(o + x * 1.262 + z * 0.032, x, y, z, {0.005, 0.0025, 0.010}, m, Stoffa::fucile_ferro, L_ARMA);
            {   // la cinghia: tesa nella mano di chi porta l'arma a spalla, altrimenti lenta sotto il fusto
                const V3 a1 = o + x * 0.26 - z * 0.030, b1 = o + x * 0.84 - z * 0.022, m_ = u.posa.s[POLSO_D];
                const bool spalla = (u.fare == Fare::cammina) && norma(m_ - (a1 + b1) * 0.5) < 0.55;
                const V3 c = spalla ? m_ + unita(m_ - u.posa.s[GOMITO_D]) * 0.06 : (a1 + b1) * 0.5 - z * 0.085;
                const int n_ = spalla ? 1 : 5;
                for (const auto& [p0, p1, p2] : {std::array<V3, 3>{a1, mix(a1, c, 0.6) - (spalla ? V3{} : z * 0.02), c}, std::array<V3, 3>{c, mix(b1, c, 0.6) - (spalla ? V3{} : z * 0.02), b1}})
                    for (int j = 0; j < n_; ++j) {
                        auto B_ = [&, p0 = p0, p1 = p1, p2 = p2](double t) { return p0 * ((1 - t) * (1 - t)) + p1 * (2 * t * (1 - t)) + p2 * (t * t); };
                        const V3 e = B_(static_cast<double>(j) / n_), g = B_(static_cast<double>(j + 1) / n_), l = unita(g - e), w = unita(vett(l, u.posa.petto.ruota({1, 0, 0})));
                        scatola((e + g) * 0.5, l, w, vett(l, w), {norma(g - e) / 2, spalla ? 0.013 : 0.004, spalla ? 0.003 : 0.012}, m, Stoffa::cinghia, L_ARMA);
                    }
            }
            for (double q : {0.80, it ? 1.09 : 1.05}) tubo(o + x * q + z * 0.004, o + x * (q + 0.018) + z * 0.004, 0.024, 0.023, 9, m, Stoffa::fucile_ferro, L_ARMA);   // fascette
        }
    }
};
}  // namespace

int dettaglio(double px) { return px > 75 ? 0 : px > 26 ? 1 : 2; }

void metti_uomo(Figura& f, const Uomo& u, int dett, bool testa) {
    Soggetto s;
    s.uomo = &u;
    f.chi.push_back(s);
    Sarto c{f, u, dett, u.mis.k, static_cast<std::int16_t>(f.chi.size() - 1), testa};
    c.uomo();
}

Uomo aviatore(const Velivolo& v, V3 guarda, double tempo, int posto) {
    Uomo u(e_italiana(v.scheda().nazione) ? Divisa::pilota_it : Divisa::pilota_au, static_cast<std::uint64_t>(v.numero) * 5 + 2 + static_cast<std::uint64_t>(posto) * 11);
    const Pilota& chi = v.uomo(posto);
    u.corpo = chi, u.mis.k = 1.0;
    const double x = v.scheda().fusoliera.x_abitacolo - 0.52;
    const bool sta = chi.vivo && chi.coscienza > 0.3, grande = v.scheda().grande();
    const double y0 = (posto ? -1 : 1) * v.scheda().fusoliera.y_pilota;
    Intento i;
    const double g = std::clamp(v.carico, -2.0, 6.0);
    i.bacino = {x - 0.02, y0, 0.065 - 0.006 * (g - 1)}, i.prua = 0;
    i.inclina = sta ? 0.03 + 0.015 * (g - 1) : 0.62, i.lato = sta ? 0.05 * std::clamp(v.w.x, -1.5, 1.5) : 0.35, i.reclina = -0.05;
    i.sguardo = sta ? v.q.inversa(unita(guarda)) : V3{0.55, 0.25, -0.8};
    i.sguardo.x = std::max(i.sguardo.x, -0.4);
    const double rol = v.comandi.rollio * v.pilota.forza_braccia(), bec = v.comandi.beccheggio;
    const V3 barra{x + 0.36 - 0.09 * bec, -0.10 * rol, 0.25};
    i.mano[1] = barra + V3{-0.05, -0.02, 0.0}, i.mano[0] = {x + 0.30 + 0.07 * v.comandi.manetta, 0.21, 0.26};
    if (v.comandi.fuoco) i.mano[0] = barra + V3{-0.05, 0.05, 0.02};
    if (grande) {                      // un volante per uno; il secondo ci tiene una mano sola, finché non tocca a lui
        const double giro = -1.0 * v.comandi.rollio, avanti = 0.40 - 0.09 * bec, R = 0.165;
        for (int l = 0; l < 2; ++l) {
            const double s = l == 0 ? 1 : -1, a = giro + (s > 0 ? 0.35 : PI - 0.35);
            i.mano[S(l)] = {x + avanti + 0.60 * R * std::sin(a) - 0.045, y0 + R * std::cos(a), 0.28 + 0.80 * R * std::sin(a)};
        }
        if (v.chi_guida() != posto) i.mano[posto ? 1 : 0] = {x + 0.26, y0 + (posto ? -0.10 : 0.10), 0.10};
        else if (posto == 0 && std::sin(tempo * 0.4) > 0.75) { if (v.scheda().bimotore()) i.mano[0] = {x + 0.36, y0 + 0.24, 0.16}; else i.mano[1] = {x + 0.44, y0 - 0.25, 0.30}; }      // ogni tanto ritocca le manette, in mezzo ai due
    }
    if (!sta) i.mano[0] = {x + 0.22, y0 + 0.17, 0.09}, i.mano[1] = {x + 0.25, y0 - 0.15, 0.08};
    for (int l = 0; l < 2; ++l) {
        const double s = l == 0 ? 1 : -1;
        if (chi.braccio[S(l)] < 0.3) i.mano[S(l)] = {x + 0.12, y0 + s * 0.20, 0.08};
        i.piede[S(l)] = {x + (v.scheda().idro() ? 0.80 : 0.70) + s * 0.06 * v.comandi.imbardata, y0 + s * 0.12, v.scheda().idro() ? -0.06 : -0.27}, i.punta[S(l)] = -0.7, i.gomito[S(l)] = {-0.6, s * 0.7, -0.6}, i.ginocchio[S(l)] = {0.4, s * 0.1, 1};
    }
    if (posto == 0 && !grande && sta && chi.braccio[0] * chi.mano[0] > 0.3 && v.cenno.che != Gesto::ali && v.cenno.in_corso(v.tempo)) {       // la sinistra lascia il gas
        const double t = v.tempo - v.cenno.da, k = liscio(0.0, 0.45, t) * liscio(v.cenno.dura, v.cenno.dura - 0.45, t);
        const V3 spalla{x - 0.02, y0 + 0.19, 0.55}, casa = i.mano[0], verso_ = v.q.inversa(unita(v.cenno.dove));
        V3 m = casa, gom{-0.3, 1.0, 0.1};
        switch (v.cenno.che) {
            case Gesto::braccio: m = spalla + V3{0.04, 0.10, 0.52}; break;
            case Gesto::indica: m = spalla + unita(V3{std::max(verso_.x, -0.3), std::max(verso_.y, -0.45), std::max(verso_.z, 0.24)}) * 0.53, i.sguardo = unita(V3{std::max(verso_.x, -0.4), verso_.y, verso_.z}); break;
            case Gesto::pugno: m = spalla + V3{0.22 + 0.16 * std::sin(t * 9), 0.12, 0.34 - 0.10 * std::sin(t * 9)}; break;
            case Gesto::saluto: m = spalla + V3{0.10, 0.20 + 0.12 * std::sin(t * 8), 0.44}; break;
            case Gesto::motore: m = spalla + V3{0.38, 0.13, 0.16 - 0.04 * std::sin(t * 6)}; break;
            case Gesto::resa: m = spalla + V3{0.06, 0.16 + 0.05 * std::sin(t * 4), 0.50}; break;
            case Gesto::alto: m = spalla + V3{0.0, 0.06, 0.50 + 0.05 * std::sin(t * 5)}; break;
            default: break;
        }
        u.gesto = k < 0.35 ? 0 : v.cenno.che == Gesto::indica || v.cenno.che == Gesto::alto ? 2 : v.cenno.che == Gesto::pugno || v.cenno.che == Gesto::motore ? 3 : 1;
        // prima su, dentro l'abitacolo, e solo sopra il bordo in fuori: mano e gomito non passano attraverso la fiancata
        auto porta = [&](std::size_t l, V3 da, V3 a, V3 verso, double q) {
            const double s = l == 0 ? 1 : -1;
            const V3 via{x + 0.17, y0 + s * 0.10, 0.92};
            i.mano[l] = da * ((1 - q) * (1 - q)) + via * (2 * q * (1 - q)) + a * (q * q);
            const double fuori = liscio(0.86, 1.0, q);
            i.gomito[l] = V3{-0.75, s * 0.10, -0.65} * (1 - fuori) + V3{verso.x, s * verso.y, verso.z} * fuori;
        };
        porta(0, casa, m, gom, k);
        if (v.cenno.che == Gesto::resa && chi.braccio[1] * chi.mano[1] > 0.3)          // tutte e due, per un momento; poi la destra torna alla barra, o si cade
            if (const double q = k * liscio(3.9, 3.4, t); q > 0) porta(1, i.mano[1], {x + 0.04, y0 - 0.35 - 0.05 * std::sin(t * 4), 1.05}, gom, q);
    }
    if (const double su = posto ? 0.0 : v.scheda().fusoliera.z_pilota; su != 0) {
        i.bacino.z += su;
        for (int l = 0; l < 2; ++l) i.mano[S(l)].z += su, i.piede[S(l)].z += su;
    }
    u.posa = componi(i, u.mis), u.tempo = tempo;
    u.macchie = macchie_di(chi);
    return u;
}

// L'osservatore: ritto dentro il cerchio, dalla parte opposta all'arma, con le mani alle impugnature. Se non ce la fa più, si affloscia sul bordo
Uomo osservatore(const Velivolo& v, double tempo, int posto) {
    Uomo u(e_italiana(v.scheda().nazione) ? Divisa::pilota_it : Divisa::pilota_au, static_cast<std::uint64_t>(v.numero) * 7 + 3 + static_cast<std::uint64_t>(posto - 1) * 13);
    const Pilota& chi = v.uomo(posto);
    u.corpo = chi, u.mis.k = 1.0;
    const Arma* m = nullptr;
    for (const auto& a : v.armi) if (a.mobile && a.posto == posto) m = &a;
    double x = v.scheda().fusoliera.x_osservatore, z = v.scheda().fusoliera.z_osservatore, terra = v.scheda().voisin() ? -0.78 : v.scheda().affiancati() ? -0.26 : -0.34;
    for (const auto& q : v.scheda().uomini) if (q.posto == posto) x = q.x, z = q.z, terra = v.scheda().gotha() ? -0.54 : v.scheda().bimotore() ? -0.46 : 0.785;       // la piattaforma sopra il motore, o il pavimento
    const double y_ = posto == 1 ? v.scheda().fusoliera.y_osservatore : 0.0;      // sul Lohner sta a destra di chi pilota
    const double su_ = posto == 1 ? v.ritto : 1.0;       // il mitragliere di prua sta seduto finché non serve
    const bool stretto = posto == 1 && v.scheda().a_prua() && (!v.scheda().grande() || v.scheda().bimotore());      // l'SP.3: la prua è corta, e i piedi stanno sotto il seggiolino
    if (stretto) terra = v.scheda().gotha() ? -0.30 : v.scheda().bimotore() ? -0.20 : -0.29;
    z -= v.scheda().a_prua() ? v.scheda().alzata() * (1 - su_) : 0.0;
    const double giro = m ? m->giro : PI, alzo = m ? m->alzo : 0;
    const bool sta = chi.vivo && chi.coscienza > 0.3, arma = m && v.parti[S(m->parte)].attiva;
    const V3 fuori{std::cos(giro), std::sin(giro), 0}, lato{-fuori.y, fuori.x, 0}, asse = m ? m->asse() : fuori;
    const double g = std::clamp(v.carico, -2.0, 6.0);
    Intento i;
    i.bacino = V3{x, y_, z + 0.10 - 0.010 * (g - 1) - 0.12 * std::max(0.0, std::sin(alzo))} - fuori * (sta ? 0.21 : 0.12), i.prua = giro;
    i.inclina = sta ? 0.10 - 0.18 * alzo : 0.75, i.lato = sta ? 0.0 : 0.25, i.reclina = 0;
    i.sguardo = sta ? asse : V3{fuori.x, fuori.y, -0.9};
    const V3 su = vett(asse, lato), dietro = (m ? m->culla() : V3{x, y_, 0.7}) - asse * 0.37 + su * 0.055;
    for (int l = 0; l < 2; ++l) {
        const double s = l == 0 ? 1 : -1;
        i.mano[S(l)] = sta && arma ? dietro + lato * (s * 0.055) : V3{x, y_, z + 0.22} + fuori * 0.16 + lato * (s * 0.16);
        if (sta && m && m->mani > 0 && l == 0) i.mano[S(l)] = m->culla() - asse * 0.04 + lato * 0.10 + su * (0.10 + 0.05 * std::sin(tempo * 9));   // cambia il caricatore, o tira l'otturatore
        if (chi.braccio[S(l)] < 0.3) i.mano[S(l)] = V3{x, y_, z + 0.05} + lato * (s * 0.22);
        i.piede[S(l)] = V3{x, y_, terra} + lato * (s * 0.13) + fuori * (0.02 + s * 0.05), i.punta[S(l)] = 0;
        i.gomito[S(l)] = fuori * -0.5 + lato * (s * 0.9) + V3{0, 0, -0.5}, i.ginocchio[S(l)] = fuori + lato * (s * 0.2);
    }
    if (const Moschetto* f = v.imbracciato(posto); f && sta) {      // il moschetto alla spalla, ritto nel cerchio
        const double k = liscio(0.0, 1.0, f->presa), a = f->alzo, c = f->attesa > 0 ? 1 - f->attesa / Moschetto::CICLO : 1.0;
        const V3 fd{std::cos(f->giro), std::sin(f->giro), 0}, fl{-fd.y, fd.x, 0}, fx = f->asse(), fs = vett(fx, fl);
        i.bacino = V3{x, y_, std::clamp(f->occhio().z - 0.72, z + 0.10, z + 0.34) - 0.010 * (g - 1)} - fd * 0.13, i.prua = f->giro - 0.35 * k, i.inclina = 0.16 - 0.30 * a, i.sguardo = unita(fx - fs * 0.10), i.lato = -0.10 * k;
        const V3 spalla = i.bacino + V3{0, 0, 0.545} + fd * (0.15 - 0.22 * a) - fl * 0.125;
        u.ha_fucile = u.corto = true, u.ciclo_colpo = c, i.fucile = true;
        i.arma_dir = unita(fx * k + V3{0, 0, 1.2 * (1 - k)}), i.arma_su = unita(fs + fd * (-0.8 * (1 - k))), i.arma_p = spalla - fx * (0.05 * std::exp(-9 * c) * (c < 1 ? 1 : 0)) - V3{0, 0, 0.35 * (1 - k)};
        i.mano[0] = i.arma_p + i.arma_dir * 0.54 - i.arma_su * 0.030, i.mano[1] = i.arma_p + i.arma_dir * 0.29 - i.arma_su * 0.025;
        if (c > 0.15 && c < 0.95) i.mano[1] = i.arma_p + i.arma_dir * (0.375 - 0.085 * std::sin(PI * liscio(0.30, 0.74, c))) - fl * 0.06 + i.arma_su * 0.015;
        if (f->mani > 0) i.mano[1] = i.arma_p + i.arma_dir * 0.42 + i.arma_su * (0.07 - 0.25 * std::sin(PI * liscio(0.9, 0.35, f->mani / Moschetto::RICARICA))) - fl * 0.03;
        for (int l = 0; l < 2; ++l) i.gomito[S(l)] = fd * -0.2 + fl * (l == 0 ? 0.35 : -1.0) + V3{0, 0, l == 0 ? -0.9 : -0.45}, i.ginocchio[S(l)] = fd + fl * (l == 0 ? 0.2 : -0.2), i.piede[S(l)] = V3{x, y_, terra} + fl * (l == 0 ? 0.13 : -0.13) + fd * (l == 0 ? 0.10 : -0.08);
    }
    if (su_ < 1) {                     // rannicchiato sul fondo, la schiena alla paratia dei piloti, le mani sulle ginocchia; si guarda attorno
        const double k = su_ * su_ * (3 - 2 * su_), g_ = 0.8 * std::sin(tempo * 0.31) + 0.4 * std::sin(tempo * 0.83);
        auto fra = [&](V3 a, V3 b) { return a + (b - a) * k; };
        i.bacino = fra({x - 0.10, y_, z + 0.07}, i.bacino), i.prua *= k, i.inclina = misto(sta ? -0.05 : 0.5, i.inclina, k), i.lato *= k;
        i.sguardo = fra(sta ? V3{std::cos(g_), std::sin(g_), -0.12} : V3{0.5, 0.1, -0.9}, i.sguardo);
        for (int l = 0; l < 2; ++l) {
            const double s = l == 0 ? 1 : -1;
            i.piede[S(l)] = fra({x + (stretto ? 0.12 : 0.38), y_ + s * 0.14, terra}, i.piede[S(l)]), i.mano[S(l)] = fra({x + 0.24, y_ + s * 0.15, z + 0.27}, i.mano[S(l)]);
            i.ginocchio[S(l)] = fra({0.5, s * 0.15, 1}, i.ginocchio[S(l)]), i.gomito[S(l)] = fra({-0.4, s * 0.9, -0.5}, i.gomito[S(l)]);
        }
    }
    u.posa = componi(i, u.mis), u.tempo = tempo;
    u.macchie = macchie_di(chi);
    return u;
}

}  // namespace kots
