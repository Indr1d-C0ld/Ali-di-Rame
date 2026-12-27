// Scenari di prova a riga di comando: voli, tagli, incendi, atterraggi. Stampano la cronaca.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "nucleo/scena.hpp"

using namespace kots;

static Scheda leggi(const char* n) { return Scheda::carica(std::string(KOTS_DATI "/aerei/") + n + ".toml"); }
static void stampa(const Scena& s, std::size_t max = 30) {
    std::size_t n = 0;
    for (const auto& e : s.cronaca.eventi)
        if (n++ < max) std::printf("   %6.2f  [%d] %s\n", e.t, e.soggetto, e.testo.c_str());
    if (n > max) std::printf("   … %zu in tutto\n", n);
}
static void riga(const Velivolo& v, double t) {
    const Assetto a = assetto_di(v.q);
    std::printf("   t %5.1f z %6.0f v %5.1f km/h g %+5.2f prua %4.0f becc %+4.0f roll %+5.0f alfa %+5.1f beta %+5.1f w(%.1f %.1f %.1f) giri %4.0f pezzi %d\n", t, v.pos.z, v.velocita * 3.6, v.carico, a.prua / GRADI,
                a.beccheggio / GRADI, a.rollio / GRADI, v.alfa / GRADI, v.beta / GRADI, v.w.x, v.w.y, v.w.z, v.motore.giri * 60 / 2 / PI, v.pezzi_attivi());
}

int main(int argc, char** argv) {
    const char* quale = argc > 1 ? argv[1] : "livello";
    const Scheda s = leggi(argc > 2 ? argv[2] : "hanriot_hd1");
    const double vm = s.storia.vmax_kmh / 3.6;
    Scena c(7);
    auto& v = c.corpi;
    if (!std::strcmp(quale, "livello")) {
        c.metti(Velivolo::costruisci(s, 3), {0, 0, 1000}, 0, 40);
        Automatico p;
        for (int k = 0; k < 8; ++k) c.avanza(5, [&](Scena& z) { z.corpi[0].comandi = p.comanda(z.corpi[0]); }), riga(v[0], c.t);
        p.prua = PI / 2;
        for (int k = 0; k < 6; ++k) c.avanza(3, [&](Scena& z) { z.corpi[0].comandi = p.comanda(z.corpi[0]); }), riga(v[0], c.t);
    } else if (!std::strcmp(quale, "libero")) {   // mani ferme: smorza o diverge?
        c.metti(Velivolo::costruisci(s, 3), {0, 0, 1500}, 0, 42);
        v[0].comandi.manetta = 0.8;
        for (int k = 0; k < 14; ++k) c.avanza(2), riga(v[0], c.t);
    } else if (!std::strcmp(quale, "richiamata")) {
        for (double kv : {0.7, 1.0, 1.3, 1.6, 1.9}) {
            Scena z(7);
            z.metti(Velivolo::costruisci(s, 3), {0, 0, 2000}, 0, vm * kv);
            z.corpi[0].comandi.manetta = 1;
            double g = 0;
            z.avanza(0.5);
            for (int k = 0; k < 40; ++k) z.corpi[0].comandi.beccheggio = 1, z.avanza(0.05), g = std::max(g, z.corpi[0].carico);
            std::printf("richiamata a %.0f km/h: %.2f g massimi, corpi %zu\n", vm * kv * 3.6, g, z.corpi.size());
            stampa(z, 6);
        }
    } else if (!std::strcmp(quale, "vite")) {
        for (int verso : {-1, 1}) {
            Scena z(7);
            z.metti(Velivolo::costruisci(s, 3), {0, 0, 2500}, 0, 32);
            auto& a = z.corpi[0];
            for (int k = 0; k < 12; ++k) a.comandi.manetta = 0.1, a.comandi.beccheggio = 1, a.comandi.imbardata = verso * liscio(0, 3, k), z.avanza(1), riga(a, z.t);
            std::printf("  uscita\n");
            for (int k = 0; k < 8; ++k) a.comandi.beccheggio = k < 2 ? -0.15 : 0.25, a.comandi.imbardata = k < 2 ? -verso : 0, z.avanza(1), riga(a, z.t);
        }
    } else if (!std::strcmp(quale, "picchiata")) {
        c.metti(Velivolo::costruisci(s, 3), {0, 0, 4500}, 0, 50, -1.2);
        for (int k = 0; k < 24 && c.corpi.size() < 30; ++k)
            c.avanza(1, [&](Scena& z) { auto& a = z.corpi[0]; const Assetto q = assetto_di(a.q); a.comandi.manetta = 1; a.comandi.beccheggio = std::clamp((-1.35 - q.beccheggio) * 1.5 + a.w.y * 0.6, -1.0, 1.0); a.comandi.rollio = std::clamp(-q.rollio - a.w.x * 0.5, -1.0, 1.0); }), riga(v[0], c.t);
        stampa(c);
    } else if (!std::strcmp(quale, "tiranti")) {   // tagliati i tiranti di volo da un lato: vola piano, si rompe in virata
        c.metti(Velivolo::costruisci(s, 3), {0, 0, 1500}, 0, 42);
        Automatico p;
        p.quota = 1500;
        auto f = [&](Scena& z) { z.corpi[0].comandi = p.comanda(z.corpi[0]); };
        c.avanza(5, f);
        for (auto& k : v[0].cavi)
            if (k.tipo == Fune::volo && k.lato > 0) k.integro = false;
        c.avanza(6, f), riga(v[0], c.t);
        p.tieni_rollio = true, p.rollio = 1.1;
        for (int k = 0; k < 10; ++k) c.avanza(1, f), riga(v[0], c.t);
        c.avanza(25);
        for (const auto& k : c.corpi) std::printf("   corpo %d: %s, %d pezzi, massa %.1f, z %.1f\n", k.numero, k.parti[static_cast<std::size_t>(std::max(0, k.radice()))].nome.c_str(), k.pezzi_attivi(), k.massa(), k.pos.z);
        stampa(c);
    } else if (!std::strcmp(quale, "fuoco")) {
        c.metti(Velivolo::costruisci(s, 3), {0, 0, 2500}, 0, 42);
        Automatico p;
        p.quota = 2500;
        auto& t = v[0].serbatoi[0];
        t.buchi.push_back({0.2, 8e-5}), t.buchi.push_back({0.3, 8e-5});
        v[0].incendia(t.parte, 0.4);
        for (int k = 0; k < 14; ++k) c.avanza(5, [&](Scena& z) { z.corpi[0].comandi = p.comanda(z.corpi[0]); }), riga(v[0], c.t), std::printf("        fuoco %.2f benzina %.1f ustioni %.2f\n", v[0].fuoco_massimo(), v[0].benzina(), v[0].pilota.ustioni);
        stampa(c, 40);
    } else if (!std::strcmp(quale, "toccata")) {
        c.metti(Velivolo::costruisci(s, 3), {0, 0, 2.5}, 0, 28, 0.03);
        v[0].vel.z = -1;
        Automatico p;
        for (int k = 0; k < 40; ++k) c.avanza(0.5, [&](Scena& z) { z.corpi[0].comandi = p.atterra(z.corpi[0], 0); }), riga(v[0], c.t);
        stampa(c, 12);
    } else if (!std::strcmp(quale, "scivola")) {
        for (int k = 0; k < 2; ++k) {
            Scena z(4);
            z.metti(Velivolo::costruisci(s, 3), {0, 0, 2500}, 0, 42);
            z.corpi[0].incendia(z.corpi[0].serbatoi[0].parte, 0.5);
            Automatico p;
            p.quota = 2500, p.tieni_rollio = k == 1, p.rollio = 0.35;
            for (int j = 0; j < 5; ++j) z.avanza(1, [&](Scena& y) { y.corpi[0].comandi = p.comanda(y.corpi[0]); if (k) y.corpi[0].comandi.imbardata = -1; }), riga(z.corpi[0], z.t), std::printf("      ustioni %.3f\n", z.corpi[0].pilota.ustioni);
            stampa(z);
        }
    } else if (!std::strcmp(quale, "flak")) {   // passaggi sopra una batteria: dritto e con manovra
        const bool schiva = argc > 3 && argv[3][0] == 's';
        const double alta = argc > 4 ? std::atof(argv[4]) : 2500;
        int colpi = 0, presi = 0, persi = 0, toccati = 0;
        const Velivolo modello = Velivolo::costruisci(s, 3);
        const int base = argc > 5 ? std::atoi(argv[5]) : 0;
        const std::string pezzo = argc > 6 ? argv[6] : "";   // un mezzo di data/mezzi: spara coi suoi serventi, quattro pezzi
        for (int k = 0; k < 4; ++k) {
            Scena z(static_cast<std::uint64_t>(100 + base * 50 + k));
            z.metti(modello, {-3600, 300.0 * (k % 5 - 2), alta}, 0, 42);
            z.batterie.emplace_back(LFA_M5_8, V3{0, 0, 0}, 4, static_cast<std::uint64_t>(900 + base * 50 + k));
            if (!pezzo.empty()) {
                static const SchedaMezzo sm = SchedaMezzo::carica(std::string(KOTS_DATI "/mezzi/") + pezzo + ".toml");
                auto& b = z.batterie[0];
                for (int g = 0; g < 4; ++g) {
                    const int m = z.metti_mezzo(Mezzo::costruisci(sm, static_cast<std::uint64_t>(g + 1)), {0, 25.0 * g, 0}, PI);
                    z.equipaggia(m), b.mezzi.push_back(m);
                }
                b.dati = z.mezzi[0].art.dati, z.a_caccia = false;
            }
            Automatico p;
            p.quota = alta;
            int prima = 0;
            z.avanza(pezzo.empty() ? 170 : 150, [&](Scena& y) {
                if (schiva) p.prua = 0.55 * std::sin(y.t * 0.42) + 0.3 * std::sin(y.t * 0.17), p.quota = alta + 130 * std::sin(y.t * 0.21);
                y.corpi[0].comandi = p.comanda(y.corpi[0]);
                prima = y.batterie[0].sparati;
            });
            int fori = 0;
            for (const auto& c0 : z.corpi)
                for (const auto& f : c0.parti) fori += static_cast<int>(f.fori.size());
            const bool giu = !z.pilota_di(1).vivo || z.corpi[0].pos.z < alta - 600 || z.corpi.size() > 1;
            colpi += prima, presi += fori, persi += giu, toccati += fori > 0;
        }
        std::printf("%s a %.0f m: %d colpi sparati in 4 passaggi, toccati %d, fori %d, abbattuti %d\n", schiva ? "manovra" : "dritto", alta, colpi, toccati, presi, persi);
    } else if (!std::strcmp(quale, "atterra")) {
        struct { const char* n; int togli; double vz, vx; Terreno t; } casi[]{{"normale", 0, -1.0, 27, Terreno::prato}, {"pesante", 0, -3.5, 27, Terreno::prato}, {"rottura", 0, -5.5, 27, Terreno::prato},
            {"senza ruota", 1, -1.2, 27, Terreno::prato}, {"senza carrello", 2, -1.2, 27, Terreno::prato}, {"senza carrello, vigneto", 2, -1.5, 27, Terreno::vigneto}, {"trincee", 0, -1.5, 28, Terreno::trincee},
            {"veloce e ripido", 0, -14, 45, Terreno::prato}, {"senza estremità sinistra", 3, -2.0, 32, Terreno::prato}};
        int solo = argc > 3 ? std::atoi(argv[3]) : -1, ora = -1;
        for (const auto& k : casi) {
            if (++ora, solo >= 0 && ora != solo) continue;
            Scena z(7, k.t);
            Velivolo a = Velivolo::costruisci(s, 3);
            z.metti(std::move(a), {0, 0, 2.2}, 0, k.vx, 0.05);
            auto& b = z.corpi[0];
            b.vel.z = k.vz, b.comandi.manetta = 0, b.comandi.contatto = false;
            std::vector<Velivolo> via;
            if (k.togli == 1) b.spezza(b.id.ruota[0], z.amb, via, "tolta");
            if (k.togli == 2) b.spezza(b.id.gamba[0], z.amb, via, "tolta"), b.spezza(b.id.gamba[1], z.amb, via, "tolta"), b.spezza(b.id.asse, z.amb, via, "tolto");
            if (k.togli == 3) b.spezza(b.id.sup[0][1], z.amb, via, "tolta"), b.spezza(b.id.inf[0][1], z.amb, via, "tolta");
            z.cronaca.eventi.clear();
            double g = 0;
            Automatico p;
            for (int j = 0; j < 400 && !b.fermo; ++j) z.avanza(0.05, [&](Scena& y) { y.corpi[0].comandi = p.atterra(y.corpi[0], 0); }), g = std::max(g, b.pilota.urto);
            const Assetto q = assetto_di(b.q);
            std::printf("== %s: %.0f m di corsa, assetto becc %.0f roll %.0f, urto %.1f g, pilota %s, pezzi %d, corpi %zu, %s\n", k.n, b.pos.x, q.beccheggio / GRADI, q.rollio / GRADI, g, !z.pilota_di(1).vivo ? "morto" : z.pilota_di(1).dolore > 0.3 ? "ferito" : "illeso", b.pezzi_attivi(),
                        z.corpi.size(), b.fermo ? "fermo" : "si muove");
            stampa(z, 12);
        }
    }
}
