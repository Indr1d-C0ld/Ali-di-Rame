// Il fronte attorno a chi gioca. I voli del giorno che passano da queste parti si fanno con la fisica vera, pilotati dalle persone che l'ordine nominava;
// i palloni stanno sui loro prati, le artiglierie tirano sulla linea quanto si combatteva quel giorno. E alla fine si racconta all'albo com'è andata.

#include <algorithm>
#include <cstdio>

#include "nucleo/clima.hpp"
#include "nucleo/sortita.hpp"

namespace kots {

namespace {
constexpr double ENTRA = 7600, ESCE = 10500;   // m: un aereo di nove metri a sette chilometri è meno di un punto
constexpr int AL_PIU = 14;                     // quanti d'altri in cielo insieme
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double piano(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
int aereo_di(const std::string& modello) {
    for (int i = 0; i < AEREI_IN_VOLO; ++i) if (modello == file_di(i)) return i;
    return -1;
}
bool nemici(const Velivolo& a, const Velivolo& b) { return e_italiana(a.scheda().nazione) != e_italiana(b.scheda().nazione); }
const char* rosa(V3 d) {
    static constexpr const char* N[8]{"est", "nord-est", "nord", "nord-ovest", "ovest", "sud-ovest", "sud", "sud-est"};
    return N[static_cast<std::size_t>(static_cast<int>(std::lround(std::atan2(d.y, d.x) / (PI / 4)) + 8) % 8)];
}
}  // namespace

// Da lontano un aereo è un punto: si vede se il cielo è chiaro, se non ha il sole dietro, se non sta sotto il proprio muso. E se si guarda da quella parte
bool Sortita::avvista(const Velivolo& io, const Velivolo& lui, double occhi, const Scena& z) const {
    const V3 d = lui.pos - io.pos;
    const double l = norma(d);
    if (l < 60) return true;
    const double lontano = (1700 + 3300 * occhi) * io.vista() * (lui.scheda().biposto() ? 1.15 : 1.0) * z.chiaro(lui, io.pos.z);
    if (l > lontano) return false;
    if (z.amb.meteo && l > 90 && l > lontano * (1 - 0.96 * z.meteo.abbaglio(d))) return false;
    if (z.amb.meteo && z.meteo.velo(io.pos, lui.pos) > 0.8) return false;
    const V3 b = io.q.inversa(d) * (1 / l);
    if (b.x > 0.3 && b.z < -0.42 - 0.25 * b.x) return false;
    if (b.x < -0.35 && b.z < -0.12) return false;
    const bool dietro = b.x < -0.45, in_ala = b.z > 0.35 && b.z < 0.80 && b.x > 0.15 && std::abs(b.y) < 0.75;
    const double turno = std::fmod(z.t * 0.31 + 0.37 * io.numero, 1.0);
    return dietro || in_ala ? turno < 0.18 + 0.35 * occhi : true;
}

// Il carattere e la pratica diventano mano, mira, occhi, nervi
void Sortita::veste(Volante& k, int persona, int dietro, Scena& z) {
    const Persona* p = fronte ? fronte->persona(persona) : nullptr;
    if (!p) return;
    k.persona = persona, k.dietro = dietro;
    vesti(k, *p, dietro >= 0 ? fronte->persona(dietro) : nullptr);
    // il suo segno, o almeno non quello di un altro reparto: il cuore è della 77ª, la stella della 30/J, la fascia della 74/J
    auto& v = z.corpi[S(k.corpo)];
    const int aereo = aereo_di(v.scheda().archivio);
    v.pittura = pittura_di(*p, aereo);
    if (v.pittura == "senza" && p->reparto >= 0) v.pittura = segno_del_reparto(aereo, Schieramento::piave().reparti[S(p->reparto)].sigla);
    if (v.pittura == "barker" && p->reparto >= 0 && Schieramento::piave().reparti[S(p->reparto)].sigla != "66") v.pittura = Schieramento::piave().reparti[S(p->reparto)].sigla == "139" ? "barker_139" : "sq28";      // le fasce vennero col 66, e crebbero col 139
    if (p->reparto >= 0) {             // casa sua, non una direzione qualunque
        const auto& sc = Schieramento::piave();
        const V3 c = sc.luoghi[S(sc.reparti[S(p->reparto)].campo(fronte->giorno()))].p, r = c - v.pos;
        k.a.casa = k.r.casa = std::atan2(r.y, r.x);
    }
}
void Sortita::vesti(Volante& k, const Persona& p, const Persona* o) {
    auto vale = [](const Persona& q, double dote) { return std::clamp(dote * (0.42 + 0.58 * q.esperienza) * (1 - 0.28 * liscio(0.35, 1.0, q.fatica)) * 1.12, 0.04, 0.98); };
    k.a.bravura = p.mano(), k.a.tempra = {vale(p, p.indole.mira), vale(p, p.indole.guida), vale(p, p.indole.occhi), p.indole.coraggio};
    k.a.prudenza = std::clamp(0.15 + 0.8 * p.indole.prudenza, 0.1, 0.95), k.occhi = k.a.tempra.occhi, k.disciplina = k.a.disciplina = p.indole.disciplina;
    if (k.a.pazienza < 1e8) k.a.pazienza *= 0.65 + 0.7 * p.indole.coraggio;
    k.r.nervi = std::clamp(0.15 + 0.55 * p.indole.coraggio + 0.25 * p.esperienza, 0.1, 0.95);
    if (o) k.m.bravura = 0.8 * vale(*o, o->indole.mira) + 0.1, k.occhi = std::max(k.occhi, 0.9 * vale(*o, o->indole.occhi));
    // la maniera: quello che dicono le fonti, e per gli altri un'ombra del carattere
    k.a.maniera.alto = p.maniera.alto >= 0 ? p.maniera.alto : 0.35 * liscio(0.50, 0.90, p.indole.prudenza);
    k.a.maniera.vicino = p.maniera.vicino >= 0 ? p.maniera.vicino : 0.35 * liscio(0.55, 0.95, p.indole.coraggio);
    // quanto infierisce su chi è già vinto: lo dicono le fonti di pochissimi; per gli altri il carattere, e una parte che non si spiega [S]
    const double suo = static_cast<double>((static_cast<unsigned>(p.id) * 2654435761u) >> 16 & 1023u) / 1023.0;
    k.a.accanimento = p.maniera.accanito >= 0 ? p.maniera.accanito : std::clamp(0.02 + 0.28 * p.indole.coraggio + 0.25 * (1 - p.indole.disciplina) + 0.42 * suo - 0.12 * p.indole.prudenza, 0.0, 0.95);
    k.a.maniera.sole = p.maniera.sole >= 0 ? p.maniera.sole : 0.75 * liscio(0.40, 0.90, p.esperienza);         // «col sole alle spalle» stava in tutte le istruzioni: chi ha esperienza lo fa [F la regola, S quanto]
    k.a.maniera.nubi = std::clamp(0.70 * liscio(0.35, 0.85, p.esperienza) * (0.6 + 0.6 * p.indole.prudenza), 0.0, 0.9);
}

// Attaccare o lasciar perdere: quanti sono, chi sta più in alto, che cosa si era venuti a fare, e che tipo è chi comanda
bool Sortita::conviene(Scena& z, const Volante& k, int preda) const {
    const auto &io = z.corpi[S(k.corpo)], &lui = z.corpi[S(preda)];
    if (norma(lui.pos - io.pos) < 450) return true;                                        // è già qui
    int noi = 0, loro = 0;
    for (std::size_t i = 0; i < z.corpi.size(); ++i) {
        const auto& c = z.corpi[i];
        if (c.lontano || c.a_terra || !c.comandabile() || norma(c.pos - lui.pos) > 1300) continue;
        nemici(c, io) ? loro += !c.scheda().biposto() || i == S(preda) : ++noi;
    }
    for (const auto& a : chi_) noi += a.capo == k.corpo && norma(z.corpi[S(a.corpo)].pos - lui.pos) >= 1300;
    const double alto = std::clamp((io.pos.z - lui.pos.z) / 900, -1.0, 1.0), tanti = std::clamp((noi + 1 - loro) / 3.0, -1.0, 1.0);
    const double voglia = (k.che == Impiego::allarme ? 0.85 : k.che == Impiego::pattuglia ? 0.62 : k.che == Impiego::scorta ? 0.35 : 0.18) + 0.5 * (std::max(0.0, k.a.tempra.coraggio) - 0.5) + 0.20 * alto + 0.20 * tanti;
    return z.caso.uniforme() < voglia;
}

// Un volo del giorno segue i suoi ordini: la rotta, il pallone da bruciare, la trincea da mitragliare
void Sortita::in_rotta(Scena& z, Volante& k, Velivolo& v) {
    auto a_casa_ = [&] {
        k.p.prua = k.a.casa, k.p.quota = std::max(700.0, std::min(v.pos.z, 2200.0)), k.p.velocita = 46;
    };
    int colpi = 0;
    for (const auto& a : v.armi) colpi += a.mobile || !a.serve() ? 0 : a.colpi;
    const bool sul_posto = piano(v.pos, k.meta) < 1100 && !k.lavorato;
    if (k.che == Impiego::pallone && sul_posto && colpi > 0) {
        for (const auto& [i, posto] : frenati_)
            if (z.palloni[S(i)].vivo() && piano(z.palloni[S(i)].ancora, k.meta) < 400) {
                if ((k.giri += PASSO) > 170) k.lavorato = true;
                v.comandi = k.p.mitraglia(v, z.palloni[S(i)].pos + V3{0, 0, 1.5}, 330);
                return;
            }
        k.lavorato = true;
    }
    if (k.che == Impiego::assalto && sul_posto && (colpi > 0 || v.bombe > 0) && v.scheda().biposto() == false) {
        if ((k.giri += PASSO) > 75) k.lavorato = true;
        v.comandi = k.p.mitraglia(v, k.meta + V3{30 * std::sin(0.13 * k.giri), 30 * std::cos(0.17 * k.giri), 0}, 420);
        return;
    }
    if ((k.che == Impiego::assalto || k.che == Impiego::bombardamento) && v.scheda().biposto() && v.bombe > 0 && !v.a_terra)
        if (const V3 c = caduta(v, *z.amb.suolo); piano(c, k.meta) < (ordine.scenario ? 45 : 90) && z.t > k.fino_a) {
            v.comandi = k.p.comanda(v), v.comandi.bombe = true, k.fino_a = z.t + 0.5;
            return;
        }
    if (ordine.scenario && k.che == Impiego::bombardamento && !k.lavorato) {
        if (v.bombe <= 0) k.lavorato = true;
        else if (const V3 c = caduta(v, *z.amb.suolo), r = k.meta - c, via = unita(V3{v.vel.x, v.vel.y, 0}); k.passo > 0 && k.passo < k.via.size() && piano(k.via[k.passo], k.meta) < 5) {      // l'ultimo tratto: si porta sul bersaglio il punto dove cadrebbero, così il vento è già nel conto
            if (punto(r, via) > -60) {
                const double l = std::max(250.0, punto(r, via)), storto = punto(r, V3{-via.y, via.x, 0});
                k.p.prua = std::atan2(via.y, via.x) + std::clamp(1.6 * storto / l, -0.5, 0.5), k.p.quota = k.via[k.passo].z, k.p.velocita = 0.82 * v.scheda().storia.vmax_kmh / 3.6;
                v.comandi = k.p.comanda(v), v.comandi.fuoco = false, v.comandi.bombe = false;
                return;
            }
            if (++k.passo; (k.giri += 1) < 2 && k.passo > 1) {      // passato senza sganciare: un giro solo, poi a casa
                k.via.insert(k.via.begin() + static_cast<std::ptrdiff_t>(k.passo), {k.meta + via * 2000 + V3{0, 0, k.via[k.passo - 1].z}, k.via[k.passo - 2], k.via[k.passo - 1]});
            } else k.lavorato = true;
        }
    }
    while (k.passo < k.via.size() && piano(v.pos, k.via[k.passo]) < 650) ++k.passo;
    if (k.passo < k.via.size()) {
        const V3 r = k.via[k.passo] - v.pos;
        k.p.prua = std::atan2(r.y, r.x), k.p.quota = std::max(250.0, k.via[k.passo].z), k.p.velocita = 0.82 * v.scheda().storia.vmax_kmh / 3.6;
    } else a_casa_();
    v.comandi = k.p.comanda(v), v.comandi.fuoco = false, v.comandi.bombe = false;
}

// ---------------------------------------------------------------- chi entra e chi esce

void Sortita::entra(Scena& z, const Uscita& u) {
    const auto& sc = Schieramento::piave();
    const int aereo = aereo_di(sc.tipi[S(u.tipo)].modello);
    const double ora = z.ora(), prua = u.prua(ora);
    V3 p = u.dove(ora);
    const double terra = 250;
    p.z = std::max(p.z, terra);
    if (piano(p, u.via.front()) < 9000) p.z = std::clamp(piano(p, u.via.front()) / 9000 * u.quota, 350.0, u.quota);       // chi è appena partito sta ancora salendo
    const V3 av{std::cos(prua), std::sin(prua), 0}, si{-av.y, av.x, 0};
    int capo = -1;
    const bool biposto = aereo_biposto(aereo) && !(aereo_da_caccia(aereo) && u.che == Impiego::pattuglia);
    for (std::size_t i = 0; i < u.piloti.size(); ++i) {
        const Persona* q = fronte->persona(u.piloti[i]);
        if (!q || q->stato != Stato::attivo || !fronte->persona(u.piloti[i])) continue;
        const double n = static_cast<double>((i + 1) / 2), lato = i % 2 ? 1 : -1;
        const Ruolo_ r = biposto ? Ruolo_::ricognitore : capo < 0 ? Ruolo_::pattuglia : Ruolo_::gregario;
        auto& k = metti_volante(z, aereo, p - av * (55.0 * n) + si * (lato * 60 * n) + V3{0, 0, 30 * n}, prua, r, 0.5);
        k.uscita = u.id, k.che = u.che, k.meta = u.meta, k.capo = capo, k.via.clear(), k.a.pazienza = z.caso.uniforme(120, 260);
        for (std::size_t j = 0; j + 1 < u.via.size(); ++j) if (u.quando[j] > ora) k.via.push_back(u.via[j]);
        veste(k, u.piloti[i], u.dietro[i], z);
        if (biposto) {
            k.r.tappe = k.via;
            if (k.r.tappe.empty() || u.che == Impiego::assalto || u.che == Impiego::bombardamento) k.ruolo = Ruolo_::pattuglia;      // va, sgancia, torna: la rotta la segue da sé
        }
        if (u.che == Impiego::pallone) for (auto& a : z.corpi[S(k.corpo)].armi) if (!a.mobile) a.cartucce = {Munizione::incendiaria, Munizione::ordinaria, Munizione::tracciante};
        if (capo < 0) capo = k.corpo;
    }
    presi_.push_back(u.id);
}

void Sortita::prepara_attorno(Scena& z) {
    const auto& io = z.corpi[0];
    // --- chi siede dietro a chi gioca: un osservatore del reparto, con un nome
    if (io.scheda().biposto() && agente == Agente::nessuno) {
        std::vector<int> die;
        const auto n = fronte->chiama(aereo_nostro(ordine.aereo), file_di(ordine.aereo), 1, io.pos, z.ora(), 0.7, z.caso, &die);
        if (!n.empty()) {
            osservatore_ = die[0];
            const Persona& o = *fronte->persona(die[0]);
            dietro_.bravura = std::clamp(0.10 + 0.9 * o.indole.mira * (0.45 + 0.55 * o.esperienza), 0.15, 0.9);
        }
        if (!n.empty() && io.scheda().secondo_pilota()) secondo_ = n[0];      // un pilota dello stesso reparto, al posto di destra
    }
    prossima_granata_ = z.t + 4;
}

// Ogni due secondi si guarda chi sta arrivando e chi è ormai lontano
void Sortita::attorno(Scena& z) {
    const auto& io = z.corpi[0];
    const auto& sc = Schieramento::piave();
    const double intenso = std::max(Fronte::battaglia(ordine.giorno, true), Fronte::battaglia(ordine.giorno, false));
    // --- le artiglierie. Nei giorni quieti un colpo ogni tanto, di disturbo; il quindici giugno il fronte intero [S]
    if (z.ordini.empty() && z.t > prossima_granata_) {      // senza un fronte dietro (duelli, prove): a caso, come prima
        const double ogni = intenso > 2 ? 1.1 : intenso > 1.2 ? 9 : 38;
        prossima_granata_ = z.t - ogni * std::log(std::max(1e-3, z.caso.uniforme()));
        // un punto della linea che si possa vedere da qui, e poi di qua o di là
        const V3 c = io.pos + V3{z.caso.uniforme(-6500, 6500), z.caso.uniforme(-6500, 6500), 0};
        if (const double d = ordine.linea.dal(c.x, c.y); std::abs(d) < 3800 && piano(c, io.pos) > 500 && z.caso.uniforme() < 1.3 - std::abs(d) / 3800) z.granata(z.giu(c), z.caso.uniforme() < 0.75 ? 0.75 : 5.5);      // da campagna, qualche volta un medio calibro
    }
    if (z.t < guarda_) return;
    guarda_ = z.t + 2;
    // --- i palloni
    for (int i = 0; i < 16; ++i) {
        const V3 p = posto_pallone(i);
        if (piano(p, io.pos) > 9500 || !fronte->pallone_su(i) || std::any_of(frenati_.begin(), frenati_.end(), [&](const auto& f) { return f.second == i; })) continue;
        if (Fronte::si_vola(z.meteo, Impiego::pallone) < 0.35 || z.meteo.sole.z < 0.02) continue;
        if (std::any_of(z.palloni.begin(), z.palloni.end(), [&](const Pallone& q) { return piano(q.ancora, p) < 1500; })) continue;
        const bool alleato = i < 8;
        const double tetto = z.meteo.nubi > 0.8 ? z.meteo.base - 250 : 1e9;
        frenati_.push_back({z.metti_pallone(Pallone::alza_a(alleato ? Pallone::Tipo::avorio : Pallone::Tipo::drachen, alleato, p, std::min(620.0 + 40 * (i % 5), tetto), ordine.seme + 900 + static_cast<std::uint64_t>(i))), i});
    }
    // --- chi se ne va: lontano, o al sicuro oltre l'orizzonte di chi guarda
    int altri = 0;
    for (auto& k : chi_) {
        auto& v = z.corpi[S(k.corpo)];
        if (v.lontano) continue;
        altri += k.uscita >= 0;
        if (k.uscita < 0 || k.contato) continue;
        if (norma(v.pos - io.pos) > ESCE || (v.a_terra && norma(v.vel) < 2 && norma(v.pos - io.pos) > 2500)) v.lontano = v.fermo = true, v.pos = {3e5, 3e5, 50}, v.vel = {}, k.in_salvo = true, k.lasciato = z.t;
    }
    // --- chi arriva
    const double ora = z.ora();
    for (const auto& u : fronte->oggi()) {
        if (altri >= AL_PIU) break;
        if (!u.in_volo(ora) || u.interrotta || u.fatta || u.via.size() < 3 || u.piloti.empty() || aereo_di(sc.tipi[S(u.tipo)].modello) < 0) continue;
        if (u.torna - ora < 0.05 || std::find(presi_.begin(), presi_.end(), u.id) != presi_.end()) continue;
        const V3 p = u.dove(ora);
        if (norma(p - io.pos) > ENTRA || (!decollato_ && piano(p, io.pos) < 1500)) continue;
        if (norma(p - io.pos) < 2600 && z.t > 5) { presi_.push_back(u.id); continue; }      // non si compare davanti agli occhi: quella uscita resta nei conti
        const std::size_t prima = chi_.size();
        entra(z, u), altri += static_cast<int>(chi_.size() - prima);
    }
    // --- chi ha occhi li avvisa: il gregario, o chi siede dietro
    const int g = gregario();
    if (z.t - saluto_ > 45 && (g >= 0 || (io.scheda().biposto() && io.osservatore.vivo)) && decollato_)
        for (auto& k : chi_) {
            const auto& v = z.corpi[S(k.corpo)];
            if (k.uscita < 0 || k.partito || v.lontano || k.contato || k.ruolo == Ruolo_::gregario || norma(v.pos - io.pos) > 3600 || !avvista(io, v, 0.6, z)) continue;
            k.partito = true, saluto_ = z.t;
            int n = 1;
            for (const auto& a : chi_) n += a.capo == k.corpo;
            const std::string dove = std::string(" a ") + rosa(v.pos - io.pos), quanti = v.scheda().biposto() ? (k.nostro ? "un nostro biposto" : "un biposto nemico") : n == 1 ? (k.nostro ? "un nostro caccia" : "un caccia nemico") : (n == 2 ? "due" : n == 3 ? "tre" : n == 4 ? "quattro" : "molti") + std::string(k.nostro ? " dei nostri" : " caccia nemici");
            if (io.scheda().biposto()) osservatore(quanti + dove);
            else dillo("il gregario batte le ali: " + quanti + dove);
            break;
        }
}

// ---------------------------------------------------------------- chi è, e com'è andata

Sortita::Chi Sortita::chi_e(int corpo) const {
    if (corpo == 0) return {fronte ? fronte->voi(aereo_nostro(ordine.aereo)) : -1, osservatore_};
    for (const auto& k : chi_) if (k.corpo == corpo) return {k.persona, k.dietro};
    return {};
}
std::string Sortita::firma(int corpo) const {
    for (const auto& [i, c] : duello_chi_) if (c == corpo && ordine.duello) return ordine.duello->chi[S(i)].nome + ", " + ordine.duello->chi[S(i)].reparto;
    const Persona* p = fronte && chi_e(corpo).persona >= 0 ? fronte->persona(chi_e(corpo).persona) : nullptr;
    if (!p) return {};
    return p->firma() + (p->reparto >= 0 ? ", " + Schieramento::piave().reparti[S(p->reparto)].nome : std::string());
}
int Sortita::gregario() const {
    for (const auto& k : chi_) if (k.ruolo == Ruolo_::gregario && k.uscita < 0 && !k.contato && !k.in_salvo) return k.corpo;
    return -1;
}
int Sortita::in_giro() const {
    int n = 0;
    for (const auto& k : chi_) n += k.uscita >= 0 && !k.contato && !k.in_salvo;
    return n;
}

// Che cosa resta, a terra, di questo volo: solo quello che hanno fatto le nostre bombe e i nostri colpi, e quello che le lastre riportate a casa fanno vedere
void Sortita::danni_a_terra(const Scena& z, const std::function<void(Cenno::Che, double, V3, int)>& metti) const {
    const bool noi = aereo_nostro(ordine.aereo);
    for (const auto& r : z.retrovie) {
        if (!r.montata || r.nostra == noi || r.finta) continue;
        const int n = r.fuori() - r.gia;
        if (n <= 0 || std::none_of(z.colpiti_da_te.begin(), z.colpiti_da_te.end(), [&](V3 q) { return std::any_of(r.cose.begin(), r.cose.end(), [&](const Cosa& c) { return std::hypot(q.x - c.pos.x, q.y - c.pos.y) < 45; }); })) continue;
        if (r.tipo == Retro::batteria && r.chi) metti(Cenno::Che::colpita, 100.0 * n / std::max(1, r.quanti), r.p, -1);
        else if (r.tipo == Retro::deposito && r.chi) metti(Cenno::Che::colpita, 100.0 * n / std::max<double>(n, static_cast<double>(std::count_if(r.cose.begin(), r.cose.end(), [](const Cosa& c) { return c.tipo == Arredo::mucchio; }))), r.p, -1);
        else if (r.tipo == Retro::treno || (r.tipo == Retro::convoglio && !r.marcia.vuoto)) metti(Cenno::Che::carri, n, r.p, r.tipo == Retro::treno || r.marcia.treno ? 1 : 0);
    }
    for (std::size_t i = ordine.compito == Compito::ponte ? 1 : 0; i < z.ponti.size() && i < gia_rotti_.size(); ++i) {      // un ponte che nessuno aveva ordinato di spezzare
        const Ponte& k = z.ponti[i];
        const V3 q = (k.a + k.b) * 0.5;
        if (const int n = k.rotte() - gia_rotti_[i]; n > 0 && k.nostro != noi && std::any_of(z.colpiti_da_te.begin(), z.colpiti_da_te.end(), [&](V3 w) { return std::hypot(w.x - q.x, w.y - q.y) < 90; })) metti(Cenno::Che::spezzata, n, q, -1);
    }
    if (ordine.compito == Compito::colonna && mezzi_fuori_ + blinde_fuori_ > 0) metti(Cenno::Che::carri, mezzi_fuori_ + blinde_fuori_, ordine.meta, 0);
    if (ordine.compito == Compito::ponte && campate_ > 0) metti(Cenno::Che::spezzata, campate_, (ordine.meta + ordine.meta_b) * 0.5, -1);
    if (!lastre.empty() && tornati_)
        for (const auto& a : leggi_lastre(lastre, z.retrovie, noi))
            if (!a.finta && (a.tipo == Retro::batteria || a.tipo == Retro::deposito)) metti(Cenno::Che::scoperta, a.rilievo ? 0.95 : 0.75, a.p, -1);
}

Intervento Sortita::racconta(const Scena& z) const {
    Intervento r;
    r.giorno = ordine.giorno, r.ora = comincia_;
    if (!fronte) return r;
    const auto& sc = Schieramento::piave();
    const bool noi = aereo_nostro(ordine.aereo);
    const int voi = fronte->voi(noi);
    auto metti = [&](Cenno::Che che, int chi, int altro = -1, double quanto = 0, V3 p = {}, double t = 0) { r.voci.push_back({che, chi, altro, quanto, {p.x, p.y, 0}, t / 60}); };
    for (int id : presi_)
        if (std::any_of(chi_.begin(), chi_.end(), [&](const Volante& k) { return k.uscita == id; }))
            for (const auto& u : fronte->oggi()) if (u.id == id) metti(Cenno::Che::uscita, id, u.piloti[0]);
    auto persona_di = [&](int numero) {        // dal numero dell'aereo
        for (std::size_t i = 0; i < z.corpi.size(); ++i) if (z.corpi[i].numero == numero) return chi_e(static_cast<int>(i)).persona;
        return -1;
    };
    // chi l'ha buttato giù: chi l'ha colpito di più, e per ultimo
    auto autore = [&](const Velivolo& v) {
        std::vector<std::pair<int, double>> c;
        for (const auto& q : z.centri)
            if (q.colpito == v.numero && q.tiratore > 0) {
                auto i = std::find_if(c.begin(), c.end(), [&](const auto& x) { return x.first == q.tiratore; });
                if (i == c.end()) c.push_back({q.tiratore, 0.0}), i = c.end() - 1;
                i->second += 1 + 0.02 * q.t;
            }
        int m = -1;
        double d = 0;
        for (const auto& [n, q] : c) if (q > d) d = q, m = n;
        return m;
    };
    Casuale k0(ordine.seme * 6151 + static_cast<std::uint64_t>(ordine.giorno));
    auto sorte = [&](int persona, const Pilota& p, bool alleato, V3 dove, int da, bool giu, double t) {
        if (persona < 0) return;
        const bool di_qua = ordine.linea.nostra(dove.x, dove.y) == alleato;
        const double grave = 1.2 * (1 - p.coscienza) + 0.25 * (5.0 - p.sangue) + 1.5 * p.ustioni + 0.8 * (1 - p.forza_braccia());
        if (!p.vivo) metti(Cenno::Che::cade, persona, da, 0, dove, t);
        else if (giu && !di_qua) metti(Cenno::Che::preso, persona, da, 0, dove, t);
        else if (grave > 0.12) metti(Cenno::Che::ferito, persona, da, std::clamp(10 + 90 * grave, 12.0, 200.0), dove, t);
        else if (giu) metti(Cenno::Che::aereo, persona, da, 0, dove, t);
    };
    // --- gli altri
    for (const auto& k : chi_) {
        if (k.persona < 0) continue;
        const auto& v = z.corpi[S(k.corpo)];
        const bool alleato = k.nostro == noi;
        const double minuti = std::clamp((z.t - k.nato) / 60 + 35, 40.0, 110.0);
        metti(Cenno::Che::volo, k.persona, -1, minuti);
        if (k.dietro >= 0) metti(Cenno::Che::volo, k.dietro, -1, minuti);
        if (k.combattuto) metti(Cenno::Che::scontro, k.persona, -1, 0, {}, z.t);
        if (k.in_salvo) continue;
        const bool perduto = k.contato || !v.comandabile() || v.fuoco_massimo() > 0.3;
        if (!perduto && !v.a_terra) continue;
        const double quando = k.finito_a > 0 ? k.finito_a : z.t;
        int da = persona_di(autore(v));
        if (const Persona* q = da >= 0 && da != voi ? fronte->persona(da) : nullptr; q && alleata(q->parte) == alleato) da = -1;      // un colpo dei nostri, o un urto: non è una vittoria di nessuno
        if (da == voi && alleato == noi) da = -1;
        Pilota p = z.pilota_di(v.numero);
        Pilota o = z.osservatore_di(v.numero);
        V3 dove_p = v.pos, dove_o = v.pos;
        const bool fuori_p = saltato(z, v.numero, 0, &dove_p), fuori_o = saltato(z, v.numero, 1, &dove_o);
        if (!v.a_terra && !v.comandabile() && z.alto(v.pos) > 60) p.vivo &= fuori_p, o.vivo &= fuori_o;           // cade ancora mentre noi andiamo a scrivere: non c'è scampo
        const bool perso = perduto && (v.rottame || !v.a_terra || v.pezzi_attivi() < 60 || !p.vivo);
        if (perso && da >= 0) {
            const bool di_la = ordine.linea.nostra(v.pos.x, v.pos.y) == alleato;      // caduto a casa sua: chi l'ha preso ha solo la sua parola
            metti(Cenno::Che::abbatte, da, k.persona, k0.uniforme() < (di_la && std::abs(ordine.linea.dal(v.pos.x, v.pos.y)) > 2500 ? 0.62 : 0.96) ? 1 : 0, v.pos, quando);
        }
        const bool giu = perso || (v.a_terra && ordine.linea.nostra(v.pos.x, v.pos.y) != alleato);
        sorte(k.persona, p, alleato, dove_p, da, giu, quando);
        if (k.dietro >= 0) sorte(k.dietro, o, alleato, dove_o, da, giu, quando);
    }
    // --- chi gioca
    const auto& io = z.corpi[0];
    int rep = ordine.reparto_n;
    if (rep < 0) for (std::size_t i = 0; i < sc.reparti.size(); ++i) if (ordine.reparto.substr(0, ordine.reparto.find("a Sq")) + "a" == sc.reparti[i].sigla || ordine.reparto == sc.reparti[i].nome) rep = static_cast<int>(i);
    const double minuti = std::max(1.0, (z.t - partito_) / 60);
    metti(Cenno::Che::volo, voi, rep, minuti);
    for (int c : {osservatore_, secondo_}) if (c >= 0) metti(Cenno::Che::volo, c, -1, minuti);
    if (std::any_of(chi_.begin(), chi_.end(), [&](const Volante& k) { return !k.nostro && k.combattuto && k.preda == 0; }) || vittorie) metti(Cenno::Che::scontro, voi, -1, 0, {}, z.t);
    if (!lastre.empty() && ordine.compito == Compito::fotografie && tornati_) metti(Cenno::Che::lastre, osservatore_ >= 0 ? osservatore_ : voi, -1, static_cast<double>(lastre.size()));
    if (ordine.compito == Compito::artiglieria && compiuto_) metti(Cenno::Che::tiro, osservatore_ >= 0 ? osservatore_ : voi, -1, 0, ordine.meta, z.t);
    danni_a_terra(z, [&](Cenno::Che che, double quanto, V3 p, int altro) { metti(che, voi, altro, quanto, p, z.t); });
    if ((ordine.compito == Compito::agente || ordine.compito == Compito::paracadute) && (agente == Agente::al_sicuro || agente == Agente::preso)) metti(Cenno::Che::informatore, voi, ordine.compito == Compito::paracadute, agente == Agente::al_sicuro && compiuto_ && allarme < 1.6 * soglia_, ordine.meta);
    if (ordine.compito == Compito::piccioni && compiuto_) metti(Cenno::Che::rifornito, voi, -1, buoni_, ordine.meta);
    if (ordine.compito == Compito::segnali && compiuto_ && tornati_) metti(Cenno::Che::notizie, voi, -1, 1, ordine.meta);
    if (ordine.compito == Compito::volantini && lanciati_) metti(Cenno::Che::manifesti, voi, -1, 2500.0 * lanciati_, ordine.meta);
    if (const int via = bombe_prima_ - io.bombe; via > 0 && ordine.carico >= 0) {
        const auto& c = io.scheda().carichi[S(ordine.carico)];
        metti(Cenno::Che::bombe, voi, -1, c.peso(bombe_prima_) - c.peso(io.bombe));
    }
    for (std::size_t i = 0; i < z.palloni.size(); ++i) {
        const auto& b = z.palloni[i];
        if (b.vivo()) continue;
        int posto = -1;
        for (const auto& [n, q] : frenati_) if (n == static_cast<int>(i)) posto = q;
        int chi = b.da_chi > 0 ? persona_di(b.da_chi) : posto < 0 ? voi : -1;
        if (chi >= 0) metti(Cenno::Che::pallone, chi, posto, 0, b.ancora, z.t);
    }
    const Esito e = esito(z);
    if (e.perso || io.a_terra) {
        int da = persona_di(autore(io));
        if (const Persona* q = da >= 0 ? fronte->persona(da) : nullptr; q && alleata(q->parte) == noi) da = -1;
        const bool giu = e.perso || ordine.linea.nostra(io.pos.x, io.pos.y) != noi;
        if (giu && da >= 0) metti(Cenno::Che::abbatte, da, voi, 1, io.pos, z.t);
        if (ordine.sul_serio) {
            Pilota p = z.pilota_di(io.numero);
            V3 q = io.pos;
            if (saltato(z, io.numero, 0, &q)) if (const Lancio* l = il_nostro_salto(z)) q = l->p;
            const std::size_t prima = r.voci.size();
            sorte(voi, p, noi, q, da, giu, z.t);
            if (giu && r.voci.size() > prima && r.voci.back().che == Cenno::Che::ferito) metti(Cenno::Che::aereo, voi, da, 0, io.pos, z.t);
        } else if (giu) metti(Cenno::Che::aereo, voi, da, 0, io.pos, z.t);
        if (osservatore_ >= 0) {
            Pilota o = z.osservatore_di(io.numero);
            V3 p = io.pos;
            if (!saltato(z, io.numero, 1, &p) && saltato_) o.vivo = false;       // su un aereo che nessuno guida
            sorte(osservatore_, o, noi, p, da, giu, z.t);
        }
        if (secondo_ >= 0) sorte(secondo_, z.uomo_di(io.numero, 3), noi, io.pos, da, giu, z.t);
    }
    return r;
}

std::vector<std::string> Sortita::nomi(const Intervento& i) const {
    std::vector<std::string> r;
    if (!fronte) return r;
    const int voi = fronte->voi(aereo_nostro(ordine.aereo));
    auto chi = [&](int id) {
        const Persona* p = id >= 0 ? fronte->persona(id) : nullptr;
        return !p ? std::string("ignoto") : p->firma() + (p->reparto >= 0 ? " (" + Schieramento::piave().reparti[S(p->reparto)].nome + ")" : std::string());
    };
    for (const auto& v : i.voci) {
        if (v.che == Cenno::Che::abbatte && v.chi == voi) r.push_back("Abbattuto: " + chi(v.altro) + (v.quanto > 0.5 ? ". Riconosciuto." : ". Nessuno l'ha visto cadere: non vi è riconosciuto."));
        if (v.che == Cenno::Che::abbatte && v.altro == voi) r.push_back("Vi ha abbattuto " + chi(v.chi) + ".");
    }
    for (const auto& k : chi_)
        if (k.ruolo == Ruolo_::gregario && k.uscita < 0 && k.persona >= 0) {
            std::string s = (!aereo_da_caccia(ordine.aereo) ? "Di scorta: " : "Con voi: ") + fronte->persona(k.persona)->firma();
            for (const auto& v : i.voci) {
                if (v.chi == k.persona && v.che == Cenno::Che::cade) s += ", caduto";
                if (v.chi == k.persona && v.che == Cenno::Che::ferito) s += ", ferito";
                if (v.chi == k.persona && v.che == Cenno::Che::preso) s += ", prigioniero";
                if (v.chi == k.persona && v.che == Cenno::Che::abbatte) s += "; ha abbattuto " + chi(v.altro);
            }
            r.push_back(s + ".");
        }
    if (osservatore_ >= 0) r.push_back("Osservatore: " + fronte->persona(osservatore_)->firma() + ".");
    if (secondo_ >= 0) r.push_back("Secondo pilota: " + fronte->persona(secondo_)->firma() + ".");
    int altri = 0;
    for (std::size_t j = 0; j < presi_.size(); ++j) altri += std::any_of(chi_.begin(), chi_.end(), [&](const Volante& k) { return k.uscita == presi_[j]; });
    if (altri) r.push_back(altri == 1 ? "Un altro volo del giorno è passato di qui." : std::to_string(altri) + " altri voli del giorno sono passati di qui.");
    return r;
}

}  // namespace kots
