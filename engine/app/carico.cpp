#include "carico.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "grafica/pittore.hpp"
#include "nucleo/clima.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Rettangolo FOGLIO{12, 10, 392, 520}, DISEGNO{418, 10, 530, 276}, CONTI{418, 298, 530, 232};
constexpr int PRIMA = FOGLIO.y + 103, PASSO_VOCI = 19;
const char* const VOCE[]{"BENZINA", "NASTRI", "PALLOTTOLE", "OSSERVATORE", "BOMBE", "RAZZI", "CHI PILOTA", "SOSTEGNI"};
void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
std::string f(const char* s, double a = 0, double b = 0, double c = 0) {
    char r[200];
    std::snprintf(r, sizeof r, s, a, b, c);
    for (char* q = r; *q; ++q) if (*q == '.' && q > r && std::isdigit(static_cast<unsigned char>(q[-1])) && std::isdigit(static_cast<unsigned char>(q[1]))) *q = ',';      // la virgola, da noi
    return r;
}
std::string piana(std::string s) {
    for (std::size_t i; (i = s.find("ô")) != std::string::npos;) s.replace(i, std::strlen("ô"), "o");
    return s;
}
}  // namespace

FoglioDiCarico::FoglioDiCarico(const Ordine& o, bool comanda)
    : o_(o), comanda_(comanda), s_(Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(o.aereo) + ".toml").al(o.giorno)),
      grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")), medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")),
      macchina_(Carattere::carica(KOTS_DATI "/stile/caratteri/macchina.fnt")), stampo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino16.fnt")), titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino24.fnt")),
      figura_(DISEGNO.w - 16, DISEGNO.h - 40) {
    legno(tavolo_);
    for (const auto r : {FOGLIO, DISEGNO, CONTI}) ombra(tavolo_, r, 4, 4);
    foglio_bianco(tavolo_, FOGLIO, 0.90, 755), foglio_bianco(tavolo_, DISEGNO, 0.88, 763), foglio_bianco(tavolo_, CONTI, 0.92, 771);
    o_.allestimento = corretto(o_.allestimento, s_, o_.giorno);
    V3 p{Teatro::piave().campi.front().x, Teatro::piave().campi.front().y, 0};
    for (const auto& c : Teatro::piave().campi) if (c.nome == o_.casa) p = {c.x, c.y, 0};
    const V3 casa = p;
    for (const auto& q : o_.tappe) km_ += std::hypot(q.p.x - p.x, q.p.y - p.y) / 1000, p = q.p;
    km_ += std::hypot(casa.x - p.x, casa.y - p.y) / 1000;
    while (!c_e(voce_)) ++voce_;
    conto_regola_ = std::async(std::launch::async, [v = fatto(true)]() mutable { return prestazioni(std::move(v)); });
    rifai();
}

Velivolo FoglioDiCarico::fatto(bool di_regola) const {
    Scheda s = s_;
    s.appendi(o_.carico), s.aggiunta = !di_regola && o_.allestimento.aggiunta;
    Velivolo v = Velivolo::costruisci(s, 1);
    if (!di_regola) allestisci(v, o_.allestimento);
    return v;
}
void FoglioDiCarico::rifai() {
    ora_ = std::make_unique<Velivolo>(fatto(false));
    scelta_pronta_ = false, da_rifare_ = true, ritrai();
}
void FoglioDiCarico::aspetta() {
    if (conto_regola_.valid()) conto_regola_.wait();
    if (conto_.valid()) conto_.wait();
    avanza(0);
    if (conto_.valid()) conto_.wait(), avanza(0);
}

void FoglioDiCarico::rumore(Specie s, double p, double fr) {
    Impulso i;
    i.t = t_, i.specie = s, i.p = static_cast<float>(p), i.f = static_cast<float>(fr), i.seme = static_cast<std::uint64_t>(t_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}

bool FoglioDiCarico::c_e(int v) const {
    const bool fisse = std::any_of(s_.armi.begin(), s_.armi.end(), [](const SchedaArma& a) { return !a.mobile; }), mobili = std::any_of(s_.armi.begin(), s_.armi.end(), [](const SchedaArma& a) { return a.mobile; });
    switch (v) {
        case nastri: return fisse;
        case dietro: return mobili;
        case bombe: return comanda_ && sceglie_le_bombe(o_.compito, o_.aereo) && !carichi_di(o_.aereo).empty();
        case razzi: return s_.razzi.quanti > 0;
        case sostegno: return s_.ha_aggiunta();
        default: return v < VOCI;
    }
}
std::string FoglioDiCarico::valore(int v) const {
    const auto& a = o_.allestimento;
    int fissi = 0, mobili = 0;
    for (const auto& w : ora_->armi) (w.mobile ? mobili : fissi) += w.colpi;
    const int quanta = a.benzina < 0 ? benzina_di_regola(s_) : a.benzina;
    switch (v) {
        case benzina: return f("%.0f litri", ora_->benzina() / 0.72) + f(", %.0f%% del pieno", quanta);
        case nastri: return c_e(v) ? f("%.0f colpi", fissi) : "non ci sono armi fisse";
        case miscela: return o_.compito == Compito::pallone && a.miscela == Allestimento::Nastro::regola ? "una incendiaria su tre" : nome_di(a.miscela);
        case dietro: return c_e(v) ? f("%.0f colpi", mobili) : "nessuno";
        case bombe: return carichi_di(o_.aereo).empty() ? "non ne porta" : o_.carico < 0 ? "nessuna" : carichi_di(o_.aereo)[S(o_.carico)].nome;
        case razzi: return s_.razzi.quanti == 0 ? "non ne porta" : a.razzi ? f("%.0f Le Prieur, sui montanti", a.razzi) : "nessuno";
        case pilota: return f("%.0f kg, vestito", a.pilota);
        case sostegno: return s_.arma_in_piu() ? (a.aggiunta ? "montata" : "nessuna") : a.aggiunta ? "due treppiedi" : "solo a prua";
        default: return "";
    }
}

void FoglioDiCarico::premi(Tasto k) {
    if (k == Tasto::su || k == Tasto::giu) {
        do voce_ = (voce_ + (k == Tasto::su ? VOCI - 1 : 1)) % VOCI;
        while (!c_e(voce_));
        rumore(Specie::tasto, 0.35, 300);
        return;
    }
    auto& a = o_.allestimento;
    const Allestimento prima = a;
    const int bombe_prima = o_.carico, d = k == Tasto::prima ? -1 : 1;
    if (k == Tasto::regola) a = {};
    else switch (voce_) {
        case benzina: a.benzina = (a.benzina < 0 ? benzina_di_regola(s_) : a.benzina) + 5 * d; break;
        case nastri: a.nastri = (a.nastri + (d < 0 ? 24 : 25)) / 25 * 25 + (d < 0 ? -25 : 0); break;
        case dietro: a.dietro = (a.dietro + (d < 0 ? 24 : 25)) / 25 * 25 + (d < 0 ? -25 : 0); break;
        case miscela: {
            int n = static_cast<int>(a.miscela);
            do n = (n + d + 5) % 5; while (!ammesso(static_cast<Allestimento::Nastro>(n), o_.giorno, !e_italiana(s_.nazione)));
            a.miscela = static_cast<Allestimento::Nastro>(n);
            break;
        }
        case bombe: { const int q = static_cast<int>(carichi_di(o_.aereo).size()) + 1; o_.carico = (o_.carico + 1 + d + q) % q - 1; break; }
        case razzi: a.razzi = a.razzi ? 0 : s_.razzi.quanti; break;
        case pilota: a.pilota += 5 * d; break;
        case sostegno: a.aggiunta = !a.aggiunta; break;
        default: break;
    }
    a = corretto(a, s_, o_.giorno);
    if (a == prima && o_.carico == bombe_prima) { rumore(Specie::tasto, 0.15, 180); return; }
    if (o_.carico != bombe_prima) regola_pronta_ = false, conto_regola_ = std::async(std::launch::async, [v = fatto(true)]() mutable { return prestazioni(std::move(v)); });
    rumore(Specie::carta, 0.2, 300), rifai();
}
bool FoglioDiCarico::clicca(int x, int y) {
    if (x < FOGLIO.x || x >= FOGLIO.x + FOGLIO.w) return false;
    if (y >= FOGLIO.y + FOGLIO.h - 56) return true;
    const int r = (y - PRIMA + 5) / PASSO_VOCI;
    if (y >= PRIMA - 5 && r < righe() && c_e(r)) voce_ = r, premi(x < FOGLIO.x + 190 ? Tasto::prima : Tasto::dopo);
    return false;
}

void FoglioDiCarico::avanza(double dt) {
    using namespace std::chrono_literals;
    t_ += dt;
    if (conto_regola_.valid() && conto_regola_.wait_for(0s) == std::future_status::ready) regola_ = conto_regola_.get(), regola_pronta_ = true;
    if (conto_.valid() && conto_.wait_for(0s) == std::future_status::ready) { scelta_ = conto_.get(); scelta_pronta_ = !da_rifare_; }
    if (da_rifare_ && !conto_.valid()) da_rifare_ = false, conto_ = std::async(std::launch::async, [v = *ora_]() mutable { return prestazioni(std::move(v)); });
    suono_.t = t_, suono_.impulsi.swap(rumori_), rumori_.clear(), suono_.soffi.clear();
    suono_.soffi.push_back({9001, Timbro::fronte, 0.04f, 48, 1, {}});
}

// L'aereo di fianco, sulla carta: si vede dove stanno i serbatoi e i nastri, e dove cade il peso
void FoglioDiCarico::ritrai() {
    Velivolo& v = *ora_;
    v.pos = {0, 0, 100}, v.q = Quat{};
    Pittore p(figura_, pal_);
    const double grande = aereo_grande(o_.aereo) ? 2.0 : aereo_biposto(o_.aereo) ? 1.24 : 1.0;
    const V3 c = v.in_mondo({-1.35 * grande, 0, 0.15});
    Occhio o = Occhio::guarda(c + V3{0.9, 11.0, 2.2} * (2.2 * grande), c, 1180);
    o.cx = figura_.larghezza() / 2.0, o.cy = figura_.altezza() / 2.0;
    p.comincia(o, unita(V3{0.35, 0.65, 0.7}));
    figura_.riempi(TELA.in(0));
    const Modello m = Modello::costruisci(Velivolo::costruisci(v.scheda(), 1));
    p.aereo(v, m), p.contorni();
    for (int y = 0; y < figura_.altezza(); ++y)
        for (int x = 0; x < figura_.larghezza(); ++x)
            if (p.prof(x, y) > 1e6f && figura_.riga(y)[x] == TELA.in(0)) figura_.riga(y)[x] = 255;      // la carta; i fili e le bacchette ci passano sopra
    auto dove = [&](V3 q) { double x = 0, y = 0, z = 0; o.proietta(v.in_mondo(q), x, y, z); return Segno{DISEGNO.x + 8 + static_cast<int>(x), DISEGNO.y + 26 + static_cast<int>(y)}; };
    taniche_.clear(), cassette_.clear(), tubi_.clear();
    for (int k = 0; k < v.razzi; ++k) tubi_.push_back(dove(v.tubo(k)));
    for (const auto& t : v.serbatoi) taniche_.push_back({dove(v.parti[S(t.parte)].cg), t.capienza > 0 ? t.kg / t.capienza : 0});
    for (const auto& a : v.armi) if (a.nastro >= 0) cassette_.push_back(dove(v.parti[S(a.nastro)].cg));
    cg_ = dove(v.baricentro());
    const Velivolo r = fatto(true);
    cg_regola_ = dove(r.baricentro());
}

void FoglioDiCarico::salita(Tela& t, int x, int y, int w, int h) const {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2), rosso = ROSSO.in(3);
    const int sx = x + 34, su = y + 14, giu = y + h - 14, largo = x + w - sx;
    testo(t, piccolo_, x, y, "SALITA: METRI E MINUTI", grigio);
    if (!regola_pronta_) return;
    auto migliaia = [](const Prestazioni& p) { return std::ceil((static_cast<double>(p.curva.size()) - 1) * 0.5) * 1000; };
    const double cima = std::max({3000.0, migliaia(regola_), scelta_pronta_ ? migliaia(scelta_) : 0.0});
    double tempo = regola_.curva.back();
    if (scelta_pronta_) tempo = std::max(tempo, scelta_.curva.back());
    const int passo = tempo > 60 ? 20 : tempo > 25 ? 10 : 5;
    const double fine = std::ceil(tempo / passo) * passo;
    auto px = [&](double m) { return sx + static_cast<int>(std::lround((largo - 6) * m / fine)); };
    auto py = [&](double q) { return giu - static_cast<int>(std::lround((giu - su) * q / cima)); };
    for (int q = 0; q <= static_cast<int>(cima); q += cima > 4500 ? 2000 : 1000) {
        for (int i = sx; i < x + w; i += q ? 4 : 1) t.pixel(i, py(q), q ? TERRA.in(5) : ink);
        testo(t, piccolo_, sx - 5, py(q) - 4, std::to_string(q), grigio, Allinea::destra);
    }
    for (int m = 0; m <= static_cast<int>(fine); m += passo) t.linea_verticale(px(m), giu, giu + 3, ink), testo(t, piccolo_, px(m), giu + 5, std::to_string(m), grigio, Allinea::centro);
    t.linea_verticale(sx, su, giu, ink);
    auto traccia = [&](const std::vector<double>& c, std::uint8_t col, bool piena) {
        for (std::size_t i = 1; i < c.size(); ++i) {
            const int xa = px(c[i - 1]), ya = py(500.0 * static_cast<double>(i - 1)), xb = px(c[i]), yb = py(500.0 * static_cast<double>(i));
            const int n = std::max({std::abs(xb - xa), std::abs(yb - ya), 1});
            for (int k = 0; k <= n; ++k) if (const int qx = xa + (xb - xa) * k / n, qy = ya + (yb - ya) * k / n; piena || (qx + qy) % 5 < 3) t.pixel(qx, qy, col), piena ? t.pixel(qx, qy + 1, col) : void();
        }
    };
    if (scelta_pronta_) traccia(scelta_.curva, rosso, true);
    traccia(regola_.curva, NERO.in(3), false);
    testo(t, piccolo_, x + w, y, "tratteggio: di regola    rosso: così", grigio, Allinea::destra);
}

void FoglioDiCarico::disegna(Tela& t) {
    for (int y = 0; y < ALTEZZA_TELA; ++y) std::memcpy(t.riga(y), tavolo_.riga(y), S(LARGHEZZA_TELA));
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2), copia = CIELO.in(1), rosso = ROSSO.in(3), verde = VERDE.in(3);
    const int a = o_.aereo, x0 = FOGLIO.x + 24, x1 = FOGLIO.x + FOGLIO.w - 16, cx = FOGLIO.x + FOGLIO.w / 2;
    const std::string chi = o_.reparto + ", campo di " + o_.casa;
    testo(t, macchina_.misura(chi) < FOGLIO.w - 24 ? macchina_ : medio_.misura(chi) < FOGLIO.w - 24 ? medio_ : piccolo_, cx, FOGLIO.y + 14, chi, ink, Allinea::centro);
    testo(t, titolo_, cx, FOGLIO.y + 34, "FOGLIO DI CARICO", aereo_britannico(a) ? CIELO.in(1) : aereo_nostro(a) ? VERDE.in(2) : GRIGIOAZZURRO.in(1), Allinea::centro);
    testo(t, macchina_, x0, FOGLIO.y + 72, s_.nome, ink), testo(t, macchina_, x1, FOGLIO.y + 72, o_.data, ink, Allinea::destra);
    t.linea_orizzontale(x0, x1, FOGLIO.y + 88, grigio), t.linea_orizzontale(x0, x1, FOGLIO.y + 90, grigio);
    for (int k = 0; k < righe(); ++k) {
        const int ry = PRIMA + k * PASSO_VOCI, vx = x0 + 104;
        const bool questa = k == voce_, si = c_e(k);
        if (questa) t.rettangolo_pieno(x0 - 6, ry - 6, x1 - x0 + 12, PASSO_VOCI - 2, TELA.in(8));
        testo(t, piccolo_, x0, ry + 1, k == sostegno && s_.arma_in_piu() ? "LEWIS" : VOCE[k], questa ? rosso : grigio);
        for (int i = vx; i < x1; i += 3) t.pixel(i, ry + 12, TERRA.in(5));
        const std::string che = valore(k);
        const int posto = x1 - vx - 16;
        const Carattere& con = macchina_.misura(che) <= posto ? macchina_ : medio_.misura(che) <= posto ? medio_ : piccolo_;
        testo(t, con, vx + 6, &con == &piccolo_ ? ry + 1 : ry - 1, taglia(con, piana(che), posto), !si ? grigio : questa ? ink : copia);
        if (questa) for (int j = 0; j < 5; ++j) t.linea_verticale(vx - 9 + j, ry + 4 - j, ry + 4 + j, rosso), t.linea_verticale(x1 + 1 - j, ry + 4 - j, ry + 4 + j, rosso);
    }
    // --- che cosa comporta, detto dal capo motorista
    int y = PRIMA + righe() * PASSO_VOCI + 2;
    t.linea_orizzontale(x0, x1, y, grigio), y += 9;
    std::vector<std::pair<std::string, std::uint8_t>> note;
    const double serve = benzina_per(s_, km_), c = ora_->benzina();
    note.push_back({f("La rotta è di %.0f km: con mezz'ora di riserva vuole %.0f litri. ", km_, serve / 0.72) + (c < 0.7 * serve ? "Con questa benzina non si torna." : c < serve ? "Si torna, ma con la riserva che manca." : c > 2.2 * serve ? "Ce n'è più del doppio: è peso che si porta a spasso." : "Basta."), c < serve ? rosso : ink});
    if (voce_ == benzina && !s_.grande()) note.push_back({"Il serbatoio a mezzo pesa meno, ma è mezzo pieno di vapori: se lo bucano, prende più in fretta.", ink});
    if (voce_ == nastri || voce_ == dietro) note.push_back({"Un nastro vuoto pesa solo la sua cassetta. Mentre si spara, il peso cala da sé.", ink});
    if (voce_ == miscela) {
        const char* const DICE[]{"Il nastro di reparto: soprattutto ordinarie, con qualche perforante e qualche tracciante per vedere dove si tira.", "Solo piombo: la traiettoria più tesa, ma non si vede dove va, e non accende niente.",
                                 "Passano dove le altre si fermano: motori, caldaie, scudi. Sulla tela fanno lo stesso buco.", "Si corregge il tiro a occhio. Ma la tracciante si alleggerisce per strada e cade prima: oltre i trecento metri inganna.",
                                 "Per benzina, palloni e tende. Cadono prima delle ordinarie, e in un'arma rovente possono accendersi nella canna: raffiche corte."};
        note.push_back({o_.compito == Compito::pallone && o_.allestimento.miscela == Allestimento::Nastro::regola ? "Per il pallone il reparto mette già un'incendiaria ogni tre." : DICE[S(static_cast<int>(o_.allestimento.miscela))], ink});
    }
    if (voce_ == bombe) note.push_back({"Pesano, e frenano anche: le guide restano sotto l'ala quando le bombe se ne sono andate.", ink});
    if (voce_ == razzi) {
        note.push_back({"Contro i palloni. Partono sgranati in un secondo e mezzo: contatto a duecento metri, in picchiata, e la mira ferma finché non è partito l'ultimo. Oltre i centocinquanta metri non accendono più.", ink});
        if (o_.allestimento.razzi) note.push_back({f("Tubi, fili e bacchette tolgono %.1f km/h, e i tubi restano. Con la pioggia le micce fanno cilecca.", std::max(0.0, regola_pronta_ && scelta_pronta_ ? (regola_.vmax_2000 - scelta_.vmax_2000) * 3.6 : 0.0)), ink});
    }
    if (voce_ == sostegno && s_.arma_in_piu()) note.push_back({"Una seconda arma sopra l'ala, fuori dal giro dell'elica. Due tamburi da 97 colpi: per cambiarlo la si ribalta indietro, e per nove secondi si vola con una mano sola. Ventitré chili, lassù, si sentono in salita.", ink});
    else if (voce_ == sostegno) note.push_back({"Un secondo treppiede fra i due posti: l'osservatore ci porta la mitragliatrice e spara all'indietro, ma solo in alto, sopra l'ala. Ci mette quasi tre secondi, e i tubi stanno davanti agli occhi di chi pilota.", ink});
    if (voce_ == pilota) note.push_back({f("Pelliccia, stivali e casco compresi. Dieci chili, su %.0f, ", ora_->massa()) + (ora_->massa() < 900 ? "si sentono." : "si sentono poco."), ink});
    if (scelta_pronta_ && regola_pronta_) {
        const double cm = (scelta_.baricentro - regola_.baricentro) * 100;
        if (std::abs(cm) > 0.7) note.push_back({f("Il peso cade %.1f cm più ", std::abs(cm)) + (cm > 0 ? "avanti: il muso vorrà scendere." : "indietro: il muso vorrà salire, e l'aereo sarà più nervoso."), std::abs(cm) > 4 ? rosso : ink});
        if (scelta_.corsa > 260) note.push_back({"La corsa è lunga: partire dal fondo del campo, contro vento.", rosso});
    }
    for (const auto& [n, col] : note) { for (const auto& r : a_capo(medio_, n, x1 - x0)) testo(t, medio_, x0, y, r, col), y += 13; y += 5; }
    if (const int alto = std::max(y + 6, 336), fondo = FOGLIO.y + FOGLIO.h - 66; fondo - alto > 56) salita(t, x0, alto, x1 - x0, fondo - alto);
    timbro(t, stampo_, x1, FOGLIO.y + FOGLIO.h - 52, "CARICATO: INVIO", rosso, 530);
    testo(t, piccolo_, cx, FOGLIO.y + FOGLIO.h - 18, "frecce: si sceglie    R: carico di regola    Invio, Esc: si torna", grigio, Allinea::centro);
    // --- l'aereo di fianco
    testo(t, grande_, DISEGNO.x + 14, DISEGNO.y + 8, "Dove sta il peso", ink);
    for (int j = 0; j < figura_.altezza(); ++j)
        for (int i = 0; i < figura_.larghezza(); ++i) if (const auto q = figura_.at(i, j); q != 255) t.pixel(DISEGNO.x + 8 + i, DISEGNO.y + 26 + j, q);
    for (const auto& [q, k] : taniche_) {                             // un vetro di livello
        t.rettangolo_pieno(q.x - 7, q.y - 11, 14, 22, NERO.in(1)), t.rettangolo_pieno(q.x - 6, q.y - 10, 12, 20, TELA.in(10));
        const int h = static_cast<int>(std::lround(20 * std::clamp(k, 0.0, 1.0)));
        t.rettangolo_pieno(q.x - 6, q.y + 10 - h, 12, h, OCRA.in(7)), t.linea_orizzontale(q.x - 6, q.x + 5, q.y + 10 - h, OCRA.in(10));
    }
    for (const auto& q : cassette_) t.rettangolo_pieno(q.x - 5, q.y - 4, 10, 8, NERO.in(1)), t.rettangolo_pieno(q.x - 4, q.y - 3, 8, 6, ROSSO.in(4));
    auto bersaglio = [&](Segno q, bool pieno) {                      // il segno del baricentro, a spicchi
        for (int j = -8; j <= 8; ++j) for (int i = -8; i <= 8; ++i) {
            const int r = i * i + j * j;
            if (r > 66) continue;
            t.pixel(q.x + i, q.y + j, r > 46 ? NERO.in(0) : !pieno ? TELA.in(11) : (i < 0) == (j < 0) ? NERO.in(0) : BIANCO.in(2));
        }
    };
    const int basso = DISEGNO.y + DISEGNO.h - 22;
    for (int j = cg_.y; j < basso; j += 3) t.pixel(cg_.x, j, rosso);
    for (int j = cg_regola_.y; j < basso; j += 5) t.pixel(cg_regola_.x, j, grigio);
    bersaglio(cg_, true);
    t.linea_orizzontale(cg_regola_.x - 30, cg_regola_.x + 30, basso, grigio);
    t.linea_verticale(cg_regola_.x, basso - 4, basso + 4, grigio);
    for (int j = 0; j < 6; ++j) t.linea_orizzontale(cg_.x - j, cg_.x + j, basso + 2 + j, rosso);
    int lx = DISEGNO.x + 16;
    const int ly = DISEGNO.y + DISEGNO.h - 15;
    t.rettangolo_pieno(lx, ly + 1, 7, 7, OCRA.in(7)), testo(t, piccolo_, lx + 11, ly, "benzina", ink), lx += 62;
    t.rettangolo_pieno(lx, ly + 1, 7, 7, ROSSO.in(4)), testo(t, piccolo_, lx + 11, ly, "nastri", ink);
    testo(t, piccolo_, DISEGNO.x + DISEGNO.w - 14, ly, "rosso: il baricentro; grigio: di regola", grigio, Allinea::destra);
    // --- la barra dei pesi: ogni cosa la sua parte
    const Prestazioni& q = scelta_;
    const int bx = CONTI.x + 16, bw = CONTI.w - 32, by = CONTI.y + 34;
    double kb = c, km = 0, kn = 0, ke = 0;
    for (const auto& p : ora_->parti) if (p.tipo == Tipo::corpo) ke += p.massa; else if (p.nome == "rastrelliera delle bombe") km += p.massa; else if (p.tipo == Tipo::munizioni) kn += p.massa;
    km += ora_->razzi * ora_->scheda().razzi.tubo_kg + ora_->razzi_su() * (Razzo::INERTE + Razzo::POLVERE);
    const double M = ora_->massa(), vuoto = M - kb - km - kn - ke;
    testo(t, grande_, bx, CONTI.y + 10, f("%.0f kg al decollo", M), ink);
    testo(t, medio_, bx + bw, CONTI.y + 14, f("%.0f la macchina, ", vuoto) + f("%.0f chi vola", ke), grigio, Allinea::destra);
    const std::pair<double, std::uint8_t> parti[]{{vuoto, METALLO.in(6)}, {ke, GRIGIOVERDE.in(4)}, {kb, OCRA.in(7)}, {kn, ROSSO.in(4)}, {km, NERO.in(3)}};
    double via = 0;
    t.rettangolo_pieno(bx - 1, by - 1, bw + 2, 14, NERO.in(1));
    for (const auto& [k, col] : parti) {
        const int da = bx + static_cast<int>(bw * via / M), al = bx + static_cast<int>(bw * (via + k) / M);
        if (al > da) t.rettangolo_pieno(da, by, al - da - (al < bx + bw), 12, col);
        if (al - da > 34) testo(t, piccolo_, (da + al) / 2, by + 2, f("%.0f", k), k == vuoto || col == OCRA.in(7) ? NERO.in(0) : BIANCO.in(3), Allinea::centro);
        via += k;
    }
    // --- i conti: di regola, e così
    const int c1 = bx + 262, c2 = bx + 356, c3 = bx + bw;
    y = by + 22;
    testo(t, piccolo_, c1, y, "di regola", grigio, Allinea::destra), testo(t, piccolo_, c2, y, "così", grigio, Allinea::destra), testo(t, piccolo_, c3, y, "differenza", grigio, Allinea::destra), y += 12;
    struct Riga { const char* nome; double r, s; const char* come; int meglio; };      // meglio: 1 se di più, −1 se di meno
    const Prestazioni& g = regola_;
    const Riga righe[]{{"corsa sull'erba", g.corsa, q.corsa, "%.0f m", -1}, {"si stacca a", g.stacco * 3.6, q.stacco * 3.6, "%.0f km/h", -1}, {"salita, da terra", g.salita, q.salita, "%.1f m/s", 1}, {"fino a 2000 metri", g.minuti_2000, q.minuti_2000, "%.1f min", -1},
                       {"tangenza pratica", g.tangenza, q.tangenza, "%.0f m", 1}, {"velocità, a 2000 metri", g.vmax_2000 * 3.6, q.vmax_2000 * 3.6, "%.0f km/h", 1}, {"peso su ogni metro d'ala", g.alare, q.alare, "%.1f kg", -1},
                       {"peso su ogni cavallo", g.potenza, q.potenza, "%.2f kg", -1}, {"l'ala cede a", g.g, q.g, "%.1f g", 1}, {"benzina per", g.autonomia, q.autonomia, "%.0f minuti", 1}};
    for (const auto& r : righe) {
        testo(t, medio_, bx, y, r.nome, ink);
        for (int i = bx + medio_.misura(r.nome) + 6; i < c1 - 66; i += 4) t.pixel(i, y + 8, grigio);
        testo(t, medio_, c1, y, regola_pronta_ ? f(r.come, r.r) : "...", grigio, Allinea::destra);
        testo(t, medio_, c2, y, scelta_pronta_ ? f(r.come, r.s) : "...", ink, Allinea::destra);
        if (scelta_pronta_ && regola_pronta_) {
            const std::string d = f((std::string(r.come).substr(0, 1) + "+" + std::string(r.come).substr(1)).c_str(), r.s - r.r), zero = f((std::string(r.come).substr(0, 1) + "+" + std::string(r.come).substr(1)).c_str(), 0), meno = f((std::string(r.come).substr(0, 1) + "+" + std::string(r.come).substr(1)).c_str(), -1e-9);
            const bool pari = d == zero || d == meno;
            testo(t, medio_, c3, y, pari ? "uguale" : d, pari ? grigio : (r.s - r.r) * r.meglio > 0 ? verde : rosso, Allinea::destra);
        }
        y += 15;
    }
}

}  // namespace kots
