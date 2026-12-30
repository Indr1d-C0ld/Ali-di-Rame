// L'autoblindo Lancia: lastre piane con il loro spessore e la loro inclinazione, una o due torrette girate a braccia, le mitragliatrici alle finestre.
// Misure dalla scheda (docs/ricerca/55_lancia_1zm.md); dove le lastre si giuntano è disegno [S], preso dalle fotografie. Assi: x avanti, y sinistra, z dal suolo.

#include <algorithm>
#include <cmath>

#include "nucleo/scena.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
std::string lato_m(int l) { return l > 0 ? " sinistro" : " destro"; }
std::string lato_f(int l) { return l > 0 ? " sinistra" : " destra"; }
double area_di(const std::array<V3, 4>& a) { return 0.5 * (norma(vett(a[1] - a[0], a[2] - a[0])) + norma(vett(a[2] - a[0], a[3] - a[0]))); }
}  // namespace

bool Lamiera::taglia(V3 o, V3 d, double& t) const {
    const double v = punto(d, n);
    if (std::abs(v) < 1e-12) return false;
    t = punto(a[0] - o, n) / v;
    const V3 p = o + d * t;
    if (const double r = std::hypot(p.x - centro.x, p.y - centro.y); r > dentro || r < fuori) return false;
    double segno = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        const V3 l = a[(i + 1) % 4] - a[i];
        if (norma(l) < 1e-6) continue;                 // un triangolo: due angoli insieme
        const double q = punto(vett(l, p - a[i]), n);
        if (std::abs(q) < 1e-12) continue;
        if (segno == 0) segno = q;
        else if (segno * q < 0) return false;
    }
    return true;
}

void Mezzo::blinda() {
    const auto& s = *scheda_;
    const auto &d = s.misure;
    const auto &k = s.masse;
    const auto &h = s.scafo;
    const auto &g = s.mitragliatrici;
    const double mm = 0.001, xa = d.passo / 2, xp = -xa, xm = d.x_muso;
    auto agg = [&](const std::string& nome, Organo t, Moto mo, int gen, double massa, V3 cg, V3 semi, double regge, int lato = 0, int indice = 0) {
        Componente c;
        c.nome = nome, c.tipo = t, c.moto = mo, c.genitore = gen, c.massa = massa, c.cg = cg, c.semi = semi, c.regge = regge, c.lato = lato, c.indice = indice;
        pezzi.push_back(std::move(c));
        return static_cast<int>(pezzi.size()) - 1;
    };
    // --- sotto: il telaio dell'autocarro 1Z, col ponte a cardano
    const Scafo sa = scafo_blindata(s);
    const double zt = 0.62;
    const int te = agg("telaio", Organo::telaio, Moto::telaio, -1, k.telaio * 0.36, {(xm + sa.coda) / 2, 0, zt}, {(xm - sa.coda) / 2 - 0.15, 0.36, 0.05}, 14);
    for (int l : {1, -1}) agg("longherone" + lato_m(l), Organo::longherone, Moto::telaio, te, k.telaio * 0.28, {(xm + sa.coda) / 2, l * 0.40, zt}, {(xm - sa.coda) / 2 - 0.05, 0.035, 0.075}, 16, l);
    agg("motore", Organo::motore, Moto::telaio, te, k.motore, {xm - 0.62, 0, 0.88}, {0.38, 0.16, 0.25}, 10);
    agg("radiatore", Organo::radiatore, Moto::telaio, te, k.radiatore, {xm - 0.13, 0, 0.92}, {0.05, 0.27, 0.27}, 1.6);
    const int cr = agg("cruscotto", Organo::cruscotto, Moto::telaio, te, 9, {sa.parabrezza + 0.02, 0, 1.06}, {0.03, 0.44, 0.18}, 1.6);
    agg("volante", Organo::volante, Moto::volante, cr, 8, {sa.parabrezza - 0.42, -0.27, 1.20}, {0.12, 0.20, 0.18}, 1.0);
    for (int l : {1, -1}) agg(std::string(l > 0 ? "sedile del capo blindo" : "sedile di guida"), Organo::sedile, Moto::telaio, te, 9, {sa.parabrezza - 0.90, l * 0.27, 0.74}, {0.20, 0.20, 0.05}, 0.9, l, 0);
    agg("serbatoio", Organo::serbatoio, Moto::telaio, te, k.serbatoio, {h.torretta_x + 0.10, 0, d.altezza_pianale + 0.26}, {0.24, 0.24, 0.25}, 7);      // al centro, corazzato: ci si sta in piedi sopra per passare i nastri [F]
    agg("cambio", Organo::cambio, Moto::telaio, te, k.cambio * 0.6, {xm - 1.28, 0, 0.62}, {0.26, 0.16, 0.15}, 9);
    agg("albero di trasmissione", Organo::albero, Moto::telaio, te, k.cambio * 0.4, {(xm - 1.55 + xp) / 2, 0, 0.52}, {(xm - 1.55 - xp) / 2, 0.05, 0.05}, 8);
    agg("marmitta", Organo::marmitta, Moto::telaio, te, 12, {xp + 0.75, 0.30, 0.42}, {0.34, 0.08, 0.08}, 0.7);
    agg("faro", Organo::faro, Moto::telaio, te, 6, {xm + 0.08, 0, 1.22}, {0.12, 0.14, 0.14}, 0.25);
    for (int l : {1, -1}) agg("parafango" + lato_m(l), Organo::parafango, Moto::telaio, te, 12, {xa, l * d.carreggiata_a / 2, d.raggio_a * 2 + 0.05}, {0.46, 0.10, 0.06}, 0.5, l);
    for (int a = 0; a < 2; ++a) {
        const double x = a == 0 ? xa : xp, r = a == 0 ? d.raggio_a : d.raggio_p, car = (a == 0 ? d.carreggiata_a : d.carreggiata_p) / 2, largo = (a == 0 ? d.largo_a : d.largo_p) / 2;
        const std::string dove = a == 0 ? " anteriore" : " posteriore";
        const int as = agg("assale" + dove, Organo::assale, Moto::telaio, te, a == 0 ? k.assale_a : k.assale_p, {x, 0, r}, {0.055, car - largo, 0.055}, 14, 0, a);
        for (int l : {1, -1}) {
            const int ba = agg("balestra" + dove + lato_f(l), Organo::balestra, Moto::telaio, te, k.telaio * 0.02, {x, l * (a == 0 ? 0.40 : 0.50), zt - 0.12}, {a == 0 ? 0.44 : 0.56, 0.035, 0.06}, 6, l, a);
            RuotaM ru;
            ru.pezzo = agg("ruota" + dove + lato_f(l), Organo::ruota, Moto::ruota, as, a == 0 ? k.ruota_a : k.ruota_p, {x, l * car, r}, {r, largo, r}, 5, l, a);
            ru.balestra = ba, ru.attacco = {x, l * car, r}, ru.raggio = r, ru.motrice = a == 1, ru.sterza = a == 0;
            ruote.push_back(ru);
        }
    }
    for (int l : {1, -1}) agg("tagliafili" + lato_m(l), Organo::tagliafili, Moto::telaio, te, h.tagliafili_kg / 2, {(sa.rotaia + sa.parabrezza) / 2, l * 0.41, 1.42}, {(sa.rotaia - sa.parabrezza) / 2, 0.03, 0.22}, 5, l);
    if (h.scorte_kg > 0) agg("ruota di scorta", Organo::carico, Moto::telaio, te, h.scorte_kg, {sa.coda + 0.30, 0, 0.36}, {0.44, 0.44, 0.09}, 2.0, 0, 0);
    // il pavimento: legno su lamiera sottile. È anche dove si cammina
    const int pi = agg("pavimento", Organo::pianale, Moto::telaio, te, 60, {(sa.parabrezza + sa.coda) / 2, 0, h.fondo + 0.02}, {(sa.parabrezza - sa.coda) / 2, sa.mezza - 0.02, 0.02}, 6);
    (void)pi;

    // --- le lastre
    struct Nuova { std::string nome; std::array<V3, 4> a; double s; int gira; int lato; double regge, aperta, dentro, fuori; V3 centro; };
    std::vector<Nuova> nuove;
    auto piastra = [&](const std::string& nome, V3 a, V3 b, V3 c, V3 e, double spess, int gira = -1, int lato = 0, double aperta = 0, double dentro = 1e9, double fuori = 0, V3 centro = {}) {
        nuove.push_back({nome, {a, b, c, e}, spess * mm, gira, lato, 6 + 1.6 * spess, aperta, dentro, fuori, centro});
    };
    const auto &c = s.corazza;
    const auto& f = sa.fasce;
    for (std::size_t i = 0; i + 1 < f.size(); ++i) {
        const auto &a = f[i], &b = f[i + 1];
        for (int l : {1, -1}) piastra(a.nome + lato_f(l), {a.x, l * a.y, a.z0}, {b.x, l * b.y, b.z0}, {b.x, l * b.y, b.z1}, {a.x, l * a.y, a.z1}, c.fianchi, -1, l, a.feritoia);
        const V3 asse{h.torretta_x, 0, 0};
        piastra(a.tetto, {a.x, a.y, a.z1}, {b.x, b.y, b.z1}, {b.x, -b.y, b.z1}, {a.x, -a.y, a.z1}, a.scivolo ? c.fianchi : c.tetto, -1, 0, a.scivolo ? 0.02 : 0.0, 1e9, a.scivolo ? 0.0 : h.torretta_d / 2, asse);      // sotto la torretta il tetto è aperto
        piastra(a.nome == "fiancata del cofano" ? "fondo del cofano" : "fondo, " + a.nome, {a.x, a.y, a.z0}, {b.x, b.y, b.z0}, {b.x, -b.y, b.z0}, {a.x, -a.y, a.z0}, c.fondo);
    }
    {
        const auto &a = f.front(), &b = f.back();
        piastra("muso a lamelle", {xm, a.y * 0.62, a.z0 + 0.03}, {a.x, a.y, a.z1}, {a.x, -a.y, a.z1}, {xm, -a.y * 0.62, a.z0 + 0.03}, c.fianchi, -1, 0, 0.12);      // [S]: fra una lamella e l'altra ogni tanto si passa
        piastra("lastra di coda", {b.x, b.y, b.z0}, {b.x, b.y, b.z1}, {b.x, -b.y, b.z1}, {b.x, -b.y, b.z0}, c.fianchi, -1, 0, 0.01);
    }
    auto torre = [&](double x, double z0, double diam, double alta, const char* nome, int armi_) {
        Torre t;
        t.perno = {x, 0, z0}, t.raggio = diam / 2;
        torri.push_back(t);
        const int i = static_cast<int>(torri.size()) - 1;
        constexpr int N = 10;
        for (int j = 0; j < N; ++j) {
            const double g0 = 2 * PI * (j - 0.5) / N, g1 = 2 * PI * (j + 0.5) / N, r = diam / 2;
            const V3 a{x + r * std::cos(g0), r * std::sin(g0), z0}, b{x + r * std::cos(g1), r * std::sin(g1), z0}, su{0, 0, alta};
            const double verso = 2 * PI * j / N;                 // le finestre delle armi stanno davanti
            const bool finestra = armi_ == 2 ? std::abs(std::abs(std::remainder(verso, 2 * PI)) - PI / 4) < 0.35 : std::abs(std::remainder(verso, 2 * PI)) < 0.35;
            piastra(std::string(nome) + ", lastra " + std::to_string(j + 1), a, b, b + su, a + su, c.torretta, i, 0, finestra ? 0.03 : 0.004);
        }
        const double r = diam / 2;
        piastra(std::string("cielo della ") + nome, {x + r, r, z0 + alta}, {x - r, r, z0 + alta}, {x - r, -r, z0 + alta}, {x + r, -r, z0 + alta}, c.tetto, i, 0, 0, r, 0, {x, 0, 0});
        return i;
    };
    const int t0 = torre(h.torretta_x, h.tetto, h.torretta_d, h.torretta_h, "torretta", g.torretta);
    const int t1 = h.torrettina_d > 0 ? torre(h.torretta_x, h.tetto + h.torretta_h, h.torrettina_d, h.torrettina_h, "torrettina", g.torrettina) : -1;
    double peso_s = 0, peso_t = 0;                            // la massa della scheda si divide fra le lastre secondo quanto ferro c'è
    for (const auto& n : nuove) (n.gira >= 0 ? peso_t : peso_s) += area_di(n.a) * n.s;
    for (const auto& n : nuove) {
        V3 lo = n.a[0], hi = n.a[0];
        for (const V3& p : n.a) lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}, hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
        const V3 cg = (lo + hi) * 0.5, semi = (hi - lo) * 0.5 + V3{0.008, 0.008, 0.008};
        const int i = agg(n.nome, Organo::piastra, n.gira >= 0 ? Moto::torre : Moto::telaio, te, area_di(n.a) * n.s / (n.gira >= 0 ? peso_t : peso_s) * (n.gira >= 0 ? h.torretta_kg : h.lamiere_kg), cg, semi, n.regge, n.lato);
        auto& p = pezzi[S(i)];
        p.gira = n.gira, p.lamiera = static_cast<int>(lamiere.size());
        Lamiera L;
        L.a = n.a, L.spessore = n.s, L.aperta = n.aperta, L.dentro = n.dentro, L.fuori = n.fuori, L.centro = n.centro;
        V3 no = vett(n.a[1] - n.a[0], n.a[2] - n.a[0]);
        if (norma(no) < 1e-9) no = vett(n.a[2] - n.a[0], n.a[3] - n.a[0]);
        L.n = unita(no);
        const V3 dal = cg - V3{n.gira >= 0 ? h.torretta_x : h.torretta_x + 0.5, 0, 1.2};
        if (punto(L.n, dal) < 0) L.n = -L.n;
        lamiere.push_back(L);
    }
    // --- le armi e chi le serve. I posti sono negli assi del disegno, a torre ferma
    auto arma = [&](const std::string& nome, V3 perno, double prua, int torre_, V3 piedi) {
        Mitragliera a;
        a.torre = torre_, a.perno = perno, a.prua0 = prua, a.colpi = g.nastro;
        a.pezzo = agg(nome, Organo::mitragliatrice, Moto::arma, te, g.massa, perno + V3{-0.12, 0, 0}, {0.55, 0.05, 0.08}, 4, 0, static_cast<int>(armi.size()));
        pezzi[S(a.pezzo)].gira = static_cast<int>(armi.size());
        a.posto = static_cast<int>(posti.size());
        posti.push_back({Ruolo::mitragliere, piedi, prua, -1, static_cast<int>(armi.size())});
        armi.push_back(a);
    };
    posti.push_back({Ruolo::autista, {sa.parabrezza - 0.90, -0.27, 0.79}, 0, -1, 0});
    posti.push_back({Ruolo::passeggero, {sa.parabrezza - 0.90, 0.27, 0.79}, 0, -1, 0});
    const double rt = h.torretta_d / 2, za = h.tetto + h.torretta_h * 0.52;
    for (int i = 0; i < g.torretta; ++i) {
        const double p = g.torretta == 1 ? 0 : (i ? -1 : 1) * PI / 4;
        arma(g.torretta == 1 ? "mitragliatrice della torretta" : "mitragliatrice " + std::string(i ? "destra" : "sinistra") + " della torretta", {h.torretta_x + rt * std::cos(p), rt * std::sin(p), za}, p, t0, {h.torretta_x - 0.34 * std::cos(p), -0.34 * std::sin(p), h.fondo + 0.04});
    }
    if (t1 >= 0 && g.torrettina > 0) arma("mitragliatrice della torrettina", {h.torretta_x + h.torrettina_d / 2, 0, h.tetto + h.torretta_h + h.torrettina_h * 0.5}, 0, t1, {h.torretta_x - 0.16, 0, h.fondo + 0.68});
    if (g.coda > 0) arma("mitragliatrice di coda", {sa.coda, 0, 1.22}, PI, -1, {sa.coda + 0.95, 0, h.fondo + 0.04});
    if (s.equipaggio > static_cast<int>(posti.size())) posti.push_back({Ruolo::servente, {h.torretta_x + 0.72, 0, h.fondo + 0.04}, PI, -1, 0});
    cartucce = std::max(0, g.colpi - static_cast<int>(armi.size()) * g.nastro);
    agg("cassette dei nastri", Organo::carico, Moto::telaio, te, 0.027 * g.colpi, {sa.coda + 0.45, 0.30, h.fondo + 0.22}, {0.36, 0.20, 0.17}, 3, 0, 1);

    benzina = s.motore.benzina_l * 0.73, acqua = acqua0 = s.motore.acqua_l;
    cilindri.assign(S(s.motore.cilindri), true);
}

// Il profilo dello scafo, da prua a poppa: a che ascissa, quanto è largo, da dove a dove. Lo usano la fisica e il disegno
Scafo scafo_blindata(const SchedaMezzo& s) {
    const auto &d = s.misure;
    const auto &h = s.scafo;
    Scafo q;
    const double xm = d.x_muso, m = 0.76;                      // mezza larghezza a mezza macchina, dove sporge la botte sotto la torretta [S], §1 del dossier
    q.parabrezza = xm - 1.08, q.coda = -d.passo / 2 - 1.13, q.rotaia = d.passo / 2 + 0.95, q.mezza = m;
    const double rt = h.torretta_d / 2, x1 = h.torretta_x + rt, x2 = h.torretta_x - rt, z0 = h.fondo;
    q.fasce = {
        {xm - 0.10, 0.40, z0 + 0.13, 1.24, 0.0, true, "fiancata del cofano", "cofano"},
        {q.parabrezza, 0.44, z0, 1.30, 0.015, true, "fiancata di guida", "scivolo davanti al pilota"},
        {x1, 0.66, z0, h.tetto, 0.006, false, "fiancata della camera", "tetto della camera, davanti"},
        {h.torretta_x, m, z0, h.tetto, 0.006, false, "fiancata sotto la torretta", "tetto della camera, dietro"},
        {x2, 0.64, z0, h.tetto - 0.03, 0.006, false, "fiancata di coda", "tetto di coda"},
        {q.coda, 0.56, z0 + 0.10, 1.62, 0.0, false, "", ""},
    };
    return q;
}

V3 Mezzo::verso_arma(int i) const { return sede(armi[S(i)].pezzo).q.ruota({1, 0, 0}); }
V3 Mezzo::bocca_arma(int i) const { return sede(armi[S(i)].pezzo).mondo(armi[S(i)].perno + V3{0.46, 0, 0}); }

// Chi ci sta dentro: il pilota e il capo blindo seduti davanti, i mitraglieri in piedi con le spalle in torretta, uno in coda, uno che passa i nastri
void Mezzo::a_bordo(std::vector<Uomo>& uomini) {
    const Sede T = sede_moto(Moto::telaio);
    const double pr = prua();
    for (std::size_t a = 0; a < posti.size(); ++a) {
        auto& p = posti[a];
        if (p.uomo < 0) continue;
        auto& u = uomini[S(p.uomo)];
        if (u.mezzo < 0) { p.uomo = -1; continue; }
        const double r = u.tempo + static_cast<double>(u.seme % 97), k = u.mis.k, dondola = 0.012 * std::sin(r * 2.9 + static_cast<double>(a)) * liscio(1, 6, norma(vel));
        u.vel_mezzo = vel, u.in_mano = 0;
        Intento i;
        const bool sta = u.abile(), seduto = p.ruolo <= Ruolo::passeggero;
        if (!sta) {                                            // chi è caduto resta dov'era, giù sul pavimento
            const V3 f = T.mondo({p.dove.x, p.dove.y * 0.6, scheda_->scafo.fondo + 0.04});
            const Quat z = Quat::asse({0, 0, 1}, pr + p.prua);
            i.prua = pr + p.prua, i.bacino = f + V3{0, 0, 0.14}, i.inclina = 1.05, i.lato = 0.45, i.sguardo = z.ruota({0.5, 0.3, -0.8});
            for (int l = 0; l < 2; ++l) i.piede[S(l)] = f + z.ruota({0.42, l ? -0.14 : 0.14, 0.05}), i.mano[S(l)] = f + z.ruota({0.30, l ? -0.24 : 0.24, 0.05});
        } else if (seduto) {
            const V3 s = T.mondo(p.dove);
            const Quat z = Quat::asse({0, 0, 1}, pr);
            i.prua = pr, i.bacino = s + V3{0, 0, 0.10 * k + dondola}, i.inclina = 0.12, i.reclina = -0.05;
            for (int l = 0; l < 2; ++l) {
                const double seg = l == 0 ? 1 : -1;
                const V3 f = s + z.ruota({0.60, seg * 0.12, 0});
                i.piede[S(l)] = {f.x, f.y, T.mondo({p.dove.x, p.dove.y, scheda_->scafo.fondo + 0.04}).z + 0.10}, i.punta[S(l)] = -0.4, i.ginocchio[S(l)] = {0.5, seg * 0.15, 1};
                i.mano[S(l)] = s + z.ruota({0.34, seg * 0.13, 0.18}), i.gomito[S(l)] = {-0.5, seg * 0.8, -0.6};
            }
            i.sguardo = z.ruota({1, 0.5 * sterzo + 0.15 * std::sin(r * 0.6), 0.02});
            if (const int vo = trova(Organo::volante); p.ruolo == Ruolo::autista && intero(vo)) {
                const V3 c0 = pezzi[S(vo)].cg, asse = unita({-0.62, 0, 0.78}), su = unita(vett({0, 1, 0}, asse)) * -1.0;
                for (int l = 0; l < 2; ++l) {
                    const double g = (l == 0 ? 0.95 : -0.95) + std::clamp(sterzo * 7, -1.0, 1.0);
                    i.mano[S(l)] = T.mondo(c0 + su * (0.18 * std::cos(g)) + V3{0, 1, 0} * (0.18 * std::sin(g)) + asse * 0.02);
                }
            }
        } else if (p.ruolo == Ruolo::mitragliere) {            // in piedi dietro la sua arma: gira con la torre
            const auto& m = armi[S(p.indice)];
            const Sede A = sede(m.pezzo), G = m.torre >= 0 ? sede_moto_torre(m.torre) : T;
            const V3 f = G.mondo(p.dove), canna = verso_arma(p.indice);
            const bool stretto = m.torre == 1;                 // nella torrettina, larga settantatré centimetri, si sta col petto contro l'arma e i gomiti giù nella torre grande
            const V3 dietro = A.mondo(m.perno + V3{stretto ? -0.48 : -0.70, 0, 0.0});
            const double pa = std::atan2(canna.y, canna.x);
            const Quat z = Quat::asse({0, 0, 1}, pa);
            const double anche = std::min(0.86 * k, dietro.z - f.z - 0.42), giu = std::max(0.0, 0.86 * k - anche);
            const bool basso = m.torre < 0;
            i.prua = pa, i.bacino = V3{f.x, f.y, f.z} + V3{0, 0, anche + dondola}, i.inclina = 0.16 + 0.30 * giu;
            if (basso) i.bacino = f + V3{0, 0, 0.42 * k + dondola}, i.inclina = 0.18;
            for (int l = 0; l < 2; ++l) {
                const double seg = l == 0 ? 1 : -1;
                i.piede[S(l)] = f + z.ruota({basso ? 0.30 : seg * 0.12, seg * (basso ? 0.20 : 0.15), 0.085}), i.ginocchio[S(l)] = {1, seg * 0.2, 0.3};
                i.mano[S(l)] = dietro + z.ruota({0, seg * 0.07, 0}), i.gomito[S(l)] = stretto ? V3{0.4, seg * 0.8, -0.8} : V3{-0.4, seg * 0.8, -0.6};
            }
            i.sguardo = canna;
        } else {                                               // accovacciato fra le cassette, coi nastri in mano
            const V3 f = T.mondo(p.dove);
            const Quat z = Quat::asse({0, 0, 1}, pr + PI);
            i.prua = pr + PI, i.bacino = f + V3{0, 0, 0.40 * k + dondola}, i.inclina = 0.30;
            const double porge = 0.5 + 0.5 * std::sin(r * 0.8);
            for (int l = 0; l < 2; ++l) {
                const double seg = l == 0 ? 1 : -1;
                i.piede[S(l)] = f + z.ruota({0.16, seg * 0.16, 0.085}), i.ginocchio[S(l)] = {1, seg * 0.35, 0.5}, i.mano[S(l)] = f + z.ruota({0.42, seg * 0.16, 0.75 + 0.35 * porge}), i.gomito[S(l)] = {-0.3, seg * 0.9, -0.5};
            }
            i.sguardo = z.ruota({0.7, 0, 0.5 * porge});
        }
        u.imposta(seduto ? Fare::siede : Fare::ruolo, 0.4), u.da_fuori = i;
    }
}

// ---------------------------------------------------------------- nella scena

// Chi spara e a chi: prima l'aereo nemico, se l'alzo delle finestre ci arriva; poi i fanti in armi. Non chi è ferito, chi lo porta, chi lo cura
void Scena::serve_blindate(double dt) {
    for (auto& m : mezzi) {
        if (m.armi.empty()) continue;
        const auto& g = m.scheda().mitragliatrici;
        const V3 torre = m.sede_moto_torre(0).mondo(m.torri[0].perno);
        auto abile = [&](int posto) { return posto >= 0 && m.posti[S(posto)].uomo >= 0 && uomini[S(m.posti[S(posto)].uomo)].mezzo >= 0 && uomini[S(m.posti[S(posto)].uomo)].abile(); };
        // chi cade lo sostituisce un altro: prima il volante, poi le armi
        if ((m.cambio_posto -= dt) <= 0) {
            auto prende = [&](int vuoto) {
                for (int k = static_cast<int>(m.posti.size()) - 1; k > 0; --k) {
                    const Ruolo r = m.posti[S(k)].ruolo;
                    if (k == vuoto || !abile(k) || (r != Ruolo::servente && r != Ruolo::passeggero && !(vuoto == 0 && r == Ruolo::mitragliere))) continue;
                    std::swap(m.posti[S(k)].uomo, m.posti[S(vuoto)].uomo);
                    for (int q : {k, vuoto}) if (const int u = m.posti[S(q)].uomo; u >= 0) uomini[S(u)].posto = q, uomini[S(u)].sfuma(1.6);
                    return true;
                }
                return false;
            };
            if (!abile(0)) { if (m.volante_vuoto += 1; m.volante_vuoto > 5 && prende(0)) m.volante_vuoto = 0; }
            else for (const auto& a : m.armi) if (!abile(a.posto) && prende(a.posto)) break;
            m.cambio_posto = 1;
        }
        const Velivolo* v = nullptr;
        double dv = 950;
        if (a_caccia)
            for (const auto& c : corpi)
                if (!c.rottame && !c.fermo && !c.a_terra && e_italiana(c.scheda().nazione) != m.italiano_)
                    if (const double q = norma(c.pos - torre); q < dv && q < 200 + 1000 * chiaro(c, 0) && c.pos.z - torre.z < (std::sin(g.el_max * GRADI) + 0.05) * q && (!amb.meteo || meteo.velo(torre, c.pos) < 0.8)) dv = q, v = &c;
        const Uomo* f = nullptr;
        double df = 460;
        if (!v)
            for (const auto& u : uomini)
                if ((u.divisa == Divisa::fante_au || u.divisa == Divisa::fante_it || u.divisa == Divisa::artigliere_au || u.divisa == Divisa::artigliere_it) && italiana(u.divisa) != m.italiano_ && u.abile() && u.compito == Compito_t::niente && u.soccorso < 0 && u.fare != Fare::ferito && u.fare != Fare::supino && u.fare != Fare::soccorre && u.fare != Fare::portato)
                    if (const double q = norma(u.pos - torre); q < df && q > 6) df = q, f = &u;
        const double d = v ? dv : df, tv = d / g.v0 * 1.15, corre = liscio(0.5, 4, norma(m.vel));
        const V3 mira = v ? v->pos + v->vel * tv + V3{0, 0, 0.5 * G0 * tv * tv} : f ? f->centro() + f->vel * tv + V3{0, 0, 0.5 * G0 * tv * tv} : V3{};
        // la torretta porta sul bersaglio la finestra più vicina
        for (std::size_t it = 0; it < m.torri.size(); ++it) {
            auto& T = m.torri[it];
            double vuole = 0, scarto = 1e9, forza = 0;
            for (const auto& a : m.armi) {
                if (a.torre != static_cast<int>(it) || !abile(a.posto)) continue;
                forza += 1;
                if (!v && !f) continue;
                const V3 l = m.q.inversa(mira - torre);
                const double q = std::remainder(std::atan2(l.y, l.x) - a.prua0 - T.az, 2 * PI);
                if (std::abs(q) < std::abs(scarto)) scarto = q;
            }
            if (v || f) vuole = scarto < 1e8 ? scarto : 0;
            else vuole = std::remainder(0.5 * std::sin(0.11 * t + static_cast<double>(m.seme)) - T.az, 2 * PI) * (forza > 0 ? 0.3 : 0);      // guarda in giro
            const double lesta = forza > 0 ? 0.85 : 0.0;       // rad/s: due uomini la spingono con le spalle [S]
            T.v += std::clamp(std::clamp(vuole * 2.5, -lesta, lesta) - T.v, -2.5 * dt, 2.5 * dt), T.az = std::remainder(T.az + T.v * dt, 2 * PI);
        }
        m.aggiorna();
        for (std::size_t i = 0; i < m.armi.size(); ++i) {
            auto& a = m.armi[i];
            a.ricarica = std::max(0.0, a.ricarica - dt), a.inceppata = std::max(0.0, a.inceppata - dt);
            const bool serve = abile(a.posto) && m.intero(a.pezzo) && m.pezzi[S(a.pezzo)].sano > 0.1;
            if (!serve || (!v && !f)) { a.raffica = 0; continue; }
            a.err = a.err * 0.985 + V3{caso.uniforme(-1, 1), caso.uniforme(-1, 1), caso.uniforme(-1, 1)} * (d * (v ? 0.0230 * (1.25 + 0.5 * corre) * m.imprecisa : 0.0060 * (1 + corre)));      // peggio di un nido: si vede da una fessura, e il piano balla [S]
            const Sede G = a.torre >= 0 ? m.sede_moto_torre(a.torre) : m.sede_moto(Moto::telaio);
            const V3 l = G.q.inversa(mira + a.err - G.mondo(a.perno));
            const double az = std::remainder(std::atan2(l.y, l.x) - a.prua0, 2 * PI), el = std::atan2(l.z, std::hypot(l.x, l.y)), meta = g.settore / 2 * GRADI;
            a.az += std::clamp(std::clamp(az, -meta, meta) - a.az, -1.3 * dt, 1.3 * dt), a.el += std::clamp(std::clamp(el, g.el_min * GRADI, g.el_max * GRADI) - a.el, -0.9 * dt, 0.9 * dt);
            if (a.ricarica > 0 || a.inceppata > 0 || a.colpi <= 0) { a.raffica = 0; continue; }
            const bool sopra = std::abs(az - a.az) < 0.10 && std::abs(el - a.el) < 0.10;
            if (a.raffica <= 0) {
                if ((a.attesa -= dt) <= 0 && sopra) {
                    a.raffica = caso.uniforme(0.6, 1.6), a.attesa = caso.uniforme(0.9, 2.6);
                    if (f) for (auto& u : uomini) if (u.divisa == f->divisa && u.mezzo < 0 && norma(u.pos - f->pos) < 45) u.allarme = std::max(u.allarme, 9.0), u.paura = std::max(u.paura, 0.7);      // sotto una mitragliatrice ci si butta nel fosso
                }
                continue;
            }
            if (!sopra) { a.raffica = 0; continue; }
            a.raffica -= dt, a.sbaglia += dt * g.cadenza / 60;
            while (a.sbaglia >= 1 && a.raffica > 0) {
                a.sbaglia -= 1;
                const V3 canna = m.verso_arma(static_cast<int>(i)), dir = unita(canna + V3{caso.uniforme(-1, 1), caso.uniforme(-1, 1), caso.uniforme(-1, 1)} * (0.006 + 0.006 * corre));
                Traccia s;
                s.c.p = m.bocca_arma(static_cast<int>(i)), s.c.v = dir * g.v0 + m.vel, s.c.massa = g.palla_kg, s.c.calibro = g.calibro, s.c.k = 0.00133, s.c.sbanda = 0.3;
                s.c.tipo = a.sparati % 6 == 0 ? Munizione::tracciante : Munizione::ordinaria, s.vita = 1.9, s.tiratore = DA_BLINDATA;
                colpi.push_back(s), ++a.sparati;
                if (a.sparati % 2) botti.push_back({t, s.c.p, 0.003, caso.prossimo(), true, dir});
                if (caso.uniforme() < g.inceppa) a.inceppata = caso.uniforme(5, 18), a.raffica = 0;
                if (--a.colpi <= 0) {
                    const int n = std::min(g.nastro, m.cartucce);
                    m.cartucce -= n, a.colpi = n, a.ricarica = 7 + caso.uniforme(0, 4), a.raffica = 0;
                }
            }
        }
        m.aggiorna();
    }
}

}  // namespace kots
