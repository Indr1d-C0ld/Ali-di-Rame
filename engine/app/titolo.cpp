#include "titolo.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <utility>

#include "grafica/pittore.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/clima.hpp"
#include "tavolo.hpp"
#include "veduta.hpp"

namespace kots {

using namespace rampa;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Rettangolo TELO{28, 150, 288, 352};
constexpr int PASSO_RIGA = 28;
const char* const OGGI[]{"hanriot_hd1", "spad7", "sopwith_camel", "nieuport11", "spad13", "albatros_d3_oef153", "phonix_d1", "aviatik_d1", "albatros_d5"};
void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
}  // namespace

PaginaTitolo::~PaginaTitolo() = default;
PaginaTitolo::PaginaTitolo(std::string cartella, int seme)
    : cartella_(std::move(cartella)), titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino24.fnt")), stampo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino16.fnt")),
      grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")), medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")) {
    Figurina f;
    f.tipo = "titolo", f.che = OGGI[S(std::abs(seme)) % std::size(OGGI)];
    scena_ = std::make_unique<Veduta>(f, std::vector<std::string>{});
    rileggi();
}

void PaginaTitolo::rileggi() {
    const Fa era = righe_.empty() ? Fa::niente : scelto();
    posto_ = -1;
    std::string chi;
    std::filesystem::file_time_type fresca{};
    for (int i = 0; i < 6 && !cartella_.empty(); ++i) {
        const std::string q = cartella_ + "carriera/" + std::to_string(i + 1) + ".txt";
        std::error_code e;
        const auto ora = std::filesystem::last_write_time(q, e);
        if (e || (posto_ >= 0 && ora <= fresca)) continue;
        if (const auto r = Carriera::riassunto(q); r.c_e && r.fine == Carriera::Fine::no) posto_ = i, fresca = ora, chi = r.nome + ", " + data_scritta(r.giorno);
    }
    righe_.clear();
    if (posto_ >= 0) righe_.push_back({Fa::continua, "Si riprende", chi});
    for (const auto& [fa, nome, spiega] : {std::tuple{Fa::ordini, "Un ordine di volo", "un giorno qualunque del fronte, un compito, un aereo"}, std::tuple{Fa::carriera, "La carriera", "dal primo volo alla pace, se ci si arriva"},
                                          std::tuple{Fa::scuola, "La scuola di volo", "dieci lezioni con l'istruttore, fino al brevetto"}, std::tuple{Fa::volo, "Volo libero", "subito in aria, con qualcuno che vi cerca"},
                                          std::tuple{Fa::duelli, "I duelli", "gli scontri veri, e la sfida agli assi"}, std::tuple{Fa::missioni, "Le missioni", "quelle scritte, e il tavolo per scriverne"},
                                          std::tuple{Fa::albo, "L'albo del fronte", "chi vola, chi vince, chi manca all'appello"}, std::tuple{Fa::enciclopedia, "L'enciclopedia", "aerei, uomini, armi, luoghi: da dove viene ogni numero"},
                                          std::tuple{Fa::impostazioni, "Le impostazioni", "schermo, suoni, comandi, gioco, mod"}, std::tuple{Fa::esci, "Si chiude", "a domani"}})
        righe_.push_back({fa, nome, spiega});
    std::error_code e;
    const bool mai_volato = posto_ < 0 && !cartella_.empty() && !std::filesystem::exists(cartella_ + "scuola.txt", e) && !std::filesystem::exists(cartella_ + "obiettivi.txt", e);
    quale_ = mai_volato && righe() > 2 ? 2 : 0;           // a chi arriva adesso si propone la scuola
    for (int i = 0; i < righe(); ++i) if (righe_[S(i)].fa == era) quale_ = i;
}

void PaginaTitolo::rumore(Specie s, double p, double f) {
    Impulso i;
    i.t = t_, i.specie = s, i.p = static_cast<float>(p), i.f = static_cast<float>(f), i.seme = static_cast<std::uint64_t>(t_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}
void PaginaTitolo::vai(int q) {
    q = (q + righe()) % righe();
    if (q != quale_) quale_ = q, rumore(Specie::tasto, 0.22, 320);
}
int PaginaTitolo::y_di(int r) const { return TELO.y + 16 + PASSO_RIGA * r + (righe() < 11 ? 8 : 0); }
int PaginaTitolo::riga_a(int x, int y) const {
    if (x < TELO.x || x >= TELO.x + TELO.w) return -1;
    for (int i = 0; i < righe(); ++i) if (y >= y_di(i) - 4 && y < y_di(i) + PASSO_RIGA - 4) return i;
    return -1;
}
PaginaTitolo::Fa PaginaTitolo::premi(Tasto k) {
    switch (k) {
        case Tasto::su: vai(quale_ - 1); break;
        case Tasto::giu: vai(quale_ + 1); break;
        case Tasto::prima: return rumore(Specie::tasto, 0.25, 260), Fa::grado_meno;
        case Tasto::dopo: return rumore(Specie::tasto, 0.25, 420), Fa::grado_piu;
        case Tasto::apri: return rumore(Specie::carta, 0.5, 260), scelto();
    }
    return Fa::niente;
}
bool PaginaTitolo::alla_porta() { return scelto() == Fa::esci ? false : (vai(righe() - 1), true); }
void PaginaTitolo::passa(int x, int y) { if (const int r = riga_a(x, y); r >= 0) vai(r); }
PaginaTitolo::Fa PaginaTitolo::clicca(int x, int y) {
    if (const int r = riga_a(x, y); r >= 0) return quale_ = r, premi(Tasto::apri);
    if (y >= TELO.y + TELO.h - 28 && y < TELO.y + TELO.h && x >= TELO.x && x < TELO.x + TELO.w) return premi(x < TELO.x + TELO.w / 2 ? Tasto::prima : Tasto::dopo);
    return Fa::niente;
}
void PaginaTitolo::avanza(double dt) {
    t_ += dt, scena_->avanza(dt);
    suono_ = {};
    if (const QuadroSonoro* q = scena_->suono()) suono_.motori = q->motori;       // solo i motori della pattuglia
    suono_.t = t_;
    suono_.impulsi = std::exchange(rumori_, {});
}

// Lettere di stampino ingrandite quattro volte e battute col martello: la luce viene da sopra, l'orlo è scuro, il fondo si vede nelle ammaccature
void PaginaTitolo::insegna(Tela& t) {
    constexpr int K = 4, W = 230, H = 26;
    static const Tela piccola = [&] { Tela q(W, H); q.riempi(0); titolo_.disegna(q, 2, 1, "ALI DI RAME", 1); return q; }();
    const int x0 = 30, y0 = 24;
    auto pieno = [&](double x, double y) {              // gli scalini si smussano: conta quanto pieno c'è attorno
        double s = 0;
        const int ix = static_cast<int>(std::floor(x - 0.5)), iy = static_cast<int>(std::floor(y - 0.5));
        for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) {
            const int a = ix + i, b = iy + j;
            const double k = (1 - std::abs(x - 0.5 - a)) * (1 - std::abs(y - 0.5 - b));
            if (a >= 0 && b >= 0 && a < W && b < H && piccola.at(a, b)) s += k;
        }
        return s;
    };
    static const std::uint8_t RAME[]{TERRA.in(0), COMPENSATO.in(0), COMPENSATO.in(1), COMPENSATO.in(2), CUOIO.in(3), PELLE.in(1), PELLE.in(1), PELLE.in(2), PELLE.in(2), PELLE.in(3), PELLE.in(3), PELLE.in(4), PELLE.in(5)};
    // le ammaccature e gli smussi si battono una volta sola; a ogni quadro passa solo il riflesso
    constexpr int LW = W * K + 10, LH = H * K + 10;
    static const std::vector<float> lastra = [&] {     // −2 niente, −1 orlo, da 0 in su quanta luce
        std::vector<float> r(S(LW * LH), -2.0f);
        for (int y = -4; y < H * K + 6; ++y)
            for (int x = -4; x < W * K + 6; ++x) {
                float& q = r[S((y + 4) * LW + x + 4)];
                for (const auto& [a, b] : {std::pair{2, 0}, std::pair{-2, 0}, std::pair{0, 2}, std::pair{0, -2}, std::pair{-4, -4}, std::pair{-3, -3}, std::pair{-1, -1}}) if (pieno((x + a + 0.5) / K, (y + b + 0.5) / K) > 0.5) q = -1;
                if (pieno((x + 0.5) / K, (y + 0.5) / K) <= 0.5) continue;
                const double su = pieno((x + 0.5) / K, (y - 2.5) / K), giu = pieno((x + 0.5) / K, (y + 3.5) / K), sin = pieno((x - 2.5) / K, (y + 0.5) / K), des = pieno((x + 3.5) / K, (y + 0.5) / K);
                const double m = trama(x / 5.5, y / 5.5, 41) - trama(x / 5.5 + 0.25, y / 5.5 + 0.3, 41);          // i colpi di martello
                q = static_cast<float>(std::max(0.0, 0.66 - 0.34 * y / (H * K) + 0.26 * ((giu - su) + 0.6 * (des - sin)) + 0.55 * m + 0.10 * (trama(x / 40.0, y / 14.0, 42) - 0.5)));
            }
        return r;
    }();
    const double striscia = std::fmod(t_ / 7.0, 1.0) * (W * K + 500) - 250;
    for (int y = -4; y < H * K + 6; ++y)
        for (int x = -4; x < W * K + 6; ++x) {
            const float q = lastra[S((y + 4) * LW + x + 4)];
            if (q < -1.5f) continue;
            if (q < 0) { t.pixel(x0 + x, y0 + y, TERRA.in(0)); continue; }
            const double d = x + 0.5 * y - striscia, l = static_cast<double>(q) + (std::abs(d) < 80 ? 0.40 * std::exp(-d * d / 900) : 0.0), g = std::clamp(l, 0.0, 0.999) * (std::size(RAME) - 1);
            const int k = static_cast<int>(g) + (retino(x0 + x, y0 + y) < g - std::floor(g));
            t.pixel(x0 + x, y0 + y, RAME[std::min(S(k), std::size(RAME) - 1)]);
        }
}

void PaginaTitolo::disegna(Tela& t) {
    scena_->disegna(t, pal_);
    insegna(t);
    // il menu: un ritaglio di tela da ali, verniciato, coi punti dell'orlo e i chiodini
    ombra(t, TELO, 5, 5), foglio_bianco(t, TELO, 0.90, 900);
    for (int x = TELO.x + 7; x < TELO.x + TELO.w - 8; x += 6)
        for (int i = 0; i < 3; ++i) t.pixel(x + i, TELO.y + 6, CUOIO.in(3)), t.pixel(x + i, TELO.y + TELO.h - 7, CUOIO.in(3));
    for (int y = TELO.y + 9; y < TELO.y + TELO.h - 9; y += 6)
        for (int i = 0; i < 3; ++i) t.pixel(TELO.x + 6, y + i, CUOIO.in(3)), t.pixel(TELO.x + TELO.w - 7, y + i, CUOIO.in(3));
    for (int i = 0; i < righe(); ++i) {
        const int y = y_di(i);
        const bool qui = i == quale_;
        if (qui) {
            for (int j = y - 4; j < y + PASSO_RIGA - 6; ++j) for (int x = TELO.x + 14; x < TELO.x + TELO.w - 14; ++x) if (retino(x, j) < 0.50) t.pixel(x, j, OCRA.in(8));
            for (int k = 0; k < 5; ++k) t.linea_verticale(TELO.x + 18 + k, y + 4 + k, y + 12 - k, ROSSO.in(3));
        }
        testo(t, grande_, TELO.x + 32, y, righe_[S(i)].nome, qui ? ROSSO.in(2) : NERO.in(1));
    }
    const int yg = TELO.y + TELO.h - 24;
    t.linea_orizzontale(TELO.x + 16, TELO.x + TELO.w - 17, yg - 5, CUOIO.in(4));
    testo(t, piccolo_, TELO.x + 18, yg + 2, "grado", CUOIO.in(2)), testo(t, medio_, TELO.x + 66, yg, "<", ROSSO.in(3)), testo(t, medio_, TELO.x + TELO.w - 20, yg, ">", ROSSO.in(3), Allinea::destra);
    testo(t, medio_, TELO.x + 170, yg, nome_grado_, NERO.in(1), Allinea::centro);
    grande_.disegna(t, TELO.x + TELO.w + 24, 466, righe_[S(quale_)].spiega, 1, Allinea::sinistra, 0);
    piccolo_.disegna(t, TELO.x + TELO.w + 24, 490, "frecce: si sceglie    Invio: si apre    di lato: il grado    F1 enciclopedia    F2 joystick    F10 impostazioni    F11 schermo intero", 1, Allinea::sinistra, 0);
    piccolo_.disegna(t, LARGHEZZA_TELA - 14, 520, "versione " KOTS_VERSIONE "    software libero, GPL-3.0", 1, Allinea::destra, 0);
}

}  // namespace kots
