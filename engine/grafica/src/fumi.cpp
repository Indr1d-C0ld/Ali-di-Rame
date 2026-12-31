// Fumi, fiamme, vapori, scoppi. Ogni sbuffo è un grumo di rumore illuminato dal sole: nessuno è uguale a un altro.

#include <algorithm>
#include <tuple>

#include "grafica/figura.hpp"
#include "grafica/pittore.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/rilievo.hpp"
#include "fili.hpp"

namespace kots {

namespace {
using namespace rampa;
V3 a_caso(Casuale& c) {
    const double z = c.uniforme(-1, 1), f = c.uniforme(0, 2 * PI), r = std::sqrt(1 - z * z);
    return {r * std::cos(f), r * std::sin(f), z};
}
}  // namespace

void Fumi::scoppio(const Scoppio& q, const Meteo& m) {
    Casuale c(q.seme ^ 0x9e3779b97f4a7c15ull);
    const auto id = [&] { return static_cast<std::uint32_t>(c.prossimo() >> 33); };
    const bool sh = q.tipo == Proietto::shrapnel;
    if (sh) {   // il bossolo vuoto prosegue intero, e la spoletta davanti a lui: chi è vicino li vede ruzzolare
        s.push_back({q.p, q.v * 0.93, 0, 9, 0.085, 0.085, 1.0, Fumo::bossolo, id()});
        s.push_back({q.p + unita(q.v) * 0.4, q.v * 1.08 + a_caso(c) * 14, 0, 7, 0.045, 0.045, 1.0, Fumo::bossolo, id()});
    }
    nuvole.push_back(Nuvola::nasce(q, m));
    if (nuvole.size() > 420) nuvole.erase(nuvole.begin());   // le più vecchie sono le più sfatte
}

void Fumi::emetti(const Velivolo& v, double dt) {
    for (auto& n : nuvole) n.rompi(v, dt);
    auto id = [&] { return static_cast<std::uint32_t>(caso_.prossimo() >> 33); };
    auto quante = [&](double al_secondo) {
        const double n = al_secondo * dt;
        return static_cast<int>(n) + (caso_.uniforme() < n - std::floor(n) ? 1 : 0);
    };
    // l'urto e lo strisciare: zolle a ventaglio, polvere che resta; sull'acqua una colonna bianca
    Terra& te = terra_.try_emplace(v.numero, Terra{v.rottame ? v.lavoro_terra : 0.0, 0.0}).first->second;
    if (const double e = v.lavoro_terra - te.lavoro; e > 1800) {
        te.lavoro = v.lavoro_terra;
        if (const double f = v.fuoco_massimo(); f > 0.1)      // chi arriva bruciando sparge braci
            for (int i = std::min(60, static_cast<int>(f * std::sqrt(e) / 4)); i-- > 0;) {
                const double a = caso_.uniforme(0, 2 * PI);
                s.push_back({v.pos + V3{0, 0, 0.4}, V3{std::cos(a), std::sin(a), 0} * caso_.uniforme(1, 9) + V3{0, 0, caso_.uniforme(3, 11)}, 0, caso_.uniforme(0.7, 1.8), 0.035, 0.02, 1.0, Fumo::scintilla, id()});
            }
        const V3 o{v.dove_terra.x, v.dove_terra.y, std::max(0.05, v.dove_terra.z)};
        const bool acqua = v.toccato == Terreno::acqua;
        const double g = std::cbrt(std::min(e, 2.5e6) / 4e4), forte = std::min(17.0, 2.5 + 5.2 * g);
        for (int i = std::min(150, 2 + static_cast<int>(e / 3500)); i-- > 0;) {
            const double a = caso_.uniforme(0, 2 * PI), su = caso_.uniforme(0.35, 1.0);
            s.push_back({o + V3{std::cos(a), std::sin(a), 0} * (0.35 * g), V3{std::cos(a) * (1.1 - su), std::sin(a) * (1.1 - su), su} * (forte * caso_.uniforme(0.45, 1.0)) + V3{v.vel.x, v.vel.y, 0} * 0.15, 0, caso_.uniforme(0.7, 2.2), 0.04 + 0.02 * g, 0.07 + caso_.uniforme(0.02, 0.08) * g, 0.95, acqua ? Fumo::goccia : Fumo::terra, id()});
        }
        for (int i = std::min(34, 1 + static_cast<int>(e / 14000)); i-- > 0;) {
            const double a = caso_.uniforme(0, 2 * PI);
            s.push_back({o + V3{0, 0, 0.2}, V3{std::cos(a), std::sin(a), 0} * caso_.uniforme(0.6, 2.6 * g) + V3{0, 0, caso_.uniforme(0.5, 0.8 + 1.6 * g)} + V3{v.vel.x, v.vel.y, 0} * 0.12, -caso_.uniforme(0.0, 0.05), caso_.uniforme(1.8, 3.0 + 1.8 * g), 0.25 + 0.2 * g, caso_.uniforme(0.7, 1.3) * (0.6 + g), 0.62, acqua ? Fumo::bianco : Fumo::polvere, id()});
        }
    }
    if (const double corre = std::hypot(v.vel.x, v.vel.y); v.mare.scafo && corre > 0.8) {      // la scia di uno scafo: baffi d'acqua dalla prua, spuma dal redan, e dietro la schiuma che resta
        const V3 av = v.q.ruota({1, 0, 0}), fi = v.q.ruota({0, 1, 0});
        const double velo = v.mare.velo, xr = v.scheda().scafo.x_redan, largo = v.scheda().fusoliera.semilarghezza, z = v.mare.pelo + 0.05;
        auto sul_pelo = [&](double x, double y) { V3 p = v.in_mondo({x, y, 0}); p.z = z; return p; };
        for (int i = quante(520 * velo); i-- > 0;) {
            const double l = caso_.uniforme() < 0.5 ? -1 : 1, su = caso_.uniforme(0.3, 1.0), forte = (0.10 + 0.13 * caso_.uniforme()) * corre + 1.0;
            s.push_back({sul_pelo(xr + caso_.uniforme(0.0, 1.3) * (1 - 0.6 * v.mare.plana), l * largo), fi * (l * forte * (1.15 - 0.6 * su)) + av * (0.45 * corre) + V3{0, 0, forte * 0.75 * su}, 0, caso_.uniforme(0.30, 0.85), 0.025, caso_.uniforme(0.04, 0.11) * (0.6 + velo), 0.80, caso_.uniforme() < 0.25 ? Fumo::goccia : Fumo::spuma, id()});
        }
        for (int i = quante(60 * velo); i-- > 0;)        // il velo più fine, che il vento della corsa stira indietro
            s.push_back({sul_pelo(xr - caso_.uniforme(0, 1.5), caso_.uniforme(-0.5, 0.5)) + V3{0, 0, 0.15}, v.vel * 0.30 + V3{0, 0, caso_.uniforme(0.3, 1.4)}, -0.02, caso_.uniforme(0.4, 0.9), 0.10, 0.30 + 0.20 * velo, 0.20, Fumo::spuma, id()});
        for (int i = quante(std::min(16.0, 1.2 + 0.8 * corre)); i-- > 0;) {
            Specchio q;
            q.p = sul_pelo(xr - 0.4 - caso_.uniforme(0, 0.06) * corre, caso_.uniforme(-0.35, 0.35)), q.p.z = v.mare.pelo + 0.01;
            q.vita = 2.0 + 5.0 * velo, q.passo = 0.35 + 0.02 * corre, q.corre = 0.8 + 0.03 * corre, q.forza = 0.25 + 0.35 * velo, q.schiuma = velo > 0.05 ? 0.25 + 0.75 * velo : 0.0, q.largo = 3.5 + 0.12 * corre, q.seme = id();
            cerchio(q);
        }
    }
    if (const double kg = v.vampata - te.vampata; kg > 0.1) {   // la benzina che brucia tutta insieme: volute che da fuoco si fanno fumo. In volo il vento se le porta dietro, a terra salgono
        te.vampata = v.vampata;
        const double g = std::clamp(std::cbrt(kg / 12), 0.30, 1.5);
        const bool alta = !v.a_terra;
        const V3 o{v.dove_vampa.x, v.dove_vampa.y, alta ? v.dove_vampa.z : std::max(0.4 * g, v.dove_vampa.z)}, corre = v.vel * (alta ? 0.72 : 0.12);
        s.push_back({o, v.vel * (alta ? 0.9 : 0.1), 0, 0.07, 0.8 * g, 2.0 * g, 1.0, Fumo::vampa, id()});
        for (int i = 14 + static_cast<int>(46 * g * g); i-- > 0;) {
            const V3 d = a_caso(caso_), w{d.x, d.y, alta ? d.z : std::abs(d.z)};
            const double via = std::cbrt(caso_.uniforme());
            s.push_back({o + w * (0.9 * g * via), corre * caso_.uniforme(0.75, 1.1) + w * (caso_.uniforme(4, 11) * g * via) + V3{0, 0, alta ? 1.0 : caso_.uniforme(1.5, 6) * g}, -caso_.uniforme(0.0, 0.10), caso_.uniforme(1.4, 3.4) * std::sqrt(g), 0.35 * g, caso_.uniforme(1.0, 2.0) * g, 1.0, Fumo::rogo, id(), alta ? 0.6 : caso_.uniforme(1.5, 3.5)});
        }
        for (int i = 6 + static_cast<int>(16 * g); i-- > 0;) {      // spruzzi di benzina accesa, che cadono
            const V3 d = a_caso(caso_);
            s.push_back({o + d * (0.5 * g), corre + d * caso_.uniforme(6, 17) + V3{0, 0, 3}, 0, caso_.uniforme(0.6, 1.7), 0.05, 0.03, 1.0, Fumo::scintilla, id()});
        }
    }
    // Il fuoco addosso. L'aria tira le lingue verso la coda; a terra, ferme, salgono. Ogni focolaio respira per conto suo
    const double corsa = norma(v.vel), fermo = 1 - liscio(5, 22, corsa);
    double brucia = 0;
    for (std::size_t i = 0; i < v.parti.size(); ++i) {
        const auto& p = v.parti[i];
        if (!p.attiva || p.fuoco < 0.05) continue;
        const double g = std::clamp(norma(p.semi), 0.3, 1.2), respiro = 0.70 + 0.55 * trama(v.tempo * 5.5 + static_cast<double>(i) * 3.7, static_cast<double>(i) * 1.3, 641, 2), forza = p.fuoco * g * respiro;
        brucia += p.fuoco * g;
        const auto dove = [&] { return v.in_mondo(p.cg + p.ax * (p.semi.x * caso_.uniforme(-0.95, 0.6)) + p.ay * (p.semi.y * caso_.uniforme(-0.9, 0.9)) + p.az * (p.semi.z * caso_.uniforme(-0.6, 1.0))); };
        for (int k = quante(misto(185, 105, fermo) * forza); k-- > 0;) {
            const V3 resta = v.vel * -caso_.uniforme(0.22, 0.62) + a_caso(caso_) * (1.2 + 0.03 * corsa) + V3{0, 0, misto(1.0, caso_.uniforme(2.2, 5.5), fermo)};      // quanto resta indietro rispetto all'aereo
            const double nato = caso_.uniforme(0, dt), vita = misto(caso_.uniforme(0.10, 0.30), caso_.uniforme(0.30, 0.85), fermo) * (0.7 + 0.5 * p.fuoco);
            s.push_back({dove() + resta * nato, v.vel + resta, nato, vita, (0.05 + 0.07 * g * p.fuoco) * misto(1.0, 1.4, fermo), (0.10 + 0.17 * g * p.fuoco) * misto(1.0, 1.5, fermo), 1.0, Fumo::fiamma, id(), 0, resta});
        }
        if (caso_.uniforme() < 5 * forza * dt)      // brandelli di tela accesi
            s.push_back({dove(), v.vel * caso_.uniforme(0.4, 0.8) + a_caso(caso_) * 2.0, 0, caso_.uniforme(0.4, 1.5), 0.035, 0.02, 1.0, Fumo::scintilla, id()});
    }
    if (brucia > 0.05) {   // la scia: tanti sbuffi per metro di strada, non al secondo, così resta un nastro solo e non una fila di palle
        const double grossa = std::min(1.0, std::sqrt(brucia / 3.5)), al_metro = 1.3 + 1.3 * grossa, tutti = (corsa * al_metro + 13 * grossa * fermo) * dt;
        double scelta = 0;
        for (int k = quante(tutti / dt); k-- > 0;) {
            const Parte* da = nullptr;
            scelta = caso_.uniforme() * brucia;
            for (const auto& p : v.parti)
                if (p.attiva && p.fuoco >= 0.05 && (da = &p, scelta -= p.fuoco * std::clamp(norma(p.semi), 0.3, 1.2)) <= 0) break;
            if (!da) break;
            const double nato = caso_.uniforme(0, dt), dietro = misto(caso_.uniforme(0.09, 0.20), caso_.uniforme(0.15, 0.45), fermo);
            const V3 resta = v.vel * -caso_.uniforme(0.55, 0.75) + a_caso(caso_) * 1.8 + V3{0, 0, misto(0.6, 3.2, fermo)};
            s.push_back({v.in_mondo(da->cg) + resta * nato + a_caso(caso_) * (0.45 * grossa), v.vel + resta, nato - dietro, caso_.uniforme(6.0, 13.0) * (0.55 + 0.45 * grossa), 0.35 + 0.35 * grossa, caso_.uniforme(1.5, 3.2) * (0.45 + 0.65 * grossa), 0.36 + 0.20 * grossa, Fumo::nero, id(), misto(0.3, 1.6, fermo)});
        }
        if (v.fumo_benzina > 0.01)                  // la benzina che cola accesa
            for (int k = quante(std::min(26.0, 90 * v.fumo_benzina)); k-- > 0;)
                s.push_back({v.in_mondo(v.serbatoi.empty() ? V3{} : v.parti[static_cast<std::size_t>(v.serbatoi[0].parte)].cg + V3{-0.3, caso_.uniforme(-0.25, 0.25), -0.4}), v.vel * caso_.uniforme(0.55, 0.9) + a_caso(caso_) * 1.2, 0, caso_.uniforme(0.3, 0.9), 0.030, 0.018, 1.0, Fumo::scintilla, id()});
    }
    if (v.fumo_benzina > 0.003 && v.fuoco_massimo() < 0.2)
        for (int i = quante(std::min(50.0, 700 * v.fumo_benzina)); i-- > 0;)
            s.push_back({v.in_mondo(v.scheda().doppia() && !v.serbatoi.empty() ? v.parti[static_cast<std::size_t>(v.serbatoi[0].parte)].cg + (v.scheda().grande() ? V3{-0.5, caso_.uniforme(-0.7, 0.1), -0.9} : V3{-0.35, caso_.uniforme(-0.3, 0.3), -0.42}) : V3{0.2, caso_.uniforme(-0.2, 0.2), -0.5}), v.vel * 0.55, 0, caso_.uniforme(0.5, 1.3), 0.05, 0.42, 0.45, Fumo::benzina, id()});
    for (int n = 0; n < v.quanti_motori(); ++n) {
        const int quale = v.parte_motore(n);
        if (quale < 0 || !v.parti[static_cast<std::size_t>(quale)].attiva) continue;
        const Motore& mm = v.motore_n(n);
        const double olio = n ? v.altri[static_cast<std::size_t>(n - 1)].olio_perso : v.olio_perso;
        const V3 m = v.in_mondo(v.parti[static_cast<std::size_t>(quale)].cg + V3{-0.3, 0.2, -0.3});
        for (int i = quante(28 * mm.fumo); i-- > 0;) s.push_back({m, v.vel * 0.45, 0, caso_.uniforme(1.5, 3.5), 0.25, 1.7, 0.8, Fumo::grigio, id()});
        const double bolle = mm.acqua0 > 0 && mm.acqua_kg > 0.1 ? std::min(1.6, 9 * mm.perdita_acqua + 22 * mm.vapore) : 0.0;
        if (olio > 0.002)   // l'olio esce in gocce e in velo, e corre lungo la pancia
            for (int i = quante(std::min(90.0, 2200 * olio)); i-- > 0;) s.push_back({m + v.q.ruota({caso_.uniforme(-1.6, 0.1), caso_.uniforme(-0.55, 0.15), caso_.uniforme(-0.25, 0.10)}), v.vel * caso_.uniforme(0.45, 0.80) + V3{0, 0, caso_.uniforme(-1.5, 0.5)}, 0, caso_.uniforme(0.15, 0.5), 0.012, 0.022, 1.0, Fumo::olio, id()});
        for (int i = quante(30 * bolle); i-- > 0;) s.push_back({m + V3{0, 0, 0.6}, v.vel * 0.5, 0, caso_.uniforme(0.6, 1.5), 0.15, 0.95, 0.6, Fumo::bianco, id()});
    }
}

void Fumi::botta(const Velivolo& v, const Botta& b) {
    Casuale c(b.seme);
    const auto id = [&] { return static_cast<std::uint32_t>(c.prossimo() >> 33); };
    const V3 p = v.in_mondo(b.p), d = v.q.ruota(b.dir);
    const double f = static_cast<double>(b.forza);
    auto lancia = [&](int quanti, Fumo tipo, double via, double apre, double vita, double r0, double r1, double denso) {
        for (int i = 0; i < quanti; ++i) s.push_back({p + a_caso(c) * 0.03, v.vel * c.uniforme(0.72, 0.95) + (d + a_caso(c) * apre) * (via * c.uniforme(0.4, 1.0)), 0, vita * c.uniforme(0.6, 1.2), r0, r1 * c.uniforme(0.7, 1.2), denso, tipo, id()});
    };
    switch (b.che) {
        case Botta::Che::tela: lancia(1 + static_cast<int>(3 * f), Fumo::tela, 7, 0.7, 0.7, 0.03, 0.05, 1.0), lancia(1, Fumo::polvere, 3, 0.4, 0.35, 0.03, 0.22, 0.45); break;
        case Botta::Che::legno: lancia(4 + static_cast<int>(6 * f), Fumo::scheggia, 11, 0.9, 0.9, 0.028, 0.034, 1.0), lancia(2, Fumo::polvere, 4, 0.5, 0.4, 0.04, 0.26, 0.5); break;
        case Botta::Che::metallo: lancia(5 + static_cast<int>(6 * f), Fumo::scintilla, 22, 0.8, 0.20, 0.020, 0.012, 1.0), lancia(1, Fumo::lampo, 0, 0, 0.05, 0.05, 0.13, 1.0), lancia(1, Fumo::grigio, 3, 0.4, 0.5, 0.04, 0.30, 0.45); break;
        case Botta::Che::olio: lancia(10 + static_cast<int>(12 * f), Fumo::olio, 6, 0.8, 0.8, 0.018, 0.030, 1.0); break;
        case Botta::Che::benzina: lancia(5, Fumo::benzina, 6, 0.8, 0.6, 0.04, 0.24, 0.6); break;
        case Botta::Che::acqua: lancia(5 + static_cast<int>(3 * f), Fumo::goccia, 7, 0.8, 0.6, 0.03, 0.07, 0.9), lancia(3, Fumo::bianco, 5, 0.6, 0.8, 0.05, 0.42, 0.6); break;
        case Botta::Che::sangue: if (ferite_viste > 0) lancia(4 + static_cast<int>(6 * f), Fumo::sangue, 5, 0.6, 0.5, 0.012, 0.022, 1.0); break;
        case Botta::Che::stoffa: lancia(3, Fumo::polvere, 3, 0.7, 0.35, 0.03, 0.14, 0.6); break;
    }
}

// Un fiotto a ogni battito, o le gocce fini che un colpo si porta dietro
void Fumi::schizzo(const Schizzo& q) {
    if (ferite_viste == 0) return;
    Casuale c(q.seme);
    const int n = q.colpo ? 4 + static_cast<int>(8 * q.litri) : 5;
    for (int i = 0; i < n; ++i) {
        const double k = q.colpo ? c.uniforme(0.25, 1.0) : 1 - 0.09 * i;
        s.push_back({q.p + q.v * (q.colpo ? 0.0 : -0.010 * i), q.v * k + a_caso(c) * (q.colpo ? 0.9 : 0.10), 0, c.uniforme(0.35, 0.8), q.colpo ? 0.008 : 0.011, q.colpo ? 0.018 : 0.014, 1.0, Fumo::sangue, static_cast<std::uint32_t>(c.prossimo() >> 33)});
    }
}

void Fumi::botto(const Botto& b, Terreno dove, double neve) {
    Casuale c(b.seme);
    const auto id = [&] { return static_cast<std::uint32_t>(c.prossimo() >> 33); };
    if (b.vampa) {
        const double g = std::cbrt(b.kg);
        if (b.kg < 0.05) {   // un fucile: un lampo e un filo di fumo
            s.push_back({b.p + b.dir * 0.12, b.dir * 2, 0, 0.05, 0.05, 0.16, 1.0, Fumo::vampa, id()});
            for (int i = 0; i < 3; ++i) s.push_back({b.p + b.dir * (0.15 + 0.12 * i), b.dir * c.uniforme(1.5, 4) + a_caso(c) * 0.3, -0.02, c.uniforme(0.5, 1.1), 0.05, 0.28, 0.45, Fumo::bianco, id()});
            return;
        }
        for (int i = 0; i < 7; ++i) s.push_back({b.p + b.dir * (g * (0.15 + 0.42 * i)) + a_caso(c) * (0.05 * i), b.dir * (30 - 3 * i), 0, c.uniforme(0.05, 0.11), g * (0.45 - 0.03 * i), g * (1.0 - 0.09 * i), 1.0, Fumo::vampa, id()});
        for (int i = 0; i < 13; ++i) s.push_back({b.p + b.dir * (g * 0.30 * i) + a_caso(c) * (0.12 * g), b.dir * c.uniforme(3, 15) + a_caso(c) * 1.3, -c.uniforme(0.02, 0.07), c.uniforme(1.6, 4.2), 0.25 * g, c.uniforme(0.9, 1.9) * g, 0.75, Fumo::bianco, id()});
        return;
    }
    if (b.benzina > 0) {                 // la palla di fuoco: larga 5,8·m^⅓ metri, e dura poco più di un secondo [C: la regola delle sfere di vapore; m in kg]
        const double r = std::min(8.0, 0.85 * std::cbrt(b.benzina)), sale = 2.6 + 0.5 * r;
        s.push_back({b.p + V3{0, 0, 0.6}, {}, 0, 0.08, 0.5 * r, 0.9 * r, 1.0, Fumo::vampa, id()});
        for (int i = 0; i < 34; ++i) s.push_back({b.p + a_caso(c) * (0.35 * r) + V3{0, 0, 0.4 * r}, a_caso(c) * (0.9 * r) + V3{0, 0, sale * c.uniforme(0.6, 1.5)}, -c.uniforme(0, 0.12), c.uniforme(0.5, 1.5), 0.22 * r, c.uniforme(0.35, 0.62) * r, 1.0, Fumo::fiamma, id(), 0.8 * sale});
        for (int i = 0; i < 16; ++i) s.push_back({b.p + a_caso(c) * (0.35 * r) + V3{0, 0, 0.8 * r}, a_caso(c) * (0.4 * r) + V3{0, 0, sale}, -c.uniforme(0.4, 1.3), c.uniforme(8, 18), 0.35 * r, c.uniforme(0.6, 1.1) * r, 0.95, Fumo::nero, id(), c.uniforme(0.8, 1.5) * sale});
        for (int i = 0; i < 14; ++i) {   // benzina accesa che schizza, e un pezzo di lamiera
            const double a = c.uniforme(0, 2 * PI);
            s.push_back({b.p + V3{0, 0, 0.7}, V3{std::cos(a), std::sin(a), c.uniforme(0.7, 2.0)} * c.uniforme(3, 7), 0, c.uniforme(0.7, 1.7), 0.10, 0.06, 1.0, i % 5 ? Fumo::scintilla : Fumo::bossolo, id()});
        }
        return;
    }
    if (dove == Terreno::acqua || b.su.liquido()) return colonna(b, c);
    if (b.su.che == Bagnato::Che::fango && b.kg < 25) return pantano(b, c);
    const double secco = 1 - std::min(1.0, 2.5 * b.su.fango);        // la polvere si alza solo dove è asciutto
    const double g = std::cbrt(b.kg);   // a terra: lampo, terra scagliata in un ventaglio, fumo scuro che resta
    s.push_back({b.p + V3{0, 0, 0.4 * g}, {}, 0, 0.09, 0.6 * g, 1.9 * g, 1.0, Fumo::vampa, id()});
    for (int i = 0; i < 9; ++i) s.push_back({b.p + a_caso(c) * (0.4 * g) + V3{0, 0, 0.5 * g}, a_caso(c) * (2.2 * g) + V3{0, 0, 2.5 * g}, -0.02, c.uniforme(5, 11), 0.4 * g, c.uniforme(1.2, 2.2) * g, 0.95, Fumo::scoppio_nero, id()});
    for (int i = 0; i < 16; ++i) {   // il corpo del getto
        const double q = i / 15.0;
        s.push_back({b.p + a_caso(c) * (0.25 * g) + V3{0, 0, 0.2 * g}, V3{c.uniforme(-1, 1), c.uniforme(-1, 1), 0} * (1.6 * g) + V3{0, 0, (3 + 7.5 * q) * std::sqrt(g)}, 0, c.uniforme(0.9, 1.7), 0.22 * g, (0.50 - 0.20 * q) * g, 0.95, neve > 2 && i % 3 ? Fumo::bianco : dove == Terreno::ghiaia && i % 2 ? Fumo::polvere : Fumo::terra, id()});
    }
    for (int i = 0; i < 26; ++i) {   // getti di terra: ogni braccio è una fila di zolle
        const double a = c.uniforme(0, 2 * PI), alza = c.uniforme(0.9, 2.6);
        const V3 d = unita(V3{std::cos(a), std::sin(a), alza});
        const double v = c.uniforme(5, 14) * std::sqrt(g);
        for (int k = 0; k < 4; ++k) s.push_back({b.p + d * (0.2 * k), d * (v * (1 - 0.18 * k)), 0, c.uniforme(0.7, 1.7), 0.08 * g, (0.36 - 0.06 * k) * g, 0.95, neve > 2 && i % 3 ? Fumo::bianco : dove == Terreno::ghiaia && i % 2 ? Fumo::polvere : Fumo::terra, id()});
    }
    for (int i = 0; i < 10 && secco > 0.2; ++i) {
        const double a = 2 * PI * (i + c.uniforme()) / 12;
        s.push_back({b.p + V3{std::cos(a), std::sin(a), 0.15} * (0.5 * g), V3{std::cos(a), std::sin(a), 0.12} * c.uniforme(5, 9), -0.03, c.uniforme(1.6, 3.6), 0.25 * g, c.uniforme(0.7, 1.2) * g, 0.50 * secco, Fumo::polvere, id()});
    }
    if (b.kg > 2 && b.kg < 25) {         // un colpo di medio calibro entra nel terreno prima di scoppiare: una colonna di terra di una quindicina di metri, e un fumo che il vento porta via con comodo [S]
        for (int i = 0; i < 16; ++i) {
            const double q = i / 15.0;
            s.push_back({b.p + a_caso(c) * (0.25 * g) + V3{0, 0, 0.3 * g}, V3{0, 0, (3 + 6.5 * q) * g} + a_caso(c) * (0.7 * g), 0, c.uniforme(1.8, 3.2), 0.35 * g, c.uniforme(0.7, 1.1) * g, 0.95, neve > 2 && i % 4 == 0 ? Fumo::bianco : Fumo::terra, id()});
        }
        for (int i = 0; i < 8; ++i) s.push_back({b.p + a_caso(c) * (0.5 * g) + V3{0, 0, (0.6 + 0.45 * i) * g}, V3{0, 0, (0.8 + 0.5 * i) * g}, -c.uniforme(0.1, 0.6), c.uniforme(14, 30), 0.6 * g, c.uniforme(1.8, 3.0) * g, 0.75, i % 3 ? Fumo::scoppio_nero : Fumo::polvere, id()});
    }
    if (b.kg < 25) return;
    // Una catasta intera: la palla di fuoco dura due secondi, poi una colonna che si vede da tutto il fronte.
    // Quanto sale: 76·(libbre)^¼ metri, la regola usata per le cariche a terra; il cappello è largo un quinto dell'altezza [S: la formula è citata a memoria]
    const double alto = 76 * std::pow(b.kg * 2.205, 0.25), su = alto / 45;
    for (int i = 0; i < 26; ++i) s.push_back({b.p + a_caso(c) * (0.9 * g) + V3{0, 0, 0.8 * g}, a_caso(c) * (5 * g) + V3{0, 0, 5 * g}, -c.uniforme(0, 0.25), c.uniforme(0.5, 2.1), 0.7 * g, c.uniforme(1.5, 2.6) * g, 1.0, Fumo::fiamma, id(), 2 * su});
    for (int i = 0; i < 16; ++i) {                                                           // il cappello
        const double q = c.uniforme(0.72, 1.0), a = c.uniforme(0, 2 * PI);
        s.push_back({b.p + V3{std::cos(a), std::sin(a), 0} * c.uniforme(0, 1.3 * g) + V3{0, 0, 1.4 * g}, V3{std::cos(a), std::sin(a), 0} * (1.6 * g) + V3{0, 0, 4 * g}, -c.uniforme(0.1, 0.7), c.uniforme(110, 190), 1.1 * g, c.uniforme(0.10, 0.19) * alto, 0.95, i % 4 ? Fumo::scoppio_nero : Fumo::grigio, id(), q * su});
    }
    for (int i = 0; i < 18; ++i)                                                             // il gambo, più sottile e più sporco di terra
        s.push_back({b.p + a_caso(c) * (0.8 * g) + V3{0, 0, 0.9 * g}, V3{0, 0, 2.5 * g}, -c.uniforme(0.2, 3.5), c.uniforme(45, 100), 0.8 * g, c.uniforme(0.035, 0.075) * alto, 0.85, i < 4 ? Fumo::polvere : c.uniforme() < 0.25 ? Fumo::grigio : Fumo::scoppio_nero, id(), (0.02 + 0.045 * i) * su});
    for (int i = 0; i < 34; ++i) {                                                           // casse e proietti che volano, ognuno col suo filo di fumo
        const double a = c.uniforme(0, 2 * PI), alza = c.uniforme(0.5, 2.4), v = c.uniforme(14, 34);
        const V3 d = unita(V3{std::cos(a), std::sin(a), alza});
        s.push_back({b.p + V3{0, 0, 1}, d * v, 0, c.uniforme(2.0, 4.5), 0.22, 0.30, 1.0, i % 3 ? Fumo::scheggia : Fumo::scintilla, id()});
        if (i % 3 == 0) for (int k = 1; k < 7; ++k) s.push_back({b.p + V3{0, 0, 1} + d * (v * 0.10 * k), d * (v * 0.35), -0.10 * k, c.uniforme(2.5, 6), 0.25, c.uniforme(0.8, 1.6), 0.7, Fumo::bianco, id()});
    }
}

// Nell'acqua. I gas alzano una colonna fatta di getti, ognuno alto a modo suo; attorno una corolla bassa; poi tutto ricade in pioggia e resta la schiuma.
// Se il fondo è vicino la colonna è sporca, e porta su ghiaia o fango. Alta una dozzina di metri per radice cubica di chilo [S]
void Fumi::colonna(const Botto& b, Casuale& c) {
    const auto id = [&] { return static_cast<std::uint32_t>(c.prossimo() >> 33); };
    const Bagnato& w = b.su;
    const bool pozza = w.che == Bagnato::Che::pozza;
    const double g = std::cbrt(b.kg), fondo = w.liquido() ? w.fondo : 1.2, sporca = std::clamp(1.05 - fondo / (1.1 * g), pozza ? 0.55 : 0.05, 0.9), z = w.liquido() ? std::max(b.p.z, w.pelo) : b.p.z;
    const V3 o{b.p.x, b.p.y, z};
    const bool lurida = sporca > 0.5 && w.fango > 0.5;      // il fondo di fango in poca acqua: quasi più melma che acqua
    auto che = [&](double chiara) { if (lurida) { const double x = c.uniforme(); return x < 0.72 ? Fumo::torbida : x < 0.92 ? Fumo::melma : Fumo::spuma; } return c.uniforme() < sporca * chiara ? Fumo::torbida : c.uniforme() < 0.35 * sporca ? Fumo::torbida : Fumo::spuma; };
    const double alta = 12.5 * g * (pozza ? 0.65 : 1.0) * c.uniforme(0.85, 1.15), v0 = 5.4 * std::sqrt(alta);
    if (!b.ritardo || fondo < 0.4 * g) s.push_back({o + V3{0, 0, 0.2 * g}, {}, 0, 0.06, 0.4 * g, 1.1 * g, 0.8, Fumo::vampa, id()});
    const int dita = 5 + static_cast<int>(3.99 * c.uniforme());
    for (int d = 0; d < dita; ++d) {
        const double a = 2 * PI * (d + c.uniforme()) / dita, storto = d ? c.uniforme(0.05, 0.24) : 0.03, forte = v0 * (d ? c.uniforme(0.50, 0.92) : 1.0);
        const V3 u = unita(V3{storto * std::cos(a), storto * std::sin(a), 1});
        const int n = 24;
        for (int k = 0; k < n; ++k) {
            const double q = (k + c.uniforme()) / n;          // la punta corre, il piede resta
            s.push_back({o + V3{std::cos(a), std::sin(a), 0} * (0.22 * g) + u * (0.25 * g * q), u * (forte * (0.16 + 0.84 * q)) + a_caso(c) * (0.35 * std::sqrt(g)), 0, c.uniforme(1.3, 2.0) + 1.1 * std::sqrt(g) * (0.4 + 0.6 * q), 0.20 * g, (d ? 0.62 - 0.36 * q : 0.80 - 0.42 * q) * g, 1.0, che(1.1 - 0.7 * q), id()});
        }
    }
    for (int i = 0; i < 22; ++i) {                             // la corolla
        const double a = 2 * PI * (i + c.uniforme()) / 22, alza = c.uniforme(0.45, 1.1);
        s.push_back({o + V3{std::cos(a), std::sin(a), 0.05} * (0.45 * g), unita(V3{std::cos(a), std::sin(a), alza}) * (c.uniforme(3.5, 6.0) * std::sqrt(g)), 0, c.uniforme(0.7, 1.3), 0.12 * g, 0.30 * g, 0.85, che(1.0), id()});
    }
    for (int i = 0; i < 46; ++i) {                             // le gocce grosse, che si vedono una per una
        const double a = c.uniforme(0, 2 * PI);
        s.push_back({o + V3{0, 0, 0.2 * g}, V3{0.32 * c.uniforme() * std::cos(a), 0.32 * c.uniforme() * std::sin(a), 1} * (v0 * c.uniforme(0.35, 1.05)), 0, c.uniforme(1.2, 2.2) + 0.6 * std::sqrt(g), 0.035 + 0.02 * g, 0.03, 1.0, che(0.8), id()});
    }
    for (int i = 0; i < 9; ++i) s.push_back({o + a_caso(c) * (0.6 * g) + V3{0, 0, alta * (0.06 + 0.07 * i)}, a_caso(c) * (0.4 * g) + V3{0, 0, 0.6}, -c.uniforme(0.4, 1.4), c.uniforme(3.0, 6.5), 0.5 * g, c.uniforme(1.1, 2.0) * g, 0.42, Fumo::bianco, id()});      // il vapore che il vento porta via
    if (!b.ritardo) for (int i = 0; i < 3; ++i) s.push_back({o + a_caso(c) * (0.5 * g) + V3{0, 0, (1.2 + 1.3 * i) * g}, V3{0, 0, 2.6 * g} + a_caso(c) * g, -0.25 * (i + 1), c.uniforme(3, 6), 0.5 * g, c.uniforme(0.9, 1.5) * g, 0.42, Fumo::grigio, id()});
    const double largo = pozza ? w.largo * 1.05 : 1e9, corre = std::min(1.25 * std::sqrt(1.1 * g), std::sqrt(G0 * std::max(0.15, fondo)));
    cerchio({o, 0, 7 + 5 * g, 0.9 * g, corre, 1.0, 2.6 * g, largo, id(), sporca > 0.45});
    for (int i = 0; i < 26; ++i) {                             // quello che ricade fa i suoi cerchi
        const double a = c.uniforme(0, 2 * PI), r = g * c.uniforme(0.8, 5.5);
        if (r < largo) cerchio({o + V3{std::cos(a) * r, std::sin(a) * r, 0}, -c.uniforme(1.3, 2.4 + 0.7 * std::sqrt(g)), c.uniforme(1.4, 2.6), 0.22, 0.55, 0.8, c.uniforme(0.10, 0.28), largo - r, id(), false});
    }
}

// Nel fango. La terra bagnata pesa e si tiene insieme: niente polvere, un getto scuro più dritto e più basso, zolle grosse che ricadono con un tonfo, filacce che colano; il fumo resta corto
void Fumi::pantano(const Botto& b, Casuale& c) {
    const auto id = [&] { return static_cast<std::uint32_t>(c.prossimo() >> 33); };
    const double g = std::cbrt(b.kg), molle = b.su.fango;
    if (!b.ritardo) s.push_back({b.p + V3{0, 0, 0.3 * g}, {}, 0, 0.07, 0.5 * g, 1.4 * g, 0.9, Fumo::vampa, id()});
    const int getti = 9 + static_cast<int>(4 * c.uniforme());
    for (int i = 0; i < getti; ++i) {
        const double a = 2 * PI * (i + c.uniforme()) / getti, alza = c.uniforme(1.4, 3.6) + molle, v = c.uniforme(6, 13.5) * std::sqrt(g) * (1 - 0.15 * molle);
        const V3 d = unita(V3{std::cos(a), std::sin(a), alza});
        for (int k = 0; k < 14; ++k) s.push_back({b.p + d * (0.10 * k * g), d * (1.15 * v * (1 - 0.065 * k)) + a_caso(c) * 0.35, 0, c.uniforme(1.2, 2.4) + 0.3 * g, 0.12 * g, (0.17 + 0.026 * k) * g, 1.0, i % 4 == 0 && k % 3 == 0 ? Fumo::torbida : Fumo::melma, id()});
    }
    for (int i = 0; i < 26; ++i) {                             // il corpo del getto: una massa sola, che si sfilaccia salendo
        const double q = i / 25.0;
        s.push_back({b.p + a_caso(c) * (0.22 * g) + V3{0, 0, 0.15 * g}, V3{c.uniforme(-1, 1), c.uniforme(-1, 1), 0} * (1.1 * g) + V3{0, 0, (3.0 + 9.5 * q) * std::sqrt(g)}, 0, c.uniforme(1.2, 2.2) + 0.3 * g, 0.22 * g, (0.52 - 0.24 * q) * g, 1.0, i % 6 ? Fumo::melma : Fumo::torbida, id()});
    }
    for (int i = 0; i < 40; ++i) {                             // schizzi e zolle una per una
        const double a = c.uniforme(0, 2 * PI);
        s.push_back({b.p + V3{0, 0, 0.1}, unita(V3{std::cos(a), std::sin(a), c.uniforme(0.5, 3.0)}) * (c.uniforme(5, 15) * std::sqrt(g)), 0, c.uniforme(1.0, 2.4), 0.03 + 0.05 * g * c.uniforme(), 0.05 + 0.04 * g, 1.0, i % 5 ? Fumo::melma : Fumo::torbida, id()});
    }
    for (int i = 0; i < 6; ++i) s.push_back({b.p + a_caso(c) * (0.35 * g) + V3{0, 0, (0.5 + 0.3 * i) * g}, a_caso(c) * (0.9 * g) + V3{0, 0, 2.4 * g}, -0.04 * i, c.uniforme(4, 9), 0.4 * g, c.uniforme(1.0, 1.8) * g, 0.85, i % 3 ? Fumo::scoppio_nero : Fumo::grigio, id()});
    for (int i = 0; i < 3; ++i) s.push_back({b.p + a_caso(c) * (0.4 * g) + V3{0, 0, 0.4 * g}, V3{0, 0, 0.5}, -c.uniforme(0.8, 1.6), c.uniforme(3, 6), 0.3 * g, c.uniforme(0.8, 1.2) * g, 0.30, Fumo::bianco, id()});      // la buca calda fuma
}

void Fumi::impatto(const Impatto& i, const Meteo& m) {
    using Su = Impatto::Su;
    Casuale c(i.seme);
    const auto id = [&] { return static_cast<std::uint32_t>(c.prossimo() >> 33); };
    const double v = norma(i.v);
    const V3 d = v > 1 ? i.v * (1 / v) : V3{0, 0, -1}, via{d.x, d.y, std::abs(d.z)}, contro = d * -1.0;       // via: dove schizza in avanti; contro: da dove è venuta
    const bool pozza = i.sotto.che == Bagnato::Che::pozza, molle = i.sotto.che == Bagnato::Che::fango, liquido = pozza || i.su == Su::acqua;
    if (liquido) {                       // uno zampillo sottile, dritto; chi arriva di striscio alza una lama lunga in avanti
        const double taglio = v > 1 ? std::clamp(-d.z, 0.0, 1.0) : 1.0, forte = i.scheggia ? 0.45 : 1.0, basso = i.sotto.fondo < 0.25 ? 0.7 : 1.0;
        const Fumo che = pozza || i.sotto.fondo < 0.12 ? Fumo::torbida : Fumo::spuma;
        const V3 o = i.p + V3{0, 0, 0.03}, avanti = V3{d.x, d.y, 0} * (2.6 * (1 - taglio));
        const int n = i.scheggia ? 4 : 11;
        for (int k = 0; k < n; ++k) {
            const double q = (k + 0.5) / n;
            s.push_back({o + avanti * (0.05 * k), V3{c.uniforme(-0.22, 0.22), c.uniforme(-0.22, 0.22), (1.2 + 5.2 * q) * basso} * forte + avanti * (0.5 + q), 0, 0.40 + 0.75 * q * forte, 0.05, (0.17 - 0.10 * q) * (0.5 + 0.5 * forte), 1.0, che, id()});
        }
        if (!i.scheggia) for (int k = 0; k < 6; ++k) { const double a = c.uniforme(0, 2 * PI); s.push_back({o, V3{std::cos(a), std::sin(a), c.uniforme(1.0, 2.0)} * c.uniforme(0.8, 1.6) + avanti * 0.5, 0, c.uniforme(0.3, 0.6), 0.035, 0.03, 1.0, che, id()}); }      // la coroncina
        cerchio({V3{i.p.x, i.p.y, std::max(i.p.z, i.sotto.pelo)}, 0, i.scheggia ? 1.6 : 3.6, i.scheggia ? 0.14 : 0.24, i.scheggia ? 0.40 : 0.60, i.scheggia ? 0.6 : 1.0, i.scheggia ? 0.06 : 0.26, pozza ? i.sotto.largo : 1e9, id(), pozza});
        return;
    }
    if (molle) {                         // un tonfo: una corona di melma bassa, qualche filaccia, nessuna polvere
        const int n = i.scheggia ? 2 : 9;
        for (int k = 0; k < n; ++k) {
            const double a = c.uniforme(0, 2 * PI), su = c.uniforme(1.0, 3.2);
            s.push_back({i.p + V3{0, 0, 0.04}, V3{std::cos(a), std::sin(a), 0} * c.uniforme(0.3, 1.1) + V3{0, 0, su} + via * 0.5, 0, 0.30 + 0.17 * su, 0.05, i.scheggia ? 0.07 : c.uniforme(0.07, 0.16), 1.0, Fumo::melma, id()});
        }
        return;
    }
    if (i.scheggia) {                    // un grammo o dieci di ferro: un puntino di terra, e basta
        s.push_back({i.p + V3{0, 0, 0.05}, V3{d.x, d.y, 0} * 0.8 + V3{0, 0, c.uniforme(1.0, 2.6)}, 0, c.uniforme(0.25, 0.6), 0.04, 0.15, 0.9, i.su == Su::pietra ? Fumo::polvere : m.neve > 2 ? Fumo::bianco : Fumo::terra, id()});
        return;
    }
    switch (i.su) {
        case Su::acqua:                  // uno zampillo dritto, più alto della terra
            for (int k = 0; k < 7; ++k) s.push_back({i.p + V3{0, 0, 0.05}, V3{c.uniforme(-0.35, 0.35), c.uniforme(-0.35, 0.35), 2.0 + 0.75 * k} + via * 0.5, 0, 0.35 + 0.08 * k, 0.06, 0.20 - 0.015 * k, 0.95, Fumo::goccia, id()});
            s.push_back({i.p, {0, 0, 0.3}, 0, 0.7, 0.15, 0.55, 0.45, Fumo::bianco, id()});
            break;
        case Su::pietra:                 // polvere chiara, schegge di sasso, qualche favilla
            for (int k = 0; k < 3; ++k) s.push_back({i.p + V3{0, 0, 0.08}, V3{c.uniforme(-0.8, 0.8), c.uniforme(-0.8, 0.8), c.uniforme(0.8, 1.8)} + contro * 0.8, -0.03, c.uniforme(0.7, 1.6), 0.08, 0.42, 0.65, Fumo::polvere, id()});
            for (int k = 0; k < 3; ++k) s.push_back({i.p, a_caso(c) * 2.5 + V3{0, 0, 2.5} + contro * 1.5, 0, c.uniforme(0.3, 0.7), 0.04, 0.04, 1.0, k ? Fumo::polvere : Fumo::scintilla, id()});
            break;
        case Su::legno:
            for (int k = 0; k < 5; ++k) s.push_back({i.p, contro * c.uniforme(1.5, 4) + a_caso(c) * 1.2, 0, c.uniforme(0.4, 1.0), 0.05, 0.04, 1.0, Fumo::scheggia, id()});
            s.push_back({i.p, contro * 0.6, -0.02, 0.8, 0.06, 0.26, 0.4, Fumo::polvere, id()});
            break;
        case Su::tela:
            for (int k = 0; k < 2; ++k) s.push_back({i.p, d * c.uniforme(0.5, 1.8) + a_caso(c) * 0.6, 0, c.uniforme(0.4, 0.9), 0.05, 0.04, 1.0, Fumo::tela, id()});
            break;
        case Su::ferro:                  // un lampo e quattro faville
            s.push_back({i.p + contro * 0.05, {}, 0, 0.04, 0.05, 0.13, 1.0, Fumo::lampo, id()});
            for (int k = 0; k < 4; ++k) s.push_back({i.p, contro * c.uniforme(2, 5) + a_caso(c) * 2.4, 0, c.uniforme(0.12, 0.4), 0.03, 0.01, 1.0, Fumo::scintilla, id()});
            break;
        case Su::terra: {
            zolla(i.p, i.seme);
            const double secco = (1 - liscio(0.02, 0.35, m.fango)) * (m.pioggia > 0.05 ? 0 : 1);       // terra asciutta: la polvere resta in aria; col fango no
            if (m.neve > 2) for (int k = 0; k < 4; ++k) s.push_back({i.p + V3{0, 0, 0.1}, V3{c.uniforme(-0.8, 0.8), c.uniforme(-0.8, 0.8), c.uniforme(1.5, 3.5)}, 0, c.uniforme(0.4, 0.9), 0.08, 0.32, 0.9, Fumo::bianco, id()});
            else if (secco > 0.3) for (int k = 0; k < 2; ++k) s.push_back({i.p + V3{0, 0, 0.2}, V3{c.uniforme(-0.4, 0.4), c.uniforme(-0.4, 0.4), 0.9} + via * 0.6, -0.04, c.uniforme(1.6, 3.4), 0.15, 0.85, 0.45 * secco, Fumo::polvere, id()});
            break;
        }
    }
}

void Fumi::zolla(V3 p, std::uint64_t seme) {
    Casuale c(seme);
    const auto id = [&] { return static_cast<std::uint32_t>(c.prossimo() >> 33); };
    for (int i = 0; i < 4; ++i) s.push_back({p + V3{0, 0, 0.05 + 0.12 * i}, V3{c.uniforme(-0.7, 0.7), c.uniforme(-0.7, 0.7), c.uniforme(2.5, 4.5)}, 0, c.uniforme(0.35, 0.8), 0.05, 0.24 - 0.03 * i, 0.95, Fumo::terra, id()});
    s.push_back({p + V3{0, 0, 0.15}, {0, 0, 0.7}, -0.05, c.uniforme(1.0, 2.0), 0.12, 0.60, 0.5, Fumo::polvere, id()});
}

void Fumi::emetti(const Mezzo& m, double dt) {
    auto id = [&] { return static_cast<std::uint32_t>(caso_.prossimo() >> 33); };
    auto quante = [&](double al_secondo) {
        const double n = al_secondo * dt;
        return static_cast<int>(n) + (caso_.uniforme() < n - std::floor(n) ? 1 : 0);
    };
    const V3 su{0, 0, 1};
    for (std::size_t i = 0; i < m.pezzi.size(); ++i) {
        const auto& p = m.pezzi[i];
        if (p.fuoco < 0.05) continue;
        const Sede q = m.sede(static_cast<int>(i));
        const double g = std::clamp(norma(p.semi), 0.25, 1.1);
        auto dove = [&] { return q.mondo(p.cg + V3{p.semi.x * caso_.uniforme(-0.95, 0.95), p.semi.y * caso_.uniforme(-0.95, 0.95), p.semi.z * caso_.uniforme(-0.6, 1.0)}); };
        for (int k = quante(62 * p.fuoco * g); k-- > 0;) s.push_back({dove(), V3{caso_.uniforme(-0.5, 0.5), caso_.uniforme(-0.5, 0.5), caso_.uniforme(2.0, 4.2)} + m.vel * 0.7, 0, caso_.uniforme(0.22, 0.60), 0.08 + 0.07 * g, 0.14 + 0.24 * g * p.fuoco, 1.0, Fumo::fiamma, id()});
        for (int k = quante(7 * p.fuoco * g); k-- > 0;) s.push_back({dove() + su * (0.7 * g), V3{caso_.uniforme(-0.4, 0.4), caso_.uniforme(-0.4, 0.4), caso_.uniforme(2.2, 3.8)}, -caso_.uniforme(0.1, 0.35), caso_.uniforme(4.0, 9.0), 0.30, caso_.uniforme(1.2, 2.5) * g, 0.95, Fumo::nero, id()});
    }
    const int r = m.trova(Organo::radiatore);
    if (r >= 0 && m.intero(r) && m.acqua > 0.3 && (m.perdita_acqua > 0.005 || m.calore > 1.0))   // l'acqua se ne va in vapore
        for (int k = quante(m.calore > 0.6 ? 24 : 7); k-- > 0;) s.push_back({m.sede(r).mondo(m.pezzi[static_cast<std::size_t>(r)].cg + V3{0.08, caso_.uniforme(-0.2, 0.2), caso_.uniforme(-0.2, 0.3)}), V3{0, 0, 1.5} + m.vel * 0.6, 0, caso_.uniforme(0.6, 1.6), 0.10, 0.62, 0.6, Fumo::bianco, id()});
    if (m.acceso && m.giri > 200) {
        const int s_ = m.trova(Organo::marmitta);
        if (s_ >= 0 && m.intero(s_)) {
            int rotti = 0;
            for (bool c : m.cilindri) rotti += !c;
            for (int k = quante(5 + 10 * m.gas + 14 * rotti); k-- > 0;) s.push_back({m.sede(s_).mondo(m.pezzi[static_cast<std::size_t>(s_)].cg - V3{1.0, -0.1, 0.03}), m.vel * 0.4 + m.q.ruota({-1.2, 0, 0.3}), 0, caso_.uniforme(0.8, 1.8), 0.05, 0.42, 0.30 + 0.2 * rotti, rotti ? Fumo::nero : Fumo::grigio, id()});
        }
    }
    const double v = norma(m.vel);
    if (v > 1.5)   // la strada bianca si alza dietro le ruote
        for (const auto& w : m.ruote)
            if (m.intero(w.pezzo))
                for (int k = quante(2.2 * v * (w.motrice ? 1.0 : 0.5)); k-- > 0;) {
                    V3 a = m.sede(w.pezzo).mondo(m.pezzi[static_cast<std::size_t>(w.pezzo)].cg);
                    a.z -= w.raggio - 0.05;
                    s.push_back({a, m.vel * 0.25 + V3{caso_.uniforme(-0.5, 0.5), caso_.uniforme(-0.5, 0.5), caso_.uniforme(0.2, 0.9)}, 0, caso_.uniforme(1.4, 3.6), 0.12, caso_.uniforme(0.7, 1.4), 0.45, Fumo::polvere, id()});
                }
    if (m.art.c_e && m.art.fumo > 0.03)   // dalla culatta aperta esce il fumo
        for (int k = quante(18 * m.art.fumo * m.art.otturatore); k-- > 0;) s.push_back({m.culatta(), m.verso_canna() * -1.2 + V3{0, 0, 0.5}, 0, caso_.uniforme(0.7, 1.8), 0.06, 0.48, 0.45, Fumo::grigio, id()});
}

void Fumi::avanza(double dt, V3 vento, const Meteo* m) {
    const V3 scarto = m ? vento - m->vento_a(400) : vento;
    for (auto& n : nuvole) n.passo(dt, m ? m->vento_a(std::max(2.0, n.p.z - quota_vera(n.p.x, n.p.y))) + scarto : vento);
    std::erase_if(nuvole, [](const Nuvola& n) { return n.svanita(); });
    for (auto& a : s) {
        a.eta += dt;
        const bool pesante = a.tipo == Fumo::terra || a.tipo == Fumo::spuma || a.tipo == Fumo::torbida || a.tipo == Fumo::melma || a.tipo == Fumo::scheggia || a.tipo == Fumo::goccia || a.tipo == Fumo::scintilla || a.tipo == Fumo::bossolo || a.tipo == Fumo::sangue;
        const double k = a.tipo == Fumo::bossolo ? 0.35 : a.tipo == Fumo::fiamma ? 1.5 : a.tipo == Fumo::rogo ? 2.4 : pesante ? 0.7 : a.tipo == Fumo::tela ? 2.6 : 1.9;
        a.v += (vento - a.v) * std::min(1.0, k * dt), a.p += a.v * dt;
        if (a.tipo == Fumo::nero) a.p.z += 0.5 * dt;
        if (a.sale > 0 && a.eta > 0) a.p.z += a.sale * std::exp(-a.eta / 45) * dt;
        if (pesante && a.eta > 0) a.v.z -= 8.0 * dt, a.p.z = std::max(a.p.z, quota_vera(a.p.x, a.p.y) + 0.03);   // la terra ricade
    }
    std::erase_if(s, [](const Sbuffo& a) { return a.eta >= a.vita; });
    for (auto& q : specchi) q.eta += dt;
    std::erase_if(specchi, [](const Specchio& q) { return q.eta >= q.vita; });
}

void Fumi::pioggia(Pittore& p, double mm, V3 v, double tempo, bool neve) {
    const auto& o = p.occhio();
    Tela& t = p.tela();
    const int n = static_cast<int>((neve ? 2200 : 330) * std::sqrt(std::max(0.0, mm)));
    const double lato = 26;            // le gocce riempiono un cubo che si ripete attorno all'occhio
    for (int i = 0; i < n; ++i) {
        auto asse = [&](double c, double w, int k) { return std::remainder(grana(i, k, 71) * lato + w * tempo - c, lato); };
        const double gira = neve ? 0.35 * std::sin(tempo * 1.7 + i) : 0.0;      // il fiocco non cade: ondeggia
        const V3 a{asse(o.pos.x, v.x, 1) + gira, asse(o.pos.y, v.y, 2) + gira * 0.6, asse(o.pos.z, v.z, 3)};
        double x0, y0, z0, x1, y1, z1;
        if (!o.proietta(o.pos + a, x0, y0, z0) || !o.proietta(o.pos + a - v * 0.010, x1, y1, z1) || z0 < 0.8) continue;
        const int passi = std::min(60, static_cast<int>(std::max(std::abs(x1 - x0), std::abs(y1 - y0))) + 1);
        for (int k = 0; k <= passi; ++k) {
            const int x = static_cast<int>(misto(x0, x1, static_cast<double>(k) / passi)), y = static_cast<int>(misto(y0, y1, static_cast<double>(k) / passi));
            if (x < 0 || y < 0 || x >= t.larghezza() || y >= t.altezza() || z0 > static_cast<double>(p.prof(x, y)) || retino(x, y) > (neve ? 9.0 : 5.0) / z0) continue;
            *(t.riga(y) + x) = NUBE.in(neve ? (z0 < 7 ? NUBE.gradini - 1 : NUBE.gradini - 3) : z0 < 6 ? 8 : 5);
            if (neve && z0 < 5 && x + 1 < t.larghezza() && z0 < static_cast<double>(p.prof(x + 1, y))) *(t.riga(y) + x + 1) = NUBE.in(NUBE.gradini - 2);      // il fiocco vicino è un batuffolo
        }
    }
}

void Fumi::nube(Pittore& p, double tempo) {
    // Ci si vede per sessanta metri; vicino all'orlo si vede fuori, dalla parte da cui si è entrati
    Tela& t = p.tela();
    const Occhio& o = p.occhio();
    const V3 f = o.q.inversa(p.uscita);
    const double inv = 1 / o.f, luce = 0.40 + 0.34 * p.su_nube - 0.12 * std::clamp(p.in_nube / 250, 0.0, 1.0);
    for (int y = 0; y < t.altezza(); ++y) {
        const double b = (o.cy - y - 0.5) * inv;
        for (int x = 0; x < t.larghezza(); ++x) {
            const double a = (o.cx - x - 0.5) * inv, lungo = std::sqrt(1 + a * a + b * b), esce = (f.x + a * f.y + b * f.z) / lungo;
            const double n = trama(x * 0.004 + tempo * 0.7, y * 0.006 + tempo * 0.2, 83, 3);
            const double via = std::min(static_cast<double>(p.prof(x, y)) * lungo, p.in_nube / std::max(0.03, esce)), u = 3 * via / 60 * (0.6 + 0.8 * n), k = 1 - 1 / (1 + u * (1 + u * (0.5 + u * 0.16667)));
            if (k > 0.90 || k > retino(x, y)) *(t.riga(y) + x) = NUBE.in(static_cast<int>(std::floor(std::clamp(luce + 0.10 * (n - 0.5) + 0.16 * std::max(0.0, esce) * std::exp(-p.in_nube / 120), 0.0, 0.999) * NUBE.gradini + retino(x + 1, y + 2) - 0.5)));
        }
    }
}

// Si disegnano solo dove il pixel è già acqua: le rive, le barche e la ghiaia restano com'erano
void Fumi::sull_acqua(Pittore& p) const {
    const Occhio& o = p.occhio();
    Tela& t = p.tela();
    const int W = t.larghezza(), H = t.altezza();
    const V3 A = o.q.ruota({1, 0, 0}), B = o.q.ruota({0, 1, 0}), C = o.q.ruota({0, 0, 1}), sole = p.sole();
    const double inv = 1 / o.f;
    auto dentro = [](std::uint8_t c, Rampa r) { return c >= r.base && c < r.base + r.gradini; };
    for (const auto& q : specchi) {
        if (q.eta < 0 || o.pos.z < q.p.z + 0.2) continue;
        const double k = q.eta / q.vita, fronte = std::min(q.largo, q.corre * q.eta + 0.15 * q.passo), fuori = std::max(fronte, q.schiuma) + 0.1;
        double x, y, z;
        if (!o.proietta(q.p, x, y, z) || q.passo * o.f / z < 0.35) continue;        // troppo lontano: non si distingue
        double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
        bool tutto = false;
        for (int i = 0; i < 12; ++i) {
            const double a = i * PI / 6;
            if (!o.proietta(q.p + V3{std::cos(a), std::sin(a), 0} * (1.06 * fuori), x, y, z)) { tutto = true; break; }
            x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
        }
        if (tutto) x0 = y0 = 0, x1 = W, y1 = H;
        const int xa = std::max(0, static_cast<int>(x0)), xb = std::min(W - 1, static_cast<int>(x1) + 1), ya = std::max(0, static_cast<int>(y0)), yb = std::min(H - 1, static_cast<int>(y1) + 1);
        const double viva = q.forza * (1 - k) * (1 - k), si_apre = q.schiuma * (0.45 + 0.55 * (1 - std::exp(-1.6 * q.eta)));
        for (int j = ya; j <= yb; ++j)
            for (int i = xa; i <= xb; ++i) {
                const V3 d = A + B * ((o.cx - i - 0.5) * inv) + C * ((o.cy - j - 0.5) * inv);
                if (d.z > -1e-5) continue;
                const double lungo = (q.p.z - o.pos.z) / d.z;
                if (lungo > static_cast<double>(p.prof(i, j)) * 1.02 + 0.6) continue;
                std::uint8_t& c = *(t.riga(j) + i);
                const bool acqua = dentro(c, rampa::ACQUA), sporca = !acqua && q.largo < 1e8 && (dentro(c, rampa::TERRA) || dentro(c, rampa::CAMPO));
                if (!acqua && !sporca) continue;
                const double u = o.pos.x + d.x * lungo - q.p.x, v = o.pos.y + d.y * lungo - q.p.y, rho = std::hypot(u, v);
                if (rho > fuori) continue;
                if (rho < si_apre) {                       // la schiuma si buca, poi resta a strisce
                    const double n = trama(u / (0.30 * q.schiuma + 0.05) + q.seme % 97, v / (0.30 * q.schiuma + 0.05), q.seme & 1023u), orlo = 1 - rho / si_apre;
                    if (n + 0.35 * std::min(1.0, 2 * orlo) > 0.42 + 0.62 * k + 0.16 * (retino(i, j) - 0.5)) {
                        const Rampa r = q.torbida ? rampa::CAMPO : rampa::NUBE;
                        c = r.in(static_cast<int>(std::clamp((q.torbida ? 0.34 : 0.50) + 0.55 * (n - 0.35) * (1 - 0.5 * k), 0.0, 0.99) * r.gradini));
                        continue;
                    }
                }
                const double fase = (fronte - rho) / q.passo, sul = lungo > 0 ? q.passo * o.f / lungo : 0;
                if (fase < 0 || fase > 3.4 || sul < 0.8) continue;
                const double onda = std::sin(2 * PI * fase) * (1 - fase / 3.4) * viva * 1.5 * (0.65 + 0.35 * (rho > 0.01 ? (u * sole.x + v * sole.y) / rho : 0.0));
                const Rampa r = acqua ? rampa::ACQUA : dentro(c, rampa::TERRA) ? rampa::TERRA : rampa::CAMPO;
                const int passo = static_cast<int>(std::floor(onda * 0.42 * r.gradini + retino(i, j)));
                c = r.in(std::clamp(static_cast<int>(c - r.base) + passo, 0, static_cast<int>(r.gradini) - 1));
            }
    }
}

void Fumi::disegna(Pittore& p) const {
    sull_acqua(p);
    struct Voce { double z, x, y; const Sbuffo* s; const Nuvola* n; };
    std::vector<Voce> via;
    for (const auto& a : s) {
        double x, y, z;
        if (p.occhio().proietta(a.p, x, y, z)) via.push_back({z, x, y, &a, nullptr});
    }
    for (const auto& n : nuvole) via.push_back({p.occhio().q.inversa(n.centro() - p.occhio().pos).x, 0, 0, nullptr, &n});
    std::stable_sort(via.begin(), via.end(), [](const Voce& a, const Voce& b) { return a.z > b.z; });
    Tela& t = p.tela();
    const V3 sc = p.occhio().q.inversa(p.sole());   // il sole visto dalla camera
    const double lx = -sc.y, ly = -sc.z;
    // Uno sbuffo pronto da stendere: tutto ciò che non cambia da un punto all'altro
    struct Pronto { const Sbuffo* s; double x, y, z, k, denso, sx1, sy1, stira, testa, sx, sy, passo; int ott, x0, x1, y0, y1; };
    static thread_local std::vector<Pronto> deposito;
    auto& mano = deposito;      // per nome: dentro una fetta, un altro filo vedrebbe il suo, vuoto
    mano.clear();
    const auto stendi = [&](const Pronto& q, int da, int fino, std::uint8_t* presi) {      // solo le righe [da, fino); presi: i punti già coperti da uno sbuffo più vicino
        const Sbuffo& a = *q.s;
        const auto [k, denso, sx1, sy1, stira, sx, sy, passo] = std::tuple{q.k, q.denso, q.sx1, q.sy1, q.stira, q.sx, q.sy, q.passo};
        const int ott = q.ott, L = t.larghezza();
        for (int y = std::max(da, q.y0), alto = std::min(fino - 1, q.y1); y <= alto; ++y)
            for (int x = q.x0; x <= q.x1; ++x) {
                std::uint8_t* const preso = presi ? presi + (y - da) * L + x : nullptr;
                if (preso && *preso) continue;
                if (q.z > static_cast<double>(p.prof(x, y)) + 0.2) continue;
                const double a1 = (x + 0.5 - q.x) * passo, b1 = (y + 0.5 - q.y) * passo, lungo = a1 * sx1 + b1 * sy1, u = lungo / (lungo < 0 ? q.testa : stira), v = -a1 * sy1 + b1 * sx1, d = u * u + v * v;
                if (d > 1) continue;
                if (a.tipo == Fumo::fiamma) {      // una lingua: chiara e tonda dove nasce; andando via si affila da tutte e due le parti, si buca e si fa rossa
                    const double punta = std::max(0.0, u), testa = std::max(0.0, -u), fresca = std::max(0.0, 1 - 3.0 * k), stretta = v / (1 - 0.62 * punta - 0.62 * (1 - fresca) * testa), dd = u * u + stretta * stretta;
                    if (dd > 1) continue;
                    const double n = trama(u * 1.5 * std::sqrt(stira) + sx - a.eta * 9, v * 2.4 + sy, a.seme & 1023u, ott), alfa = denso * (1.55 * (1 - dd) + 2.2 * (n - 0.52) - 0.35 * punta - 0.45 * (1 - fresca) * testa);
                    if (alfa <= 0.10 || alfa * 1.15 < retino(x, y)) continue;
                    if (preso) *preso = 1;
                    const double caldo = 1.05 - 0.68 * std::sqrt(k) - 0.30 * punta - 0.30 * stretta * stretta + 0.70 * (n - 0.5);
                    *(t.riga(y) + x) = FUOCO.in(static_cast<int>(std::floor(caldo * FUOCO.gradini + (retino(x + 1, y + 3) - 0.5) * 0.8)));
                    continue;
                }
                const double n = trama(u * 1.9 + sx, v * 1.9 + sy + (a.tipo == Fumo::rogo ? a.eta * 0.9 : 0.0), a.seme & 1023u, ott);
                const double alfa = denso * (1.55 * (1 - d) + (a.tipo == Fumo::nero ? 2.6 * (n - 0.50) : 1.5 * (n - 0.55)));
                if (alfa <= 0.10 || alfa * 1.15 < retino(x, y)) continue;
                if (preso) *preso = 1;
                std::uint8_t& c = *(t.riga(y) + x);
                const double luce = 0.5 + 0.38 * (u * lx + v * ly) / std::sqrt(0.35 + d) + 1.15 * (n - 0.5);
                auto metti = [&](Rampa m, double l) { c = m.in(static_cast<int>(std::floor(l * m.gradini + (retino(x + 1, y + 3) - 0.5) * 0.8))); };
                switch (a.tipo) {
                    case Fumo::nero: metti(FUMO, 0.04 + 0.30 * luce + 0.24 * k); break;
                    case Fumo::rogo: {      // dentro ancora fiamma, fuori già fuliggine: i buchi del rumore si raffreddano per primi
                        const double caldo = 1.18 - 2.3 * k + 1.5 * (n - 0.5) - 0.30 * d;
                        if (caldo > 0.24) metti(FUOCO, std::min(0.98, caldo)); else metti(FUMO, 0.03 + 0.26 * luce + 0.18 * k);
                        break;
                    }
                    case Fumo::grigio: metti(FUMO, 0.32 + 0.42 * luce); break;
                    case Fumo::bianco: case Fumo::benzina: metti(NUBE, 0.42 + 0.60 * luce); break;
                    case Fumo::scoppio_nero: metti(FUMO, 0.03 + 0.34 * luce + 0.20 * k); break;
                    case Fumo::scoppio_bianco: metti(NUBE, 0.30 + 0.66 * luce); break;
                    case Fumo::spuma: metti(NUBE, 0.40 + 0.62 * luce - 0.10 * k); break;
                    case Fumo::torbida: metti(CAMPO, 0.26 + 0.46 * luce); break;
                    case Fumo::melma: metti(TERRA, 0.02 + 0.34 * luce + (u * lx + v * ly > 0.55 ? 0.22 : 0.0)); break;      // bagnata: scura, e luccica dalla parte del sole
                    case Fumo::terra: metti(TERRA, 0.15 + 0.5 * luce); break;
                    case Fumo::tela: metti(TELA, 0.3 + 0.6 * luce); break;
                    case Fumo::scheggia: metti(LEGNO, 0.55 + 0.4 * luce); break;
                    case Fumo::cordite: metti(FUMO, 0.55 + 0.40 * luce); break;
                    case Fumo::bossolo_ottone: metti(OCRA, 0.35 + 0.6 * luce); break;
                    case Fumo::maglia: metti(METALLO, 0.30 + 0.6 * luce); break;
                    case Fumo::bossolo: metti(METALLO, 0.25 + 0.6 * luce); break;
                    case Fumo::scintilla: c = k < 0.5 ? VAMPA.in(2) : FUOCO.in(static_cast<int>(11 - 8 * k)); break;
                    case Fumo::sangue: metti(ROSSO, 0.16 + 0.34 * luce); break;
                    case Fumo::olio: metti(CUOIO, 0.05 + 0.35 * luce); break;
                    case Fumo::goccia: if (a.r1 > 0.3) metti(NUBE, 0.50 + 0.50 * luce); else metti(ACQUA, 0.45 + 0.5 * luce); break;      // schiuma, se è tanta
                    case Fumo::polvere: metti(CAMPO, 0.42 + 0.46 * luce); break;
                    case Fumo::vampa: c = d < 0.30 ? VAMPA.in(static_cast<int>(3.9 * (1 - d * 2.2))) : FUOCO.in(static_cast<int>(11.5 - 7 * (d - 0.30) + 2 * (n - 0.5))); break;
                    case Fumo::lampo: c = VAMPA.in(static_cast<int>(3.6 * (1 - d))); break;
                    case Fumo::fiamma: break;       // già fatta
                }
            }
    };
    const auto cala = [&] {      // dal più vicino al più lontano, saltando il coperto: la stessa immagine, e il fumo fitto costa quanto quello rado
        if (mano.empty()) return;
        int su = t.altezza(), giu = 0;
        double area = 0;
        for (const auto& q : mano) su = std::min(su, q.y0), giu = std::max(giu, q.y1 + 1), area += static_cast<double>(q.x1 - q.x0 + 1) * (q.y1 - q.y0 + 1);
        if (area < 400) for (const auto& q : mano) stendi(q, q.y0, q.y1 + 1, nullptr);
        else a_fette(giu - su, area < 6000 ? giu - su : 12, [&](int da, int fino) {
            static thread_local std::vector<std::uint8_t> presi;
            presi.assign(static_cast<std::size_t>((fino - da) * t.larghezza()), 0);
            for (std::size_t i = mano.size(); i-- > 0;) stendi(mano[i], su + da, su + fino, presi.data());
        });
        mano.clear();
    };
    for (const auto& e : via) {
        if (e.n) {
            cala(), e.n->disegna(p);
            continue;
        }
        const Sbuffo& a = *e.s;
        if (a.eta < 0) continue;   // non ancora nato: il fumo nero si forma dietro la fiamma
        // le lingue di fuoco si allungano nel verso in cui l'aria le porta
        double sx1 = 1, sy1 = 0, stira = 1;
        const bool getto = a.tipo == Fumo::terra || a.tipo == Fumo::spuma || a.tipo == Fumo::torbida || a.tipo == Fumo::melma;
        if (getto || a.tipo == Fumo::fiamma || a.tipo == Fumo::sangue || a.tipo == Fumo::scheggia || a.tipo == Fumo::scintilla || a.tipo == Fumo::olio || a.tipo == Fumo::bossolo || a.tipo == Fumo::bossolo_ottone || a.tipo == Fumo::maglia) {
            double x2, y2, z2;
            const bool lingua = a.tipo == Fumo::fiamma && punto(a.tira, a.tira) > 0;
            const V3 verso = lingua ? a.tira : a.tipo == Fumo::fiamma ? a.v : a.v * -1;      // la punta di una fiamma sta dove la porta l'aria; una goccia o una zolla si lascia dietro la coda
            if (p.occhio().proietta(a.p + verso * 0.02, x2, y2, z2)) {
                const double l = std::hypot(x2 - e.x, y2 - e.y);
                if (l > 0.5) sx1 = (x2 - e.x) / l, sy1 = (y2 - e.y) / l, stira = getto ? 1 + 0.16 * std::min(12.0, norma(a.v)) : a.tipo == Fumo::olio ? 5.0 : a.tipo == Fumo::sangue ? 3.2 : lingua ? std::min(1.7 + 0.24 * norma(a.tira), 7.5) : 2.6;
                if (a.tipo == Fumo::scheggia || a.tipo == Fumo::bossolo || a.tipo == Fumo::bossolo_ottone || a.tipo == Fumo::maglia) {   // un trucciolo gira su sé stesso
                    const double g = a.eta * 31 + a.seme % 7;
                    sx1 = std::cos(g), sy1 = std::sin(g), stira = 2.2;
                }
            }
        }
        const double k = std::max(0.0, a.eta / a.vita), r = (a.r0 + (a.r1 - a.r0) * (1 - std::exp(-3.2 * k)) / 0.96) * p.occhio().f / e.z;
        if (r > 1200) continue;
        double denso = a.denso * (a.tipo == Fumo::fiamma ? 1.0 - 0.6 * k : std::min(1.0, (a.tipo == Fumo::rogo ? 2.2 : 1.35) * (1 - k)));
        const double testa = a.tipo == Fumo::fiamma ? 1 + (stira - 1) * std::min(0.7, 1.6 * k) : 1.0;      // staccata da chi brucia, non ha più un davanti tondo
        const double m = r * testa + 1, ax = sx1 * r * stira, ay = sy1 * r * stira;      // il riquadro segue la lingua: un quadrato lungo quanto lei sarebbe quasi tutto vuoto
        const int x0 = std::max(0, static_cast<int>(e.x + std::min(0.0, ax) - m)), x1 = std::min(t.larghezza() - 1, static_cast<int>(e.x + std::max(0.0, ax) + m)), y0 = std::max(0, static_cast<int>(e.y + std::min(0.0, ay) - m)), y1 = std::min(t.altezza() - 1, static_cast<int>(e.y + std::max(0.0, ay) + m));
        const double sx = (a.seme % 977) * 0.37, sy = (a.seme % 1409) * 0.23, passo = r > 0.8 ? 1 / r : 1.0;
        const int ott = r > 24 ? 4 : r > 8 ? 3 : 2;
        if (x0 <= x1 && y0 <= y1) mano.push_back({&a, e.x, e.y, e.z, k, denso, sx1, sy1, stira, testa, sx, sy, passo, ott, x0, x1, y0, y1});
    }
    cala();
}

}  // namespace kots
