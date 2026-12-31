#include "suono/ascolto.hpp"

#include "suono/aria.hpp"
#include "suono/banca.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
float F(double x) { return static_cast<float>(x); }

// Livelli alla sorgente. Dove una fonte c'è, viene da lì; gli altri sono [S], scelti perché le proporzioni fra loro stiano in piedi
constexpr double RIPARO = 0.40;              // −8 dB: fra lo scarico e il pilota ci sono capotta e tavola [S]
constexpr double BOCCA = 1600;               // Pa a un metro, di fianco, arma da 7,7: 150–165 dB di picco all'orecchio di chi spara [F]
constexpr double TRECCIA = 0.32;             // −10 dB: la fune ritorta canta meno del filo liscio della formula, perché i trefoli a elica rompono i vortici [S]
constexpr double SENTE = 0.004;              // Pa: sotto, nemmeno si calcola

double frequenza(int i) { return 60 * std::pow(2.0, 0.36 * i); }   // i gradini della tabella dell'aria
double libero(double cavalli) { return pascal(119 + 10 * std::log10(std::max(1.0, cavalli)) - 11); }   // scarico senza marmitta, Pa a un metro (TM 5-805-4)

// La nota di ciò che è stato colpito, dalle sue misure
double nota(const Velivolo& v, const Parte& p, Botta::Che che) {
    const std::array<double, 3> s{2 * p.semi.x, 2 * p.semi.y, 2 * p.semi.z};
    const double lungo = std::max({s[0], s[1], s[2]}), corto = std::min({s[0], s[1], s[2]});
    switch (che) {
        case Botta::Che::tela: {   // membrana: tiro 1200 N/m, 0,14 kg/m², fra due centine a 33 cm; se è lacera o bagnata si allenta
            const double tiro = 1200 * misto(0.35, 1.0, p.tela) * (1 - 0.35 * v.bagnato), a = 0.33, b = std::clamp(0.5 * lungo, 0.4, 0.9);
            return 0.5 * std::sqrt(tiro / 0.14) * std::sqrt(1 / (a * a) + 1 / (b * b));
        }
        case Botta::Che::legno: {  // barra d'abete libera: 1,028·h/L²·√(E/ρ)
            const double L = std::clamp(lungo, 0.35, 1.5), h = std::clamp(corto, 0.018, 0.05);
            return std::clamp(1.028 * h / (L * L) * 4820, 70.0, 900.0);
        }
        case Botta::Che::metallo:
            switch (p.tipo) {
                case Tipo::motore: return v.motore.rotativo ? 990 : 640;   // anello di una canna, Ø 112 e parete 5 mm; il blocco in linea è più pesante
                case Tipo::cofano: return 310;
                case Tipo::radiatore: return 820;
                case Tipo::arma: return 1750;
                case Tipo::mozzo: case Tipo::asse: return 1350;
                default: return 1100;
            }
        case Botta::Che::olio: return 240;
        case Botta::Che::benzina: return 165;
        case Botta::Che::acqua: return 310;
        case Botta::Che::stoffa: return 90;
        case Botta::Che::sangue: break;            // macchia, non suona
    }
    return 300;
}
std::array<bool, 3> bielle_di(const Velivolo& v) {
    std::array<bool, 3> r{};
    for (int n = 0; n < v.quanti_motori(); ++n) r[static_cast<std::size_t>(n)] = v.motore_n(n).biella;
    return r;
}
Specie specie(Botta::Che c) {
    switch (c) {
        case Botta::Che::tela: return Specie::tela;
        case Botta::Che::legno: return Specie::legno;
        case Botta::Che::metallo: return Specie::metallo;
        case Botta::Che::stoffa: return Specie::corpo;
        default: return Specie::liquido;
    }
}
double forte(Botta::Che c) {       // Pa a un metro per un colpo di forza 1 [S]
    switch (c) {
        case Botta::Che::tela: return 55;
        case Botta::Che::legno: return 85;
        case Botta::Che::metallo: return 120;
        case Botta::Che::stoffa: return 45;
        default: return 65;
    }
}
Pasta materia(Botta::Che c) { return c == Botta::Che::legno ? Pasta::legno : c == Botta::Che::tela || c == Botta::Che::stoffa ? Pasta::tela : Pasta::metallo; }
std::uint8_t arma_di(const std::string& nome) { return banca() ? static_cast<std::uint8_t>(banca()->arma(nome)) : std::uint8_t{0}; }
}  // namespace

void Ascolto::azzera() { *this = Ascolto{}; }

double Ascolto::taglio(double r) const {     // Hz oltre cui l'aria di oggi, in r metri, si mangia 3 dB
    if (r * assorbe_.back() < 3) return 20000;
    for (std::size_t i = 1; i < assorbe_.size(); ++i)
        if (r * assorbe_[i] >= 3) {
            const double a = r * assorbe_[i - 1], b = r * assorbe_[i], t = std::clamp((3 - a) / std::max(1e-9, b - a), 0.0, 1.0);
            return misto(frequenza(static_cast<int>(i) - 1), frequenza(static_cast<int>(i)), t);
        }
    return 20000;
}

Via Ascolto::via(V3 da, double r, double chiuso) const {
    const V3 u = o_.q.inversa(unita(da - o_.pos));   // nella testa: y a sinistra, x davanti
    const double lato = std::clamp(u.y, -1.0, 1.0) * liscio(0.15, 0.9, r);   // ciò che è addosso non ha un lato solo
    double f = std::min({taglio(r), chiuso, u.x < 0 ? misto(20000, 9000, -u.x) : 20000.0});
    double g = 1;
    if (o_.a_bordo) f = std::min(f, 7500.0), g = 0.8;   // il casco di cuoio [S]
    Via v;
    for (int k = 0; k < 2; ++k) {
        const double s = k ? -lato : lato, ombra = std::max(0.0, -s);   // l'orecchio in ombra sente meno, e meno gli acuti
        v.passa[S(k)] = F(g * (1 + 0.18 * std::max(0.0, s) - 0.45 * ombra)), v.taglio[S(k)] = F(std::min(f, misto(20000, 2300, std::sqrt(ombra))));
    }
    v.scarto = F(0.00063 * lato);
    return v;
}

const QuadroSonoro& Ascolto::segui(const Scena& z, const Orecchio& o, double dt) {
    z_ = &z, o_ = o;
    q_.motori.clear(), q_.fili.clear(), q_.soffi.clear(), q_.impulsi.clear();
    q_.t = z.t;
    for (std::size_t i = 0; i < mani_.size();) {
        if ((mani_[i].tra -= dt) > 0) { ++i; continue; }
        q_.impulsi.push_back({z.t, mani_[i].s, F(mani_[i].p), 0.001f, F(mani_[i].f), 0.3f, caso_.prossimo(), {}});
        mani_.erase(mani_.begin() + static_cast<std::ptrdiff_t>(i));
    }
    const double h = std::max(0.0, o.pos.z);
    gradi_ = z.meteo.gradi(h), umido_ = z.meteo.umido, atm_ = isa(h).p / 101325, c_ = velocita_suono(gradi_);
    if (prima_ < 0) {              // il primo ascolto: ciò che è già successo è già passato
        scoppi_.clear();
        for (const auto& b : z.batterie) scoppi_.push_back(b.scoppi.size()), partiti_.push_back(b.sparati);
        botti_ = z.botti.size(), impatti_ = z.impatti.size();
    }
    for (std::size_t i = 0; i < assorbe_.size(); ++i) assorbe_[i] = assorbe(frequenza(static_cast<int>(i)), gradi_, umido_, atm_);
    for (const auto& v : z.corpi) velivolo(v, dt);
    palle(dt), terra(dt);
    corpo(dt);
    arrivi();
    q_.sordo = F(std::clamp(sordo_, 0.0, 1.0)), q_.fischia = F(std::clamp(fischia_, 0.0, 1.0));
    prima_ = z.t;
    return q_;
}

void Ascolto::velivolo(const Velivolo& v, double dt) {
    const bool nuovo = !mem_.contains(v.numero);
    Memoria& m = mem_[v.numero];
    if (nuovo) {
        for (const auto& a : v.armi) m.colpi.push_back(a.colpi);
        for (const auto& c : v.cavi) m.cavi.push_back(c.integro);
        for (const auto& p : v.parti) m.parti.push_back(p.attiva);
        m.quadro = v.quadro_rotto, m.botte = v.botte.empty() ? -1e9 : v.botte.back().t, m.lavoro = v.lavoro_terra, m.scavo = v.scavo, m.vampata = v.vampata, m.scoppi = v.scoppi, m.bielle = bielle_di(v), m.a_terra = v.a_terra, m.rubinetto = v.comandi.rubinetto;
    }
    for (int n = 0; n < v.quanti_motori(); ++n) if (v.parte_motore(n) >= 0 && v.parti[S(v.parte_motore(n))].attiva) motore(v, m, n);
    if (norma(v.pos - o_.pos) < 250) fili(v);
    soffi(v, m, dt), fatti(v, m, dt);
}

// Il motore si sente com'era quando il suono è partito: più lontano è, più indietro si guarda nella sua storia
void Ascolto::motore(const Velivolo& v, Memoria& m, int n) {
    const auto& e = v.motore_n(n);
    auto& storia = m.storie[S(n)];
    const bool casa = o_.a_bordo && (v.numero == o_.a_bordo || v.origine == o_.a_bordo);
    const V3 dove = v.in_mondo(v.parti[S(v.parte_motore(n))].cg + V3{0.1, 0, -0.35});   // lo scarico, in basso
    const float forza = F(e.coppia_motore > 0 ? std::clamp(e.coppia_motore / e.coppia0, 0.0, 1.2) : 0.0);
    if (storia.empty())          // chi compare volava già: il suo suono di poco fa è in viaggio
        for (double fa = 12; fa > 0; fa -= 0.25) storia.push_back({z_->t - fa, dove - v.vel * fa, v.vel, v.q.ruota({1, 0, 0}), F(e.giri), forza, F(e.mancanza), F(e.spinta), F(std::max(0.0, e.coppia_elica * e.giri))});
    storia.push_back({z_->t, dove, v.vel, v.q.ruota({1, 0, 0}), F(e.giri), forza, F(e.mancanza), F(e.spinta), F(std::max(0.0, e.coppia_elica * e.giri))});
    while (storia.size() > 2 && z_->t - storia.front().t > 14) storia.pop_front();
    std::size_t lo = 0, hi = storia.size() - 1;     // l'ultimo istante il cui suono è già arrivato
    auto arrivato = [&](std::size_t i) { return (z_->t - storia[i].t) * c_ >= norma(storia[i].pos - o_.pos); };
    if (!casa) {
        if (!arrivato(0)) return;                     // non si sente ancora
        while (lo < hi) {
            const std::size_t k = (lo + hi + 1) / 2;
            if (arrivato(k)) lo = k;
            else hi = k - 1;
        }
    } else lo = hi;
    const Passato& p = storia[lo];
    const V3 verso = o_.pos - p.pos;
    const double r = std::max(0.9, norma(verso));
    const V3 raggio = verso * (1 / r);
    const double doppler = casa ? 1.0 : std::clamp((1 - punto(o_.vel, raggio) / c_) / (1 - punto(p.vel, raggio) / c_), 0.5, 2.0);
    VoceMotore w;
    w.chi = v.numero + 100000 * n, w.specie = e.rotativo ? VoceMotore::Specie::rotativo : VoceMotore::Specie::linea, w.cilindri = static_cast<int>(std::min<std::size_t>(12, e.cilindri.size()));
    w.giri = F(p.giri * doppler), w.nominali = F(e.giri0), w.forza = p.forza, w.mancanza = p.mancanza;
    w.scarico = F(libero(v.scheda().motore.cavalli) / r * (casa ? RIPARO : 1.0) * (v.scheda().motore.a_v && e.acqua0 > 0 ? 0.62 : 1.0) * (v.silenziato && !v.silenziatore_sfondato ? v.scheda().silenziatore.sente : 1.0));      // lo SPAD ha due tubi lunghi fin dietro il pilota (l'R.E.8 due camini corti): chi lo vola oggi lo trova silenzioso [T1; il numero è S]
    if (w.scarico < SENTE) return;
    for (std::size_t i = 0; i < S(w.cilindri); ++i) w.canna[i] = e.cilindri[i] ? F(e.salute[i]) : 0.0f;
    w.batte = F(std::clamp(1.3 * (e.usura - 0.15), 0.0, 1.0) * std::min(1.0, p.giri / e.giri0 * 1.5)), w.biella = e.biella && p.giri > 3;
    w.riduzione = F(e.riduzione), w.denti = e.riduzione == 1 || e.scollegato ? 0.0f : F((0.22 + 0.30 * p.forza + 1.6 * (1 - e.riduttore)) * std::min(1.0, p.giri / e.giri0));
    w.detona = F(liscio(0.86, 1.02, e.calore)), w.stride = F(e.grippato ? std::min(1.0, p.giri / 25.0) : 0.6 * liscio(0.97, 1.03, e.calore) * (p.giri > 5));
    // L'elica: Gutin, e accanto al disco il campo vicino, che con le armoniche muore in fretta. Una pala monca o assente libera le armoniche dispari
    double pala[2]{};
    for (std::size_t j = 0; j < 2; ++j)
        if (v.pale_n(n)[j] >= 0 && v.parti[S(v.pale_n(n)[j])].attiva) pala[j] = misto(0.55, 1.0, v.parti[S(v.pale_n(n)[j])].sano);
    const double tutto = pala[0] + pala[1], R = e.raggio_elica;
    if (tutto > 0 && p.giri > 4 && v.mozzo_n(n) >= 0 && v.parti[S(v.mozzo_n(n))].attiva)
        for (int k = 1; k <= 16; ++k) {
            const double insieme = std::abs(pala[0] + (k % 2 ? -pala[1] : pala[1])) / tutto * (v.scheda().motore.pale != 4 || k % 4 == 0 ? 1.0 : k % 2 ? 0.707 : 0.0);      // quattro pale: resta una armonica su quattro
            if (insieme < 1e-3) continue;
            const double lontano = gutin(k, p.spinta, p.potenza, R, p.giri * e.riduzione, c_, r, punto(raggio, p.asse)), addosso = r < 6 * R ? 0.5 * std::abs(p.spinta) / (PI * R * R) * std::exp(-k * r / R) : 0.0;
            w.elica[S(k - 1)] = F(insieme * (lontano + addosso));
        }
    w.pale = v.scheda().motore.pale;
    if (casa) {
        const double flusso = v.velocita + 1.4 * e.velocita_indotta;
        w.scia = F(0.0013 * flusso * flusso * liscio(0.05, 0.4, p.giri / e.giri0));
    }
    w.via = via(p.pos, r);
    q_.motori.push_back(w);
}

// Tiranti e controventi: ognuno canta la sua nota, che sale col vento. Quello tranciato manca al coro
void Ascolto::fili(const Velivolo& v) {
    const Aria aria = z_->meteo.aria(v.pos.z);
    const V3 corre = v.q.inversa(v.vel - z_->meteo.vento_a(z_->alto(v.pos)) - z_->amb.vento);
    const double R = v.motore.raggio_elica, soffio = 1.6 * v.motore.velocita_indotta;
    int k = -1;
    for (const auto& c : v.cavi) {
        ++k;
        if (!c.integro || c.asta || (c.tipo != Fune::volo && c.tipo != Fune::atterraggio)) continue;
        for (std::size_t j = 0; j + 1 < c.punti.size(); ++j) {
            const V3 a = c.punti[j], b = c.punti[j + 1], mezzo = (a + b) * 0.5, l = b - a;
            const double lungo = norma(l);
            if (lungo < 0.4) continue;
            const V3 verso = l * (1 / lungo);
            V3 u = corre;
            if (std::abs(mezzo.y) < R && std::abs(mezzo.z) < R) u.x += soffio * (1 - std::abs(mezzo.y) / R * 0.6);
            // sopra l'ala l'aria corre di più, sotto di meno, e ogni treccia ha il suo tiro: le note stanno vicine, non uguali [S]
            const double sua = 1 + 0.07 * std::sin(2.4 * k + 1.7 * static_cast<double>(j)) + 0.05 * std::clamp(mezzo.z - 0.4, -0.7, 0.7);
            const double traverso = sua * norma(u - verso * punto(u, verso)), r = std::max(0.9, norma(v.in_mondo(mezzo) - o_.pos));
            const Eolico e = eolico(traverso, c.diametro, lungo, r, aria.rho, c_);
            if (e.p < SENTE * 5 || e.f > 17000) continue;
            const Via w = via(v.in_mondo(mezzo), r);
            VoceFilo f;
            f.chi = v.numero * 1000 + k * 10 + static_cast<int>(j), f.f = F(e.f), f.banda = F(std::max(2.2 * e.banda, 0.045 * e.f));   // il vento dietro l'elica è sporco: la nota si allarga [S]
            for (std::size_t s = 0; s < 2; ++s) f.p[s] = F(TRECCIA * e.p * liscio(250, 150, r)) * w.passa[s] / std::sqrt(1 + static_cast<float>(e.f * e.f) / (w.taglio[s] * w.taglio[s]));
            q_.fili.push_back(f);
        }
    }
}

void Ascolto::soffi(const Velivolo& v, Memoria& m, double dt) {
    const double r = std::max(0.9, norma(v.pos - o_.pos)), rho = z_->meteo.aria(v.pos.z).rho;
    const bool casa = o_.a_bordo && v.numero == o_.a_bordo;
    if (r > 1500) return;
    auto metti = [&](Timbro t, double p1, V3 progetto, double f, double ritmo, double chiuso = 20000) {
        const V3 qui = v.in_mondo(progetto);
        const double d = std::max(0.9, norma(qui - o_.pos)), p = p1 / d;
        if (p < SENTE) return;
        q_.soffi.push_back({v.numero, t, F(p), F(f), F(ritmo), via(qui, d, chiuso)});
    };
    const double q = 0.5 * rho * v.velocita * v.velocita;
    if (casa) {                    // il vento sulle orecchie: la testa sporge dal parabrezza, e di traverso peggiora
        const double flusso = v.velocita + 1.2 * v.motore.velocita_indotta, qa = 0.5 * rho * flusso * flusso;
        const V3 fronte = v.q.inversa(o_.q.ruota({1, 0, 0}));
        const double gira = std::acos(std::clamp(fronte.x, -1.0, 1.0)), traverso = std::sin(v.beta) * 2.2 + 0.35 * fronte.y;
        VoceSoffio w;
        w.chi = v.numero, w.timbro = Timbro::vento, w.p = F(0.0030 * qa * (1 + 0.5 * liscio(0.3, 1.6, gira) + 1.2 * std::abs(std::sin(v.beta)))), w.f = F(0.55 * flusso / 0.24);
        w.via.passa = {F(std::clamp(1 + traverso, 0.45, 1.8)), F(std::clamp(1 - traverso, 0.45, 1.8))};
        if (w.p > SENTE) q_.soffi.push_back(w);
    } else if (!v.a_terra) metti(Timbro::rotola, 0.0007 * q, {0, 0, 0}, 3.5 * v.velocita + 60, 3);   // un aereo che plana, visto da fuori: un fruscio

    // fuoco: ruggisce quanto brucia, e il vento lo attizza
    double fuoco = 0;
    V3 centro;
    for (const auto& p : v.parti)
        if (p.attiva && p.fuoco > 0) fuoco += p.fuoco, centro += p.cg * p.fuoco;
    if (fuoco > 0.02) metti(Timbro::fuoco, 1.8 * std::sqrt(fuoco) * (1 + v.velocita / 60), centro * (1 / fuoco), 150 + 1.5 * v.velocita, 18 + 30 * std::min(1.0, fuoco));

    // tela lacera: sbatte tanto più in fretta quanto più è corta e forte il vento
    if (r < 120 && v.velocita > 8) {
        double area = 0;
        V3 dove;
        for (const auto& p : v.parti) {
            if (!p.attiva || p.interna) continue;
            double a = 0;
            for (const auto& f : p.fori)
                if ((f.segno == Segno::strappo || f.segno == Segno::bruciatura) && f.r > 0.018f) a += static_cast<double>(4 * f.r * f.r);
            const bool tela = p.tipo == Tipo::ala || p.tipo == Tipo::alettone || p.tipo == Tipo::stabilizzatore || p.tipo == Tipo::equilibratore || p.tipo == Tipo::timone || p.tipo == Tipo::deriva || p.tipo == Tipo::fusoliera;
            if (tela && p.tela < 0.95) a += 0.12 * (1 - p.tela);
            area += a, dove += p.cg * a;
        }
        if (area > 0.0015) {
            const double lembo = std::clamp(std::sqrt(area), 0.04, 0.6);
            metti(Timbro::sbatte, 0.020 * q * std::pow(area, 0.6), dove * (1 / area), 900, std::clamp(0.13 * v.velocita / lembo, 7.0, 75.0));
        }
    }
    if (v.trema > 0.02 && r < 200) metti(Timbro::tremito, 26 * v.trema, v.id.inf[0][1] >= 0 ? v.parti[S(v.id.inf[0][1])].cg * 0.4 : V3{}, 210, 13);

    // liquidi e pressioni che scappano
    for (const auto& t : v.serbatoi)
        if (t.pressione && t.sfiato > 0 && t.aria > 0.012 && v.parti[S(t.parte)].attiva) metti(Timbro::fischio, 0.9 * std::sqrt(t.aria / 0.2 * t.sfiato / 6.4e-5), v.parti[S(t.parte)].cg, 2100 + 9000 * t.aria, 5, 6500);
    for (int n = 0; n < v.quanti_motori(); ++n) {
        const auto& e = v.motore_n(n);
        if (v.parte_motore(n) < 0 || !v.parti[S(v.parte_motore(n))].attiva) continue;
        const double getto = 20 * e.vapore + (e.acqua0 > 0 && e.acqua_kg > 0.2 && e.calore > 0.45 ? 2.5 * std::min(0.4, e.perdita_acqua) : 0.0);
        if (getto > 0.01) metti(Timbro::vapore, 2.2 * std::min(2.0, getto), v.parti[S(v.parte_motore(n))].cg + V3{-0.3, 0, 0.5}, 3000, 14);
    }
    // a terra: ruote che rotolano, legno che striscia
    m.potenza_terra += (std::max(0.0, v.lavoro_terra - m.lavoro) / std::max(1e-3, dt) - m.potenza_terra) * std::min(1.0, dt * 8);
    const double corre = std::hypot(v.vel.x, v.vel.y);
    if (v.a_terra && corre > 0.7 && r < 700) {
        const bool ruote = !v.rottame && ((v.id.ruota[0] >= 0 && v.parti[S(v.id.ruota[0])].attiva) || (v.id.ruota[1] >= 0 && v.parti[S(v.id.ruota[1])].attiva));
        const double duro = v.toccato == Terreno::ghiaia ? 1.6 : v.toccato == Terreno::prato ? 0.8 : v.toccato == Terreno::acqua ? 0.6 : 1.2;
        if (v.mare.scafo) metti(Timbro::striscia, 0.10 * std::min(1.0, corre / 5) + 2.6 * v.mare.velo * std::min(1.4, corre / 18), {0.6, 0, -0.35}, 520 + 30 * corre, 2.5 + 0.25 * corre);      // l'acqua contro la carena
        else if (ruote) metti(Timbro::rotola, 2.2 * duro * std::pow(corre / 20, 1.3), {0.4, 0, -1.2}, v.toccato == Terreno::ghiaia ? 420 : 170, 3 + 0.5 * corre);
        const double w = m.potenza_terra;
        if (w > (ruote ? 9000.0 : 900.0)) metti(Timbro::striscia, 0.022 * duro * std::sqrt(w), v.in_progetto(v.dove_terra), v.toccato == Terreno::ghiaia ? 1100 : v.toccato == Terreno::acqua ? 1500 : 480, 9);
    }
}

// Ciò che è successo dal quadro prima: spari, colpi presi, cavi e longheroni che cedono, vetri, urti
void Ascolto::fatti(const Velivolo& v, Memoria& m, double dt) {
    const double t = z_->t, r = norma(v.pos - o_.pos);
    const bool casa = o_.a_bordo && (v.numero == o_.a_bordo || v.origine == o_.a_bordo);
    auto parte = [&](Specie s, double quando, V3 progetto, double uno, double f, double grande, double durata = 0.0005) {
        Fronte q;
        q.t = quando, q.p = v.in_mondo(progetto), q.specie = s, q.uno = uno, q.f = f, q.grande = grande, q.durata = durata, q.seme = caso_.prossimo(), q.di = v.origine ? v.origine : v.numero;
        lancia(q);
        return fronti_.size() - 1;
    };
    // --- spari: l'istante esatto lo dice l'arma, che conta quanto manca al prossimo
    for (std::size_t k = 0; k < v.armi.size(); ++k) {
        const auto& a = v.armi[k];
        if (a.colpi < m.colpi[k]) {
            const double giro = 60 / a.ritmo, fa = std::clamp(giro - a.attesa, 0.0, dt), quando = t - fa;
            const V3 bocca = v.in_mondo(a.bocca), verso = unita(o_.pos - bocca);
            const double avanti = punto(verso, v.q.ruota({1, 0, 0})), dir = 0.42 + 0.95 * std::pow(0.5 + 0.5 * avanti, 1.3);   // la vampa spinge in avanti: dietro si sente meno [S]
            const std::size_t i = parte(Specie::bocca, quando, a.bocca, BOCCA * dir * std::sqrt(a.massa * a.v0 * a.v0 / (0.0113 * 740 * 740)) * (casa && a.sepolta ? 0.55 : 1.0), 125, 0.3, 0.00038);
            fronti_[i].arma = arma_di(a.nome), fronti_[i].eco = 0.8 * liscio(45, 3, z_->alto(v.pos));      // in quota attorno a chi spara non c'è niente che risponda
            if (casa && a.sepolta) fronti_[i].chiuso = 2600;
            if (casa) parte(Specie::congegno, quando + 0.012, v.parti[S(a.parte)].cg, a.sepolta ? 26 : 40, a.sepolta ? 1150 : 1620, 0.3);   // Vickers: ginocchiera leggera; Schwarzlose: una massa sola, pesante
        }
        m.colpi[k] = a.colpi;
    }
    // --- l'otturatore del moschetto: tirato, spinto, chiuso. Fra un colpo e l'altro è tutto quello che si sente
    m.leva.resize(v.moschetti.size(), 1.0);
    for (std::size_t k = 0; k < v.moschetti.size(); ++k) {
        const auto& f = v.moschetti[k];
        const bool carica = f.mani > 0;
        const double c = carica ? 2 - f.mani / Moschetto::RICARICA : f.attesa > 0 ? 1 - f.attesa / Moschetto::CICLO : 0.0;      // 1..2: sta infilando il caricatore
        auto passa = [&](double x, double uno, double nota_) { if (m.leva[k] < x && c >= x) parte(Specie::congegno, t, f.occhio() + f.asse() * 0.27, uno, nota_, 0.3); };
        if (carica) passa(1.18, 9, 2300), passa(1.64, 12, 1500), passa(1.87, 11, 2600);
        else passa(0.46, 9, 2300), passa(0.67, 11, 2600);
        m.leva[k] = c;
    }
    // --- colpi presi: la botta dice che materiale, il pezzo dice che nota
    for (const auto& b : v.botte)
        if (b.t > m.botte && b.parte >= 0 && b.che != Botta::Che::sangue) {      // il sangue macchia, non suona
            const auto& p = v.parti[S(b.parte)];
            const double f = nota(v, p, b.che);
            if (r < 700) parte(specie(b.che), b.t, b.p, forte(b.che) * std::sqrt(std::max(0.05f, b.forza)), f, std::clamp(static_cast<double>(b.forza) / 2.5, 0.0, 1.0));
            if (!casa && o_.a_bordo && b.di == o_.a_bordo && r < 600) {      // l'abbiamo preso noi. Nella realtà il motore copriva quasi tutto: è un aiuto, e ha il suo volume [S]
                const std::size_t i = parte(Specie::segno, b.t, b.p, 85 * std::sqrt(std::clamp(static_cast<double>(b.forza), 0.3, 1.5)), f, 0.3);
                fronti_[i].materia = materia(b.che);
            }
        }
    if (!v.botte.empty()) m.botte = std::max(m.botte, v.botte.back().t);
    // --- cavi: la nota sta nel tiro che avevano
    for (std::size_t k = 0; k < v.cavi.size(); ++k) {
        const auto& c = v.cavi[k];
        if (m.cavi[k] && !c.integro && !c.punti.empty()) {
            double lungo = 0;
            for (std::size_t j = 0; j + 1 < c.punti.size(); ++j) lungo = std::max(lungo, norma(c.punti[j + 1] - c.punti[j]));
            const double tiro = std::max(250.0, c.tiro), lineare = 7800 * PI * 0.25 * c.diametro * c.diametro;
            const bool tubo = c.tipo == Fune::benzina || c.tipo == Fune::olio || c.tipo == Fune::acqua;
            const V3 mezzo = c.punti[c.punti.size() / 2];
            if (r < 500) {
                if (tubo) parte(Specie::metallo, t, mezzo, 60, 900, 0.3);
                else parte(Specie::fune, t, mezzo, 70 * std::sqrt(tiro / 2000), std::clamp(std::sqrt(tiro / lineare) / (2 * std::max(0.5, lungo)), 28.0, 900.0), 0.5);
            }
        }
        m.cavi[k] = c.integro;
    }
    // --- pezzi che se ne vanno: il più grosso apre, altri due lo seguono; ognuno suona di quello che è
    std::vector<int> persi;
    for (std::size_t k = 0; k < v.parti.size(); ++k) {
        if (m.parti[k] && !v.parti[k].attiva) persi.push_back(static_cast<int>(k));
        m.parti[k] = v.parti[k].attiva;
    }
    if (!persi.empty() && r < 2500) {
        const std::size_t n = std::min<std::size_t>(3, persi.size());
        std::partial_sort(persi.begin(), persi.begin() + static_cast<std::ptrdiff_t>(n), persi.end(), [&](int a, int b) { return v.parti[S(a)].massa > v.parti[S(b)].massa; });
        for (std::size_t j = 0; j < n; ++j) {
            const auto& p = v.parti[S(persi[j])];
            const double g = std::clamp(p.massa / 14, 0.12, 1.0), meno = j ? 0.65 / static_cast<double>(j) : 1.0, quando = j ? t + 0.09 * static_cast<double>(j) * caso_.uniforme(0.6, 1.6) : t;
            const bool ferro = p.tipo == Tipo::gamba || p.tipo == Tipo::asse || p.tipo == Tipo::ruota || p.tipo == Tipo::motore || p.tipo == Tipo::cofano || p.tipo == Tipo::radiatore || p.tipo == Tipo::mozzo || p.tipo == Tipo::serbatoio || p.tipo == Tipo::arma;
            const bool vestito = p.tipo == Tipo::ala || p.tipo == Tipo::alettone || p.tipo == Tipo::stabilizzatore || p.tipo == Tipo::equilibratore || p.tipo == Tipo::deriva || p.tipo == Tipo::timone || p.tipo == Tipo::fusoliera;
            parte(Specie::schianto, quando, p.giunto.pos, meno * (260 * std::sqrt(g) + 60), nota(v, p, Botta::Che::legno), g);
            if (ferro) parte(Specie::metallo, quando + 0.004, p.giunto.pos, meno * 180 * std::sqrt(g), nota(v, p, Botta::Che::metallo) * 0.6, g);
            if (vestito && p.tela > 0.05) parte(Specie::strappo, quando + 0.03, p.giunto.pos, meno * 150 * std::sqrt(g * p.tela), 300, g);
        }
    }
    for (std::size_t k = 0; k < v.quadro_rotto.size(); ++k) {
        if (v.quadro_rotto[k] && !m.quadro[k] && r < 60) parte(Specie::vetro, t, v.id.abitacolo >= 0 ? v.parti[S(v.id.abitacolo)].cg + V3{0.55, 0, 0.3} : V3{}, 45, 3000, 0.5);
        m.quadro[k] = v.quadro_rotto[k];
    }
    for (int n = 0; n < v.quanti_motori(); ++n)
        if (const int k = v.parte_motore(n); v.motore_n(n).biella && !m.bielle[S(n)] && k >= 0) parte(Specie::schianto, t, v.parti[S(k)].cg, 420, 95, 0.8), parte(Specie::metallo, t, v.parti[S(k)].cg, 420, 430, 1);
    m.bielle = bielle_di(v);
    if (v.comandi.rubinetto != m.rubinetto && casa) parte(Specie::leva, t, v.parti[S(v.id.abitacolo)].cg, 16, 1500, 0.2);
    m.rubinetto = v.comandi.rubinetto;
    if (casa && v.comandi.pompa && (m.pompa -= dt) <= 0) m.pompa = 0.62, parte(Specie::leva, t, v.parti[S(v.id.abitacolo)].cg, 11, 520, 0.2);   // la pompa a mano, una corsa dopo l'altra
    // --- il legno che lavora: sotto carico scricchiola prima di cedere, ed è l'avviso che un pilota ascoltava
    if (r < 40 && !v.a_terra) {
        double uso = 0;
        const Parte* chi = nullptr;
        for (const auto& p : v.parti)
            if (p.attiva && (p.tipo == Tipo::ala || p.tipo == Tipo::cabana || p.tipo == Tipo::montante) && p.giunto.uso > uso) uso = p.giunto.uso, chi = &p;
        if (chi && uso > 0.55 && caso_.uniforme() < dt * 14 * std::pow((uso - 0.55) / 0.45, 1.5)) parte(Specie::scricchiolio, t, chi->giunto.pos, 14 + 60 * (uso - 0.55), caso_.uniforme(330, 780), std::clamp((uso - 0.5) * 1.6, 0.0, 1.0));
    }
    // --- la terra
    const double giu = v.lavoro_terra - m.lavoro, buca = v.scavo - m.scavo;
    if (r < 4000 && giu > 0) {
        if (m.urto < 1e-6 || t - m.urto > 0.09) {
            const double E = giu + 2 * buca;
            if (E > 220) {
                const double g = std::clamp(std::log10(E / 200) / 3.2, 0.05, 1.0), uno = 22 * std::pow(E / 1000, 0.42);
                const V3 qui = v.in_progetto(v.dove_terra);
                parte(v.toccato == Terreno::acqua ? Specie::spruzzo : Specie::tonfo, t, qui, uno, 60, g), m.urto = t;
                if (E > 9000 && v.toccato == Terreno::vigneto) parte(Specie::schianto, t + 0.03, qui, 0.6 * uno, 240, g);
            }
        }
    }
    // la cellula che si trascina si smonta: listelli, lamiere, tela che si impiglia. Più svelta va e più lavoro fa, più sono fitti [S]
    if (v.a_terra && r < 700 && m.potenza_terra > 900 && v.toccato != Terreno::acqua) {
        const double corre = std::hypot(v.vel.x, v.vel.y), w = std::min(1.0, std::sqrt(m.potenza_terra / 60000));
        if (corre > 1.5 && caso_.uniforme() < dt * (2 + 9 * w)) {
            const double a = caso_.uniforme(), g = caso_.uniforme(0.05, 0.15 + 0.35 * w);
            const V3 qui = v.in_progetto(v.dove_terra);
            if (a < 0.55) parte(Specie::legno, t, qui, 60 * w, caso_.uniforme(120, 420), g);
            else if (a < 0.75) parte(Specie::metallo, t, qui, 55 * w, caso_.uniforme(300, 800), g);
            else if (a < 0.92) parte(Specie::strappo, t, qui, 50 * w, 300, g);
            else parte(Specie::schianto, t, qui, 90 * w, 240, g);
        }
    }
    m.lavoro = v.lavoro_terra, m.scavo = v.scavo, m.a_terra = v.a_terra;
    if (v.vampata > m.vampata + 0.05) {
        Fronte q;
        q.t = t, q.p = v.dove_vampa, q.specie = Specie::vampa, q.uno = 260 * std::sqrt(v.vampata - m.vampata), q.grande = std::clamp((v.vampata - m.vampata) / 25, 0.1, 1.0), q.seme = caso_.prossimo(), q.di = v.numero;
        lancia(q);
    }
    m.vampata = std::max(m.vampata, v.vampata);
    if (v.scoppi > m.scoppi) {      // la lamiera che si apre di colpo: un tonfo secco sotto la vampata
        Fronte q;
        q.t = t, q.p = v.dove_vampa, q.specie = Specie::scoppio, q.kg = 0.05, q.seme = caso_.prossimo(), q.di = v.numero;
        lancia(q);
    }
    m.scoppi = v.scoppi;
}

// La palla corre più del suo suono: chi ce l'ha vicino sente prima la frustata, poi lo sparo
void Ascolto::palle(double dt) {
    const V3 vento = z_->meteo.vento_a(z_->alto(o_.pos)) + z_->amb.vento;
    int gia = 0;
    for (const auto& k : z_->colpi) {
        if (k.tiratore == o_.a_bordo && o_.a_bordo) continue;
        const V3 r = o_.pos - k.c.p;
        if (punto(r, r) > 360000) continue;
        const V3 v = k.c.v - vento;
        const double V = norma(v), M = V / c_;
        if (M < 1.03) continue;
        const V3 u = v * (1 / V);
        const double lungo = punto(r, u), b = norma(r - u * lungo), qui = b / std::sqrt(M * M - 1), corsa = V * std::min(dt, k.c.eta);
        if (b > 90 || lungo > qui || lungo + corsa <= qui) continue;   // il punto da cui l'onda arriva proprio qui l'ha passato adesso
        if (k.c.tipo == Munizione::scheggia && ++gia > 12) continue;    // di schegge ne passano a centinaia: bastano le prime
        Fronte f;
        f.t = z_->t - (qui - lungo) / V, f.p = k.c.p + u * (lungo - qui), f.specie = Specie::fronte_sonoro, f.passa_a = std::max(0.3, b), f.mach = M, f.calibro = k.c.calibro, f.seme = caso_.prossimo(), f.di = k.tiratore;
        lancia(f);
    }
}

void Ascolto::terra(double dt) {
    const Scena& z = *z_;
    if (scoppi_.size() != z.batterie.size()) scoppi_.assign(z.batterie.size(), 0), partiti_.assign(z.batterie.size(), 0);
    for (std::size_t b = 0; b < z.batterie.size(); ++b) {
        const auto& q = z.batterie[b];
        if (scoppi_[b] > q.scoppi.size()) scoppi_[b] = 0;
        for (; scoppi_[b] < q.scoppi.size(); ++scoppi_[b]) {
            const auto& s = q.scoppi[scoppi_[b]];
            const bool g = s.tipo == Proietto::granata;
            Fronte f;
            f.t = s.t, f.p = s.p, f.specie = g ? Specie::scoppio : Specie::shrapnel, f.kg = g ? s.kg * s.resa : 0.045, f.seme = s.seme;   // la carica dello shrapnel sfonda solo il fondello [S]
            lancia(f);
        }
        if (q.mezzi.empty() && q.sparati > partiti_[b]) {   // batteria lontana, solo calcolo: la salva
            for (int k = 0; k < q.sparati - partiti_[b]; ++k) {
                Fronte f;
                f.t = z.t + 0.11 * k * caso_.uniforme(0.5, 1.4), f.p = q.pos + V3{12.0 * k, 0, 0}, f.specie = Specie::cannone, f.kg = 0.16, f.seme = caso_.prossimo();
                lancia(f);
            }
        }
        partiti_[b] = q.sparati;
    }
    if (botti_ > z.botti.size()) botti_ = 0;
    for (; botti_ < z.botti.size(); ++botti_) {
        const auto& b = z.botti[botti_];
        Fronte f;
        f.t = b.t, f.p = b.p, f.seme = b.seme;
        if (b.vampa && b.kg < 0.01) {        // un fucile
            const double avanti = punto(unita(o_.pos - b.p), b.dir);
            f.arma = arma_di("fucile"), f.eco = liscio(60, 10, z.alto(b.p));
            f.specie = Specie::bocca, f.uno = 1.05 * BOCCA * (0.42 + 0.95 * std::pow(0.5 + 0.5 * avanti, 1.3)), f.durata = 0.00042;
        } else if (b.vampa) f.specie = Specie::cannone, f.kg = 0.16;   // mezzo chilo di polvere, che spinge soprattutto la granata [S]
        else f.specie = Specie::scoppio, f.kg = b.kg + 0.004 * b.benzina;      // la vampata: un tonfo più grosso di quello che romperebbe
        lancia(f);
        if (!b.vampa && b.su.liquido()) {    // la colonna che si alza, e poi ricade [S]
            const double kg = std::max(0.02, b.kg);
            Fronte q;
            q.t = b.t + 0.05, q.p = b.p, q.specie = Specie::spruzzo, q.uno = 90 * std::cbrt(kg) * liscio(0.05, 0.8, b.su.fondo), q.grande = std::clamp(0.35 + 0.25 * std::log10(kg / 0.1), 0.25, 1.0), q.seme = caso_.prossimo();
            if (q.uno > 1) lancia(q);
        }
    }
    int quale = 0;
    for (const auto& r : z.razzi) {          // un sibilo ruvido che si allontana; alla partenza, uno schiocco di fiamma
        if (quale >= 6) break;
        const double d = std::max(1.5, norma(r.p - o_.pos));
        if (r.eta <= dt + 1e-9) {
            Fronte f;
            f.t = z.t - r.eta, f.p = r.p, f.specie = Specie::vampa, f.uno = 34, f.f = 90, f.grande = 0.35, f.durata = 0.004, f.seme = r.seme;
            lancia(f);
        }
        if (const double k = r.arde(); k > 0.05 && 26 * k / d > SENTE) {
            const double dop = std::clamp(1 / (1 + punto(r.v - o_.vel, (r.p - o_.pos) * (1 / d)) / c_), 0.6, 1.6);
            q_.soffi.push_back({9100 + 2 * static_cast<int>(r.seme % 400), Timbro::vapore, F(26 * k / d), F(2400 * dop), 14, via(r.p, d)});
            if (r.spinge()) q_.soffi.push_back({9101 + 2 * static_cast<int>(r.seme % 400), Timbro::fuoco, F(17 / d), F(230 * dop), 60, via(r.p, d)});
        }
        ++quale;
    }
    if (impatti_ > z.impatti.size()) impatti_ = 0;
    for (; impatti_ < z.impatti.size(); ++impatti_) {
        const auto& i = z.impatti[impatti_];
        if (norma(i.p - o_.pos) > 160 || i.scheggia) continue;
        Fronte f;
        f.t = i.t, f.p = i.p, f.specie = Specie::zolla, f.uno = 40, f.grande = 0.1, f.seme = i.seme;
        if (i.sotto.liquido() || i.su == Impatto::Su::acqua) f.specie = Specie::spruzzo, f.uno = 30;
        lancia(f);
    }
    int k = 0;
    for (const auto& m : z.mezzi) {          // autocarri: quattro cilindri con la marmitta, e le gomme piene sulla ghiaia
        ++k;
        const double r = std::max(1.0, norma(m.pos - o_.pos));
        const V3 n = (o_.pos - m.pos) * (1 / r);
        if (!m.cilindri.empty() && m.giri > 60 && r < 1500) {
            VoceMotore w;
            w.chi = 5000 + k, w.specie = VoceMotore::Specie::camion, w.cilindri = static_cast<int>(std::min<std::size_t>(12, m.cilindri.size()));
            const double dop = (1 - punto(o_.vel, n) / c_) / (1 - punto(m.vel, n) / c_);
            w.giri = F(m.giri * 2 * PI / 60 * dop), w.nominali = F(m.scheda().motore.giri * 2 * PI / 60), w.forza = F(std::clamp(0.25 + 0.75 * m.gas, 0.0, 1.0)), w.scarico = F(0.10 * libero(m.scheda().motore.cavalli) / r);
            for (std::size_t i = 0; i < S(w.cilindri); ++i) w.canna[i] = m.cilindri[i] ? 1.0f : 0.0f;
            w.stride = m.grippato ? 0.8f : 0.0f, w.detona = F(liscio(0.9, 1.05, m.calore)), w.via = via(m.pos, r);
            if (w.scarico > SENTE) q_.motori.push_back(w);
        }
        const double v = norma(m.vel);
        auto soffia = [&](Timbro t, double uno, double f, double ritmo) { if (uno / r > SENTE) q_.soffi.push_back({5000 + k, t, F(uno / r), F(f), F(ritmo), via(m.pos, r)}); };
        if (v > 0.3 && r < 400) soffia(Timbro::rotola, 0.25 * v, 520, 5 + 2 * v);
        double fuoco = 0;
        for (const auto& p : m.pezzi) fuoco += p.fuoco;
        if (fuoco > 0.02) soffia(Timbro::fuoco, 1.8 * std::sqrt(fuoco), 150, 18 + 30 * std::min(1.0, fuoco));
        if (m.perdita_acqua > 0.01 && m.acqua > 0.2 && m.calore > 0.5) soffia(Timbro::vapore, 1.5 * std::min(1.0, 3 * m.perdita_acqua), 3000, 14);
    }
    passi_.resize(z.uomini.size());          // un passo è un piede che scende
    for (std::size_t i = 0; i < z.uomini.size(); ++i) {
        const auto& u = z.uomini[i];
        if (u.mezzo >= 0 || u.caduto || norma(u.pos - o_.pos) > 70) continue;
        const double v = std::hypot(u.vel.x, u.vel.y);
        for (int l = 0; l < 2; ++l) {
            const double su = u.posa.s[S(CAVIGLIA + l)].z - u.pos.z;
            bool& alto = passi_[i].alto[S(l)];
            if (su > 0.165) alto = true;
            else if (alto && su < 0.125) {
                alto = false;
                if (v < 0.3) continue;
                Fronte f;
                f.t = z.t, f.p = u.posa.s[S(CAVIGLIA + l)], f.specie = Specie::passo, f.uno = 0.35 * (0.6 + 0.4 * v), f.seme = caso_.prossimo();
                lancia(f);
            }
        }
    }
    const double alto = std::max(0.0, o_.pos.z), basso = std::exp(-alto / 600);
    if (z.meteo.pioggia > 0 && alto < z.meteo.base) q_.soffi.push_back({9000, Timbro::pioggia, F(0.05 * std::sqrt(z.meteo.pioggia) * (1 + (o_.a_bordo ? norma(o_.vel) / 14 : 0))), 900, F(35 + 12 * z.meteo.pioggia), {}});
    q_.soffi.push_back({9001, Timbro::fronte, F(0.05 * basso), 48, 1, {}});   // il fronte, lontano: non tace mai [S]
    if ((tuono_ -= dt) <= 0) {
        tuono_ = -3.5 * std::log(std::max(0.02, caso_.uniforme()));
        const double a = caso_.uniforme(0, 2 * PI), d = caso_.uniforme(3500, 9000);
        Impulso i;             // un grosso calibro chissà dove: arriva già vecchio, e solo i bassi
        i.t = z.t + 0.02, i.specie = Specie::cannone, i.p = F(0.12 * scoppio_in_aria(d, 6).picco * basso), i.durata = 0.011f, i.seme = caso_.prossimo(), i.via = via(o_.pos + V3{std::cos(a) * d, std::sin(a) * d, 0}, d);
        if (i.p > 0.02f) q_.impulsi.push_back(i);
    }
}

// Chi pilota: il cuore e il fiato, che si sentono quando fuori si spegne tutto; e le orecchie dopo uno scoppio
void Ascolto::corpo(double dt) {
    sordo_ = std::max(0.0, sordo_ - dt / 5), fischia_ = std::max(0.0, fischia_ - dt / 11);
    if (!o_.a_bordo) return;
    const Pilota& u = z_->pilota_di(o_.a_bordo);
    if (!u.vivo) {
        sordo_ = std::min(1.0, sordo_ + dt * 0.9);
        return;
    }
    const double via_ = 1 - liscio(0.25, 0.85, u.coscienza), male = std::max({via_, 0.8 * u.dolore, liscio(4.4, 3.0, u.sangue)});
    sordo_ = std::max(sordo_, 0.85 * via_);
    if (male > 0.15) {
        const double battiti = 1.45 + 1.0 * male;
        if ((cuore_ -= dt) <= 0) cuore_ = 1 / battiti, q_.impulsi.push_back({z_->t, Specie::cuore, F(16 * male), 0.001f, 46, 0.5f, caso_.prossimo(), {}});
        if ((fiato_ -= dt) <= 0) fiato_ = 1.9 - 0.8 * male, q_.impulsi.push_back({z_->t, Specie::respiro, F(5 * male), 0.001f, 900, 0.5f, caso_.prossimo(), {}});
    } else cuore_ = fiato_ = 0;
}

void Ascolto::arrivi() {
    for (std::size_t k = 0; k < fronti_.size();) {
        Fronte& f = fronti_[k];
        const bool casa = o_.a_bordo && f.di == o_.a_bordo && f.kg == 0 && f.mach == 0;
        const double corso = std::max(0.0, z_->t - f.t) * c_, r = std::max(0.35, norma(f.p - o_.pos)), manca = casa ? -1.0 : r - corso;   // ciò che vibra attaccato al sedile arriva subito
        if (!casa && f.manca < 1e17 && f.manca - manca > 60) {   // si è cambiato posto d'ascolto: quell'onda qui è già passata
            f = fronti_.back(), fronti_.pop_back();
            continue;
        }
        if (manca > 0) {
            f.manca = manca;
            if (z_->t - f.t > 24) f = fronti_.back(), fronti_.pop_back();
            else ++k;
            continue;
        }
        Impulso i;
        i.t = casa ? f.t : std::min(z_->t, z_->t + manca / c_), i.specie = f.specie, i.f = F(f.f), i.grande = F(f.grande), i.seme = f.seme, i.arma = f.arma, i.eco = F(f.eco), i.materia = f.materia, i.addosso = casa;
        double picco = 0, durata = f.durata;
        if (f.kg > 0) {
            const Onda o = scoppio_in_aria(r, f.kg);
            picco = o.picco, durata = o.durata;
        } else if (f.mach > 0) {
            const Onda o = onda_di_testa(f.mach, f.passa_a, f.calibro, 4 * f.calibro, c_, atm_ * 101325);
            picco = o.picco, durata = o.durata;
        } else {
            picco = f.specie == Specie::segno ? f.uno * std::exp(-r / 230) : f.uno / std::max(0.6, r);
            if (casa && !(f.specie == Specie::bocca)) picco = std::max(picco, f.uno * 0.45);   // il resto passa anche per il legno del sedile [S]
        }
        i.p = F(picco), i.durata = F(durata), i.via = via(f.p, r, f.chiuso);
        if (picco > 1500 && f.kg > 0) sordo_ = std::max(sordo_, liscio(1500, 30000, picco)), fischia_ = std::max(fischia_, liscio(1200, 15000, picco));
        if (picco > 5 * SENTE) q_.impulsi.push_back(i);
        f = fronti_.back(), fronti_.pop_back();
    }
}

}  // namespace kots
