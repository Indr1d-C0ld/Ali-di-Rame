#include "nucleo/officina.hpp"

#include <algorithm>
#include <cmath>
#include <set>
#include <sstream>

namespace kots {

namespace {
Casuale dadi(std::uint64_t seme, int giorno, int che) {
    Casuale k(seme * 2654435761u + static_cast<std::uint64_t>(giorno) * 69069 + static_cast<std::uint64_t>(che) * 7919 + 39);
    k.uniforme();
    return k;
}
bool si_presenta(const Persona& p) { return p.pilota && p.stato != Stato::caduto && p.stato != Stato::prigioniero && p.stato != Stato::congedo && p.stato != Stato::atteso; }
}  // namespace

Macchina* Officina::trova(int n) {
    for (auto& m : macchine) if (m.numero == n) return &m;
    return nullptr;
}
const Macchina* Officina::numero(int n) const { return const_cast<Officina*>(this)->trova(n); }
const Macchina* Officina::sua(int chi) const {
    for (const auto& m : macchine) if (m.di == chi) return &m;
    return nullptr;
}
int Officina::pronte(int g) const { return static_cast<int>(std::count_if(macchine.begin(), macchine.end(), [&](const Macchina& m) { return m.pronta <= g; })); }
double Officina::usura(const Macchina& m, bool rotativo) { return std::min(2.0, static_cast<double>(m.minuti) / intervallo(rotativo)); }

void Officina::forma(const Fronte& f, int rep, int g, int io) {
    const Reparto& r = Schieramento::piave().reparti[static_cast<std::size_t>(rep)];
    reparto = rep, tipo = r.tipo(g), macchine.clear(), scritte_.clear(), testa_.clear(), prossimo_ = 1, spinto_ = -1, seme_ = f.seme() + static_cast<std::uint64_t>(rep) * 1000003;
    Casuale k = dadi(seme_, g, 1);
    int uomini = 0;
    for (const Persona* p : f.organico(rep)) uomini += si_presenta(*p);
    for (int i = 0; i < std::max(3, uomini + 2); ++i) {                  // un aereo a testa e un paio di scorta [S]
        Macchina m;
        m.numero = prossimo_++, m.pronta = g;
        m.minuti = static_cast<int>(k.uniforme(0, 1300)), m.vita = m.minuti + static_cast<int>(k.uniforme(0, 1500)), m.toppe = static_cast<int>(k.uniforme(0, 9));
        if (i > 1 && k.uniforme() < 0.12) m.pronta = g + 1 + static_cast<int>(k.uniforme(0, 3)), m.guaio = "in riparazione";
        macchine.push_back(m);
    }
    assegna(f, g, io);
}

void Officina::assegna(const Fronte& f, int g, int io) {
    std::vector<int> gente;
    for (const Persona* p : f.organico(reparto)) if (si_presenta(*p)) gente.push_back(p->id);
    std::sort(gente.begin(), gente.end(), [&](int a, int b) { return (a == io) != (b == io) ? a == io : a < b; });      // chi gioca trova la sua
    std::set<int> hanno;
    for (auto& m : macchine) if (m.di >= 0 && (std::find(gente.begin(), gente.end(), m.di) == gente.end() || !hanno.insert(m.di).second)) m.di = -1;
    for (int id : gente) {
        if (hanno.contains(id)) continue;
        Macchina* q = nullptr;
        for (auto& m : macchine) if (m.di < 0 && (!q || (m.pronta <= g) > (q->pronta <= g) || ((m.pronta <= g) == (q->pronta <= g) && m.minuti < q->minuti))) q = &m;
        if (q) q->di = id;
    }
}

int Officina::prende(int chi, int g) const {
    if (const Macchina* m = sua(chi); m && m->pronta <= g) return m->numero;
    const Macchina* q = nullptr;
    for (const auto& m : macchine) if (m.di < 0 && m.pronta <= g && (!q || m.minuti < q->minuti)) q = &m;
    return q ? q->numero : 0;
}

void Officina::rientra(int n, const Danno& d, int g) {
    Macchina* m = trova(n);
    if (!m) return;
    m->minuti += d.minuti, m->vita += d.minuti;
    if (d.persa) {
        const int di = m->di;
        Casuale k = dadi(seme_, g, 100 + n);
        *m = {};
        m->numero = prossimo_++, m->di = di, m->pronta = g + 3 + static_cast<int>(k.uniforme(0, 6)), m->guaio = "deve arrivare dal deposito";
        return;
    }
    m->toppe += d.buchi;
    const int giorni = (d.buchi > 60 ? 4 : d.buchi > 25 ? 3 : d.buchi > 8 ? 2 : d.buchi > 2 ? 1 : 0) + (d.pezzi > 0 ? 2 : 0) + (d.fuori ? 1 : 0);
    if (giorni) m->pronta = std::max(m->pronta, g + giorni), m->guaio = d.fuori ? "è scesa fuori dal campo" : d.pezzi > 0 ? "pezzi da rifare" : "tela e fili da rifare";
}

void Officina::sera(const Fronte& f, int g, int io, bool rotativo) {
    const int oggi = Schieramento::piave().reparti[static_cast<std::size_t>(reparto)].tipo(g + 1);
    if (oggi != tipo) {                                    // aerei nuovi: numeri nuovi
        forma(f, reparto, g + 1, io);
        for (auto& m : macchine) m.minuti = m.vita = m.toppe = 0;
        return;
    }
    std::map<int, Danno> d;
    for (const auto& u : f.oggi()) {
        if (u.reparto != reparto || u.annullata || u.vista) continue;
        for (int id : u.piloti) {
            Danno& x = d[id];
            Casuale k = dadi(seme_, g, 1000 + id + u.id * 13);
            x.minuti += static_cast<int>(std::lround((u.torna - u.parte) * 60 * (u.interrotta ? 0.6 : 1)));
            if (u.scontri > 0 && k.uniforme() < 0.40) x.buchi += 1 + static_cast<int>(-9 * std::log(std::max(1e-6, 1 - k.uniforme())));      // quasi sempre pochi, ogni tanto tanti
        }
    }
    for (const auto& i : f.fatti) if (i.giorno == g) for (const auto& c : i.voci) if (c.che == Cenno::Che::volo && c.chi != io) d[c.chi].minuti += static_cast<int>(c.quanto);
    for (const auto& n : f.cronaca()) if (n.giorno == g && n.altro >= 0 && n.altro != io && (n.che == Notizia::Che::abbattuto || n.che == Notizia::Che::contraerea || n.che == Notizia::Che::costretto)) d[n.altro].persa = true;
    for (const auto& n : f.cronaca()) if (n.giorno == g && n.che == Notizia::Che::incidente) for (int id : {n.chi, n.altro}) if (id >= 0 && id != io) d[id].pezzi += 1;
    for (const auto& [id, x] : d) {
        if (id == io) continue;
        const Persona* p = f.persona(id);
        if (!p || p->reparto != reparto) continue;
        if (const int n = prende(id, g)) rientra(n, x, g);
        else if (const Macchina* m = sua(id); m && x.persa) rientra(m->numero, x, g);
    }
    // le revisioni scadute. Quella di chi gioca aspetta che lo dica lui, ma non per sempre
    for (auto& m : macchine) {
        if (m.pronta <= g + 1) m.guaio.clear();
        if (m.pronta <= g && usura(m, rotativo) >= (m.di == io ? 1.6 : 1.0)) revisiona(m.numero, g, rotativo);
    }
    assegna(f, g + 1, io);
}

bool Officina::revisiona(int n, int g, bool rotativo) {
    Macchina* m = trova(n);
    if (!m || m->pronta > g) return false;
    return m->minuti = 0, m->pronta = g + (rotativo ? 2 : 4), m->guaio = "motore in revisione", true;      // un rotativo si smonta in fretta, un sei cilindri no [S]
}

bool Officina::prima(int n, int g) {
    Macchina* m = trova(n);
    if (!m || m->pronta <= g + 1 || spinto_ == g || m->guaio.find("deposito") != std::string::npos) return false;
    Macchina* altra = nullptr;
    for (auto& q : macchine) if (&q != m && q.pronta > g && q.guaio.find("deposito") == std::string::npos && (!altra || q.pronta < altra->pronta)) altra = &q;
    --m->pronta, spinto_ = g;
    if (altra) ++altra->pronta;
    return true;
}

void Officina::scambia(int n, int chi) {
    Macchina *nuova = trova(n), *vecchia = nullptr;
    for (auto& m : macchine) if (m.di == chi) vecchia = &m;
    if (!nuova || nuova == vecchia) return;
    if (vecchia) vecchia->di = nuova->di;
    nuova->di = chi;
}

std::vector<std::string> Officina::cambiate() {
    std::vector<std::string> r;
    if (reparto < 0) return r;
    const std::string t = "OFFICINA " + std::to_string(reparto) + " " + std::to_string(tipo) + " " + std::to_string(prossimo_) + " " + std::to_string(spinto_) + " " + std::to_string(seme_);
    std::string prima_;                                                  // le macchine perdute non ci sono più: si dice quali sono
    for (const auto& m : macchine) prima_ += " " + std::to_string(m.numero);
    if (t + "|" + prima_ != testa_) testa_ = t + "|" + prima_, r.push_back(testa_);
    for (const auto& m : macchine) {
        std::string q = "MACCHINA " + std::to_string(m.numero) + " " + std::to_string(m.minuti) + " " + std::to_string(m.vita) + " " + std::to_string(m.toppe) + " " + std::to_string(m.pronta) + " " + std::to_string(m.di) + "|" + m.guaio;
        if (scritte_[m.numero] != q) scritte_[m.numero] = q, r.push_back(std::move(q));
    }
    return r;
}

void Officina::riga(const std::string& r) {
    const std::size_t s = r.find(' '), b = r.find('|');
    if (s == std::string::npos || b == std::string::npos || b < s) return;
    std::istringstream i(r.substr(s + 1, b - s - 1)), n(r.substr(b + 1));
    if (r.starts_with("OFFICINA")) {
        int rep = -1, tp = -1, pr = 1, sp = -1;
        std::uint64_t se = 0;
        const auto& sc = Schieramento::piave();
        if (!(i >> rep >> tp >> pr >> sp >> se) || rep < 0 || rep >= static_cast<int>(sc.reparti.size()) || tp < 0 || tp >= static_cast<int>(sc.tipi.size())) return;
        std::vector<Macchina> v;
        for (int k = 0; n >> k && v.size() < 60;) {
            Macchina m;
            if (const Macchina* q = rep == reparto && tp == tipo ? numero(k) : nullptr) m = *q;
            m.numero = k, v.push_back(m);
        }
        if (rep != reparto || tp != tipo) scritte_.clear();
        reparto = rep, tipo = tp, prossimo_ = pr, spinto_ = sp, seme_ = se, macchine = std::move(v), testa_ = r;
    } else {
        Macchina q;
        if (!(i >> q.numero >> q.minuti >> q.vita >> q.toppe >> q.pronta >> q.di) || q.minuti < 0 || q.vita < 0 || q.toppe < 0) return;
        q.guaio = r.substr(b + 1);
        if (Macchina* m = trova(q.numero)) *m = q, scritte_[q.numero] = r;
    }
}

}  // namespace kots
