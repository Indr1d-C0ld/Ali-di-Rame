// Il fuoco a terra, quando passa da una cosa all'altra: fusti di benzina che cedono, pozze accese, faville portate dal vento, autocarri, case, erba secca.
// Un fusto nel fuoco non scoppia come una granata: il metallo cede, la benzina calda esce tutta insieme e fa una palla di fuoco che sale. L'onda è poca, il fuoco tanto.
// Un fusto vuoto, pieno di vapori, prende più in fretta di uno pieno [C]. I ritmi sono stime [S; dossier 25].

#include <algorithm>
#include <cmath>

#include "nucleo/scena.hpp"

namespace kots {

namespace {
double lontano(const Cosa& c, V3 p) {                  // m dal bordo, in pianta
    const V3 r{p.x - c.pos.x, p.y - c.pos.y, 0};
    return std::hypot(std::max(0.0, std::abs(punto(r, c.asse())) - c.semi.x), std::max(0.0, std::abs(punto(r, c.fianco())) - c.semi.y));
}
}  // namespace

bool vuoto(const Cosa& c) { return c.tipo == Arredo::fusto && c.seme % 4 == 0; }      // uno su quattro aspetta di tornare indietro [S]

double facile_al_fuoco(Arredo a) {                     // quanto prende presto; 0: terra, sacchi, ferro
    switch (a) {
        case Arredo::fusto: return 3.0;
        case Arredo::tenda: case Arredo::corsia: case Arredo::conica: case Arredo::tendina: case Arredo::rete: return 1.6;
        case Arredo::hangar: return 1.2;
        case Arredo::baracca: case Arredo::autolettiga: case Arredo::traino: case Arredo::autocarro: case Arredo::carro: case Arredo::cassa: case Arredo::catasta: case Arredo::cavalletto: return 0.8;
        case Arredo::mucchio: case Arredo::vagone: return 0.6;
        default: return 0;
    }
}

V3 Scena::vento_basso() const { V3 v = meteo.vento_a(4) + amb.vento; v.z = 0; return v; }

// Quanto è pronta a bruciare l'erba: la stagione, l'umido, la pioggia, il fango, la neve
double Scena::secca(V3 p) const {
    const auto dove = amb.suolo->in(p.x, p.y).tipo;
    if (dove != Terreno::prato && dove != Terreno::arato) return 0;
    if (meteo.neve > 0.5 || meteo.pioggia_a(p) > 0.05) return 0;
    return liscio(150, 190, meteo.anno) * liscio(280, 245, meteo.anno) * liscio(0.75, 0.40, meteo.umido) * (1 - liscio(0.05, 0.4, meteo.fango)) * (dove == Terreno::arato ? 0.6 : 1.0);
}

// Benzina per terra, accesa: si allarga in un momento, brucia finché ce n'è. Tre millimetri di benzina bruciano in un minuto, più o meno [C: 4–5 mm/min]
void Scena::spandi(V3 p, double kg) {
    if (kg < 1) return;
    const auto qui = amb.suolo->in(p.x, p.y);
    const bool acqua = qui.tipo == Terreno::acqua;     // sull'acqua galleggia e si allarga di più
    Incendio i;
    i.p = {p.x, p.y, qui.quota}, i.da = t, i.numero = static_cast<int>(incendi.size()) + 1, i.seme = altrove_.prossimo(), i.che = Incendio::Che::benzina;
    i.massimo = std::clamp(0.42 * std::sqrt(kg) * (acqua ? 1.5 : 1.0), 0.8, 7.0), i.r = 0.4 * i.massimo, i.cresce = i.massimo / 2.5;
    i.dura = std::clamp(35 + 0.55 * kg, 35.0, 150.0) * (acqua ? 0.6 : 1.0);
    // due pozze nello stesso posto ne fanno una più grande
    for (auto& o : incendi)
        if (o.che == Incendio::Che::benzina && (t - o.da < 5 || o.forza(t) > 0.1) && std::hypot(o.p.x - p.x, o.p.y - p.y) < 0.8 * o.massimo) {
            o.massimo = std::min(9.0, std::sqrt(o.massimo * o.massimo + i.massimo * i.massimo)), o.cresce = std::max(o.cresce, i.cresce), o.dura = std::min(400.0, std::max(o.dura, t - o.da + i.dura));
            return;
        }
    incendi.push_back(i);
}

void Scena::accendi_erba(V3 p, double k) {
    const double s = secca(p);
    if (s < 0.05 || altrove_.uniforme() > k * s) return;
    int vive = 0;
    for (const auto& o : incendi) {
        if (o.che != Incendio::Che::erba || o.forza(t) < 0.05) continue;
        if (std::hypot(o.p.x - p.x, o.p.y - p.y) < o.massimo + 2) return;
        ++vive;
    }
    if (vive > 14) return;
    Incendio i;
    i.p = {p.x, p.y, amb.suolo->in(p.x, p.y).quota}, i.da = t, i.numero = static_cast<int>(incendi.size()) + 1, i.seme = altrove_.prossimo(), i.che = Incendio::Che::erba;
    i.r = 0.6, i.massimo = 4 + 16 * s * altrove_.uniforme(0.4, 1.0), i.cresce = 0.05 + 0.13 * s, i.dura = 1.5 * i.massimo / i.cresce;
    incendi.push_back(i);
}

// Il fusto cede: benzina addosso a quello che c'è attorno
void Scena::scoppia_fusto(Cosa& c) {
    const bool vapori = vuoto(c);
    c.rotta = 1, c.bruciato = 1, c.fuoco = 0;
    Botto b;
    b.t = t, b.p = c.pos + V3{0, 0, 0.5}, b.kg = vapori ? 0.10 : 0.05, b.seme = altrove_.prossimo(), b.ferro = 0.15, b.benzina = vapori ? 8 : 130;      // il resto è già bruciato
    botti.push_back(b);
    cronaca.scrivi(5001, "scoppia un fusto di benzina", Evento::Peso::grave);
}

bool Scena::accendi_casa(V3 p, double quanto) {        // il muro non brucia: bruciano i solai, il tetto, il fieno
    if (!carta) return false;
    bool presa = false;
    campagna.ritocca(p, [&](Quadro& q) {
        for (Cosa& c : q.case_) {
            if (presa || c.fuoco > 0 || c.bruciato > 0.3 || (c.tipo != Arredo::casa && c.tipo != Arredo::rudere) || lontano(c, p) > 0.6) continue;
            c.fuoco = quanto, presa = true;
            case_accese.push_back(c.pos);
            cronaca.scrivi(5001, c.foggia == Cosa::Foggia::stalla ? "brucia una stalla" : c.foggia == Cosa::Foggia::chiesa ? "brucia una chiesa" : "brucia una casa", Evento::Peso::grave);
        }
    });
    return presa;
}
void Scena::ogni_casa_accesa(const std::function<void(const Cosa&)>& f) const {
    for (V3 p : case_accese)
        if (const Quadro* q = campagna.pronto(Campagna::quadro(p.x), Campagna::quadro(p.y)))
            for (const Cosa& c : q->case_) if (std::hypot(c.pos.x - p.x, c.pos.y - p.y) < 0.3) { f(c); break; }
}
void Scena::ardono_le_case(double dt) {
    for (std::size_t k = 0; k < case_accese.size();) {
        bool finita = false, trovata = false;
        const V3 p = case_accese[k];
        campagna.ritocca(p, [&](Quadro& q) {
            for (Cosa& c : q.case_) {
                if (trovata || std::hypot(c.pos.x - p.x, c.pos.y - p.y) > 0.3) continue;
                trovata = true;
                const double umido = meteo.pioggia_a(c.pos) > 0.1 ? 0.45 : 1.0, fieno = c.foggia == Cosa::Foggia::stalla || c.foggia == Cosa::Foggia::rustico ? 1.8 : 1.0;
                c.fuoco = c.bruciato < 0.85 ? std::min(1.0, c.fuoco + dt * 0.014 * umido * fieno) : c.fuoco - dt * 0.008;
                c.bruciato = std::min(1.0, c.bruciato + dt * 0.0022 * std::max(0.0, c.fuoco) * fieno);
                if (c.tipo == Arredo::casa && c.bruciato > 0.55) {      // le travi cedono, e il tetto va giù
                    c.tipo = Arredo::rudere, c.rotta = std::max(c.rotta, 0.50), macerie(c), cronaca.scrivi(5001, "il tetto di una casa in fiamme crolla", Evento::Peso::grave);
                    Orma s;
                    s.che = Orma::Che::casa, s.p = c.pos, s.r = c.rotta, s.q = c.bruciato, segna(s);
                }
                if (c.fuoco <= 0) c.fuoco = 0, finita = true;
            }
        });
        if (finita || !trovata) case_accese[k] = case_accese.back(), case_accese.pop_back();
        else ++k;
    }
}

// Due volte al secondo: chi brucia scalda chi ha accanto. Il vento piega le fiamme: sottovento arrivano lontano, sopravvento quasi niente
void Scena::contagio(double dt) {
    struct Fiamma { V3 p; double r, forza; bool faville; const void* chi; };
    static thread_local std::vector<Fiamma> f;
    f.clear();
    auto guarda = [&](const std::vector<Cosa>& cose_) {
        for (const auto& c : cose_) if (c.fuoco > 0.15) f.push_back({c.pos, 0.8 * std::max(c.semi.x, c.semi.y), c.fuoco * std::clamp(0.5 + 0.12 * c.semi.x * c.semi.y, 0.6, 1.8), c.tipo != Arredo::fusto && c.semi.x * c.semi.y > 3, &c});
    };
    for (const auto& b : basi) guarda(b.cose);
    for (const auto& r : retrovie) if (r.montata && r.arde) guarda(r.cose);
    for (const auto& m : mezzi) if (const double k = m.fuoco_massimo(); k > 0.3) f.push_back({m.pos, 0.6 * m.raggio(), 1.1 * k, true, &m});
    for (const auto& v : corpi) if (v.a_terra && !v.lontano) if (const double k = v.fuoco_massimo(); k > 0.4) f.push_back({v.pos, 1.5, 1.2 * k, false, &v});
    for (const auto& i : incendi) if (const double k = i.forza(t); k > 0.1) f.push_back({i.p, i.r, k * (i.che == Incendio::Che::benzina ? 2.2 : i.che == Incendio::Che::erba ? 0.35 : 1.0), false, &i});
    ogni_casa_accesa([&](const Cosa& c) { if (c.fuoco > 0.2) f.push_back({c.pos, 0.8 * std::max(c.semi.x, c.semi.y), 1.5 * c.fuoco, true, &c}); });
    if (f.empty()) return;
    const V3 vento = vento_basso();
    const double tira = std::min(12.0, norma(vento));
    const V3 verso = tira > 0.3 ? unita(vento) : V3{1, 0, 0};
    const double umido = meteo.pioggia > 0.1 ? 0.45 : 1 - 0.4 * liscio(0.6, 1.0, meteo.umido);
    // quanto arriva di un fuoco a d metri dal suo orlo, in direzione u: 0–1
    auto arriva = [&](const Fiamma& a, V3 q, double orlo) {
        const V3 r{q.x - a.p.x, q.y - a.p.y, 0};
        const double d = std::max(0.0, norma(r) - a.r - orlo), giu = norma(r) > 0.1 ? punto(unita(r), verso) : 0.0;
        const double braccio = (3.5 + 3.0 * a.forza) * std::clamp(1 + 0.13 * tira * giu, 0.35, 2.4);
        return d < braccio ? a.forza * (1 - d / braccio) : 0.0;
    };
    for (std::size_t k = 0; k < f.size(); ++k) {
        const Fiamma a = f[k];
        gruppi(a.p, 480, [&](std::vector<Cosa>& gruppo, bool& ancora) {
            for (auto& c : gruppo) {
                const double fa = facile_al_fuoco(c.tipo);
                if (fa <= 0 || c.fuoco > 0 || c.bruciato > 0.3 || c.rotta >= 1 || &c == a.chi || norma(V3{c.pos.x - a.p.x, c.pos.y - a.p.y, 0}) > a.r + 40) continue;
                if (altrove_.uniforme() < dt * 0.032 * arriva(a, c.pos, std::max(c.semi.x, c.semi.y)) * umido * fa * (vuoto(c) ? 1.6 : 1.0)) c.fuoco = 0.08, ancora = true;
            }
        });
        for (auto& m : mezzi) {
            if (&m == a.chi || m.fuoco_massimo() > 0) continue;
            const double q = arriva(a, m.pos, 0.5 * m.raggio());
            if (q <= 0 || altrove_.uniforme() > dt * 0.030 * q * umido * (m.carburante ? 1.6 : 1.0)) continue;
            const int i = m.trova(Organo::telone);
            if (i < 0 && m.trova(Organo::pianale) < 0) continue;          // un pezzo d'artiglieria è di ferro
            m.incendia(i >= 0 ? i : m.trova(Organo::pianale), 0.38), m.fermo = false;
            cronaca.scrivi(m.numero, m.scheda().sigla + ": il fuoco vicino lo raggiunge", Evento::Peso::grave);
        }
        for (auto& v : corpi)
            if (&v != a.chi && v.a_terra && v.fermo && !v.lontano && !v.rottame && v.fuoco_massimo() <= 0 && altrove_.uniforme() < dt * 0.035 * arriva(a, v.pos, 0.35 * v.raggio()) * umido) v.sveglia(), v.incendia(v.id.fus, 0.4);
        for (auto& u : uomini) {
            if (!u.corpo.vivo) continue;
            const double d = norma(V3{u.pos.x - a.p.x, u.pos.y - a.p.y, 0}) - a.r;
            if (d < 9 * a.forza) u.allarme = std::max(u.allarme, 4.0), u.paura = std::max(u.paura, 0.6 * std::min(1.0, a.forza));
            if (d > 0.4 || a.forza < 0.5) continue;
            u.corpo.ustioni += dt * 0.10 * std::min(2.0, a.forza), u.corpo.dolore = std::min(1.0, u.corpo.dolore + dt * 0.5);
            if (u.corpo.ustioni >= 1) u.corpo.vivo = false, u.corpo.coscienza = 0, u.corpo.causa = "le ustioni", cronaca.scrivi(u.numero, u.chi() + ": morto, le ustioni", Evento::Peso::fine);
        }
        if (carta && a.forza > 0.6 && altrove_.uniforme() < dt * 0.010 * umido) {      // la casa accanto: ci arriva il calore, o una lingua di fiamma
            const double g = altrove_.uniforme(-0.7, 0.7), l = a.r + altrove_.uniforme(1.0, 4.0 + 0.8 * tira);
            accendi_casa(a.p + V3{verso.x * std::cos(g) - verso.y * std::sin(g), verso.x * std::sin(g) + verso.y * std::cos(g), 0} * l, 0.06);
        }
        // le faville: tela e legno leggero volano accesi, e cadono sottovento
        if (a.faville && a.forza > 0.6 && tira > 1.5 && umido > 0.5 && altrove_.uniforme() < dt * 0.012 * tira) {
            const double g = altrove_.uniforme(-0.35, 0.35), l = a.r + altrove_.uniforme(6, 8 + 5 * tira);
            const V3 q = a.p + V3{verso.x * std::cos(g) - verso.y * std::sin(g), verso.x * std::sin(g) + verso.y * std::cos(g), 0} * l;
            bool preso = false;
            gruppi(q, 480, [&](std::vector<Cosa>& gruppo, bool& ancora) {
                for (auto& c : gruppo)
                    if (!preso && c.fuoco <= 0 && c.bruciato < 0.3 && c.rotta < 1 && facile_al_fuoco(c.tipo) > 1 && c.tipo != Arredo::fusto && lontano(c, q) < 1.0) preso = true, c.fuoco = 0.05, ancora = true;
            });
            if (!preso) accendi_erba(q, 0.7);
        } else if (a.forza > 0.7 && altrove_.uniforme() < dt * 0.03) accendi_erba(a.p + verso * (a.r + 1.0), 0.8);
    }
}

void Scena::bruciano_le_piante(V3 p, double r) {      // restano i tronchi neri
    std::vector<Orma> nuove;
    campagna.ritocca(p, [&](Quadro& q) {
        for (Pianta& a : q.piante) {
            if (a.tipo == Verde::tronco || a.tipo == Verde::abbattuta || std::hypot(a.p.x - p.x, a.p.y - p.y) > r + 0.5 * a.r || altrove_.uniforme() > 0.12) continue;
            a.tipo = Verde::tronco, a.h = std::max(0.9, 0.5 * a.h), a.r = std::min(0.20, a.r);
            Orma s;
            s.che = Orma::Che::albero, s.p = a.p, s.r = a.h;
            nuove.push_back(s);
        }
    });
    for (auto& s : nuove) segna(s);
}

// Le pozze si allargano, il fuoco d'erba cammina col vento e lascia il nero dietro di sé
void Scena::cammina_il_fuoco(double dt) {
    const V3 vento = vento_basso();
    for (auto& i : incendi) {
        if (i.che == Incendio::Che::termite || i.forza(t) < 0.02) continue;
        if (meteo.pioggia_a(i.p) > 0.3 && i.che == Incendio::Che::erba) i.dura = std::min(i.dura, t - i.da + 8);
        if (i.r < i.massimo) i.r = std::min(i.massimo, i.r + dt * i.cresce);
        if (carta && passi_ % 480 < 8 && t - i.da > 5 && i.che == Incendio::Che::benzina) bruciano_le_piante(i.p, i.r + 0.5);      // l'erba bassa passa in fretta: scotta le viti, non le mangia
        if (i.che == Incendio::Che::benzina && passi_ % 240 < 8)              // il ferro non arde, ma la vernice sì
            for (auto& m : mezzi)
                if (norma(m.pos - i.p) < m.raggio() + i.r)
                    for (std::size_t k = 0; k < m.pezzi.size(); ++k) {
                        const V3 q = m.in_mondo(m.pezzi[k].cg);
                        if (std::hypot(q.x - i.p.x, q.y - i.p.y) < i.r + 0.4 && q.z - i.p.z < 2.6) m.pezzi[k].bruciato = std::min(1.0, m.pezzi[k].bruciato + 0.5 * 0.04 * i.forza(t));
                    }
        if (i.che != Incendio::Che::erba) continue;
        const V3 q = i.p + vento * (dt * 0.035);
        if (const auto s = amb.suolo->in(q.x, q.y); s.tipo == Terreno::prato || s.tipo == Terreno::arato) i.p = {q.x, q.y, s.quota};      // una strada, un fosso, un greto: si ferma
        else i.dura = std::min(i.dura, t - i.da + 6);
        const int chi = -950000 - 40 * i.numero - static_cast<int>(std::hypot(i.p.x, i.p.y) / 6) % 40;      // il nero segue la strada fatta
        auto r = std::find_if(roghi.begin(), roghi.end(), [&](const Rogo& o) { return o.chi == chi; });
        if (r == roghi.end()) roghi.push_back({i.p, i.r, chi, t});
        else r->r = std::max(r->r, i.r);
    }
}

}  // namespace kots
