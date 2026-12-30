// Il servizio al pezzo e la vita a bordo: a ogni posto un gesto, legato al ciclo del cannone. Chi cade lascia il posto; un altro lo prende, se c'è.

#include "gesti.hpp"
#include "nucleo/mezzo.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }

V3 q_su(double z) { return {0, 0, z}; }
// mani sulle orecchie, bocca aperta: chi sta alla culatta fa così
void orecchie(Intento& i, double piega_, V3 piedi, const Quat& z, double k) {
    const V3 testa = piedi + z.ruota(V3{0.10 + 0.10 * piega_, 0, 1.52 - 0.05 * piega_} * k);
    i.mano[0] = testa + z.ruota({0.01, 0.115, 0}), i.mano[1] = testa + z.ruota({0.01, -0.115, 0});
    i.gomito[0] = {0.3, 1, 0.1}, i.gomito[1] = {0.3, -1, 0.1};
}
}  // namespace

double Mezzo::piano_sotto(V3 l) const {
    double z = -1e9;
    for (const auto& p : pezzi)
        if ((p.tipo == Organo::pianale || (p.tipo == Organo::sponda && scheda_->cannone.c_e)) && p.resto < 0 && std::abs(l.x - p.cg.x) <= p.semi.x + 0.02 && std::abs(l.y - p.cg.y) <= p.semi.y + 0.02) z = std::max(z, p.cg.z + p.semi.z);
    return z;
}

void Mezzo::servizio(std::vector<Uomo>& uomini, double dt, V3 bersaglio, bool minaccia) {
    granate.clear();
    if (blindata()) return a_bordo(uomini);
    const Sede T = sede_moto(Moto::telaio);
    const double pr = prua(), c = art.ciclo, gz = art.el;
    // chi non regge lascia il posto; i posti che contano si coprono con gli uomini degli altri
    for (auto& p : posti)
        if (p.uomo >= 0) {
            auto& u = uomini[S(p.uomo)];
            const bool siede = p.ruolo <= Ruolo::truppa;
            if (u.mezzo < 0 || (!siede && !u.abile())) u.mezzo = u.posto = -1, p.uomo = -1;
        }
    if (art.c_e) {
        static constexpr Ruolo CONTA[]{Ruolo::caricatore, Ruolo::otturatorista, Ruolo::puntatore, Ruolo::brandeggio, Ruolo::graduatore, Ruolo::comandante};
        for (std::size_t j = 0; j < 4; ++j)
            for (std::size_t a = 0; a < posti.size(); ++a) {
                if (posti[a].ruolo != CONTA[j] || posti[a].uomo >= 0) continue;
                for (std::size_t k = 5; k > j; --k) {
                    bool fatto = false;
                    for (std::size_t b = posti.size(); b-- > 0 && !fatto;)
                        if (posti[b].ruolo == CONTA[k] && posti[b].uomo >= 0) {
                            auto& u = uomini[S(posti[b].uomo)];
                            posti[a].uomo = posti[b].uomo, posti[b].uomo = -1, u.posto = static_cast<int>(a), u.sfuma(1.1), fatto = true;
                        }
                    if (fatto) break;
                }
            }
        int n = 0, tutti = 0;
        double mani = 0, paura = 0;
        for (const auto& p : posti)
            if (p.ruolo > Ruolo::truppa) {
                ++tutti;
                if (p.uomo >= 0) ++n, mani += uomini[S(p.uomo)].mani() * liscio(0.3, 0.8, uomini[S(p.uomo)].corpo.coscienza), paura += uomini[S(p.uomo)].paura;
            }
        static constexpr double RESA[]{0, 0.13, 0.30, 0.50, 0.70, 0.85, 0.95, 1.0};   // [S]
        art.abili = n > 0 ? RESA[S(std::clamp(n + 7 - tutti, 0, 7))] * (mani / n) * (1 - 0.3 * paura / n) : 0;
    }
    const V3 d = art.c_e ? verso_canna() : V3{1, 0, 0};
    const double prc = pr + art.az;   // la prua del pezzo
    const V3 dh{std::cos(prc), std::sin(prc), 0}, sin_{-dh.y, dh.x, 0}, cul = art.c_e ? culatta() : pos;
    const V3 vm = vel;
    auto piedi_di = [&](const Posto& p) {   // i serventi girano attorno al pezzo, ma restano sul piano
        V3 l = art.perno + giro_z(art.az).ruota(V3{p.dove.x, p.dove.y, 0} - V3{art.perno.x, 0, 0});
        if (scheda_->fisso) {
            const double r = std::hypot(l.x, l.y), R = scheda_->misure.raggio_piazzola - 0.55;
            if (r > R) l.x *= R / r, l.y *= R / r;
            const double z = piano_sotto({l.x, l.y, 0});
            l.z = z > -1e8 ? z : 0;
        } else {
            const auto& m = scheda_->misure;
            const double L = m.larghezza / 2 + m.altezza_sponda - 0.12, x1 = m.x_muso - 1.12 - 1.25 - 0.62, x0 = m.x_muso - m.lunghezza + 0.55;
            l.x = std::clamp(l.x, x0, x1), l.y = std::clamp(l.y, -L, L);
            // non dentro il piedistallo
            const V3 r{l.x - art.perno.x, l.y, 0};
            if (const double n = norma(r); n < 0.62) l.x = art.perno.x + r.x * 0.62 / std::max(0.05, n), l.y = r.y * 0.62 / std::max(0.05, n);
            l.z = std::max(m.altezza_pianale, piano_sotto(l));
        }
        return T.mondo(l);
    };
    auto fine_granata = [&](double t) { return cul - d * (0.42 * (1 - t) - 0.10 * t); };   // davanti alla culatta, poi dentro
    int turno = art.sparati & 1, n_grad = 0;
    for (const auto& p : posti) n_grad += p.ruolo == Ruolo::graduatore && p.uomo >= 0;
    if (n_grad == 1)
        for (const auto& p : posti)
            if (p.ruolo == Ruolo::graduatore && p.uomo >= 0) turno = p.indice;
    V3 offerta = cul - dh * 0.75 + V3{0, 0, 0.1};   // dove la granata passa di mano
    for (const auto& p : posti)
        if (p.ruolo == Ruolo::graduatore && p.indice == turno && p.uomo >= 0) offerta = piedi_di(p) + dh * 0.42 + sin_ * (p.dove.y > 0 ? -0.05 : 0.25) + V3{0, 0, 1.12};

    for (std::size_t a = 0; a < posti.size(); ++a) {
        auto& p = posti[a];
        if (p.uomo < 0) continue;
        auto& u = uomini[S(p.uomo)];
        const double r = u.tempo + static_cast<double>(u.seme % 97), k = u.mis.k;
        u.vel_mezzo = vm, u.in_mano = 0;
        Corpo cp;
        if (p.ruolo <= Ruolo::truppa) {   // ---- seduti
            const V3 s = T.mondo(p.dove);
            const double pu = pr + p.prua;
            const Quat z = giro_z(pu);
            auto& i = cp.i;
            const bool sta = u.abile();
            const double tre = 0.004 * std::min(2.0, tremito) * std::sin(fase_motore * 2 * PI) + 0.010 * std::sin(r * 3.1) * liscio(1, 6, norma(vel));
            const double buche = 0.05 * std::sin(r * 1.7 + static_cast<double>(a)) * liscio(1, 6, norma(vel));
            i.prua = pu, i.bacino = s + q_su(0.115 * k + tre), i.inclina = sta ? 0.06 + buche : 0.85, i.reclina = sta ? -0.08 : 0.0, i.lato = sta ? buche * 0.7 : 0.35;
            const bool bracc = p.ruolo == Ruolo::truppa;
            const double pav = bracc ? T.mondo({p.dove.x, p.dove.y, scheda_->misure.altezza_pianale}).z : T.mondo({p.dove.x, p.dove.y, 0.93}).z;
            for (int l = 0; l < 2; ++l) {
                const double seg = l == 0 ? 1 : -1;
                const V3 f = s + z.ruota({bracc ? 0.40 + 0.05 * std::sin(static_cast<double>(u.seme) + l) : 0.62, seg * 0.12, 0});
                i.piede[S(l)] = {f.x, f.y, pav + (bracc ? 0.085 : 0.13)}, i.punta[S(l)] = bracc ? 0.0 : -0.45, i.ginocchio[S(l)] = {0.5, seg * 0.15, 1};
                i.mano[S(l)] = s + z.ruota({0.33, seg * 0.13, 0.20}), i.gomito[S(l)] = {-0.5, seg * 0.8, -0.6};
            }
            const double g = 0.5 * std::sin(r * 0.37) + 0.3 * std::sin(r * 0.9);
            i.sguardo = z.ruota({std::cos(g), std::sin(g), 0.02});
            if (!sta) i.sguardo = z.ruota({0.5, 0.2, -0.85});
            else if (minaccia && u.interesse > 0.1) i.sguardo = unita(bersaglio - (s + V3{0, 0, 0.8}));
            if (p.ruolo == Ruolo::autista && sta) {   // le mani seguono la corona del volante
                const int vo = trova(Organo::volante);
                if (intero(vo)) {
                    const V3 c0 = pezzi[S(vo)].cg, asse = unita({-0.62, 0, 0.78}), su = unita(vett({0, 1, 0}, asse)) * -1.0;
                    for (int l = 0; l < 2; ++l) {
                        const double ang = (l == 0 ? 0.95 : -0.95) + std::clamp(sterzo * 7, -1.0, 1.0);
                        i.mano[S(l)] = T.mondo(c0 + su * (0.19 * std::cos(ang)) + V3{0, 1, 0} * (0.19 * std::sin(ang)) + asse * 0.02);
                    }
                }
                if (!minaccia) i.sguardo = z.ruota({1, 0.6 * sterzo + 0.2 * std::sin(r * 0.6), -0.08});
                i.piede[1] = i.piede[1] + z.ruota({0.03 * gas, 0, -0.03 * gas});
            } else if (bracc && sta) {   // il fucile fra le ginocchia
                i.fucile = true, i.arma_p = V3{s.x, s.y, pav + 0.02} + z.ruota({0.36, -0.02, 0}), i.arma_dir = unita(z.ruota({-0.10, 0.02, 1})), i.arma_su = z.ruota({-1, 0, -0.1});
                i.mano[1] = i.arma_p + i.arma_dir * 0.72 + z.ruota({-0.03, 0, 0}), i.mano[0] = i.arma_p + i.arma_dir * 0.86 + z.ruota({-0.03, 0.02, 0});
            } else if (!sta)
                for (int l = 0; l < 2; ++l) i.mano[S(l)] = s + z.ruota({0.42, (l == 0 ? 1 : -1) * 0.22, -0.18});
            u.imposta(Fare::siede, 0.3), u.da_fuori = i;
            continue;
        }
        // ---- al pezzo
        const V3 piedi = piedi_di(p);
        const double via = 1 - liscio(0.0, 0.05, c), botto = c < 0.10 ? 1 - liscio(0.05, 0.10, c) : 0.0;   // il colpo parte: ci si piega dall'altra parte
        const bool attende = c >= 1;
        const Sede tor = sede_moto(Moto::torretta);
        switch (p.ruolo) {
            case Ruolo::puntatore: {
                const int mi = trova(Organo::mirino), vo = trova(Organo::volantino, 1, 0);
                const V3 occ = intero(mi) ? sede(mi).mondo(pezzi[S(mi)].cg) : cul + V3{0, 0, 0.4}, vol = tor.mondo(vo >= 0 ? pezzi[S(vo)].cg : art.perno);
                const double cala = std::clamp(piedi.z + 1.56 * k - occ.z, 0.0, 0.50);
                cp = in_piedi(piedi, prc - 0.12, cala, 0.22, u.mis, r);
                cp.i.mano[1] = intero(vo) ? vol + dh * (0.10 * std::cos(-art.giro_el)) + V3{0, 0, 0.10 * std::sin(-art.giro_el)} + sin_ * 0.05 : cp.i.mano[1];
                cp.i.mano[0] = occ - d * 0.02 + sin_ * 0.06 - V3{0, 0, 0.12};
                cp.i.gomito[0] = {-0.3, 0.9, -0.6}, cp.i.gomito[1] = {-0.7, -0.6, -0.5};
                cp.i.sguardo = d;
                break;
            }
            case Ruolo::brandeggio: {
                const int vo = trova(Organo::volantino, -1, 1);
                const V3 vol = tor.mondo(vo >= 0 ? pezzi[S(vo)].cg : art.perno);
                cp = in_piedi(piedi, prc + 0.35, 0.10, 0.34, u.mis, r);
                for (int l = 0; l < 2; ++l) {
                    const double g = -art.giro_az + PI * l;
                    cp.i.mano[S(l)] = vol + dh * (0.10 * std::cos(g)) + V3{0, 0, 0.10 * std::sin(g)} - sin_ * 0.05;
                }
                cp.i.sguardo = attende || c > 0.8 ? d : unita(vol - piedi - V3{0, 0, 1.5});
                break;
            }
            case Ruolo::caricatore: {
                const double prende = liscio(0.16, 0.30, c) * (1 - liscio(0.34, 0.46, c)), porta = liscio(0.34, 0.50, c), spinge = liscio(0.53, 0.60, c), finito = liscio(0.62, 0.72, c);
                const V3 g = c < 0.32 ? offerta : mix(offerta, fine_granata(0), porta) + (d * 0.52) * spinge;
                const V3 asse = unita(mix(V3{0.15 * dh.x, 0.15 * dh.y, 1}, d, porta));
                const bool mia = c > 0.32 && c < 0.60;
                const double basso = std::clamp(piedi.z + 1.05 * k - cul.z, 0.0, 0.50) * liscio(0.30, 0.48, c) * (1 - 0.8 * finito);
                const double verso_g = std::atan2(offerta.y - piedi.y, offerta.x - piedi.x), verso_c = std::atan2(cul.y - piedi.y, cul.x - piedi.x);
                const double giro = c < 0.16 ? verso_c : verso_c + std::remainder(verso_g - verso_c, 2 * PI) * prende;
                cp = in_piedi(piedi, giro, basso, 0.12 + 0.30 * prende + 0.38 * porta * (1 - finito) - 0.12 * botto, u.mis, r);
                if (prende > 0.05 || mia) {
                    const V3 t = unita(vett(asse, {0, 0, 1}) + V3{1e-4, 0, 0});
                    cp.i.mano[0] = g + asse * 0.20 + t * 0.055 - V3{0, 0, 0.03}, cp.i.mano[1] = g - asse * 0.14 - t * 0.055 - V3{0, 0, 0.03};
                    if (spinge > 0.05) cp.i.mano[1] = g - asse * 0.20;
                }
                if (attende || botto > 0) orecchie(cp.i, attende ? 0.0 : botto, piedi, cp.z, k);
                cp.i.sguardo = unita((prende > 0.4 ? offerta : cul) - (piedi + V3{0, 0, 1.5}));
                if (mia) granate.push_back({g, asse, 0}), u.in_mano = 1;
                break;
            }
            case Ruolo::otturatorista: {
                const double apre = liscio(0.06, 0.10, c) * (1 - liscio(0.17, 0.24, c)), chiude = liscio(0.58, 0.64, c) * (1 - liscio(0.72, 0.80, c)), tira = attende ? 1.0 : via;
                const V3 man = cul + d * 0.12 - sin_ * (0.17 + 0.10 * art.otturatore) + V3{0, 0, 0.05};
                const double basso = std::clamp(piedi.z + 1.10 * k - cul.z, 0.0, 0.48) * std::max(apre, chiude);
                cp = in_piedi(piedi, std::atan2(cul.y - piedi.y, cul.x - piedi.x) + 0.25, basso, 0.10 + 0.30 * std::max(apre, chiude) - 0.15 * tira, u.mis, r);
                const double g = std::max(apre, chiude);
                cp.i.mano[1] = mix(cp.i.mano[1], man, g);
                if (tira > 0.02) {   // la funicella di sparo: tesa, poi lo strappo
                    const V3 fune = cul - sin_ * 0.18;
                    cp.i.mano[1] = mix(cp.i.mano[1], fune + unita(piedi + V3{0, 0, 1.0} - fune) * (attende ? 0.42 : 0.62), tira);
                }
                cp.i.sguardo = unita(cul - (piedi + V3{0, 0, 1.5}));
                break;
            }
            case Ruolo::graduatore: {
                const bool io = p.indice == turno && c > 0.02;
                const double porge = io && !attende ? liscio(0.14, 0.26, c) * (1 - liscio(0.34, 0.44, c)) : 0.0, chino = io ? liscio(0.40, 0.52, c) * (1 - liscio(0.60, 0.72, c)) : 0.0;
                const double prg = std::atan2(cul.y - piedi.y, cul.x - piedi.x);
                cp = in_piedi(piedi, prg + (p.indice ? 0.5 : -0.5) * (1 - porge), 0.42 * chino + 0.03, 0.14 + 0.45 * chino + 0.12 * porge, u.mis, r);
                const V3 petto = cp.loc({0.27, 0.03, 1.12 - 0.42 * chino});
                const bool mano_vuota = io && c >= 0.32 && c < 0.56;
                const V3 g = mix(petto - V3{0, 0, 0.12}, offerta, porge);
                const V3 asse = unita(mix(unita(cp.z.ruota({0.30, 0.25, 1})), V3{0.15 * dh.x, 0.15 * dh.y, 1}, porge));
                if (!mano_vuota) {   // una mano sotto il fondello, l'altra gira la spoletta
                    const double t = std::sin(r * 4.0) * (porge > 0.2 ? 0.0 : 1.0);
                    cp.i.mano[0] = g - asse * 0.20 + cp.z.ruota({0.02, 0.03, -0.02}), cp.i.mano[1] = g + asse * (porge > 0.2 ? 0.12 : 0.36) + cp.z.ruota({-0.02 + 0.03 * t, -0.05, 0.02 * t});
                    granate.push_back({g, asse, r}), u.in_mano = 2;
                    cp.i.sguardo = unita(g + asse * 0.35 - (piedi + V3{0, 0, 1.52 - 0.4 * chino}));
                } else {   // ne prende un'altra dalla riservetta
                    cp.i.mano[0] = cp.loc({0.40, 0.14, 0.62 - 0.15 * chino}), cp.i.mano[1] = cp.loc({0.42, -0.10, 0.60 - 0.15 * chino});
                    cp.i.sguardo = cp.z.ruota({1, 0, -0.9});
                }
                cp.i.gomito[0] = {-0.3, 0.8, -0.7}, cp.i.gomito[1] = {-0.3, -0.9, -0.5};
                break;
            }
            default: {   // il capopezzo: binocolo, poi il braccio alto, poi giù
                const V3 verso = art.segue ? unita(bersaglio - (piedi + V3{0, 0, 1.5})) : dh;
                const double prv = std::atan2(verso.y, verso.x);
                cp = in_piedi(piedi, prv, 0.0, 0.02 - 0.30 * std::max(0.0, verso.z), u.mis, r);
                cp.i.sguardo = verso;
                const V3 occhi = piedi + V3{0, 0, 1.575 * k} + V3{verso.x, verso.y, 0} * 0.04;
                const double alza = c >= 1 ? 1.0 : liscio(0.86, 0.96, c), giu = c < 0.14 ? 1 - liscio(0.08, 0.14, c) : 0.0;
                cp.i.mano[0] = occhi + verso * 0.13 + cp.z.ruota({0, 0.045, 0.0}), cp.i.mano[1] = occhi + verso * 0.13 + cp.z.ruota({0, -0.045, 0.0});
                cp.i.gomito[0] = {-0.1, 0.8, -0.9}, cp.i.gomito[1] = {-0.1, -0.8, -0.9};
                u.in_mano = 3;   // binocolo
                if (alza > 0) cp.i.mano[1] = mix(cp.i.mano[1], cp.loc({0.05, -0.28, 1.98}), alza), cp.i.gomito[1] = {0.2, -1, 0.2};
                if (giu > 0) cp.i.mano[1] = mix(cp.i.mano[1], cp.loc({0.42, -0.22, 1.02}), giu), cp.i.gomito[1] = {-0.4, -0.7, -0.6};
            }
        }
        (void)gz;
        if (u.paura > 0.6 && !attende) cp.i.inclina += 0.25 * (u.paura - 0.6), cp.i.bacino.z -= 0.10 * (u.paura - 0.6);
        u.imposta(Fare::ruolo, 0.6), u.da_fuori = cp.i;
        if (tregua > 0) u.da_fuori.bacino.z -= 0.34, u.da_fuori.inclina += 0.75, u.da_fuori.sguardo = unita(u.da_fuori.sguardo + V3{0, 0, -1.2});
    }
    (void)dt;
}

}  // namespace kots
