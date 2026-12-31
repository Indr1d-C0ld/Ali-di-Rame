// La scena a terra: mezzi in marcia, pezzi che sparano, uomini che marciano, si buttano a terra, sparano, soccorrono. E gli scoppi, con le loro schegge.

#include "nucleo/anatomia.hpp"
#include "nucleo/scena.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr int GIRO_UOMINI = 8;   // 60 volte al secondo bastano per le ossa
}  // namespace

int Scena::metti_mezzo(Mezzo m, V3 suolo_, double prua) {
    sgombra(suolo_, suolo_, 5.5);
    m.numero = 1001 + static_cast<int>(mezzi.size());
    const V3 av{std::cos(prua), std::sin(prua), 0}, si{-av.y, av.x, 0};      // su un pendio si sta inclinati come il pendio, non in bolla con una ruota sottoterra
    const double lp = m.scheda().misure.passo / 2, lc = 0.75;
    auto h = [&](V3 d) { return terra(suolo_.x + d.x, suolo_.y + d.y); };
    const double a0 = h(av * lp), a1 = h(av * -lp), b0 = h(si * lc), b1 = h(si * -lc);
    const bool pari = m.scheda().fisso || (std::abs(a0 - a1) < 0.02 && std::abs(b0 - b1) < 0.02);
    m.metti({suolo_.x, suolo_.y, pari ? terra(suolo_.x, suolo_.y) : (a0 + a1 + b0 + b1) / 4}, prua, pari ? V3{0, 0, 1} : unita(vett(av * (2 * lp) + V3{0, 0, a0 - a1}, si * (2 * lc) + V3{0, 0, b0 - b1})));
    m.italiano_ = e_italiana(m.scheda().nazione), m.fermo = false;
    mezzi.push_back(std::move(m));
    return static_cast<int>(mezzi.size()) - 1;
}
int Scena::metti_uomo(Uomo u, V3 p, double prua) {
    u.numero = 2001 + static_cast<int>(uomini.size());
    u.pos = {p.x, p.y, terra(p.x, p.y)}, u.prua = prua;
    u.passo(1e-3, amb, u.pos.z);
    uomini.push_back(std::move(u));
    return static_cast<int>(uomini.size()) - 1;
}
void Scena::equipaggia(int k, bool truppa) {
    auto& m = mezzi[S(k)];
    const bool it = m.italiano_;
    for (std::size_t i = 0; i < m.posti.size(); ++i) {
        auto& p = m.posti[i];
        if (p.uomo >= 0 || (p.ruolo == Ruolo::truppa && !truppa)) continue;
        const Divisa d = m.blindata() ? Divisa::autiere_it : p.ruolo == Ruolo::truppa ? (it ? Divisa::fante_it : Divisa::fante_au) : p.ruolo <= Ruolo::passeggero ? Divisa::autiere_it : it ? Divisa::artigliere_it : Divisa::artigliere_au;
        const int u = metti_uomo(Uomo(d, m.seme * 1000 + i * 17 + 5), m.sede_moto(Moto::telaio).mondo(p.dove), m.prua());
        uomini[S(u)].mezzo = k, uomini[S(u)].posto = static_cast<int>(i), p.uomo = u;
        if (p.ruolo <= Ruolo::passeggero || m.blindata()) uomini[S(u)].elmetto = false;
    }
    for (int g = 0; g < 2; ++g) {   // il primo giro dà i posti, il secondo compone le figure
        m.servizio(uomini, 0, {}, false);
        for (auto& p : m.posti)
            if (p.uomo >= 0) uomini[S(p.uomo)].passo(1.0, amb, per_terra(uomini[S(p.uomo)].pos));
    }
}
int Scena::schiera(Divisa d, int quanti, V3 da, V3 a, std::uint64_t seme) {
    Drappello r;
    r.da = da, r.a = a;
    const double pr = std::atan2(a.y - da.y, a.x - da.x);
    const V3 av{std::cos(pr), std::sin(pr), 0}, si{-av.y, av.x, 0};
    for (const auto& k : ponti) if (const V3 m = (k.a + k.b) * 0.5 - da; std::abs(punto(m, si)) < 6 && punto(m, av) > 0 && punto(m, av) < norma(a - da) + 80) r.larghezza = 1.5;      // si passa sulle tavole: file strette
    for (int i = 0; i < quanti; ++i) {
        Uomo u(d, seme * 100 + static_cast<std::uint64_t>(i));
        u.drappello = static_cast<int>(drappelli.size()), u.fila = i, u.zaino = u.seme % 4 != 0;
        r.uomini.push_back(metti_uomo(std::move(u), da + av * (-(i / 2) * r.distanza - (i % 2) * 0.7) + si * ((i % 2 ? -0.5 : 0.5) * r.larghezza), pr));
    }
    drappelli.push_back(std::move(r));
    return static_cast<int>(drappelli.size()) - 1;
}
int Scena::schiera(Divisa d, int quanti, Percorso via, std::uint64_t seme) {
    const int i = schiera(d, quanti, via.n[0], via.n[1], seme);
    drappelli[S(i)].a = via.n.back(), drappelli[S(i)].via = std::move(via);
    return i;
}
void Scena::manda(int k, const Percorso& via, double velocita) {
    auto& m = mezzi[S(k)];
    m.velocita_voluta = velocita, m.meta = via.n[1], m.ha_meta = true, m.dopo.assign(via.n.begin() + 2, via.n.end());
}

double Scena::per_terra(V3 p) const {
    double z = terra(p.x, p.y);
    if (carta)
        for (const auto& b : basi)
            if (b.campo->acqua && std::abs(p.x - b.campo->x) < 480 && std::abs(p.y - b.campo->y) < 480) z -= Teatro::Campo::fondale(b.u(p), b.v(p));
    for (const auto& k : ponti)
        if (k.sopra(p)) z += k.piano;
    for (const auto& m : mezzi) {
        if (norma(V3{p.x - m.pos.x, p.y - m.pos.y, 0}) > m.raggio()) continue;
        const V3 l = m.q.inversa(p - m.pos) + m.baricentro();
        const double q = m.piano_sotto(l);
        if (q > -1e8 && l.z > q - 0.45) z = std::max(z, m.in_mondo({l.x, l.y, q}).z);
    }
    return z;
}

// Il colpo nel tratto di questo passo: prima ciò che incontra prima, e l'energia che perde è velocità che perde
bool Scena::attraversa(Traccia& c, double corsa) {
    const V3 dir = unita(c.c.v), d = dir * corsa;
    static thread_local std::vector<Mezzo::Taglio> via;
    struct Voce { double t; int mezzo, uomo; Mezzo::Taglio k; };
    static thread_local std::vector<Voce> voci;
    voci.clear();
    for (std::size_t m = 0; m < mezzi.size(); ++m) {
        double q0 = norma(mezzi[m].pos - c.c.p);
        bool vicino = q0 < mezzi[m].raggio() + corsa + 0.5;
        for (const auto& r : mezzi[m].resti) vicino |= norma(r.pos - c.c.p) < r.raggio + corsa + 0.5;
        if (!vicino) continue;
        via.clear(), mezzi[m].tagli(c.c.p, d, via);
        for (const auto& k : via) voci.push_back({k.t0, static_cast<int>(m), -1, k});
    }
    for (std::size_t u = 0; u < uomini.size(); ++u) {
        double t_ = 0;
        if (static_cast<int>(u) != c.uomo && norma(uomini[u].pos - c.c.p) < corsa + 2.6 && uomini[u].sfiora(c.c, corsa, t_)) voci.push_back({t_ / corsa, -1, static_cast<int>(u), {}});
    }
    if (voci.empty()) return false;
    std::stable_sort(voci.begin(), voci.end(), [](const Voce& a, const Voce& b) { return a.t < b.t; });
    const V3 p0 = c.c.p;
    const bool nostro = raggi.osserva >= 0 && (c.tiratore == raggi.osserva || c.di == raggi.osserva);
    struct Scrive {                // quello che un mezzo ha preso si scrive in fondo, tutto insieme: una strada sola
        Scena& z; const Traccia& c; int chi = -1; std::vector<Attraversato> via; Colpo arriva;
        void posa() { if (chi >= 0) z.raggi.colpo(z.t, z.mezzi[S(chi)], arriva, via); chi = -1, via.clear(); }
        ~Scrive() { posa(); }
    } scrive{*this, c, -1, {}, {}};
    for (const auto& w : voci) {
        const double v = norma(c.c.v), E = 0.5 * c.c.massa * v * v;
        if (E < 25) return true;
        if (w.mezzo >= 0) {
            if (c.passato != -1000 - w.mezzo && mezzi[S(w.mezzo)].scheda().sanita()) tira_ = c.tiratore, sulla_croce(mezzi[S(w.mezzo)].pos, true, false), tira_ = -1, c.passato = -1000 - w.mezzo;      // una volta sola, quante assi buchi
            if (c.c.massa > 0.005) impatti.push_back({t, p0 + d * w.t, altrove_.prossimo(), Impatto::Su::ferro, c.c.v, c.c.tipo == Munizione::scheggia});
            const double spesa = mezzi[S(w.mezzo)].trapassa(w.k, p0, d, c.c, E, amb), resta = E - spesa;
            if (nostro) {
                const auto& m = mezzi[S(w.mezzo)];
                if (scrive.chi != w.mezzo) scrive.posa(), scrive.chi = w.mezzo, scrive.arriva = c.c;
                const Sede sd = m.sede(w.k.i);
                if (scrive.via.size() < 40) scrive.via.push_back({w.k.i, sd.dentro(p0 + d * w.k.t0), sd.dentro(p0 + d * w.k.t1), static_cast<float>(spesa), resta < 25 ? Sorte::conficca : Sorte::passa, false});
            }
            if (resta < 25) return true;
            c.c.v = unita(c.c.v) * std::sqrt(2 * resta / c.c.massa);
        } else {
            auto& u = uomini[S(w.uomo)];
            Colpo k = c.c;
            const std::size_t ferite = u.corpo.lesioni.size();
            const bool vivo = u.corpo.vivo;
            if (u.colpisci(k, corsa + 2.0, amb) > 0) {   // tutto il corpo in una volta
                if (nostro) raggi.colpo(t, u, c.c, ferite, vivo);
                if (ferite == 0 && c.tiratore == DA_BLINDATA) u.dalla_blindata = true;
                spruzza(u, ferite, dir);
                c.uomo = w.uomo;
                c.c.v = k.v;
                if (norma(c.c.v) < 60) return true;
            }
        }
    }
    return false;
}

Bagnato Scena::bagnato(double x, double y) const {
    using C = Bagnato::Che;
    Bagnato b;
    const auto qui = amb.suolo->in(x, y);
    b.che = C::asciutto, b.pelo = qui.quota;
    const bool gela = meteo.t0 < -1;
    // il letto: ghiaia e strada non fanno fango; la terra lavorata più del prato
    const double beve = qui.tipo == Terreno::ghiaia ? 0.0 : qui.tipo == Terreno::prato ? 0.75 : 1.0;
    b.fango = gela ? 0.0 : beve * std::clamp(meteo.fango, 0.0, 1.0);
    if (qui.tipo == Terreno::acqua) {
        b.che = C::acqua, b.fondo = 1.2, b.fango = 0.4;
        if (carta) {                                    // un fiume di ghiaia è basso ai bordi e scava nel filo della corrente; la laguna ha un metro d'acqua e il fondo di fango [S]
            const auto q = Teatro::piave().qui(x, y);
            if (q.area >= 0) b.fondo = Teatro::piave().acque[S(q.area)].laguna ? 0.9 : 3.0, b.fango = 0.9;
            else b.fondo = 0.25 + 1.75 * std::clamp(1.1 - Teatro::canale(q), 0.0, 1.0), b.fango = 0.15;
        }
        return b;
    }
    bool pozza = false;
    const Cratere* c = nullptr;
    const double h = crateri.quota(x, y, &pozza, &c);
    if (pozza && c && !gela) return b.che = C::pozza, b.fondo = c->acqua - h, b.largo = c->r, b.pelo = qui.quota + b.fondo, b.fango = std::max(b.fango, 0.8), b;
    if (carta && !gela && beve > 0) b.fango = std::max(b.fango, 0.65 * beve * liscio(1.9, 1.0, falda(x, y)));        // vicino all'argine la terra è molle anche col bel tempo
    if (b.fango > 0.30 && meteo.neve < 2) b.che = C::fango;
    return b;
}
void Scena::granata(V3 p, double kg, double ferro, V3 arrivo, bool ritardo) {
    const Bagnato su = p.z - amb.suolo->in(p.x, p.y).quota < 1.5 ? bagnato(p.x, p.y) : Bagnato{Bagnato::Che::asciutto, 0, 0, 1e9, p.z};
    botti.push_back({t, p, kg, caso.prossimo(), false, {}, ferro, 0, -1, arrivo, ritardo, su});
}

void Scena::terra() {
    // batterie con i pezzi veri: ordini di puntamento, poi spara chi è pronto
    for (auto& b : batterie)
        for (int k : b.mezzi) {
            auto& m = mezzi[S(k)];
            m.art.segue = b.ordine.valido || m.art.segue;
            if (b.ordine.valido) m.punta(b.ordine.dir);
            V3 bocca, dir;
            for (std::size_t q = impatti.size() > 40 ? impatti.size() - 40 : 0; q < impatti.size(); ++q)      // le pallottole battono la piazzola: ci si butta dietro i sacchi, chi più chi meno
                if (t - impatti[q].t < 1.5 * PASSO && norma(impatti[q].p - m.pos) < 7) m.tregua = std::max(m.tregua, 1.8 + 0.6 * (k % 6));
            if ((m.tregua = std::max(0.0, m.tregua - PASSO)) > 0) continue;
            if (b.ordine.valido && m.spara(amb, botti, bocca, dir)) {
                const int mi = m.trova(Organo::mirino);
                b.partito(bocca, dir, m.intero(mi) && m.pezzi[S(mi)].sano > 0.1 ? 1.0 : 3.0);
            }
        }
    for (auto& m : mezzi) m.passo(PASSO, amb, botti);
    for (; letti_ < botti.size(); ++letti_) {
        const Botto b = botti[letti_];
        if (b.vampa) {
            for (auto& u : uomini)
                if (u.mezzo < 0 && norma(u.pos - b.p) < 40) u.interesse = std::max(u.interesse, 0.6);
            continue;
        }
        if (b.benzina > 0) spandi(b.p, b.benzina);
        else if (b.kg > 0.3) accendi_erba(b.p, 0.25);
        if (b.benzina <= 0) {
            tira_ = b.chi, scoppio_sulle_cose(b.p, b.kg);
            if (b.chi >= 0) for (const auto& m : mezzi) if (m.scheda().sanita() && norma(m.pos - b.p) < 3 + 5 * std::cbrt(b.kg)) sulla_croce(m.pos, true, true);
            tira_ = -1;
        }      // la benzina non sfonda: scalda, e i vicini cedono uno dopo l'altro
        if (const auto qui = amb.suolo->in(b.p.x, b.p.y); b.p.z - qui.quota < 0.8 && qui.tipo != Terreno::acqua && b.kg > 0.05) {
            const Orma s = buca(b.p, raggio_buca(b.kg, b.ferro < 0) * (b.ritardo ? 1.35 : 1.0), b.ritardo ? Spoletta::ritardo : Spoletta::pronto, b.arrivo);
            if (s.r >= 0.45) segna(s);
            else cicatrizza(s, 1);                       // un buchetto: domani non si trova più
        }
        for (auto& m : mezzi)
            if (norma(m.pos - b.p) < 45 * std::cbrt(b.kg) + m.raggio()) m.pressione(b.p, b.kg, amb, botti);
        for (auto& u : uomini) {
            const double d = norma(u.centro() - b.p);
            const double chiuso = u.mezzo >= 0 && mezzi[S(u.mezzo)].blindata() && d > 1.5 ? 0.15 : 1.0;      // dietro sei millimetri di ferro l'onda arriva smorzata [S]
            if (d < 60 * std::cbrt(b.kg)) u.onda(b.p, chiuso * sovrapressione(d, b.kg), b.kg, amb), u.paura = std::max(u.paura, 1 - d / 80), u.allarme = std::max(u.allarme, 6.0);
        }
        for (auto& v : corpi)
            if (norma(v.pos - b.p) < std::max(40.0, 16 * std::cbrt(b.kg))) v.pressione(b.p, b.kg, amb);
        // Schegge: migliaia, leste, che l'aria ferma presto. Quante lo dice il metallo, non l'esplosivo: più è grosso il corpo, più grossi i pezzi [C, R39]
        Casuale c(b.seme);
        const double ferro = b.ferro >= 0 ? b.ferro : std::min(40.0, 6.5 * b.kg), media = 0.0035 * std::cbrt(std::max(0.5, ferro) / 8);
        const double sotto = b.su.soffoca(b.kg, b.ritardo);          // quello che l'acqua e il fango si tengono: poche schegge, e quasi tutte in alto
        const int n = std::clamp(static_cast<int>(ferro * (1 - sotto) / (media + 0.0008)), 40, 3000);
        struct Tondo { V3 p; double r; };                       // chi può incontrarle
        static thread_local std::vector<Tondo> chi;
        chi.clear();
        auto vicino = [&](V3 p, double r) { if (norma(p - b.p) < 130 + r) chi.push_back({p - b.p, r}); };
        for (const auto& u : uomini) vicino(u.centro(), 1.4);
        for (const auto& m : mezzi) vicino(m.pos, m.raggio() + 0.5);
        for (const auto& v : corpi) vicino(v.pos, v.raggio() + 1.0);
        // uno scoppio lontano da tutti lo si vede e basta: le schegge che non incontrano nessuno non si contano
        if (chi.empty() && !corpi.empty() && std::none_of(corpi.begin(), corpi.end(), [&](const Velivolo& v) { return !v.lontano && norma(v.pos - b.p) < 1500; })) continue;
        for (int i = 0; i < n; ++i) {
            const double z = c.uniforme(-0.25 + 0.9 * sotto, 1), f = c.uniforme(0, 2 * PI), r = std::sqrt(std::max(0.0, 1 - z * z));
            const V3 d{r * std::cos(f), r * std::sin(f), z};
            const double lesta = c.uniforme(300, 900), pesa = 0.0008 - media * std::log(std::max(1e-4, c.uniforme()));
            if (i >= 220 && std::none_of(chi.begin(), chi.end(), [&](const Tondo& q) {   // le prime battono la campagna; delle altre si seguono solo quelle che vanno verso qualcuno
                    const double lungo = punto(q.p, d);
                    return lungo > -q.r && norma(q.p - d * std::max(0.0, lungo)) < q.r + 0.02 * lungo;
                })) continue;
            Traccia s;
            s.c.p = b.p + d * 0.15 + V3{0, 0, 0.12}, s.c.v = d * lesta;
            s.c.massa = pesa, s.c.k = frena_scheggia(pesa), s.c.calibro = std::cbrt(s.c.massa / 7800 * 1.9), s.c.tipo = Munizione::scheggia, s.vita = 0.6, s.tiratore = -1, s.di = b.chi;
            colpi.push_back(s);
        }
    }
    if (giro_++ % GIRO_UOMINI) return;
    if ((giro_ / GIRO_UOMINI) % 6 == 0) pensa();
    const double dt = PASSO * GIRO_UOMINI;
    const V3 aereo = bersaglio >= 0 && bersaglio < static_cast<int>(corpi.size()) ? corpi[S(bersaglio)].pos : V3{};
    std::vector<V3> occhio_a(mezzi.size(), aereo);   // chi serve al pezzo guarda il bersaglio della sua batteria
    for (const auto& b : batterie)
        if (b.bersaglio >= 0 && b.bersaglio < static_cast<int>(corpi.size()))
            for (int k : b.mezzi) occhio_a[S(k)] = corpi[S(b.bersaglio)].pos;
    for (std::size_t im = 0; im < mezzi.size(); ++im) {
        auto& m = mezzi[im];
        bool paura = false;
        for (const auto& p : m.posti)
            if (p.uomo >= 0) paura |= uomini[S(p.uomo)].allarme > 0;
        const bool guida = !m.posti.empty() && m.posti[0].ruolo == Ruolo::autista && m.posti[0].uomo >= 0 && uomini[S(m.posti[0].uomo)].abile();
        if (!m.scheda().fisso && !m.scheda().cannone.c_e) {   // chi guida tiene la strada
            if (!guida || !m.ha_meta) m.velocita_voluta = 0;
            if (!guida && norma(m.vel) > 0.5) m.sterzo_voluto += 0.02 * std::sin(t + static_cast<double>(m.seme));   // nessuno al volante
            else if (guida && m.ha_meta) {
                const V3 r = m.meta - m.pos;
                const double err = std::remainder(std::atan2(r.y, r.x) - m.prua(), 2 * PI);
                m.sterzo_voluto = std::clamp(err * 1.6, -0.55, 0.55);
                if (std::hypot(r.x, r.y) < 6) { if (m.dopo.empty()) m.ha_meta = false; else m.meta = m.dopo.front(), m.dopo.erase(m.dopo.begin()); }
            }
        }
        m.servizio(uomini, dt, occhio_a[im], paura);
    }
    for (auto& u : uomini) u.passo(dt, amb, per_terra(u.caduto ? u.posa.s[BACINO] : u.pos));
    sanguina(dt);
    for (auto& u : uomini)
        for (const auto& m : mezzi)   // le fiamme scottano
            for (std::size_t i = 0; i < m.pezzi.size(); ++i)
                if (m.pezzi[i].fuoco > 0.35 && u.corpo.vivo && norma(m.sede(static_cast<int>(i)).mondo(m.pezzi[i].cg) - u.centro()) < 0.9 + 0.3 * norma(m.pezzi[i].semi)) {
                    u.corpo.ustioni += dt * 0.05 * m.pezzi[i].fuoco, u.corpo.dolore = std::min(1.0, u.corpo.dolore + dt * 0.4), u.allarme = std::max(u.allarme, 5.0);
                    if (u.corpo.ustioni >= 1) {
                        u.corpo.vivo = false, u.corpo.coscienza = 0, u.corpo.causa = "le ustioni";
                        cronaca.scrivi(u.numero, u.chi() + ": morto, le ustioni", Evento::Peso::fine);
                    }
                }
}

// Quello che il panno non tiene va per terra: gocce in fila se si cammina, una pozza se si resta lì. Un'arteria aperta zampilla a ogni battito
void Scena::sanguina(double dt) {
    for (auto& u : uomini) {
        const int k = peggiore(u.corpo);
        if (k < 0) continue;
        double fuori = 0;
        for (const auto& l : u.corpo.lesioni) fuori += static_cast<double>(l.versati);
        const V3 p = u.ferita_dove(k);
        const std::uint32_t seme = static_cast<std::uint32_t>(u.seme * 97 + static_cast<std::uint64_t>(t * 20));
        if (u.mezzo < 0) {
            const double cola = std::max(0.0, fuori - 0.05) * liscio(0.03, 0.40, fuori) - u.versato, goccia = u.a_terra() ? 0.004 : 0.0015;
            if (cola > goccia) {
                const V3 g{p.x + 0.04 * std::sin(seme * 0.7), p.y + 0.04 * std::cos(seme * 1.3), 0};
                sangue.versa({g.x, g.y, terra(g.x, g.y)}, cola, t, seme), u.versato += cola;
            }
        }
        const Lesione& l = u.corpo.lesioni[S(k)];
        if (!u.corpo.vivo || l.legata || l.flusso < 0.0015f || !arteriosa(l) || u.cura > 2) continue;       // premuta, non zampilla più
        u.battito += dt * u.corpo.polso() / 60;
        if (u.battito < 1) continue;
        u.battito -= 1;
        const double spinta = pressione(u.corpo) * std::exp(-0.08 * (u.corpo.orologio - l.quando));      // il panno e il grumo la smorzano presto [S]
        const V3 via = unita(p - (u.telaio(l.membro, l.lato).c) + V3{0, 0, 0.02});
        if (spinta > 0.12) sangue.schizza({t, p, u.vel + via * (2.3 * spinta) + V3{0, 0, 0.5 * spinta}, static_cast<float>(perde(u.corpo, l) * 60 / std::max(40.0, u.corpo.polso())), false, seme});
    }
}

// Dieci volte al secondo ognuno guarda, ha paura, decide
void Scena::pensa() {
    constexpr double DT = 0.1;
    struct Minaccia { const Velivolo* v = nullptr; double dist = 1e9; } min_[2];   // 0: per gli italiani
    if (a_caccia)
        for (const auto& v : corpi) {
            if (v.rottame || v.fermo) continue;
            auto& m = min_[e_italiana(v.scheda().nazione) ? 1 : 0];
            for (const auto& u : uomini) {
                if (italiana(u.divisa) == e_italiana(v.scheda().nazione) || !u.corpo.vivo) continue;
                const V3 r = u.pos - v.pos;
                const double d = norma(r);
                if (d < m.dist && d < 160 + 2400 * chiaro(v, 0) && (d < 260 || punto(unita(r), unita(v.vel)) > 0.80)) m = {&v, d};
            }
        }
    for (auto& d : drappelli) {   // la testa della colonna avanza se la colonna la segue
        double indietro = 0;
        int n = 0;
        for (int i : d.uomini)
            if (const auto& u = uomini[S(i)]; u.abile() && u.cammina_bene() && u.soccorso < 0) {
                indietro += d.avanti - (u.fila / 2) * d.distanza - (u.fila % 2) * 0.7 - d.metri(u.pos), ++n;
            }
        if (n > 0 && indietro / n < 2.2 && d.avanti < d.lungo()) d.avanti += d.passo * DT;
    }
    for (std::size_t i = 0; i < uomini.size(); ++i) {
        auto& u = uomini[i];
        const auto& mi = min_[italiana(u.divisa) ? 0 : 1];
        if (!u.abile() || u.al_nido) continue;
        for (std::size_t k = impatti.size() > 60 ? impatti.size() - 60 : 0; k < impatti.size(); ++k)
            if (t - impatti[k].t < 0.2 && norma(impatti[k].p - u.pos) < 9) u.paura = 1, u.allarme = std::max(u.allarme, 9.0);
        const double dist = mi.v ? norma(mi.v->pos - u.pos) : 1e9;
        if (dist < 900) u.guarda = mi.v->pos, u.interesse = 1;
        if (dist < 420 + static_cast<double>(u.seme % 160)) u.allarme = std::max(u.allarme, 5.0 + static_cast<double>(u.seme % 40) * 0.1), u.paura = std::max(u.paura, 0.45 + 0.4 * liscio(350, 80, dist));
        u.allarme = std::max(0.0, u.allarme - DT);
        if (u.compito == Compito_t::barella || u.fare == Fare::portato) continue;
        if (u.mezzo >= 0) {   // dal camion si salta giù
            auto& m = mezzi[S(u.mezzo)];
            const Ruolo ru = m.posti[S(u.posto)].ruolo;
            const bool brucia = m.fuoco_massimo() > 0.35, truppa = ru == Ruolo::truppa, a_piedi = truppa && m.zoppo();
            if (ru > Ruolo::truppa ? brucia : (u.allarme > 0 && truppa) || brucia || a_piedi) {
                if (truppa || ru <= Ruolo::passeggero) m.ha_meta = m.ha_meta && !truppa && !brucia, m.velocita_voluta = truppa || brucia ? 0 : m.velocita_voluta;
                if (u.scesa < 0) u.scesa = 0.25 + 0.22 * m.posti[S(u.posto)].indice + 0.012 * static_cast<double>(u.seme % 23);   // uno dopo l'altro, ognuno coi suoi tempi
                if (norma(m.vel) < 1.6 && (u.scesa = std::max(0.0, u.scesa - DT)) <= 0) {
                    const V3 l = m.posti[S(u.posto)].dove;
                    const double lato = l.y >= 0 ? 1 : -1, lar = m.scheda().fisso ? 3.8 : m.scheda().misure.larghezza / 2 + m.scheda().misure.altezza_sponda + 0.9;
                    V3 a = m.in_mondo({l.x, lato * lar, 0});
                    a.z = terra(a.x, a.y);
                    m.posti[S(u.posto)].uomo = -1;
                    u.salta({u.pos.x, u.pos.y, u.posa.s[BACINO].z - 0.5}, a, 0.78 + 0.012 * static_cast<double>(u.seme % 17)), u.scesa = -1, u.attesa_colpo = 2, u.allarme = brucia || u.allarme > 0 ? std::max(u.allarme, 7.0) : 0.0, u.riparato = false;
                }
            } else u.scesa = -1;
            continue;
        }
        if (u.fare == Fare::salta) continue;
        if (u.allarme > 0 && !u.riparato && u.nervi() > 0.12 && u.nervi() < 0.17 && u.paura > 0.4 && u.fare == Fare::fermo) { u.ha_meta = false; continue; }      // c'è chi resta impalato finché la paura non cala
        if (u.allarme > 0 && u.soccorso < 0 && u.fare != Fare::supino) {   // fuori dalla strada, a terra; qualcuno spara
            if (!u.riparato) {
                V3 asse{1, 0, 0};
                if (u.drappello >= 0) { const auto& r = drappelli[S(u.drappello)]; r.posto(r.metri(u.pos), asse); }
                double lato = u.fila % 2 ? -1 : 1;
                if (u.drappello < 0)
                    for (const auto& m : mezzi)
                        if (norma(m.pos - u.pos) < 9) asse = m.q.ruota({1, 0, 0}), lato = punto(u.pos - m.pos, V3{-asse.y, asse.x, 0}) > 0 ? 1 : -1;
                Casuale c(u.seme * 131 + static_cast<std::uint64_t>(t));
                u.riparo = u.pos + V3{-asse.y, asse.x, 0} * (lato * c.uniforme(5, 13) * (u.nervi() < 0.12 ? 3.5 : 1.0)) + asse * c.uniforme(-3, 3), u.riparo.z = terra(u.riparo);
                u.meta = u.riparo, u.ha_meta = true, u.passo_voluto = c.uniforme(3.6, 4.8), u.riparato = true;
                if (u.fare == Fare::a_terra || u.fare == Fare::spara) u.imposta(Fare::fermo, 0.5);
                if (dist < 170) u.ha_meta = false;   // troppo tardi per correre: giù dove si è
            }
            if (!u.ha_meta && u.fare != Fare::ferito && u.fare != Fare::striscia && u.fare != Fare::supino) {
                const bool spara = u.ha_fucile && u.nervi() > 0.62 && dist < 520 && u.mani() > 0.6 && u.paura < 0.97;
                u.imposta(spara ? Fare::spara : Fare::a_terra, spara ? 0.6 : 0.45);
                if (spara && u.attesa_colpo <= 0 && dist < 420 && u.posa.fucile) {
                    const bool it = italiana(u.divisa);
                    const double v0 = it ? 730 : 620;   // Carcano 91, Mannlicher M 95
                    const V3 b = u.posa.arma_p + u.posa.arma_dir * 1.25, m = mi.v->pos + mi.v->vel * (dist / v0 * caso.uniforme(0.2, 1.5));   // chi non ha mai tirato a un aereo
                    V3 d = unita(m - b);
                    d = unita(d + V3{caso.uniforme(-1, 1), caso.uniforme(-1, 1), caso.uniforme(-1, 1)} * 0.070);
                    Traccia s;
                    s.c.p = b, s.c.v = d * v0, s.c.massa = it ? 0.0105 : 0.0158, s.c.calibro = it ? 0.0065 : 0.008, s.c.k = it ? 0.0014 : 0.0013, s.c.sbanda = 0.3, s.vita = 1.5, s.tiratore = -2;
                    colpi.push_back(s), botti.push_back({t, b, 0.003, caso.prossimo(), true, d});
                    u.ciclo_colpo = 0, u.attesa_colpo = caso.uniforme(2.3, 3.6);
                }
            }
            continue;
        }
        u.riparato = false;
        if (u.compito == Compito_t::medicazione) { if (u.fare == Fare::a_terra || u.fare == Fare::spara) u.imposta(Fare::fermo, 0.9); continue; }
        if (u.soccorso >= 0) {   // medica finché serve
            uomini[S(u.soccorso)].assistito = u.fare == Fare::soccorre;
            auto& f = uomini[S(u.soccorso)];
            const V3 c = f.centro();
            if (!f.corpo.vivo || (f.corpo.emorragia < 4e-4 && u.fare == Fare::soccorre)) {
                f.fascia = std::max(f.fascia, 2.0), f.assistito = false, u.soccorso = -1, u.imposta(Fare::fermo, 0.6);
            } else if (std::hypot(c.x - u.pos.x, c.y - u.pos.y) > 0.75) u.meta = c, u.ha_meta = u.fare != Fare::soccorre, u.passo_voluto = 3.0, u.imposta(Fare::fermo, 0.4);
            else u.ha_meta = false, u.guarda = f.corpo.lesioni.empty() ? c : f.ferita_dove(std::max(0, peggiore(f.corpo))), u.interesse = 1, u.prua = std::atan2(c.y - u.pos.y, c.x - u.pos.x), u.imposta(Fare::soccorre, 0.6), f.fascia = std::max(f.fascia, f.cura > 25 ? 7.0 : 3.0);
            continue;
        }
        if (u.fare == Fare::ferito || u.fare == Fare::striscia || u.fare == Fare::supino) continue;
        if (u.cammina_bene() && u.mani() > 0.6) {   // qualcuno vicino sanguina e nessuno se ne occupa?
            double best = 32;
            int chi = -1;
            for (std::size_t j = 0; j < uomini.size(); ++j) {
                const auto& f = uomini[j];
                if (j == i || !f.corpo.vivo || f.corpo.emorragia < 8e-4 || f.mezzo >= 0 || f.fare == Fare::portato || italiana(f.divisa) != italiana(u.divisa) || (f.abile() && f.cammina_bene())) continue;
                bool gia = false;
                for (const auto& o : uomini) gia |= o.soccorso == static_cast<int>(j);
                if (const double d = norma(f.centro() - u.pos); !gia && d < best) best = d, chi = static_cast<int>(j);
            }
            if (chi >= 0) {
                u.soccorso = chi;
                continue;
            }
        }
        if (u.drappello >= 0) {
            const auto& r = drappelli[S(u.drappello)];
            const double mio = r.avanti - (u.fila / 2) * r.distanza - (u.fila % 2) * 0.7, qui = r.metri(u.pos), manca = mio - qui;
            V3 dir;
            const V3 asse = r.posto(mio, dir), si{-dir.y, dir.x, 0}, posto = asse + si * ((u.fila % 2 ? -0.5 : 0.5) * r.larghezza), sto = u.pos;
            const double fuori = std::hypot(posto.x - sto.x, posto.y - sto.y);
            if (r.avanti >= r.lungo() && fuori < 0.6) u.ha_meta = false;
            else if (manca > -1.5) u.meta = posto + dir * (r.avanti < r.lungo() ? 2.6 : 0.0), u.ha_meta = true, u.passo_voluto = std::clamp(r.passo + 0.30 * manca, 0.7, fuori > 9 ? 2.9 : 2.0);
            else u.ha_meta = false;
            if (u.fare == Fare::a_terra || u.fare == Fare::spara) u.imposta(Fare::fermo, 0.8);
        } else if (u.fare == Fare::a_terra || u.fare == Fare::spara) u.imposta(Fare::fermo, 0.8);
    }
}

}  // namespace kots
