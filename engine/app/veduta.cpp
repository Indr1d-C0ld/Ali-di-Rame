#include "veduta.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>

#include "grafica/carta.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/manovra.hpp"
#include "lastre.hpp"
#include "tavolo.hpp"
#include "volo.hpp"

namespace kots {

using namespace rampa;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
// Le figure a terra stanno su un campo vero, davanti alle tende: il nostro è San Luca, il loro Motta di Livenza
struct Spiazzo { V3 p; double prua = 0; };
Spiazzo prato(Set& s, bool nostro, double u = 0, double v = 0, const std::string& quale = "") {
    s.z.ambienta(Teatro::piave()), s.z.tempo_che_fa(Meteo::sereno());
    for (const auto& b : s.z.basi) if (b.campo->nome == (quale.empty() ? nostro ? "S. Luca" : "Motta di Livenza" : quale)) return u == 0 && v == 0 ? Spiazzo{b.linea(4), b.campo->prua - PI / 2} : Spiazzo{b.mondo(u, v), b.campo->prua - PI / 2};     // le tende alle spalle
    return {{0, -2600, 0}, 0};
}
std::string f(const char* s, double a = 0, double b = 0) {
    char r[160];
    std::snprintf(r, sizeof r, s, a, b);
    return r;
}
std::vector<double> numeri(const std::string& s) {
    std::vector<double> r;
    for (const char* p = s.c_str(); *p;) {
        char* q = nullptr;
        const double v = std::strtod(p, &q);
        if (q == p) ++p;
        else r.push_back(v), p = q;
    }
    return r;
}
Mezzo mezzo_di(const std::string& n, bool carico) { return Mezzo::costruisci(SchedaMezzo::carica(KOTS_DATI "/mezzi/" + n + ".toml"), 3, carico); }

// Che cosa succede se il pezzo manca: due parole per ogni specie, com'è nella fisica
const char* se_cede(const Parte& p) {
    switch (p.tipo) {
        case Tipo::fusoliera: return "tiene insieme tutto: se si spezza, la coda se ne va per conto suo";
        case Tipo::motore: return "metà del peso davanti: se si stacca, l'aereo si siede sulla coda e non si governa più";
        case Tipo::cofano: return "ripara e convoglia l'aria; se vola via porta resistenza, e talvolta un montante";
        case Tipo::mozzo: return "regge le pale: bastano pochi grammi fuori posto perché tutto tremi";
        case Tipo::pala: return "se si spezza, l'altra squilibra il motore: o si toglie il contatto o si strappa dal castello";
        case Tipo::radiatore: return "forato, perde acqua: pochi minuti e il motore grippa";
        case Tipo::serbatoio: return "forato in basso perde benzina, forato in alto perde pressione";
        case Tipo::serbatoio_olio: return "senza olio le bronzine durano un minuto o due";
        case Tipo::arma: return "si inceppa, si storce; una canna ammaccata allarga la rosa";
        case Tipo::munizioni: return "un colpo nel nastro lo spezza: l'arma tace e basta";
        case Tipo::ala: return "longheroni e tiranti lavorano insieme: ferito l'uno, gli altri portano di più finché cedono";
        case Tipo::alettone: return "senza, si rolla con uno solo: metà del comando e l'aereo che tira da una parte";
        case Tipo::montante: return "tiene lontane le ali: senza, i tiranti si allentano e la cella si chiude";
        case Tipo::cabana: return "regge l'ala alta sopra la fusoliera";
        case Tipo::stabilizzatore: return "tiene il muso dov'è: senza, l'aereo si rovescia in avanti";
        case Tipo::equilibratore: return "metà ne basta per tornare; senza nessuno dei due restano il gas e la fortuna";
        case Tipo::deriva: return "senza, il muso va dove vuole";
        case Tipo::timone: return "senza, si vira con gli alettoni, larghi e storti";
        case Tipo::pattino: return "frena a terra: senza, la corsa si allunga e la coda striscia";
        case Tipo::gamba: return "se cede un lato si atterra su una ruota e mezza ala";
        case Tipo::asse: return "senza, le ruote si aprono: meglio la pancia";
        case Tipo::ruota: return "sgonfia o persa, all'atterraggio l'aereo gira da quella parte";
        case Tipo::galleggiante: return "tiene su l'ala quando lo scafo si piega: senza, da fermi si va giù da quella parte";
        case Tipo::sedile: return "ferma le schegge piccole, non le pallottole";
        case Tipo::corpo: return "un uomo: ogni membro ha il suo compito, e una ferita lo toglie di mano";
    }
    return "";
}

// Una fotografia d'archivio: BMP a 8, 24 o 32 bit senza compressione. Se ne tiene solo la luce; la stampa la si rifà qui, col nostro viraggio
struct Negativo { int w = 0, h = 0; std::vector<float> l; };
Negativo leggi_bmp(const std::string& percorso) {
    std::ifstream q(percorso, std::ios::binary);
    if (!q) throw std::runtime_error(percorso + ": la fotografia non c'è");
    std::vector<unsigned char> d((std::istreambuf_iterator<char>(q)), std::istreambuf_iterator<char>());
    auto u = [&](std::size_t i, int n) { std::uint32_t v = 0; for (int k = 0; k < n; ++k) v |= std::uint32_t{i + S(k) < d.size() ? d[i + S(k)] : 0u} << (8 * k); return v; };
    const auto w = static_cast<std::int32_t>(u(18, 4)), h0 = static_cast<std::int32_t>(u(22, 4));
    const int bit = static_cast<int>(u(28, 2)), h = std::abs(h0);
    const std::size_t dati = u(10, 4), tav = 14 + u(14, 4), riga = (S(w) * S(bit) + 31) / 32 * 4;
    if (d.size() < 54 || d[0] != 'B' || d[1] != 'M' || u(30, 4) != 0 || (bit != 8 && bit != 24 && bit != 32) || w < 16 || h < 16 || w > 8192 || h > 8192 || dati + riga * S(h) > d.size())
        throw std::runtime_error(percorso + ": serve un BMP a 8, 24 o 32 bit, senza compressione");
    Negativo r{w, h, std::vector<float>(S(w) * S(h))};
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            std::size_t p = dati + riga * S(h0 > 0 ? h - 1 - y : y) + S(x) * S(bit / 8);
            if (bit == 8) p = tav + 4 * std::size_t{d[p]};
            if (p + 2 < d.size()) r.l[S(y) * S(w) + S(x)] = static_cast<float>((0.23 * d[p] + 0.55 * d[p + 1] + 0.22 * d[p + 2]) / 255);
        }
    return r;
}
// La stampa: nella pagina riempie il riquadro, ingrandita si posa intera sul tavolo. Sul margine bianco sta scritto di chi è.
// I toni del viraggio sono tredici: quello che manca a un punto lo si dà ai vicini, così i grigi della lastra restano tutti.
struct Stampata { double x0, y0, k; Rettangolo carta, foto; };      // dove cade l'angolo della fotografia, quanti punti di schermo per ogni suo punto; il foglio, e la parte stampata
Stampata posa_stampa(const Negativo& q, int w, int h, double lente, double px, double py, double fuoco) {      // fuoco: che altezza della fotografia tenere, quando la pagina non la prende tutta
    if (w < 700) {                     // nel libro: a tutto riquadro; quella alta e stretta resta intera, incollata sul cartoncino
        const int bh = h - 19, bw = q.w < 1.3 * q.h ? std::min(w - 10, static_cast<int>(std::lround(bh * lente * q.w / q.h))) : w - 10, sx = (w - bw) / 2;
        const double k = std::max(static_cast<double>(bw) / q.w / (bw < w - 10 ? lente : 1.0), static_cast<double>(bh) / q.h) * lente;
        return {sx - (q.w * k - bw) * px, 5 - (q.h * k - bh) * std::clamp(fuoco + py - 0.5, 0.0, 1.0), k, {0, 0, w, h}, {sx, 5, bw, bh}};
    }
    const double bw = w - 70, bh = h - 118, k = std::min(bw / q.w, bh / q.h) * lente, iw = q.w * k, ih = q.h * k;
    const double x0 = (w - iw) / 2 + (0.5 - px) * std::max(0.0, iw + 60 - w), y0 = 22 + (bh - ih) / 2 + (0.5 - py) * std::max(0.0, ih + 60 - bh);
    const Rettangolo f{static_cast<int>(std::lround(x0)), static_cast<int>(std::lround(y0)), static_cast<int>(std::lround(iw)), static_cast<int>(std::lround(ih))};
    return {x0, y0, k, {f.x - 10, f.y - 10, f.w + 20, f.h + 29}, f};
}
void stampa(Tela& t, const Negativo& q, const Tavolozza& pal, const std::string& credito, const Carattere& c, const Stampata& p) {
    const Viraggio v(pal);
    const int w = t.larghezza(), h = t.altezza(), sotto = w < 700 ? 14 : 19, orlo = w < 700 ? 5 : 10;
    if (w >= 700)                      // il tavolo, e l'ombra del foglio
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const int fx = std::max({p.carta.x + 5 - x, x - p.carta.x - p.carta.w - 4, 0}), fy = std::max({p.carta.y + 6 - y, y - p.carta.y - p.carta.h - 5, 0});
                const double ombra = 0.22 * std::exp(-0.02 * (fx * fx + fy * fy)), vena = trama(x / 46.0, y / 2.2, 31) * 0.10 + trama(x / 9.0, y / 1.1, 32) * 0.05 - (y % 90 == 0 ? 0.12 : 0.0);
                t.pixel(x, y, tono(LEGNO, std::clamp(0.17 + vena - ombra, 0.0, 1.0), x, y));
            }
    for (int y = std::max(0, p.carta.y); y < std::min(h, p.carta.y + p.carta.h); ++y)
        for (int x = std::max(0, p.carta.x); x < std::min(w, p.carta.x + p.carta.w); ++x) t.pixel(x, y, tono(TELA, 0.90 + 0.05 * (trama(x / 14.0, y / 14.0, 33) - 0.5), x, y));
    const int x0 = std::max(0, p.foto.x), x1 = std::min(w, p.foto.x + p.foto.w), y0 = std::max(0, p.foto.y), y1 = std::min(h, p.foto.y + p.foto.h);
    if (x1 <= x0 || y1 <= y0) return;
    std::vector<double> qui(S(x1 - x0) + 2, 0.0), giu(S(x1 - x0) + 2, 0.0);
    const double passo = 1 / p.k;
    auto luce = [&](double x, double y) {      // rimpicciolita si fa la media di quello che copre, ingrandita si sfuma fra i vicini
        const double m = std::max(1.0, passo), a = x - m / 2, b = x + m / 2, e = y - m / 2, f = y + m / 2;
        double s = 0, n = 0;
        for (int j = static_cast<int>(std::floor(e)); j < f; ++j)
            for (int i = static_cast<int>(std::floor(a)); i < b; ++i) {
                const double g = (std::min(b, i + 1.0) - std::max(a, static_cast<double>(i))) * (std::min(f, j + 1.0) - std::max(e, static_cast<double>(j)));
                if (g > 0) s += g * static_cast<double>(q.l[S(std::clamp(j, 0, q.h - 1)) * S(q.w) + S(std::clamp(i, 0, q.w - 1))]), n += g;
            }
        return n > 0 ? s / n : 0.0;
    };
    const double nero = v.scala.front().first, bianco = v.scala.back().first;
    for (int y = y0; y < y1; ++y) {
        const bool torna = (y - y0) % 2;       // una riga in un senso, una nell'altro: non restano striature
        for (int n = 0; n < x1 - x0; ++n) {
            const int x = torna ? x1 - 1 - n : x0 + n;
            const std::size_t i = S(x - x0) + 1;
            const double vuole = nero + (bianco - nero) * std::clamp(luce((x + 0.5 - p.x0) * passo, (y + 0.5 - p.y0) * passo) + 0.03 * (trama(x / 1.3, y / 1.3, 77) - 0.5), 0.0, 1.0) + qui[i];
            const auto* m = &v.scala.front();
            for (const auto& s : v.scala) if (std::abs(s.first - vuole) < std::abs(m->first - vuole)) m = &s;
            t.pixel(x, y, m->second);
            const double e = std::clamp(vuole - m->first, -0.15, 0.15);
            qui[torna ? i - 1 : i + 1] += e * 7 / 16, giu[torna ? i + 1 : i - 1] += e * 3 / 16, giu[i] += e * 5 / 16, giu[torna ? i - 1 : i + 1] += e / 16;
        }
        std::swap(qui, giu), std::fill(giu.begin(), giu.end(), 0.0);
    }
    c.disegna(t, std::min(w - 14, p.carta.x + p.carta.w - orlo), p.carta.y + p.carta.h - sotto + (w < 700 ? 2 : 6), credito, CUOIO.in(2), Allinea::destra);
}
}  // namespace

const std::vector<std::string>& Veduta::tipi() {
    static const std::vector<std::string> t{"aereo", "mezzo", "uomo", "pallone", "ponte", "nido", "mare", "campo", "luogo", "scoppio", "danno", "retro", "lastra", "lancio", "faro", "cabina", "carta", "foto", "cartuccia", "proietto", "grafico", "tempo"};
    return t;
}

Veduta::~Veduta() = default;

Veduta::Veduta(const Figurina& fig, const std::vector<std::string>& cartelle)
    : f_(fig), cartelle_(cartelle), grande_c_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")), medio_c_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_c_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")) {
    const std::string& q = f_.tipo;
    if (q == "titolo") titolo();
    else if (q == "aereo") aereo();
    else if (q == "mezzo") mezzo();
    else if (q == "uomo") uomo();
    else if (q == "pallone") pallone();
    else if (q == "ponte") ponte();
    else if (q == "nido") nido();
    else if (q == "mare") mare();
    else if (q == "campo") campo();
    else if (q == "luogo") luogo();
    else if (q == "scoppio") scoppio();
    else if (q == "danno") danno();
    else if (q == "retro") retro();
    else if (q == "lastra") lastra();
    else if (q == "lancio") lancio();
    else if (q == "faro") faro();
    else if (q == "cabina") {
        int a = 0;
        while (a < AEREI_IN_VOLO && f_.che != file_di(a)) ++a;
        if (a == AEREI_IN_VOLO) throw std::runtime_error("cabina: non conosco l'aereo «" + f_.che + "»");
        // come: vuoto, il pilota; dietro, l'arma dell'osservatore; foro, la macchina fotografica; traguardo, il filo per le bombe
        const std::string& c = f_.come;
        if (!c.empty() && c != "dietro" && c != "foro" && c != "traguardo") throw std::runtime_error("cabina: non conosco «" + c + "»");
        volo_ = std::make_unique<Volo>(a), grande_ = std::make_unique<Tela>();
        if (c == "foro") volo_->sortita(Ordine::scrivi(Compito::fotografie, a, 0, 0, false, 3, giorno_di(1918, 5, 20), 10));
        volo_->guarda(2), volo_->automatico(), volo_->aiuto();
        py_ = c.empty() ? 0.80 : 0.55;
        for (int i = 0; i < 40; ++i) avanza(1 / 60.0);
        if (!c.empty()) {
            volo_->cambia_posto();
            if (!volo_->dietro()) throw std::runtime_error("cabina: su «" + f_.che + "» si vola da soli");
            if (c != "dietro") volo_->china();
            if (c != "dietro" && !volo_->chinato()) throw std::runtime_error("cabina: «" + f_.che + "» non ha " + c);
            for (int i = 0; i < 60; ++i) avanza(1 / 60.0);
        }
    } else if (q == "foto") {
        const std::string nome = f_.che.substr(0, f_.che.find(' '));      // «file.bmp 0.6»: il numero dice che altezza tenere nel riquadro della pagina
        const double fuoco = nome.size() < f_.che.size() ? std::strtod(f_.che.c_str() + nome.size(), nullptr) : 0.5;
        std::string dove;
        for (auto i = cartelle_.rbegin(); i != cartelle_.rend() && dove.empty(); ++i) if (std::filesystem::exists(*i + "/foto/" + nome)) dove = *i + "/foto/" + nome;
        const Negativo l = leggi_bmp(dove.empty() ? nome : dove);
        piatta_ = [this, l, fuoco](Tela& t) {     // si stampa una volta sola, finché nessuno la sposta
            const Stampata p = posa_stampa(l, t.larghezza(), t.altezza(), lente_, px_, py_, fuoco);
            corsa_x_ = std::max(1.0, l.w * p.k - t.larghezza()), corsa_y_ = std::max(1.0, l.h * p.k - t.altezza());
            if (!foto_ || foto_->larghezza() != t.larghezza() || foto_->altezza() != t.altezza() || p.x0 != stampata_.x || p.y0 != stampata_.y || p.k != stampata_.z)
                foto_ = std::make_unique<Tela>(t.larghezza(), t.altezza()), stampa(*foto_, l, Tavolozza::piave(), f_.come, piccolo_c_, p), stampata_ = {p.x0, p.y0, p.k};
            for (int y = 0; y < t.altezza(); ++y) std::memcpy(t.riga(y), foto_->riga(y), S(t.larghezza()));
        };
    } else if (q == "carta") {         // che: latitudine, longitudine; come: metri per punto
        const auto n = numeri(f_.che);
        if (n.size() < 2) throw std::runtime_error("carta: servono latitudine e longitudine");
        const double mpp = numeri(f_.come).empty() ? 60 : numeri(f_.come)[0];
        centro_ = Teatro::piave().da_geo(n[0], n[1]);
        piatta_ = [this, mpp](Tela& t) {
            const auto& te = Teatro::piave();
            Inquadratura v;
            v.r = {0, 0, t.larghezza(), t.altezza()}, v.mpp = std::clamp(mpp * 397 / t.larghezza() / lente_, 8.0, std::min((te.est - te.ovest) / t.larghezza(), (te.nord - te.sud) / t.altezza()) * 0.99);
            const double mx = v.mpp * v.r.w / 2, my = v.mpp * v.r.h / 2;
            v.cx = std::clamp(centro_.x + (px_ - 0.5) * 24000, te.ovest + mx, te.est - mx), v.cy = std::clamp(centro_.y - (py_ - 0.5) * 24000, te.sud + my, te.nord - my);
            Linea dove;                          // «60 0 19180618»: la linea vera di quel giorno
            if (const auto e = numeri(f_.come); e.size() > 2) {
                const int x = static_cast<int>(e[2]), g = giorno_di(x / 10000, std::clamp(x / 100 % 100, 1, 12), std::clamp(x % 100, 1, 31));
                for (int i = 0; i < Linea::NODI; ++i) dove.avanti[static_cast<std::size_t>(i)] = static_cast<float>(linea::vera(g, i * Linea::PASSO));
            }
            disegna_carta(t, v, te, {&grande_c_, &medio_c_, &piccolo_c_}, &dove);
            if (const auto e = numeri(f_.come); e.size() > 1 && e[1] <= 0) return;      // «60 0»: senza il cerchio rosso
            const double x = v.x(centro_.x), y = v.y(centro_.y);
            for (int k = 0; k < 44; ++k) {
                const double a = k * 2 * PI / 42 + 0.4, b = (k + 1) * 2 * PI / 42 + 0.4, ra = 15 + 0.05 * k, rb = 15 + 0.05 * (k + 1);
                linea_spessa(t, x + ra * std::cos(a), y + ra * std::sin(a), x + rb * std::cos(b), y + rb * std::sin(b), ROSSO.in(3), 2, &v.r);
            }
        };
    } else if (q == "cartuccia") piatta_ = [this](Tela& t) { disegna_cartuccia(t, f_.che, f_.come, piccolo_c_); };
    else if (q == "proietto") piatta_ = [this](Tela& t) { disegna_proietto(t, f_.che, piccolo_c_); };
    else if (q == "grafico") piatta_ = [this](Tela& t) { disegna_grafico(t, f_.che, medio_c_, piccolo_c_); };
    else if (q == "tempo") piatta_ = [this](Tela& t) { disegna_tempo(t, f_.come, medio_c_, piccolo_c_); };
    else throw std::runtime_error("non conosco la figura «" + q + "»");
    if (prepara_) da_capo();
}

void Veduta::da_capo() {
    s_ = std::make_unique<Set>(7);
    ascolto_.azzera(), t_ = 0;
    prepara_(*s_);
}

// ---------------------------------------------------------------- le scene

// Tre dello stesso tipo in giro sul Piave, coi monti dietro. Il capo vira largo e non finisce mai; gli altri due tengono il posto
void Veduta::titolo() {
    const Scheda sc = leggi(f_.che);
    const double v0 = 0.80 * sc.storia.vmax_kmh / 3.6;
    suona_ = true;
    const Meteo m = Clima::piave().alle(giorno_di(1918, 5, 20), 16.5);
    sole_ = luce_di(m);
    prepara_ = [=, this](Set& s) {
        s.z.orologio = {m.giorno, m.ora, true}, s.z.tempo_che_fa(m);
        const V3 c = Teatro::piave().da_geo(45.79, 12.24);
        const double pr = 2.5;
        const V3 av{std::cos(pr), std::sin(pr), 0}, si{-av.y, av.x, 0};
        for (int i = 0; i < 3; ++i) {
            const V3 p = V3{c.x, c.y, 1150} + (i == 1 ? si * 24 - av * 20 + V3{0, 0, 5} : i == 2 ? si * -26 - av * 24 + V3{0, 0, -3} : V3{});
            s.z.metti(Velivolo::costruisci(sc, static_cast<std::uint64_t>(3 + i)), p, pr, v0);
        }
        auto pil = std::make_shared<std::array<Automatico, 3>>();
        ogni_ = [pil, v0](Scena& z) {
            auto& capo = z.corpi[0];
            auto& a = (*pil)[0];
            a.quota = 1150, a.velocita = v0, a.tieni_rollio = true, a.rollio = 0.30 + 0.06 * std::sin(z.t * 0.23);
            capo.comandi = a.comanda(capo);
            const V3 av_ = unita(V3{capo.vel.x, capo.vel.y, 0}), si_{-av_.y, av_.x, 0};
            for (int i = 1; i < 3 && i < static_cast<int>(z.corpi.size()); ++i) {
                auto& x = z.corpi[S(i)];
                auto& b = (*pil)[S(i)];
                const V3 posto = capo.pos + si_ * (i == 1 ? 24.0 : -26.0) - av_ * (i == 1 ? 20.0 : 24.0) + V3{0, 0, i == 1 ? 5.0 : -3.0}, r = posto - x.pos, d = posto + capo.vel * 2.2 - x.pos;
                const double dove = std::atan2(d.y, d.x), ora = std::atan2(x.vel.y, x.vel.x);
                b.quota = posto.z, b.velocita = v0, b.tieni_rollio = true, b.rollio = std::clamp(a.rollio - 1.6 * std::remainder(dove - ora, 2 * PI), -0.7, 0.9);
                x.comandi = b.comanda(x);
                x.comandi.manetta = std::clamp(0.62 + punto(r, av_) * 0.02 + (norma(capo.vel) - norma(x.vel)) * 0.10, 0.1, 1.0);
            }
        };
        s.gira(4, ogni_);
    };
    camera_ = [=, this](Set& s, V3& da, V3& a) {        // si guarda sempre verso i monti: a girare sono loro, e la luce gli passa addosso
        const double g = 1.75 + 0.22 * std::sin(t_ * 0.045), su = 0.13 + 0.05 * std::sin(t_ * 0.06), r = 1.5 * sc.superiore.semiapertura + 11.5;
        const V3 via{std::cos(su) * std::cos(g), std::cos(su) * std::sin(g), -std::sin(su)}, lato = unita(vett(V3{0, 0, 1}, via));
        const V3 c = s.z.corpi[0].pos;
        da = c - via * r, a = c + lato * (r * 0.30) + V3{0, 0, 0.9};      // il capo a destra: a sinistra c'è il menu
    };
}

void Veduta::aereo() {
    const std::size_t segno = f_.che.find('#');        // «albatros_d3_oef153#civetta»: coi segni di qualcuno
    const bool aggiunta = f_.come == "aggiunta";       // l'arma che il reparto può montare in più
    const Scheda sc = [&] { Scheda q = leggi(f_.che.substr(0, segno)); q.aggiunta = aggiunta; return q; }();
    const std::string c = aggiunta ? "arma" : f_.come, insegna = segno == std::string::npos ? "" : f_.che.substr(segno + 1);
    const bool nudo = c == "nudo", fianco = c == "fianco", spara = c == "moschetto", volo = c == "volo" || c == "vira" || fianco || spara, moto = c == "moto";
    const bool grande = sc.grande();
    const SchedaArma una = sc.armi.empty() ? SchedaArma{} : aggiunta ? sc.armi.back() : sc.armi[0];
    girevole_ = true, raggio_ = grande ? 1.52 * sc.superiore.semiapertura : 0.98 * sc.superiore.semiapertura + 2.7, pezzi_ = c == "pezzi" || nudo, suona_ = moto || volo;
    if (c == "muso") raggio_ *= 0.52, alza_ = 0.20, az_ = -0.80, ruota_ = 0.08;
    if (c == "coda") raggio_ *= 0.60, alza_ = 0.24, az_ = -2.45;
    if (grande && (c == "muso" || c == "coda")) raggio_ = c == "muso" ? 6.4 : 6.0;
    if (c == "motore") raggio_ = grande ? 4.3 : 3.2, alza_ = 0.16, az_ = 1.25, ruota_ = 0.05;
    if (c == "arma") raggio_ = 2.7, alza_ = !sc.armi.empty() && una.sopra_ala ? 0.42 : 0.08, az_ = !sc.armi.empty() && una.sopra_ala ? -0.80 : -1.40, ruota_ = 0.04;
    const bool razzi = c == "razzi" && sc.razzi.quanti;
    if (razzi) raggio_ = 3.6, alza_ = 0.10, az_ = -0.95, ruota_ = 0.05;
    if (pezzi_) ruota_ = 0, scelto_ = 0, az_ = -0.92, alza_ = 0.36;
    if (volo) alza_ = 0.20, ruota_ = 0.10;
    if (spara) raggio_ = 3.5, alza_ = 0.20, az_ = 1.75, ruota_ = 0.03;
    if (fianco) raggio_ *= 0.66, alza_ = 0.10, az_ = 1.95, ruota_ = 0;           // di lato, a guardare che cosa c'è dipinto
    mira_ = spara ? V3{sc.armi.back().x, sc.armi.back().y, sc.armi.back().z + 0.15} : razzi ? V3{0.0, -2.2, 0.35} : fianco ? V3{-1.35, 0, 0.1} : c == "arma" && !sc.armi.empty() ? V3{una.x - 0.45, 0.5 * una.y, una.z - 0.05} : c == "motore" ? (sc.bimotore() ? V3{-0.10, sc.gruppi[0].y, 0.75} : sc.motori() > 1 ? V3{-0.95, sc.travi.y, 0.45} : V3{0.8, 0, 0.1}) : c == "muso" ? (grande ? V3{1.7, 0, 0.45} : V3{0.9, 0, 0.2}) : c == "coda" ? (sc.bimotore() ? V3{-5.0, 0, 0.75} : grande ? V3{-1.9, 0, 1.25} : sc.fusoliera.stile == "spad" ? V3{-2.75, 0, 0.30} : sc.fusoliera.stile == "bristol" ? V3{-3.60, 0, 0.10} : V3{-1.5, 0, 0.35}) : grande ? V3{-2.2, 0, 0.4} : V3{-0.3, 0, 0.1};
    prepara_ = [=, this](Set& s) {
        Velivolo v = Velivolo::costruisci(sc, 3);
        v.pittura = insegna;
        if (razzi) v.arma_razzi(sc.razzi.quanti);
        if (volo) {
            s.z.metti(std::move(v), {0, -2600, 1500}, 0.4, 0.9 * sc.storia.vmax_kmh / 3.6);
            auto pil = std::make_shared<Automatico>();
            pil->quota = 1500, pil->prua = 0.4, pil->velocita = 0.9 * sc.storia.vmax_kmh / 3.6, pil->tieni_rollio = c == "vira", pil->rollio = 0.85;
            ogni_ = [pil, spara](Scena& z) {
                auto& x = z.corpi[0];
                x.comandi = pil->comanda(x);
                if (!spara) return;
                for (auto& m : x.armi) if (m.mobile) m.colpi = m.dentro = 0;                       // finite le cartucce, resta quello
                for (auto& f : x.moschetti) if (f.colpi < 2 * f.caricatore) f.colpi += 2 * f.caricatore;
                const double g = 2.5 + 0.25 * std::sin(z.t * 0.4), su = 0.22 + 0.10 * std::sin(z.t * 0.27);
                x.in_piedi = true, x.comandi.mira = {std::cos(su) * std::cos(g), std::cos(su) * std::sin(g), std::sin(su)}, x.comandi.fuoco_dietro = z.t > 4;
            };
            s.gira(c == "vira" ? 5 : 1, ogni_);
            giro_ = 0.4;
        } else {
            std::string casa;
            for (int a = 0; a < AEREI_IN_VOLO; ++a) if (f_.che == file_di(a)) casa = Ordine::scrivi(Compito::campo, a, 0, 0, true, 1).casa;
            const Spiazzo dove = prato(s, e_italiana(sc.nazione), 0, 0, casa);
            giro_ = dove.prua;
            s.z.metti(std::move(v), dove.p, 0, 0);
            auto& q = s.z.corpi[0];
            posa_a_terra(q, dove.p, dove.prua), q.spegni_e_raffredda();
            if (!moto) q.senza_equipaggio();
            if (moto) q.per_ogni_motore([&] { q.motore.giri = 0.35 * q.motore.giri0, q.motore.calore = 0.4; });
            if (moto) q.comandi.contatto = true, q.comandi.manetta = 0.25, q.tacchi = true, ogni_ = [](Scena& z) { auto& x = z.corpi[0]; x.comandi.beccheggio = 1, x.comandi.manetta = 0.22 + 0.45 * liscio(5, 8, std::fmod(z.t, 16)) * liscio(14, 11, std::fmod(z.t, 16)); };
            s.gira(moto ? 2 : 0.6, ogni_);
            if (nudo) for (auto& p : q.parti) if (p.tipo != Tipo::corpo) p.tela = 0;
        }
        centro_ = s.z.corpi[0].in_mondo(mira_);
    };
}

void Veduta::mezzo() {
    const bool vivo = f_.come == "servizio", carico = f_.come != "truppa";
    girevole_ = true, raggio_ = 9.0, alza_ = 0.30, az_ = -0.85, suona_ = vivo;
    prepara_ = [=, this](Set& s) {
        const Mezzo quello = mezzo_di(f_.che, carico && f_.che == "fiat_18bl");
        const Spiazzo dove = prato(s, e_italiana(quello.scheda().nazione), -150, 110);
        const V3 O = dove.p;
        giro_ = dove.prua;
        const int k = s.z.metti_mezzo(quello, O, dove.prua);
        if (vivo || f_.come == "truppa") s.z.equipaggia(k);
        const auto& m = s.z.mezzi[0];
        raggio_ = m.scheda().fisso ? 6.2 : 7.8;
        if (vivo && m.art.c_e) ogni_ = [](Scena& z) {
            auto& q = z.mezzi[0];
            q.punta(q.q.ruota(unita(V3{0.75, -0.55 + 0.5 * std::sin(0.11 * z.t), 0.75})));
            V3 b, d;
            if (z.t > 3) q.spara(z.amb, z.botti, b, d);
        };
        s.gira(2.0, ogni_), centro_ = O + V3{0, 0, m.scheda().fisso ? 0.95 : 1.15};
    };
    if (vivo) dura_ = 90;              // le cassette non sono senza fondo
}

void Veduta::uomo() {
    static const std::map<std::string, Divisa> D{{"fante_it", Divisa::fante_it}, {"borghese", Divisa::borghese}, {"marinaio_au", Divisa::marinaio_au}, {"artigliere_it", Divisa::artigliere_it}, {"autiere_it", Divisa::autiere_it}, {"pilota_it", Divisa::pilota_it}, {"fante_au", Divisa::fante_au}, {"artigliere_au", Divisa::artigliere_au}, {"pilota_au", Divisa::pilota_au}};
    if (!D.contains(f_.che)) throw std::runtime_error("uomo: non conosco la divisa «" + f_.che + "»");
    const Divisa d = D.at(f_.che);
    if (f_.come == "marcia") {
        girevole_ = true, raggio_ = 6.2, alza_ = 0.16, az_ = -0.75, ruota_ = 0.08, dura_ = 200;
        prepara_ = [=](Set& s) {
            const V3 O{0, -2600, 0};
            s.z.strade.push_back({O + V3{-300, 0, 0}, O + V3{900, 0, 0}, 2.8});
            s.z.schiera(d, 10, O + V3{14, 0, 0}, O + V3{700, 0, 0}, 3), s.gira(4);
        };
        return;
    }
    girevole_ = true, raggio_ = f_.come == "volto" ? 1.35 : 3.3, alza_ = f_.come == "volto" ? 0.10 : 0.14, az_ = f_.come == "zaino" ? 2.2 : -0.75, ruota_ = 0.22;
    prepara_ = [=, this](Set& s) {
        const Spiazzo dove = prato(s, d == Divisa::fante_it || d == Divisa::artigliere_it || d == Divisa::autiere_it || d == Divisa::pilota_it, -40, 120);
        const V3 O = dove.p;
        giro_ = dove.prua;
        Uomo u(d, 5);
        if (d == Divisa::autiere_it || d == Divisa::pilota_it || d == Divisa::pilota_au) u.elmetto = false;
        u.occhiali_su = f_.come == "volto", u.zaino = f_.come == "zaino", u.ha_fucile = f_.come == "zaino" || f_.come == "fucile" || u.ha_fucile;
        s.z.metti_uomo(u, O, dove.prua), s.gira(0.8), centro_ = O + V3{0, 0, f_.come == "volto" ? 1.52 : 0.90};
    };
}

void Veduta::pallone() {
    const bool nostro = f_.che == "avorio";
    if (!nostro && f_.che != "drachen") throw std::runtime_error("pallone: «drachen» o «avorio»");
    const std::string c = f_.come;
    girevole_ = c != "vela" && c != "fuoco" && c != "razzi", ruota_ = c == "cesta" ? 0.05 : 0.06, alza_ = c == "terra" ? 0.12 : 0.06, az_ = c == "cesta" ? -0.6 : nostro ? 0.9 : 1.75, raggio_ = c == "cesta" ? 4.6 : nostro ? 40 : 48;
    if (c == "fuoco" || c == "vela") dura_ = 30;
    if (c == "razzi") dura_ = 24;
    prepara_ = [=, this](Set& s) {
        s.z.tempo_che_fa(Meteo::sereno()), s.z.meteo.vento = {-4, 1.5, 0};
        const V3 O{0, -2600, 0};
        s.z.metti_pallone(Pallone::alza_a(nostro ? Pallone::Tipo::avorio : Pallone::Tipo::drachen, nostro, O, c == "terra" ? 60 : 420, 3)), s.gira(1.0);
        if (c == "fuoco" || c == "vela") ogni_ = [](Scena& z) { if (z.t > 3 && z.palloni[0].fuoco <= 0 && !z.palloni[0].giu) z.palloni[0].fuoco = 0.05; };
        if (c == "razzi") {            // lo SPAD arriva in picchiata, i razzi partono sgranati a centocinquanta metri
            const V3 p = s.z.palloni[0].pos, da = p + V3{-430, 40, 215};
            const Scheda sc = Scheda::carica(KOTS_DATI "/aerei/spad7.toml");
            Velivolo v = Velivolo::costruisci(sc, 3);
            v.arma_razzi(sc.razzi.quanti);
            for (int i = 0; i < 6; ++i) s.z.caso.uniforme();          // una salva che accende: le altre volte passano e basta
            s.z.metti(std::move(v), da, std::atan2(p.y - da.y, p.x - da.x), 50, -0.45);
            auto pil = std::make_shared<Automatico>();
            pil->quota = p.z + 260, pil->velocita = 55, pil->prua = std::atan2(p.y - da.y, p.x - da.x);
            ogni_ = [pil](Scena& z) {
                auto& x = z.corpi[0];
                const V3 q = z.palloni[0].pos;
                const double manca = norma(q - x.pos);
                if (z.palloni[0].fuoco > 0 || !x.razzi_su() || manca < 60) { x.comandi = pil->comanda(x); return; }
                x.comandi = pil->mitraglia(x, q + V3{0, 0, 1.5}, 330), x.comandi.fuoco = false, x.comandi.bombe = manca < 235;
            };
        }
        const auto& b = s.z.palloni[0];
        centro_ = c == "cesta" ? b.cesta() + V3{0, 0, 0.5} : b.pos + V3{0, 0, -4};
    };
    if (c == "terra") camera_ = nullptr, raggio_ = 26;
    if (!girevole_) camera_ = [c](Set& s, V3& da, V3& a) {
        const auto& b = s.z.palloni[0];
        const V3 av{std::cos(b.prua), std::sin(b.prua), 0}, si{-av.y, av.x, 0};
        if (c == "razzi") { da = b.pos + V3{52, -84, -4}, a = b.pos + V3{-34, 0, 17}; return; }
        if (c == "vela" && b.dove != Pallone::Uomo_::cesta) da = b.up + unita(vett(V3{b.pos.x - b.up.x, b.pos.y - b.up.y, 0} + av * 0.1, {0, 0, 1})) * 17 + V3{0, 0, 3}, a = b.up + V3{0, 0, 3.6};      // di traverso al fuoco: il pallone resta fuori dal quadro
        else da = b.pos + av * 16 - si * 40 + V3{0, 0, 2}, a = b.pos + V3{0, 0, -4};
    };
}

void Veduta::ponte() {
    const bool nostro = f_.che == "nostro", colpito = f_.come == "colpito", fanti = f_.come == "fanti";
    girevole_ = true, raggio_ = 27, alza_ = 0.30, az_ = -0.8, ruota_ = 0.05, dura_ = colpito ? 22 : 60;
    prepara_ = [=, this](Set& s) {
        const Ordine o = Ordine::scrivi(Compito::ponte, nostro ? 3 : 2, 0, 0, false, 1);     // dov'è il Piave, e largo quanto basta
        s.z.ambienta(Teatro::piave()), s.z.tempo_che_fa(Meteo::sereno());
        const V3 A = o.meta, B = o.meta_b, d = unita(V3{B.x - A.x, B.y - A.y, 0});
        s.z.metti_ponte(Ponte::getta(A, B, nostro));
        if (fanti) {
            Convoglio c;
            c.via = {A - d * 160, A, B, B + d * 160}, c.nostra = nostro, c.fanti = true, c.a_chi = 1, c.carri = 10, c.parte = s.z.ora() - 210 / 1.25 / 3600;
            s.z.guerra({}, {c});
        } else s.z.schiera(nostro ? Divisa::fante_it : Divisa::fante_au, 14, A + d * 24, B, 5);
        giro_ = std::atan2(d.y, d.x);
        s.gira(2.0), centro_ = s.z.ponti[0].centro(4) + V3{0, 0, 0.8};
        auto fatto = std::make_shared<bool>(false);
        if (colpito) ogni_ = [fatto](Scena& z) { if (!*fatto && z.t > 6) *fatto = true, z.granata(z.ponti[0].centro(5) + V3{0.8, 1.0, 0.1}, 4.2); };
    };
}

// Un sommergibile italiano al largo di Parenzo. come: emerso, scende, sotto (l'ombra, visto dall'alto), vinto (la gente in coperta, la nafta)
void Veduta::mare() {
    const bool sotto = f_.come == "sotto", vinto = f_.come == "vinto";
    girevole_ = true, raggio_ = sotto ? 150 : 50, alza_ = sotto ? 1.0 : 0.16, az_ = sotto ? -1.1 : -1.38, ruota_ = 0.02, dura_ = f_.come == "scende" ? 48 : 120;
    prepara_ = [=, this](Set& s) {
        s.z.ambienta(Teatro::piave()), s.z.tempo_che_fa(Meteo::sereno());
        Sommergibile q = Sommergibile::in_agguato(Teatro::piave().da_geo(45.290, 13.380), 0.4, true, "F 14", 7);
        using Fa = Sommergibile::Fa;
        if (sotto) q.fa = Fa::sotto, q.giu = 11.5, q.velocita = 1.8;
        else if (f_.come == "scende") q.fa = Fa::scende, q.da = 8;
        else if (vinto) {
            q.fa = Fa::vinto, q.da = 40, q.velocita = 0, q.falla = 0.35, q.imbarca = 0.2, q.perde = 0.7, q.tempo = 200;
            for (int i = 0; i < 9; ++i) q.scia.push_back({q.pos - V3{std::cos(0.4), std::sin(0.4), 0} * (20.0 * (8 - i)), 200.0 - (8 - i) * 11, 5});
        }
        s.z.sommergibili.push_back(q), s.gira(1.0), giro_ = 0.4, centro_ = q.pos + V3{0, 0, sotto ? 0.0 : 1.6};
    };
}
void Veduta::nido() {
    const bool nostro = f_.che == "nostro";
    girevole_ = true, raggio_ = 4.9, alza_ = 0.34, az_ = -0.9, ruota_ = 0.08;
    prepara_ = [=, this](Set& s) {
        const V3 O = prato(s, nostro, 60, 40).p;
        s.z.metti_nido(O, nostro, -0.9, 5), s.gira(1.0), centro_ = O + V3{0, 0, 0.6};
    };
}

namespace {
// Un pezzo chiamato per nome, da solo in come: 906, 911, 149, m5, dieci, quindici
int pezzo_detto(const std::string& come) {
    static constexpr const char* N[]{"906", "911", "149", "m5", "dieci", "quindici"};
    for (int i = 0; i < 6; ++i) if (come.find(N[i]) != std::string::npos) return i;
    return -1;
}
// Il gruppo più in ordine di quel tipo, il giorno del Solstizio. come: reti, finta (fra le batterie), arde
Retrovia& scegli_retrovia(Scena& z, const std::string& che, const std::string& come) {
    static const char* const TIPI[]{"batteria", "accampamento", "deposito", "parco", "treno", "ospedale", "colonna", "autocarri", "tradotta", "fanteria", "assalto", "ciclisti", "portaordini", "motomitragliatrici"};
    const auto parole = che.find(' ');
    const std::string tipo = che.substr(0, parole), chi = parole == std::string::npos ? "loro" : che.substr(parole + 1);
    int t = 0;
    while (t < 14 && tipo != TIPI[t]) ++t;
    if (t == 14) throw std::runtime_error("retro: non conosco «" + tipo + "»");
    const int g = giorno_di(1918, 6, 21);
    z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno()), z.popola(g);
    const bool reti = come.find("reti") != std::string::npos, finta = come.find("finta") != std::string::npos;
    if (t > 5) {                       // chi è in marcia: un rettifilo fuori dai paesi
        const auto& te = Teatro::piave();
        const auto& linee = t == 8 ? te.ferrovie : te.strade;
        for (const auto& s : linee)
            for (std::size_t i = 0; i + 1 < s.n.size(); ++i) {
                const V3 a{s.n[i].x, s.n[i].y, 0}, b{s.n[i + 1].x, s.n[i + 1].y, 0};
                const double d = te.dal_fronte(a.x, a.y);
                if (norma(b - a) < 420 || (d > 0) != (chi == "nostra") || std::abs(d) < 4000 || te.qui((a.x + b.x) / 2, (a.y + b.y) / 2).paese_d < 1.6) continue;
                Convoglio c;
                c.via = {a, b}, c.nostra = chi == "nostra", c.treno = t == 8, c.motori = t == 7, c.vel = c.treno ? 7.5 : c.motori ? 3.2 : 1.25, c.carri = c.treno ? 9 : t == 10 ? 8 : 6;
                c.fanti = t > 8, c.sparsi = t == 10;
                if (c.sparsi) c.vel = 1;
                if (t > 10) c.sella = t == 11 ? Sella::bici : t == 12 ? Sella::moto : Sella::mitraglia, c.vel = t == 11 ? 3.9 : t == 12 ? 9.5 : 6.5, c.carri = t == 11 ? 3 : t == 12 ? 1 : 3;
                c.parte = z.ora() - norma(b - a) * 0.6 / c.vel / 3600;
                z.retrovie.clear(), z.guerra({}, {c});
                Retrovia& r = z.retrovie.back();
                if (c.sparsi) { r.p = (a + b) * 0.5, r.monta(te, z.campagna); return r; }
                r.p = a + unita(b - a) * (0.6 * norma(b - a) - r.raggio), r.prua = std::atan2(b.y - a.y, b.x - a.x);
                r.monta(te, z.campagna);
                return r;
            }
        throw std::runtime_error("retro: nessuna strada per «" + che + "»");
    }
    Retrovia* meglio = nullptr;
    int visti = 0;
    for (auto& r : z.retrovie) {
        if (static_cast<int>(r.tipo) != t || r.nostra != (chi == "nostra") || r.finta != finta || (t == 0 && r.coperta != reti)) continue;
        if (const int p = pezzo_detto(come); t == 0 && p >= 0 && static_cast<int>(pezzo_di(r.nostra, r.quanti, r.seme)) != p) continue;
        bool asciutto = true;          // lontano da mare e fiumi: mezza lastra d'acqua non insegna niente
        for (int k = 0; k < 16; ++k) {
            const Terreno q = Teatro::piave().terreno(r.p.x + 1000 * std::cos(k * PI / 8), r.p.y + 1000 * std::sin(k * PI / 8));
            asciutto &= q != Terreno::acqua && q != Terreno::ghiaia && q != Terreno::trincee;
        }
        if (!asciutto && t != 4) continue;
        r.monta(Teatro::piave(), z.campagna);
        if (!meglio || r.cose.size() > meglio->cose.size()) meglio = &r;
        if (++visti == 8) break;
    }
    if (!meglio) throw std::runtime_error("retro: nessun gruppo come «" + che + "»");
    return *meglio;
}
}  // namespace

void Veduta::retro() {                 // che: batteria, accampamento, deposito, parco o treno, e di chi (nostra, loro); come: reti, finta, arde, alto
    const bool alto = f_.come.find("alto") != std::string::npos, arde = f_.come.find("arde") != std::string::npos;
    girevole_ = true, ruota_ = alto ? 0.02 : 0.05, alza_ = alto ? 1.15 : 0.34, az_ = -0.7, dura_ = arde ? 40 : 0;
    prepara_ = [=, this](Set& s) {
        const Retrovia& r = scegli_retrovia(s.z, f_.che, f_.come);
        centro_ = r.p + V3{0, 0, 1.0}, raggio_ = alto ? 190 : r.marcia.sparsi ? 60 : r.tipo == Retro::convoglio ? (f_.come.find("vicino") != std::string::npos ? 7.0 : 22.0) : std::clamp(r.raggio * 0.85, 26.0, 60.0), giro_ = r.prua;
        const auto ha = [&](const char* q) { return f_.come.find(q) != std::string::npos; };
        if (r.marcia.fanti) {
            const bool vicino = ha("vicino");
            if (vicino) raggio_ = r.marcia.sparsi ? 14 : r.marcia.sella == Sella::bici ? 5.0 : r.marcia.sella == Sella::piedi ? 4.2 : 4.0;
            else if (r.marcia.sella != Sella::piedi) raggio_ = r.marcia.sella == Sella::bici ? 14 : r.marcia.sella == Sella::moto ? 8 : 20;
            if (ha("paura") && !vicino) raggio_ = 26, alza_ = 1.15;      // da sopra i pioppi del viale: di fianco si finisce dentro una chioma
            auto fatto = std::make_shared<bool>(!ha("paura"));
            ogni_ = [this, fatto, vicino](Scena& z) {
                const Retrovia& q = z.retrovie.back();
                const Cosa& k = q.cose[q.marcia.sparsi ? 1 : std::min<std::size_t>(q.cose.size() - 1, vicino ? 0 : 2)];
                centro_ = k.pos + V3{0, 0, 0.8}, giro_ = k.prua;
                if (!*fatto && z.t > 2) *fatto = true, z.granata(k.pos + k.fianco() * 16.0 - k.asse() * 6.0, 4.2);
            };
        }
        if (const Arredo di = ha("cavalli") ? Arredo::filare : ha("cucina") ? Arredo::cucina : ha("muli") ? Arredo::soma : Arredo::telo; di != Arredo::telo) {      // un particolare, da vicino
            const auto c = std::find_if(r.cose.begin(), r.cose.end(), [&](const Cosa& k) { return k.tipo == di; });
            if (c == r.cose.end()) throw std::runtime_error("retro: «" + f_.che + "» non ha niente che si chiami «" + f_.come + "»");
            centro_ = c->pos + V3{0, 0, 0.8}, raggio_ = di == Arredo::filare ? 6.5 : di == Arredo::soma ? 5.0 : 3.6, giro_ = c->prua;
            if (di == Arredo::soma)            // sono in marcia: le si segue
                ogni_ = [this](Scena& z) { for (const auto& k : z.retrovie.back().cose) if (k.tipo == Arredo::soma) { centro_ = k.pos - k.asse() * 2.0 + V3{0, 0, 0.8}, giro_ = k.prua; return; } };
            if (ha("paura")) {
                auto fatto = std::make_shared<bool>(false);
                const V3 q = c->pos + c->fianco() * 24.0;
                raggio_ = 9, ogni_ = [fatto, q](Scena& z) { if (!*fatto && z.t > 2) *fatto = true, z.granata(q, 0.6, 1.0); };
            }
        }
        if (pezzo_detto(f_.come) >= 0) {
            const auto c = std::find_if(r.cose.begin(), r.cose.end(), [](const Cosa& k) { return k.tipo == Arredo::piazzola; });
            centro_ = c->pos + V3{0, 0, 0.9}, raggio_ = c->pezzo == Pezzo::c149_35 ? 8.2 : 4.6, giro_ = c->prua, alza_ = 0.30;
            if (ha("spara")) {
                const std::size_t i = static_cast<std::size_t>(c - r.cose.begin());
                Retrovia* const g = &s.z.retrovie[static_cast<std::size_t>(&r - s.z.retrovie.data())];
                auto prossimo = std::make_shared<double>(1.5);
                ogni_ = [g, i, prossimo](Scena& z) {
                    if (z.t < *prossimo) return;
                    Cosa& k = g->cose[i];
                    *prossimo = z.t + 9, k.rinculo = 1;
                    z.botti.push_back({z.t, k.volata(), bocca_di(k.pezzo).pesante ? 2.2 : 0.6, static_cast<std::uint64_t>(z.t * 60), true, k.dove_spara()});
                };
            }
        }
        if (arde) {                    // la catasta più vicina al centro
            const Cosa* c = nullptr;
            for (const auto& k : r.cose) if (k.tipo == Arredo::mucchio && (!c || norma(k.pos - r.p) < norma(c->pos - r.p))) c = &k;
            if (!c) throw std::runtime_error("retro: «" + f_.che + "» non ha munizioni che ardono");
            const V3 q = c->pos + V3{0.4, 0.3, 0.6};
            auto fatto = std::make_shared<bool>(false);
            raggio_ = 150, alza_ = 0.22;
            ogni_ = [fatto, q](Scena& z) { if (!*fatto && z.t > 4) *fatto = true, z.granata(q, 5.5, 6.0); };
        }
    };
}

void Veduta::lastra() {                // che: come per retro; come: ingrandimento (e «reti», «finta»). La stampa a contatto, ferma, di quel gruppo da 2.200 m
    const auto n = numeri(f_.come);
    const double volte = n.empty() ? 1 : std::clamp(n[0], 1.0, 12.0);
    auto s = std::make_shared<Set>(7);
    const Retrovia& r = scegli_retrovia(s->z, f_.che, f_.come);
    Lastra l;
    l.p = r.p + V3{volte > 1 ? 0.0 : 160.0, volte > 1 ? 0.0 : -90.0, 2200}, l.prua = r.prua, l.asse = Quat::asse({0, 0, 1}, r.prua), l.focale = 0.25;
    piatta_ = [this, s, l, volte](Tela& t) {
        const Tavolozza pal = Tavolozza::piave();
        const int w = t.larghezza(), h = t.altezza();
        Occhio o = occhio_di(l, w);
        o.f *= volte * std::max(1.0, h / (w * l.corto / l.lungo)) * lente_, o.cx = w / 2.0 + (0.5 - px_) * w, o.cy = h / 2.0 + (0.5 - py_) * h;
        Pittore p(t, pal);
        s->foto(p, o, sole_);
        Toni toni;
        stampa(t, pal, l, o.f / (l.focale * 1000), 11, toni);
    };
}

void Veduta::campo() {                 // che: il nome del campo; come: linea, tende, hangar, manica, alto, colpito, dopo
    prepara_ = [this](Set& s) {
        s.z.ambienta(Teatro::piave()), s.z.tempo_che_fa(Meteo::sereno());
        const Base* b = nullptr;
        for (const auto& q : s.z.basi) if (q.campo->nome == f_.che) b = &q;
        if (!b) throw std::runtime_error("campo: non conosco «" + f_.che + "»");
        for (int i = 0; i < 4; ++i) {  // qualche aereo davanti alle tende
            const bool due = b->campo->nome == "S. Luca" ? i % 2 : i == 3, tre = b->campo->nome == "Padova";
            if (tre && i % 2) continue;      // un Caproni prende il posto di due
            Velivolo v = Velivolo::costruisci(leggi(file_di(tre ? 4 : due ? (b->campo->nostro ? 2 : 3) : (b->campo->nostro ? 0 : 1))), static_cast<std::uint64_t>(3 + i));
            v.senza_equipaggio();
            const int k = s.z.metti(std::move(v), {}, 0, 0);
            posa_a_terra(s.z.corpi[S(k)], b->linea(2 + i), b->campo->prua - PI / 2 + 0.03 * (i % 3 - 1)), s.z.corpi[S(k)].spegni_e_raffredda();
        }
        const std::string c = f_.come;
        const bool colpito = c == "colpito", dopo = c == "dopo";
        if (colpito || dopo) {         // le bombe della sera, o quello che se ne trova la mattina dopo
            const int g = giorno_di(1918, 7, 10);
            s.z.orologio = {g, 9, true};
            Orme o;
            std::vector<Cosa> tele_;
            for (const auto& q : b->cose) if (q.tipo == Arredo::hangar || q.tipo == Arredo::tenda) tele_.push_back(q);
            const V3 la = b->mondo(20, 176);
            std::sort(tele_.begin(), tele_.end(), [&](const Cosa& x, const Cosa& y) { return norma(x.pos - la) < norma(y.pos - la); });
            tele_.resize(std::min<std::size_t>(3, tele_.size()));
            int tele = 0;
            for (const auto& q : tele_) {
                ++tele;
                if (colpito) { s.z.granata(V3{q.pos.x, q.pos.y, 0.3}, tele == 1 ? 25 : 12); continue; }
                Orma r;
                r.che = Orma::Che::arredo, r.giorno = g - 1, r.ora = 18, r.p = q.pos, r.r = 0.95, r.q = tele == 2 ? 0.2 : 0.9, r.n = static_cast<int>(q.tipo), o.tutti.push_back(r);
            }
            for (int i = 0; i < 9; ++i) {
                const V3 q = b->mondo(-60 + 31 * i, 150 + 23 * ((i * 5) % 4) - 40);
                if (colpito && i < 4) s.z.granata(V3{q.x, q.y, 0.1}, 5.5);
                Orma r;
                r.che = i % 4 == 3 ? Orma::Che::rogo : Orma::Che::buca, r.giorno = g, r.ora = 7.5, r.p = q, r.r = i % 4 == 3 ? 5 : raggio_buca(5.5);
                if (dopo) o.tutti.push_back(r);
            }
            if (dopo) o.stendi(s.z);
        }
        s.gira(colpito ? 25 : 0.8);
        V3 da = b->mondo(-190, 118) + V3{0, 0, 4.5}, a = b->mondo(0, 172) + V3{0, 0, 2.0};
        if (colpito || dopo) da = b->mondo(-62, 96) + V3{0, 0, 17}, a = b->mondo(20, 178) + V3{0, 0, 2};
        if (c == "tende") da = b->mondo(-40, 128) + V3{0, 0, 2.2}, a = b->mondo(30, 182) + V3{0, 0, 3.0};
        if (c == "hangar") da = b->mondo(b->u(b->cose[0].pos) - 24, b->v(b->cose[0].pos) - 34) + V3{0, 0, 2.4}, a = b->cose[0].pos + V3{0, 0, 3};
        if (c == "T") da = b->t() + V3{-17, -13, 9}, a = b->t();
        if (c == "manica") da = b->mondo(255, 128) + V3{0, 0, 2.6}, a = b->mondo(270, 150) + V3{0, 0, 4.0};
        if (c == "alto") da = b->mondo(-420, -260) + V3{0, 0, 220}, a = b->mondo(0, 60);
        const V3 r = da - a;
        centro_ = a, raggio_ = norma(r), az_ = std::atan2(r.y, r.x), alza_ = std::asin(r.z / raggio_);
    };
    girevole_ = true, ruota_ = f_.come == "alto" ? 0.03 : 0.0;
}

void Veduta::luogo() {                 // che: latitudine e longitudine; come: quota, distanza, da che parte si guarda (gradi di bussola); volendo, il giorno (19180728) e l'ora solare; e di quanti gradi si guarda in su
    const auto n = numeri(f_.che), k = numeri(f_.come);
    if (n.size() < 2 || k.size() < 2) throw std::runtime_error("luogo: servono latitudine e longitudine, quota e distanza");
    girevole_ = true, ruota_ = 0.02, centro_ = Teatro::piave().da_geo(n[0], n[1]);
    raggio_ = std::hypot(k[0], k[1]), alza_ = std::atan2(k[0], k[1]), az_ = (90 - (k.size() > 2 ? k[2] : 0.0)) * PI / 180 + PI;
    if (k.size() > 3) {
        const int d = static_cast<int>(k[3]);
        const Meteo m = Clima::piave().alle(giorno_di(d / 10000, std::clamp(d / 100 % 100, 1, 12), std::clamp(d % 100, 1, 31)), k.size() > 4 ? k[4] : 12);
        col_cielo(m), ruota_ = 0, prepara_ = [m](Set& s) { s.z.orologio = {m.giorno, m.ora, true}, s.z.tempo_che_fa(m); };
        if (k.size() > 5) {            // il cielo: da lì, a quella quota, guardando in su di tanti gradi
            const double g = (90 - k[2]) * PI / 180, su = k[5] * PI / 180;
            const V3 da0 = centro_ + V3{0, 0, k[0]}, guarda{std::cos(su) * std::cos(g), std::cos(su) * std::sin(g), std::sin(su)};
            girevole_ = false, camera_ = [=](Set&, V3& da, V3& a) { da = da0, a = da0 + guarda * 1000; };
        }
        return;
    }
    prepara_ = [](Set&) {};
}

void Veduta::col_cielo(const Meteo& m) {
    sole_ = luce_di(m);
    if (m.buio() > 0.35) notturna_ = std::make_unique<Tavolozza>(colori_di(m));
}

// Quello che si lascia cadere. che: uomo, cesta, fogli, teli; come: vuoto, di giorno; notte, con la luna di quella sera
void Veduta::lancio() {
    const bool notte = f_.come == "notte";
    const std::string c = f_.che;
    const bool tubus = c == "tubus";      // in due, dall'UFAG
    if (!tubus && c != "uomo" && c != "cesta" && c != "fogli" && c != "teli") throw std::runtime_error("lancio: non conosco «" + c + "»");
    Meteo m = notte ? Clima::piave().alle(giorno_di(1918, 8, 21), 23.0) : Meteo::sereno();
    if (notte) m.nubi = 0.1, m.pioggia = 0;
    m.vento = {1.2, -0.8, 0};
    col_cielo(m);
    const V3 O = Ordine::scrivi(Compito::segnali, 2, 0, 0, false, 2, giorno_di(1918, 8, 21), 10).meta;      // un prato vero, di là
    if (c == "teli") {
        girevole_ = true, centro_ = O, raggio_ = 92, alza_ = 1.05, az_ = -1.1, ruota_ = 0.02;
        prepara_ = [=](Set& s) {
            s.z.orologio = {m.giorno, m.ora, true}, s.z.tempo_che_fa(m), s.z.sgombra(O - V3{30, 0, 0}, O + V3{30, 0, 0}, 30);
            static constexpr int DOVE[6]{0, 2, 4, 5, 6, 7};
            for (int i = 0; i < 6; ++i) {
                const V3 q = O + V3{9.0 * (DOVE[i] % 3 - 1), 9.0 * (DOVE[i] / 3 - 1), 0}, a = (i % 2 ? V3{1, 0, 0} : V3{0, 1, 0}) * 2.6;
                s.z.teli.push_back({q - a, q + a, 0.75});
            }
        };
        return;
    }
    const double alto = c == "fogli" ? 420 : c == "cesta" ? 62 : tubus ? 215 : 175;
    dura_ = tubus ? 46 : c == "uomo" ? 38 : c == "cesta" ? 24 : 26;
    prepara_ = [=, this](Set& s) {
        s.z.orologio = {m.giorno, m.ora, true}, s.z.tempo_che_fa(m), s.z.sgombra(O - V3{40, 0, 0}, O + V3{160, 0, 0}, 40);
        if (c == "cesta") s.z.lumi.push_back({O + V3{64, 9, 0.35}, 0.5, 0, 1e18, 1});
        const Scheda sc = leggi(tubus ? "ufag_c1" : "saml_s2");
        s.z.metti(Velivolo::costruisci(sc, 3), O + V3{-34, 0, alto}, 0, 34);
        if (c == "uomo") s.z.corpi[0].osservatore.presente = false;
        auto pil = std::make_shared<Automatico>();
        pil->quota = alto + 6, pil->prua = 0, pil->velocita = 34;
        auto quanti = std::make_shared<int>(0);
        ogni_ = [=](Scena& z) {
            auto& v = z.corpi[0];
            if (v.pilota.presente) v.comandi = pil->comanda(v);
            if (tubus) {
                if (*quanti < 2 && z.t > 1.0 + 1.5 * *quanti) salta(z, v, 1 - *quanti), ++*quanti;
            } else if (c == "fogli") {
                if (*quanti < 4 && z.t > 1.0 + 0.9 * *quanti) {
                    Manifestini q;
                    q.p = v.pos + V3{0, 0, -1.2}, q.seme = 11 + static_cast<std::uint64_t>(*quanti), z.fogli.push_back(q), ++*quanti;
                }
            } else if (*quanti < 1 && z.t > 1.0) {
                Lancio q;
                q.che = c == "uomo" ? Lancio::Che::uomo : Lancio::Che::cesta;
                q.p = v.in_mondo({sc.fusoliera.x_osservatore - 0.2, 0, -1.2}), q.v = v.vel + V3{0, 0, -1.5}, q.prua = 0, q.seme = 5, z.lanci.push_back(q), ++*quanti;
            }
        };
    };
    camera_ = [=](Set& s, V3& da, V3& a) {             // prima l'aereo, poi quello che è caduto
        const V3 v = s.z.corpi[0].pos;
        if (c == "fogli") {
            V3 q = v + V3{-4, 0, -1};
            if (!s.z.fogli.empty()) { const V3 g = s.z.fogli.back().p; q = v + (g - v) * liscio(4.5, 7.5, s.z.t); }
            a = q, da = q + V3{-26, -20, 7 + 5 * liscio(4, 9, s.z.t)};
            return;
        }
        if (s.z.lanci.empty()) { a = v + V3{0, 0, -1.5}, da = v + V3{-5, -15, 0.5}; return; }
        const auto& l = s.z.lanci[0];
        const double k = liscio(0.3, 3.5, l.eta), z = std::max(1.5, l.p.z + 1.5);
        a = V3{l.p.x, l.p.y, l.p.z + 0.4 + 2.2 * k}, da = V3{l.p.x - 5 - 2 * k, l.p.y - 13 + 3 * k, z + 1.2 * k};
    };
}

// Un proiettore che cerca e trova. che: di chi (loro, nostro)
void Veduta::faro() {
    const bool nostro = f_.che == "nostro";
    if (!nostro && f_.che != "loro") throw std::runtime_error("faro: «loro» o «nostro»");
    Meteo m = Clima::piave().alle(giorno_di(1918, 8, 13), 23.0);
    m.nubi = std::min(m.nubi, 0.15), m.pioggia = 0, m.vento = {1, 0, 0};
    col_cielo(m), dura_ = 70, focale_ = 0.62;
    const V3 O{0, -2600, 0};
    prepara_ = [=, this](Set& s) {
        s.z.orologio = {m.giorno, m.ora, true}, s.z.tempo_che_fa(m);
        for (int i = 0; i < 3; ++i) {
            Faro q;
            q.pos = O + V3{240.0 * i, 60.0 * (i % 2), 0}, q.nostro = nostro, q.seme = 31 + static_cast<std::uint64_t>(i), s.z.fari.push_back(q);
        }
        const Scheda sc = leggi(nostro ? "brandenburg_c1_notte" : "saml_s2");
        s.z.metti(Velivolo::costruisci(sc, 3), O + V3{-500, 900, 850}, -0.5, 36);
        auto pil = std::make_shared<Automatico>();
        pil->quota = 850, pil->prua = -0.5, pil->velocita = 36;
        ogni_ = [pil](Scena& z) { z.corpi[0].comandi = pil->comanda(z.corpi[0]); };
        s.gira(14, ogni_);
    };
    camera_ = [=](Set&, V3& da, V3& a) { da = O + V3{-330, -520, 3.0}, a = O + V3{230, 160, 330}; };
}

void Veduta::scoppio() {               // che: uno o più fra nero, ekrasit, bianco, rosso
    std::vector<Scoppio> vari;
    auto aggiungi = [&](const char* nome, Proietto p, Carica c, double kg, bool rosso) { if (f_.che.find(nome) != std::string::npos) { Scoppio q; q.tipo = p, q.carica = c, q.kg = kg, q.rosso = rosso, vari.push_back(q); } };
    aggiungi("bianco", Proietto::shrapnel, Carica::nera, AUSTRIACA.nera, false), aggiungi("ammonal", Proietto::granata, Carica::ammonal, 0.45, false);
    aggiungi("nero", Proietto::granata, Carica::tritolo, 0.45, false), aggiungi("ekrasit", Proietto::granata, Carica::ekrasit, 0.45, false), aggiungi("rosso", Proietto::granata, Carica::tritolo, 0.45, true);
    if (vari.empty()) throw std::runtime_error("scoppio: non conosco «" + f_.che + "»");
    dura_ = 26, sole_ = {-0.45, -0.72, 0.55};
    const double largo = 15.0 * static_cast<double>(vari.size() - 1);
    prepara_ = [=, this](Set& s) {
        s.z.tempo_che_fa(Meteo::sereno());
        auto fatti = std::make_shared<std::size_t>(0);
        auto giro = std::make_shared<std::uint64_t>(static_cast<std::uint64_t>(std::lround(fermo_ * 1000)) + 7);
        fermo_ += 1;
        ogni_ = [=](Scena& z) { (void)z; };
        camera_ = [=, this](Set& q, V3& da, V3& a) {
            if (*fatti < vari.size() && t_ > 0.8 + 1.1 * static_cast<double>(*fatti)) {
                Scoppio b = vari[*fatti];
                b.t = q.z.t, b.p = {0, 2600 + largo / 2 - 15.0 * static_cast<double>(*fatti), 2000}, b.v = {180, 30, 60}, b.seme = *giro * 131 + *fatti * 17 + 5, ++*fatti;
                q.fumi.scoppio(b, q.z.meteo);
            }
            da = {-46 - 0.8 * largo, 2600, 1996}, a = {0, 2600, 2003 + 0.25 * t_};
        };
    };
}

void Veduta::danno() {
    const Scheda sc = leggi(f_.che);
    const std::string c = f_.come;
    girevole_ = true, raggio_ = 0.98 * sc.superiore.semiapertura + 5.2, alza_ = 0.26, az_ = -2.2, ruota_ = 0.10, suona_ = true;
    dura_ = c == "tiranti" ? 13 : c == "fuoco" ? 20 : c == "vite" ? 26 : c == "picchiata" ? 20 : c == "pancia" ? 24 : c == "olio" ? 60 : c == "acqua" ? 60 : c == "centine" ? 22 : c == "cerchio" ? 24 : 40;
    if (c == "olio" || c == "fori" || c == "acqua") raggio_ *= 0.58;
    if (c == "centine") raggio_ *= 0.66, az_ = 2.5, alza_ = 0.85, ruota_ = 0.03;      // dall'alto: è l'ala di sopra che si apre
    if (c == "cerchio") raggio_ *= 0.62, az_ = 2.3, alza_ = 0.62, ruota_ = 0.03;
    if ((c == "olio" || c == "acqua") && !sc.motore.rotativo) az_ = -0.85, alza_ = 0.34;      // i motori in linea si guardano da davanti: da dietro l'ala li nasconde
    Acrobazia figura = Acrobazia::nessuna;
    Gesto gesto = Gesto::nessuno;
    for (int k = 1; k < FIGURE; ++k) if (c == nome_di(static_cast<Acrobazia>(k)) && c != "vite") figura = static_cast<Acrobazia>(k);
    static constexpr std::pair<const char*, Gesto> SEGNI[]{{"dondola", Gesto::ali}, {"braccio", Gesto::braccio}, {"indica", Gesto::indica}, {"pugno", Gesto::pugno}, {"saluto", Gesto::saluto}, {"motore", Gesto::motore}, {"resa", Gesto::resa}};
    for (const auto& [n, g] : SEGNI) if (c == n) gesto = g;
    if (figura != Acrobazia::nessuna) dura_ = 26;
    if (gesto != Gesto::nessuno) dura_ = 30, az_ = 1.9, alza_ = 0.20, ruota_ = 0.02, raggio_ *= gesto == Gesto::ali ? 1.0 : 0.42;
    prepara_ = [=, this](Set& s) {
        auto pil = std::make_shared<Automatico>();
        const double q0 = c == "vite" || c == "picchiata" || figura != Acrobazia::nessuna ? 2600 : 1800;
        pil->quota = q0;
        if (c == "pancia") s.z.metti(Velivolo::costruisci(sc, 3), {-150, -2620, 2.6}, 0, 28, 0.03);
        else s.z.metti(Velivolo::costruisci(sc, 3), {0, -2600, q0}, 0, c == "tiranti" ? 47 : figura != Acrobazia::nessuna ? 48 : 42);
        auto tieni = [pil](Scena& z) { z.corpi[0].comandi = pil->comanda(z.corpi[0]); };
        ogni_ = tieni;
        auto& v = s.z.corpi[0];
        auto da = std::make_shared<double>(1e9);
        if (c == "tiranti") {
            s.gira(1.0, ogni_);
            ogni_ = [=](Scena& z) {
                auto& x = z.corpi[0];
                if (z.t < 3.0) { x.comandi = pil->comanda(x); return; }
                if (*da > 1e8) { *da = z.t; for (auto& w : x.cavi) if (w.tipo == Fune::volo && w.lato < 0) w.integro = false; }
                if (z.corpi.size() == 1) x.comandi.beccheggio = std::min(1.0, x.comandi.beccheggio + 0.0008);
            };
        } else if (c == "fuoco") {
            s.gira(1.0, ogni_);
            v.serbatoi[0].buchi.push_back({0.3, 9e-5}), v.incendia(v.serbatoi[0].parte, 0.4);
        } else if (c == "olio") {
            s.gira(0.5, ogni_);
            for (auto& w : v.cavi) if (w.tipo == Fune::olio) w.integro = false;
            s.gira(18, ogni_);
        } else if (c == "acqua") {
            s.gira(0.5, ogni_);
            if (v.motore.acqua0 > 0) v.motore.perdita_acqua = 0.10;
            else v.motore.perdita_olio = 0.05;
        } else if (c == "fori") {
            s.gira(0.5, ogni_);
            Casuale u(11);
            for (int k = 0; k < 60; ++k) {
                const V3 m{u.uniforme(-2.5, 0.6), u.uniforme(-3.0, 1.2), u.uniforme(-0.3, 1.0)}, d = m + V3{-30, -7, 9};
                Colpo q;
                q.p = v.in_mondo(d), q.v = v.vel + v.q.ruota(unita(m - d)) * 640;
                v.colpisci(q, 45, s.z.amb);
            }
            for (auto& p : v.parti) p.fuoco = 0;
        } else if (c == "pancia") {
            std::vector<Velivolo> via;
            for (int i : {v.id.gamba[0], v.id.gamba[1], v.id.asse}) v.spezza(i, s.z.amb, via, "perso in combattimento");
            ogni_ = [pil](Scena& z) { z.corpi[0].comandi = pil->atterra(z.corpi[0], 0); };
        } else if (c == "vite") {
            s.gira(0.5, ogni_);
            ogni_ = [=](Scena& z) {
                auto& x = z.corpi[0];
                Comandi k = x.comandi;
                if (z.t < 14) k.manetta = 0.1, k.beccheggio = 1, k.imbardata = z.t > 3 ? 1.0 : 0.0, k.rollio = 0;      // su il muso finché si ferma, poi tutto piede
                else if (std::abs(x.w.x) > 0.8 && z.t < 22) k.beccheggio = -0.45, k.imbardata = -1, k.manetta = 0.1, k.rollio = 0;   // piede contrario, barra avanti
                else { x.comandi = pil->comanda(x); return; }
                x.comandi = k;
            };
        } else if (figura != Acrobazia::nessuna) {           // la stessa manovra che fanno gli avversari, con una buona mano
            s.gira(0.5, ogni_);
            auto m = std::make_shared<Manovra>();
            auto fatta = std::make_shared<bool>(false);
            ogni_ = [=](Scena& z) {
                auto& x = z.corpi[0];
                if (!*fatta && z.t > 3) *fatta = true, m->comincia(figura, x, 1, 0.95, 0);
                x.comandi = m->in_corso() ? m->passo(x, z.alto(x.pos), PASSO) : pil->comanda(x);
            };
        } else if (gesto != Gesto::nessuno) {
            v.nastri = gesto == Gesto::ali;
            s.gira(0.5, ogni_);
            ogni_ = [=](Scena& z) {
                auto& x = z.corpi[0];
                x.comandi = pil->comanda(x);
                if (z.t > 2 && !x.cenno.in_corso(x.tempo) && std::fmod(z.t, 6.0) < 0.1) x.cenno = {gesto, x.tempo, 4.0, x.q.ruota(unita(V3{0.80, 0.30, 0.50}))};
                if (gesto == Gesto::ali && x.cenno.in_corso(x.tempo)) x.comandi.rollio = std::clamp(0.4 * x.comandi.rollio + 0.75 * std::sin(2 * PI * 0.75 * (x.tempo - x.cenno.da)), -1.0, 1.0);
            };
        } else if (c == "centine") {            // giù finché non corre, poi tutta la barra alla pancia: le centine cedono, i longheroni no
            s.gira(0.5, ogni_);
            auto tira = std::make_shared<double>(-1);
            ogni_ = [=](Scena& z) {
                auto& x = z.corpi[0];
                const Assetto a = assetto_di(x.q);
                if (*tira < 0 && x.velocita > 246 / 3.6) *tira = z.t;
                if (*tira >= 0 && z.t > *tira + 1.6) { pil->quota = std::max(600.0, std::min(pil->quota, x.pos.z)), x.comandi = pil->comanda(x); return; }
                Comandi k = pil->comanda(x);
                k.manetta = 1, k.beccheggio = *tira >= 0 ? 1.0 : std::clamp((-0.45 - a.beccheggio) * 1.2 + x.w.y * 0.8, -0.6, 0.5), k.rollio = std::clamp(-a.rollio * 1.5 - x.w.x * 0.5, -1.0, 1.0), k.imbardata = 0;
                x.comandi = k;
            };
        } else if (c == "cerchio") {            // giù con l'arma di traverso: il vento fa leva sul cerchio di legno, e se lo porta via
            s.gira(0.5, ogni_);
            v.parti[S(std::max(0, v.id.cerchio))].cede = 0.35;       // già allentato dai voli di prima
            ogni_ = [=](Scena& z) {
                auto& x = z.corpi[0];
                const Assetto a = assetto_di(x.q);
                x.comandi = pil->comanda(x);
                if (x.parti[S(std::max(0, x.id.cerchio))].attiva && x.pos.z > 700) x.comandi.manetta = 1, x.comandi.beccheggio = std::clamp((-0.40 - a.beccheggio) * 1.4 + x.w.y * 0.8, -0.5, 0.4);
                else pil->quota = std::max(600.0, std::min(pil->quota, x.pos.z));
                x.comandi.mira = {0, 1, 0.1};
            };
        } else if (c == "picchiata") {
            s.gira(0.5, ogni_);
            ogni_ = [=](Scena& z) {
                auto& x = z.corpi[0];
                const Assetto a = assetto_di(x.q);
                Comandi k = x.comandi;
                k.manetta = 0.6, k.beccheggio = std::clamp((-1.25 - a.beccheggio) * 1.2 + x.w.y * 0.8, -0.6, 0.5), k.rollio = std::clamp(-a.rollio * 1.5 - x.w.x * 0.5, -1.0, 1.0), k.imbardata = 0;
                x.comandi = k;
            };
        } else throw std::runtime_error("danno: non conosco «" + c + "»");
        centro_ = v.pos;
    };
}

// ---------------------------------------------------------------- il tempo, la vista

void Veduta::avanza(double dt) {
    t_ += dt;
    if (volo_) return volo_->avanza(dt, Tasti{});
    if (!s_) return;
    if (f_.tipo == "scoppio") { V3 da, a; camera_(*s_, da, a); }      // è lei che dà fuoco alle micce, al loro tempo
    s_->gira(dt, ogni_);
    az_ += ruota_ * dt;
    if (f_.tipo == "aereo" || f_.tipo == "danno") {
        if (!s_->z.corpi.empty()) centro_ = s_->z.corpi[0].in_mondo(mira_);
    } else if (f_.tipo == "mare" && !s_->z.sommergibili.empty()) centro_ = s_->z.sommergibili[0].pos + V3{0, 0, f_.come == "sotto" ? 0.0 : 1.6};
    else if (f_.tipo == "uomo" && f_.come == "marcia" && s_->z.uomini.size() > 4) centro_ = s_->z.uomini[4].pos + V3{0, 0, 0.95};
    if (suona_) {
        Orecchio o;
        V3 da, a;
        if (camera_ && f_.tipo == "titolo") camera_(*s_, da, a), centro_ = a;
        o.pos = f_.tipo == "titolo" ? da : centro_ + V3{std::cos(alza_) * std::cos(az_ + giro_), std::cos(alza_) * std::sin(az_ + giro_), std::sin(alza_)} * raggio_;
        o.vel = s_->z.corpi.empty() ? V3{} : s_->z.corpi[0].vel, o.q = Occhio::guarda(o.pos, centro_).q;
        ascolto_.segui(s_->z, o, dt);
    }
    if (dura_ > 0 && t_ > dura_) da_capo();
}

void Veduta::gira(double az, double alza) {
    if (!girevole_) return;
    az_ += az, alza_ = std::clamp(alza_ + alza, f_.tipo == "aereo" && f_.come != "volo" && f_.come != "vira" && f_.come != "fianco" ? 0.04 : f_.tipo == "danno" || f_.tipo == "pallone" || f_.come == "volo" || f_.come == "vira" || f_.come == "fianco" ? -1.3 : 0.05, 1.45);
    ruota_ = 0;                        // chi l'ha girata la vuole ferma lì
}
void Veduta::zoom(double k) { lente_ = std::clamp(lente_ * k, f_.tipo == "foto" ? 1.0 : 0.4, f_.tipo == "carta" ? 6.0 : 4.0); }
void Veduta::sposta(double dx, double dy) {
    if (f_.tipo == "foto") dx *= 960 / corsa_x_, dy *= 540 / corsa_y_;      // la stampa resta sotto il dito
    px_ = std::clamp(px_ + dx, 0.0, 1.0), py_ = std::clamp(py_ + dy, 0.0, 1.0);
}
Tavolozza Veduta::tavolozza(const Tavolozza& base) const { return volo_ ? volo_->tavolozza() : base; }

void Veduta::disegna(Tela& t, const Tavolozza& pal) {
    const int w = t.larghezza(), h = t.altezza();
    double ox = 0, oy = 0, kx = w, ky = h;         // dove cadono i segni
    if (piatta_) piatta_(t);
    else if (volo_) {
        auto& p = pittori_[{-1, -1}];
        if (!p) p = std::make_unique<Pittore>(*grande_, pal);
        volo_->disegna(*p);
        const int x0 = std::clamp(static_cast<int>(px_ * grande_->larghezza() - w / 2.0), 0, grande_->larghezza() - w), y0 = std::clamp(static_cast<int>(py_ * grande_->altezza() - h / 2.0), 0, grande_->altezza() - h);
        for (int y = 0; y < h; ++y) std::memcpy(t.riga(y), grande_->riga(y0 + y) + x0, S(w));
        ox = -x0, oy = -y0, kx = grande_->larghezza(), ky = grande_->altezza();
    } else {
        if (notturna_ && (!buia_ || buia_->larghezza() != w || buia_->altezza() != h)) {
            buia_ = std::make_unique<Tela>(w, h), di_chi_ = nullptr;
            riporto_ = std::make_unique<Riporto>(*notturna_, pal);
        }
        Tela& qui = notturna_ ? *buia_ : t;
        if (di_chi_ != &qui) p_ = std::make_unique<Pittore>(qui, notturna_ ? *notturna_ : pal), di_chi_ = &qui;
        V3 da, a;
        if (camera_) camera_(*s_, da, a);
        else {
            a = centro_, da = centro_ + V3{std::cos(alza_) * std::cos(az_ + giro_), std::cos(alza_) * std::sin(az_ + giro_), std::sin(alza_)} * raggio_;
            if (f_.tipo != "luogo" && f_.tipo != "campo" && f_.tipo != "danno" && f_.come != "volo" && f_.come != "vira" && f_.come != "fianco") da.z = std::max(da.z, 0.35);
        }
        // l'occhio del Set è fatto per lo schermo intero: qui il centro è quello della figura
        Occhio o = Occhio::guarda(da, a, focale_ * w * (f_.tipo == "scoppio" ? 1.25 : 1.0) * lente_);
        o.cx = w / 2.0, o.cy = h / 2.0, ultimo_ = o;
        const double g = f_.tipo == "titolo" || f_.tipo == "scoppio" || f_.tipo == "luogo" || f_.tipo == "campo" ? 0 : giro_;    // la luce gira con ciò che si guarda: sempre dalla parte buona
        s_->foto(*p_, o, {sole_.x * std::cos(g) - sole_.y * std::sin(g), sole_.x * std::sin(g) + sole_.y * std::cos(g), sole_.z});
        if (pezzi_) colora_pezzo(t);
        if (notturna_) {
            for (int y = 0; y < h; ++y) std::memcpy(t.riga(y), buia_->riga(y), S(w));
            riporto_->applica(t);
        }
    }
    for (std::size_t i = 0; i < f_.segni.size(); ++i) {    // le didascalie sulla figura: un punto, un filo, la scritta su un cartiglio
        const auto& e = f_.segni[i];
        const double x = ox + e.x * kx, y = oy + e.y * ky;
        if (x < 2 || y < 2 || x > w - 3 || y > h - 3) continue;
        const int m = piccolo_c_.misura(e.testo) + 6, sx = std::clamp(static_cast<int>(x) + (x > w * 0.6 ? -m - 10 : 10), 2, w - m - 2), sy = std::clamp(static_cast<int>(y) - 16, 2, h - 13);
        t.linea(static_cast<int>(x), static_cast<int>(y), sx + (x > w * 0.6 ? m : 0), sy + 5, TELA.in(10));
        t.rettangolo_pieno(sx, sy, m, 11, TELA.in(9)), t.cornice(sx, sy, m, 11, NERO.in(1)), piccolo_c_.disegna(t, sx + 3, sy + 2, e.testo, NERO.in(1));
        t.rettangolo_pieno(static_cast<int>(x) - 2, static_cast<int>(y) - 2, 5, 5, NERO.in(0)), t.rettangolo_pieno(static_cast<int>(x) - 1, static_cast<int>(y) - 1, 3, 3, ROSSO.in(5));
    }
}

// ---------------------------------------------------------------- i pezzi, uno per uno

std::vector<int> Veduta::elenco() const {
    std::vector<int> r;
    if (!s_ || s_->z.corpi.empty()) return r;
    const auto& v = s_->z.corpi[0];
    const auto m = s_->modelli.find(v.numero);
    std::vector<bool> ha(v.parti.size(), m == s_->modelli.end());
    if (m != s_->modelli.end()) for (const auto& q : m->second.t) if (q.parte >= 0) ha[S(q.parte)] = true;
    for (std::size_t i = 0; i < v.parti.size(); ++i) if (v.parti[i].attiva && ha[i] && v.parti[i].tipo != Tipo::corpo) r.push_back(static_cast<int>(i));
    return r;
}
void Veduta::pezzo(int d) {
    const auto e = elenco();
    if (e.empty()) return;
    const auto i = std::find(e.begin(), e.end(), scelto_);
    const int n = static_cast<int>(e.size()), k = i == e.end() ? 0 : static_cast<int>(i - e.begin()) + d;
    scelto_ = e[S((k % n + n) % n)];
}
bool Veduta::tocca(double x, double y) {
    if (!pezzi_ || !s_ || s_->z.corpi.empty() || !di_chi_) return false;
    const auto& v = s_->z.corpi[0];
    const auto m = s_->modelli.find(v.numero);
    if (m == s_->modelli.end()) return false;
    const double mx = x * di_chi_->larghezza(), my = y * di_chi_->altezza();
    double vicino = 1e18;
    int chi = -1;
    for (const auto& q : m->second.t) {
        if (q.parte < 0 || !v.parti[S(q.parte)].attiva || v.parti[S(q.parte)].tipo == Tipo::corpo || (q.scheletro && f_.come != "nudo")) continue;
        double px[3], py[3], pz[3];
        bool ok = true;
        for (int k = 0; k < 3; ++k) ok &= ultimo_.proietta(v.in_mondo(m->second.v[S(q.v[k])].p), px[k], py[k], pz[k]);
        if (!ok) continue;
        const double ar = (px[1] - px[0]) * (py[2] - py[0]) - (px[2] - px[0]) * (py[1] - py[0]);
        if (std::abs(ar) < 1e-6) continue;
        const double b = ((mx - px[0]) * (py[2] - py[0]) - (px[2] - px[0]) * (my - py[0])) / ar, c = ((px[1] - px[0]) * (my - py[0]) - (mx - px[0]) * (py[1] - py[0])) / ar;
        if (b < 0 || c < 0 || b + c > 1) continue;
        const double z = pz[0] + b * (pz[1] - pz[0]) + c * (pz[2] - pz[0]);
        if (z < vicino) vicino = z, chi = q.parte;
    }
    if (chi < 0) return false;
    scelto_ = chi;
    return true;
}
Tratto Veduta::scelto() const {
    if (!pezzi_ || scelto_ < 0 || !s_ || s_->z.corpi.empty() || S(scelto_) >= s_->z.corpi[0].parti.size()) return {};
    const auto& p = s_->z.corpi[0].parti[S(scelto_)];
    return {p.nome + f(p.massa < 1 ? ", %.2f kg" : ", %.1f kg", p.massa), se_cede(p)};
}
void Veduta::colora_pezzo(Tela& t) const {   // il contorno rosso di un pezzo, visibile anche se sta dentro: si riempie una maschera e se ne segna l'orlo
    if (scelto_ < 0 || s_->z.corpi.empty()) return;
    const auto& v = s_->z.corpi[0];
    const auto m = s_->modelli.find(v.numero);
    if (m == s_->modelli.end()) return;
    const int w = t.larghezza(), h = t.altezza();
    std::vector<std::uint8_t> dentro(S(w) * S(h), 0);
    for (const auto& q : m->second.t) {
        if (q.parte != scelto_) continue;
        double x[3], y[3], z[3];
        bool ok = true;
        for (int k = 0; k < 3; ++k) ok &= ultimo_.proietta(v.in_mondo(m->second.v[S(q.v[k])].p), x[k], y[k], z[k]);
        if (!ok) continue;
        const int y0 = std::max(0, static_cast<int>(std::floor(std::min({y[0], y[1], y[2]})))), y1 = std::min(h - 1, static_cast<int>(std::ceil(std::max({y[0], y[1], y[2]}))));
        const int x0 = std::max(0, static_cast<int>(std::floor(std::min({x[0], x[1], x[2]})))), x1 = std::min(w - 1, static_cast<int>(std::ceil(std::max({x[0], x[1], x[2]}))));
        const double ar = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
        if (std::abs(ar) < 1e-9) continue;
        for (int j = y0; j <= y1; ++j)
            for (int i = x0; i <= x1; ++i) {
                const double px = i + 0.5, py = j + 0.5, b = ((px - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (py - y[0])) / ar, c = ((x[1] - x[0]) * (py - y[0]) - (px - x[0]) * (y[1] - y[0])) / ar;
                if (b >= -0.02 && c >= -0.02 && b + c <= 1.02) dentro[S(j) * S(w) + S(i)] = 1;
            }
    }
    const bool lampo = std::fmod(t_, 1.2) < 0.9;
    auto in = [&](int x, int y) { return x >= 0 && y >= 0 && x < w && y < h && dentro[S(y) * S(w) + S(x)]; };
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            if (!in(x, y) && (in(x - 1, y) || in(x + 1, y) || in(x, y - 1) || in(x, y + 1))) t.pixel(x, y, lampo ? ROSSO.in(5) : VAMPA.in(2));
}

}  // namespace kots
