#include "rapporto.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "grafica/spari.hpp"
#include "grafica/cielo.hpp"
#include "grafica/notte.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/sortita.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Rettangolo FOGLIO_CARTA{12, 10, 626, 420}, CARTA{22, 20, 606, 400}, VIVO{652, 14, 294, 146}, FOGLIO{652, 168, 294, 262}, TEMPO{14, 440, 932, 74}, LUCE{18, 16, 614, 408};
constexpr double PASSI[]{0.25, 0.5, 1, 2, 4, 8, 16};
constexpr int CW = 238, CH = 176;       // cartolina

const char* const ICONE[24][13] = {
    {".............", ".........#...", "........##...", ".#.....##....", ".##...###....", "..######.....", "...#######...", "....######...", "...##..###...", "...#...##....", "......##.....", "ooooooooooooo", "............."},   // partenza
    {".............", ".............", "....#####....", "..##.....##..", ".#...ooo...#.", "#...ooooo...#", "#...oo#oo...#", "#...ooooo...#", ".#...ooo...#.", "..##.....##..", "....#####....", ".............", "............."},   // incontro: l'occhio
    {"......#......", "......#......", "...#######...", "..#...#...#..", ".#....#....#.", ".#...ooo...#.", "######o######", ".#...ooo...#.", ".#....#....#.", "..#...#...#..", "...#######...", "......#......", "......#......"},   // raffica: il mirino
    {"..#.......#..", "...#..#..#...", "....#.#.#....", "..#..###..#..", "...##ooo##...", "....#ooo#....", ".####ooo####.", "....#ooo#....", "...##ooo##...", "..#..###..#..", "....#.#.#....", "...#..#..#...", "..#.......#.."},   // colpiti: il foro
    {".............", "....####.....", "..########...", ".##########..", ".####oo#####.", "#####oo######", "####oooo#####", ".####oo#####.", "..#########..", "...#######...", ".#...##...#..", "#....#.....#.", "............."},   // contraerea: lo scoppio
    {".............", "#######......", "#o#o#o##.....", "#######.#....", "......#......", ".........#...", "......#......", "........#####", ".....##o#o#o#", "......#######", ".............", "..#..#..#....", "............."},   // pezzo: l'ala spezzata
    {"......#......", ".....##......", ".....##..#...", "....###.##...", "..#.######...", "..########...", ".####o####...", ".###oo####.#.", ".###ooo#####.", ".##oooo####..", ".###oooo###..", "..##oooo##...", "....####....."},   // incendio
    {"......##.....", ".....###.....", ".....###.....", ".....##......", ".....##......", "....#oo#.....", "....#oo#.....", "......##.....", "......##..#.#", ".....###...#.", ".....###..#.#", ".....##......", "............."},   // motore: l'elica ferma
    {"......#......", "......#......", ".....###.....", ".....###.....", "....#####....", "....#####....", "...#######...", "..###o#####..", "..##o######..", "..##o######..", "..#########..", "...#######...", "....#####...."},   // olio: la goccia
    {".............", "....#####....", "....#ooo#....", "....#ooo#....", ".####ooo####.", ".#ooooooooo#.", ".#ooooooooo#.", ".#ooooooooo#.", ".####ooo####.", "....#ooo#....", "....#ooo#....", "....#####....", "............."},   // ferita: la croce
    {".#...........", ".##..........", "..###...#....", "...###.##....", "....#####....", ".....####....", "...#######...", "..##..####...", ".......###.o.", "........##oo.", ".........ooo.", ".......ooooo.", "............."},   // picchiata
    {"....#####....", "..##.....##..", ".#.........#.", ".#..........#", "#...........#", "#....###....#", "#..#######..#", "#....###...o.", ".#....#..ooo.", ".#.......ooo.", "..##....oooo.", "....###......", "............."},   // virata
    {".............", ".............", "..#..........", "..##....#....", "..#########..", "..##########.", "....####.....", ".....##......", ".............", "ooooooooooooo", "o.o.oo.o.oo.o", ".............", "............."},   // radente
    {"..#.......#..", "...#..#..#...", ".....###.....", "..#.#####.#..", "...#######...", "ooooo###ooooo", "o#o#o###o#o#o", "ooooo###ooooo", "...#.###.#...", "......#......", ".....###.....", "....#####....", "............."},   // nemico colpito
    {"........oo...", ".......oo.o..", ".....oo.o....", "....ooo......", "...#oo.......", "...##..#.....", "....###......", "...####......", "..##.###.....", "......###....", ".......##....", "ooooooooooooo", "............."},   // abbattuto
    {".............", ".............", "#............", "##.....##....", "############.", "#############", "..#####......", "....##.......", "...#..#......", "...####......", "ooooooooooooo", ".............", "............."},   // atterraggio
    {".....###.....", ".....###.....", "......#......", "......#......", ".##...#...##.", ".#####o#####.", ".##...#...##.", "......#......", "......#......", ".....###.....", ".....###.....", "..ooooooooo..", ".ooooooooooo."},   // caduta: l'elica a croce sulla tomba
    {".............", "..#ooooooo...", "..#oooooooo..", "..#ooooooo...", "..#oooooooo..", "..#ooooooo...", "..#..........", "..#..........", "..#..........", "..#..........", "..#..........", ".###.........", "............."},   // fine: la bandiera
    {".....###.....", "...#######...", "...#ooooo#...", "...#######...", "....#####....", "....#ooo#....", "...#######...", "...#.....#...", "..#.......#..", "..#.......#..", ".#.........#.", ".ooooooooooo.", ".ooooooooooo."},
    {"....#.#.#....", "....#####....", ".....###.....", "....#####....", "....#####....", "....#####....", "....#####....", ".....###.....", "......#......", "..o...o...o..", "...o.ooo.o...", "....ooooo....", ".ooooooooooo."},
    {"....######...", "..#########..", ".###########.", ".###oo######.", ".###oo######.", "..#########..", "##.#######...", "###.#.#.#....", ".#...#.#.....", "......#......", ".....ooo.....", ".....ooo.....", "............."},
    {"......o......", "....o.oo.....", "...oo.oo.o...", "...ooooooo...", "....ooooo....", ".########....", ".########.##.", ".########.#.#", ".############", ".############", "..##.....##..", ".............", "ooooooooooooo"},
    {"#...........#", "#.....o.....#", "#..o..o..o..#", "#...o.o.o...#", "#....ooo....#", "#..ooooooo..#", "#...ooooo...#", "##..ooooo..##", ".............", "..#.......#..", "...#.....#...", "....#...#....", ".....###....."},
    {"....#####....", "..#########..", ".###########.", ".#.##.#.##.#.", ".#..#.#.#..#.", "..#.#.#.#.#..", "...#.#.#.#...", "....#.#.#....", ".....ooo.....", ".....ooo.....", "....ooooo....", ".....o.o.....", "....oo.oo...."},   // chi scende di là
};
std::uint8_t colore_di(Azione a) {
    switch (a) {
        case Azione::incendio: case Azione::ferita: case Azione::nemico_colpito: case Azione::nemico_abbattuto: case Azione::caduta: case Azione::pallone: case Azione::bersaglio: return ROSSO.in(4);
        case Azione::raffica: case Azione::colpiti: case Azione::contraerea: case Azione::picchiata: case Azione::bomba: case Azione::tiro: return OCRA.in(6);
        case Azione::olio: case Azione::motore: case Azione::pezzo: return LEGNO.in(5);
        default: return VERDE.in(4);
    }
}
void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
std::string f(const char* s, double a = 0, double b = 0, double c = 0) {
    char r[200];
    std::snprintf(r, sizeof r, s, a, b, c);
    return r;
}
}  // namespace

Fermo Fermo::di(const Scena& z, const Fumi& fumi, const Registro& r, V3 mira) {
    Fermo f_;
    f_.t = z.t, f_.fumi = fumi, f_.meteo = z.meteo;
    if (z.corpi.empty()) return f_;
    f_.corpi.push_back(z.corpi[0]);
    const V3 io = z.corpi[0].pos;
    const int k = r.seguito();
    const bool lui = k > 0 && k < static_cast<int>(z.corpi.size()) && !z.corpi[S(k)].lontano, segno = norma(mira) > 0;
    if (lui) f_.corpi.push_back(z.corpi[S(k)]), f_.lui = 1, f_.chi = r.campioni.empty() ? 0 : r.campioni.back().chi;
    const V3 suo = lui ? z.corpi[S(k)].pos : io;
    auto vicino = [&](V3 p) { return std::min({norma(p - io), norma(p - suo), segno ? norma(p - mira) : 1e18}); };
    f_.buche = segni_in_vista(z.terreno(), io, 4000, 1e18, &z.crateri);
    std::vector<std::pair<double, std::size_t>> resti;
    for (std::size_t i = 1; i < z.corpi.size(); ++i)
        if (static_cast<int>(i) != k && !z.corpi[i].lontano) resti.push_back({vicino(z.corpi[i].pos) - z.corpi[i].raggio(), i});
    std::sort(resti.begin(), resti.end());
    for (std::size_t i = 0; i < std::min<std::size_t>(30, resti.size()) && resti[i].first < 120; ++i) f_.corpi.push_back(z.corpi[resti[i].second]);
    for (const auto& b : z.basi)
        if (std::hypot(b.campo->x - io.x, b.campo->y - io.y) < 1500 || (segno && std::hypot(b.campo->x - mira.x, b.campo->y - mira.y) < 900)) f_.basi.push_back(b);
    std::vector<int> dove(z.mezzi.size(), -1);
    for (std::size_t i = 0; i < z.mezzi.size() && f_.mezzi.size() < 6; ++i)
        if (vicino(z.mezzi[i].pos) < 150) dove[i] = static_cast<int>(f_.mezzi.size()), f_.mezzi.push_back(z.mezzi[i]);
    for (const auto& u : z.uomini) {
        if (vicino(u.pos) > 150 || (u.mezzo >= 0 && dove[S(u.mezzo)] < 0)) continue;
        f_.uomini.push_back(u);
        if (u.mezzo >= 0) f_.uomini.back().mezzo = dove[S(u.mezzo)];
    }
    for (const auto& b : z.palloni) if (vicino(b.pos) < 2500) f_.palloni.push_back(b);
    for (const auto& b : z.ponti) if (vicino((b.a + b.b) * 0.5) < 700) f_.ponti.push_back(b);
    for (const auto& n : z.nidi) if (vicino(n.pos) < 500) f_.nidi.push_back(n);
    for (const auto& s : z.sommergibili) if (vicino(s.pos) < 6000) f_.sommergibili.push_back(s);
    for (const auto& l : z.lanci) if (vicino(l.p) < 1500) f_.lanci.push_back(l);
    for (const auto& l : z.fogli) if (vicino(l.p) < 1500) f_.fogli.push_back(l);
    for (const auto& u : z.razzi) if (vicino(u.p) < 1500) f_.razzi.push_back(u);
    f_.teli = z.teli, f_.lumi = z.lumi, f_.fari = z.fari;
    static const SuoloTeatro vera(Teatro::piave());
    static const Suolo piatta;
    f_.suolo = z.carta ? static_cast<const Suolo*>(&vera) : &piatta, f_.vento = z.meteo.vento_a(7) + z.amb.vento;
    // il fumo lontano non entra nella cartolina
    std::erase_if(f_.fumi.s, [&](const Sbuffo& q) { return vicino(q.p) > 420; });
    std::erase_if(f_.fumi.nuvole, [&](const Nuvola& q) { return vicino(q.p) > 1400; });
    return f_;
}
double Fermo::attesa(Azione a) {
    switch (a) {
        case Azione::raffica: case Azione::colpiti: case Azione::contraerea: return 0.35;
        case Azione::pezzo: case Azione::nemico_colpito: return 0.45;
        case Azione::pallone: return 2.6;       // la fiammata, e il paracadute che si apre
        case Azione::bomba: case Azione::bersaglio: return 0.7;
        case Azione::servizio: return 3.2;      // la seta aperta, la carta sparsa, l'uomo già sull'erba
        case Azione::incendio: case Azione::motore: return 1.8;
        case Azione::caduta: return 0.10;
        case Azione::nemico_abbattuto: return 0.35;
        default: return 0.0;
    }
}

void Rapporto::terreno(Terra t) {
    terra_ = std::move(t);
    std::stable_sort(terra_.cose.begin(), terra_.cose.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    viva_.vuota(), rasa_ = false, messe_ = 0, foto_.reset(), foto_viva_.vuota();
    linea_.vuota(), linea_.linea = true;
    for (const auto& r : terra_.radure) linea_.spiana(r.a, r.b, r.r);
    for (const auto& r : terra_.retrovie) for (const auto& c : r.cose) linea_.spiana(c.pos, c.pos, std::hypot(c.semi.x, c.semi.y));
}
const Campagna* Rapporto::campagna_a(double t) {   // il nastro va avanti e indietro: tornando, le case si rialzano
    if (messe_ > 0 && terra_.cose[messe_ - 1].first > t) viva_.vuota(), rasa_ = false, messe_ = 0;
    if (!rasa_) {
        rasa_ = true;
        for (const auto& r : terra_.radure) viva_.sgombra(r.a, r.b, r.r);
        for (const auto& r : terra_.retrovie) if (r.montata) r.sgombra(viva_);
    }
    for (; messe_ < terra_.cose.size() && terra_.cose[messe_].first <= t; ++messe_) ritocca(viva_, terra_.cose[messe_].second);
    return &viva_;
}

bool Rapporto::sgombro(V3 da, V3 a) {      // fra il fotografo e il soggetto non c'è una chioma, né una casa
    const V3 u = a - da;
    const double L2 = std::max(1.0, u.x * u.x + u.y * u.y), L = std::sqrt(L2);
    const int i0 = Campagna::quadro(std::min(da.x, a.x) - 12), i1 = Campagna::quadro(std::max(da.x, a.x) + 12), j0 = Campagna::quadro(std::min(da.y, a.y) - 12), j1 = Campagna::quadro(std::max(da.y, a.y) + 12);
    auto in_mezzo = [&](V3 p, double r, double h) {
        const double k = std::clamp(((p.x - da.x) * u.x + (p.y - da.y) * u.y) / L2, 0.0, 1.0), d = std::hypot(p.x - da.x - u.x * k, p.y - da.y - u.y * k);
        const bool dentro = k * L < 2.5 && d < r + 1.2;                                               // il fotografo non sta in una siepe
        return (dentro || (k * L < L - 2 && d < r + std::min(4.5, 0.36 * k * L))) && da.z + u.z * k < p.z + h + 0.6;        // verso il soggetto lo sgombro si allarga: ci sta un'ala
    };
    for (int i = i0; i <= i1; ++i)
        for (int j = j0; j <= j1; ++j) {
            const Quadro& q = viva_.in(i, j);
            for (const auto& p : q.piante) if (p.h > 1.6 && in_mezzo(p.p, p.r, p.h)) return false;
            for (const auto& c : q.case_) if (in_mezzo(c.pos, std::hypot(c.semi.x, c.semi.y), 2 * c.semi.z)) return false;
        }
    return true;
}
Rapporto::Rapporto(Registro r, std::vector<Fermo> fe, const Tavolozza& pal)
    : r_(std::move(r)), fermi_(std::move(fe)), pal_(pal), grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")), medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")),
      piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")), macchina_(Carattere::carica(KOTS_DATI "/stile/caratteri/macchina.fnt")), stampo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino16.fnt")),
      vivo_(VIVO.w - 8, VIVO.h - 8) {
    pv_ = std::make_unique<Pittore>(vivo_, pal_);
    t_ = r_.da();
    x0_ = y0_ = 1e18, x1_ = y1_ = -1e18;
    for (const auto& c : r_.campioni) x0_ = std::min(x0_, static_cast<double>(c.x)), x1_ = std::max(x1_, static_cast<double>(c.x)), y0_ = std::min(y0_, static_cast<double>(c.y)), y1_ = std::max(y1_, static_cast<double>(c.y));
    if (r_.campioni.empty()) x0_ = y0_ = -3000, x1_ = y1_ = 3000;
    for (std::size_t k = fermi_.size(); k < r_.momenti.size(); ++k) fermi_.push_back(ricostruito(r_.momenti[k].t));
    for (const auto& c : Teatro::piave().campi) basi_.push_back(Base::apri(c));
    posa_tavolo(), inquadra();
}

double Rapporto::passo() const { return PASSI[passo_]; }

void Rapporto::inquadra() {
    const double largo = std::max({(x1_ - x0_) / (CARTA.w - 190), (y1_ - y0_) / (CARTA.h - 130), 9.0});
    vista_.r = CARTA;
    if (vicino_ < 0) {             // tutto il teatro
        const auto& te = Teatro::piave();
        vista_.mpp = std::min((te.est - te.ovest) / CARTA.w, (te.nord - te.sud) / CARTA.h) * 0.99;
        const double mx = vista_.mpp * CARTA.w / 2, my = vista_.mpp * CARTA.h / 2;
        vista_.cx = std::clamp((x0_ + x1_) / 2, te.ovest + mx, te.est - mx), vista_.cy = std::clamp((y0_ + y1_) / 2, te.sud + my, te.nord - my);
    } else {
        vista_.mpp = largo / (vicino_ == 0 ? 1.0 : vicino_ == 1 ? 2.0 : 4.0);
        if (vicino_ == 0) vista_.cx = (x0_ + x1_) / 2, vista_.cy = (y0_ + y1_) / 2;
        else {
            const Campione c = r_.a(t_);
            vista_.cx = static_cast<double>(c.x), vista_.cy = static_cast<double>(c.y);
        }
    }
    carta_ok_ = false;
    disponi();
}

void Rapporto::segui() {           // da vicino la carta scorre a scatti, quando l'aereo si avvicina all'orlo
    if (vicino_ <= 0) return;
    const Campione c = r_.a(t_);
    const double x = vista_.x(static_cast<double>(c.x)), y = vista_.y(static_cast<double>(c.y));
    if (!vista_.dentro(x, y, 90)) inquadra();
}

// Ogni riquadro sta vicino al suo punto, ma non copre gli altri né la rotta: si provano posti a spirale e si prende il più libero
void Rapporto::disponi() {
    riquadri_.clear();
    std::vector<std::pair<double, double>> rotta;
    for (std::size_t i = 0; i < r_.campioni.size(); i += 5) rotta.push_back({vista_.x(static_cast<double>(r_.campioni[i].x)), vista_.y(static_cast<double>(r_.campioni[i].y))});
    std::vector<int> ordine(r_.momenti.size());
    for (std::size_t i = 0; i < ordine.size(); ++i) ordine[i] = static_cast<int>(i);
    std::stable_sort(ordine.begin(), ordine.end(), [&](int a, int b) { return r_.momenti[S(a)].peso > r_.momenti[S(b)].peso; });
    int leggeri = 0;
    for (int k : ordine) {
        const auto& m = r_.momenti[S(k)];
        const double px = vista_.x(m.pos.x), py = vista_.y(m.pos.y);
        if (!vista_.dentro(px, py, 2) || (m.peso < 2 && ++leggeri > 14)) continue;
        double meglio = 1e18;
        Riquadro q;
        for (int giro = 0; giro < 5; ++giro)
            for (int a = 0; a < 16; ++a) {
                const double g = a * PI / 8, d = 26 + 18 * giro;
                const int x = static_cast<int>(px + d * std::cos(g)) - 11, y = static_cast<int>(py + d * std::sin(g)) - 11;
                if (x < CARTA.x + 4 || y < CARTA.y + 4 || x > CARTA.x + CARTA.w - 27 || y > CARTA.y + CARTA.h - 27) continue;
                double costo = giro * 5.0;
                for (const auto& o : riquadri_) {
                    const double e = std::max(std::abs(o.x - x), std::abs(o.y - y));
                    if (e < 27) costo += 400 + 20 * (27 - e);
                }
                for (const auto& [rx, ry] : rotta)
                    if (rx > x - 3 && rx < x + 26 && ry > y - 3 && ry < y + 26) costo += 3;
                if (costo < meglio) meglio = costo, q = {x, y, static_cast<int>(px), static_cast<int>(py), k};
            }
        if (meglio < 1e17) riquadri_.push_back(q);
    }
    std::sort(riquadri_.begin(), riquadri_.end(), [](const Riquadro& a, const Riquadro& b) { return a.k < b.k; });
}

void Rapporto::vai(double t) {
    t_ = std::clamp(t, r_.da(), r_.da() + r_.durata()), scia_.s.clear(), scia_t_ = -1;
    segui();
}

void Rapporto::rumore(Specie s, double p, double tra) {
    Impulso i;
    i.t = vero_ + tra, i.specie = s, i.p = static_cast<float>(p), i.f = 300, i.seme = static_cast<std::uint64_t>(vero_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}

// Che cosa si sente al tavolo del comando [S]
void Rapporto::senti() {
    if (scelto_ != posata_) {      // la cartolina si posa sulla carta, e il timbro la segue
        if (scelto_ >= 0) rumore(Specie::carta, 0.35), rumore(Specie::timbro, 1.5, 0.24);
        else rumore(Specie::carta, 0.2);
        posata_ = scelto_;
    }
    suono_.t = vero_, suono_.impulsi.swap(rumori_), rumori_.clear(), suono_.soffi.clear();
    suono_.soffi.push_back({9001, Timbro::fronte, 0.04f, 48, 1, {}});
    if (moto_ && t_ < r_.da() + r_.durata()) suono_.soffi.push_back({9002, Timbro::matita, 0.05f, 3200, static_cast<float>(std::clamp(2.0 + passo(), 2.0, 9.0)), {}});
}

void Rapporto::premi(Tasto k) {
    rumore(Specie::tasto, 0.5);
    const int n = static_cast<int>(r_.momenti.size());
    auto apri = [&](int i) { scelto_ = i, cartolina_da_ = vero_, vai(r_.momenti[S(i)].t - 2.0); };   // si arriva due secondi prima, per vederlo accadere
    if (k == Tasto::lastre) {                      // si apre il tavolo, poi il mosaico, poi si richiude
        if (r_.missione.lastre.empty()) return;
        foglio_ = 0, moto_ = false, rumore(Specie::carta, 0.3);
        if (!lastre()->aperto()) foto_->apri(foto_->quale());
        else if (!foto_->mosaico()) foto_->mosaico(true);
        else foto_->chiudi();
        return;
    }
    if (sul_tavolo())
        switch (k) {
            case Tasto::avanti: rumore(Specie::carta, 0.3), foto_->gira(1); return;
            case Tasto::indietro: rumore(Specie::carta, 0.3), foto_->gira(-1); return;
            case Tasto::vicino: foto_->lente(foto_->ingrandisce() > 0 ? 8 : 4); return;
            case Tasto::lontano: foto_->lente(foto_->ingrandisce() > 5 ? 4 : 0); return;
            case Tasto::foglio: case Tasto::pausa: foto_->chiudi(); break;
            default: break;
        }
    if (k == Tasto::raggi && !raggi_.empty()) {    // la pagina, poi un ferito dopo l'altro
        const int qui = r_.missione.c_e() ? 4 : 3, quanti = static_cast<int>(raggi_[S(lastra_)].corpi.size());
        if (foglio_ != qui) foglio_ = qui, scegli_lastra(lastra_);
        else if (quanti > 1) ferito_ = (ferito_ + 1) % quanti, lastra_da_ = vero_;
        return;
    }
    if (pagina() == 3 && (k == Tasto::avanti || k == Tasto::indietro)) return scegli_lastra(lastra_ + (k == Tasto::avanti ? 1 : -1));
    switch (k) {
        case Tasto::pausa:
            if (t_ >= r_.da() + r_.durata() - 1e-3) vai(r_.da()), scelto_ = -1, moto_ = true;
            else moto_ = !moto_;
            break;
        case Tasto::avanti: {
            int i = scelto_ + 1;
            if (scelto_ < 0)
                while (i < n && r_.momenti[S(i)].t < t_) ++i;
            if (i < n) apri(i);
            break;
        }
        case Tasto::indietro: {
            int i = scelto_ - 1;
            if (scelto_ < 0) {
                i = n - 1;
                while (i > 0 && r_.momenti[S(i)].t > t_ - 0.5) --i;
            }
            if (i >= 0 && n > 0) apri(i);
            break;
        }
        case Tasto::veloce: passo_ = std::min(passo_ + 1, 6); break;
        case Tasto::lento: passo_ = std::max(passo_ - 1, 0); break;
        case Tasto::foglio: foglio_ = (foglio_ + 1) % fogli(); break;
        case Tasto::vicino: vicino_ = std::min(vicino_ + 1, 2), inquadra(); break;
        case Tasto::lontano: vicino_ = std::max(vicino_ - 1, -1), inquadra(); break;
        case Tasto::capo: scelto_ = -1, vai(r_.da()); break;
        case Tasto::fine: scelto_ = -1, vai(r_.da() + r_.durata()); break;
        case Tasto::lastre: case Tasto::raggi: break;
    }
}

void Rapporto::raggi(std::vector<Radiografia> x, std::map<std::string, Sagoma> s, SezioneX::Quanto q) {
    if (q == SezioneX::Quanto::macchine) std::erase_if(x, [](const Radiografia& r) { return r.che >= Radiografia::Che::uomo; });
    raggi_ = std::move(x), sagome_ = std::move(s), quanto_ = q, lastra_ = 0;
}
void Rapporto::scegli_lastra(int k) {
    if (raggi_.empty()) return;
    lastra_ = std::clamp(k, 0, static_cast<int>(raggi_.size()) - 1), ferito_ = 0, lastra_da_ = vero_, scelto_ = -1, moto_ = false;
    vai(raggi_[S(lastra_)].ultimo), rumore(Specie::carta, 0.25);
}
// Sul tavolo luminoso: la macchina a sinistra, chi c'era dentro a destra
void Rapporto::disegna_raggi(Tela& t) {
    const auto& x = raggi_[S(lastra_)];
    const double eta = vero_ - lastra_da_;
    const bool corpo = quanto_ == SezioneX::Quanto::tutto && !x.corpi.empty(), macchina = x.che < Radiografia::Che::uomo && sagome_.contains(x.sagoma());
    ombra(t, LUCE, 4, 4), t.rettangolo_pieno(LUCE.x, LUCE.y, LUCE.w, LUCE.h, NERO.in(1));
    const int lui = !corpo ? 0 : macchina ? 236 : 330, sua = LUCE.w - 8 - (lui ? lui + 6 : 0);
    if (macchina) sezione_.disegna(t, {LUCE.x + 4, LUCE.y + 4, sua, LUCE.h - 8}, x, &sagome_.at(x.sagoma()), pal_, quanto_, eta);
    if (corpo) sezione_corpo_.disegna(t, {macchina ? LUCE.x + LUCE.w - 4 - lui : LUCE.x + (LUCE.w - lui) / 2, LUCE.y + 4, lui, LUCE.h - 8}, x, nullptr, pal_, quanto_, eta, std::min(ferito_, static_cast<int>(x.corpi.size()) - 1));
}

int Rapporto::provino_largo() const { return r_.missione.lastre.size() > 12 ? 30 : 42; }
Rettangolo Rapporto::casella(int i) const {        // dove sta il provino sul foglio: sei per riga, otto se sono tante
    const int w = provino_largo(), h = w == 30 ? 22 : 30, per = w == 30 ? 8 : 6, n = static_cast<int>(r_.missione.lastre.size()), righe = (n + per - 1) / per;
    return {FOGLIO.x + 11 + i % per * (w + 4), FOGLIO.y + FOGLIO.h - 36 - righe * (h + 3) + i / per * (h + 3), w, h};
}
void Rapporto::clicca(int x, int y) {
    auto in = [&](Rettangolo r) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; };
    if (pagina() == -1 && !r_.missione.lastre.empty())
        for (int i = 0; i < static_cast<int>(r_.missione.lastre.size()); ++i)
            if (in(casella(i))) {
                lastre()->apri(i), moto_ = false, rumore(Specie::carta, 0.3);
                return;
            }
    if (sul_tavolo() && in(LUCE)) {
        foto_->clicca(x, y, LUCE), rumore(Specie::carta, 0.2);
        return;
    }
    if (in(TEMPO)) {
        scelto_ = -1, vai(r_.da() + r_.durata() * std::clamp((x - TEMPO.x - 8.0) / (TEMPO.w - 16), 0.0, 1.0));
        return;
    }
    if (in({FOGLIO.x, FOGLIO.y, FOGLIO.w, 17})) {
        foglio_ = std::clamp((x - FOGLIO.x) * fogli() / FOGLIO.w, 0, fogli() - 1);
        return;
    }
    if (pagina() == 2 && in(FOGLIO)) {                        // l'album
        const int prima = std::max(0, std::min(static_cast<int>(r_.momenti.size()) - 11, scelto_ - 5)), k = prima + (y - FOGLIO.y - 26) / 20;
        if (y >= FOGLIO.y + 26 && k < static_cast<int>(r_.momenti.size())) scelto_ = k, cartolina_da_ = vero_, vai(r_.momenti[S(k)].t - 2.0);
        return;
    }
    if (pagina() == 3) {
        const int prima = std::max(0, std::min(static_cast<int>(raggi_.size()) - 11, lastra_ - 5)), k = prima + (y - FOGLIO.y - 26) / 20;
        if (in(FOGLIO) && y >= FOGLIO.y + 26 && k < static_cast<int>(raggi_.size())) scegli_lastra(k);
        else if (in(LUCE)) premi(Tasto::raggi);
        return;
    }
    for (const auto& q : riquadri_)
        if (in({q.x, q.y, 23, 23})) {
            scelto_ = q.k, cartolina_da_ = vero_, vai(r_.momenti[S(q.k)].t - 2.0);
            return;
        }
    if (in(CARTA)) scelto_ = -1;
}

void Rapporto::avanza(double dt) {
    vero_ += dt;
    if (sul_tavolo()) foto_->passo(dt);
    if (!moto_ || r_.campioni.empty()) return senti();
    const double prima = t_, fine_ = r_.da() + r_.durata();
    t_ = std::min(fine_, t_ + dt * passo());
    // passando sopra un momento la sua cartolina si posa sulla carta
    for (std::size_t k = 0; k < r_.momenti.size(); ++k)
        if (r_.momenti[k].t > prima && r_.momenti[k].t <= t_ && (r_.momenti[k].peso > 1 || passo() <= 4)) scelto_ = static_cast<int>(k), cartolina_da_ = vero_;
    if (scelto_ >= 0 && t_ > r_.momenti[S(scelto_)].t + 1 && vero_ - cartolina_da_ > 6.5 && t_ < fine_) scelto_ = -1;
    segui(), senti();
}

// ---------------------------------------------------------------- gli aerei com'erano

const Modello& Rapporto::modello(const Velivolo& v) {
    const auto& s = v.scheda();
    const std::string tipo = s.nome + (s.aggiunta ? "+" : "");
    auto i = modelli_.find(tipo);
    if (i == modelli_.end()) i = modelli_.emplace(tipo, Modello::costruisci(Velivolo::costruisci(s))).first;
    return i->second;
}

// Il registro tiene i giri di tutti e tre i motori, dove ci sono
static void rimetti_i_giri(Velivolo& v, const Campione& c) {
    const float g[]{c.giri, c.giri2, c.giri3};
    for (int n = 0; n < std::min(3, v.quanti_motori()); ++n) v.motore_n(n).giri = static_cast<double>(g[n]) * PI / 30;
}

Fermo Rapporto::ricostruito(double t) {
    Fermo f_;
    f_.t = t, r_.cielo(t, f_.meteo);
    const Campione c = r_.a(t), d = r_.a(t + 0.5);
    const std::string altro = c.chi && c.chi <= r_.nemici.size() ? r_.nemici[c.chi - 1u] : r_.avversario;
    for (int k = 0; k < AEREI_IN_VOLO; ++k) {
        Velivolo v = Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(k) + ".toml"));
        const bool io = v.scheda().nome == r_.aereo;
        if (!io && (v.scheda().nome != altro || c.distanza > 2e8f)) continue;
        if (io) v.pos = c.pos(), v.q = c.q(), rimetti_i_giri(v, c), v.velocita = static_cast<double>(c.v) / 3.6, v.vel = (d.pos() - c.pos()) * 2, v.numero = 1;
        else {
            const V3 via = norma(d.lui() - c.lui()) > 0.1 ? unita(d.lui() - c.lui()) : V3{1, 0, 0};
            v.pos = c.lui(), v.q = Quat::asse({0, 0, 1}, std::atan2(via.y, via.x)) * Quat::asse({0, 1, 0}, -std::asin(std::clamp(via.z, -1.0, 1.0))), v.vel = (d.lui() - c.lui()) * 2, v.velocita = norma(v.vel), v.numero = 2;
        }
        f_.corpi.insert(io ? f_.corpi.begin() : f_.corpi.end(), std::move(v));
    }
    if (f_.corpi.size() > 1) f_.lui = 1, f_.chi = c.chi;
    return f_;
}

Velivolo Rapporto::com_era(double t, bool lui) {   // i pezzi che aveva nell'ultima fotografia prima di adesso, nella posizione registrata
    const Campione c = r_.a(t);
    const Fermo* q = nullptr;
    for (const auto& e : fermi_)
        if (!e.corpi.empty() && (!lui || (e.lui > 0 && e.chi == c.chi)) && (e.t <= t + 0.05 || !q)) q = &e;
    if (!q) {
        fermi_.push_back(ricostruito(t));
        q = &fermi_.back();
    }
    Velivolo v = q->corpi[lui && q->lui > 0 ? S(q->lui) : 0];
    v.tempo = t;
    if (!lui) {
        v.pos = c.pos(), v.q = c.q(), v.velocita = static_cast<double>(c.v) / 3.6, rimetti_i_giri(v, c), v.vel = V3{};
        v.alettoni = static_cast<double>(c.al), v.equilibratore = static_cast<double>(c.eq), v.timone = static_cast<double>(c.ti), v.carico = static_cast<double>(c.g);
        const Campione d = r_.a(t + 0.2), e = r_.a(t - 0.2);
        v.vel = (d.pos() - e.pos()) * 2.5;
    } else {
        const Campione d = r_.a(t + 0.35), e = r_.a(t - 0.35);
        const V3 v1 = d.lui() - c.lui(), v0 = c.lui() - e.lui();
        const V3 via = norma(v1 + v0) > 0.1 ? unita(v1 + v0) : V3{1, 0, 0};
        const double vira = std::remainder(std::atan2(v1.y, v1.x) - std::atan2(v0.y, v0.x), 2 * PI) / 0.35, vv = norma(v1 + v0) / 0.7;   // l'inclinazione che serve a virare così
        v.pos = c.lui(), v.vel = via * vv, v.velocita = vv;
        v.q = Quat::asse({0, 0, 1}, std::atan2(via.y, via.x)) * Quat::asse({0, 1, 0}, -std::asin(std::clamp(via.z, -1.0, 1.0))) * Quat::asse({1, 0, 0}, -std::clamp(std::atan(vira * vv / 9.81), -1.3, 1.3));
    }
    return v;
}

// ---------------------------------------------------------------- la cartolina

const Tela& Rapporto::cartolina(int k) {
    if (const auto i = cartoline_.find(k); i != cartoline_.end()) return i->second;
    const Momento& m = r_.momenti[S(k)];
    const Fermo& fe = fermi_[S(k)];
    Tela c(CW, CH);
    // il quadro: la stessa pittura del gioco, da un punto scelto secondo il fatto
    constexpr int QW = 218, QH = 124;
    Tela q(QW, QH);
    const bool lastra = m.azione == Azione::lastra && !r_.missione.lastre.empty(), notte = !lastra && fe.meteo.cumuli && fe.meteo.buio() > 0.35;
    const Tavolozza luce = notte ? colori_di(fe.meteo) : pal_;
    Pittore p(q, luce);
    if (lastra) {      // la cartolina è la lastra scattata allora
        const auto& tutte = r_.missione.lastre;
        const auto l = std::min_element(tutte.begin(), tutte.end(), [&](const Lastra& a, const Lastra& b) { return std::abs(a.t - m.t) < std::abs(b.t - m.t); });
        Occhio o = occhio_di(*l, QW);
        o.cy = QH / 2.0;
        Toni toni;
        lastre(), dipingi_lastra(q, *l, o), stampa(q, pal_, *l, QW / (l->lungo * 1000), 480 + static_cast<std::uint32_t>(k), toni);
    } else if (!fe.corpi.empty()) {
        const Velivolo& io = fe.corpi[0];
        const Velivolo* lui = fe.lui > 0 ? &fe.corpi[S(fe.lui)] : nullptr;
        const bool segno = norma(m.mira) > 0;
        const bool su_di_lui = lui && (m.azione == Azione::raffica || m.azione == Azione::nemico_colpito || m.azione == Azione::nemico_abbattuto);
        const Velivolo& chi = su_di_lui ? *lui : io;
        const V3 avanti = chi.q.ruota({1, 0, 0}), piano = std::hypot(avanti.x, avanti.y) > 0.1 ? unita(V3{avanti.x, avanti.y, 0}) : V3{1, 0, 0}, fianco{-piano.y, piano.x, 0};
        const double lato = (k & 1) ? 1.0 : -1.0;
        V3 da, a = chi.pos;
        double fo = 210;
        switch (m.azione) {
            case Azione::incontro: case Azione::raffica: {   // tutti e due: chi spara davanti, chi le prende in fondo
                const V3 r = lui ? lui->pos - io.pos : piano * 100;
                const double d = norma(r);
                if (d < 400 && d > 6) {
                    const V3 u = unita(r), l = unita(vett(u, V3{0, 0, 1}));
                    fo = std::clamp(3.2 * d, 240.0, 560.0);        // più è lontano, più lungo l'obiettivo: tutti e due restano leggibili
                    const double lente = fo / 240;
                    da = io.pos - u * (11.0 * lente) + l * (4.6 * lato * std::sqrt(lente)) + V3{0, 0, 2.6 * std::sqrt(lente)}, a = io.pos + u * std::max(40.0, d) * 0.9;
                } else da = io.pos - piano * 12.0 + fianco * (5.0 * lato) + V3{0, 0, 3.0}, a = io.pos + piano * 6.0;
                break;
            }
            case Azione::pallone:              // noi davanti, lui che brucia in fondo
                if (segno) {
                    const V3 q_ = m.mira - io.pos, u = unita(q_), l = unita(vett(u, V3{0, 0, 1}));
                    const double d = std::max(30.0, norma(q_)), lente = std::clamp(1.6 * d, 240.0, 760.0) / 240;
                    fo = 240 * lente, da = io.pos - u * (12.0 * lente) + l * (5.0 * lato * std::sqrt(lente)) + V3{0, 0, 2.8 * std::sqrt(lente)}, a = m.mira - V3{0, 0, 6};
                }
                break;
            case Azione::bomba: case Azione::bersaglio:   // dal basso, di fianco a ciò che si è colpito: noi siamo lassù
                if (segno) {
                    const V3 q_{io.pos.x - m.mira.x, io.pos.y - m.mira.y, 0}, u = norma(q_) > 5 ? unita(q_) : piano, l{-u.y, u.x, 0};
                    const bool vasto = std::any_of(terra_.retrovie.begin(), terra_.retrovie.end(), [&](const Retrovia& r) { return r.tipo == Retro::deposito && std::hypot(r.p.x - m.mira.x, r.p.y - m.mira.y) < r.raggio + 40; });
                    const double via = vasto ? 5.2 : 1.0;      // una catasta che salta si guarda da lontano
                    fo = vasto ? 250 : 200, da = m.mira - u * (34.0 * via) + l * (22.0 * lato * via) + V3{0, 0, vasto ? 30.0 : 9.0}, a = m.mira + V3{0, 0, vasto ? 16.0 : 2.0 + std::clamp(io.pos.z * 0.04, 0.0, 6.0)};
                }
                break;
            case Azione::servizio: {           // quello che scende, con l'aereo in fondo; se non c'è niente per aria, da terra, vicino a chi è sceso
                const Lancio* giu = nullptr;
                const Manifestini* carta = nullptr;
                for (const auto& l : fe.lanci) if (!l.a_terra() && l.che != Lancio::Che::pacco && norma(l.p - io.pos) < 900 && (!giu || l.eta < giu->eta)) giu = &l;
                for (const auto& l : fe.fogli) if (l.giu_da < 0 && norma(l.p - io.pos) < 900 && (!carta || l.eta < carta->eta)) carta = &l;
                if (giu || carta) {
                    const V3 s = giu ? giu->p : carta->p, r{io.pos.x - s.x, io.pos.y - s.y, 0}, u = norma(r) > 3 ? unita(r) : piano, l{-u.y, u.x, 0};
                    const double quanto = giu ? 19.0 : std::clamp(carta->largo * 4.5, 40.0, 130.0);
                    da = s - u * quanto + l * (0.35 * quanto * lato) + V3{0, 0, giu ? -2.0 : 0.12 * quanto}, a = s + V3{0, 0, giu ? 4.0 : 0.16 * quanto}, fo = 210;
                } else if (segno && norma(m.mira - io.pos) < 900) {
                    const V3 r{io.pos.x - m.mira.x, io.pos.y - m.mira.y, 0}, u = norma(r) > 3 ? unita(r) : piano, l{-u.y, u.x, 0};
                    const double d = norma(m.mira - io.pos), su = std::max(0.0, m.mira.z - io.pos.z * 0.3);
                    if (d < 40) da = io.pos - piano * 9.0 + fianco * (10.5 * lato) + V3{0, 0, 2.2}, a = io.pos + V3{0, 0, 0.2}, fo = 200;
                    else da = m.mira - u * (su > 3 ? 26.0 : 9.0) + l * (5.0 * lato) + V3{0, 0, 2.4}, a = m.mira + V3{0, 0, 2.0}, fo = 210;
                }
                break;
            }
            case Azione::tiro:                 // dal binocolo dell'osservatore
                if (segno) da = io.pos, a = m.mira, fo = QW * norma(m.mira - io.pos) / 210;
                break;
            case Azione::picchiata: da = chi.pos + fianco * (10.5 * lato) + piano * 6.0 + V3{0, 0, 2.5}; break;
            case Azione::partenza: case Azione::fine: da = chi.pos - piano * 11.0 + fianco * (7.0 * lato) + V3{0, 0, 4.0}, a = chi.pos + piano * 3.0; break;
            case Azione::ferita: case Azione::olio: da = chi.pos + piano * 5.2 + fianco * (4.6 * lato) + V3{0, 0, 2.6}, a = chi.pos + V3{0, 0, 0.5}, fo = 230; break;
            case Azione::radente: case Azione::atterraggio: da = chi.pos + piano * 9.0 + fianco * (12.0 * lato) + V3{0, 0, 0.6}; break;
            case Azione::caduta: case Azione::nemico_abbattuto: {   // tutti i resti in un quadro, dal lato da cui arrivavano
                if (chi.pos.z - quota_vera(chi.pos.x, chi.pos.y) > 25) {
                    da = chi.pos + piano * 9.0 + fianco * (9.0 * lato) + V3{0, 0, 3.0};
                    break;
                }
                V3 s{};
                double peso = 0, raggio = 4;
                for (std::size_t i = 0; i < fe.corpi.size(); ++i)
                    if (&fe.corpi[i] == &chi || (i > 0 && fe.corpi[i].origine == chi.numero)) s += fe.corpi[i].pos * fe.corpi[i].massa(), peso += fe.corpi[i].massa();
                s = peso > 0 ? s * (1 / peso) : chi.pos;
                for (std::size_t i = 0; i < fe.corpi.size(); ++i)
                    if (&fe.corpi[i] == &chi || (i > 0 && fe.corpi[i].origine == chi.numero)) raggio = std::max(raggio, std::min(14.0, norma(fe.corpi[i].pos - s) + 1.5));
                da = s + unita(fianco * lato - piano * 0.5) * (raggio * 1.35 + 4) + V3{0, 0, 1.6 + 0.22 * raggio}, a = s + V3{0, 0, 0.6};
                break;
            }
            default: da = chi.pos + piano * 8.5 + fianco * (8.0 * lato) + V3{0, 0, 2.2}; break;
        }
        if (norma(da) <= 0) da = chi.pos + piano * 8.5 + fianco * (8.0 * lato) + V3{0, 0, 2.2};
        da.z = std::max(da.z, quota_vera(da.x, da.y) + 1.5);
        campagna_a(fe.t);
        if (da.z - quota_vera(da.x, da.y) < 30 && norma(da - a) < 60 && !sgombro(da, a)) {        // un albero in mezzo: il fotografo si sposta, e se non basta sale su qualcosa
            const V3 r = da - a;
            for (const double su : {0.0, 3.0, 7.0, 13.0}) {
                bool ecco = false;
                for (int g = 0; g < 12 && !ecco; ++g) {
                    const double ang = (g % 2 ? 1 : -1) * ((g + 1) / 2) * 0.5, co = std::cos(ang), se = std::sin(ang);
                    const V3 q_{a.x + r.x * co - r.y * se, a.y + r.x * se + r.y * co, da.z + su};
                    if (sgombro(q_, a)) da = q_, ecco = true;
                }
                if (ecco) break;
            }
        }
        Occhio o = Occhio::guarda(da, a, fo, m.azione == Azione::virata || m.azione == Azione::picchiata ? 0.16 * lato : 0.0);
        o.cx = QW / 2.0, o.cy = QH / 2.0;
        const bool cielo = fe.meteo.cumuli;
        p.comincia(o, luce_di(fe.meteo));
        if (cielo) metti_tempo(p, fe.meteo);
        p.chiazze = fe.buche, prepara_campi(p, fe.basi), prepara_teli(p, fe.teli), prepara_sommergibili(p, fe.sommergibili, fe.t), paesaggio(p, fe.t), firmamento(p, fe.meteo, fe.t), p.campagna(campagna_a(fe.t));
        Arredi arredi;
        Parco parco;
        disegna_campi(p, fe.basi, fe.vento, fe.t, arredi), disegna_terra(p, fe.mezzi, fe.uomini, *fe.suolo, fe.t, parco), disegna_bersagli(p, fe.palloni, fe.ponti, fe.nidi, *fe.suolo, fe.t), disegna_lanci(p, fe.lanci, fe.fogli, *fe.suolo, fe.t), disegna_razzi(p, fe.razzi, fe.t);
        for (const auto& s : fe.sommergibili) disegna_sommergibile(p, s, fe.t);
        for (int giro = 0; giro < 2; ++giro)
            for (const auto& v : fe.corpi) {
                if (giro == 0) p.ombra_a_terra(v, modello(v), quota_vera(v.pos.x, v.pos.y));
                else p.aereo(v, modello(v)), p.aviatore(v, v.q.ruota({1, 0, 0}));
            }
        p.contorni();
        if (p.notte()) {
            std::vector<Lampada> l;
            const Accesi q_{fe.basi, fe.lumi, fe.fari, fe.t};
            luci_della_scena(l, q_, fe.fumi);
            for (const auto& v : fe.corpi) luci_di_bordo(l, v, fe.t);
            for (const auto& r : fe.razzi) if (r.arde() > 0.05) l.push_back({r.p - r.d * 0.3, (r.spinge() ? 1.6 : 0.4) * r.arde()});
            illumina(p, l), accese(p, q_);
            for (const auto& v : fe.corpi) accese(p, v, fe.t);
            for (const auto& u : fe.fari) if (u.luce > 0.02) fascio(p, u.pos + V3{0, 0, 1.6}, u.verso, u.portata * 1.5, u.cono, fe.meteo);
        }
        if (cielo) cumuli(p, fe.meteo, fe.t);
        std::vector<Traccia> volano;
        if (m.azione == Azione::raffica && lui && !io.armi.empty())           // le traccianti che partono dalle nostre canne
            for (int i = 0; i < 5; ++i) {
                const V3 b = io.in_mondo(io.armi.empty() ? V3{1, 0, 0.6} : io.armi[S(i) % io.armi.size()].bocca), d = lui->pos - b;
                Traccia x;
                x.c.p = b + d * (0.17 + 0.19 * i), x.c.v = unita(d) * io.armi.front().v0, x.c.eta = 0.2, x.c.tipo = Munizione::tracciante;
                volano.push_back(x);
            }
        Spari{}.traccianti(p, volano, {});
        fe.fumi.disegna(p);
        if (cielo) aria(p, fe.meteo, fe.t);
    }
    if (notte) Riporto(luce, pal_).applica(q);
    // il cartoncino: orlo a denti, angoli consumati, il quadro dentro una riga d'inchiostro
    c.riempi(0);
    for (int y = 0; y < CH; ++y)
        for (int x = 0; x < CW; ++x) {
            const int o = std::min({x, y, CW - 1 - x, CH - 1 - y});
            const bool lungo = std::min(y, CH - 1 - y) < std::min(x, CW - 1 - x);
            if (o < 2 && ((lungo ? x : y) + 2) % 6 < (o == 0 ? 3 : 1)) continue;   // 0: trasparente
            c.pixel(x, y, tono(TELA, 0.90 + 0.08 * (trama(x / 60.0, y / 60.0, 400 + static_cast<std::uint32_t>(k)) - 0.5) - (o < 3 ? 0.10 : 0.0) - 0.20 * std::max(0.0, 1 - std::hypot(std::min(x, CW - 1 - x), std::min(y, CH - 1 - y)) / 13.0), x, y));
        }
    c.cornice(8, 8, QW + 4, QH + 4, NERO.in(2));
    for (int y = 0; y < QH; ++y) std::memcpy(c.riga(10 + y) + 10, q.riga(y), static_cast<std::size_t>(QW));
    // il francobollo dice che azione è; l'annullo, quando e dove
    const bool italia = r_.aereo.find("Hanriot") != std::string::npos || r_.aereo.find("SIA") != std::string::npos || r_.aereo.find("SAML") != std::string::npos || r_.aereo.find("Caproni") != std::string::npos || r_.aereo.find("SPAD") != std::string::npos || r_.aereo.find("Nieuport") != std::string::npos || r_.aereo.find("Pomilio") != std::string::npos || r_.aereo.find("Camel") != std::string::npos || r_.aereo.find("R.E.8") != std::string::npos || r_.aereo.find("Bristol") != std::string::npos || r_.aereo.find("SVA") != std::string::npos;
    constexpr int FW = 38, FH = 46;
    const int fx = CW - 12 - FW, fy = 13;
    for (int y = 0; y < FH; ++y)
        for (int x = 0; x < FW; ++x) {
            const int o = std::min({x, y, FW - 1 - x, FH - 1 - y});
            if (o == 0 && ((std::min(y, FH - 1 - y) == 0 ? x : y) % 4) < 2) continue;
            c.pixel(fx + x, fy + y, o < 3 ? TELA.in(11) : o == 3 ? (italia ? VERDE.in(3) : GRIGIOAZZURRO.in(2)) : tono(italia ? VERDE : GRIGIOAZZURRO, 0.90 - 0.10 * ((x + y) % 5 == 0), x, y));
        }
    c.rettangolo_pieno(fx + 5, fy + 5, 28, 28, TELA.in(10)), figurina(c, fx + 6, fy + 6, m.azione, 2, NERO.in(1), colore_di(m.azione));
    testo(c, piccolo_, fx + FW / 2, fy + 35, italia ? "C. 15" : "15 h", NERO.in(1), Allinea::centro);
    const int ax = fx - 20, ay = fy + 25, R = 21;
    for (int y = -R; y <= R; ++y)
        for (int x = -R; x <= R; ++x) {
            const double d = std::hypot(x, y);
            if (((d > R - 1 && d <= R + 0.2) || (d > R - 8 && d <= R - 7)) && trama(x / 3.0, y / 3.0, 410 + static_cast<std::uint32_t>(k)) > 0.30) c.pixel(ax + x, ay + y, NERO.in(1));
        }
    const std::string ora = r_.ora(m.t);
    for (const auto& [dx, dy] : {std::pair{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) testo(c, piccolo_, ax + dx, ay - 3 + dy, ora.substr(0, 5), TELA.in(11), Allinea::centro);
    testo(c, piccolo_, ax, ay - 3, ora.substr(0, 5), NERO.in(0), Allinea::centro);
    for (int l = 0; l < 4; ++l)
        for (int x = 0; x < 40; ++x)
            if (trama(x / 4.0, l * 3.0, 420) > 0.32) c.pixel(ax - R - 3 - x, ay - 9 + 6 * l + static_cast<int>(std::lround(1.6 * std::sin(x * 0.34))), NERO.in(1));
    // il titolo e che cosa è successo
    testo(c, medio_, 11, QH + 16, m.titolo, NERO.in(0));
    testo(c, piccolo_, CW - 12, QH + 18, f("%.0f m", m.pos.z), NERO.in(2), Allinea::destra);
    testo(c, piccolo_, 11, QH + 29, taglia(piccolo_, m.testo, CW - 24), CUOIO.in(1));
    testo(c, piccolo_, 11, QH + 39, taglia(piccolo_, m.dove, CW - 24), CIELO.in(1));
    return cartoline_.emplace(k, std::move(c)).first->second;
}

void Rapporto::figurina(Tela& t, int x, int y, Azione a, int z, std::uint8_t ink, std::uint8_t col) {
    for (int j = 0; j < 13; ++j)
        for (int i = 0; i < 13; ++i) {
            const char c = ICONE[static_cast<std::size_t>(a)][j][i];
            if (c != '.') t.rettangolo_pieno(x + i * z, y + j * z, z, z, c == '#' ? ink : col);
        }
}

TavoloLastre* Rapporto::lastre() {                     // le retrovie sotto la striscia: quelle vere di quel volo, o rifatte dal giorno se il registro viene dal disco
    if (foto_ || r_.missione.lastre.empty()) return foto_.get();
    const auto& g = r_.missione;
    const Teatro& te = Teatro::piave();
    foto_retro_ = terra_.retrovie;
    if (foto_retro_.empty() && r_.giorno >= 0) {
        foto_retro_ = retrovie_del(te, r_.giorno);
        std::erase_if(foto_retro_, [&](const Retrovia& x) { return std::any_of(g.occupati.begin(), g.occupati.end(), [&](V3 q) { return std::hypot(q.x - x.p.x, q.y - x.p.y) < x.raggio + 170; }); });
    }
    std::erase_if(foto_retro_, [&](const Retrovia& x) { return x.tipo == Retro::convoglio || std::none_of(g.lastre.begin(), g.lastre.end(), [&](const Lastra& l) { return std::hypot(l.p.x - x.p.x, l.p.y - x.p.y) < 0.8 * l.alta() + 900; }); });
    for (const auto& [t, s] : terra_.cose) if (t <= g.lastre.front().t) ritocca(foto_viva_, s);
    for (auto& x : foto_retro_)
        if (x.montata) x.sgombra(foto_viva_);
        else x.monta(te, foto_viva_);
    foto_ = std::make_unique<TavoloLastre>(g.lastre, foto_retro_, g.nostra, g.meta, g.meta_b, g.data, pal_, [this](Tela& q, const Lastra& l, const Occhio& o) { dipingi_lastra(q, l, o); });
    return foto_.get();
}
void Rapporto::dipingi_lastra(Tela& q, const Lastra& l, const Occhio& o) {
    Pittore p(q, pal_);
    Meteo m;
    const bool cielo = r_.cielo(l.t, m);
    p.comincia(o, cielo ? luce_di(m) : V3{0.35, -0.70, 0.62});
    if (cielo) metti_tempo(p, m);
    p.chiazze = segni_in_vista(terra_.cicatrici, l.p, 5000, l.t, &linea_);
    prepara_campi(p, basi_), prepara_retrovie(p, foto_retro_);
    paesaggio(p, l.t), p.campagna(&foto_viva_);
    disegna_campi(p, basi_, {}, l.t, foto_campi_), disegna_retrovie(p, foto_retro_, l.t, foto_arredi_);
    if (cielo) cumuli(p, m, l.t);
}

// ---------------------------------------------------------------- il tavolo e la carta

void Rapporto::posa_tavolo() {
    legno(tavolo_);
    foglio_bianco(tavolo_, FOGLIO_CARTA, 0.86, 440);
    tavolo_.cornice(CARTA.x - 2, CARTA.y - 2, CARTA.w + 4, CARTA.h + 4, NERO.in(1));
    foglio_bianco(tavolo_, FOGLIO, 0.88, 450);
    ombra(tavolo_, VIVO, 4, 4);
    for (int y = VIVO.y; y < VIVO.y + VIVO.h; ++y)
        for (int x = VIVO.x; x < VIVO.x + VIVO.w; ++x) tavolo_.pixel(x, y, tono(TELA, 0.95 - (std::min({x - VIVO.x, y - VIVO.y, VIVO.x + VIVO.w - 1 - x, VIVO.y + VIVO.h - 1 - y}) == 0 ? 0.2 : 0.0), x, y));
    foglio_bianco(tavolo_, TEMPO, 0.82, 460);
}

void Rapporto::disegna_rotta(Tela& t) {
    t.imposta_ritaglio(CARTA);
    const auto& c = r_.campioni;
    const std::uint8_t noi = CIELO.in(1), loro = ROSSO.in(3), alone = TELA.in(11);
    auto px = [&](const Campione& a, bool lui) { return std::pair{vista_.x(static_cast<double>(lui ? a.nx : a.x)), vista_.y(static_cast<double>(lui ? a.ny : a.y))}; };
    const std::size_t salto = std::max<std::size_t>(1, static_cast<std::size_t>(vista_.mpp / 6));
    auto linea = [&](bool lui, bool futuro, int grosso, std::uint8_t col) {
        double corsa = 0;
        for (std::size_t i = 0; i + salto < c.size(); i += salto) {
            const bool dopo_ = static_cast<double>(c[i + salto].t) > t_;
            if (dopo_ != futuro) continue;
            if (lui && (c[i].distanza > 2.0e8f || c[i].chi != c[i + salto].chi || (!(c[i].stato & 16) && c[i].nz < 2))) continue;
            const auto [x0, y0] = px(c[i], lui);
            const auto [x1, y1] = px(c[i + salto], lui);
            corsa += std::hypot(x1 - x0, y1 - y0);
            if (futuro && std::fmod(corsa, 7) > 3) continue;
            linea_spessa(t, x0, y0, x1, y1, col, grosso, &CARTA);
        }
    };
    linea(true, true, 1, ROSSO.in(6)), linea(false, true, 1, CIELO.in(6));       // quello che deve ancora succedere, a tratti
    linea(true, false, 3, alone), linea(false, false, 4, alone);
    linea(true, false, 1, loro), linea(false, false, 2, noi);
    for (std::size_t i = 0; i + 1 < c.size() && static_cast<double>(c[i].t) <= t_; ++i) {
        const auto [x0, y0] = px(c[i], false);
        const auto [x1, y1] = px(c[i + 1], false);
        if (c[i].stato & 2) linea_spessa(t, x0, y0, x1, y1, i % 3 ? VAMPA.in(1) : ROSSO.in(5), 3, &CARTA);   // in fiamme
        else if (c[i].stato & 1) linea_spessa(t, x0, y0, x1, y1, OCRA.in(7), 3, &CARTA);                       // mentre si spara
    }
    // un trattino ogni mezzo minuto, il numero ogni minuto
    if (vista_.mpp < 140)
        for (double s = 30; s < r_.durata(); s += 30) {
            if (r_.da() + s > t_) break;
            const Campione a = r_.a(r_.da() + s), b = r_.a(r_.da() + s + 0.5);
            const auto [x0, y0] = px(a, false);
            const auto [x1, y1] = px(b, false);
            const double d = std::max(1e-6, std::hypot(x1 - x0, y1 - y0)), nx = -(y1 - y0) / d, ny = (x1 - x0) / d;
            linea_spessa(t, x0 - nx * 4, y0 - ny * 4, x0 + nx * 4, y0 + ny * 4, noi, 1, &CARTA);
            if (std::fmod(s, 60) < 1) {
                const std::string n = f("%.0f'", s / 60);
                const int tx = static_cast<int>(x0 + nx * 11), ty = static_cast<int>(y0 + ny * 11) - 3;
                for (const auto& [dx, dy] : {std::pair{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) testo(t, piccolo_, tx + dx, ty + dy, n, alone, Allinea::centro);
                testo(t, piccolo_, tx, ty, n, noi, Allinea::centro);
            }
        }
    // le due sagome, dall'alto: ali, fusoliera, coda
    const Campione a = r_.a(t_);
    auto sagoma = [&](double x, double y, double prua, std::uint8_t corpo, std::uint8_t orlo, double fatt) {
        const double cx = std::cos(prua), sy = -std::sin(prua);
        for (int giro = 0; giro < 2; ++giro)
            for (int j = -13; j <= 13; ++j)
                for (int i = -13; i <= 13; ++i) {
                    const double u = (i * cx + j * sy) / fatt, v = (-i * sy + j * cx) / fatt, g = giro == 0 ? 1.1 / fatt : 0.0;
                    const bool ali = u > 0.5 - g && u < 3.7 + g && std::abs(v) < 9.2 + g, fus = u > -8 - g && u < 5.6 + g && std::abs(v) < 1.0 + g, coda_ = u > -8.2 - g && u < -5.9 + g && std::abs(v) < 3.2 + g;
                    if (ali || fus || coda_) t.pixel(static_cast<int>(x) + i, static_cast<int>(y) + j, giro == 0 ? orlo : corpo);
                }
    };
    if (a.distanza < 2e8f) {
        const Campione b = r_.a(t_ + 0.4), e = r_.a(t_ - 0.4);
        const auto [x, y] = px(a, true);
        if (vista_.dentro(x, y, 4)) {
            if (a.stato & 16) sagoma(x, y, std::atan2(static_cast<double>(b.ny - e.ny), static_cast<double>(b.nx - e.nx)), loro, alone, 0.85);
            else linea_spessa(t, x - 5, y - 5, x + 5, y + 5, loro, 2, &CARTA), linea_spessa(t, x - 5, y + 5, x + 5, y - 5, loro, 2, &CARTA);
        }
    }
    const V3 av = a.q().ruota({1, 0, 0});
    const auto [x, y] = px(a, false);
    sagoma(x, y, std::atan2(av.y, av.x), noi, alone, 1.05);
    t.togli_ritaglio();
}

void Rapporto::disegna_riquadri(Tela& t) {
    t.imposta_ritaglio(CARTA);
    for (const auto& q : riquadri_) {
        const auto& m = r_.momenti[S(q.k)];
        const bool passato = m.t <= t_ + 0.05;
        const int cx = q.x + 11, cy = q.y + 11;
        linea_spessa(t, q.px, q.py, cx, cy, passato ? NERO.in(1) : TERRA.in(6), 1, &CARTA);
        for (int j = -2; j <= 2; ++j)
            for (int i = -2; i <= 2; ++i)
                if (i * i + j * j < 7) t.pixel(q.px + i, q.py + j, i * i + j * j < 3 ? (passato ? colore_di(m.azione) : TELA.in(10)) : NERO.in(1));
    }
    for (const auto& q : riquadri_) {
        const auto& m = r_.momenti[S(q.k)];
        const bool passato = m.t <= t_ + 0.05, questo = q.k == scelto_;
        t.rettangolo_pieno(q.x + 2, q.y + 2, 23, 23, TERRA.in(3));
        t.rettangolo_pieno(q.x, q.y, 23, 23, passato || questo ? TELA.in(11) : TELA.in(8));
        t.cornice(q.x, q.y, 23, 23, questo ? ROSSO.in(4) : passato ? NERO.in(1) : TERRA.in(5));
        if (questo || m.peso > 2) t.cornice(q.x + 1, q.y + 1, 21, 21, questo ? ROSSO.in(4) : passato ? NERO.in(1) : TERRA.in(5));
        figurina(t, q.x + 5, q.y + 5, m.azione, 1, passato || questo ? NERO.in(1) : TERRA.in(5), passato || questo ? colore_di(m.azione) : TERRA.in(7));
    }
    t.togli_ritaglio();
}

void Rapporto::disegna_cartolina(Tela& t) {
    if (scelto_ < 0) return;
    const Tela& c = cartolina(scelto_);
    const Momento& m = r_.momenti[S(scelto_)];
    const Campione a = r_.a(t_);
    const double px = vista_.x(m.pos.x), py = vista_.y(m.pos.y), ax = vista_.x(static_cast<double>(a.x)), ay = vista_.y(static_cast<double>(a.y));
    // l'angolo più lontano dal fatto e dall'aereo, coi riquadri scoperti
    int bx = 0, by = 0;
    double meglio = -1e18;
    for (int k = 0; k < 4; ++k) {
        const int x = k & 1 ? CARTA.x + CARTA.w - CW - 8 : CARTA.x + 8, y = k & 2 ? CARTA.y + CARTA.h - CH - 8 : CARTA.y + 8;
        auto lontano = [&](double qx, double qy) { return std::hypot(std::max({x - qx, 0.0, qx - x - CW}), std::max({y - qy, 0.0, qy - y - CH})); };
        double v = std::min(120.0, lontano(px, py)) * 1.5 + std::min(90.0, lontano(ax, ay));
        for (const auto& q : riquadri_) v -= lontano(q.x + 11, q.y + 11) <= 0 ? (q.k == scelto_ ? 200 : 14) : 0;
        if (v > meglio) meglio = v, bx = x, by = y;
    }
    const double entra = std::clamp((vero_ - cartolina_da_) / 0.28, 0.0, 1.0);          // scivola giù e si posa
    by -= static_cast<int>(std::lround((1 - entra) * (1 - entra) * 26));
    if (vista_.dentro(px, py)) {                                                          // il filo dallo spillo al cartoncino
        t.imposta_ritaglio(CARTA);
        const double sx = std::clamp(px, bx + 12.0, bx + CW - 12.0), sy = std::clamp(py, by + 12.0, by + CH - 12.0);
        linea_spessa(t, px, py, sx, sy, ROSSO.in(3), 1, &CARTA);
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) t.pixel(static_cast<int>(px) + i, static_cast<int>(py) + j, i * i + j * j > 6 ? NERO.in(1) : i + j < -1 ? ROSSO.in(7) : ROSSO.in(4));
        t.togli_ritaglio();
    }
    ombra(t, {bx, by, CW, CH}, 5, 5);
    for (int y = 0; y < CH; ++y)
        for (int x = 0; x < CW; ++x)
            if (const std::uint8_t v = c.at(x, y); v || (x > 4 && y > 4 && x < CW - 5 && y < CH - 5)) t.pixel(bx + x, by + y, v);
}

void Rapporto::disegna_vivo(Tela& t) {      // l'aereo in quell'istante, coi pezzi che gli restavano
    Pittore& p = *pv_;
    if (r_.campioni.empty()) return;
    const Velivolo v = com_era(t_, false);
    const V3 av = v.q.ruota({1, 0, 0}), piano = std::hypot(av.x, av.y) > 0.05 ? unita(V3{av.x, av.y, av.z * 0.6}) : V3{1, 0, 0};
    V3 da = v.pos - piano * 12.5 + V3{0, 0, 3.4};
    da.z = std::max(da.z, quota_vera(da.x, da.y) + 1.2);
    Occhio o = Occhio::guarda(da, v.pos + V3{0, 0, 0.7}, 236);
    o.cx = vivo_.larghezza() / 2.0, o.cy = vivo_.altezza() / 2.0;
    Meteo m;
    const bool cielo = r_.cielo(t_, m);
    const double tinta = cielo && m.buio() > 0.35 ? m.buio() + 3 * m.lunare() : 0;
    if (std::abs(tinta - tinta_) > 0.04) {
        tinta_ = tinta;
        const Tavolozza luce = tinta > 0 ? colori_di(m) : pal_;
        p.cambia(luce), riporto_ = tinta > 0 ? std::make_unique<Riporto>(luce, pal_) : nullptr;
    }
    p.comincia(o, cielo ? luce_di(m) : V3{0.35, -0.70, 0.62}), p.cielo = nullptr;
    if (cielo) metti_tempo(p, m);
    p.chiazze = segni_in_vista(terra_.cicatrici, da, 4000, t_, &linea_);
    if (v.pos.z - quota_vera(v.pos.x, v.pos.y) < 1500) prepara_campi(p, basi_);
    paesaggio(p, t_), firmamento(p, m, t_), p.campagna(campagna_a(t_));
    if (v.pos.z - quota_vera(v.pos.x, v.pos.y) < 1500) disegna_campi(p, basi_, {}, t_, arredi_);
    if (v.pos.z - quota_vera(v.pos.x, v.pos.y) < 60) p.ombra_a_terra(v, modello(v), quota_vera(v.pos.x, v.pos.y));
    p.aereo(v, modello(v)), p.aviatore(v, av);
    if (const Campione c = r_.a(t_); c.distanza < 700) {
        const Velivolo n = com_era(t_, true);
        p.aereo(n, modello(n)), p.aviatore(n, n.q.ruota({1, 0, 0}));
    }
    p.contorni();
    if (cielo) cumuli(p, m, t_);
    if (const double d = scia_t_ < 0 ? 0.0 : t_ - scia_t_; d > 0 && d < 0.5) scia_.emetti(v, d), scia_.avanza(d, {});
    scia_t_ = t_;
    scia_.disegna(p);
    if (cielo) aria(p, m, t_);
    if (riporto_) riporto_->applica(vivo_);
    for (int y = 0; y < vivo_.altezza(); ++y) std::memcpy(t.riga(VIVO.y + 4 + y) + VIVO.x + 4, vivo_.riga(y), S(vivo_.larghezza()));
    t.cornice(VIVO.x + 3, VIVO.y + 3, VIVO.w - 6, VIVO.h - 6, NERO.in(1));
}

void Rapporto::disegna_foglio(Tela& t) {
    const auto& s = r_.somma;
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    static const char* const LINGUE[]{"Missione", "Rapporto", "Telemetria", "Momenti", "Raggi X"};
    const int quanti = fogli(), foglio = pagina();
    for (int k = 0; k < quanti; ++k) {   // le linguette
        const int x = FOGLIO.x + k * FOGLIO.w / quanti, w = FOGLIO.w / quanti;
        if (k != foglio_)
            for (int y = FOGLIO.y + 1; y < FOGLIO.y + 16; ++y)
                for (int i = x + 1; i < x + w - 1; ++i) t.pixel(i, y, tono(TELA, 0.62, i, y));
        t.linea_verticale(x + w - 1, FOGLIO.y + 1, FOGLIO.y + 16, grigio);
        if (k != foglio_) t.linea_orizzontale(x, x + w - 1, FOGLIO.y + 16, grigio);
        testo(t, piccolo_, x + w / 2, FOGLIO.y + 5, LINGUE[k + (r_.missione.c_e() ? 0 : 1)], k == foglio_ ? ink : grigio, Allinea::centro);
    }
    const int x0 = FOGLIO.x + 10, x1 = FOGLIO.x + FOGLIO.w - 10;
    int y = FOGLIO.y + 24;
    const Campione c = r_.a(t_);
    if (foglio < 0) {                  // l'ordine, e com'è andata
        const auto& g = r_.missione;
        testo(t, medio_, x0, y, taglia(medio_, g.titolo, x1 - x0), ink), y += 15;
        testo(t, piccolo_, x0, y, taglia(piccolo_, g.reparto, 190), grigio), testo(t, piccolo_, x1, y, g.data, grigio, Allinea::destra), y += 13;
        t.linea_orizzontale(x0, x1, y - 1, grigio), y += 3;
        std::string tutto;
        for (const auto& q : g.ordine) tutto += (tutto.empty() ? "" : " ") + q;
        for (const auto& q : a_capo(piccolo_, tutto, x1 - x0)) testo(t, piccolo_, x0, y, q, CUOIO.in(1)), y += 10;
        y += 3, t.linea_orizzontale(x0, x1, y - 1, grigio), y += 4;
        for (const auto& q : g.righe)
            for (const auto& u : a_capo(piccolo_, q, x1 - x0)) testo(t, piccolo_, x0, y, u, ink), y += 11;
        if (!g.lastre.empty()) {       // il foglio dei provini
            const auto& vere = lastre()->provini(provino_largo());
            for (std::size_t i = 0; i < vere.size(); ++i) {
                const Rettangolo q = casella(static_cast<int>(i));
                const bool questa = foto_->aperto() && !foto_->mosaico() && foto_->quale() == static_cast<int>(i);
                ombra(t, {q.x - 1, q.y - 1, q.w + 2, q.h + 2}, 2, 2), t.rettangolo_pieno(q.x - 1, q.y - 1, q.w + 2, q.h + 2, questa ? ROSSO.in(4) : TELA.in(11));
                for (int j = 0; j < q.h; ++j) std::memcpy(t.riga(q.y + j) + q.x, vere[i].riga(j), S(q.w));
                if (!g.lastre[i].buona())
                    for (int k = 0; k < q.h; ++k) t.pixel(q.x + q.w - 1 - k * q.w / q.h, q.y + k, ROSSO.in(4)), t.pixel(q.x + k * q.w / q.h, q.y + k, ROSSO.in(4));       // scartata: due tratti di matita
            }
        }
        timbro(t, stampo_, x1 - 2, FOGLIO.y + FOGLIO.h - 32, g.esito, g.compiuta ? VERDE.in(3) : ROSSO.in(3), 471);
    } else if (foglio == 0) {
        testo(t, medio_, x0, y, r_.aereo, ink), testo(t, piccolo_, x1, y + 2, r_.ora(t_), ink, Allinea::destra), y += 15;
        std::string contro;            // due Albatros e un Brandenburg
        for (std::size_t i = 0; i < r_.nemici.size(); ++i) {
            const auto n = std::count(r_.nemici.begin(), r_.nemici.end(), r_.nemici[i]);
            if (std::find(r_.nemici.begin(), r_.nemici.begin() + static_cast<std::ptrdiff_t>(i), r_.nemici[i]) == r_.nemici.begin() + static_cast<std::ptrdiff_t>(i)) contro += (contro.empty() ? "" : ", ") + (n > 1 ? f("%.0f ", static_cast<double>(n)) : std::string()) + r_.nemici[i];
        }
        testo(t, piccolo_, x0, y, taglia(piccolo_, "contro " + (contro.empty() ? std::string("nessuno") : contro), 270), grigio), y += 14;
        t.linea_orizzontale(x0, x1, y - 3, grigio);
        auto riga = [&](const char* k, const std::string& v, bool forte = false) {
            testo(t, piccolo_, x0, y, k, grigio), testo(t, piccolo_, x1, y, taglia(piccolo_, v, 170), forte ? ROSSO.in(2) : ink, Allinea::destra);
            for (int i = x0 + piccolo_.misura(k) + 4; i < x1 - piccolo_.misura(taglia(piccolo_, v, 170)) - 4; i += 4) t.pixel(i, y + 6, TERRA.in(6));
            y += 12;
        };
        riga("durata", f("%.0f min %02.0f s", std::floor(s.durata / 60), std::floor(std::fmod(s.durata, 60)))), riga("strada percorsa", f("%.1f km", s.percorsi / 1000)), riga("quota massima", f("%.0f m", s.quota_max));
        riga("velocità massima", f("%.0f km/h", s.v_max)), riga("carico massimo", f("%.1f g  /  %.1f g", s.g_max, s.g_min));
        if (s.minima < 1e8) riga("distanza minima", f("%.0f m", s.minima));
        riga("colpi sparati", f("%.0f", s.sparati)), riga("a segno", s.sparati ? f("%.0f  (%.0f %%)", s.a_segno, 100.0 * s.a_segno / s.sparati) : "–"), riga("colpi ricevuti", f("%.0f", s.subiti), s.subiti > 0), riga("pezzi perduti", f("%.0f", s.pezzi_persi), s.pezzi_persi > 0);
        y += 4, t.linea_orizzontale(x0, x1, y - 4, grigio);
        testo(t, piccolo_, x0, y, "noi", grigio), testo(t, piccolo_, x0 + 52, y, taglia(piccolo_, s.esito, 220), ink), y += 13;
        testo(t, piccolo_, x0, y, "loro", grigio), testo(t, piccolo_, x0 + 52, y, taglia(piccolo_, s.esito_suo, 220), ink), y += 17;
        // il timbro dell'esito, un po' consumato
        const bool vinto = s.abbattuti > 0, perso = s.esito.find("mort") != std::string::npos || s.esito.find("distrutto") != std::string::npos;
        timbro(t, stampo_, x1 - 4, FOGLIO.y + FOGLIO.h - 32, perso ? "NON RIENTRATO" : vinto ? "VITTORIA" : s.esito == "in volo" ? "IN VOLO" : "RIENTRATO", vinto && !perso ? VERDE.in(3) : ROSSO.in(3), 470);
    } else if (foglio == 1) {
        struct Curva { const char* nome; float Campione::* dato; double basso, alto; const char* come; std::uint8_t col; };
        const bool acqua = !r_.campioni.empty() && r_.campioni.front().acqua >= 0;
        const Curva curve[]{{"quota", &Campione::z, 0, std::max(500.0, std::ceil(s.quota_max / 500) * 500), "%.0f m", CIELO.in(2)}, {"velocità", &Campione::v, 0, std::max(200.0, std::ceil(s.v_max / 50) * 50), "%.0f km/h", VERDE.in(2)},
                            {"carico", &Campione::g, -2, 7, "%.1f g", ROSSO.in(3)}, {"giri", &Campione::giri, 0, [&] { float g = 1700; for (const auto& q : r_.campioni) g = std::max(g, q.giri); return std::ceil((g + 50) / 300.0) * 300; }(), "%.0f", CUOIO.in(3)}, {"benzina", &Campione::benzina, 0, r_.campioni.empty() ? 80.0 : std::max(20.0, std::ceil(static_cast<double>(r_.campioni.front().benzina) / 20) * 20), "%.0f kg", OCRA.in(4)},
                            {acqua ? "acqua" : "olio", acqua ? &Campione::acqua : &Campione::olio, 0, 1.05, "%.0f %%", acqua ? ACQUA.in(2) : LEGNO.in(4)}, {"distanza dal nemico", &Campione::distanza, 0, 1500, "%.0f m", NERO.in(3)}};
        constexpr int H = 33;
        const int w = x1 - x0;
        for (const auto& k : curve) {
            const int base = y + H - 5, alto = H - 14;
            testo(t, piccolo_, x0, y - 1, k.nome, grigio);
            double v = static_cast<double>(c.*(k.dato));
            const bool cento = std::strstr(k.come, "%%") != nullptr;
            testo(t, piccolo_, x1, y - 1, k.dato == &Campione::distanza && v > 1e8 ? "–" : f(k.come, cento ? v * 100 : k.dato == &Campione::z ? std::max(0.0, v) : v), k.col, Allinea::destra);
            for (int i = 0; i <= w; i += 3) t.pixel(x0 + i, base, TERRA.in(5)), t.pixel(x0 + i, base - alto, TERRA.in(8));
            auto yy = [&](double q) { return base - static_cast<int>(std::lround(std::clamp((q - k.basso) / (k.alto - k.basso), 0.0, 1.0) * alto)); };
            if (k.basso < 0)
                for (int i = 0; i <= w; i += 6) t.pixel(x0 + i, yy(1), TERRA.in(5));
            int prima = -1;
            for (int i = 0; i <= w; ++i) {
                const double tt = r_.da() + r_.durata() * i / w;
                const int q = yy(static_cast<double>(r_.a(tt).*(k.dato)));
                const std::uint8_t col = tt <= t_ ? k.col : TERRA.in(6);
                if (tt <= t_)
                    for (int j = q + 1; j < base; ++j)
                        if (retino(x0 + i, j) < 0.20) t.pixel(x0 + i, j, k.col);
                t.linea_verticale(x0 + i, std::min(q, prima < 0 ? q : prima), std::max(q, prima < 0 ? q : prima), col), prima = q;
            }
            const int qui = x0 + static_cast<int>(w * (t_ - r_.da()) / std::max(1e-6, r_.durata()));
            t.linea_verticale(qui, base - alto - 1, base, ROSSO.in(4));
            y += H;
        }
    } else if (foglio == 3) {          // i colpi a segno, uno per riga: chi, quando, e il guaio peggiore
        const int n = static_cast<int>(raggi_.size()), prima = std::max(0, std::min(n - 11, lastra_ - 5));
        y += 2;
        for (int k = prima; k < std::min(n, prima + 11); ++k, y += 20) {
            const auto& x = raggi_[S(k)];
            const bool questa = k == lastra_, corpo_solo = x.che >= Radiografia::Che::uomo;
            if (questa) t.rettangolo_pieno(x0 - 5, y - 3, x1 - x0 + 10, 19, TELA.in(7));
            const auto q = SezioneX::righe(x, corpo_solo && quanto_ == SezioneX::Quanto::tutto ? 0 : -1);
            testo(t, piccolo_, x0, y - 1, taglia(piccolo_, x.nome, 190), ink), testo(t, piccolo_, x1, y - 1, r_.ora(x.t), grigio, Allinea::destra);
            testo(t, piccolo_, x0, y + 8, taglia(piccolo_, (x.colpi == 1 ? "un colpo" : std::to_string(x.colpi) + " colpi") + (q.empty() ? "" : ": " + q.front()), x1 - x0), std::any_of(x.corpi.begin(), x.corpi.end(), [](const Radiografia::Corpo& w) { return w.morto; }) ? ROSSO.in(2) : grigio);
        }
    } else {
        const int n = static_cast<int>(r_.momenti.size()), prima = std::max(0, std::min(n - 11, scelto_ - 5));
        y += 2;
        for (int k = prima; k < std::min(n, prima + 11); ++k, y += 20) {
            const auto& m = r_.momenti[S(k)];
            const bool questo = k == scelto_;
            if (questo) t.rettangolo_pieno(x0 - 5, y - 3, x1 - x0 + 10, 19, TELA.in(7));
            t.rettangolo_pieno(x0 - 2, y - 2, 17, 17, TELA.in(11)), t.cornice(x0 - 2, y - 2, 17, 17, questo ? ROSSO.in(4) : ink), figurina(t, x0, y, m.azione, 1, ink, colore_di(m.azione));
            testo(t, piccolo_, x0 + 20, y - 1, m.titolo, m.t <= t_ ? ink : grigio), testo(t, piccolo_, x1, y - 1, r_.ora(m.t), grigio, Allinea::destra);
            testo(t, piccolo_, x0 + 20, y + 8, taglia(piccolo_, m.testo, 240), grigio);
        }
    }
}

void Rapporto::disegna_tempo(Tela& t) {
    const int x0 = TEMPO.x + 8, w = TEMPO.w - 16, base = TEMPO.y + TEMPO.h - 16, alto = 42;
    const double cima = std::max(300.0, r_.somma.quota_max * 1.08), dur = std::max(1e-6, r_.durata());
    int prima = -1;
    for (int i = 0; i <= w; ++i) {                          // il profilo di quota, come una striscia di barografo
        const double tt = r_.da() + dur * i / w;
        const Campione c = r_.a(tt);
        const int q = base - static_cast<int>(std::lround(static_cast<double>(c.z) / cima * alto));
        const bool passato = tt <= t_;
        for (int j = q + 1; j <= base; ++j)
            if (retino(x0 + i, j) < (passato ? 0.55 : 0.22)) t.pixel(x0 + i, j, c.stato & 2 ? ROSSO.in(5) : passato ? CIELO.in(6) : TERRA.in(7));
        t.linea_verticale(x0 + i, std::min(q, prima < 0 ? q : prima), std::max(q, prima < 0 ? q : prima), passato ? CIELO.in(1) : TERRA.in(4)), prima = q;
        if (c.stato & 1) t.linea_verticale(x0 + i, base + 1, base + 3, OCRA.in(6));   // si sparava
    }
    t.linea_orizzontale(x0, x0 + w, base, NERO.in(2));
    const double tacca = dur < 90 ? 10 : dur < 400 ? 30 : dur < 1500 ? 120 : 300;
    for (double s = 0; s <= dur; s += tacca) {
        const int x = x0 + static_cast<int>(w * s / dur);
        t.linea_verticale(x, base, base + 4, NERO.in(2));
        testo(t, piccolo_, std::clamp(x, x0 + 16, x0 + w - 16), base + 6, r_.ora(r_.da() + s), CUOIO.in(2), Allinea::centro);
    }
    for (std::size_t k = 0; k < r_.momenti.size(); ++k) {   // più alto, più grave
        const auto& m = r_.momenti[k];
        const int x = x0 + static_cast<int>(w * (m.t - r_.da()) / dur), h = 14 + 14 * m.peso;
        const bool questo = static_cast<int>(k) == scelto_;
        t.linea_verticale(x, base - h, base, questo ? ROSSO.in(4) : NERO.in(1));
        for (int j = -2; j <= 2; ++j)
            for (int i = -2; i <= 2; ++i)
                if (std::abs(i) + std::abs(j) <= 2) t.pixel(x + i, base - h + j, std::abs(i) + std::abs(j) == 2 ? NERO.in(1) : questo ? ROSSO.in(5) : colore_di(m.azione));
    }
    const int x = x0 + static_cast<int>(w * (t_ - r_.da()) / dur);
    t.linea_verticale(x, TEMPO.y + 4, base + 4, ROSSO.in(3));
    for (int j = 0; j < 5; ++j) t.linea_orizzontale(x - 4 + j, x + 4 - j, TEMPO.y + 3 + j, ROSSO.in(3));
    // sotto: come si comanda, inciso sul legno
    char r[200];
    std::snprintf(r, sizeof r, "%s  %s×", moto_ ? ">" : "II", passo() < 1 ? (passo() < 0.4 ? "1/4 " : "1/2 ") : f("%.0f ", passo()).c_str());
    piccolo_.disegna(t, 16, 523, r, TELA.in(10), Allinea::sinistra, NERO.in(0));
    piccolo_.disegna(t, LARGHEZZA_TELA - 16, 523, "spazio: pausa    frecce: momenti, velocità    + −: carta    Tab: foglio    S: salva    Invio: si torna in volo", TELA.in(9), Allinea::destra, NERO.in(0));
}

void Rapporto::disegna(Tela& t) {
    if (!carta_ok_) {
        CaratteriCarta c{&grande_, &medio_, &piccolo_};
        disegna_carta(carta_, vista_, Teatro::piave(), c, &r_.missione.linea), carta_ok_ = true;
        disegna_tappe(carta_, vista_, r_.missione.tappe, r_.missione.casa, piccolo_);
    }
    for (int y = 0; y < ALTEZZA_TELA; ++y) std::memcpy(t.riga(y), tavolo_.riga(y), S(LARGHEZZA_TELA));
    for (int y = CARTA.y; y < CARTA.y + CARTA.h; ++y) std::memcpy(t.riga(y) + CARTA.x, carta_.riga(y) + CARTA.x, S(CARTA.w));
    disegna_rotta(t);
    for (int y = CARTA.y + CARTA.h - 27; y < CARTA.y + CARTA.h - 6; ++y) std::memcpy(t.riga(y) + CARTA.x + 6, carta_.riga(y) + CARTA.x + 6, 118);   // la scala resta leggibile
    if (sul_tavolo()) {
        disegna_vivo(t), disegna_foglio(t), disegna_tempo(t), foto_->disegna(t, LUCE, medio_, piccolo_, macchina_);
        return;
    }
    if (pagina() == 3) {
        disegna_vivo(t), disegna_foglio(t), disegna_tempo(t), disegna_raggi(t);
        return;
    }
    disegna_riquadri(t), disegna_vivo(t), disegna_foglio(t), disegna_tempo(t), disegna_cartolina(t);
}

}  // namespace kots
