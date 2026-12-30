// I segni della guerra: come nascono, come si scrivono, quanto durano. I tempi di riparazione sono stime [S], ragionate su chi se ne occupava: avieri sul campo,
// territoriali sulle strade, pontieri di notte, contadini con l'aratro. Vicino alla linea nessuno va a raccogliere niente.

#include "nucleo/segni.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "nucleo/clima.hpp"
#include "nucleo/rumore.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/scrittura.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double piano(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
double sorte(const Orma& s, std::uint32_t k) { return grana(static_cast<int>(std::floor(s.p.x * 4)), static_cast<int>(std::floor(s.p.y * 4)), 900 + k); }
bool piena(int da, int a) {                    // il Piave è uscito dal suo filo e ha rimescolato il greto
    for (int n = da; n <= a; ++n) if (Clima::piave().livello(n, 12) > 1.2) return true;
    return false;
}
constexpr const char* VERSO = "ALI DI RAME SEGNI 1", *VERSO_DI_PRIMA = "KOTS SEGNI 1";      // il gioco ha cambiato nome, i salvataggi restano buoni
char cifra(double x) { return static_cast<char>('0' + std::clamp(static_cast<int>(std::lround(x * 9)), 0, 9)); }
double valore(char c) { return std::clamp(c - '0', 0, 9) / 9.0; }
bool sano_a_terra(const Velivolo& v) { return !v.rottame && v.pezzi_attivi() + 3 > static_cast<int>(v.parti.size()) && v.fuoco_massimo() < 0.05; }
}  // namespace

Orma buca(V3 p, double r, Spoletta come, V3 arrivo) {
    Orma s;
    s.che = Orma::Che::buca, s.p = p, s.r = r, s.n = static_cast<int>(come);
    if (const double v = norma(arrivo); v > 1e-6) {
        const double giu = std::clamp(-arrivo.z / v, 0.0, 1.0);          // il seno dell'angolo di caduta: sotto i venti gradi la buca è un solco, sopra i sessanta è tonda
        s.q = std::fmod(std::atan2(arrivo.y, arrivo.x) + 2 * PI, 2 * PI), s.n += 10 * static_cast<int>(std::lround(9 * liscio(0.87, 0.30, giu)));
    }
    return s;
}
double raggio_buca(double kg, bool percussione) { return (percussione ? 0.85 : 0.55) * std::cbrt(kg); }

double resta(const Orma& s, int giorno, double ora) {
    const double d = giorno - s.giorno + (ora - s.ora) / 24;
    if (d <= 0) return 0;
    if (s.che == Orma::Che::casa || s.che == Orma::Che::albero) return 1;          // per questa guerra restano così
    const Teatro& te = Teatro::piave();
    const auto q = te.qui(s.p.x, s.p.y);
    const double linea = std::abs(te.dal_fronte(s.p.x, s.p.y));
    const bool campo = std::any_of(te.campi.begin(), te.campi.end(), [&](const auto& c) { return std::hypot(c.x - s.p.x, c.y - s.p.y) < 420; });
    auto entro = [&](double vita) { return d < vita ? 1 - 0.5 * d / vita : 0.0; };
    switch (s.che) {
        case Orma::Che::buca: {
            if (campo) return entro(0.25 + 0.35 * s.r * (0.6 + 0.8 * sorte(s, 1)));  // gli avieri con la pala: su quel prato si deve atterrare
            if (q.strada < 4 + s.r) return entro(0.8 + 0.7 * s.r);
            if (q.ferro < 4 + s.r) return entro(0.5 + 0.4 * s.r);                    // i ferrovieri del genio: prima dei treni della notte, se possono
            if (q.fiume < 0) return piena(s.giorno, giorno) ? 0 : 1;
            if (linea < 900) return std::max(0.55, 1 - d / 400);
            for (int n = s.giorno + 10 + static_cast<int>(25 * sorte(s, 2)); n <= giorno; ++n)                  // l'aratura di primavera, quella d'autunno
                if (const int m = data_di(n).mese; m == 3 || m == 4 || m == 10 || m == 11) return 0;
            return std::max(0.3, 1 - d / 200);
        }
        case Orma::Che::rogo: {
            if (campo) return entro(25);
            double cresce = 0;                                                       // l'erba ricopre la cenere solo quando cresce
            for (int n = s.giorno; n < giorno; ++n) cresce += std::clamp((Clima::piave().giornata(n).tx - 9) / 14, 0.0, 1.0);
            return std::max(0.0, 1 - cresce / 45);
        }
        case Orma::Che::relitto: case Orma::Che::carcassa: {
            if (q.fiume < 0 && piena(s.giorno, giorno)) return 0;
            if (campo) return entro(0.4 + 0.8 * sorte(s, 3));
            if (linea < 700) return entro(25 + 45 * sorte(s, 3));                     // sotto il tiro di tutti e due: resta lì a disfarsi
            if (q.strada < 5) return entro(0.4 + 0.5 * sorte(s, 3));
            return entro(1.2 + 3.5 * sorte(s, 3));
        }
        case Orma::Che::arredo: {
            const auto t = static_cast<Arredo>(s.n);
            const double grave = 0.3 + 0.7 * std::max(s.r, s.q);
            return entro(grave * (t == Arredo::hangar ? 7 + 6 * sorte(s, 4) : t == Arredo::baracca ? 5 + 4 * sorte(s, 4) : t == Arredo::tenda ? 2 + 2 * sorte(s, 4) : 0.8 + 0.8 * sorte(s, 4)));
        }
        case Orma::Che::campata: {                                                  // i pontieri lavorano al buio: contano le notti passate
            const double notti = std::floor(giorno + (ora - 3) / 24.0) - std::floor(s.giorno + (s.ora - 3) / 24.0);
            return notti < 1 + std::floor(2.4 * sorte(s, 5)) ? 1 : 0;
        }
        default: return 1;
    }
}

Orme Orme::leggi(const std::string& percorso) {
    Orme k;
    std::ifstream f(percorso);
    std::string riga;
    if (!f || !std::getline(f, riga) || (riga != VERSO && riga != VERSO_DI_PRIMA)) return k;
    while (std::getline(f, riga)) {
        std::istringstream r(riga);
        r.imbue(std::locale::classic());
        Orma s;
        int che = -1;
        if (!(r >> che >> s.giorno >> s.ora >> s.p.x >> s.p.y >> s.p.z >> s.r >> s.q >> s.n) || che < 0 || che > static_cast<int>(Orma::Che::campata)) continue;
        if (!std::isfinite(s.p.x + s.p.y + s.p.z + s.r + s.q + s.ora) || std::abs(s.p.x) > 2e5 || std::abs(s.p.y) > 2e5 || s.r < 0 || s.r > 50) continue;
        s.che = static_cast<Orma::Che>(che);
        if (s.che == Orma::Che::relitto || s.che == Orma::Che::carcassa) {
            if (!(r >> s.assetto.w >> s.assetto.x >> s.assetto.y >> s.assetto.z >> s.nome >> s.pezzi) || s.nome.find('/') != std::string::npos) continue;
            const double l = std::sqrt(s.assetto.w * s.assetto.w + s.assetto.x * s.assetto.x + s.assetto.y * s.assetto.y + s.assetto.z * s.assetto.z);
            if (!(l > 0.5 && l < 2)) continue;
            s.assetto.w /= l, s.assetto.x /= l, s.assetto.y /= l, s.assetto.z /= l;
        }
        k.tutti.push_back(std::move(s));
    }
    return k;
}

bool Orme::aggiungi(const std::string& percorso, const std::vector<Orma>& nuovi) {
    if (nuovi.empty()) return true;
    std::error_code e;
    const bool vuoto = !std::filesystem::exists(percorso, e) || std::filesystem::file_size(percorso, e) == 0;
    std::ofstream f = in_coda(percorso);
    if (!f) return false;
    if (vuoto) f << VERSO << '\n';
    for (const auto& s : nuovi) {
        std::ostringstream o;
        o.imbue(std::locale::classic()), o.setf(std::ios::fixed), o.precision(3);
        o << static_cast<int>(s.che) << ' ' << s.giorno << ' ' << s.ora << ' ' << s.p.x << ' ' << s.p.y << ' ' << s.p.z << ' ' << s.r << ' ' << s.q << ' ' << s.n;
        if (s.che == Orma::Che::relitto || s.che == Orma::Che::carcassa) {
            o.precision(5);
            o << ' ' << s.assetto.w << ' ' << s.assetto.x << ' ' << s.assetto.y << ' ' << s.assetto.z << ' ' << s.nome << ' ' << s.pezzi;
        }
        f << o.str() << '\n';
    }
    return static_cast<bool>(f.flush());
}

// ---------------------------------------------------------------- nella scena

void Scena::segna(Orma s) {
    s.giorno = std::max(0, orologio.giorno), s.ora = ora();
    cicatrizza(s, 1), segni.push_back(std::move(s));
}
void Scena::cicatrizza(const Orma& s, double fresca) {
    using C = Cicatrice::Che;
    const V3 p{s.p.x, s.p.y, 0};
    if (s.che == Orma::Che::buca) {
        const Terreno qui = amb.suolo->in(p.x, p.y).tipo;
        const Letto letto = carta ? letto_di(p.x, p.y) : qui == Terreno::ghiaia ? Letto::ghiaia : qui == Terreno::prato ? Letto::prato : Letto::terra;
        Cratere c = cratere(p, s.r, letto, static_cast<Spoletta>(std::clamp(s.n % 10, 0, 2)), s.q, std::clamp(s.n / 10, 0, 9) / 9.0);
        const bool gia = fresca < 1;
        invecchia(c, fresca);
        if (carta) c.acqua = -falda(p.x, p.y);
        if (gia && letto != Letto::ghiaia && letto != Letto::roccia) c.acqua = std::max(c.acqua, -c.fondo * (1 - 0.40 * liscio(0.35, 0.95, meteo.fango)) - 0.02);      // la pioggia di ieri ristagna; in quella appena fatta non ce n'è ancora
        // dove si rulla e dove c'è una macchina ferma gli avieri sono passati per primi: la buca è già colma, resta la toppa
        const bool colma = gia && (std::any_of(basi.begin(), basi.end(), [&](const Base& b) { return std::abs(b.u(p)) < 380 && std::abs(b.v(p)) < 58; }) ||
                                   std::any_of(corpi.begin(), corpi.end(), [&](const Velivolo& v) { return alto(v.pos) < 6 && piano(v.pos, p) < c.portata() + 6; }));
        if (colma) c.fondo = 0.02, c.orlo = 0.02, c.acqua = -99;
        else {
            crateri.metti(c);
            if (!gia)
                for (Base& b : basi)
                    if (std::abs(b.u(p)) < 300 && std::abs(b.v(p)) < 80) {
                        const double prima = b.sposta;
                        b.cerca_il_sano(crateri);
                        if (b.sposta != prima) cronaca.scrivi(5002, "gli avieri spostano la T: la striscia di prima ha delle buche");
                    }
        }
        cicatrici.push_back({C::cratere, p, p, c.r, fresca, t, c});
    }
    if (s.che == Orma::Che::rogo) cicatrici.push_back({C::bruciata, p, p, s.r, fresca, t});
}
void Scena::macerie(const Cosa& c) {                   // dall'alto, dove la casa in rilievo non si disegna più
    const V3 l = c.asse() * c.semi.x;
    cicatrici.push_back({Cicatrice::Che::macerie, V3{c.pos.x, c.pos.y, 0} - l, V3{c.pos.x, c.pos.y, 0} + l, c.semi.y, 1, t});
}
std::vector<Cicatrice> Scena::terreno() const {
    std::vector<Cicatrice> r = cicatrici;
    for (const auto& c : roghi) r.push_back({Cicatrice::Che::bruciata, c.p, c.p, c.r, 1, c.nato});
    for (const auto& c : buche) if (c.lavoro > 2.5e4) r.push_back({Cicatrice::Che::cratere, c.p, c.p, c.r(), 1, c.nata, cratere(c.p, c.r(), Letto::terra, Spoletta::schianto)});
    return r;
}

void Scena::brucia_la_terra(double dt) {
    auto arde = [&](V3 p, double fuoco, double raggio, int chi) {
        if (fuoco < 0.2 || amb.suolo->in(p.x, p.y).tipo == Terreno::acqua) return;
        auto r = std::find_if(roghi.begin(), roghi.end(), [&](const Rogo& q) { return q.chi == chi && piano(q.p, p) < 5; });
        if (r == roghi.end()) r = roghi.insert(roghi.end(), {p, 0.5, chi, t});
        r->r = std::min(std::min(6.0, 0.5 + 0.7 * raggio), r->r + dt * 0.07 * fuoco * (meteo.pioggia_a(p) > 0.1 || meteo.neve > 1 ? 0.5 : 1.0));
    };
    for (const auto& v : corpi) if (v.a_terra && !v.lontano) arde(v.pos, v.fuoco_massimo(), v.raggio(), v.numero);
    for (const auto& m : mezzi) arde(m.pos, m.fuoco_massimo(), m.raggio(), -1 - m.numero);
    for (const auto& i : incendi) arde(i.p, i.forza(t), 2 * i.r, -900000 - i.numero);
}

namespace {
bool rialza(Scena& z, const Orma& s, double fresca) {   // un aereo distrutto torna dov'era, coi pezzi che aveva
    Scheda sc = Scheda::carica(std::string(KOTS_DATI "/aerei/") + s.nome + ".toml");
    Velivolo v = Velivolo::costruisci(sc, 1);
    if (s.pezzi.size() != 3 * v.parti.size() && sc.arma_in_piu()) sc.aggiunta = true, v = Velivolo::costruisci(sc, 1);      // aveva la seconda arma
    if (s.pezzi.size() != 3 * v.parti.size()) return false;             // la scheda è cambiata: non è più quell'aereo
    for (std::size_t i = 0; i < v.parti.size(); ++i) {
        auto& p = v.parti[i];
        const char* c = &s.pezzi[3 * i];
        if (c[0] == '.') { p.attiva = false; continue; }
        p.bruciato = valore(c[0]), p.tela = std::min(valore(c[1]), 0.4 + 0.6 * fresca), p.sano = valore(c[2]);
        p.unto *= 0.5;
    }
    if (v.pezzi_attivi() < 1) return false;
    v.pilota.presente = v.osservatore.presente = false;
    v.rottame = s.n > 0;
    std::erase_if(v.cavi, [&](const Cavo& c) { return std::any_of(c.passa.begin(), c.passa.end(), [&](int i) { return i >= 0 && !v.parti[S(i)].attiva; }); });
    std::erase_if(v.strisce, [&](const Striscia& t) { return !v.parti[S(t.parte)].attiva; });
    for (auto& c : v.cavi) c.lento = 0.7;               // nessun montatore li ha più tesi
    v.bombe = 0;
    for (auto& t : v.serbatoi) t.kg = 0;
    v.ricalcola_masse(false);
    const int k = z.metti(std::move(v), {}, 0, 0);
    auto& n = z.corpi[S(k)];
    n.q = s.assetto, n.pos = V3{}, n.pos = s.p - n.in_mondo({0, 0, 0});
    n.spegni_e_raffredda(), n.vel = n.w = {}, n.a_terra = n.fermo = true, n.origine = s.n > 0 ? -1 : 0;
    z.antichi.push_back(k);
    return true;
}
bool riporta(Scena& z, const Orma& s) {
    Mezzo m = Mezzo::costruisci(SchedaMezzo::carica(std::string(KOTS_DATI "/mezzi/") + s.nome + ".toml"), 1, false);
    if (s.pezzi.size() != 3 * m.pezzi.size()) return false;
    for (std::size_t i = 0; i < m.pezzi.size(); ++i) {
        const char* c = &s.pezzi[3 * i];
        auto& p = m.pezzi[i];
        p.bruciato = valore(c[0] == '.' ? '9' : c[0]), p.pelle = valore(c[1]), p.sano = valore(c[2]);
        if (c[0] == '.') p.sano = 0, p.pelle = 0, p.resto = 0;
    }
    Resto via;                                          // i pezzi volati via li ha presi qualcuno
    via.pos = {s.p.x, s.p.y, -60}, via.fermo = true;
    m.resti.push_back(via);
    m.acceso = false;
    const int k = z.metti_mezzo(std::move(m), {s.p.x, s.p.y, 0}, 0);
    z.mezzi[S(k)].q = s.assetto, z.mezzi[S(k)].pos = s.p;
    z.vecchi_mezzi.push_back(k);
    return true;
}
}  // namespace

void ritocca(Campagna& campagna, const Orma& s, const std::function<void(const Cosa&)>& crolla) {
    campagna.ritocca(s.p, [&](Quadro& q) {
        if (s.che == Orma::Che::casa) {
            for (Cosa& c : q.case_) {
                if (piano(c.pos, s.p) > 0.3 || c.tipo != Arredo::casa) continue;
                if (s.r < 0.45 && s.q < 0.3) { c.rotta = std::max(c.rotta, s.r); continue; }      // bucata, ma in piedi
                c.tipo = Arredo::rudere, c.rotta = std::max(c.rotta, s.r), c.bruciato = std::max(c.bruciato, s.q);
                if (crolla) crolla(c);
            }
        } else if (s.che == Orma::Che::albero)
            for (Pianta& a : q.piante) if (piano(a.p, s.p) < 0.1 && a.tipo != Verde::tronco) a.tipo = Verde::tronco, a.h = s.r, a.r = std::min(0.24, a.r);
    });
}

void Orme::stendi(Scena& z) const {
    if (z.orologio.giorno < 0 || !z.carta || z.corpi.empty()) return;
    const int g = z.orologio.giorno;
    const double h = z.ora();
    struct Vicino { double d; const Orma* s; double k; };
    std::vector<Vicino> grossi;                          // relitti e carcasse: solo quelli attorno a cui si vola
    for (const Orma& s : tutti) {
        const double k = resta(s, g, h);
        if (k <= 0) continue;
        switch (s.che) {
            case Orma::Che::buca: case Orma::Che::rogo: z.cicatrizza(s, k); break;
            case Orma::Che::casa: case Orma::Che::albero:
                ritocca(z.campagna, s, [&](const Cosa& c) { z.macerie(c); });
                break;
            case Orma::Che::arredo:
                for (auto& r : z.retrovie)               // chi torna le ritrova come le ha lasciate
                    if (r.tipo != Retro::convoglio && piano(r.p, s.p) < r.raggio + 30) r.monta(Teatro::piave(), z.campagna);
                z.gruppi(s.p, 480, [&](std::vector<Cosa>& gruppo, bool&) {
                    for (auto& c : gruppo)
                        if (static_cast<int>(c.tipo) == s.n && piano(c.pos, s.p) < 0.3) c.rotta = std::max(c.rotta, s.r), c.bruciato = std::max(c.bruciato, s.q), z.vecchi.push_back(s);
                });
                break;
            case Orma::Che::campata:
                for (auto& p : z.ponti)
                    if (s.n >= 0 && s.n < static_cast<int>(p.c.size()) && piano(p.centro(s.n), s.p) < 0.5) p.c[S(s.n)].sano = 0, p.c[S(s.n)].via = -100, p.c[S(s.n)].scarto = V3{-p.asse().y, p.asse().x, 0} * 1.5, z.vecchi.push_back(s);
                break;
            case Orma::Che::relitto: case Orma::Che::carcassa: {
                double d = 1e9;
                for (const auto& c : z.corpi) d = std::min(d, piano(c.pos, s.p));
                for (const auto& b : z.batterie) d = std::min(d, piano(b.pos, s.p));
                bool sopra = false;                      // il posto è già occupato: qualcuno l'ha spostato
                for (const auto& c : z.corpi) sopra |= z.alto(c.pos) < 20 && piano(c.pos, s.p) < 16;
                for (const auto& m : z.mezzi) sopra |= piano(m.pos, s.p) < 9;
                for (const auto& b : z.basi) sopra |= std::abs(b.u(s.p)) < 380 && std::abs(b.v(s.p)) < 30;
                if (!sopra) grossi.push_back({d, &s, k});
                break;
            }
        }
    }
    std::sort(grossi.begin(), grossi.end(), [](const Vicino& a, const Vicino& b) { return a.d < b.d; });
    for (std::size_t i = 0; i < std::min<std::size_t>(60, grossi.size()); ++i) try {
        const Orma& s = *grossi[i].s;
        s.che == Orma::Che::relitto ? rialza(z, s, grossi[i].k) : riporta(z, s);
    } catch (const std::exception&) {}                   // la scheda non c'è più: una mod tolta
}

std::vector<Orma> raccogli(const Scena& z) {
    std::vector<Orma> r = z.segni;
    if (z.orologio.giorno < 0) return {};
    auto nuovo = [&](Orma::Che che, V3 p) -> Orma& {
        Orma s;
        s.che = che, s.giorno = z.orologio.giorno, s.ora = z.ora(), s.p = p;
        r.push_back(std::move(s));
        return r.back();
    };
    for (const auto& b : z.buche) if (b.lavoro > 2.5e4) { Orma& s = nuovo(Orma::Che::buca, b.p); s.r = b.r(), s.n = static_cast<int>(Spoletta::schianto); }
    for (const auto& b : z.roghi) if (b.r > 0.8) nuovo(Orma::Che::rogo, b.p).r = b.r;
    for (std::size_t i = 0; i < z.corpi.size(); ++i) {
        const auto& v = z.corpi[i];
        if (v.lontano || !v.a_terra || norma(v.vel) > 3 || std::find(z.antichi.begin(), z.antichi.end(), static_cast<int>(i)) != z.antichi.end()) continue;
        const bool a_casa = std::any_of(z.basi.begin(), z.basi.end(), [&](const Base& b) { return std::hypot(b.campo->x - v.pos.x, b.campo->y - v.pos.y) < 420; });
        if ((a_casa && sano_a_terra(v)) || v.toccato == Terreno::acqua) continue;                          // si rimette in linea; o è andato a fondo
        if (v.rottame && v.massa() < 6) continue;                                                          // schegge e stracci
        Orma& s = nuovo(Orma::Che::relitto, v.in_mondo({0, 0, 0}));
        s.assetto = v.q, s.nome = v.scheda().archivio, s.n = v.rottame;
        for (const auto& p : v.parti) {
            if (p.attiva) s.pezzi += {cifra(p.bruciato), cifra(p.tela), cifra(p.sano)};
            else s.pezzi += "...";
        }
    }
    for (std::size_t i = 0; i < z.mezzi.size(); ++i) {
        const auto& m = z.mezzi[i];
        if (std::find(z.vecchi_mezzi.begin(), z.vecchi_mezzi.end(), static_cast<int>(i)) != z.vecchi_mezzi.end()) continue;
        double brucia = 0;
        int via = 0;
        for (const auto& p : m.pezzi) brucia = std::max(brucia, p.bruciato), via += p.resto >= 0;
        if (brucia < 0.5 && via < 6) continue;                                                             // si ripara, e domani è altrove
        Orma& s = nuovo(Orma::Che::carcassa, m.pos);
        s.assetto = m.q, s.nome = m.scheda().archivio;
        for (const auto& p : m.pezzi) {
            if (p.resto < 0) s.pezzi += {cifra(p.bruciato), cifra(p.pelle), cifra(p.sano)};
            else s.pezzi += "...";
        }
    }
    auto gia = [&](Orma::Che che, V3 p, double quanto) {
        return std::any_of(z.vecchi.begin(), z.vecchi.end(), [&](const Orma& s) { return s.che == che && piano(s.p, p) < 0.5 && quanto < std::max(s.r, s.q) + 0.05; });
    };
    std::vector<const std::vector<Cosa>*> tutte;
    for (const auto& b : z.basi) tutte.push_back(&b.cose);
    for (const auto& x : z.retrovie) if (x.montata && x.tipo != Retro::convoglio) tutte.push_back(&x.cose);
    for (const auto* gruppo : tutte)
        for (const auto& c : *gruppo)
            if (const double g = std::max(c.rotta, c.bruciato); g > 0.30 && c.tipo != Arredo::telo && c.tipo != Arredo::manica && !(c.tipo == Arredo::piazzola && c.rotta == 0.85) && !gia(Orma::Che::arredo, c.pos, g)) {
                Orma& s = nuovo(Orma::Che::arredo, c.pos);
                s.r = c.rotta, s.q = c.fuoco > 0 ? 1 : c.bruciato, s.n = static_cast<int>(c.tipo);         // se arde ancora, arderà fino in fondo
                if (c.fuoco > 0) s.r = 1;
            }
    for (const auto& p : z.ponti)
        for (int i = 0; i < static_cast<int>(p.c.size()); ++i)
            if (p.c[S(i)].sano <= 0 && !gia(Orma::Che::campata, p.centro(i), 1)) nuovo(Orma::Che::campata, p.centro(i)).n = i;
    return r;
}

}  // namespace kots
