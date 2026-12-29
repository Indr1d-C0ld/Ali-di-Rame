#include "nucleo/registro.hpp"

#include "nucleo/scrittura.hpp"
#include "nucleo/sortita.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace kots {

namespace {
std::string f(const char* s, double a = 0, double b = 0) {
    char r[200];
    std::snprintf(r, sizeof r, s, a, b);
    return r;
}
std::string dopo(const std::string& s, const char* chiave) {   // «si stacca: ala inferiore destra, cede il longherone …» → il nome del pezzo
    const auto i = s.find(chiave);
    if (i == std::string::npos) return "";
    const auto da = i + std::strlen(chiave), fine_ = s.find(',', da);
    return s.substr(da, fine_ == std::string::npos ? std::string::npos : fine_ - da);
}
constexpr std::uint32_t VERSO = 7;
template <class T> void scrivi(std::ofstream& o, const T& v) { o.write(reinterpret_cast<const char*>(&v), sizeof v); }
void scrivi(std::ofstream& o, const std::string& s) { scrivi(o, static_cast<std::uint32_t>(s.size())), o.write(s.data(), static_cast<std::streamsize>(s.size())); }
template <class T> void leggi_(std::ifstream& i, T& v) {
    if (!i.read(reinterpret_cast<char*>(&v), sizeof v)) throw std::runtime_error("registro troncato");
}
void leggi_(std::ifstream& i, std::string& s) {
    std::uint32_t n = 0;
    leggi_(i, n);
    if (n > 4096) throw std::runtime_error("registro guasto: un testo troppo lungo");
    s.resize(n);
    if (n && !i.read(s.data(), n)) throw std::runtime_error("registro troncato");
}
}  // namespace

const char* nome_di(Azione a) {
    static constexpr const char* N[]{"partenza", "incontro", "raffica a segno", "colpiti", "contraerea", "pezzo perduto", "incendio", "motore", "olio", "ferita", "picchiata", "virata stretta", "volo radente", "nemico danneggiato", "nemico abbattuto", "atterraggio", "caduta", "fine del volo", "fotografia", "bombe a segno", "pallone", "bersaglio a terra", "tiro d'artiglieria", "servizio informazioni"};
    return N[static_cast<std::size_t>(a)];
}

void Registro::apri(const Scena& z, double ora_) {
    *this = {};
    inizio_ora = ora_;
    if (z.corpi.empty()) return;
    const auto& io = z.corpi[0];
    aereo = io.scheda().nome, vmax_ = io.scheda().storia.vmax_kmh;
    scopri(z);
    centri_ = z.centri.size(), eventi_ = z.cronaca.eventi.size(), prossimo_ = z.t, interi_ = io.pezzi_attivi();
    in_aria_ = !io.a_terra && z.alto(io.pos) > 6;
    if (in_aria_) segna(z, Azione::partenza, 1, "In volo", f("%.0f metri, %.0f km/h", io.pos.z, norma(io.vel) * 3.6)).chiuso = true;
    else segna(z, Azione::partenza, 1, "Sul prato", Teatro::piave().dove(io.pos.x, io.pos.y)).chiuso = true;
    conta(z), prossimo_ = z.t + 0.1;
}

void Registro::scopri(const Scena& z) {
    const auto& io = z.corpi[0];
    for (std::size_t i = 1; i < z.corpi.size(); ++i) {   // chi vola con un pilota nemico; i rottami portano il numero di chi li ha persi
        const auto& c = z.corpi[i];
        if (c.rottame || c.origine || !c.pilota.presente || e_italiana(c.scheda().nazione) == e_italiana(io.scheda().nazione)) continue;
        if (std::any_of(loro_.begin(), loro_.end(), [&](const Lui& l) { return l.numero == c.numero; })) continue;
        loro_.push_back({static_cast<int>(i), c.numero, false, false, 0, ""}), nemici.push_back(c.scheda().nome);
        if (avversario.empty()) avversario = c.scheda().nome;
    }
    int m = -1;
    double d = 1e18;
    for (const auto& l : loro_) {
        const auto& c = z.corpi[static_cast<std::size_t>(l.corpo)];
        if (c.lontano) continue;
        const double q = norma(c.pos - io.pos) * (l.giu ? 8 : 1) * (l.corpo == seguito_ ? 0.8 : 1);
        if (q < d) d = q, m = l.corpo;
    }
    seguito_ = m;
}

void Registro::annota(const Scena& z, Azione a, int peso, std::string titolo, std::string testo, V3 mira) {
    if (chiuso_ || momenti.empty() || tutto_a_terra_) return;
    auto& m = segna(z, a, peso, std::move(titolo), std::move(testo));
    m.chiuso = true, m.mira = mira;
}

Momento& Registro::segna(const Scena& z, Azione a, int peso, std::string titolo, std::string testo, double unisci) {
    if (unisci > 0)
        for (auto m = momenti.rbegin(); m != momenti.rend() && z.t - m->t < unisci; ++m)
            if (m->azione == a) {
                m->peso = std::max(m->peso, peso), m->titolo = std::move(titolo), m->testo = std::move(testo);
                return *m;
            }
    Momento m;
    m.t = z.t, m.azione = a, m.peso = peso, m.titolo = std::move(titolo), m.testo = std::move(testo), m.pos = z.corpi[0].pos;
    m.dove = Teatro::piave().dove(m.pos.x, m.pos.y);
    m.pos.z = std::max(z.terra(m.pos), m.pos.z);
    if ((a == Azione::pezzo || a == Azione::motore) && z.alto(m.pos) < 8) return sospesi_.emplace_back(std::move(m));
    momenti.push_back(std::move(m));
    return momenti.back();
}

void Registro::conta(const Scena& z) {
    const auto& io = z.corpi[0];
    if (!campioni.empty()) somma.percorsi += norma(io.pos - campioni.back().pos());
    somma.durata = z.t - da(), somma.quota_max = std::max(somma.quota_max, io.pos.z), somma.v_max = std::max(somma.v_max, io.velocita * 3.6);
    if (!io.a_terra && !tutto_a_terra_) somma.g_max = std::max(somma.g_max, io.carico), somma.g_min = std::min(somma.g_min, io.carico);
    somma.sparati = io.sparati;
    Campione c;
    c.t = static_cast<float>(z.t), c.x = static_cast<float>(io.pos.x), c.y = static_cast<float>(io.pos.y), c.z = static_cast<float>(io.pos.z);
    c.qw = static_cast<float>(io.q.w), c.qx = static_cast<float>(io.q.x), c.qy = static_cast<float>(io.q.y), c.qz = static_cast<float>(io.q.z);
    c.v = static_cast<float>(io.velocita * 3.6), c.g = static_cast<float>(std::clamp(io.carico, -9.0, 12.0)), c.vz = static_cast<float>(io.vel.z);
    c.giri = static_cast<float>(io.motore.giri * 60 / (2 * PI)), c.manetta = static_cast<float>(io.comandi.manetta);
    c.benzina = static_cast<float>(io.benzina()), c.olio = static_cast<float>(io.motore.olio0 > 0 ? io.motore.olio_kg / io.motore.olio0 : 0), c.acqua = static_cast<float>(io.motore.acqua0 > 0 ? io.motore.acqua_kg / io.motore.acqua0 : -1);
    c.calore = static_cast<float>(io.motore.calore);
    if (io.quanti_motori() > 1) c.giri2 = static_cast<float>(io.motore_n(1).giri * 60 / (2 * PI));
    if (io.quanti_motori() > 2) c.giri3 = static_cast<float>(io.motore_n(2).giri * 60 / (2 * PI));
    c.al = static_cast<float>(io.alettoni), c.eq = static_cast<float>(io.equilibratore), c.ti = static_cast<float>(io.timone);
    const auto& p = z.pilota_di(io.numero);
    c.sangue = static_cast<float>(p.sangue), c.coscienza = static_cast<float>(p.vivo ? p.coscienza : 0);
    c.sparati = static_cast<std::uint16_t>(std::min(io.sparati, 65535)), c.a_segno = static_cast<std::uint16_t>(somma.a_segno);
    if (seguito_ >= 0) {
        const auto& lui = z.corpi[static_cast<std::size_t>(seguito_)];
        for (std::size_t k = 0; k < loro_.size(); ++k) if (loro_[k].corpo == seguito_) c.chi = static_cast<std::uint8_t>(k + 1);
        c.nx = static_cast<float>(lui.pos.x), c.ny = static_cast<float>(lui.pos.y), c.nz = static_cast<float>(lui.pos.z), c.distanza = static_cast<float>(norma(lui.pos - io.pos));
        somma.minima = std::min(somma.minima, static_cast<double>(c.distanza));
        if (lui.comandabile() && !lui.fermo) c.stato |= 16;
    }
    c.stato = static_cast<std::uint8_t>(c.stato | (io.comandi.fuoco ? 1 : 0) | (io.fuoco_massimo() > 0.05 ? 2 : 0) | (io.a_terra ? 4 : 0) | (!io.gira_qualcosa(8) ? 8 : 0));
    campioni.push_back(c);
}

void Registro::segui(const Scena& z) {
    if (chiuso_ || z.corpi.empty() || momenti.empty()) return;
    const auto& io = z.corpi[0];
    if (z.t + 1e-9 >= prossimo_) scopri(z);
    const Velivolo* lui = seguito_ >= 0 ? &z.corpi[static_cast<std::size_t>(seguito_)] : nullptr;
    auto suo = [&](int numero) { return std::find_if(loro_.begin(), loro_.end(), [&](const Lui& l) { return l.numero == numero; }); };
    const auto& p = z.pilota_di(io.numero);
    // --- chi ha preso chi
    int nostri = 0, suoi = 0, della_flak = 0, da_terra = 0, preso = -1;
    for (; centri_ < z.centri.size(); ++centri_) {
        const auto& c = z.centri[centri_];
        if (c.tiratore == io.numero)
            if (const auto l = suo(c.colpito); l != loro_.end()) ++nostri, ++l->nostri, preso = l->corpo;
        if (c.colpito == io.numero && c.tiratore != io.numero) (suo(c.tiratore) != loro_.end() ? suoi : c.tiratore < 0 ? da_terra : della_flak)++;
    }
    if (nostri) {
        raffica_n_ = z.t - ultimo_centro_ < 4 ? raffica_n_ + nostri : nostri, ultimo_centro_ = z.t, somma.a_segno += nostri;
        const double d = preso >= 0 ? norma(z.corpi[static_cast<std::size_t>(preso)].pos - io.pos) : 0;
        segna(z, Azione::raffica, raffica_n_ >= 8 ? 2 : 1, "Raffica a segno", f(raffica_n_ == 1 ? "un colpo da %.0f metri" : "%2$.0f colpi da %1$.0f metri", d, raffica_n_), 4.5);
    }
    if (const int tutti = suoi + della_flak + da_terra; tutti) {
        subiti_n_ = z.t - ultimo_subito_ < 4 ? subiti_n_ + tutti : tutti, ultimo_subito_ = z.t, somma.subiti += tutti;
        if (suoi) segna(z, Azione::colpiti, 2, "Ci hanno presi", f(subiti_n_ == 1 ? "un colpo nell'aereo" : "%.0f colpi nell'aereo", subiti_n_), 4.5);
        else if (da_terra) segna(z, Azione::contraerea, 2, "Fuoco da terra", f(subiti_n_ == 1 ? "una pallottola nell'aereo" : "%.0f pallottole nell'aereo", subiti_n_), 4.5);
        else segna(z, Azione::contraerea, 2, "Contraerea", f(subiti_n_ == 1 ? "una scheggia ci ha presi" : "%.0f schegge ci hanno presi", subiti_n_), 4.5);
    }
    // --- la cronaca: i pezzi che se ne vanno, e il resto che ha già un nome
    std::string pezzo;
    for (; eventi_ < z.cronaca.eventi.size(); ++eventi_) {
        const auto& e = z.cronaca.eventi[eventi_];
        const std::string via = dopo(e.testo, "si stacca: ");
        if (e.soggetto == io.numero && !via.empty()) {
            ++somma.pezzi_persi;
            if (pezzo.empty()) pezzo = via;
        }
        if (const auto l = suo(e.soggetto); l != loro_.end() && !via.empty() && l->pezzo.empty()) l->pezzo = via;
    }
    const bool a_pezzi = !io.parti[static_cast<std::size_t>(io.id.fus)].attiva || io.rottame || io.pezzi_attivi() < interi_ / 2;
    if (!pezzo.empty() && !tutto_a_terra_ && !(io.a_terra && a_pezzi)) segna(z, Azione::pezzo, 3, "Perdiamo un pezzo", pezzo, 3.0);
    // --- fuoco, motore, olio
    if (io.fuoco_massimo() > 0.10 && !fuoco_) fuoco_ = true, segna(z, Azione::incendio, 3, z.alto(io.pos) < 6 ? "I rottami bruciano" : "Fiamme a bordo", z.alto(io.pos) < 6 ? "la benzina ha preso sul motore caldo" : io.velocita > 45 ? "l'aria le tiene indietro, finché si scende" : "salgono verso l'abitacolo");
    if (fuoco_ && io.fuoco_massimo() < 0.01) fuoco_ = false;
    if (io.scoppi > 0 && !scoppiato_) scoppiato_ = true, segna(z, Azione::incendio, 3, "Scoppia il serbatoio", z.alto(io.pos) < 6 ? "fra i rottami" : "a " + f("%.0f metri", z.alto(io.pos)), 3);
    for (int n = 0; n < io.quanti_motori(); ++n) {
        const Motore& mo = io.motore_n(n);
        const bool fermo = mo.grippato || mo.biella || !io.parti[static_cast<std::size_t>(io.parte_motore(n))].attiva || (mo.giri < 0.25 * mo.giri0 && !io.a_terra);
        if (!fermo || (zitti_ >> n & 1) || tutto_a_terra_) continue;
        zitti_ |= 1 << n, perso_ = true, segna(z, Azione::motore, 3, io.quanti_motori() > 1 ? "Tace il motore " + io.sede_n(n).nome : "Il motore tace", mo.biella ? "una biella ha sfondato il carter" : mo.grippato ? "grippato" : io.comandi.escluso[static_cast<std::size_t>(n)] ? "gli abbiamo chiuso la benzina" : io.benzina() < 0.5 ? "benzina finita" : "elica ferma, silenzio e vento");
    }
    if (std::max(io.sporco.lenti_olio, io.sporco.vetro_olio) > 0.35 && !olio_) olio_ = true, segna(z, Azione::olio, 2, "Olio sugli occhiali", "si vede appena il muso");
    if (!perde_ && !perso_ && !tutto_a_terra_ && (io.perde_acqua(0.004) || io.perde_olio(0.004))) {
        const bool acqua = io.perde_acqua(0.004);
        perde_ = true, segna(z, Azione::olio, 2, acqua ? "Il radiatore perde" : "Perdiamo olio", acqua ? "una scia bianca, e il motore scalda" : "la pressione scende");
    }
    // --- il pilota
    if (p.vivo && !ferito_ && !tutto_a_terra_ && (p.emorragia > 1e-4 || p.sangue < 4.97)) ferito_ = true, segna(z, Azione::ferita, 3, "Ferito", "il pilota è colpito, ma tiene la barra");
    if (p.vivo && p.coscienza < 0.25 && !svenuto_ && !tutto_a_terra_) svenuto_ = true, segna(z, Azione::ferita, 3, "Sviene", "la barra va dove vuole", 8);
    // --- il volo: si tiene il massimo e lo si scrive quando è passato
    const double kmh = io.velocita * 3.6;
    if (!tutto_a_terra_ && !a_pezzi) {
        if (kmh > 1.30 * vmax_) {
            if (kmh > picco_v_) picco_v_ = kmh, segna(z, Azione::picchiata, kmh > 1.7 * vmax_ ? 2 : 1, "In picchiata", f("fino a %.0f km/h, giù fino a %.0f metri", kmh, std::max(0.0, z.alto(io.pos))), 12);
        } else if (kmh < 1.15 * vmax_) picco_v_ = 0;
        if (io.carico > stretta_ && z.alto(io.pos) > 12 && io.comandabile()) {
            if (io.carico > picco_g_ && io.carico < 12) picco_g_ = io.carico, segna(z, Azione::virata, io.carico > 5.5 ? 2 : 1, "Virata stretta", f("%.1f g a %.0f km/h", io.carico, kmh), 6);
        } else if (io.carico < 3 && picco_g_ > 0) stretta_ = std::max(stretta_, picco_g_ + 0.25), picco_g_ = 0;   // la prossima conta solo se è più stretta
        rasente_ = z.alto(io.pos) < 28 && kmh > 95 && io.comandabile() ? rasente_ + (z.t - (campioni.empty() ? z.t : static_cast<double>(campioni.back().t))) : 0;
        if (rasente_ > 25) rasente_ = -120, segna(z, Azione::radente, 1, "Volo radente", f("a %.0f metri dal suolo", io.pos.z));
    }
    // --- gli avversari
    if (lui && !incontro_)
        if (const double d = norma(lui->pos - io.pos); d < 420 && z.t - da() > 1.0) incontro_ = true, segna(z, Azione::incontro, 1, "Contatto", lui->scheda().nome + f(", %.0f metri", d)).chiuso = true;
    for (auto& l : loro_) {
        const auto& c = z.corpi[static_cast<std::size_t>(l.corpo)];
        if (l.giu || c.lontano) continue;
        if (c.scoppi > 0 && !l.scoppiato && !c.a_terra && z.alto(c.pos) > 8) l.scoppiato = true, segna(z, Azione::nemico_colpito, 3, "Scoppia in aria", c.scheda().nome + f(", a %.0f metri", z.alto(c.pos)));
        if (c.fuoco_massimo() > 0.10 && !l.fuoco && !c.a_terra && z.alto(c.pos) > 8) l.fuoco = true, segna(z, Azione::nemico_colpito, 3, "Nemico in fiamme", c.scheda().nome);
        else if (!l.pezzo.empty() && !c.a_terra) segna(z, Azione::nemico_colpito, 2, "Nemico danneggiato", "perde: " + l.pezzo, 5);
        l.pezzo.clear();
        const auto& pl = z.pilota_di(c.numero);
        if (pl.vivo && !c.rottame && !(c.a_terra && c.velocita < 60 && c.pezzi_attivi() < 40) && !(c.a_terra && c.fermo)) continue;
        l.giu = true, somma.abbattuti += l.nostri > 0;
        const std::string come = l.scoppiato ? "esploso in volo" : !pl.vivo ? "pilota morto: " + pl.causa : !c.a_terra ? "distrutto" : c.rottame || c.pezzi_attivi() < 40 ? "precipitato" : "costretto a terra";
        const auto n = std::count_if(loro_.begin(), loro_.end(), [](const Lui& q) { return q.giu; });
        somma.esito_suo = loro_.size() < 2 ? come : f(n == 1 ? "%.0f giù su %.0f: " : "%.0f a terra su %.0f; l'ultimo: ", static_cast<double>(n), static_cast<double>(loro_.size())) + come;
        segna(z, Azione::nemico_abbattuto, 3, l.nostri == 0 ? "Il nemico cade" : come == "costretto a terra" ? "Costretto a terra" : "Abbattuto", come + ", " + Teatro::piave().dove(c.pos.x, c.pos.y)).pos = {c.pos.x, c.pos.y, std::max(0.0, c.pos.z)};
    }
    // --- il suolo
    if (!in_aria_ && !io.a_terra && !a_pezzi && z.alto(io.pos) > 6)      // staccati: solo da adesso si può atterrare
        in_aria_ = true, a_terra_ = false, segna(z, Azione::partenza, 1, "Decollo", f("%.0f km/h", norma(io.vel) * 3.6)).chiuso = true;
    if (io.a_terra && !a_terra_) a_terra_ = true;
    if (a_terra_ && (a_pezzi || !p.vivo) && rotti_da_ < 0) rotti_da_ = z.t;
    if (!tutto_a_terra_ && rotti_da_ >= 0 && z.t > rotti_da_ + 0.30) tutto_a_terra_ = true, segna(z, Azione::caduta, 3, "Caduti", p.vivo ? "il pilota è vivo fra i rottami" : "pilota morto: " + p.causa), somma.esito = p.vivo ? "aereo distrutto, pilota vivo" : "pilota morto: " + p.causa;
    else if (!tutto_a_terra_ && rotti_da_ < 0 && in_aria_ && a_terra_ && io.a_terra && norma(io.vel) < 3) {
        tutto_a_terra_ = true;
        const bool intero = somma.pezzi_persi == 0, casa = z.linea.nostra(io.pos.x, io.pos.y) == (e_italiana(io.scheda().nazione));
        segna(z, Azione::atterraggio, 2, intero ? "Atterrati" : "Atterraggio di fortuna", casa ? "di qua dalle linee" : "di là dalle linee");
        somma.esito = std::string(intero ? "atterrato" : "atterraggio di fortuna") + (casa ? ", fra i nostri" : ", in mano al nemico");
    }
    if (!tutto_a_terra_ && !p.vivo && somma.esito.empty()) somma.esito = "pilota morto: " + p.causa, segna(z, Azione::ferita, 3, "Il pilota è morto", p.causa, 3);
    if (tutto_a_terra_) sospesi_.clear();
    for (std::size_t k = 0; k < sospesi_.size();)
        if (z.t - sospesi_[k].t > 0.6) momenti.push_back(std::move(sospesi_[k])), sospesi_.erase(sospesi_.begin() + static_cast<std::ptrdiff_t>(k));
        else ++k;
    if (z.t + 1e-9 >= prossimo_) prossimo_ = z.t + 0.1, conta(z);
}

void Registro::chiudi(const Scena& z) {
    if (chiuso_ || z.corpi.empty() || momenti.empty()) return;
    conta(z);
    if (somma.esito.empty()) somma.esito = z.corpi[0].comandabile() ? "in volo" : "fuori combattimento";
    if (somma.esito_suo.empty() && seguito_ >= 0) somma.esito_suo = z.corpi[static_cast<std::size_t>(seguito_)].fuoco_massimo() > 0.05 ? "in fiamme" : "ancora in volo";
    else if (somma.esito_suo.empty() && !loro_.empty()) somma.esito_suo = "rientrato";
    if (!tutto_a_terra_) segna(z, Azione::fine, 1, "Fine del volo", f("%.0f metri", z.corpi[0].pos.z));
    chiuso_ = true;
}

Campione Registro::a(double t) const {
    if (campioni.empty()) return {};
    if (t <= da()) return campioni.front();
    if (t >= static_cast<double>(campioni.back().t)) return campioni.back();
    const auto i = std::upper_bound(campioni.begin(), campioni.end(), t, [](double x, const Campione& c) { return x < static_cast<double>(c.t); });
    const Campione &b = *i, &p = *(i - 1);
    const float k = static_cast<float>((t - static_cast<double>(p.t)) / std::max(1e-6, static_cast<double>(b.t - p.t)));
    Campione r = p;
    auto m = [&](float Campione::* c) { r.*c = p.*c + (b.*c - p.*c) * k; };
    for (auto c : {&Campione::t, &Campione::x, &Campione::y, &Campione::z, &Campione::v, &Campione::g, &Campione::vz, &Campione::giri, &Campione::manetta, &Campione::benzina, &Campione::olio, &Campione::acqua, &Campione::calore, &Campione::sangue, &Campione::coscienza, &Campione::al, &Campione::eq, &Campione::ti, &Campione::nx, &Campione::ny, &Campione::nz, &Campione::distanza}) m(c);
    if (p.chi != b.chi) r.nx = p.nx, r.ny = p.ny, r.nz = p.nz, r.distanza = p.distanza;   // un altro avversario: niente via di mezzo
    const float s = p.qw * b.qw + p.qx * b.qx + p.qy * b.qy + p.qz * b.qz < 0 ? -1.0f : 1.0f;   // la strada corta
    r.qw = p.qw + (s * b.qw - p.qw) * k, r.qx = p.qx + (s * b.qx - p.qx) * k, r.qy = p.qy + (s * b.qy - p.qy) * k, r.qz = p.qz + (s * b.qz - p.qz) * k;
    const float n = std::sqrt(r.qw * r.qw + r.qx * r.qx + r.qy * r.qy + r.qz * r.qz);
    r.qw /= n, r.qx /= n, r.qy /= n, r.qz /= n;
    return r;
}

std::string Registro::ora(double t) const {
    const int s = static_cast<int>(inizio_ora * 3600 + t - da());
    char r[16];
    std::snprintf(r, sizeof r, "%02d:%02d:%02d", s / 3600 % 24, s / 60 % 60, s % 60);
    return r;
}

bool Registro::cielo(double t, Meteo& m) const {
    if (giorno < 0) return false;
    Ordine o;
    o.giorno = giorno, o.tempo = tempo;
    m = o.cielo(solare + t / 3600), m.deriva = m.vento_a(m.base) * t;
    return true;
}

bool Registro::salva(const std::string& percorso) const {
    return scrivi_intero(percorso, [&](std::ofstream& o) {
        o.write("KREG", 4), scrivi(o, VERSO), scrivi(o, static_cast<std::uint32_t>(sizeof(Campione)));
        scrivi(o, aereo), scrivi(o, avversario), scrivi(o, inizio_ora), scrivi(o, giorno), scrivi(o, tempo), scrivi(o, solare);
        scrivi(o, somma.durata), scrivi(o, somma.percorsi), scrivi(o, somma.quota_max), scrivi(o, somma.v_max), scrivi(o, somma.g_max), scrivi(o, somma.g_min), scrivi(o, somma.minima);
        scrivi(o, somma.sparati), scrivi(o, somma.a_segno), scrivi(o, somma.subiti), scrivi(o, somma.pezzi_persi), scrivi(o, somma.abbattuti), scrivi(o, somma.esito), scrivi(o, somma.esito_suo);
        auto elenco = [&](const std::vector<std::string>& v) { scrivi(o, static_cast<std::uint32_t>(v.size())); for (const auto& x : v) scrivi(o, x); };
        elenco(nemici), scrivi(o, missione.titolo), scrivi(o, missione.reparto), scrivi(o, missione.data), scrivi(o, missione.esito), elenco(missione.ordine), elenco(missione.righe), scrivi(o, static_cast<std::uint8_t>(missione.compiuta));
        scrivi(o, missione.casa.x), scrivi(o, missione.casa.y), scrivi(o, missione.casa.z);
        scrivi(o, static_cast<std::uint32_t>(missione.tappe.size()));
        for (const auto& p : missione.tappe) scrivi(o, p.nome), scrivi(o, p.p.x), scrivi(o, p.p.y), scrivi(o, p.p.z);
        scrivi(o, static_cast<std::uint32_t>(missione.lastre.size()));
        for (const auto& l : missione.lastre) scrivi(o, l.t), scrivi(o, l.p.x), scrivi(o, l.p.y), scrivi(o, l.p.z), scrivi(o, l.prua), scrivi(o, l.posto), scrivi(o, l.asse), scrivi(o, l.focale), scrivi(o, l.suolo), scrivi(o, l.mosso), scrivi(o, l.velo), scrivi(o, l.posa), scrivi(o, l.nubi);
        for (const V3& m : {missione.meta, missione.meta_b}) scrivi(o, m.x), scrivi(o, m.y), scrivi(o, m.z);
        scrivi(o, static_cast<std::uint8_t>(missione.nostra)), scrivi(o, static_cast<std::uint32_t>(missione.occupati.size()));
        for (const V3& m : missione.occupati) scrivi(o, m.x), scrivi(o, m.y), scrivi(o, m.z);
        scrivi(o, static_cast<std::uint32_t>(campioni.size()));
        for (const auto& c : campioni) scrivi(o, c);
        scrivi(o, static_cast<std::uint32_t>(momenti.size()));
        for (const auto& m : momenti) scrivi(o, m.t), scrivi(o, m.azione), scrivi(o, m.peso), scrivi(o, m.titolo), scrivi(o, m.testo), scrivi(o, m.dove), scrivi(o, m.pos.x), scrivi(o, m.pos.y), scrivi(o, m.pos.z), scrivi(o, m.mira.x), scrivi(o, m.mira.y), scrivi(o, m.mira.z);
    });
}

Registro Registro::leggi(const std::string& percorso) {
    std::ifstream i(percorso, std::ios::binary);
    if (!i) throw std::runtime_error(percorso + ": non si apre");
    char m[4];
    std::uint32_t v = 0, lato = 0, n = 0;
    if (!i.read(m, 4) || std::memcmp(m, "KREG", 4) != 0) throw std::runtime_error(percorso + ": non è un registro di volo");
    leggi_(i, v), leggi_(i, lato);
    if ((v != VERSO || lato != sizeof(Campione)) && !(v == 6 && lato + 8 == sizeof(Campione))) throw std::runtime_error(percorso + ": registro di un'altra versione");
    Registro r;
    leggi_(i, r.aereo), leggi_(i, r.avversario), leggi_(i, r.inizio_ora), leggi_(i, r.giorno), leggi_(i, r.tempo), leggi_(i, r.solare);
    auto& s = r.somma;
    leggi_(i, s.durata), leggi_(i, s.percorsi), leggi_(i, s.quota_max), leggi_(i, s.v_max), leggi_(i, s.g_max), leggi_(i, s.g_min), leggi_(i, s.minima);
    leggi_(i, s.sparati), leggi_(i, s.a_segno), leggi_(i, s.subiti), leggi_(i, s.pezzi_persi), leggi_(i, s.abbattuti), leggi_(i, s.esito), leggi_(i, s.esito_suo);
    auto quanti = [&](std::uint32_t massimo) { std::uint32_t q = 0; leggi_(i, q); if (q > massimo) throw std::runtime_error(percorso + ": registro guasto"); return q; };
    auto elenco = [&](std::vector<std::string>& e) { e.resize(quanti(200)); for (auto& x : e) leggi_(i, x); };
    auto& g = r.missione;
    std::uint8_t si = 0;
    elenco(r.nemici), leggi_(i, g.titolo), leggi_(i, g.reparto), leggi_(i, g.data), leggi_(i, g.esito), elenco(g.ordine), elenco(g.righe), leggi_(i, si), g.compiuta = si != 0;
    leggi_(i, g.casa.x), leggi_(i, g.casa.y), leggi_(i, g.casa.z);
    g.tappe.resize(quanti(100));
    for (auto& p : g.tappe) leggi_(i, p.nome), leggi_(i, p.p.x), leggi_(i, p.p.y), leggi_(i, p.p.z);
    g.lastre.resize(quanti(500));
    for (auto& l : g.lastre) leggi_(i, l.t), leggi_(i, l.p.x), leggi_(i, l.p.y), leggi_(i, l.p.z), leggi_(i, l.prua), leggi_(i, l.posto), leggi_(i, l.asse), leggi_(i, l.focale), leggi_(i, l.suolo), leggi_(i, l.mosso), leggi_(i, l.velo), leggi_(i, l.posa), leggi_(i, l.nubi);
    for (V3* q : {&g.meta, &g.meta_b}) leggi_(i, q->x), leggi_(i, q->y), leggi_(i, q->z);
    leggi_(i, si), g.nostra = si != 0, g.occupati.resize(quanti(200));
    for (auto& q : g.occupati) leggi_(i, q.x), leggi_(i, q.y), leggi_(i, q.z);
    leggi_(i, n);
    if (n > 2000000) throw std::runtime_error(percorso + ": registro guasto");
    std::error_code e;                 // un numero scritto storto non deve far prendere memoria per campioni che nel file non ci sono
    if (const auto byte = std::filesystem::file_size(percorso, e); !e && static_cast<std::uintmax_t>(n) * lato > byte) throw std::runtime_error("registro troncato");
    r.campioni.resize(n);
    for (auto& c : r.campioni) if (!i.read(reinterpret_cast<char*>(&c), lato)) throw std::runtime_error("registro troncato");      // nella versione 6 mancavano solo i giri degli altri motori, in coda
    leggi_(i, n);
    if (n > 20000) throw std::runtime_error(percorso + ": registro guasto");
    for (std::uint32_t k = 0; k < n; ++k) {
        Momento q;
        leggi_(i, q.t), leggi_(i, q.azione), leggi_(i, q.peso), leggi_(i, q.titolo), leggi_(i, q.testo), leggi_(i, q.dove), leggi_(i, q.pos.x), leggi_(i, q.pos.y), leggi_(i, q.pos.z), leggi_(i, q.mira.x), leggi_(i, q.mira.y), leggi_(i, q.mira.z);
        if (q.azione > Azione::servizio) throw std::runtime_error(percorso + ": registro guasto");
        r.momenti.push_back(std::move(q));
    }
    r.chiuso_ = true;
    return r;
}

}  // namespace kots
