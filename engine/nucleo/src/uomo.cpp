#include "nucleo/anatomia.hpp"
#include "nucleo/sangue.hpp"
#include "nucleo/uomo.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
V3 mix(V3 a, V3 b, double t) { return a + (b - a) * t; }
double angolo(double a, double b, double t) { return a + std::remainder(b - a, 2 * PI) * t; }
Quat da_assi(V3 x, V3 z) {   // x avanti, z circa in alto
    x = unita(x);
    V3 y = vett(z, x);
    if (norma(y) < 1e-6) y = vett({0, 1, 0}, x);
    y = unita(y), z = vett(x, y);
    const double t = x.x + y.y + z.z;
    Quat q;
    if (t > 0) {
        const double s = std::sqrt(t + 1) * 2;
        q = {s / 4, (y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s};
    } else if (x.x > y.y && x.x > z.z) {
        const double s = std::sqrt(1 + x.x - y.y - z.z) * 2;
        q = {(y.z - z.y) / s, s / 4, (y.x + x.y) / s, (z.x + x.z) / s};
    } else if (y.y > z.z) {
        const double s = std::sqrt(1 + y.y - x.x - z.z) * 2;
        q = {(z.x - x.z) / s, (y.x + x.y) / s, s / 4, (z.y + y.z) / s};
    } else {
        const double s = std::sqrt(1 + z.z - x.x - y.y) * 2;
        q = {(x.y - y.x) / s, (z.x + x.z) / s, (z.y + y.z) / s, s / 4};
    }
    q.normalizza();
    return q;
}
Quat giro_z(double a) { return Quat::asse({0, 0, 1}, a); }
Quat giro_y(double a) { return Quat::asse({0, 1, 0}, a); }
}  // namespace

const std::vector<Segmento>& segmenti() {
    static const std::vector<Segmento> s{
        {Membro::torace, 0, PETTO, BACINO, 0.150}, {Membro::addome, 0, BACINO, PETTO, 0.135}, {Membro::testa, 0, TESTA, TESTA, 0.105}, {Membro::collo, 0, PETTO, TESTA, 0.055},
        {Membro::coscia, 1, ANCA, GINOCCHIO, 0.075}, {Membro::coscia, -1, ANCA_D, GINOCCHIO_D, 0.075}, {Membro::gamba, 1, GINOCCHIO, CAVIGLIA, 0.055}, {Membro::gamba, -1, GINOCCHIO_D, CAVIGLIA_D, 0.055},
        {Membro::braccio, 1, SPALLA, GOMITO, 0.050}, {Membro::braccio, -1, SPALLA_D, GOMITO_D, 0.050}, {Membro::avambraccio, 1, GOMITO, POLSO, 0.042}, {Membro::avambraccio, -1, GOMITO_D, POLSO_D, 0.042},
        {Membro::mano, 1, POLSO, POLSO, 0.050}, {Membro::mano, -1, POLSO_D, POLSO_D, 0.050}, {Membro::piede, 1, CAVIGLIA, PUNTA, 0.045}, {Membro::piede, -1, CAVIGLIA_D, PUNTA_D, 0.045}};
    return s;
}

V3 piega(V3 a, V3& c, double l1, double l2, V3 verso) {
    V3 d = c - a;
    double l = norma(d);
    if (l < 1e-6) d = {0, 0, -1}, l = 1e-6;
    const double corto = std::abs(l1 - l2) + 0.03, lungo = (l1 + l2) * 0.998;
    const V3 u = d * (1 / l);
    if (l > lungo) l = lungo, c = a + u * l;
    if (l < corto) l = corto, c = a + u * l;
    const double x = (l1 * l1 - l2 * l2 + l * l) / (2 * l), h = std::sqrt(std::max(0.0, l1 * l1 - x * x));
    V3 n = verso - u * punto(verso, u);
    if (norma(n) < 1e-4) n = std::abs(u.z) < 0.9 ? V3{0, 0, 1} - u * u.z : V3{1, 0, 0} - u * u.x;
    return a + u * x + unita(n) * h;
}

Rullata rulla(double f, double aria, bool corsa) {
    constexpr double ALTA = 0.085, TACCO = -0.060, PIANTA = 0.130, CIMA = 0.222;      // la caviglia sopra la suola; tacco, attacco delle dita e punta, dalla caviglia in avanti
    auto su = [&](double x, double a) { return Rullata{x - x * std::cos(a) + ALTA * std::sin(a), x * std::sin(a) + ALTA * std::cos(a), a, false}; };    // la scarpa gira attorno a un punto che non si muove
    const double posa = corsa ? -0.08 : -0.32, stacca = corsa ? 1.00 : 0.74;
    f -= std::floor(f);
    if (f >= aria) {
        const double s = (f - aria) / (1 - aria);
        if (s < 0.16) return su(TACCO, posa * (1 - liscio(0, 0.16, s)));
        return su(PIANTA, stacca * std::pow(std::clamp((s - 0.48) / 0.52, 0.0, 1.0), 1.7));
    }
    const double u = f / aria;
    const Rullata a = su(PIANTA, stacca), b = su(TACCO, posa);
    Rullata r;
    r.vola = true, r.punta = misto(stacca + 0.25 * std::sin(PI * std::min(1.0, u * 5)), posa, liscio(0.10, 0.88, u));
    r.dx = misto(a.dx, b.dx, u);
    r.z = misto(a.z, b.z, liscio(0.0, 1.0, u)) + (corsa ? 0.36 : 0.075) * std::sin(PI * std::pow(u, corsa ? 0.75 : 0.8));
    // né il tacco né la punta strisciano
    const double basso = r.z - std::max(TACCO * std::sin(r.punta), CIMA * std::sin(r.punta)) - ALTA * std::cos(r.punta), franco = 0.022 * std::sin(PI * u);
    r.z += std::max(0.0, franco - basso);
    return r;
}

double regge(const Misure& m, double alto, V3 anca, const std::array<V3, 2>& cav) {
    const double L = (m.coscia + m.gamba) * m.k * 0.994;
    for (const V3& c : cav) alto = std::min(alto, c.z + std::sqrt(std::max(0.04, L * L - (c.x - anca.x) * (c.x - anca.x) - (c.y - anca.y) * (c.y - anca.y))));
    return alto;
}

Intento mescola(const Intento& a, const Intento& b, double t) {
    Intento r = b;
    r.bacino = mix(a.bacino, b.bacino, t);
    r.prua = angolo(a.prua, b.prua, t), r.reclina = misto(a.reclina, b.reclina, t), r.inclina = misto(a.inclina, b.inclina, t), r.lato = misto(a.lato, b.lato, t), r.torsione = misto(a.torsione, b.torsione, t);
    r.sguardo = unita(mix(a.sguardo, b.sguardo, t));
    for (std::size_t k = 0; k < 2; ++k) {
        r.mano[k] = mix(a.mano[k], b.mano[k], t), r.piede[k] = mix(a.piede[k], b.piede[k], t), r.punta[k] = misto(a.punta[k], b.punta[k], t), r.apertura[k] = misto(a.apertura[k], b.apertura[k], t);
        r.gomito[k] = mix(a.gomito[k], b.gomito[k], t), r.ginocchio[k] = mix(a.ginocchio[k], b.ginocchio[k], t);
    }
    if (a.fucile && b.fucile) r.arma_p = mix(a.arma_p, b.arma_p, t), r.arma_dir = unita(mix(a.arma_dir, b.arma_dir, t)), r.arma_su = unita(mix(a.arma_su, b.arma_su, t));
    return r;
}

Posa componi(const Intento& i, const Misure& m) {
    Posa p;
    const double k = m.k;
    const Quat z = giro_z(i.prua);
    p.bacino = z * giro_y(i.reclina + 0.25 * i.inclina);
    p.petto = z * giro_z(i.torsione) * Quat::asse({1, 0, 0}, i.lato) * giro_y(i.reclina + i.inclina);
    const V3 su_b = p.bacino.ruota({0, 0, 1}), su_p = p.petto.ruota({0, 0, 1});
    p.s[BACINO] = i.bacino;
    p.s[PETTO] = i.bacino + (su_b + su_p) * (0.5 * m.schiena * k);
    // la testa segue lo sguardo, finché il collo lo permette
    V3 g = p.petto.inversa(unita(i.sguardo));
    double az = std::clamp(std::atan2(g.y, g.x), -1.25, 1.25), el = std::clamp(std::asin(std::clamp(g.z, -1.0, 1.0)), -0.75, 1.0);
    p.testa = p.petto * giro_z(az) * giro_y(-el);
    p.s[TESTA] = p.s[PETTO] + p.petto.ruota(unita(V3{0.10 + 0.05 * (1 - el), 0.04 * az, 1})) * (m.collo * k) + p.testa.ruota({0.015, 0, 0});
    for (int l = 0; l < 2; ++l) {
        const std::size_t j = S(l);
        const double seg = l == 0 ? 1.0 : -1.0;
        const V3 mano = i.mano[j];
        const double alza = 0.055 * liscio(-0.1, 0.4, punto(mano - p.s[PETTO], su_p));   // la spalla sale col braccio
        const V3 sp = p.s[PETTO] + p.petto.ruota(V3{0.0, seg * m.spalle, -0.045 + alza} * k);
        V3 po = mano;
        p.s[S(SPALLA + l)] = sp;
        p.s[S(GOMITO + l)] = piega(sp, po, m.braccio * k, m.avambraccio * k, p.petto.ruota(i.gomito[j]));
        p.s[S(POLSO + l)] = po;
        const V3 an = i.bacino + p.bacino.ruota(V3{0, seg * m.anche, -0.02} * k);
        V3 ca = i.piede[j];
        p.s[S(ANCA + l)] = an;
        p.s[S(GINOCCHIO + l)] = piega(an, ca, m.coscia * k, m.gamba * k, z.ruota(i.ginocchio[j]));
        p.s[S(CAVIGLIA + l)] = ca;
        const Quat f = giro_z(i.prua + i.apertura[j]) * giro_y(i.punta[j]);
        p.s[S(PUNTA + l)] = ca + f.ruota(V3{m.piede, 0, -m.caviglia * 0.62} * k);
    }
    p.fucile = i.fucile, p.arma_p = i.arma_p, p.arma_dir = i.arma_dir, p.arma_su = i.arma_su;
    return p;
}

Uomo::Uomo(Divisa d, std::uint64_t s) : divisa(d), seme(s) {
    Casuale c(s * 7919 + 13);
    mis.k = c.uniforme(0.95, 1.05);
    baffi = c.uniforme() < 0.55, carnagione = c.uniforme(-0.10, 0.10), polvere = c.uniforme(0.15, 0.55);
    fase_ = c.uniforme(), tempo = c.uniforme(0, 20), attesa_colpo = c.uniforme(1.0, 5.0);
    ha_fucile = d == Divisa::fante_it || d == Divisa::fante_au;
    corpo.pieno = corpo.sangue = 5.0 * mis.k * mis.k;
}

std::string Uomo::chi() const {
    switch (divisa) {
        case Divisa::fante_it: return "fante italiano";
        case Divisa::artigliere_it: return "artigliere italiano";
        case Divisa::autiere_it: return "autiere";
        case Divisa::marinaio_it: return "marinaio";
        case Divisa::pilota_it: return "pilota italiano";
        case Divisa::fante_au: return "fante austro-ungarico";
        case Divisa::artigliere_au: return "artigliere austro-ungarico";
        case Divisa::pilota_au: return "pilota austro-ungarico";
        case Divisa::marinaio_au: return "marinaio austro-ungarico";
        case Divisa::borghese: return "informatore in abiti borghesi";
    }
    return "uomo";
}

void Uomo::salta(V3 da, V3 a, double durata) {
    imposta(Fare::salta, 0.2);
    salto_da_ = da, salto_a_ = a, salto_t_ = 0, salto_T_ = durata, mezzo = posto = -1, in_mano = 0, ha_meta = false;
    prua = std::atan2(a.y - da.y, a.x - da.x);
}

void Uomo::imposta(Fare f, double durata) {
    if (f == fare || caduto) return;
    sfuma(durata), fare = f;
}

void Uomo::sfuma(double durata) {
    prima_ = adesso_, cambio_ = 0, durata_ = durata;
    // la posa di prima resta agganciata all'uomo, non al mondo
    const Quat z = giro_z(-prua);
    auto qui = [&](V3 p) { return z.ruota(p - pos); };
    prima_.bacino = qui(prima_.bacino), prima_.prua -= prua, prima_.sguardo = z.ruota(prima_.sguardo);
    for (std::size_t k = 0; k < 2; ++k) prima_.mano[k] = qui(prima_.mano[k]), prima_.piede[k] = qui(prima_.piede[k]);
    prima_.arma_p = qui(prima_.arma_p), prima_.arma_dir = z.ruota(prima_.arma_dir), prima_.arma_su = z.ruota(prima_.arma_su);
}

// Passo e corsa: il piede a terra non scivola; l'altro lo scavalca e va dove il corpo sarà
void Uomo::andatura(Intento& i, double dt, double pav, bool corsa) {
    const double v = norma(V3{vel.x, vel.y, 0}), k = mis.k, zoppo = 1 - std::min({1.0, corpo.gamba[0] * corpo.piede[0], corpo.gamba[1] * corpo.piede[1]});
    const V3 av{std::cos(prua), std::sin(prua), 0}, si{-av.y, av.x, 0};
    const double falcata = (corsa ? 1.05 + 0.22 * v : 0.62 + 0.42 * v) * k, aria = corsa ? 0.62 : 0.40;   // due passi; parte del ciclo in volo per ogni piede
    fase_ = std::fmod(fase_ + dt * v / std::max(0.4, falcata), 1.0);
    const double T = falcata / std::max(0.3, v);
    for (int l = 0; l < 2; ++l) {
        const std::size_t j = S(l);
        const double f = std::fmod(fase_ + 0.5 * l, 1.0), seg = l == 0 ? 1 : -1, male = 1 - corpo.gamba[j] * corpo.piede[j];
        const bool vola = f < aria && v > 0.05;
        if (vola && !in_aria_[j]) alzato_[j] = pianta_[j];
        in_aria_[j] = vola;
        const double u = f / aria, s = u * u * (3 - 2 * u);
        const V3 meta_p = pos + av * (v * T * ((1 - aria) * 0.5 + aria * (1 - u)) * (1 - 0.4 * male)) + si * (seg * 0.085 * k);
        V3 p = vola ? mix(alzato_[j], meta_p, s) : pianta_[j];
        if (vola) pianta_[j] = {meta_p.x, meta_p.y, pav};
        if (!vola && norma(V3{p.x - pos.x, p.y - pos.y, 0}) > 0.75 * k) p = pianta_[j] = pos + si * (seg * 0.085 * k);
        // tallone, pianta, punta. Chi è ferito a quella gamba posa il piede in piano e lo alza appena; chi è fermo lo tiene a terra
        const Rullata q = rulla(v > 0.05 || f >= aria ? f : aria + 0.3 * (1 - aria), aria, corsa);
        const double pieno = (1 - 0.6 * male) * (corsa ? 1.0 : liscio(0.1, 0.9, v));
        i.piede[j] = V3{p.x, p.y, pav} + av * ((q.dx * pieno - 0.03) * k) + V3{0, 0, misto(mis.caviglia, q.z, pieno) * k};
        i.punta[j] = q.punta * pieno;
    }
    const double c1 = std::cos(4 * PI * (fase_ - aria / 2)), s1 = std::sin(2 * PI * fase_);
    const double alto = (mis.coscia + mis.gamba + mis.caviglia + 0.02) * k - (corsa ? 0.085 : 0.030);
    i.bacino = pos + V3{0, 0, pav - pos.z + alto + (corsa ? 0.045 : 0.004) * c1 - 0.06 * zoppo * std::max(0.0, s1) - 0.20 * chino * k} + si * (0.022 * s1);
    if (!corsa) i.bacino.z = regge(mis, i.bacino.z - 0.02 * k, i.bacino, i.piede) + 0.02 * k;
    i.inclina = (corsa ? 0.26 : 0.05 + 0.03 * v) + 1.05 * chino + (zaino ? 0.10 : 0.0) + 0.10 * zoppo, i.lato = 0.03 * s1 + 0.10 * zoppo * s1, i.torsione = (corsa ? 0.20 : 0.10) * std::cos(2 * PI * fase_ - 0.6);
    // braccia in opposizione alle gambe
    for (int l = 0; l < 2; ++l) {
        const double seg = l == 0 ? 1 : -1, o = std::sin(2 * PI * (fase_ + (l == 0 ? 0.0 : 0.5)) + 2.6), am = corsa ? 0.27 : 0.17;
        const V3 loc = corsa ? V3{0.16 + am * o, seg * (0.23 - 0.05 * o), 0.13 + 0.14 * o} : V3{0.05 + am * o, seg * 0.25, -0.06 + 0.05 * std::abs(o)};
        i.mano[S(l)] = i.bacino + giro_z(prua).ruota(loc * k);
        i.gomito[S(l)] = {-1, seg * 0.35, -0.35};
    }
}

Intento Uomo::desidera(double dt, double pav) {
    Intento i;
    const double k = mis.k, r = tempo + static_cast<double>(seme % 97);
    const V3 av{std::cos(prua), std::sin(prua), 0}, si{-av.y, av.x, 0};
    const Quat z = giro_z(prua);
    auto loc = [&](V3 p) { return V3{pos.x, pos.y, fare == Fare::portato ? pos.z : pav} + z.ruota(p * k); };
    i.prua = prua;
    const V3 occhi = posa.s[TESTA];
    const double giro_testa = 0.5 * std::sin(r * 0.43) + 0.25 * std::sin(r * 1.13);
    const V3 ozio = z.ruota({std::cos(giro_testa), std::sin(giro_testa), 0.02 + 0.06 * std::sin(r * 0.31)});
    i.sguardo = interesse > 0.05 ? unita(mix(ozio, unita(guarda - occhi), liscio(0.05, 0.4, interesse))) : ozio;
    auto imbraccia = [&](V3 p, V3 dir, V3 su, double destra, double sinistra) {   // le mani vanno dove l'arma le vuole
        i.fucile = true, i.arma_p = p, i.arma_dir = unita(dir), i.arma_su = unita(su - i.arma_dir * punto(su, i.arma_dir));
        i.mano[1] = p + i.arma_dir * destra - i.arma_su * 0.055, i.mano[0] = p + i.arma_dir * sinistra - i.arma_su * 0.045;
        i.gomito[1] = {-0.3, -0.8, -0.7}, i.gomito[0] = {0.1, 0.25, -1};
    };
    const double fiato = 0.006 * std::sin(r * (1.5 + 1.8 * paura));
    switch (fare) {
        case Fare::cammina: case Fare::corre: {
            andatura(i, dt, pav, fare == Fare::corre);
            if (ha_fucile) {
                const V3 b = i.bacino;
                if (fare == Fare::corre) imbraccia(b + z.ruota(V3{0.10, -0.22, 0.08} * k), z.ruota({0.50, 0.62, 0.62}), z.ruota({0.4, -0.6, 0.6}), 0.40, 0.80);
                else {   // a spalla con la cinghia: la mano destra la tiene
                    i.fucile = true, i.arma_p = b + z.ruota(V3{-0.17, -0.20, -0.18} * k), i.arma_dir = unita(z.ruota({-0.16, -0.05, 1})), i.arma_su = z.ruota({-1, 0, -0.16});
                    i.mano[1] = b + z.ruota(V3{0.10, -0.20, 0.36} * k), i.gomito[1] = {-0.5, -0.8, -1};
                }
            }
            break;
        }
        case Fare::a_terra: case Fare::striscia: {
            const bool va = fare == Fare::striscia;
            const double f = va ? tempo * 4.2 : 0, o = std::sin(f);
            i.reclina = 1.46, i.inclina = va ? -0.18 : -0.24 - 0.10 * interesse;
            i.bacino = loc({0, 0, 0.13 + fiato}), i.torsione = 0.18 * (va ? o : 0.0);
            for (int l = 0; l < 2; ++l) {
                const double seg = l == 0 ? 1 : -1, w = va ? 0.5 + 0.5 * seg * o : 0.0;
                i.mano[S(l)] = loc({0.62 + 0.26 * w, seg * 0.22, 0.06}), i.gomito[S(l)] = {0.0, seg, 0.6};
                i.piede[S(l)] = loc({-0.74 + 0.30 * w, seg * (0.17 + 0.12 * w), 0.07}), i.punta[S(l)] = 1.35, i.ginocchio[S(l)] = {0.2, seg, -0.5}, i.apertura[S(l)] = seg * 0.5;
            }
            i.sguardo = unita(mix(z.ruota({1, 0, -0.10}), i.sguardo, 0.6 * interesse));
            if (paura > 0.75 && !va) {   // faccia a terra, mani sull'elmetto
                i.sguardo = z.ruota({0.6, 0, -0.8}), i.inclina = 0.02;
                for (int l = 0; l < 2; ++l) i.mano[S(l)] = loc({0.70, (l == 0 ? 1 : -1) * 0.07, 0.30}), i.gomito[S(l)] = {0.6, l == 0 ? 1.0 : -1.0, -0.2};
            } else if (ha_fucile) i.fucile = true, i.arma_p = loc({0.25, -0.34, 0.07}), i.arma_dir = z.ruota({1, 0.05, 0.02}), i.arma_su = z.ruota({0, 0, 1});
            break;
        }
        case Fare::spara: {   // in ginocchio, arma alla spalla, contro ciò che vola
            const V3 d = unita(guarda - (pos + V3{0, 0, 1.0}));
            const double el = std::asin(std::clamp(d.z, -0.3, 0.98));
            i.reclina = -0.10 - 0.10 * el, i.inclina = 0.12 - 0.35 * el, i.bacino = loc({-0.02, 0, 0.47 + fiato});
            i.piede[0] = loc({0.36, 0.10, mis.caviglia}), i.piede[1] = loc({-0.34, -0.12, 0.10}), i.punta[1] = 1.2, i.ginocchio[1] = {0.7, -0.4, -1}, i.ginocchio[0] = {0.5, 0.15, 1}, i.punta[0] = 0;
            const V3 spalla = i.bacino + V3{0, 0, 0.40 * k} + z.ruota(V3{0.10 - 0.12 * el, -0.155, 0.02} * k);
            const double c = ciclo_colpo;   // 0 parte il colpo, poi l'otturatore
            const double rinc = 0.05 * std::exp(-c * 9) * (c < 1 ? 1 : 0);
            imbraccia(spalla - d * rinc, d, {0, 0, 1}, 0.34, 0.74);
            if (c > 0.25 && c < 1) {
                const double w = std::sin(PI * liscio(0.25, 1.0, c));
                i.mano[1] = i.arma_p + i.arma_dir * (0.43 - 0.11 * w) + z.ruota({0, -0.05, 0}) + i.arma_su * 0.02;
            }
            i.sguardo = d;
            break;
        }
        case Fare::soccorre: {
            i.reclina = 0.08, i.inclina = 0.62, i.bacino = loc({-0.05, 0, 0.44 + fiato});
            i.piede[0] = loc({0.22, 0.16, mis.caviglia}), i.piede[1] = loc({-0.40, -0.12, 0.10}), i.punta[1] = 1.2, i.ginocchio[1] = {0.7, -0.3, -1}, i.ginocchio[0] = {0.6, 0.5, 1};
            for (int l = 0; l < 2; ++l) i.mano[S(l)] = guarda + z.ruota({-0.05 + 0.03 * std::sin(r * 5 + l * 2), (l == 0 ? 1 : -1) * 0.08, 0.14 + 0.025 * std::sin(r * 3.7 + l)}), i.gomito[S(l)] = {-0.4, l == 0 ? 0.8 : -0.8, -0.4};
            i.sguardo = unita(guarda - occhi);
            break;
        }
        case Fare::ferito: {   // seduto a terra, si tiene la ferita
            i.reclina = -0.42, i.inclina = 0.75 + 0.05 * std::sin(r * 1.7), i.lato = 0.10, i.bacino = loc({0, 0, 0.13 + fiato});
            i.piede[0] = loc({0.62, 0.14, 0.09}), i.piede[1] = loc({0.72, -0.16, 0.07}), i.ginocchio[0] = {0.2, 0.3, 1}, i.ginocchio[1] = {0.2, -0.3, 1}, i.punta[0] = i.punta[1] = -0.5;
            i.mano[0] = loc({0.16, 0.22, 0.12}), i.mano[1] = loc({0.20, -0.10, 0.28});
            break;
        }
        case Fare::supino: {   // chi è preso al ventre o al petto: sulla schiena, le ginocchia su, le mani lì. Più perde sangue, meno si muove
            const bool rotto0 = corpo.gamba[0] < 0.2, rotto1 = corpo.gamba[1] < 0.2;
            const double vita = liscio(0.3, 0.9, corpo.coscienza), o = std::sin(r * 0.9) * vita;
            i.reclina = -1.46, i.inclina = 0.02 + 0.05 * vita * corpo.dolore * std::sin(r * 1.3), i.lato = 0.10 * o, i.bacino = loc({0, 0, 0.13 + 1.4 * fiato});
            i.piede[0] = loc({rotto0 ? 0.80 : 0.50 + 0.05 * o, 0.15, 0.09}), i.piede[1] = loc({rotto1 ? 0.80 : 0.62 - 0.08 * std::sin(r * 0.6) * vita, -0.16, 0.09});
            i.ginocchio[0] = {0.2, rotto0 ? 0.9 : 0.15, 1}, i.ginocchio[1] = {0.2, rotto1 ? -0.9 : -0.15, 1}, i.punta[0] = rotto0 ? -1.2 : -0.1, i.punta[1] = rotto1 ? -1.2 : -0.1;
            i.mano[0] = loc({-0.10, 0.10, 0.30}), i.mano[1] = loc({-0.12, -0.10, 0.30}), i.gomito[0] = {0.2, 1, -0.3}, i.gomito[1] = {0.2, -1, -0.3};
            i.sguardo = unita(z.ruota({-0.15 + 0.10 * o, 0.45 * std::sin(r * 0.55) * vita, 1}));
            break;
        }
        case Fare::portato: {  // sulla tela, i piedi avanti; ballonzola col passo di chi lo porta
            i.reclina = -1.50, i.inclina = 0.03, i.bacino = loc({0, 0.006 * std::sin(r * 5.6), 0.12 + 0.004 * std::sin(r * 11.2) + fiato});
            for (int l = 0; l < 2; ++l) {
                const double seg = l == 0 ? 1 : -1;
                i.piede[S(l)] = loc({0.84, seg * 0.12, 0.10}), i.ginocchio[S(l)] = {0.2, seg * 0.4, 1}, i.punta[S(l)] = -1.2;
                i.mano[S(l)] = loc({-0.02, seg * 0.12, 0.30}), i.gomito[S(l)] = {0.2, seg, -0.2};
            }
            i.sguardo = unita(z.ruota({-0.1, 0.35 * std::sin(r * 0.4), 1}));
            break;
        }
        case Fare::ruolo: case Fare::siede: i = da_fuori; break;
        case Fare::salta: {
            const double u = std::clamp(salto_t_ / salto_T_, 0.0, 1.0), giu = liscio(0.75, 1.0, u), suo = static_cast<double>(seme % 11) / 10 - 0.5, alza = std::sin(PI * u);   // `suo`: nessuno salta come il vicino
            i.bacino = V3{pos.x, pos.y, pos.z} + z.ruota({0, 0, 0.62 - 0.14 * giu + 0.10 * std::sin(PI * u)}), i.inclina = 0.30 + 0.24 * suo + 0.35 * giu, i.lato = 0.22 * suo * alza;
            for (int l = 0; l < 2; ++l) {
                const double seg = l == 0 ? 1 : -1;
                i.piede[S(l)] = V3{pos.x, pos.y, pos.z} + z.ruota({(0.12 + 0.16 * suo) * seg * (1 - giu) + 0.10, seg * 0.13, 0.09 + 0.16 * std::sin(PI * u) * (l == 0 ? 1.0 : 0.6)});
                i.mano[S(l)] = i.bacino + z.ruota({0.25, seg * (0.38 + 0.15 * alza), 0.42 + (0.20 + 0.26 * suo * seg) * alza}), i.gomito[S(l)] = {-0.5, seg, -0.3};
            }
            if (ha_fucile) i.fucile = true, i.arma_p = i.mano[1] + z.ruota({-0.30, 0, -0.18}), i.arma_dir = unita(z.ruota({0.75, 0.10, 0.55})), i.arma_su = z.ruota({-0.5, 0, 0.8});
            break;
        }
        default: {   // in piedi: il peso passa da una gamba all'altra
            const double o = std::sin(r * 0.37), pe = 0.035 * o;
            i.bacino = loc({0, pe, mis.coscia + mis.gamba + mis.caviglia + 0.016 - 0.008 * std::abs(o)}) + V3{0, 0, fiato};
            i.inclina = 0.02 + (zaino ? 0.06 : 0.0), i.lato = -0.05 * o;
            i.piede[0] = loc({0.03, 0.12, mis.caviglia}), i.piede[1] = loc({-0.05, -0.12, mis.caviglia}), i.apertura = {0.28, -0.32};
            i.mano[0] = i.bacino + z.ruota(V3{0.055, 0.235, -0.088} * k), i.mano[1] = i.bacino + z.ruota(V3{0.035, -0.235, -0.088} * k), i.gomito[0] = {-1, 0.30, -0.2}, i.gomito[1] = {-1, -0.30, -0.2};
            if (ha_fucile) i.fucile = true, i.arma_p = loc({0.12, -0.30, 0.02}), i.arma_dir = unita(z.ruota({-0.02, 0.03, 1})), i.arma_su = z.ruota({-1, 0, 0}), i.mano[1] = loc({0.10, -0.27, 0.92});   // piede-arm
            pianta_[0] = i.piede[0], pianta_[1] = i.piede[1];
        }
    }
    // chi è ferito preme sul male con la mano buona
    if (!macchie.empty() && corpo.emorragia > 0.0012 && fare != Fare::ruolo && fare != Fare::siede && fare != Fare::spara && !(fare == Fare::a_terra && paura > 0.75)) {
        const Macchia& m = macchie.back();
        const std::size_t buona = m.lato > 0 ? 1 : m.lato < 0 ? 0 : (corpo.braccio[0] * corpo.mano[0] > corpo.braccio[1] * corpo.mano[1] ? 0 : 1);
        for (const auto& s : segmenti())
            if (s.membro == m.membro && s.lato == m.lato && corpo.braccio[buona] > 0.4) {
                const V3 d = posa.s[S(s.a)] + (posa.s[S(s.b)] - posa.s[S(s.a)]) * m.t;
                i.mano[buona] = d + unita(d - posa.s[S(SPALLA + static_cast<int>(1 - buona))]) * 0.02 + av * 0.09;
                if (buona == 1) i.fucile = false;
                break;
            }
    }
    for (int l = 0; l < 2; ++l) {   // il braccio rotto pende
        const double b = corpo.braccio[S(l)];
        if (b < 0.3 && fare != Fare::cade) {
            const V3 sp = posa.s[S(SPALLA + l)];
            i.mano[S(l)] = mix(sp + V3{0, 0, -0.50 * k} + av * 0.05 + si * (l == 0 ? 0.03 : -0.03), i.mano[S(l)], b / 0.3);
            if (l == 1 && fare != Fare::a_terra) i.fucile = false;
        }
    }
    return i;
}

void Uomo::passo(double dt, Ambiente& a, double pav) {
    tempo += dt, ciclo_colpo += dt / 2.2, attesa_colpo -= dt;
    paura = std::max(0.0, paura - dt * 0.06), interesse = std::max(0.0, interesse - dt * 0.25), scossa_ = std::max(0.0, scossa_ - dt * 2.5);
    if (!corpo.lesioni.empty() && (macchie.size() < corpo.lesioni.size() || static_cast<int>(tempo * 3) != static_cast<int>((tempo - dt) * 3))) macchie = macchie_di(corpo);
    if (corpo.vivo) {
        const auto e = dissangua(corpo, dt, misto(0.6, 1.0, corpo.ossigeno) * (1 - 0.25 * corpo.dolore), fascia);
        if (e == Esito_f::muore) {
            corpo.vivo = false, corpo.coscienza = 0;
            if (a.cronaca) a.cronaca->scrivi(numero, chi() + ": morto, " + corpo.causa, Evento::Peso::fine);
        }
        corpo.dolore = std::max(0.0, corpo.dolore - dt * 0.01);
        si_cura(dt, a);
    } else if ((morto_da += dt) < 90 && corpo.emorragia > 0) {       // il cuore è fermo: quello che esce ancora, esce per peso
        const double esce = std::min(corpo.sangue, 0.12 * corpo.emorragia * dt * (1 - morto_da / 90));
        corpo.sangue -= esce;
        if (const int k = peggiore(corpo); k >= 0) corpo.lesioni[S(k)].versati += static_cast<float>(esce);
    }
    if (!caduto && (!corpo.vivo || corpo.coscienza <= 0.25) && fare != Fare::siede && fare != Fare::portato) cadi({});
    if (caduto && fermo_a_terra && corpo.vivo && corpo.coscienza > 0.5) rinviene();
    if (caduto) {
        if (!fermo_a_terra)
            for (int g = 0; g < 2; ++g) ossa(dt / 2, pav);
        pos = {posa.s[BACINO].x, posa.s[BACINO].y, pav};
        return;
    }
    // le gambe non reggono: si va giù, e semmai si striscia
    if (const bool ritto = fare == Fare::cammina || fare == Fare::corre || fare == Fare::fermo || fare == Fare::spara; ritto || fare == Fare::a_terra || fare == Fare::ferito) {
        const bool dentro = corpo.ventre || corpo.pompa < 0.9 || corpo.respiro() < 0.75;
        if (corpo.persi && ritto) return void(imposta(corpo.gamba[0] < 0.3 || corpo.gamba[1] < 0.3 ? Fare::supino : Fare::ferito, 0.7));      // chi perde un arto va giù, e si tiene quello che resta
        if (stadio(corpo) >= 3 || corpo.paralisi || (dentro && corpo.dolore > 0.35)) imposta(Fare::supino, 0.8);
        else if (ritto && !cammina_bene() && std::min(corpo.gamba[0], corpo.gamba[1]) < 0.35) imposta(ha_meta && paura > 0.3 ? Fare::striscia : Fare::ferito, 0.7);
    }
    if (fare == Fare::salta) {
        salto_t_ += dt;
        const double u = std::clamp(salto_t_ / salto_T_, 0.0, 1.0);
        pos = mix(salto_da_, salto_a_, liscio(0.0, 1.0, u) * 0.5 + u * 0.5), pos.z = misto(salto_da_.z, salto_a_.z, u * u) + 0.25 * std::sin(PI * u);
        if (u >= 1) pos = salto_a_, imposta(Fare::fermo, 0.3);
    } else if (fare == Fare::cammina || fare == Fare::corre || fare == Fare::striscia || fare == Fare::fermo) {
        V3 va{};
        if (ha_meta) {
            V3 d = meta - pos;
            d.z = 0;
            const double dist = norma(d), v = fare == Fare::striscia ? 0.35 : passo_voluto * (cammina_bene() ? 1.0 : 0.45);
            if (dist < 0.12) ha_meta = false;
            else {
                va = d * (std::min(v, dist * 3) / dist);
                prua += std::clamp(std::remainder(std::atan2(d.y, d.x) - prua, 2 * PI), -5 * dt, 5 * dt);
            }
            if (fare != Fare::striscia) imposta(v > 2.3 ? Fare::corre : Fare::cammina, 0.3);
        } else if (fare != Fare::striscia) imposta(Fare::fermo, 0.35);
        const V3 dv = va - vel;
        vel += dv * std::min(1.0, dt * 5), pos += vel * dt, pos.z = pav;
    } else vel = fare == Fare::ruolo || fare == Fare::siede ? vel_mezzo : V3{};
    Intento i = desidera(dt, pav);
    if (corpo.vivo && !corpo.lesioni.empty() && fare != Fare::ruolo && fare != Fare::siede) tiene_la_ferita(i, 1);
    if (cambio_ < 1 && avviato_) {
        cambio_ = std::min(1.0, cambio_ + dt / durata_);
        Intento p = prima_;
        const Quat z = giro_z(prua);
        auto la = [&](V3 q) { return pos + z.ruota(q); };
        p.bacino = la(p.bacino), p.prua += prua, p.sguardo = z.ruota(p.sguardo);
        for (std::size_t k = 0; k < 2; ++k) p.mano[k] = la(p.mano[k]), p.piede[k] = la(p.piede[k]);
        p.arma_p = la(p.arma_p), p.arma_dir = z.ruota(p.arma_dir), p.arma_su = z.ruota(p.arma_su);
        const double t = cambio_ * cambio_ * (3 - 2 * cambio_);
        i = mescola(p, i, t);
    }
    avviato_ = true;
    if (scossa_ > 0) i.inclina += 0.45 * scossa_ * punto(scossa_dir_, {std::cos(prua), std::sin(prua), 0}), i.lato -= 0.35 * scossa_ * punto(scossa_dir_, {-std::sin(prua), std::cos(prua), 0}), i.bacino.z -= 0.05 * scossa_;
    if (porta)                                             // le mani stanno sulle stanghe
        for (std::size_t l = 0; l < 2; ++l) i.mano[l] = stanghe[l], i.gomito[l] = {-0.4, l ? -0.5 : 0.5, -0.8}, i.fucile = false;
    adesso_ = i;
    for (std::size_t k = 0; k < SNODI; ++k) vecchio_[k] = posa.s[k];
    posa = componi(i, mis);
    if (fare == Fare::ruolo || fare == Fare::siede) pos = {posa.s[BACINO].x, posa.s[BACINO].y, pav}, prua = i.prua;
}

V3 Uomo::ferita_dove(int k) const {
    const Lesione& l = corpo.lesioni[S(k)];
    const AssiMembro t = telaio(l.membro, l.lato);
    const V3 s = sagoma(l.membro);
    const double y = l.membro >= Membro::braccio && l.lato < 0 ? -l.da.y : l.da.y;
    return t.c + t.ax * (l.da.x / s.x * t.semi.x) + t.ay * (y / s.y * t.semi.y) + t.az * (l.da.z / s.z * t.semi.z);
}

// Si preme dove esce il sangue; dopo un po' si trova il pacchetto di medicazione; un laccio lo sa mettere chi l'ha visto fare [S sui tempi]
void Uomo::si_cura(double dt, Ambiente& a) {
    const int k = peggiore(corpo);
    if (k < 0 || corpo.emorragia < 3e-4) return;
    const Lesione& l = corpo.lesioni[S(k)];
    const int l_su = l.membro >= Membro::braccio && l.membro <= Membro::mano ? (l.lato > 0 ? 1 : 0) : -1;      // con quale mano: quella sana
    const double mano = l_su >= 0 ? corpo.braccio[S(l_su)] * corpo.mano[S(l_su)] : std::max(corpo.braccio[0] * corpo.mano[0], corpo.braccio[1] * corpo.mano[1]);
    const bool puo = corpo.coscienza > 0.5 && mano > 0.4 && !caduto && fare != Fare::corre && fare != Fare::spara && fare != Fare::ruolo && fare != Fare::soccorre && fare != Fare::striscia;
    cura = puo || assistito ? cura + dt : std::max(0.0, cura - dt);
    if (!puo && !assistito) return;
    const double pacchetto = 22 + static_cast<double>(seme % 17), laccio = assistito ? 9 : 14 + static_cast<double>(seme % 11);
    fascia = std::max(fascia, cura > pacchetto ? 5.0 : cura > 2 ? 2.2 : 1.0);
    if (cura > laccio && !l.legata && arteriosa(l) && l.membro >= Membro::braccio && (assistito || seme % 5 < 2) && lega(corpo, k) && a.cronaca)
        a.cronaca->scrivi(numero, chi() + (assistito ? ": un compagno gli stringe il laccio" : ": si stringe la cinghia sopra la ferita"), Evento::Peso::nota);
}

// Ha ripreso i sensi: da come è caduto torna un uomo che si muove, sulla schiena o bocconi
void Uomo::rinviene() {
    const V3 b = posa.s[BACINO], p = posa.s[PETTO], su = unita(V3{p.x - b.x, p.y - b.y, 1e-6}), av = posa.petto.ruota({1, 0, 0});
    const bool schiena = av.z > 0;
    caduto = fermo_a_terra = false, vel = {}, pos = {b.x, b.y, pos.z}, prua = std::atan2(su.y, su.x) + (schiena ? PI : 0.0), scossa_ = 0;
    adesso_ = {}, adesso_.bacino = b, adesso_.prua = prua, adesso_.reclina = schiena ? -1.46 : 1.46, adesso_.sguardo = posa.testa.ruota({1, 0, 0});
    for (std::size_t l = 0; l < 2; ++l) {
        adesso_.mano[l] = posa.s[POLSO + l], adesso_.piede[l] = posa.s[CAVIGLIA + l];
        adesso_.punta[l] = schiena ? -1.2 : 1.35, adesso_.ginocchio[l] = {0.2, l ? -0.6 : 0.6, schiena ? 1.0 : -0.5};
    }
    adesso_.fucile = false, ha_fucile = false, avviato_ = true;
    fare = Fare::cade, imposta(schiena || !cammina_bene() ? Fare::supino : Fare::a_terra, 1.6);
}

void Uomo::caricato() {
    if (caduto) rinviene();
    imposta(Fare::portato, 1.6);
}

// Le mani vanno alla ferita; un braccio rotto lo regge l'altro. Chi è solo ogni tanto alza un braccio e chiama
void Uomo::tiene_la_ferita(Intento& i, double quanto) {
    const int k = peggiore(corpo);
    const double r = tempo + static_cast<double>(seme % 97), trema = 0.007 * liscio(4.6, 3.6, corpo.sangue) + 0.004 * corpo.dolore;
    const bool a_terra_ = fare == Fare::ferito || fare == Fare::supino, in_piedi = fare == Fare::cammina || fare == Fare::fermo;
    if (!a_terra_ && !in_piedi) return;
    const Quat z = giro_z(i.prua);
    std::array<double, 2> buona{corpo.braccio[0] * corpo.mano[0], corpo.braccio[1] * corpo.mano[1]};
    for (std::size_t l = 0; l < 2; ++l)
        if (buona[l] < 0.35 && !perduto(corpo, Membro::braccio, l ? -1 : 1)) {        // abbandonato: in grembo, o contro il ventre
            const double seg = l ? -1 : 1;
            const V3 m = fare == Fare::supino ? z.ruota({0.06, seg * 0.34, -0.06}) : z.ruota(V3{0.17, seg * 0.07, in_piedi ? 0.17 : 0.10} * mis.k);
            i.mano[l] = i.bacino + m, i.gomito[l] = fare == Fare::supino ? V3{0, seg, 0.1} : V3{-0.5, seg * 0.6, -1};
            if (l == 1) i.fucile = i.fucile && fare != Fare::fermo;
        }
    if (k < 0 || corpo.emorragia < 1.5e-4) return;
    const Lesione& l = corpo.lesioni[S(k)];
    const V3 dove = ferita_dove(k);
    const bool braccio = l.membro >= Membro::braccio && l.membro <= Membro::mano, lontana = l.membro == Membro::piede || (l.membro == Membro::gamba && fare == Fare::supino);
    if (lontana || norma(dove - posa.s[PETTO]) > 0.95) return;
    const double fiacca = quanto * liscio(0.25, 0.55, corpo.coscienza), chiama = !assistito && a_terra_ && paura < 0.5 && corpo.coscienza > 0.55 && stadio(corpo) < 4 ? liscio(0.90, 0.97, std::sin(r * 0.52)) : 0.0;
    bool prima = true;
    for (std::size_t m = 0; m < 2; ++m) {
        if (buona[m] < 0.35 || (braccio && (m == 0) == (l.lato > 0))) continue;
        if (in_piedi && (!prima || (m == 1 && i.fucile && !braccio))) continue;       // chi cammina ne usa una
        const double seg = m ? -1 : 1;
        const V3 q = dove + V3{trema * std::sin(r * 47 + 2 * static_cast<double>(m)), trema * std::sin(r * 53), 0.03} + z.ruota({0, braccio ? 0.0 : 0.035 * seg, 0});
        i.mano[m] = i.mano[m] + (q - i.mano[m]) * fiacca;
        if (chiama > 0 && prima) i.mano[m] = i.mano[m] + (posa.s[PETTO] + z.ruota({0.12, seg * 0.20, 0.46 + 0.05 * std::sin(r * 5)}) - i.mano[m]) * chiama;
        prima = false;
    }
}

std::vector<Macchia> macchie_di(const Pilota& u) {
    std::vector<Macchia> r;
    for (const auto& l : u.lesioni) {
        if (l.r <= 0 && !l.moncone) continue;                 // rotto dentro: fuori non si vede
        const V3 s = sagoma(l.membro);
        const double largo = inzuppa(l), eta = u.orologio - l.quando, specchio = l.membro >= Membro::braccio && l.lato < 0 ? -1 : 1;
        auto una = [&](V3 p, double k) {
            Macchia m;
            m.membro = l.membro, m.lato = l.lato, m.dove = p, m.eta = eta;
            m.t = std::clamp(0.5 + (l.membro == Membro::addome ? 0.5 : -0.5) * p.z / s.z, 0.0, 1.0), m.giro = std::atan2(p.y * specchio, p.x), m.r = m.meta = std::max(static_cast<double>(l.r) + 0.004, largo * k);
            r.push_back(m);
        };
        if (l.moncone) {                                      // il panno strappato è zuppo tutt'attorno
            const bool polso = l.membro == Membro::mano, cav = l.membro == Membro::piede;
            una({}, 1.0);
            auto& m = r.back();
            m.membro = polso ? Membro::avambraccio : cav ? Membro::gamba : l.membro;
            m.t = polso || cav ? 0.86 : l.membro == Membro::avambraccio ? 0.26 : l.membro == Membro::gamba ? 0.32 : 0.40, m.r = std::max(0.075, m.r);
            if (r.size() > 13) break;
            continue;
        }
        una(l.da, l.passa ? 0.72 : 1.0);
        if (l.passa) una(l.a, 1.0);
        if (r.size() > 13) break;
    }
    return r;
}

void Uomo::cadi(V3 spinta) {
    if (caduto) return;
    caduto = true, fermo_a_terra = false, tono_ = 1, quieto_ = 0, in_mano = 0;
    // in Verlet la velocità è la differenza fra adesso e prima
    const double dt = 1 / 120.0;
    Casuale c(seme * 31 + static_cast<std::uint64_t>(tempo * 1000));
    for (int k = 0; k < SNODI; ++k) {
        const V3 v = (norma(vel) > 0.01 ? vel : V3{}) + spinta * (k == PETTO || k == TESTA || k == SPALLA || k == SPALLA_D ? 1.0 : 0.35) + V3{c.uniforme(-0.4, 0.4), c.uniforme(-0.4, 0.4), 0};
        vecchio_[S(k)] = posa.s[S(k)] - v * dt;
    }
    fare = Fare::cade;
}

// Il corpo che cade: punti pesanti tenuti insieme dalle ossa. Le ginocchia cedono per prime, il busto segue
void Uomo::ossa(double dt, double pav) {
    struct Osso { int a, b; double l, lmin; };   // lmin < 0: lunghezza fissa
    const double k = mis.k;
    const double q = std::hypot(mis.spalle, mis.schiena - 0.045);
    const std::array<Osso, 27> o{{{BACINO, PETTO, mis.schiena, 0.40}, {PETTO, TESTA, mis.collo, -1}, {PETTO, SPALLA, std::hypot(mis.spalle, 0.045), -1}, {PETTO, SPALLA_D, std::hypot(mis.spalle, 0.045), -1},
        {SPALLA, SPALLA_D, 2 * mis.spalle, -1}, {BACINO, SPALLA, q, 0.36}, {BACINO, SPALLA_D, q, 0.36}, {BACINO, ANCA, mis.anche, -1}, {BACINO, ANCA_D, mis.anche, -1}, {ANCA, ANCA_D, 2 * mis.anche, -1},
        {PETTO, ANCA, std::hypot(mis.schiena, mis.anche), 0.40}, {PETTO, ANCA_D, std::hypot(mis.schiena, mis.anche), 0.40}, {SPALLA, GOMITO, mis.braccio, -1}, {SPALLA_D, GOMITO_D, mis.braccio, -1},
        {GOMITO, POLSO, mis.avambraccio, -1}, {GOMITO_D, POLSO_D, mis.avambraccio, -1}, {ANCA, GINOCCHIO, mis.coscia, -1}, {ANCA_D, GINOCCHIO_D, mis.coscia, -1}, {GINOCCHIO, CAVIGLIA, mis.gamba, -1},
        {GINOCCHIO_D, CAVIGLIA_D, mis.gamba, -1}, {CAVIGLIA, PUNTA, std::hypot(mis.piede, mis.caviglia * 0.62), -1}, {CAVIGLIA_D, PUNTA_D, std::hypot(mis.piede, mis.caviglia * 0.62), -1},
        {ANCA, CAVIGLIA, 0.81, 0.30}, {ANCA_D, CAVIGLIA_D, 0.81, 0.30}, {TESTA, BACINO, 0.68, 0.45}, {SPALLA, TESTA, 0.32, 0.20}, {SPALLA_D, TESTA, 0.32, 0.20}}};
    static constexpr double RAGGI[SNODI]{0.115, 0.115, 0.10, 0.07, 0.07, 0.05, 0.05, 0.045, 0.045, 0.09, 0.09, 0.065, 0.065, 0.055, 0.055, 0.035, 0.035};
    tono_ = std::max(0.0, tono_ - dt * 2.2);
    double moto = 0;
    for (int i = 0; i < SNODI; ++i) {
        V3& p = posa.s[S(i)];
        V3 v = (p - vecchio_[S(i)]) * (1 - 0.6 * dt);
        moto = std::max(moto, norma(v) / dt);
        vecchio_[S(i)] = p;
        const double regge = tono_ * (i == GINOCCHIO || i == GINOCCHIO_D ? 0.15 : i == BACINO || i == ANCA || i == ANCA_D ? 0.25 : 0.45);   // i muscoli mollano in mezzo secondo
        p += v + V3{0, 0, -G0 * (1 - regge) * dt * dt};
    }
    for (int giro = 0; giro < 10; ++giro) {
        for (const auto& b : o) {
            V3 d = posa.s[S(b.b)] - posa.s[S(b.a)];
            const double l = std::max(1e-6, norma(d)), su = b.l * k, giu = b.lmin < 0 ? su : b.lmin * k;
            const double err = l > su ? l - su : l < giu ? l - giu : 0.0;
            if (err == 0) continue;
            d = d * (0.5 * err / l);
            posa.s[S(b.a)] += d, posa.s[S(b.b)] -= d;
        }
        for (int i = 0; i < SNODI; ++i) {
            V3& p = posa.s[S(i)];
            const double r = RAGGI[i] * k;
            if (p.z >= pav + r) continue;
            p.z = pav + r;
            V3& w = vecchio_[S(i)];   // attrito: la terra trattiene
            w.x += (p.x - w.x) * 0.30, w.y += (p.y - w.y) * 0.30, w.z = p.z;
        }
    }
    // orientamenti dal posto delle ossa
    const V3 lat = posa.s[SPALLA] - posa.s[SPALLA_D], lab = posa.s[ANCA] - posa.s[ANCA_D], su = posa.s[PETTO] - posa.s[BACINO];
    posa.petto = da_assi(vett(lat, su), su), posa.bacino = da_assi(vett(lab, su), su);
    const V3 st = posa.s[TESTA] - posa.s[PETTO];
    posa.testa = da_assi(vett(lat, st), st);
    if (posa.fucile) {   // l'arma sfugge e cade
        const double terra = pav + 0.05;
        posa.arma_p.z = std::max(terra, posa.arma_p.z - dt * 2.4 * (1 - tono_));
        const double suo = static_cast<double>(seme * 2654435761u % 6283u) / 1000;      // ognuno la perde a modo suo: cade da una parte, e gira
        const V3 via{std::cos(suo), std::sin(suo), 0};
        if (posa.arma_p.z > terra + 0.01) posa.arma_p += via * (0.7 * dt * (1 - tono_)), posa.arma_dir = unita(posa.arma_dir + via * (3.0 * dt));
        posa.arma_dir = unita(mix(posa.arma_dir, V3{posa.arma_dir.x + 0.05 * via.x, posa.arma_dir.y + 0.05 * via.y, 0}, std::min(1.0, dt * 4)));
    }
    quieto_ = moto < 0.12 ? quieto_ + dt : 0;
    if (quieto_ > 0.8) fermo_a_terra = true;
}

bool Uomo::sfiora(const Colpo& c, double corsa, double& t) const {
    const V3 dv = c.v - vel;
    const double v = norma(dv);
    if (v < 30) return false;
    const V3 dir = dv * (1 / v), r = centro() - c.p;
    if (norma(r) > corsa + 1.3) return false;
    t = std::clamp(punto(r, dir), 0.0, corsa);
    if (norma(r - dir * t) > 1.15) return false;
    for (const auto& s : segmenti()) {
        const V3 m = (posa.s[S(s.a)] + posa.s[S(s.b)]) * 0.5, h = (posa.s[S(s.b)] - posa.s[S(s.a)]) * 0.5, q = m - c.p;
        const double k = std::clamp(punto(q, dir), 0.0, corsa);
        const V3 g = c.p + dir * k - m;
        const double u = std::clamp(punto(g, h) / std::max(1e-9, punto(h, h)), -1.0, 1.0);
        if (norma(g - h * u) < s.r * mis.k + 0.03) return true;
    }
    return false;
}

int Uomo::colpisci(Colpo& c, double corsa, Ambiente& a) {
    const V3 dv = c.v - vel;
    const double v = norma(dv);
    if (v < 30) return 0;
    const V3 dir = dv * (1 / v);
    {
        const V3 r = centro() - c.p;
        const double t = std::clamp(punto(r, dir), 0.0, corsa);
        if (norma(r - dir * t) > 1.15) return 0;
    }
    double E = 0.5 * c.massa * v * v;
    struct Via { double t, spesso; const Segmento* s; double lungo; V3 scarto; };
    std::vector<Via> via;
    for (const auto& s : segmenti()) {
        V3 p = posa.s[S(s.a)], q = posa.s[S(s.b)];
        if (s.membro == Membro::torace) q = mix(p, q, 0.52);
        if (s.membro == Membro::addome) q = mix(p, q, 0.42);
        if (s.membro == Membro::collo) q = mix(p, q, 0.55);
        const V3 u = dir * corsa, w = q - p, r = c.p - p;   // il punto più vicino fra traiettoria e osso
        const double A = punto(u, u), e = punto(w, w), f = punto(w, r), cc = punto(u, r), b = punto(u, w), den = A * e - b * b;
        double x = den > 1e-12 ? std::clamp((b * f - cc * e) / den, 0.0, 1.0) : std::clamp(-cc / A, 0.0, 1.0), y = e > 1e-9 ? std::clamp((b * x + f) / e, 0.0, 1.0) : 0.0;
        x = std::clamp((b * y - cc) / A, 0.0, 1.0);
        const V3 sc = c.p + u * x - (p + w * y);
        const double d = norma(sc), rr = s.r * mis.k + c.calibro / 2;
        if (d < rr) via.push_back({x, 2 * std::sqrt(rr * rr - d * d), &s, y, sc});
    }
    std::sort(via.begin(), via.end(), [](const Via& x, const Via& y) { return x.t < y.t; });
    int n = 0;
    Palla b;                       // panno, osso, carne: la stessa materia del pilota
    b.massa = c.massa, b.calibro = c.calibro, b.tipo = c.tipo, b.dir = dir, b.sbanda = c.sbanda;
    for (const auto& k : via) {
        if (E < 20) break;
        if (k.s->membro == Membro::testa && elmetto && k.scarto.z > -0.02) {   // l'elmetto è fatto per pallette e schegge lente, non per le pallottole
            const double regge = italiana(divisa) ? 190 : 420;                 // Adrian leggero, M 17 pesante [S]
            elmetto = false;
            if (E < regge) {
                corpo.coscienza = std::min(corpo.coscienza, 0.45), corpo.dolore = std::min(1.0, corpo.dolore + 0.3), scossa_ = 1, scossa_dir_ = dir;
                if (a.cronaca) a.cronaca->scrivi(numero, chi() + ": l'elmetto lo salva", Evento::Peso::nota);
                c.v *= 0.01;
                return n + 1;
            }
            E -= regge;
        }
        b.v = std::sqrt(2 * E / b.massa), b.p = c.p;
        const Trafitto t = trafiggi(corpo, k.s->membro, k.s->lato, telaio(k.s->membro, k.s->lato), b, *a.caso);
        if (!t.preso) continue;
        const double cede = t.ceduta;
        E = b.energia(), ++n;
        const bool era = corpo.vivo;
        const char* fine = t.fine;
        paura = 1, scossa_ = 1, scossa_dir_ = dir;
        if (era && a.cronaca && (corpo.lesioni.size() <= 1 || corpo.lesioni.back().quando - corpo.lesioni.front().quando > 5)) a.cronaca->scrivi(numero, chi() + ": " + (t.striscio ? "ferita leggera" : gravita(cede, corpo)) + ", " + racconta(t, k.s->membro, k.s->lato), Evento::Peso::danno);
        if (fine && era) {
            corpo.vivo = false, corpo.coscienza = 0, corpo.causa = fine;
            if (a.cronaca) a.cronaca->scrivi(numero, chi() + ": morto, " + fine, Evento::Peso::fine);
        }
    }
    if (n > 0) c.v = dir * std::sqrt(2 * std::max(0.0, E) / c.massa) + vel, c.p = centro() + dir * 1.0 + (c.p + dir * punto(centro() - c.p, dir) - centro());
    if (n > 0 && !caduto && fare != Fare::siede && (!corpo.vivo || corpo.coscienza <= 0.25)) cadi(dir * std::min(2.2, 0.9 + 3500 * c.massa * v / 1000 / 60));
    return n;
}

// Gli assi del membro adesso: davanti, a sinistra, verso il tronco
AssiMembro Uomo::telaio(Membro m, int lato) const {
    const double k = mis.k;
    const V3 s = sagoma(m) * k, su = posa.petto.ruota({0, 0, 1}), giu = posa.bacino.ruota({0, 0, 1});
    auto tronco = [&](const Quat& q, V3 c) { return AssiMembro{c, q.ruota({1, 0, 0}), q.ruota({0, 1, 0}), q.ruota({0, 0, 1}), s}; };
    auto arto = [&](int da, int a, V3 davanti) {
        const V3 p = posa.s[S(da)], q = posa.s[S(a)], z = unita(p - q), y0 = vett(z, davanti), y = norma(y0) > 0.05 ? unita(y0) : unita(vett(z, V3{0.3, 0.2, 1}));
        return AssiMembro{(p + q) * 0.5, vett(y, z), y, z, {s.x, s.y, std::max(0.02, 0.5 * norma(p - q) + 0.02 * k)}};
    };
    const int d = lato < 0 ? 1 : 0;
    const V3 av = posa.bacino.ruota({1, 0, 0}), ap = posa.petto.ruota({1, 0, 0});
    switch (m) {
        case Membro::testa: return tronco(posa.testa, posa.s[TESTA]);
        case Membro::collo: return tronco(posa.petto, posa.s[PETTO] + su * (0.065 * k));
        case Membro::addome: return tronco(posa.bacino, posa.s[BACINO] + giu * (0.07 * k));
        case Membro::braccio: return arto(SPALLA + d, GOMITO + d, ap);
        case Membro::avambraccio: return arto(GOMITO + d, POLSO + d, ap);
        case Membro::mano: {
            const V3 z = unita(posa.s[S(GOMITO + d)] - posa.s[S(POLSO + d)]), y = unita(vett(z, ap + V3{0, 0, 1e-3}));
            return {posa.s[S(POLSO + d)] - z * (0.06 * k), vett(y, z), y, z, s};
        }
        case Membro::coscia: return arto(ANCA + d, GINOCCHIO + d, av);
        case Membro::gamba: return arto(GINOCCHIO + d, CAVIGLIA + d, av);
        case Membro::piede: return arto(CAVIGLIA + d, PUNTA + d, V3{0, 0, 1});
        default: return tronco(posa.petto, posa.s[PETTO] - su * (0.15 * k));
    }
}

void Uomo::onda(V3 centro_s, double kpa, double kg, Ambiente& a) {
    if (kpa < 6) return;
    paura = 1;
    const V3 d = unita(centro() - centro_s + V3{0, 0, 0.6});
    if (corpo.vivo)
        if (const char* fine = scoppio_addosso(corpo, kpa, kg, *a.caso)) {
            corpo.vivo = false, corpo.coscienza = 0, corpo.causa = fine;
            if (a.cronaca) a.cronaca->scrivi(numero, chi() + ": morto, " + fine, Evento::Peso::fine);
        }
    if (kpa > 14 && !caduto && fare != Fare::siede) cadi(d * std::min(9.0, kpa * 0.05));
}

}  // namespace kots
