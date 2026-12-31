#include "volo.hpp"
#include "tavolo.hpp"
#include "nucleo/clima.hpp"
#include "grafica/cielo.hpp"
#include "grafica/notte.hpp"
#include "nucleo/fronte.hpp"
#include "grafica/rumore.hpp"

#include <algorithm>
#include <cstdio>

namespace kots {

namespace {
constexpr double GIRO_DEL_COLLO = 2.6;         // rad: il collo, più le spalle che girano sul sedile
Scheda leggi(int i) { return Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(i) + ".toml"); }
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Mezzo mezzo(const char* n, std::uint64_t seme, bool munizioni = false) { return Mezzo::costruisci(SchedaMezzo::carica(std::string(KOTS_DATI "/mezzi/") + n + ".toml"), seme, munizioni); }
double verso(double a, double b, double passo) { return a < b ? std::min(b, a + passo) : std::max(b, a - passo); }
}  // namespace

Volo::Volo(int aereo) : grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")), medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")) { ricomincia(aereo); }

void Volo::ricomincia(int aereo, bool campo) {
    sor_.reset();
    aereo_ = aereo, campo_ = campo, vista_ = campo ? vista_ : std::min(vista_, 3), botti_ = impatti_ = spari_letti_ = schizzi_ = 0, spari_ = {}, raffica_ = 0;
    parco_ = {}, siti_[0] = siti_[1] = {};
    z_ = std::make_unique<Scena>(static_cast<std::uint64_t>(17 + aereo));
    z_->ambienta(Teatro::piave());
    fumi_ = std::make_unique<Fumi>(5);
    modelli_.clear(), visti_.clear();
    const Scheda s = leggi(aereo), n = leggi(aereo_nostro(aereo) ? 1 : 0);   // di là c'è sempre un caccia
    z_->metti(Velivolo::costruisci(s, 3), {0, -1500, 1200}, 0.9, s.motore.rotativo ? 42 : s.doppia() ? 33 : 46);
    z_->metti(Velivolo::costruisci(n, 4), {190, -1230, 1230}, 0.9, 44);
    pilota_ = Automatico{}, pilota_.quota = 1200, pilota_.prua = 0.9;
    altro_ = Automatico{}, altro_.quota = 1230, altro_.prua = 0.9;
    if (campo_) {   // due colonne su due strade; ognuno dei due aerei ha davanti quella nemica
        const V3 nostro{-400, -3000, 0}, loro{1500, -1500, 0};
        siti_[0] = schiera_campo(aereo_nostro(aereo), nostro, 1, 11), siti_[1] = schiera_campo(!aereo_nostro(aereo), loro, 0, 23);
        const V3 a = loro + V3{-1050, -260, 230}, b = nostro + V3{-1500, 200, 230};
        const V3 da = loro - a, db = nostro - b;
        z_->corpi.clear(), modelli_.clear();
        z_->metti(Velivolo::costruisci(s, 3), a, std::atan2(da.y, da.x), s.doppia() ? 34 : 45), z_->metti(Velivolo::costruisci(n, 4), b, std::atan2(db.y, db.x), 45);
        pilota_.quota = 230, pilota_.prua = std::atan2(da.y, da.x), altro_.quota = 190;
    }
    base_ = -1, avieri_ = {}, arredi_ = {}, rientra_ = tagliato_ = false;
    {   // anche nel volo libero dietro le linee c'è qualcuno; dove si schierano le truppe di prova si lascia sgombro
        std::vector<V3> libero;
        if (campo_) for (const auto& q : siti_) for (double x = -900; x <= 1400; x += 230) libero.push_back(q.dove + V3{x, 0, 0});
        z_->popola(giorno_di(1918, 5, 20), libero), retrovie_ = {};
    }
    applica_tempo();
    if (dal_campo_ && !campo_) {   // davanti alle tende, a motore freddo
        for (std::size_t i = 0; i < z_->basi.size(); ++i)
            if (z_->basi[i].campo->nome == casa_di(aereo)) base_ = static_cast<int>(i);
        const Base& b = z_->basi[S(base_)];
        auto& v = z_->corpi[0];
        posa_a_terra(v, b.partenza(), b.prua()), v.spegni_e_raffredda();
        auto& lui = z_->corpi[1];
        lui.pos = {b.campo->x + (aereo_nostro(aereo) ? 6000 : -7000), b.campo->y + (aereo_nostro(aereo) ? 12000 : -9000), 1900};
        for (int i = 0; i < 4; ++i) {   // i compagni, parcheggiati
            Velivolo p = Velivolo::costruisci(s, static_cast<std::uint64_t>(40 + i));
            p.pilota.presente = false;
            const int k = z_->metti(std::move(p), {}, 0, 0);
            posa_a_terra(z_->corpi[S(k)], b.linea(3 + i + (i > 1)), b.campo->prua - PI / 2 + 0.03 * (i % 3 - 1)), z_->corpi[S(k)].spegni_e_raffredda();
        }
        avieri_.schiera(*z_, 0, base_, 77);
        for (int g = 0; g < 90; ++g) avieri_.passo(*z_, 1 / 60.0), z_->avanza(1 / 60.0);     // tutti al loro posto
    }
    manetta_ = dal_campo_ && !campo_ ? 0 : 1;
    lui_ = {}, io_ = {}, dietro_ = poppa_ = {}, spia_ = {};
    poppa_.posto = 2, scelto_ = -1, leva_era_ = -1;
    if (s.biposto()) {             // il nostro osservatore, e il pilota automatico che pensa a portarlo in giro
        const V3 p = z_->corpi[0].pos;
        spia_.tappe = {p + V3{5200, 1500, 0}, p + V3{4200, 5600, 0}, p + V3{-1500, 3500, 0}}, spia_.ripete = true, spia_.casa = aereo_nostro(aereo) ? -2.2 : 0.9;
    }
    if (duello_ && !campo_ && !dal_campo_) {      // si comincia a un chilometro, quasi di fronte; chi ha la quota è un caso
        const double g = 0.9 + 0.4 * std::sin(17.0 * (partita_ + aereo)), alto = 120 * std::sin(5.0 + 2.4 * partita_);
        auto &a = z_->corpi[0], &b = z_->corpi[1];
        b.pos = a.pos + V3{950 * std::cos(g + 0.35), 950 * std::sin(g + 0.35), 40 + alto};
        const Quat giro = Quat::asse({0, 0, 1}, g + 2.5 - 0.9);
        b.q = giro * b.q, b.vel = giro.ruota(b.vel);
        lui_.bravura = duello_ == 1 ? 0.22 : duello_ == 2 ? 0.6 : 0.95, lui_.prudenza = duello_ == 3 ? 0.35 : 0.5;
        lui_.bravura = std::clamp(lui_.bravura * pref_.regole.nemici, 0.05, 1.0);
        lui_.casa = aereo_nostro(aereo) ? 0.9 : 0.9 - PI, io_.casa = lui_.casa + PI, io_.bravura = 0.7;   // il nostro di là è il loro di qua
        ++partita_;
    }
    comincia();
}

void Volo::comincia() {
    const V3 f = z_->corpi[0].q.ruota({1, 0, 0});
    camera_ = (V3{f.x, f.y, 0} * -11.5 + V3{0, 0, 2.8}) * largo();
    lento_ = aiutato_ = false, stallo_t_ = 0, istruttore_ = {};
    regola_il_mio();
    bx_ = by_ = bz_ = 0, corsa_ = 1, annuncio_t_ = 0, gin_ = {}, lavagna_ = false, dito_ = 1;
    posto_ = 0, tocco_fino_ = -1, colpi_dietro_ = -1, dietro_visto_.clear(), giu_visto_.clear(), giu_ = false, sgancio_ = 0;
    botte_.clear(), cabine_.clear();
    reg_.apri(*z_), fermi_.clear(), buone_ = 0;
    z_->raggi.osserva = z_->corpi[0].numero;
    if (sor_) reg_.inizio_ora = sor_->ordine.ora, reg_.giorno = sor_->ordine.giorno, reg_.tempo = sor_->ordine.tempo, reg_.solare = sor_->ordine.solare();
    if (obiettivi_) obiettivi_->comincia();
    fotografa();
    ascolto_.azzera(), testa_x_ = testa_y_ = posa_giro_ = posa_alzo_ = 0;
}

void Volo::lezione(Lezione::Tema t, int aereo) {
    const Ordine o = Lezione::ordine(t, aereo);
    sortita(o);
    lez_ = std::make_unique<Lezione>(t, o), aiuto_era_ = aiuto_, aiuto_ = false;      // al posto dell'elenco dei tasti c'è il quaderno
    if (o.da_terra) manetta_ = 0;
}
bool Volo::meta(V3& dove, std::string& nome) const {
    if (lez_) return lez_->meta(dove, nome);
    if (!sor_) return false;
    return dove = sor_->prossima(*z_), nome = sor_->prossima_nome(), true;
}
// Una mano che impedisce lo stallo non può insegnarlo
Regole::Mano Volo::mano() const { return lez_ && (lez_->tema == Lezione::Tema::stallo || lez_->tema == Lezione::Tema::acrobazia) ? Regole::Mano::nessuna : pref_.regole.mano; }

void Volo::sortita(const Ordine& o) {
    if (lez_) aiuto_ = aiuto_era_, lez_.reset();
    aereo_ = o.aereo, campo_ = dal_campo_ = false, duello_ = 0, vista_ = std::min(vista_, 3), botti_ = impatti_ = spari_letti_ = schizzi_ = 0, spari_ = {}, raffica_ = 0;
    parco_ = {}, siti_[0] = siti_[1] = {}, avieri_ = {}, arredi_ = {}, base_ = -1, rientra_ = tagliato_ = auto_ = false;
    fumi_ = std::make_unique<Fumi>(5), visti_.clear();
    sor_ = std::make_unique<Sortita>(o), scritte_ = false;
    sor_->ordine.regole = pref_.regole;
    if (o.duello || o.scenario) z_ = sor_->apri(nullptr);      // un duello sta fuori dalla guerra: niente fronte attorno, niente buche, e all'albo non succede nulla
    else if (fronte_) {            // il mondo si porta a quell'ora: chi è già caduto oggi non lo si incontra, e le sue buche ci sono
        fronte_->porta(o.giorno, o.solare()), sor_->fronte = fronte_;
        Orme tutte = orme_;
        const auto altrui = fronte_->segni(o.solare(), o.meta);
        tutte.tutti.insert(tutte.tutti.end(), altrui.begin(), altrui.end());
        z_ = sor_->apri(&tutte);
    } else z_ = sor_->apri(&orme_);
    cielo_ = std::min(o.tempo, 4), colora_il_tempo(), manetta_ = o.da_terra ? 0 : 1;
    comincia();
}

void Volo::chiudi_i_conti() {
    if (!sor_ || scritte_ || sor_->ordine.duello || sor_->ordine.scenario) return;
    scritte_ = true;
    const auto nuove = raccogli(*z_);
    orme_.tutti.insert(orme_.tutti.end(), nuove.begin(), nuove.end());
    if (fronte_ && racconta_ && !fronte_->registra(libro_fronte_, sor_->racconta(*z_))) std::fprintf(stderr, "il diario del fronte non si è scritto: %s\n", libro_fronte_.c_str());
    if (!libro_orme_.empty() && !Orme::aggiungi(libro_orme_, nuove)) std::fprintf(stderr, "i segni sul terreno non si sono scritti: %s\n", libro_orme_.c_str());
}

void Volo::da_capo() {
    if (lez_) lezione(Lezione::Tema(lez_->tema), aereo_);
    else if (sor_) sortita(Ordine(sor_->ordine));
    else ricomincia(aereo_, campo_);
}

void Volo::preferisce(const Preferenze& p) {
    if (p.aiuto != pref_.aiuto) aiuto_ = p.aiuto;             // in volo si può sempre cambiare: qui vale solo una scelta nuova
    if (p.numeri != pref_.numeri) numeri_ = p.numeri;
    pref_ = p, corsa_ = std::min(corsa_, p.corsa_max);
}

void Volo::corri(int d) {
    if (d > 0 && pref_.corsa_max < 2) return cartello("il tempo svelto è spento nelle impostazioni");
    if (d > 0 && pref_.torna_vero && sor_ && sor_->pericolo(*z_)) return cartello("non adesso: c'è da stare attenti");
    corsa_ = std::clamp(d > 0 ? corsa_ * 2 : corsa_ / 2, 1, pref_.corsa_max);
    cartello(corsa_ > 1 ? "il tempo corre ×" + std::to_string(corsa_) : "tempo vero");
}

int Volo::altro_in_vista() const { return sor_ ? sor_->altro(*z_) : z_->corpi.size() > 1 ? 1 : -1; }

void Volo::motore() {
    Avieri& a = sor_ ? sor_->avieri : avieri_;
    if (a.fase == Avieri::Fase::pronti) a.contatto();
    else if (a.fase == Avieri::Fase::gira) a.via_i_tacchi(), cartello("via i tacchi");
    else if (a.fase == Avieri::Fase::nessuno) cartello(sor_ ? "si è già in volo" : "gli avieri sono a terra: {dal_campo} per partire dal campo");
}
void Volo::rientro() {
    if (lez_) return cartello("a scuola si rientra quando lo dice l'istruttore");
    if (sor_) {                    // si rinuncia, o si è finito: da qui in poi la rotta è quella di casa
        if (sor_->a_casa) auto_ = !auto_, cartello(auto_ ? "automatico" : "ai comandi");
        else sor_->a_casa = true, cartello("si torna a " + sor_->ordine.casa + (auto_ ? "    ci pensa l'automatico" : "    L ancora: l'automatico vi riporta"));
        return;
    }
    rientra_ = !rientra_, auto_ = rientra_ || auto_;
    if (rientra_) {
        if (base_ < 0)             // il campo nostro più vicino
            for (std::size_t i = 0; i < z_->basi.size(); ++i)
                if (z_->basi[i].campo->nostro == e_italiana(mio().scheda().nazione) && z_->basi[i].campo->acqua == mio().scheda().idro() && (base_ < 0 || norma(z_->basi[i].mondo(0, 0) - mio().pos) < norma(z_->basi[S(base_)].mondo(0, 0) - mio().pos))) base_ = static_cast<int>(i);
        pilota_.ricomincia_giro(), cartello("si torna a " + z_->basi[S(base_)].campo->nome);
    }
}
Comandi Volo::da_solo(Velivolo& v) {
    using F = Avieri::Fase;
    if (rientra_ && base_ >= 0 && avieri_.fase != F::pronti) return pilota_.rientra(v, z_->basi[S(base_)]);
    if (base_ >= 0 && avieri_.fase != F::nessuno && !pilota_.in_volo(v, z_->terra(v.pos))) {
        const Base& b = z_->basi[S(base_)];
        Comandi c = v.comandi;
        c.rollio = c.imbardata = 0, c.beccheggio = 1;
        if (avieri_.fase == F::pronti && avieri_.da > 1.5) avieri_.contatto();
        if (avieri_.fase == F::gira) {
            c.manetta = avieri_.da < 4 ? 0.35 : avieri_.da < 7 ? 1.0 : 0.25;     // si scalda, si prova al massimo, si toglie
            bool caldi = true;
            for (int n = 0; n < v.quanti_motori(); ++n) caldi &= v.motore_n(n).calore > (v.motore.rotativo ? 0.07 : 0.12);
            if (avieri_.da > 8 && caldi) avieri_.via_i_tacchi();
            return c;
        }
        if (avieri_.fase < F::liberi && (avieri_.fase != F::via_tacchi || avieri_.da < 2.2)) return c.manetta = 0.25, c;
        return pilota_.decolla(v, b.prua(), b.quota);
    }
    if (dal_campo_ && !duello_) pilota_.quota = 900, pilota_.prua = std::atan2(z_->corpi[1].pos.y - v.pos.y, z_->corpi[1].pos.x - v.pos.x);
    if (v.scheda().biposto()) return spia_.comanda(v, *z_, duello_ ? dietro_.bersaglio : -1);
    return duello_ && !campo_ ? io_.comanda(v, z_->corpi[1], *z_) : pilota_.comanda(v);
}

void Volo::avversario(int quale) { duello_ = std::clamp(quale, 0, 3), ricomincia(aereo_, false); }

// Una fotografia subito, e una migliore un attimo dopo: il fumo si è alzato, il pezzo si è staccato. Se intanto l'aereo è finito a terra resta la prima
void Volo::fotografa() {
    while (fermi_.size() < reg_.momenti.size()) fermi_.push_back(Fermo::di(*z_, *fumi_, reg_, reg_.momenti[fermi_.size()].mira));
    for (; buone_ < fermi_.size(); ++buone_) {
        const Momento& m = reg_.momenti[buone_];
        if (z_->t < m.t + Fermo::attesa(m.azione)) break;
        const auto& v = z_->corpi[0];
        if (Fermo::attesa(m.azione) > 0 && (m.azione == Azione::caduta || m.azione == Azione::nemico_abbattuto || (!v.a_terra && z_->alto(v.pos) > 3))) fermi_[buone_] = Fermo::di(*z_, *fumi_, reg_, m.mira);
    }
}

std::unique_ptr<Rapporto> Volo::rapporto() const {
    Registro r = reg_;
    r.chiudi(*z_);
    if (sor_) r.missione = sor_->scheda(*z_);
    std::vector<Fermo> f = fermi_;
    while (f.size() < r.momenti.size()) f.push_back(Fermo::di(*z_, *fumi_, reg_));
    auto rap = std::make_unique<Rapporto>(std::move(r), std::move(f), Tavolozza::piave());
    Terra te;
    te.cicatrici = z_->terreno(), te.radure = z_->radure;
    auto in_piedi = [](const Orma& s) { return s.che == Orma::Che::casa || s.che == Orma::Che::albero; };
    const double comincia = z_->ora() - z_->t / 3600;
    if (z_->orologio.giorno >= 0)
        for (const Orma& s : orme_.tutti) if (in_piedi(s) && resta(s, z_->orologio.giorno, comincia) > 0) te.cose.push_back({0, s});
    for (const Orma& s : z_->segni) if (in_piedi(s)) te.cose.push_back({(s.ora - comincia) * 3600, s});
    if (sor_ && !sor_->lastre.empty())
        for (const auto& x : z_->retrovie)
            if (std::any_of(sor_->lastre.begin(), sor_->lastre.end(), [&](const Lastra& l) { return std::hypot(l.p.x - x.p.x, l.p.y - x.p.y) < 0.8 * l.alta() + 900; })) te.retrovie.push_back(x);
    rap->terreno(std::move(te));
    if (pref_.raggi > 0 && !z_->raggi.lastre.empty()) rap->raggi(z_->raggi.lastre, sagome(*z_), pref_.raggi > 1 ? SezioneX::Quanto::tutto : SezioneX::Quanto::macchine);
    return rap;
}

void Volo::colora_il_tempo() {
    const Meteo& m = z_->meteo;
    const std::array<double, 7> qui{m.nubi, 0.12 * m.pioggia, 0.05 * m.t0, 0.5 * m.umido, 5 * std::clamp(m.sole.z, -0.22, 0.32), 0.2 * std::min(5.0, m.neve), m.buio() * m.lunare()};
    double cambiato = 0;
    for (std::size_t k = 0; k < qui.size(); ++k) cambiato = std::max(cambiato, std::abs(qui[k] - tinta_[k]));
    if (cambiato < 0.03) return;                   // i colori seguono l'ora e il tempo, un poco alla volta
    tinta_ = qui, pal_ = Tavolozza::col_tempo(m.nubi, m.pioggia, m.t0, m.umido, m.sole.z, m.neve, m.spenta(), m.buio(), m.lunare()), ++tinte_;
}
void Volo::applica_tempo() {                       // il volo libero: un tempo a scelta, col sole di una mattina di maggio
    Meteo m = tempo_numero(cielo_);
    m.cumuli = true, z_->tempo_che_fa(m), colora_il_tempo();
}

Volo::Sito Volo::schiera_campo(bool it, V3 o, int bersaglio, std::uint64_t seme) {
    Sito s;
    s.dove = o;
    z_->strade.push_back({o + V3{-900, 0, 0}, o + V3{1400, 0, 0}, 2.8}), z_->sgombra(o + V3{-900, 0, 0}, o + V3{1400, 0, 0}, 5.0);
    s.drappello = z_->schiera(it ? Divisa::fante_it : Divisa::fante_au, 14, o + V3{16, 0, 0}, o + V3{1200, 0, 0}, seme);
    if (it)
        for (int i = 0; i < 2; ++i) {   // in testa la truppa, dietro le munizioni
            const int k = z_->metti_mezzo(mezzo("fiat_18bl", seme + static_cast<std::uint64_t>(i), i == 1), o + V3{-14.0 - 13 * i, 0, 0}, 0);
            z_->equipaggia(k);
            auto& m = z_->mezzi[S(k)];
            m.velocita_voluta = 1.42, m.meta = o + V3{1200, 0, 0}, m.ha_meta = true;
            if (i == 0) s.camion = k;
        }
    if (it) {                                   // e davanti a tutti un'autoblindo
        const int k = z_->metti_mezzo(mezzo("lancia_1zm", seme + 3), o + V3{52, 0, 0}, 0);
        z_->equipaggia(k), z_->mezzi[S(k)].velocita_voluta = 1.42, z_->mezzi[S(k)].meta = o + V3{1200, 0, 0}, z_->mezzi[S(k)].ha_meta = true;
    }
    std::vector<int> pezzi;
    for (int i = 0; i < 2; ++i) {
        const int k = z_->metti_mezzo(mezzo(it ? "autocannone_75_27_ck" : "cannone_8cm_m5_8", seme + 7 + static_cast<std::uint64_t>(i)), o + V3{34.0 + 26 * i, 24.0 + 5 * i, 0}, it ? 0.25 * (i ? 1 : -1) : 2.4);
        z_->equipaggia(k), pezzi.push_back(k);
    }
    s.pezzo = pezzi[0];
    Batteria b(z_->mezzi[S(pezzi[0])].art.dati, z_->mezzi[S(pezzi[0])].pos, 2, seme);
    b.mezzi = pezzi, b.bersaglio = bersaglio;
    z_->batterie.push_back(std::move(b));
    return s;
}

int Volo::mezzo_in_vista() const {
    if (vista_ == 4) return siti_[0].pezzo;
    const Sito& s = siti_[vista_ == 6 ? 1 : 0];
    return s.camion;   // −1: una colonna di soli fanti
}
V3 Volo::centro_in_vista() const {
    const int k = mezzo_in_vista();
    if (k >= 0) return z_->mezzi[S(k)].pos;
    const auto& d = z_->drappelli[S(siti_[vista_ == 6 ? 1 : 0].drappello)];
    V3 c;
    int n = 0;
    for (int i : d.uomini) c += z_->uomini[S(i)].centro(), ++n;
    return c * (1.0 / n);
}

// Gli stessi danni che il gioco fa da sé, a comando: raffica, fuoco, granate, pezzi che saltano, uomini colpiti
void Volo::danno_terra(int k) {
    const int im = mezzo_in_vista();
    const V3 c = centro_in_vista();
    Mezzo* m = im >= 0 ? &z_->mezzi[S(im)] : nullptr;
    auto stacca = [&](int i) {
        if (m && m->intero(i)) m->stacca(i, V3{0, 1.5, 2.5}, z_->amb);
    };
    switch (k) {
        case 1: raffica_ = 40; break;
        case 2:
            if (m) m->incendia(m->scheda().fisso ? m->trova(Organo::riservetta, 0, 0) : m->trova(Organo::serbatoio), 0.6), z_->cronaca.scrivi(m->numero, m->scheda().sigla + ": prende fuoco", Evento::Peso::grave);
            break;
        case 3: z_->granata({c.x - 1.5, c.y + 6.5, 0.15}, 5.0);   // oltre il mezzo, così il fumo non copre chi guarda
            break;
        case 4: if (m) stacca(m->scheda().fisso ? m->trova(Organo::volantino, 1, 0) : m->trova(Organo::ruota, -1, 0)); break;
        case 5: z_->granata({c.x + 0.6, c.y + 2.6, 0.15}, 5.0); break;
        case 6:
            if (m && m->scheda().fisso) m->art.freno = 0, z_->cronaca.scrivi(m->numero, m->scheda().sigla + ": il freno di rinculo perde", Evento::Peso::grave);
            else if (m) m->perdita_acqua = std::max(m->perdita_acqua, 0.35), z_->cronaca.scrivi(m->numero, m->scheda().sigla + ": il radiatore perde", Evento::Peso::danno);
            break;
        case 7:
            if (m)
                for (int l : {1, 0, -1})
                    for (int i = 0; i < 4; ++i) stacca(m->trova(Organo::telone, l, i));
            if (m && m->art.c_e) stacca(m->trova(Organo::mirino));
            break;
        case 8:   // un colpo solo, a un uomo
            for (auto& u : z_->uomini)
                if (u.corpo.vivo && !u.caduto && norma(u.pos - c) < 9 && (im < 0 || u.mezzo == im)) {
                    const V3 p = u.posa.s[PETTO] + V3{0, 0, -0.16}, da = p + V3{14, -20, 13};
                    Traccia t;
                    t.c.p = da, t.c.v = unita(p - da) * 620, t.vita = 0.5, t.tiratore = -3;
                    z_->colpi.push_back(t);
                    break;
                }
            break;
        case 9: if (m) m->esplode_fra = 0.4; else z_->granata({c.x, c.y, 0.15}, 5.0); break;
        default: break;
    }
}

void Volo::contraerea() {
    if (campo_) return;   // qui ci sono già i pezzi veri
    if (!z_->batterie.empty()) {
        z_->batterie.clear(), visti_.clear();
        return;
    }
    const V3 p = mio().pos;
    for (int k = 0; k < 3; ++k) z_->batterie.emplace_back(!e_italiana(mio().scheda().nazione) ? CK_75_27 : k == 2 ? M14_R : LFA_M5_8, V3{p.x + 900.0 * k - 900, p.y + 1200, 0}, 4, static_cast<std::uint64_t>(80 + k));
}

void Volo::danno(Danno d) {
    if (a_terra()) return danno_terra(static_cast<int>(d) + 1);
    auto& v = z_->corpi[0];
    std::vector<Velivolo> via;
    auto stacca = [&](int i) {
        if (i >= 0 && v.parti[S(i)].attiva && v.pezzi_attivi() > 1) v.spezza(i, z_->amb, via, "colpito");
    };
    switch (d) {
        case Danno::tiranti:
            for (auto& c : v.cavi)
                if (c.tipo == Fune::volo && c.lato > 0 && c.integro) c.integro = false, z_->cronaca.scrivi(v.numero, "tranciato: " + c.nome, Evento::Peso::grave);
            break;
        case Danno::fuoco:
            if (v.serbatoi.empty() || !v.parti[S(v.serbatoi[0].parte)].attiva) break;
            v.serbatoi[0].buchi.push_back({0.3, 9e-5}), v.incendia(v.serbatoi[0].parte, 0.4), z_->cronaca.scrivi(v.numero, "la benzina prende fuoco", Evento::Peso::grave);
            break;
        case Danno::ala: stacca(v.id.sup[1][2]), stacca(v.id.inf[1][2]); break;
        case Danno::ruota: stacca(v.id.ruota[0]); break;
        case Danno::carrello: stacca(v.id.gamba[0]), stacca(v.id.gamba[1]), stacca(v.id.asse); break;
        case Danno::elica: stacca(v.id.pala[0]); break;
        case Danno::acqua:
            if (v.motore.acqua0 > 0) v.motore.perdita_acqua = std::max(v.motore.perdita_acqua, 0.25);
            else v.motore.perdita_olio = std::max(v.motore.perdita_olio, 0.05);
            z_->cronaca.scrivi(v.numero, v.motore.acqua0 > 0 ? "il radiatore perde" : "l'olio se ne va", Evento::Peso::danno);
            break;
        case Danno::pilota: {
            const V3 m = v.parti[S(v.id.torace)].cg + V3{0, 0.02, -0.05}, da = m + V3{-20, 6, 7};
            Colpo q;
            q.p = v.in_mondo(da), q.v = v.vel + v.q.ruota(unita(m - da)) * 640;
            v.colpisci(q, 30, z_->amb);
            break;
        }
        case Danno::coda: stacca(v.trova("equilibratore sinistro")); break;
    }
    for (auto& r : via) r.numero = static_cast<int>(z_->corpi.size()) + 1, z_->corpi.push_back(std::move(r));
}

// Le voci cambiano bocca: chi avvisa, se l'osservatore è chi gioca, è il pilota
static std::string dal_pilota(std::string s, int posto) {
    const std::string CHI = std::string(Velivolo::nome_uomo(posto)) + ": ";
    return s.rfind(CHI, 0) == 0 ? "il pilota: " + s.substr(CHI.size()) : s;
}

bool Volo::alla_mitragliatrice() const {
    if (posto_ < 1 || vista_ != 2 || giu_) return false;
    return PostoDietro::sua(mio(), posto_) && mio().uomo(posto_).presente;
}

void Volo::siedi(int posto) {
    const Arma* m = PostoDietro::sua(mio(), posto);
    posto_ = posto, vista_ = 2, corsa_ = 1, colpi_dietro_ = -1, svelta_ = guida_giro_ = guida_alzo_ = posa_giro_ = posa_alzo_ = 0, tocco_fino_ = -1;
    if (m) mira_giro_ = m->giro, mira_alzo_ = m->alzo;
}

// Dalla barra all'arma, e ritorno; sui grandi si passa per prua e per poppa. Chi si lascia continua da sé
// Fuori dal bordo: da qui si guarda chi scende, l'aereo va per conto suo
void Volo::si_lancia() {
    if (!sor_) return cartello("ci si lancia solo in missione");
    if (const auto s = sor_->si_lancia(*z_); !s.empty()) cartello(s);
}

void Volo::cambia_posto() {
    if (sor_ && sor_->il_nostro_salto(*z_)) return;
    const auto& v = mio();
    const bool grande = v.scheda().grande();
    giu_ = false;
    if (!v.scheda().biposto()) return cartello("qui si vola da soli");
    if (!posto_ && sor_ && sor_->agente == Sortita::Agente::a_bordo) return cartello("dietro siede il passeggero: quel posto è suo");
    std::string vuoto;
    for (int p = posto_ + 1; p <= (grande ? 2 : 1); ++p) {
        if (!PostoDietro::sua(v, p) || !v.uomo(p).presente) { vuoto = grande ? (p == 1 ? "a prua non c'è più nessuno" : "a poppa non c'è più nessuno") : v.scheda().a_prua() ? "davanti non c'è più nessuno" : v.scheda().affiancati() ? "accanto non c'è più nessuno" : "dietro non c'è più nessuno"; continue; }
        siedi(p);
        return cartello((!vuoto.empty() ? vuoto + ". " : std::string()) + (!grande && v.scheda().a_prua() ? (v.scheda().aggiunta ? "a prua, all'arma: topo o frecce per la mira, spazio per il fuoco. Mirando indietro la si porta sul secondo treppiede" : "a prua, all'arma: topo o frecce per la mira, spazio per il fuoco. All'indietro non ci arriva") : !grande && v.scheda().affiancati() ? "accanto, alla mitragliatrice: topo o frecce per la mira, spazio per il fuoco. A sinistra c'è chi pilota" : !grande ? "all'arma dell'osservatore: topo o frecce per la mira, spazio per il fuoco" : p == 1 ? "a prua, in piedi nell'anello: topo o frecce per la mira, spazio per il fuoco" : "a poppa, nella gabbia dietro l'elica: topo o frecce per la mira, spazio per il fuoco"));
    }
    if (!posto_) return cartello(vuoto.empty() ? "qui si vola da soli" : vuoto);
    posto_ = 0, vista_ = 2, manetta_ = v.comandi.manetta, cartello(auto_ ? "ai comandi; vola ancora l'automatico: {automatico} per la barra" : "ai comandi");
}

// Tre manette e tre interruttori: di solito la mano le prende insieme, ma quando un motore cede si lavora con le altre due
void Volo::quale_motore() {
    const auto& v = mio();
    if (posto_ && !giu_) {             // dietro lo stesso tasto è del moschetto
        Moschetto* q = z_->corpi[0].moschetto(posto_);
        if (!q || q->colpi <= 0) return cartello("cartucce per il moschetto non ce n'è più");
        q->voluto = !q->voluto;
        return cartello(q->voluto ? "al moschetto: un colpo, l'otturatore, un altro colpo. {un_motore} per tornare alla mitragliatrice" : "si torna alla mitragliatrice, se spara ancora");
    }
    static constexpr int GIRO[]{1, 0, 2};      // da sinistra a destra
    if (v.quanti_motori() < 2) return cartello("il motore è uno solo");
    if (posto_ || auto_) return cartello(posto_ ? "le manette sono davanti, fra i due piloti" : "alle manette pensa l'automatico: {automatico} per i comandi");
    int k = -1;
    for (int i = 0; i < 3; ++i) if (GIRO[i] == scelto_) k = i;
    scelto_ = scelto_ < 0 ? GIRO[0] : k < 2 ? GIRO[k + 1] : -1, leva_era_ = -1;
    if (scelto_ < 0) return cartello("le tre manette insieme");
    char r[160];
    std::snprintf(r, sizeof r, "motore %s, %s: manetta e contatto sono solo suoi", v.sede_n(scelto_).nome.c_str(), v.comandi.escluso[S(scelto_)] ? "spento" : v.motore_andato(scelto_) ? "fermo" : "acceso");
    cartello(r);
}

// La canna non è una freccia sullo schermo: pesa, e il vento la spinge. Qui si decide solo dove la si vorrebbe; quanto ci mette lo dice Velivolo::brandeggia
void Volo::muovi_mira(double dt, const Tasti& t) {
    const auto& v = mio();
    const Arma* m = PostoDietro::sua(v, posto_);
    if (!m) return;
    const Moschetto* f = v.imbracciato(posto_);
    const double canna_giro = f ? f->giro : m->giro, canna_alzo = f ? f->alzo : m->alzo;
    // chi mira tiene il bersaglio anche se l'aereo gira sotto di lui; chi si guarda attorno gira con l'aereo
    const bool attento = t.fuoco || (posto_ == 2 ? poppa_ : dietro_).bersaglio >= 0 || (sor_ && sor_->pericolo(*z_)) || std::abs(t.rollio) + std::abs(t.beccheggio) + std::abs(t.mira_x) + std::abs(t.mira_y) > 1e-4;
    tiene_ = attento ? std::min(0.85, tiene_ + dt * 2.5) : std::max(0.0, tiene_ - dt * 0.35);
    const V3 a{std::cos(mira_alzo_) * std::cos(mira_giro_), std::cos(mira_alzo_) * std::sin(mira_giro_), std::sin(mira_alzo_)}, fermo = v.q.inversa(prima_q_.ruota(a)), b = unita(a + (fermo - a) * tiene_);
    mira_giro_ = std::atan2(b.y, b.x), mira_alzo_ = std::asin(std::clamp(b.z, -1.0, 1.0));
    const double x = -t.rollio, y = t.diretta ? t.beccheggio : -t.beccheggio;     // la leva si tira per alzare, come il muso; la freccia in su alza
    svelta_ = std::abs(x) + std::abs(y) > 0.05 ? std::min(1.0, svelta_ + dt * 1.5) : 0.0;
    const double quanto = t.diretta ? 1.7 : 0.18 + 1.35 * svelta_ * svelta_;
    auto curva = [&](double q) { return t.diretta ? q * (0.25 + 0.75 * q * q) : q; };
    mira_giro_ += curva(x) * quanto * dt + t.mira_x, mira_alzo_ += curva(y) * 0.8 * quanto * dt + t.mira_y;
    mira_giro_ = canna_giro + std::clamp(std::remainder(mira_giro_ - canna_giro, 2 * PI), -0.45, 0.45);             // non più avanti di quanto la canna possa seguire
    mira_alzo_ = std::clamp(canna_alzo + std::clamp(mira_alzo_ - canna_alzo, -0.35, 0.35), -0.62, 1.30);
    const double k = std::min(1.0, dt * 14);
    guida_giro_ += (0.55 * std::remainder(mira_giro_ - canna_giro, 2 * PI) - guida_giro_) * k, guida_alzo_ += (0.55 * (mira_alzo_ - canna_alzo) - guida_alzo_) * k;
}

// --- chinato sul foro
bool Volo::alle_bombe() const { return !(sor_ && sor_->fotografico()) && (mio().bombe > 0 || al_carico()); }
bool Volo::al_carico() const { return sor_ && sor_->carichi() > 0; }

void Volo::china() {
    if (posto_ != 1) return;
    const auto& u = mio().osservatore;
    if (!u.vivo || u.coscienza < 0.3) return;
    if (giu_) return giu_ = false, vista_ = 2, cartello("all'arma");
    if (!(sor_ && sor_->fotografico()) && !alle_bombe()) return cartello(sor_ && sor_->ordine.compito >= Compito::agente && sor_->ordine.compito < Compito::bombardamento ? "niente più da lasciare, qui sotto" : mio().scheda().bombe.quante > 0 ? "bombe finite: non c'è altro da fare, qui sotto" : "qui sotto non c'è niente da fare");
    giu_ = true, vista_ = 2, corregge_ = 0, scatto_ = su_giu_ = true;
    if (al_carico()) cade_qui_ = sor_->cadrebbe(*z_);
    cartello(al_carico() ? "al foro: spazio tira la leva, il filo dice dove cadrà" : alle_bombe() ? "al traguardo: spazio sgancia, frecce su e giù spostano il filo" : "alla macchina: spazio scatta, frecce per la deriva e il diaframma");
}

double Volo::traguardo() const {
    if (!alle_bombe() && sgancio_ <= 0) return 0;
    const auto& v = mio();
    if (al_carico()) {             // quanto più avanti, lungo la rotta; il vento può portarlo anche indietro
        const V3 av = unita(V3{v.vel.x, v.vel.y, 0}), d = cade_qui_ - v.pos;
        return std::clamp(std::atan2(punto(d, av), std::max(60.0, -d.z)) + corregge_, -0.45, 1.05);
    }
    return std::clamp(Sortita::angolo_di_caduta(std::max(60.0, v.pos.z - z_->terra(v.pos.x, v.pos.y)), v.velocita) + corregge_, 0.05, 1.05);
}

void Volo::dal_foro(double dt, const Tasti& t) {
    const auto& v = mio();
    if (!v.osservatore.vivo || v.osservatore.coscienza < 0.3 || !v.osservatore.presente) { giu_ = false; return; }
    const bool preme = t.fuoco || t.bomba, scatta = preme && !scatto_, ghiera = std::abs(t.beccheggio) > 0.5, gira = ghiera && !su_giu_;
    scatto_ = preme, su_giu_ = ghiera;
    const double su = t.diretta ? t.beccheggio : -t.beccheggio;
    if (al_carico()) cade_qui_ = sor_->cadrebbe(*z_);
    if (alle_bombe()) {
        corregge_ = std::clamp(corregge_ + su * 0.06 * dt, -0.35, 0.35);
        if (scatta) sgancio_ = 0.15, ascolto_.mano(Specie::leva, 1.2, 700), ascolto_.mano(Specie::metallo, 0.8, 420, 0.06);
        return;
    }
    auto& m = sor_->macchina;
    m.deriva = std::clamp(m.deriva - t.rollio * 0.22 * dt + t.mira_x * 0.5, -0.40, 0.40);
    if (gira) {
        m.diaframma = std::clamp(m.diaframma + (su > 0 ? 1 : -1), 0, static_cast<int>(MacchinaAerea::DIAFRAMMI.size()) - 1), ascolto_.mano(Specie::tasto, 0.5, 2600);
    }
    if (!scatta) return;
    if (sor_->scatta(*z_)) {
        ascolto_.mano(Specie::tasto, 1.6, 1900), ascolto_.mano(Specie::tasto, 1.0, 1500, 0.03);
        ascolto_.mano(Specie::leva, 1.1, 620, 0.25 * m.manca), ascolto_.mano(Specie::legno, 0.9, 380, 0.45 * m.manca), ascolto_.mano(Specie::leva, 0.8, 560, 0.85 * m.manca);
    } else cartello(m.finita() ? "lastre finite" : m.incastrata ? "la lastra non scende: ala in piano!" : m.nuovo_magazzino ? "si cambia il magazzino" : "la lastra non è ancora al suo posto");
}

// Il cartoncino coi numeri che servono, la striscia segnata a matita, l'orologio
void Volo::carte_dal_foro(Tela& t) const {
    using rampa::ROSSO, rampa::CIELO;
    const auto& v = mio();
    const double alta = std::max(0.0, v.pos.z - z_->terra(v.pos.x, v.pos.y));
    char r[120];
    std::vector<PostoMacchina::Riga> righe;
    auto vicina = [&](const auto& quote) {
        std::size_t m = 0;
        for (std::size_t i = 1; i < std::size(quote); ++i) if (std::abs(quote[i] - alta) < std::abs(quote[m] - alta)) m = i;
        return m;
    };
    if (sor_ && !sor_->fotografico() && (al_carico() || (sgancio_ > 0 && v.bombe == 0))) {      // ceste e pacchi: conta il vento
        const bool fogli = sor_->ordine.compito == Compito::volantini;
        const V3 d = cade_qui_ - v.pos, w = z_->meteo.vento, m = sor_->ordine.meta - cade_qui_;
        const double sec = std::max(0.0, -d.z) / (fogli ? CADE_UN_FOGLIO : 5.8), fuori = std::hypot(m.x, m.y);
        static const char* const DA[8]{"ponente", "libeccio", "mezzogiorno", "scirocco", "levante", "greco", "tramontana", "maestro"};      // da dove viene, non dove va
        righe.push_back({fogli ? "Un foglio scende di un metro al secondo." : "Una cesta scende di sei metri al secondo.", false});
        std::snprintf(r, sizeof r, "Vento da %s, %.0f metri al secondo", DA[(static_cast<int>(std::lround(std::atan2(w.y, w.x) / (PI / 4))) + 8) % 8], std::hypot(w.x, w.y)), righe.push_back({std::hypot(w.x, w.y) < 0.7 ? "Quasi senza vento" : r, false});
        std::snprintf(r, sizeof r, sec < 100 ? "Da qui: %.0f secondi, cade a %.0f metri" : "Da qui: %.0f minuti, cade a %.0f metri", sec < 100 ? sec : sec / 60, std::hypot(d.x, d.y)), righe.push_back({r, false});
        std::snprintf(r, sizeof r, fuori < 950 ? "Dal posto giusto: %.0f metri" : "Dal posto giusto: %.1f km", fuori < 950 ? std::round(fuori / 10) * 10 : fuori / 1000), righe.push_back({r, fuori < (fogli ? 650 : 130)});
        std::snprintf(r, sizeof r, "%s: %d", fogli ? "Pacchi" : "Ceste", sor_->carichi()), righe.push_back({r, false});
        std::snprintf(r, sizeof r, "%.0f metri", alta);
        return PostoMacchina::cartoncino(t, piccolo_, {8, 384, 226, 148}, r, righe);
    }
    if (alle_bombe() || sgancio_ > 0 || !(sor_ && sor_->fotografico())) {
        constexpr std::array<double, 6> QUOTE{200, 300, 500, 800, 1200, 2000};
        for (std::size_t i = 0; i < QUOTE.size(); ++i) {
            const double g = Sortita::angolo_di_caduta(QUOTE[i], v.velocita);
            std::snprintf(r, sizeof r, "%5.0f m      %2.0f°      %4.0f m prima", QUOTE[i], g / GRADI, QUOTE[i] * std::tan(g)), righe.push_back({r, i == vicina(QUOTE)});
        }
        std::snprintf(r, sizeof r, "filo a %.0f°%s", traguardo() / GRADI, std::abs(corregge_) < 0.004 ? ", come da tabella" : (std::string(", ") + (corregge_ > 0 ? "più avanti di " : "più indietro di ") + std::to_string(static_cast<int>(std::lround(std::abs(corregge_) / GRADI))) + "°").c_str());
        righe.push_back({r, false});
        if (v.bombe > 0) {
            const auto& q = v.scheda().bomba(v.bombe - 1);
            std::snprintf(r, sizeof r, "Ne restano %d. Parte una %s da %.0f kg", v.bombe, q.che == Ordigno::incendiaria ? "incendiaria" : q.che == Ordigno::mina ? "mina" : "bomba a schegge", q.kg);
        } else std::snprintf(r, sizeof r, "Nessuna bomba");
        return PostoMacchina::cartoncino(t, piccolo_, {8, 372, 226, 160}, r, righe);
    }
    const auto& m = sor_->macchina;
    constexpr std::array<double, 5> QUOTE{1000, 1500, 2000, 2500, 3000};
    const double vel = std::hypot(v.vel.x, v.vel.y);
    for (std::size_t i = 0; i < QUOTE.size(); ++i) std::snprintf(r, sizeof r, "%5.0f m   ogni %2.0f s   rilievo %2.0f s", QUOTE[i], m.intervallo(QUOTE[i], vel, 0.2), m.intervallo(QUOTE[i], vel, 0.6)), righe.push_back({r, i == vicina(QUOTE)});
    const int giusto = std::clamp(static_cast<int>(std::lround(MacchinaAerea::luce(z_->meteo, v.pos.z))), 0, 5);
    auto effe = [](int k) { char q[16]; std::snprintf(q, sizeof q, "f/%g", MacchinaAerea::DIAFRAMMI[S(k)]); for (char* c = q; *c; ++c) if (*c == '.') *c = ','; return std::string(q); };
    righe.push_back({"diaframma " + effe(m.diaframma) + (giusto == m.diaframma ? "   va bene" : "   ci vuole " + effe(giusto)), false});
    std::snprintf(r, sizeof r, "%s: %d lastre", m.nome.c_str(), m.restano());
    const Rettangolo c{8, 340, 226, 192};
    PostoMacchina::cartoncino(t, piccolo_, c, r, righe);
    // la striscia, e quello che si è già preso
    const V3 a = sor_->ordine.meta, d = sor_->ordine.meta_b - a, u = unita(d), l{-u.y, u.x, 0};
    const double k = 190 / std::max(1.0, norma(d)), x0 = c.x + 18, y0 = c.y + c.h - 30;
    auto su_carta = [&](V3 p) { return std::pair{x0 + punto(p - a, u) * k, y0 - punto(p - a, l) * k}; };
    const Rettangolo dentro{c.x + 4, c.y + c.h - 58, c.w - 8, 55};
    t.imposta_ritaglio(dentro);
    for (int s : {1, -1}) for (int x = 0; x < 190; ++x) if (x % 6 < 4) t.pixel(static_cast<int>(x0) + x, static_cast<int>(std::lround(y0 - s * 200 * k)), ROSSO.in(2));
    for (const auto& q : sor_->lastre) {
        const auto i = q.impronta();
        for (std::size_t j = 0; j < 4; ++j) {
            const auto [ax, ay] = su_carta(i[j]);
            const auto [bx, by] = su_carta(i[(j + 1) % 4]);
            t.linea(static_cast<int>(std::lround(ax)), static_cast<int>(std::lround(ay)), static_cast<int>(std::lround(bx)), static_cast<int>(std::lround(by)), CIELO.in(1));
        }
    }
    const auto [ix, iy] = su_carta(v.pos);
    const auto [jx, jy] = su_carta(v.pos + V3{v.vel.x, v.vel.y, 0} * 9.0);
    t.linea(static_cast<int>(ix), static_cast<int>(iy), static_cast<int>(jx), static_cast<int>(jy), ROSSO.in(3)), t.rettangolo_pieno(static_cast<int>(ix) - 1, static_cast<int>(iy) - 1, 3, 3, ROSSO.in(3));
    t.togli_ritaglio();
    PostoMacchina::cronometro(t, piccolo_, 66, 80, 54, m.da_scatto > 1e8 ? 0 : m.da_scatto);
}

// Un colpo sulla spalla e un gesto: nel rumore ci si intende così [dossier 10, §5]
void Volo::tocca(const Tasti& t) {
    const int x = t.imbardata > 0.5 ? -1 : t.imbardata < -0.5 ? 1 : 0, s = t.manetta > 0.5 ? 1 : t.manetta < -0.5 ? -1 : 0;     // D: a destra
    const auto& v = mio();
    if (posto_ == 2) {             // fra lui e i piloti ci sono i serbatoi e un motore
        if ((x && x != tocco_x_) || (s && s != tocco_z_)) cartello("da qui i piloti non si toccano: ci arriva solo chi sta a prua");
    } else if ((x && x != tocco_x_) || (s && s != tocco_z_)) {
        const double suolo = z_->terra(v.pos.x, v.pos.y);
        if (!v.pilota.vivo || !v.comandabile()) cartello("il pilota non risponde");
        else if (v.a_terra || v.pos.z - suolo < 160 || (sor_ && sor_->finita(*z_))) cartello("il pilota scuote la testa: non adesso");
        else {
            const bool gia = z_->t < tocco_fino_;
            if (!gia) tocco_prua_ = std::atan2(v.vel.y, v.vel.x), tocco_quota_ = v.pos.z;
            if (x && x != tocco_x_) tocco_prua_ += x * (giu_ ? 4 : 40) * GRADI, cartello(x > 0 ? "il pilota piega a sinistra" : "il pilota piega a destra");
            if (s && s != tocco_z_) tocco_quota_ = std::clamp(tocco_quota_ + s * 150, suolo + 220, v.scheda().storia.tangenza), cartello(s > 0 ? "il pilota sale" : "il pilota scende");
            tocco_fino_ = z_->t + (s ? 20 : 12);
        }
    }
    tocco_x_ = x, tocco_z_ = s;
}

Comandi Volo::guida(Scena& z) {
    auto& v = z.corpi[0];
    const Comandi c = lez_ && !lez_->finita() ? lez_->mostra(z, sor_->avieri) : sor_ ? sor_->da_solo(z) : da_solo(v);
    if (!posto_ || z.t > tocco_fino_ || v.a_terra || !v.comandabile() || !v.gira_qualcosa(30)) return c;
    agli_ordini_.prua = tocco_prua_, agli_ordini_.quota = tocco_quota_, agli_ordini_.velocita = 0.90 * v.scheda().storia.vmax_kmh / 3.6;
    Comandi k = agli_ordini_.comanda(v);
    k.fuoco = false, k.bombe = false, k.contatto = c.contatto, k.rubinetto = c.rubinetto, k.pompa = c.pompa, k.benzina = c.benzina, k.gas = c.gas, k.escluso = c.escluso;
    return k;
}

Cabina& Volo::cabina(const Velivolo& v) { return cabine_.try_emplace(v.origine ? v.origine : v.numero, v.scheda()).first->second; }

// I bossoli della sua arma: a un palmo dagli occhi si vedono
void Volo::bossoli() {
    const auto& v = mio();
    const Arma* m = PostoDietro::sua(v, std::max(1, posto_));
    if (!m) return;
    for (int k = colpi_dietro_ < 0 ? 0 : std::min(3, colpi_dietro_ - m->colpi); k > 0; --k) {
        const V3 ax = m->asse(), lato{-std::sin(m->giro), std::cos(m->giro), 0}, su = vett(ax, lato);
        const bool noi = e_italiana(v.scheda().nazione);        // la Revelli li butta in alto a destra, la Schwarzlose a sinistra
        const double r = z_->t * 61 + m->colpi * 1.7;
        const V3 da = m->culla() + (noi ? ax * -0.12 + lato * -0.03 + su * 0.13 : ax * -0.20 + lato * 0.06 + su * 0.07), via = noi ? ax * -0.6 + lato * (-1.7 + 0.4 * std::sin(r)) + su * (1.9 + 0.4 * std::cos(r)) : ax * -0.4 + lato * (2.3 + 0.4 * std::sin(r)) + su * (0.6 + 0.3 * std::cos(r));
        fumi_->s.push_back({v.in_mondo(da), v.vel + v.q.ruota(via), 0, 0.9, 0.011, 0.011, 1.0, Fumo::bossolo_ottone, static_cast<std::uint32_t>(m->colpi * 7 + 1)});
    }
    colpi_dietro_ = m->colpi;
    if (const Moschetto* q = v.imbracciato(std::max(1, posto_)); q && q->attesa > 0 && bossolo_moschetto_ != q->colpi && q->attesa < 0.55 * Moschetto::CICLO) {      // la mano tira indietro: il bossolo salta a destra
        const V3 lato{-std::sin(q->giro), std::cos(q->giro), 0}, su = vett(q->asse(), lato);
        bossolo_moschetto_ = q->colpi, fumi_->s.push_back({v.in_mondo(q->occhio() + q->asse() * 0.36 - su * 0.03), v.vel + v.q.ruota(lato * -1.8 + su * 1.6 - q->asse() * 0.4), 0, 0.9, 0.011, 0.011, 1.0, Fumo::bossolo_ottone, static_cast<std::uint32_t>(q->colpi * 7 + 3)});
    }
    if (const Moschetto* q = v.imbracciato(posto_); alla_mitragliatrice() && (q ? q->coperta : m->coperta) && cartello_t_ <= 0) cartello("non si spara: in mezzo c'è il vostro aereo");
}

void Volo::regola_il_mio() { mio_().mai_inceppa = !pref_.regole.inceppa, mio_().nastri_senza_fine = pref_.regole.nastri_senza_fine; }

// Un nome e una distanza sopra chi è vicino; e, per chi impara, la crocetta dove mandare i colpi: il punto dove lui sarà quando arrivano
void Volo::segni(Pittore& p) {
    if (pref_.regole.segni == Regole::Segni::nessuno || a_terra() || chinato()) return;
    const auto& v = z_->corpi[0];
    Tela& t = p.tela();
    const Velivolo* bersaglio = nullptr;
    double d_ = 450;
    for (const auto& c : z_->corpi) {
        if (&c == &v || c.lontano || c.rottame || c.a_terra || !c.pilota.presente) continue;
        const double d = norma(c.pos - p.occhio().pos);
        const bool suo = e_italiana(c.scheda().nazione) != e_italiana(v.scheda().nazione);
        double x = 0, y = 0, z = 0;
        if (d > 3000 || (z_->amb.meteo && z_->meteo.velo(v.pos, c.pos) > 0.7) || !p.occhio().proietta(c.pos + V3{0, 0, 2.6 + d * 0.012}, x, y, z)) continue;
        if (x < 40 || x > LARGHEZZA_TELA - 40 || y < 20 || y > ALTEZZA_TELA - 60) continue;
        piccolo_.disegna(t, static_cast<int>(x), static_cast<int>(y) - 8, c.scheda().nome + (d > 950 ? "  " + std::to_string(static_cast<int>(std::lround(d / 100))) + "00 m" : "  " + std::to_string(static_cast<int>(std::lround(d / 10))) + "0 m"), suo ? 5 : 1, Allinea::centro, 0);
        if (suo && d < d_ && punto(unita(c.pos - v.pos), v.q.ruota({1, 0, 0})) > 0.75) d_ = d, bersaglio = &c;
    }
    if (pref_.regole.segni != Regole::Segni::anticipo || !bersaglio || vista_ != 2 || posto_) return;
    const Arma* a = nullptr;
    for (const auto& q : v.armi) if (!q.mobile && !a) a = &q;
    if (!a) return;
    double tempo = 0;
    V3 la = bersaglio->pos;
    for (int i = 0; i < 4; ++i) tempo = norma(la - v.pos) / std::max(200.0, a->v0 + v.velocita) * (1 + 0.5 * a->k * norma(la - v.pos)), la = bersaglio->pos + (bersaglio->vel - v.vel) * tempo + V3{0, 0, 0.5 * G0 * tempo * tempo};
    double x = 0, y = 0, z = 0;
    if (!p.occhio().proietta(la, x, y, z)) return;
    const int cx = static_cast<int>(x), cy = static_cast<int>(y);
    for (int k = 3; k <= 7; ++k)
        for (const auto& [dx, dy] : {std::pair{k, 0}, std::pair{-k, 0}, std::pair{0, k}, std::pair{0, -k}}) t.pixel(cx + dx + 1, cy + dy + 1, 0), t.pixel(cx + dx, cy + dy, 5);
}

void Volo::avanza(double dt, const Tasti& t) {
    // La mano non è istantanea: la barra arriva in un quarto di secondo e torna da sola
    // con una leva vera segue la mano di chi gioca: quattro centesimi di secondo da un fondo corsa al centro, lo stretto necessario perché i cavi non scattino
    const double svelta = t.diretta ? 25.0 : 0.0, mano = pref_.barra;
    if (pref_.ritmo < 0.995) lento_ = true;
    if (pref_.regole.agevolate()) aiutato_ = true;
    regola_il_mio();
    bx_ = verso(bx_, t.rollio, dt * std::max(svelta, 4.5 * mano)), by_ = verso(by_, t.beccheggio, dt * std::max(svelta, (t.beccheggio == 0 ? 4.5 : 2.8) * mano)), bz_ = verso(bz_, t.imbardata, dt * std::max(svelta, 3.5 * mano));
    const double gas_prima = manetta_;
    const bool uno_solo = scelto_ >= 0 && !posto_ && !auto_;      // la mano è su una manetta sola: le altre restano dove sono
    if (!uno_solo) manetta_ = t.manetta_a >= 0 && t.manetta == 0 ? verso(manetta_, std::min(t.manetta_a, 1.0), dt * 4) : std::clamp(manetta_ + t.manetta * dt * 0.7, 0.0, 1.0);
    else {
        auto& c = mio_().comandi;
        double& g = c.gas[S(scelto_)];
        if (leva_era_ < 0) leva_era_ = std::max(0.0, t.manetta_a);
        if (t.manetta != 0) g = std::clamp(g + t.manetta * dt * 0.7, 0.0, 1.0);
        else if (t.manetta_a >= 0 && std::abs(t.manetta_a - leva_era_) > 0.03) leva_era_ = 9, g = verso(g, std::min(t.manetta_a, 1.0), dt * 4);
        if (t.taglia && !taglio_prima_) c.escluso[S(scelto_)] = !c.escluso[S(scelto_)], cartello("motore " + mio().sede_n(scelto_).nome + (c.escluso[S(scelto_)] ? ": via il contatto e la benzina" : mio().motore_n(scelto_).giri < 3 && !mio().a_terra ? ": contatto, ma l'elica è ferma e in volo non riparte" : ": contatto"));
    }
    taglio_prima_ = t.taglia;
    if (!sor_) avieri_.passo(*z_, dt);
    if (!avieri_.dice.empty()) cartello(avieri_.dice), avieri_.dice.clear();
    if (sor_) sor_->a_mano = posto_ == 1;
    if (posto_) giu_ ? dal_foro(dt, t) : muovi_mira(dt, t), tocca(t);
    sgancio_ = std::max(0.0, sgancio_ - dt);
    auto alla_canna = [&](Velivolo& v) {          // dietro c'è chi gioca: la canna va dove vuole lui
        if (!posto_) return;
        if (posto_ == 2) return v.comandi.mira_poppa = {std::cos(mira_alzo_) * std::cos(mira_giro_), std::cos(mira_alzo_) * std::sin(mira_giro_), std::sin(mira_alzo_)}, v.comandi.fuoco_poppa = t.fuoco && vista_ == 2, void();
        v.in_piedi = true;
        v.comandi.mira = {std::cos(mira_alzo_) * std::cos(mira_giro_), std::cos(mira_alzo_) * std::sin(mira_giro_), std::sin(mira_alzo_)}, v.comandi.fuoco_dietro = t.fuoco && vista_ == 2 && !giu_, v.comandi.bombe = giu_ ? sgancio_ > 0 : v.comandi.bombe || t.bomba;
    };
    z_->avanza(dt, [&](Scena& z) {
        auto& v = z.corpi[0];
        if (auto_ || posto_) v.comandi = guida(z);
        else {
            if (uno_solo) {}
            else if (t.taglia && v.comandi.contatto) v.comandi.contatto = false, tagliato_ = true;
            else if (!t.taglia && tagliato_) v.comandi.contatto = true, tagliato_ = false;
            v.comandi.rollio = bx_, v.comandi.beccheggio = by_, v.comandi.imbardata = bz_, v.comandi.manetta = manetta_;
            istruttore_.aiuta(v.comandi, v, this->mano(), 8 * PASSO);
            stallo_t_ = istruttore_.avviso > 0 ? 0.6 : std::max(0.0, stallo_t_ - 8 * PASSO);
        }
        if (sor_) {                // gli altri li muove la missione, e anche il nostro osservatore
            if (!auto_ && !posto_) v.comandi.fuoco = t.fuoco, v.comandi.bombe = t.bomba;
            return sor_->comanda(z), alla_canna(v);
        }
        if (!posto_ && (!auto_ || (!campo_ && !duello_))) v.comandi.fuoco = t.fuoco;
        v.comandi.bombe = t.bomba;
        if (v.scheda().grande()) poppa_.passo(v, z);
        if (v.scheda().biposto()) dietro_.passo(v, z), alla_canna(v);
        altro_.prua = campo_ ? altro_.prua : 0.9 + 0.7 * std::sin(z.t * 0.12);
        if (campo_) z.corpi[1].comandi = altro_.mitraglia(z.corpi[1], (siti_[0].camion >= 0 ? z.mezzi[S(siti_[0].camion)].pos : z.uomini[S(z.drappelli[S(siti_[0].drappello)].uomini[4])].pos) + V3{0, 0, 0.8});
        else if (duello_) z.corpi[1].comandi = lui_.comanda(z.corpi[1], v, z);
        else z.corpi[1].comandi = altro_.comanda(z.corpi[1]);
        if (campo_ && auto_ && !posto_) v.comandi = pilota_.mitraglia(v, (siti_[1].camion >= 0 ? z.mezzi[S(siti_[1].camion)].pos : z.uomini[S(z.drappelli[S(siti_[1].drappello)].uomini[4])].pos) + V3{0, 0, 0.8});
    });
    if (!dietro_.dice.empty()) cartello(posto_ ? dal_pilota(dietro_.dice, posto_) : dietro_.dice), dietro_.dice.clear();
    if (!poppa_.dice.empty()) cartello(posto_ ? dal_pilota(poppa_.dice, posto_) : poppa_.dice), poppa_.dice.clear();
    bossoli();
    if (const int su = mio().razzi_su(); su != razzi_su_) {
        if (razzi_su_ > 0 && !posto_) cartello(su ? "razzi nei tubi: " + std::to_string(su) : "partito l'ultimo razzo");
        razzi_su_ = su;
    }
    if (sor_) {
        sor_->passo(*z_, dt);
        if (lez_) {
            lez_->tocca_all_istruttore(auto_);
            lez_->passo(*z_, sor_->avieri, dt), sor_->dice.clear();
            if (!lez_->dice.empty()) annuncio_ = Tastiera::scrivi(lez_->dice), annuncio_t_ = 4.5 * pref_.cartelli, lez_->dice.clear();
        }
        sor_->segni_scritti = pref_.segni;
        if (!sor_->dice.empty()) annuncio_ = posto_ ? dal_pilota(sor_->dice, posto_) : sor_->dice, annuncio_t_ = 5.5 * pref_.cartelli, sor_->dice.clear();
        if (corsa_ > 1 && pref_.torna_vero && sor_->pericolo(*z_)) corsa_ = 1, cartello("tempo vero");
    }
    if (raffica_ > 0) {
        --raffica_;
        const V3 c = centro_in_vista(), m = c + V3{z_->caso.uniforme(-2.8, 2.6), z_->caso.uniforme(-0.9, 0.9), z_->caso.uniforme(-0.7, 1.1)}, da = m + V3{38, -62, 44};
        Traccia x;
        x.c.p = da, x.c.v = unita(m - da) * 640, x.vita = 1, x.c.tipo = raffica_ % 5 ? Munizione::ordinaria : Munizione::tracciante, x.tiratore = -3;
        z_->colpi.push_back(x);
    }
    if (spari_letti_ > z_->spari.size()) spari_letti_ = 0;
    for (; spari_letti_ < z_->spari.size(); ++spari_letti_) {
        const Sparo& s = z_->spari[spari_letti_];
        const Velivolo* chi = nullptr;
        for (const auto& c : z_->corpi) if (c.numero == s.chi && !c.rottame) chi = &c;
        if (!chi || chi->lontano || s.arma < 0 || norma(chi->pos - mio().pos) > 6000) continue;
        const Arma& a = chi->armi[S(s.arma)];
        const bool io = chi == &z_->corpi[0] && vista_ == 2, vicina = io && (a.mobile ? posto_ && a.posto == posto_ : !posto_);
        V3 b = a.bocca;
        if (vicina && !a.mobile) b = cabina(*chi).armi().bocca(*chi, s.arma);
        spari_.parte(s, *chi, *fumi_, &b, vicina, z_->notte());
    }
    spari_.avanza(z_->colpi, mio().pos, z_->t, dt);
    { const auto& q = z_->sangue; for (std::size_t i = q.schizzi.size() - std::min(q.usciti - schizzi_, q.schizzi.size()); i < q.schizzi.size(); ++i) fumi_->schizzo(q.schizzi[i]); schizzi_ = q.usciti; }
    for (; botti_ < z_->botti.size(); ++botti_) { const Botto& q = z_->botti[botti_]; fumi_->botto(q, z_->amb.suolo->in(q.p.x, q.p.y).tipo, z_->meteo.neve); }
    for (; impatti_ < z_->impatti.size(); ++impatti_) fumi_->impatto(z_->impatti[impatti_], z_->meteo);
    for (const auto& m : z_->mezzi) fumi_->emetti(m, dt);
    for (const auto& b : z_->palloni) fumi_->emetti(b, dt);
    for (const auto& r : z_->razzi) fumi_->emetti(r, dt);
    for (const auto& i : z_->incendi) fumi_->incendio(i, z_->t, z_->vento_basso(), dt);
    z_->ogni_casa_accesa([&](const Cosa& c) { fumi_->emetti(c, dt); });
    for (const auto& b : z_->basi)
        for (const auto& c : b.cose) fumi_->emetti(c, dt);
    for (const auto& r : z_->retrovie)
        if (r.montata && (r.arde || r.tipo == Retro::treno || r.marcia.treno) && norma(r.p - mio().pos) < 7000)
            for (const auto& c : r.cose) fumi_->emetti(c, dt);
    for (const auto& c : z_->corpi) {
        if (c.lontano) continue;
        if (!c.fermo || c.fuoco_massimo() > 0) fumi_->emetti(c, dt);
        double& visto = botte_.try_emplace(c.numero, -1.0).first->second;
        for (const auto& b : c.botte)
            if (b.t > visto) fumi_->botta(c, b);
        if (!c.botte.empty()) visto = std::max(visto, c.botte.back().t);
    }
    visti_.resize(z_->batterie.size(), 0);
    for (std::size_t b = 0; b < z_->batterie.size(); ++b)
        for (; visti_[b] < z_->batterie[b].scoppi.size(); ++visti_[b]) {
            fumi_->scoppio(z_->batterie[b].scoppi[visti_[b]], z_->meteo);
        }
    if (sor_ && sor_->il_nostro_salto(*z_)) vista_ = 0, posto_ = 0, giu_ = false;
    reg_.segui(*z_);
    if (sor_) sor_->annota(reg_, *z_);
    fotografa();
    fumi_->avanza(dt, z_->meteo.vento_a(400) + z_->amb.vento, &z_->meteo);
    // la camera insegue la direzione di volo, non il rollio
    const auto& v = z_->corpi[0];
    const V3 f = v.q.ruota({1, 0, 0}), piano = norma(V3{f.x, f.y, 0}) > 0.05 ? unita(V3{f.x, f.y, f.z * 0.6}) : V3{1, 0, 0};
    const double fumo = liscio(0.08, 0.30, v.fuoco_massimo());          // chi brucia lascia una coda di fumo: la camera si sposta di lato, fuori dalla scia
    const V3 fianco = vett(V3{0, 0, 1}, piano), meta = vista_ == 1 ? fianco * -10.0 + V3{0, 0, 1.2} : piano * (-11.5 + 6.5 * fumo) + fianco * (-9.5 * fumo) + V3{0, 0, 2.8 + 0.8 * fumo};
    prima_q_ = v.q;
    camera_ += (meta * largo() - camera_) * std::min(1.0, dt * 3.2);
    gas_ = std::abs(t.manetta) > 0.05 || std::abs(manetta_ - gas_prima) > 0.002 ? 1.0 : std::max(0.0, gas_ - dt * 1.6);
    gira_la_testa(dt, t);
    if (lavagna_ && (lavagna_t_ -= dt / corsa_) <= 0) lavagna_ = false;
    cartello_t_ = std::max(0.0, cartello_t_ - dt / corsa_), annuncio_t_ = std::max(0.0, annuncio_t_ - dt / corsa_);
    ascolto_.segui(*z_, orecchio(), dt);
    if (sor_ && !lez_ && obiettivi_ && !scritte_) obiettivi_->segui(*sor_, *z_);
}

// Col topo la testa resta dove la si lascia; coi tasti è un'occhiata, e poi torna lì. Il collo non scatta, e sotto carico la testa pesa
void Volo::gira_la_testa(double dt, const Tasti& t) {
    const auto& v = z_->corpi[0];
    if (vista_ == 2 && !v.in_se(posto_)) return;       // chi non è più in sé non si guarda attorno
    const bool alla_canna = alla_mitragliatrice() || chinato(), mosso = std::abs(t.sguardo_x) + std::abs(t.sguardo_y) > 1e-6;
    if (vista_ != 2 || t.raddrizza || (alla_canna && !t.tiene_sguardo)) posa_giro_ = posa_alzo_ = 0;
    else {
        posa_giro_ = std::clamp(posa_giro_ + t.sguardo_x, -GIRO_DEL_COLLO, GIRO_DEL_COLLO), posa_alzo_ = std::clamp(posa_alzo_ + t.sguardo_y, -0.62, 1.10);
        quieto_ = mosso ? 0 : quieto_ + dt;
        if (quieto_ > 0.3 && std::abs(posa_giro_) < 0.07 && std::abs(posa_alzo_) < 0.05) posa_giro_ -= posa_giro_ * std::min(1.0, dt * 6), posa_alzo_ -= posa_alzo_ * std::min(1.0, dt * 6);      // quasi davanti è davanti: l'occhio cerca il mirino
    }
    const bool tasti = std::abs(t.guarda_x) > 0.02 || std::abs(t.guarda_y) > 0.02;
    const double x = !tasti ? posa_giro_ / 1.45 : t.guarda_y < -0.1 ? std::clamp(t.guarda_x, -0.34, 0.34) : t.guarda_x, y = tasti ? t.guarda_y : posa_alzo_;    // coi tasti, chi guarda gli strumenti non si gira indietro
    collo_ = mosso ? 20 : tasti ? 7 : collo_;          // il topo è già una mano: basta un filo di ritardo
    const double k = std::min(1.0, dt * collo_ / (1 + 0.28 * std::max(0.0, std::abs(v.carico) - 1.5)));
    testa_x_ += (x - testa_x_) * k, testa_y_ += (y - testa_y_) * k;
}

double Volo::largo() const { return z_->corpi[0].scheda().grande() ? 1.65 : 1.0; }      // un plurimotore è largo venti metri: da dieci la camera starebbe dentro le ali

Volo::Sguardo Volo::sguardo(bool con_lente) const {
    const auto& v = z_->corpi[0];
    Sguardo s{v.pos + camera_, v.pos + V3{0, 0, 0.6}};
    if (const Lancio* l = sor_ ? sor_->il_nostro_salto(*z_) : nullptr) {       // appesi alla seta: la camera scende con noi e ci gira attorno piano
        const double g = l->prua + 1.9 + 0.07 * l->eta, r = 11 + 9 * liscio(0.5, 3.5, l->eta);
        const V3 c = l->p + V3{0, 0, 3.4 * l->aperta()};
        s = {c + V3{r * std::cos(g), r * std::sin(g), 1.5}, c};
        s.da.z = std::max(s.da.z, z_->terra(s.da.x, s.da.y) + 0.8);
        return s;
    }
    if (vista_ >= 4) {             // da terra: la camera gira piano attorno a chi si guarda
        const V3 c = centro_in_vista();
        const double g = -1.05 + 0.35 * std::sin(z_->t * 0.10), r = vista_ == 4 ? (z_->mezzi[S(mezzo_in_vista())].scheda().fisso ? 5.6 : 7.2) : mezzo_in_vista() < 0 ? 10.5 : 9.6;
        return {c + V3{r * std::cos(g), r * std::sin(g), vista_ == 4 ? 2.4 : 1.7}, c + V3{vista_ == 4 ? 0.0 : 1.5, 0, 0.35}};
    }
    if (vista_ == 3) {             // il bersaglio: più è lontano, più si allunga l'obiettivo e più la camera arretra, così noi restiamo grandi uguale e lui cresce
        const int k = altro_in_vista();
        const V3 lui = k >= 0 ? z_->corpi[S(k)].pos : sor_ ? sor_->mira(*z_) : v.pos + v.q.ruota({100, 0, 0}), via = unita(norma(v.pos - lui) > 1 ? v.pos - lui : V3{-1, 0, 0});
        s.lente = con_lente ? std::clamp(norma(v.pos - lui) / 75, 1.0, 7.0) : 1.0;
        const V3 lato = std::abs(via.z) > 0.985 ? unita(vett(v.q.ruota({0, 0, 1}), via * -1.0)) : unita(vett(V3{0, 0, 1}, via * -1.0)), su = vett(via * -1.0, lato);
        const double k_ = v.scheda().grande() ? 1.9 : v.scheda().doppia() ? 1.3 : 1.0;      // un trimotore è largo ventidue metri, l'SP.3 quattordici e mezzo
        s.da = v.pos + via * (13.0 * k_ * s.lente) - lato * (5.2 * k_) + su * (3.4 * k_), s.a = lui;       // noi in basso a sinistra, lui in mezzo
    }
    s.da.z = std::max(s.da.z, z_->terra(s.da.x, s.da.y) + 0.8);
    return s;
}

// Si sente da dove si guarda; il teleobiettivo avvicina l'immagine, non il suono
Orecchio Volo::orecchio() const {
    const auto& v = z_->corpi[0];
    Orecchio o;
    if (vista_ == 2) {
        for (const auto& p : v.parti)
            if (p.membro == Membro::testa && p.posto == 0) o.pos = v.in_mondo(p.cg + V3{0.08, 0, 0.02});
        o.vel = v.vel, o.q = v.q * Quat::asse({0, 0, 1}, testa_x_ * 1.45) * Quat::asse({0, 1, 0}, -testa_y_), o.a_bordo = v.numero;
        if (alla_mitragliatrice()) {
            const Arma* m = PostoDietro::sua(v, posto_);
            o.pos = v.in_mondo(m->culla() - m->asse() * 0.7 + V3{0, 0, 0.2}), o.q = v.q * Quat::asse({0, 0, 1}, m->giro + testa_x_ * 1.45) * Quat::asse({0, 1, 0}, -m->alzo - testa_y_);
        }
        return o;
    }
    const Sguardo s = sguardo(false);
    const V3 f = unita(s.a - s.da);
    o.pos = s.da, o.vel = vista_ >= 4 ? V3{} : v.vel;
    o.q = Quat::asse({0, 0, 1}, std::atan2(f.y, f.x)) * Quat::asse({0, 1, 0}, -std::asin(std::clamp(f.z, -1.0, 1.0)));
    return o;
}

void Volo::disegna(Pittore& p) {
    const auto& v = z_->corpi[0];
    colora_il_tempo();
    if (tinte_ != stese_) p.cambia(pal_), stese_ = tinte_;
    const bool dietro = alla_mitragliatrice(), giu = chinato(), dal_pilota_ = vista_ == 2 && !dietro && !giu;
    PostoMacchina* foro = giu ? &giu_visto_.try_emplace(v.origine ? v.origine : v.numero, v.scheda()).first->second : nullptr;
    const Arma* arma = dietro ? PostoDietro::sua(v, posto_) : nullptr;
    PostoDietro* posto = dietro ? &dietro_visto_.try_emplace(4 * (v.origine ? v.origine : v.numero) + posto_, v.scheda()).first->second : nullptr;
    if (giu) p.comincia(foro->occhio(v, traguardo(), testa_x_ * 1.45, testa_y_), luce_di(z_->meteo));
    else if (dietro) p.comincia(posto->occhio(v, *arma, guida_giro_, guida_alzo_, testa_x_ * 1.45, testa_y_), luce_di(z_->meteo));
    else if (vista_ == 2) {   // dalla testa del pilota
        int testa = -1;
        for (std::size_t i = 0; i < v.parti.size(); ++i)
            if (v.parti[i].membro == Membro::testa && v.parti[i].posto == 0) testa = static_cast<int>(i);
        const V3 o = v.parti[S(testa)].cg + V3{0.16, 0, 0.04};
        Occhio h;
        // il corpo segue i g, la testa trema col motore
        const V3 scossa{0, 0.0016 * std::sin(v.tempo * 71) * (0.3 + 3 * v.batte()), 0.0020 * std::sin(v.tempo * 83) * (0.3 + 3 * v.batte()) - 0.006 * std::clamp(v.carico - 1, -2.0, 4.0) + (v.comandi.fuoco && spari_.lampeggia(v.numero, z_->t) ? 0.0012 : 0.0)};
        h.pos = v.in_mondo(o + scossa), h.f = 520, h.cy = 208;   // l'orizzonte sta alto: sotto c'è la tavola
        h.q = v.q * Quat::asse({0, 0, 1}, testa_x_ * 1.45) * Quat::asse({0, 1, 0}, -testa_y_ * 1.0);
        p.comincia(h, luce_di(z_->meteo));
    } else {
        const Sguardo q = sguardo(true);
        Occhio o = Occhio::guarda(q.da, q.a);
        o.f *= q.lente;
        p.comincia(o, luce_di(z_->meteo));
    }
    // dove cadrà la tavola sullo schermo: scivola via girando la testa, trema col motore
    const double giro_testa = testa_x_ * 1.45;
    int tav_x = 0, tav_y = 0;
    bool tavola = false, voltata = false;      // voltata: di sbieco
    // sul trimotore l'abitacolo è largo: oltre i quarantacinque gradi la tavola dipinta lascia il posto a quello vero, con una breve dissolvenza
    const double dissolve = v.scheda().grande() ? std::clamp((std::abs(giro_testa) - 0.68) / 0.16, 0.0, 1.0) : 0.0;
    if (vista_ == 2 && !dietro && !giu) {
        const double b_ = 0.25 + 2.5 * v.batte();
        voltata = cabina(v).volta(giro_testa, testa_y_, 1.6 * std::sin(v.tempo * 71) * b_, 1.2 * std::sin(v.tempo * 83) * b_ + 2.5 * std::clamp(v.carico - 1, -1.5, 4.0));
        if (voltata) cabina(v).copri_voltata(p);
        else if (std::abs(giro_testa) < 1.2) {
            tav_x = static_cast<int>(std::lround(520 * std::tan(giro_testa) + 1.6 * std::sin(v.tempo * 71) * (0.25 + 2.5 * v.batte())));
            tav_y = static_cast<int>(std::lround(520 * std::tan(testa_y_) + 1.2 * std::sin(v.tempo * 83) * (0.25 + 2.5 * v.batte()) + 2.5 * std::clamp(v.carico - 1, -1.5, 4.0)));
            tavola = std::abs(tav_x) < 1200 && tav_y < 190 && dissolve < 1;
        }
        if (tavola && dissolve <= 0) cabina(v).copri(p, v, tav_x, tav_y);
    }
    metti_tempo(p, z_->meteo);
    prepara_terra(p, *z_), prepara_campi(p, *z_), prepara_retrovie(p, z_->retrovie), prepara_bersagli(p, *z_);
    if (lez_ && lez_->ha_sagoma()) {                     // teli bianchi cuciti a forma d'aereo, fermati coi picchetti
        const V3 s = lez_->sagoma();
        p.chiazze.push_back({Chiazza::Tipo::telo, s - V3{4.6, 0, 0}, s + V3{3.6, 0, 0}, 0.8});
        p.chiazze.push_back({Chiazza::Tipo::telo, s + V3{1.4, -5.5, 0}, s + V3{1.4, 5.5, 0}, 1.0});
        p.chiazze.push_back({Chiazza::Tipo::telo, s + V3{-4.4, -1.9, 0}, s + V3{-4.4, 1.9, 0}, 0.6});
    }
    paesaggio(p, z_->t), firmamento(p, z_->meteo, z_->t), p.campagna(&z_->campagna, p.diretta > 0.3);
    disegna_campi(p, *z_, arredi_), disegna_retrovie(p, z_->retrovie, z_->t, retrovie_, &z_->lasciate), disegna_avieri(p, avieri(), *z_);
    if (!z_->mezzi.empty() || !z_->uomini.empty()) disegna_terra(p, *z_, parco_);
    disegna_bersagli(p, *z_);
    if (lez_) bandierine(p);
    const int altro = altro_in_vista();
    for (int giro = 0; giro < 2; ++giro)
        for (const auto& c : z_->corpi) {
            if (c.lontano) continue;
            const std::string tipo = c.scheda().nome + '#' + std::to_string(c.scheda().carico) + (c.scheda().aggiunta ? "t" : "");       // con altre bombe appese è un altro modello
            if (!modelli_.contains(tipo)) modelli_.emplace(tipo, Modello::costruisci(Velivolo::costruisci(c.scheda())));
            if (giro == 0 && p.diretta < 0.3) continue;   // sotto le nubi niente ombre
            if (giro == 0) p.ombra_a_terra(c, modelli_.at(tipo), z_->terra(c.pos.x, c.pos.y));
            else {
                const bool io = &c == &z_->corpi[0];
                if (io && giu) continue;                       // dal foro non si vede il proprio aereo: ci si è dentro
                std::vector<int> senza;                        // le armi che si vedono da vicino le disegna chi le conosce pezzo per pezzo
                if (dietro && io) senza.push_back(arma->parte);
                if (dal_pilota_ && io) for (const auto& w : c.armi) if (ArmiDelPilota::si_vede(c.scheda(), w)) senza.push_back(w.parte);
                p.aereo(c, modelli_.at(tipo), senza);
                V3 guarda = c.q.ruota({1, 0, 0});              // il pilota cerca il nemico più vicino; chi gioca, quello che conta
                double d = 1500;
                if (&c == &z_->corpi[0]) guarda = altro >= 0 && norma(z_->corpi[S(altro)].pos - c.pos) < d ? z_->corpi[S(altro)].pos - c.pos : guarda;
                else if (c.pilota.presente && !c.rottame)
                    for (const auto& x : z_->corpi)
                        if (!x.lontano && !x.rottame && x.pilota.presente && e_italiana(x.scheda().nazione) != e_italiana(c.scheda().nazione) && norma(x.pos - c.pos) < d) d = norma(x.pos - c.pos), guarda = x.pos - c.pos;
                if (io && voltata) continue;                   // di sbieco il corpo di chi guarda lo disegna l'abitacolo
                p.aviatore(c, guarda, !(vista_ == 2 && !dietro && io), dietro && io ? posto_ : -1);
            }
        }
    if (dietro) posto->disegna(p, v, *arma);
    if (dal_pilota_ && !v.rottame) cabina(v).armi().disegna(p, v);
    if (giu) foro->disegna(p, v, alle_bombe() || sgancio_ > 0 || !sor_ ? nullptr : &sor_->macchina, traguardo(), sgancio_ > 0);
    p.contorni();
    if (p.notte()) {
        std::vector<Lampada> luci;
        std::vector<Lampada> punti;
        luci_della_scena(luci, *z_, *fumi_);
        luci_del_fronte(luci, punti, p.occhio(), z_->linea, z_->meteo, z_->t, z_->meteo.giorno < 0 ? 1.0 : 0.5 * (Fronte::battaglia(z_->meteo.giorno, true) + Fronte::battaglia(z_->meteo.giorno, false)));
        spari_.luci(luci, z_->colpi, z_->corpi, p.occhio().pos, z_->t);
        for (const auto& r : z_->razzi) if (r.arde() > 0.05) luci.push_back({r.p - r.d * 0.3, (r.spinge() ? 1.6 : 0.4) * r.arde()});
        if (lume_ && !v.rottame) luci.push_back({v.in_mondo(dietro && v.scheda().a_prua() ? arma->culla() + V3{0, 0.35, 0.20} : V3{v.scheda().fusoliera.x_abitacolo + (posto_ ? -1.15 : 0.45), 0.10, 0.62}), 0.014});       // la lampada di bordo
        for (const auto& c : z_->corpi) if (!c.lontano && norma(c.pos - p.occhio().pos) < 700) luci_di_bordo(luci, c, z_->t);
        for (const auto& i : z_->incendi) if (const double k = i.forza(z_->t); k > 0.05 && i.che != Scena::Incendio::Che::erba) luci.push_back({i.p + V3{0, 0, i.che == Scena::Incendio::Che::termite ? 1.6 : 2.5}, (i.che == Scena::Incendio::Che::termite ? 7.0 : 16.0 * i.r) * k});      // la composizione che brucia rischiara il prato
        illumina(p, luci), accese(p, *z_);
        for (const auto& c : z_->corpi) accese(p, c, z_->t);
        for (const auto& q : punti) lucciola(p, q.p, q.forza);
        for (const auto& q : z_->fari) if (q.luce > 0.02) fascio(p, q.pos + V3{0, 0, 1.6}, q.verso, q.portata * 1.5, q.cono, z_->meteo);
    }
    cumuli(p, z_->meteo, z_->t);
    spari_.scie(p, z_->meteo.vento_a(z_->alto(p.occhio().pos)), z_->t);
    spari_.traccianti(p, z_->colpi, vista_ == 2 ? v.vel : V3{});
    fumi_->disegna(p);
    spari_.vampe(p, z_->corpi, z_->t);
    if (vista_ == 2) spari_.abbaglia(p);
    aria(p, z_->meteo, z_->t);
    if (const double mm = z_->meteo.pioggia_a(p.occhio().pos); mm > 0.05)
        Fumi::pioggia(p, mm, z_->meteo.vento_a(z_->alto(v.pos)) + V3{0, 0, z_->meteo.nevica ? -1.3 : -6.5} - (a_terra() ? V3{} : v.vel), z_->t, z_->meteo.nevica);
    if (vista_ == 2) {
        const Cabina& c = cabina(v);
        if (giu) carte_dal_foro(p.tela());
        if (!dietro && !giu) c.parabrezza(p, v);
        if (dal_pilota_) c.mirino(p, v);
        if (voltata) c.tavola_voltata(p, v, {bx_, by_, bz_, gas_}, lume_ ? 1.0 : 0.0);
        else if (dal_pilota_ && std::abs(giro_testa) < 1.2) {
            static std::vector<std::uint8_t> prima;
            Tela& tl = p.tela();
            if (tavola && dissolve > 0) prima.assign(tl.riga(0), tl.riga(0) + LARGHEZZA_TELA * ALTEZZA_TELA);
            if (tavola) c.tavola(p, v, {bx_, by_, bz_, gas_}, tav_x, tav_y), c.lume(p, v, tav_x, tav_y, lume_ ? 1.0 : 0.0);
            if (tavola && dissolve > 0)
                for (int y = 0; y < ALTEZZA_TELA; ++y)
                    for (int x = 0; x < LARGHEZZA_TELA; ++x) if (retino(x, y) < dissolve) tl.riga(y)[x] = prima[S(y * LARGHEZZA_TELA + x)];
        }
        c.occhiali(p, v, dietro || giu);
    }
    segni(p);
    strumenti(p.tela());
    if (lavagna_ && sor_ && !a_terra()) disegna_lavagna(p.tela(), p);
}

void Volo::persiane(int verso) {
    auto& v = z_->corpi[0];
    if (v.scheda().miscela.c_e) {      // lo stesso tasto, sui rotativi col manettino della benzina
        if (posto_ || !v.pilota.vivo) return;
        if (v.manettino_a_mano && (verso > 0 ? v.manettino > 0.99 : v.manettino < 0.01)) return v.manettino_a_mano = false, cartello("alla miscela bada il pilota, a orecchio");
        v.manettino_a_mano = true, v.manettino = std::clamp((std::round(v.manettino * 20) + verso) / 20, 0.0, 1.0);
        const double x = v.manettino / v.manettino_giusto() - 1, resa = v.miscela();
        char m[128];
        std::snprintf(m, sizeof m, "miscela a %.0f su 20    %s", v.manettino * 20, resa > 0.97 ? "il motore gira tondo" : x > 0 ? (resa > 0.55 ? "un po' ricca: borbotta" : "troppo ricca: soffoca e non tira") : resa > 0.35 ? "un po' povera: scoppietta" : "troppo povera: si spegne");
        return cartello(m);
    }
    if (v.scheda().silenziatore.c_e) {      // lo stesso tasto, sul Voisin: chiudere è far passare lo scarico dal silenziatore
        if (posto_ || !v.pilota.vivo) return;
        if (v.silenziatore_sfondato) return cartello("il silenziatore è sfondato: lo scarico resta libero");
        const bool dentro = verso < 0;
        if (v.silenziatore_a_mano && v.silenziato == dentro) return v.silenziatore_a_mano = false, cartello("al silenziatore bada il pilota");
        v.silenziatore_a_mano = true, v.silenziato = dentro;
        return cartello(!dentro ? "scarico libero: il motore respira, e si sente da lontano" : v.silenziatore_caldo > 0.7 ? "silenziatore inserito, ma il tubo è già rosso: poco gas" : "silenziatore inserito: meno forza, e il tubo si scalda. Poco gas");
    }
    if (!v.scheda().persiane.ci_sono) return cartello("questo aereo non ha persiane da muovere");
    if (posto_ || !v.pilota.vivo) return;
    if (v.persiana_a_mano && (verso > 0 ? v.persiana > 0.99 : v.persiana < 0.01)) return v.persiana_a_mano = false, cartello("alle persiane bada il pilota, col termometro");
    v.persiana_a_mano = true, v.persiana = std::clamp((std::round(v.persiana * 4) + verso) / 4, 0.0, 1.0);
    char r[96];
    std::snprintf(r, sizeof r, "persiane %s    acqua a %.0f gradi", v.persiana < 0.01 ? "chiuse" : v.persiana < 0.3 ? "aperte un quarto" : v.persiana < 0.6 ? "a metà" : v.persiana < 0.8 ? "aperte tre quarti" : "aperte", v.motore.acqua_t);
    cartello(r);
}

void Volo::butta_serbatoio() {
    auto& v = z_->corpi[0];
    std::size_t k = 0;
    while (k < v.serbatoi.size() && k < v.scheda().serbatoi.size() && !v.scheda().serbatoi[k].sganciabile) ++k;
    if (k >= v.serbatoi.size() || k >= v.scheda().serbatoi.size()) return cartello("questo aereo non ha un serbatoio che si sgancia");
    if (posto_ || !v.pilota.vivo) return;
    if (!v.parti[S(v.serbatoi[k].parte)].attiva) return cartello("il serbatoio è già andato");
    if (v.a_terra) return cartello("il serbatoio si sgancia solo in volo");
    if (z_->t - maniglia_t_ > 3 || z_->t < maniglia_t_) return maniglia_t_ = z_->t, cartello("ancora una volta per sganciare il serbatoio: resta la benzina di quello nell'ala");
    maniglia_t_ = -99, v.via_il_serbatoio = true;
    for (std::size_t j = 0; j < v.serbatoi.size(); ++j) if (j != k && v.parti[S(v.serbatoi[j].parte)].attiva) v.comandi.rubinetto = static_cast<int>(j);
    cartello("via il serbatoio: un quarto d'ora di benzina, e scende da sola");
}

void Volo::luci() {
    auto& v = z_->corpi[0];
    if (v.scheda().faretto.forza <= 0) return cartello("questo aereo non ha luci d'atterraggio");
    if (v.ala_faretto[0] < 0 && v.ala_faretto[1] < 0) return;
    v.faretti = !v.faretti;
    cartello(!v.faretti ? "luci d'atterraggio spente" : v.acceso_faretto(0) || v.acceso_faretto(1) ? (v.a_terra ? "luci d'atterraggio accese" : "luci d'atterraggio accese: si vedono da lontano") : "le luci sono rotte");
}

void Volo::strumenti(Tela& t) {
    const auto& v = z_->corpi[0];
    char r[220];
    if (a_terra()) {   // sotto: chi si guarda, e come sta
        const int k = mezzo_in_vista();
        int vivi = 0, tutti = 0, feriti = 0;
        for (const auto& u : z_->uomini)
            if (k >= 0 ? u.mezzo == k : u.drappello == siti_[vista_ == 6 ? 1 : 0].drappello) ++tutti, vivi += u.corpo.vivo, feriti += u.corpo.vivo && !u.macchie.empty();
        if (k < 0) std::snprintf(r, sizeof r, "colonna di fanteria   %d uomini in piedi o a terra, %d feriti, %d morti", vivi, feriti, tutti - vivi);
        else {
            const auto& m = z_->mezzi[S(k)];
            int via = 0;
            for (const auto& c : m.pezzi) via += c.resto >= 0;
            if (m.art.c_e) std::snprintf(r, sizeof r, "%s   %d colpi sparati, %d in riservetta   servizio %.0f %%   %d uomini, %d feriti   %d parti perse", m.scheda().nome.c_str(), m.art.sparati, m.art.colpi, m.art.abili * 100, vivi, feriti, via);
            else std::snprintf(r, sizeof r, "%s   %2.0f km/h   %4.0f giri   benzina %2.0f kg   acqua %2.0f l   %d a bordo   %d parti perse", m.scheda().nome.c_str(), norma(m.vel) * 3.6, m.giri, m.benzina, m.acqua, vivi, via);
        }
        grande_.disegna(t, 14, ALTEZZA_TELA - 24, r, 1, Allinea::sinistra, 0);
    } else if (const Lancio* l = sor_ ? sor_->il_nostro_salto(*z_) : nullptr) {       // appesi alla seta: di qua o di là, è il vento che decide
        const double su = l->p.z - z_->terra(l->p.x, l->p.y);
        const bool noi = z_->linea.nostra(l->p.x, l->p.y) == e_italiana(v.scheda().nazione);
        if (l->a_terra()) std::snprintf(r, sizeof r, "a terra, %s", !l->intero() ? "dopo una caduta senza scampo" : noi ? "dalla nostra parte" : "dietro le loro linee");
        else std::snprintf(r, sizeof r, "%s   %.0f m sul terreno   %.1f m/s   sotto: %s", l->aperta() > 0.9 ? "la seta è aperta" : l->aperta() > 0 ? "la seta si gonfia" : l->seta > 0 || l->eta < 2 ? "nel vuoto" : "la seta è bruciata", su, -l->v.z, noi ? "le nostre linee" : "le loro linee");
        grande_.disegna(t, 14, ALTEZZA_TELA - 24, r, 1, Allinea::sinistra, 0);
    } else if (vista_ != 2 || numeri_) {
    char giri[80];
    auto al_minuto = [&](int n) { return v.motore_n(n).giri * 60 / (2 * PI); };
    if (v.quanti_motori() == 3) std::snprintf(giri, sizeof giri, "%.0f, %.0f, %.0f giri%s%s", al_minuto(1), al_minuto(0), al_minuto(2), scelto_ >= 0 && !posto_ && !auto_ ? "   alla mano il " : "", scelto_ >= 0 && !posto_ && !auto_ ? v.sede_n(scelto_).nome.c_str() : "");
    else std::snprintf(giri, sizeof giri, "%4.0f giri", al_minuto(0));
    std::snprintf(r, sizeof r, "%s   %3.0f km/h   %4.0f m   %+4.1f g   %s   benzina %2.0f kg%s", v.scheda().nome.c_str(), v.velocita * 3.6, std::max(0.0, v.pos.z), std::round(v.carico * 10) / 10 + 0.0, giri, v.benzina(), posto_ ? "   vola il pilota" : auto_ ? "   automatico" : "");
    grande_.disegna(t, 14, ALTEZZA_TELA - 24, r, 1, Allinea::sinistra, 0);
    const auto& q = z_->pilota_di(v.numero);
    if (!q.vivo) std::snprintf(r, sizeof r, "pilota morto: %s", q.causa.c_str());
    else std::snprintf(r, sizeof r, "pilota: sangue %.1f l, coscienza %.0f %%, ustioni %.0f %%", q.sangue, q.coscienza * 100, q.ustioni * 100);
    if (!q.vivo || q.sangue < 4.9 || q.ustioni > 0.01 || q.coscienza < 0.97) grande_.disegna(t, 14, ALTEZZA_TELA - 44, r, 5, Allinea::sinistra, 0);
    }
    if (stallo_t_ > 0 && !auto_ && !posto_ && !v.a_terra && !v.rottame) grande_.disegna(t, LARGHEZZA_TELA / 2, ALTEZZA_TELA - 84, "poca velocità: giù il muso", 5, Allinea::centro, 0);
    if (alla_mitragliatrice() && numeri_) {
        const Arma* m = PostoDietro::sua(v, posto_);
        if (const Moschetto* q = v.imbracciato(posto_)) std::snprintf(r, sizeof r, "%s   %d nel serbatoio, %d di scorta%s", q->nostro ? "Moschetto 91" : "Mannlicher 95", q->dentro, q->colpi - q->dentro, q->mani > 0 ? "   si ricarica" : q->attesa > 0 ? "   l'otturatore" : "");
        else std::snprintf(r, sizeof r, "%s   %d nel%s, %d di scorta%s", m->nome.c_str(), std::max(0, m->dentro), m->caricatore > 150 ? " nastro" : "la scatola", std::max(0, m->colpi - std::max(0, m->dentro)), m->inceppata ? "   inceppata" : m->mani > 0 ? "   si ricarica" : "");
        grande_.disegna(t, 14, ALTEZZA_TELA - 64, r, m->inceppata ? 5 : 1, Allinea::sinistra, 0);
    }
    if (duello_ && !campo_ && z_->t < 7) {
        static const char* const CHI[]{"", "un novellino", "un buon pilota", "un asso"};
        std::snprintf(r, sizeof r, "%s, con %s ai comandi", z_->corpi[1].scheda().nome.c_str(), CHI[duello_]);
        grande_.disegna(t, LARGHEZZA_TELA / 2, 84, r, 1, Allinea::centro, 0);
    }
    if (sor_ && !a_terra() && (vista_ != 2 || numeri_) && !sor_->il_nostro_salto(*z_)) {    // dove si va: nome, distanza, da che parte
        V3 dove = v.pos;
        std::string nome;
        const bool si = meta(dove, nome) && !lez_;       // a scuola lo dice il quaderno
        const V3 m = dove - v.pos, av = v.q.ruota({1, 0, 0});
        const double di_lato = std::remainder(std::atan2(m.y, m.x) - std::atan2(av.y, av.x), 2 * PI) * 180 / PI;
        std::snprintf(r, sizeof r, "%s   %.1f km   %s%s", nome.c_str(), std::hypot(m.x, m.y) / 1000, std::abs(di_lato) < 8 ? "davanti" : (std::to_string(static_cast<int>(std::lround(std::abs(di_lato) / 5) * 5)) + "° a " + (di_lato > 0 ? "sinistra" : "destra")).c_str(), corsa_ > 1 ? (std::string("   tempo ×") + std::to_string(corsa_)).c_str() : "");
        if (si) grande_.disegna(t, LARGHEZZA_TELA - 14, ALTEZZA_TELA - 24, r, 1, Allinea::destra, 0);
    } else if (corsa_ > 1) grande_.disegna(t, LARGHEZZA_TELA - 14, ALTEZZA_TELA - 24, "tempo ×" + std::to_string(corsa_), 1, Allinea::destra, 0);
    if (mappa_ && !a_terra()) carta_sul_ginocchio(t);
    if (annuncio_t_ > 0) {
        int ya = lez_ ? ALTEZZA_TELA - 128 : z_->corpi[0].scheda().persiane.ci_sono || z_->corpi[0].scheda().miscela.c_e || z_->corpi[0].scheda().silenziatore.c_e ? 74 : 60;      // sotto l'aiuto, che lì ha una riga in più
        for (const auto& q : a_capo(grande_, annuncio_, 620)) grande_.disegna(t, LARGHEZZA_TELA / 2, ya, q, 1, Allinea::centro, 0), ya += 17;
    }
    if (finita()) grande_.disegna(t, LARGHEZZA_TELA / 2, ALTEZZA_TELA - 66, lez_ ? "Invio: la pagella" : "Invio: il rapporto della missione", 1, Allinea::centro, 0);
    else if (const auto& s = reg_.somma; !sor_ && (!s.esito.empty() || !s.esito_suo.empty()) && !reg_.momenti.empty() && z_->t - reg_.momenti.back().t < 14)
        grande_.disegna(t, LARGHEZZA_TELA / 2, ALTEZZA_TELA - 66, "Invio: il rapporto di volo", 1, Allinea::centro, 0);
    if (std::abs(pref_.ritmo - 1) > 0.005) piccolo_.disegna(t, LARGHEZZA_TELA - 14, ALTEZZA_TELA - 36, "gioco al " + std::to_string(static_cast<int>(std::lround(pref_.ritmo * 100))) + " %", 1, Allinea::destra, 0);
    int y = lez_ ? quaderno(t) + 6 : 14;
    std::vector<const Evento*> miei;
    for (const auto& e : z_->cronaca.eventi)
        if (z_->t - e.t < 9 && (!sor_ || e.soggetto == 0 || e.soggetto == v.numero || (v.origine && e.soggetto == v.origine) || e.soggetto > 3000)) miei.push_back(&e);   // in missione si sa solo di sé
    if (!pref_.cronaca || (lez_ && miei.size() > 40)) miei.clear();
    for (std::size_t i = miei.size() > 11 ? miei.size() - 11 : 0; i < miei.size(); ++i, y += 11) {
        int chi = miei[i]->soggetto;       // un rottame risponde al nome dell'aereo da cui viene
        for (const auto& c : z_->corpi)
            if (c.numero == chi && c.origine) chi = c.origine;
        std::snprintf(r, sizeof r, "%6.1f s  %s%s", miei[i]->t, chi == v.numero || (v.origine && chi == v.origine) || chi == 0 || chi > 1000 ? "" : "(altro) ", miei[i]->testo.c_str());
        piccolo_.disegna(t, 14, y, r, miei[i]->peso == Evento::Peso::fine ? 4 : miei[i]->peso == Evento::Peso::grave ? 5 : 1, Allinea::sinistra, 0);
    }
    int sotto = 14;                // la prima riga libera in alto a destra
    if (cartello_t_ > 0) piccolo_.disegna(t, LARGHEZZA_TELA / 2, ALTEZZA_TELA - (vista_ != 2 || numeri_ ? 38 : 14), cartello_, 1, Allinea::centro, 0);
    if (aiuto_) {
        const char* const terra[]{"{vista}: vista    {gesti}: solo cielo    {automatico}: automatico    {altro_aereo}: altro aereo    {da_capo}: ricomincia", "danni a ciò che si guarda  1 raffica  2 incendio  3 granata a 6 m  4 ruota o volantino", "5 granata a 2 m  6 radiatore o freno  7 telone o mirino  8 un uomo  9 munizioni    {aiuto}: nasconde    F11: schermo intero"};
        const char* const righe[]{"topo: lo sguardo    {barra}: barra    {piede_sinistro} {piede_destro}: pedaliera    {piu_gas} {meno_gas}: manetta    {fuoco}: fuoco    {bomba}: sgancia una bomba", "{vista}: vista    {guarda_sinistra} {guarda_destra} {dietro} {sopra}: guarda a sinistra, a destra, dietro, in alto    {strumenti}: strumenti    {numeri}: numeri    {tempo}: tempo",
                                  "{dal_campo}: dal campo    {motore}: contatto, poi via i tacchi    {taglia}: toglie il contatto    {rientro}: l'automatico rientra",
                                  "{automatico}: automatico    {avversario}: avversario    {gesti}: truppe a terra    {china}: contraerea    {altro_aereo}: altro aereo    {da_capo}: ricomincia    Invio: rapporto", "danni  1 tiranti  2 incendio  3 estremità d'ala  4 ruota  5 carrello  6 pala d'elica", "7 raffreddamento  8 pilota  9 equilibratore    + −: volume    0: muto    F1: enciclopedia    F2: comandi    F4: albo    {aiuto}: nasconde"};
        const char* const missione[]{"topo: lo sguardo, tasto destro: davanti    {barra}: barra    {piede_sinistro} {piede_destro}: pedaliera    {piu_gas} {meno_gas}: manetta    {fuoco}: fuoco    {bomba}: sgancia, o tira la leva    {taglia}: toglie il contatto",
                                            v.quanti_motori() > 1 ? "{un_motore}: una manetta alla volta, poi tutte    {vista}: vista    {guarda_sinistra} {guarda_destra} {dietro} {sopra}: guarda a sinistra, a destra, dietro, in alto    {strumenti}: strumenti    {ginocchio}: carta    {gesti}: segnali" : "{vista}: vista    {guarda_sinistra} {guarda_destra} {dietro} {sopra}: guarda a sinistra, a destra, dietro, in alto    {strumenti}: strumenti    {ginocchio}: carta    {gesti}: segnali    {numeri}: numeri",
                                            "{motore}: contatto, poi via i tacchi    {lento} e {svelto}: il tempo più lento e più svelto    {automatico}: automatico    {posto}: cambia posto    {rientro}: a casa    {lampada}: lampada    {fari}: luci d'atterraggio",
                                            v.scheda().paracadute ? "{paracadute} due volte: ci si lancia    {da_capo}: da capo    Invio: rapporto    Esc: pausa    F1: enciclopedia    F2: comandi    F4: albo    {aiuto}: nasconde" : "{da_capo}: da capo    Invio: rapporto    Esc: pausa    + −: volume    0: muto    F1: enciclopedia    F2: comandi    F4: albo    {aiuto}: nasconde"};
        static const char* const foro[]{"{fuoco}: scatta    {lati}: gira la macchina finché il terreno scorre lungo i fili    {su_giu}: diaframma",
                                        "si scatta agli intervalli del cartoncino; con la metà del tempo le lastre si vedono in rilievo",
                                        "un colpo sulla spalla del pilota    {piede_sinistro} {piede_destro}: un poco a sinistra, a destra    {piu_gas} {meno_gas}: più su, più giù    {rientro}: a casa",
                                        "{china}: all'arma    {posto}: cambia posto    {ginocchio}: carta    {aiuto}: nasconde"};
        static const char* const mira[]{"{fuoco}: sgancia una bomba quando il bersaglio passa sotto il filo di traverso",
                                        "{su_giu}: il filo più avanti se si va più svelti del vento, più indietro se il vento è contrario",
                                        "un colpo sulla spalla del pilota    {piede_sinistro} {piede_destro}: un poco a sinistra, a destra    {piu_gas} {meno_gas}: più su, più giù    {rientro}: a casa",
                                        "{china}: all'arma    {posto}: cambia posto    {ginocchio}: carta    {aiuto}: nasconde"};
        static const char* const carico[]{"{fuoco}: tira la leva quando il punto passa sotto il filo di traverso",
                                          "il filo sta dove cadrà quello che si lascia adesso, col vento che c'è; {su_giu} lo spostano",
                                          "un colpo sulla spalla del pilota    {piede_sinistro} {piede_destro}: un poco a sinistra, a destra    {piu_gas} {meno_gas}: più su, più giù    {rientro}: a casa",
                                          "{china}: all'arma    {posto}: cambia posto    {ginocchio}: carta    {aiuto}: nasconde"};
        static const char* const dietro[]{"topo o {barra}: mira    {fuoco} o tasto del topo: fuoco    tasto destro giù: guarda altrove    {china}: chinarsi alla macchina fotografica o al traguardo    {posto}: cambia posto",
                                          "{un_motore}: il moschetto    un colpo sulla spalla del pilota    {piede_sinistro} {piede_destro}: a sinistra, a destra    {piu_gas} {meno_gas}: più su, più giù    {rientro}: a casa",
                                          "{vista}: vista    {guarda_sinistra} {guarda_destra} {dietro} {sopra}: guarda a sinistra, a destra, dietro, in alto    {ginocchio}: carta    {numeri}: numeri    {lento} e {svelto}: il tempo",
                                          "{da_capo}: da capo    Invio: rapporto    Esc: pausa    + −: volume    0: muto    F1: enciclopedia    F4: albo    {aiuto}: nasconde"};
        y = 14;
        for (int i = 0; i < (sor_ || posto_ ? 4 : a_terra() ? 3 : 6); ++i) {
            const char* s = chinato() ? (al_carico() ? carico[i] : alle_bombe() ? mira[i] : foro[i]) : posto_ && !a_terra() ? dietro[i] : sor_ ? missione[i] : a_terra() ? terra[i] : righe[i];
            piccolo_.disegna(t, LARGHEZZA_TELA - 14, y, Tastiera::scrivi(s), 1, Allinea::destra, 0), y += 11;
        }
        if (!posto_ && !a_terra() && v.razzi_su()) piccolo_.disegna(t, LARGHEZZA_TELA - 14, y, Tastiera::scrivi("{bomba}: contatto ai razzi, a duecento metri dal pallone; poi mira ferma per un secondo e mezzo"), 1, Allinea::destra, 0), y += 11;
        if (!posto_ && !a_terra() && v.scheda().miscela.c_e) piccolo_.disegna(t, LARGHEZZA_TELA - 14, y, Tastiera::scrivi("{persiane_chiudi} {persiane_apri}: miscela più povera, più ricca    in fondo alla corsa torna al pilota"), 1, Allinea::destra, 0);
        if (!posto_ && !a_terra() && v.scheda().silenziatore.c_e) piccolo_.disegna(t, LARGHEZZA_TELA - 14, y, Tastiera::scrivi("{persiane_chiudi} {persiane_apri}: inserisce il silenziatore, libera lo scarico    due volte lo stesso tasto: ci bada il pilota"), 1, Allinea::destra, 0);
        if (!posto_ && !a_terra() && v.scheda().persiane.ci_sono) piccolo_.disegna(t, LARGHEZZA_TELA - 14, y, Tastiera::scrivi("{persiane_chiudi} {persiane_apri}: chiude e apre le persiane del radiatore    {serbatoio} due volte: via il serbatoio principale"), 1, Allinea::destra, 0);
        sotto = y + 6;
    }
    sezioni(t, sotto);
}

// ---------------------------------------------------------------- la sezione a raggi X
// Quello che i nostri colpi hanno attraversato. Solo i nostri: di quello che fanno gli altri si vede l'effetto, come allora

std::map<std::string, Sagoma> Volo::sagome(const Scena& z) {
    std::map<std::string, Sagoma> r;
    for (const auto& x : z.raggi.lastre) {
        if (x.che >= Radiografia::Che::uomo || r.contains(x.sagoma())) continue;
        for (const auto& c : z.corpi)
            if (x.che == Radiografia::Che::aereo && c.scheda().nome == x.nome && (c.scheda().arma_in_piu() && c.scheda().aggiunta) == x.aggiunta) { r.emplace(x.sagoma(), Sagoma::di(Velivolo::costruisci(c.scheda()))); break; }
        for (const auto& m : z.mezzi)
            if (x.che == Radiografia::Che::mezzo && m.scheda().nome == x.nome) { r.emplace(x.nome, Sagoma::di(Mezzo::costruisci(m.scheda()))); break; }
    }
    return r;
}

void Volo::raggi() {
    if (!pref_.raggi) return cartello("la sezione a raggi X è spenta nelle impostazioni");
    raggi_su_ = !raggi_su_, cartello(raggi_su_ ? "sezione a raggi X dei nostri colpi" : "niente sezione a raggi X");
}

void Volo::sezioni(Tela& t, int y) {
    if (!raggi_su_ || !pref_.raggi || a_terra() || z_->raggi.lastre.empty()) return;
    const Radiografia& x = z_->raggi.lastre.back();
    const double da = z_->t - x.ultimo;
    if (da > 6.5 * pref_.cartelli) return;
    if (x.che < Radiografia::Che::uomo && !sagome_.contains(x.sagoma())) for (auto& [n, s] : sagome(*z_)) sagome_.try_emplace(n, std::move(s));
    const auto s = sagome_.find(x.sagoma());
    const auto quanto = pref_.raggi > 1 ? SezioneX::Quanto::tutto : SezioneX::Quanto::macchine;
    int destra = LARGHEZZA_TELA - 14;
    if (s != sagome_.end() && x.che < Radiografia::Che::uomo) destra -= 224, sezione_.disegna(t, {destra, y, 224, 138}, x, &s->second, pal_, quanto, da), destra -= 6;
    if (quanto == SezioneX::Quanto::tutto && !x.corpi.empty()) {          // di chi è stato preso, quello che sta peggio
        int k = 0;
        for (std::size_t i = 1; i < x.corpi.size(); ++i) if (x.corpi[i].morto > x.corpi[S(k)].morto || (x.corpi[i].morto == x.corpi[S(k)].morto && x.corpi[i].emorragia > x.corpi[S(k)].emorragia)) k = static_cast<int>(i);
        sezione_corpo_.disegna(t, {destra - 138, y, 138, 152}, x, nullptr, pal_, quanto, da, k);
    }
}

// ---------------------------------------------------------------- i segnali alla pattuglia
// Radio non ce n'è: si dondolano le ali, si alza un braccio, e chi è lontano o ha da fare non vede niente [F 09 §6.2]

bool Volo::comanda_lui() const { return sor_ && (sor_->ordine.pattuglia.posto == Pattuglia::Posto::capo || sor_->condotta().capo_caduto); }
Schiera Volo::prossima_schiera() const { return static_cast<Schiera>((static_cast<int>(sor_->schiera()) + 1) % SCHIERE); }

void Volo::gesti() {
    if (!sor_ || sor_->ordine.pattuglia.posto == Pattuglia::Posto::nessuno) return cartello("volate da soli: non c'è nessuno a cui fare segno");
    lavagna_ = !lavagna_, lavagna_t_ = 9;
}
void Volo::gesto(int n) {
    if (!sor_ || sor_->ordine.pattuglia.posto == Pattuglia::Posto::nessuno) return;
    if (posto_) return cartello("ai comandi c'è il pilota: T per tornare davanti");
    if (n == 0) n = dito_;
    const bool noi = comanda_lui();
    if (n == (noi ? 7 : 2)) {
        annuncio_ = sor_->saluta(*z_), annuncio_t_ = 3.5, dito_ = n, lavagna_t_ = 6;
        return;
    }
    if (n < 1 || n > (noi ? 6 : 1)) return;
    static constexpr Segnale CHE[]{Segnale::seguitemi, Segnale::attaccate, Segnale::quello, Segnale::copritemi, Segnale::seguitemi, Segnale::a_casa};
    const std::string r = sor_->segnala(*z_, noi ? CHE[n - 1] : Segnale::nemici, noi && n == 5 ? prossima_schiera() : sor_->schiera());
    if (!r.empty()) annuncio_ = r, annuncio_t_ = 3.5;
    dito_ = n, lavagna_t_ = 6;
}

void Volo::disegna_lavagna(Tela& t, const Pittore& p) {
    const bool noi = comanda_lui();
    const auto gente = sor_->compagni(*z_);
    // sopra ognuno il suo nome, finché la lavagna è aperta
    for (const auto& c : gente) {
        if (c.come == Sortita::Compagno::Come::perduto || c.come == Sortita::Compagno::Come::via) continue;
        const auto& v = z_->corpi[S(c.corpo)];
        double x = 0, y = 0, z = 0;
        if (v.lontano || !p.occhio().proietta(v.pos + V3{0, 0, 3.5}, x, y, z) || norma(v.pos - z_->corpi[0].pos) > 1500) continue;
        if (x > 20 && x < LARGHEZZA_TELA - 20 && y > 20 && y < ALTEZZA_TELA - 20) piccolo_.disegna(t, static_cast<int>(x), static_cast<int>(y) - 12, c.nome + (c.guida ? ", il capo" : ""), 1, Allinea::centro, 0);
    }
    struct Riga { std::string s; bool viva; };
    std::vector<Riga> righe;
    if (noi)
        righe = {{"1  con me, " + std::string(nome_di(sor_->schiera())), true}, {"2  all'attacco", true}, {"3  attaccate quello che ho davanti", true}, {"4  copritemi dall'alto", true}, {"5  cambiate: " + std::string(nome_di(prossima_schiera())), true}, {"6  a casa", true}};
    else righe = {{"1  nemici in vista: guardate di là", true}};
    righe.push_back({noi ? "7  un saluto con la mano" : "2  un saluto con la mano", true});
    static constexpr const char* COME[]{"in formazione", "staccato", "combatte", "torna indietro", "rientrato", "non c'è più", "insegue"};
    const int L = 236, A = 30 + 12 * static_cast<int>(righe.size()) + 12 * static_cast<int>(gente.size()) + 12, X = 14, Y = ALTEZZA_TELA - 52 - A;
    // ardesia nella sua cornice di faggio
    for (int y = -5; y < A + 5; ++y)
        for (int x = -5; x < L + 5; ++x) {
            const bool orlo = x < 0 || y < 0 || x >= L || y >= A;
            const double vena = rumore(x * (y < 0 || y >= A ? 0.04 : 0.5), y * (y < 0 || y >= A ? 0.5 : 0.04), 77);
            if (orlo) t.pixel(X + x, Y + y, rampa::LEGNO.in(x == -5 || y == -5 ? 11 : x == L + 4 || y == A + 4 ? 3 : 6 + static_cast<int>(3 * vena)));
            else t.pixel(X + x, Y + y, rampa::NERO.in((x == 0 || y == 0 ? 0 : 1) + (rumore(x * 0.03, y * 0.09, 78) * 0.9 + retino(x, y) * 0.5 > 0.95 ? 1 : 0)));
        }
    const std::uint8_t gesso = rampa::TELA.in(14), smorto = rampa::TELA.in(8), forte = rampa::ROSSO.in(11);
    medio_.disegna(t, X + 8, Y + 5, noi ? "Segnali alla pattuglia" : "Dietro al capo", gesso);
    int y = Y + 23;
    for (std::size_t i = 0; i < righe.size(); ++i, y += 12) {
        if (static_cast<int>(i) + 1 == dito_) t.rettangolo_pieno(X + 4, y - 1, L - 8, 11, rampa::NERO.in(4));
        piccolo_.disegna(t, X + 8, y, righe[i].s, gesso);
    }
    for (int x = 6; x < L - 6; ++x) if (retino(x, y) < 0.7) t.pixel(X + x, y + 2, smorto);
    y += 7;
    const auto& io = z_->corpi[0];
    for (const auto& c : gente) {
        const auto& v = z_->corpi[S(c.corpo)];
        const bool perso = c.come == Sortita::Compagno::Come::perduto || c.come == Sortita::Compagno::Come::via;
        piccolo_.disegna(t, X + 8, y, taglia(piccolo_, c.nome + (c.guida ? " (capo)" : ""), 100), perso ? smorto : gesso);
        const std::uint8_t k = c.come == Sortita::Compagno::Come::perduto ? forte : perso ? smorto : gesso;
        std::string s = COME[static_cast<int>(c.come)];
        if (!perso) s += "  " + std::to_string(static_cast<int>(std::lround(norma(v.pos - io.pos) / 10) * 10)) + " m";
        piccolo_.disegna(t, X + L - 8, y, s, k, Allinea::destra), y += 12;
    }
}

// Un foglio della carta piegato sul ginocchio: scorre a scatti, come quando si gira la piega
// Il quaderno dell'istruttore: che cosa si fa adesso, quanto se n'è fatto, dove si va
int Volo::quaderno(Tela& t) {
    using namespace rampa;
    const int X = 10, W = 286;
    const auto& v = z_->corpi[0];
    const auto testo = a_capo(piccolo_, Tastiera::scrivi(lez_->prova().testo), W - 24);
    V3 dove;
    std::string nome, verso;
    if (meta(dove, nome)) {
        const V3 m = dove - v.pos, av = v.q.ruota({1, 0, 0});
        const double d = std::hypot(m.x, m.y), g = std::remainder(std::atan2(m.y, m.x) - std::atan2(av.y, av.x), 2 * PI) * 180 / PI;
        char r[120];
        std::snprintf(r, sizeof r, d < 950 ? "%s: %.0f m, " : "%s: %.0f00 m, ", nome.c_str(), d < 950 ? std::round(d / 10) * 10 : std::round(d / 100));
        verso = r + (std::abs(g) < 8 ? std::string("davanti") : std::to_string(static_cast<int>(std::lround(std::abs(g) / 5) * 5)) + "° a " + (g > 0 ? "sinistra" : "destra"));
    }
    const int H = 40 + 11 * static_cast<int>(testo.size()) + (verso.empty() ? 0 : 12) + 34;
    foglio_bianco(t, {X, X, W, H}, 0.92, 512);
    medio_.disegna(t, X + 12, X + 8, lez_->pagina(lez_->tema).nome, NERO.in(1));
    piccolo_.disegna(t, X + W - 12, X + 10, lez_->finita() ? "finita" : std::to_string(lez_->quale() + 1) + " di " + std::to_string(lez_->prove()), CUOIO.in(2), Allinea::destra);
    t.linea_orizzontale(X + 12, X + W - 13, X + 24, CUOIO.in(3));
    int y = X + 31;
    for (const auto& r : testo) piccolo_.disegna(t, X + 12, y, r, NERO.in(1)), y += 11;
    if (!verso.empty()) piccolo_.disegna(t, X + 12, y + 1, verso, ROSSO.in(2)), y += 12;
    y += 3;
    const int lungo = W - 24, pieno = static_cast<int>(std::lround(std::clamp(lez_->quanto(), 0.0, 1.0) * (lungo - 2)));
    t.cornice(X + 12, y, lungo, 6, CUOIO.in(2));
    for (int j = 1; j < 5; ++j) for (int i = 1; i <= pieno; ++i) if (retino(X + i, y + j) < 0.8) t.pixel(X + 12 + i, y + j, ROSSO.in(3));      // a matita rossa
    piccolo_.disegna(t, X + 12, y + 10, lez_->misura(), CUOIO.in(1));
    if (auto_ || lez_->mostrata()) piccolo_.disegna(t, X + W - 12, y + 10, auto_ ? "vola l'istruttore" : "senza voto", ROSSO.in(3), Allinea::destra);
    piccolo_.disegna(t, X + 12, y + 22, Tastiera::scrivi("{automatico}: lo fa vedere l'istruttore    {aiuto}: tutti i tasti"), CUOIO.in(3));
    return X + H + 6;
}
// Un'asta e un cencio rosso che sventola: da passare accanto, rullando
void Volo::bandierine(Pittore& p) const {
    using namespace rampa;
    const V3 w = z_->meteo.vento_a(3);
    const V3 via = norma(w) > 0.3 ? unita(V3{w.x, w.y, 0}) : V3{1, 0, 0};
    for (const V3& b : lez_->bandiere()) {
        const double d = norma(b - p.occhio().pos);
        if (d > 1500) continue;
        const V3 lato{-via.y, via.x, 0};
        const double grosso = 0.02 + d * 0.0008;
        for (double k = -grosso; k <= grosso; k += std::max(0.012, d * 0.0012)) p.filo(b + lato * k, b + lato * k + V3{0, 0, 2.7}, false, LEGNO.in(6));
        const double passo = std::max(0.02, d * 0.0011);
        for (double h = 0; h < 0.75; h += passo)
            for (int i = 0; i < 5; ++i) {
                auto q = [&](double u) { return b + via * (u * 1.05) + lato * (0.12 * u * std::sin(z_->t * 7 - u * 5)) + V3{0, 0, 2.65 - h - 0.12 * u * u}; };
                p.filo(q(i / 5.0), q((i + 1) / 5.0), false, ROSSO.in(3 + (std::sin(z_->t * 7 - i) > 0.2) + (h < 0.4)));
            }
    }
}

void Volo::carta_sul_ginocchio(Tela& t) {
    const auto& v = z_->corpi[0];
    const int W = ginocchio_.larghezza(), H = ginocchio_.altezza(), X = LARGHEZZA_TELA - W - 22, Y = ALTEZZA_TELA - H - 46;
    if (gin_.r.w == 0 || !gin_.dentro(gin_.x(v.pos.x), gin_.y(v.pos.y), 46)) {
        gin_.r = {0, 0, W, H}, gin_.mpp = 62;
        V3 c = v.pos;
        if (sor_) {                // un po' avanti, verso dove si va
            V3 dove = v.pos;
            std::string nome;
            meta(dove, nome);
            const V3 m = dove - v.pos, m2{m.x, m.y, 0};
            c += m2 * std::min(0.5, 70 * gin_.mpp / std::max(1.0, norma(m2)));
        }
        const auto& te = Teatro::piave();
        gin_.cx = std::clamp(c.x, te.ovest + W * gin_.mpp / 2, te.est - W * gin_.mpp / 2), gin_.cy = std::clamp(c.y, te.sud + H * gin_.mpp / 2, te.nord - H * gin_.mpp / 2);
        const CaratteriCarta k{&grande_, &medio_, &piccolo_};
        disegna_carta(ginocchio_, gin_, te, k, &z_->linea);
        if (sor_) {
            const Missione m = sor_->scheda(*z_);
            disegna_tappe(ginocchio_, gin_, m.tappe, m.casa, piccolo_);
            if (const auto& s = sor_->ordine.scenario) {        // i posti che contano, cerchiati a matita rossa
                const Rettangolo tutto{0, 0, W, H};
                auto cerchia = [&](V3 p, double raggio) {
                    const int n = 40;
                    for (int i = 0; i < n; i += 1) {
                        const double a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
                        linea_spessa(ginocchio_, gin_.x(p.x) + raggio * std::cos(a), gin_.y(p.y) + raggio * std::sin(a), gin_.x(p.x) + raggio * std::cos(b), gin_.y(p.y) + raggio * std::sin(b), rampa::ROSSO.in(4), 1, &tutto);
                    }
                };
                for (const auto& q : s->scopi) {
                    if (q.che == Scenario::Scopo::Che::raggiungi || q.che == Scenario::Scopo::Che::rifornisci) cerchia(q.p, std::max(5.0, q.raggio / gin_.mpp));
                    if ((q.che == Scenario::Scopo::Che::distruggi || q.cosa) && q.chi >= 0) cerchia(s->robe[S(q.chi)].p, 8);
                }
            }
        }
    }
    foglio_bianco(t, {X - 6, Y - 6, W + 12, H + 12}, 0.86, 510);
    for (int y = 0; y < H; ++y) std::copy_n(ginocchio_.riga(y), W, t.riga(Y + y) + X);
    for (int x : {W / 3, 2 * W / 3})   // le pieghe
        for (int y = 0; y < H; ++y) if (retino(x, y) < 0.55) t.pixel(X + x, Y + y, rampa::TERRA.in(6));
    // noi: una freccia a matita copiativa
    const V3 av = v.q.ruota({1, 0, 0});
    const double g = std::atan2(av.y, av.x), px = X + gin_.x(v.pos.x), py = Y + gin_.y(v.pos.y);
    const Rettangolo in{X, Y, W, H};
    auto p = [&](double a, double l) { return std::pair{px + l * std::cos(g + a), py - l * std::sin(g + a)}; };
    const auto [ax, ay] = p(0, 9);
    const auto [bx, by] = p(2.5, 7);
    const auto [cx, cy] = p(-2.5, 7);
    for (int giro = 0; giro < 2; ++giro) {
        const std::uint8_t col = giro ? rampa::ROSSO.in(3) : rampa::TELA.in(11);
        const int l = giro ? 2 : 4;
        linea_spessa(t, ax, ay, bx, by, col, l, &in), linea_spessa(t, ax, ay, cx, cy, col, l, &in), linea_spessa(t, bx, by, cx, cy, col, l, &in);
    }
    if (!sor_ || !sor_->ordine.scenario || lez_) return;
    // in una missione scritta, sopra la carta, il foglietto di che cosa si deve fare
    struct Nota { std::vector<std::string> testo; int stato; };
    std::vector<Nota> note;
    int alto = 14;
    for (const auto& q : sor_->scopi()) note.push_back({a_capo(piccolo_, q.testo + (q.stato == 0 && q.quanto > 0.005 && q.quanto < 0.995 ? ", " + std::to_string(static_cast<int>(100 * q.quanto)) + " %" : "") + (q.facoltativo ? " (se si può)" : ""), W - 26), q.stato}), alto += 10 * static_cast<int>(note.back().testo.size()) + 3;
    const Rettangolo f{X - 6, Y - 14 - alto, W + 12, alto};
    if (note.empty() || f.y < 4) return;
    foglio_bianco(t, f, 0.93, 511);
    int y = f.y + 8;
    for (const auto& n : note) {
        const std::uint8_t c = n.stato == 1 ? rampa::VERDE.in(3) : n.stato == 2 ? rampa::ROSSO.in(3) : rampa::NERO.in(1);
        t.cornice(X + 2, y, 7, 7, rampa::CUOIO.in(1));
        if (n.stato == 1) linea_spessa(t, X + 3, y + 3, X + 5, y + 6, c, 1, &f), linea_spessa(t, X + 5, y + 6, X + 11, y - 2, c, 1, &f);
        if (n.stato == 2) linea_spessa(t, X + 1, y - 1, X + 9, y + 7, c, 1, &f), linea_spessa(t, X + 9, y - 1, X + 1, y + 7, c, 1, &f);
        for (const auto& r : n.testo) piccolo_.disegna(t, X + 16, y, r, c), y += 10;
        y += 3;
    }
}

}  // namespace kots
