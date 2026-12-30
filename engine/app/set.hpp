#pragma once
// Una scena simulata e fotografata: la usano l'officina, il campo e le vedute dell'enciclopedia
#include <cstdlib>
#include <cstdio>
#include <functional>
#include <map>
#include <string>

#include "grafica/cielo.hpp"
#include "grafica/figura.hpp"
#include "grafica/notte.hpp"
#include "grafica/pittore.hpp"
#include "grafica/spari.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"

namespace kots {

inline Scheda leggi(const std::string& n) {     // «ufag_c1@19180610»: com'era quel giorno
    const auto c = n.find('@');
    const Scheda s = Scheda::carica(KOTS_DATI "/aerei/" + n.substr(0, c) + ".toml");
    if (c == std::string::npos) return s;
    const int g = std::atoi(n.c_str() + c + 1);
    return s.al(giorno_di(g / 10000, g / 100 % 100, g % 100));
}

// La fisica gira a 480 passi al secondo, i fumi a 60
struct Set {
    Scena z;
    Fumi fumi{5};
    std::map<int, Modello> modelli;
    Parco parco;
    Arredi arredi, retrovie;
    Avieri avieri;
    Spari spari;
    std::size_t botti = 0, impatti = 0, letti = 0, schizzi = 0;
    std::map<int, double> botte;
    std::vector<std::size_t> visti;
    explicit Set(std::uint64_t seme, Terreno t = Terreno::prato) : z(seme, t) {}
    void gira(double secondi, const std::function<void(Scena&)>& f = {}) {
        for (int k = 0; k < static_cast<int>(std::lround(secondi * 60)); ++k) {
            avieri.passo(z, 1 / 60.0);
            z.avanza(1 / 60.0, f);
            for (const auto& c : z.corpi) {
                if (!c.fermo || c.fuoco_massimo() > 0) fumi.emetti(c, 1 / 60.0);
                double& visto = botte.try_emplace(c.numero, -1.0).first->second;
                for (const auto& b : c.botte)
                    if (b.t > visto) fumi.botta(c, b);
                if (!c.botte.empty()) visto = std::max(visto, c.botte.back().t);
            }
            visti.resize(z.batterie.size(), 0);
            for (std::size_t b = 0; b < z.batterie.size(); ++b)
                for (; visti[b] < z.batterie[b].scoppi.size(); ++visti[b]) {
                    fumi.scoppio(z.batterie[b].scoppi[visti[b]], z.meteo);
                }
            for (; letti < z.spari.size(); ++letti)
                for (const auto& c : z.corpi) if (c.numero == z.spari[letti].chi && !c.rottame) { spari.parte(z.spari[letti], c, fumi, nullptr, false, z.notte()); break; }
            spari.avanza(z.colpi, z.corpi.empty() ? V3{} : z.corpi[0].pos, z.t, 1 / 60.0);
            for (; botti < z.botti.size(); ++botti) { const Botto& q = z.botti[botti]; fumi.botto(q, z.amb.suolo->in(q.p.x, q.p.y).tipo, z.meteo.neve); }
            for (std::size_t q = z.sangue.schizzi.size() - std::min(z.sangue.usciti - schizzi, z.sangue.schizzi.size()); q < z.sangue.schizzi.size(); ++q) fumi.schizzo(z.sangue.schizzi[q]);
            schizzi = z.sangue.usciti;
            for (; impatti < z.impatti.size(); ++impatti) fumi.impatto(z.impatti[impatti], z.meteo);
            for (const auto& m : z.mezzi) fumi.emetti(m, 1 / 60.0);
            for (const auto& b : z.palloni) fumi.emetti(b, 1 / 60.0);
            for (const auto& r : z.razzi) fumi.emetti(r, 1 / 60.0);
            for (const auto& i : z.incendi) fumi.incendio(i, z.t, z.vento_basso(), 1 / 60.0);
    z.ogni_casa_accesa([&](const Cosa& c) { fumi.emetti(c, 1 / 60.0); });
            for (const auto& b : z.basi)
                for (const auto& c : b.cose) fumi.emetti(c, 1 / 60.0);
            for (const auto& r : z.retrovie) if (r.montata && r.arde) for (const auto& c : r.cose) fumi.emetti(c, 1 / 60.0);
            fumi.avanza(1 / 60.0, z.meteo.vento_a(400) + z.amb.vento, &z.meteo);
        }
    }
    void foto(Pittore& p, V3 da, V3 a, V3 sole, double focale = 614.4) { foto(p, Occhio::guarda(da, a, focale), sole); }
    void foto(Pittore& p, const Occhio& o, V3 sole) {
        p.comincia(o, sole);
        if (z.meteo.cumuli) metti_tempo(p, z.meteo);
        prepara_terra(p, z), prepara_campi(p, z), prepara_retrovie(p, z.retrovie), prepara_bersagli(p, z);
        if (!z.teli.empty()) prepara_teli(p, z.teli);
        paesaggio(p, z.t), firmamento(p, z.meteo, z.t), p.campagna(z.carta ? &z.campagna : nullptr, z.meteo.nubi < 0.8);
        disegna_campi(p, z, arredi), disegna_retrovie(p, z.retrovie, z.t, retrovie, &z.lasciate), disegna_avieri(p, avieri, z);
        disegna_terra(p, z, parco), disegna_bersagli(p, z);
        for (int giro = 0; giro < 2; ++giro)
            for (const auto& c : z.corpi) {
                const int chi = c.origine ? c.origine : c.numero;
                if (!modelli.contains(chi)) modelli.emplace(chi, Modello::costruisci(Velivolo::costruisci(c.scheda())));
                if (giro == 0) p.ombra_a_terra(c, modelli.at(chi), z.terra(c.pos));
                else {
                    p.aereo(c, modelli.at(chi));
                    const V3 altro = z.corpi.size() > 1 && &c == &z.corpi[0] ? z.corpi[1].pos - c.pos : c.q.ruota({1, 0, 0});
                    p.aviatore(c, altro);
                }
            }
        p.contorni();
        if (p.notte()) {
            std::vector<Lampada> luci;
            luci_della_scena(luci, z, fumi);
            for (const auto& c : z.corpi) luci_di_bordo(luci, c, z.t);
            for (const auto& i : z.incendi) if (const double k = i.forza(z.t); k > 0.05 && i.che != Scena::Incendio::Che::erba) luci.push_back({i.p + V3{0, 0, i.che == Scena::Incendio::Che::termite ? 1.6 : 2.5}, (i.che == Scena::Incendio::Che::termite ? 7.0 : 16.0 * i.r) * k});
            spari.luci(luci, z.colpi, z.corpi, o.pos, z.t);
            for (const auto& r : z.razzi) if (r.arde() > 0.05) luci.push_back({r.p - r.d * 0.3, (r.spinge() ? 1.6 : 0.4) * r.arde()});
            illumina(p, luci), accese(p, z);
            for (const auto& c : z.corpi) accese(p, c, z.t);
            for (const auto& q : z.fari) if (q.luce > 0.02) fascio(p, q.pos + V3{0, 0, 1.6}, q.verso, q.portata * 1.5, q.cono, z.meteo);
        }
        if (z.meteo.cumuli) cumuli(p, z.meteo, z.t);
        spari.scie(p, z.meteo.vento_a(z.alto(o.pos)), z.t), spari.traccianti(p, z.colpi, {});
        fumi.disegna(p), spari.vampe(p, z.corpi, z.t);
        if (z.meteo.cumuli) aria(p, z.meteo, z.t);
    }
};

}  // namespace kots
