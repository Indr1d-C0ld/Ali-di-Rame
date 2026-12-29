// Filmato: una scena quadro per quadro, 30 al secondo, scritta come RGB grezzo sull'uscita. filmato <scena> [secondi] [aereo] [seme] | ffmpeg …
// Lo script filmato.sh le gira tutte e le unisce.
#include <cstdlib>

#include "set.hpp"

static Mezzo mezzo(const std::string& n, bool mun = false, std::uint64_t s = 3) { return Mezzo::costruisci(SchedaMezzo::carica(KOTS_DATI "/mezzi/" + n + ".toml"), s, mun); }

int main(int n, char** a) {
    if (n < 2) return std::fputs("filmato <pezzo_it|pezzo_au|marcia|attacco|granata|incendio|pilota|fiamme|scoppio|schianto> [secondi] [aereo] [seme]\n", stderr), 2;
    const std::string scena = a[1];
    const Tavolozza pal = Tavolozza::piave();
    Tela tela;
    Pittore p(tela, pal);
    const Carattere g = Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt");
    const V3 luce = unita(V3{0.35, -0.70, 0.62}), O{40, -2600, 0};
    Set s(7);
    std::string titolo;
    double dura = 8, rallenta = 1;
    std::function<void(Scena&)> ogni;                            // comandi, sessanta volte al secondo
    std::function<void(double, V3&, V3&)> camera;                // dal tempo del filmato: da dove, verso dove
    double focale = 614.4;
    Automatico pil;
    auto gira = [&](double giri, double r, double alto, double t, double da0) { return V3{r * std::cos(da0 + giri * t), r * std::sin(da0 + giri * t), alto}; };

    if (scena == "pezzo_it" || scena == "pezzo_au") {
        const bool it = scena == "pezzo_it";
        const int k = s.z.metti_mezzo(mezzo(it ? "autocannone_75_27_ck" : "cannone_8cm_m5_8"), O, 0);
        s.z.equipaggia(k), titolo = s.z.mezzi[0].scheda().nome, dura = it ? 10 : 9;
        ogni = [it](Scena& z) {
            z.mezzi[0].punta(unita(V3{0.75, (it ? -0.55 : 0.4) + 0.05 * z.t, 0.75}));
            V3 b, d;
            z.mezzi[0].spara(z.amb, z.botti, b, d);
        };
        s.gira(it ? 2.5 : 5.0, ogni);
        camera = [=](double t, V3& da, V3& v) { da = O + V3{it ? -1.2 : 0.0, 0, 0} + gira(0.075, it ? 5.4 : 5.6, it ? 3.1 : 2.7, t, it ? -2.35 : -2.3), v = O + V3{it ? -1.0 : 0.0, 0, it ? 1.65 : 1.0}; };
    } else if (scena == "marcia") {
        s.z.strade.push_back({O + V3{-300, 0, 0}, O + V3{900, 0, 0}, 2.8}), s.z.sgombra(O + V3{-300, 0, 0}, O + V3{900, 0, 0}, 5.0);
        s.z.schiera(Divisa::fante_it, 14, O + V3{14, 0, 0}, O + V3{600, 0, 0}, 3);
        s.z.equipaggia(s.z.metti_mezzo(mezzo("fiat_18bl"), O + V3{-12, 0, 0}, 0));
        auto& m = s.z.mezzi[0];
        m.velocita_voluta = 1.42, m.meta = O + V3{700, 0, 0}, m.ha_meta = true;
        s.gira(5), titolo = "Colonna sulla strada del Piave", dura = 10;
        const V3 c = s.z.uomini[7].pos;
        camera = [=](double t, V3& da, V3& v) { da = c + V3{9.0 - 0.2 * t, -5.6, 1.7 + 0.03 * t}, v = c + V3{4.0 + 0.1 * t, 0, 0.95}; };
    } else if (scena == "attacco") {
        s.z.strade.push_back({O + V3{-300, 0, 0}, O + V3{900, 0, 0}, 2.8}), s.z.sgombra(O + V3{-300, 0, 0}, O + V3{900, 0, 0}, 5.0);
        s.z.schiera(Divisa::fante_it, 14, O + V3{14, 0, 0}, O + V3{600, 0, 0}, 3);
        s.z.equipaggia(s.z.metti_mezzo(mezzo("fiat_18bl"), O + V3{-6, 0, 0}, 0));
        auto& m = s.z.mezzi[0];
        m.velocita_voluta = 1.5, m.meta = O + V3{700, 0, 0}, m.ha_meta = true;
        s.gira(4);
        const V3 c = m.pos;
        s.z.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), 3), c + V3{-600, 12, 158}, -0.02, 52, -std::atan2(156.0, 600));
        pil.quota = 160, titolo = "Mitragliamento della colonna", dura = 9;
        ogni = [&pil](Scena& z) { z.corpi[0].comandi = pil.mitraglia(z.corpi[0], z.mezzi[0].pos + V3{0, 0, 0.8}); };
        s.gira(3.0, ogni);
        const V3 d = m.pos;
        camera = [=](double t, V3& da, V3& v) { da = d + V3{15.5 - 0.15 * t, -5.5, 2.3}, v = d + V3{0, 1.6, 3.3}; };   // verso la direzione da cui arriva
    } else if (scena == "granata") {
        s.z.equipaggia(s.z.metti_mezzo(mezzo("fiat_18bl"), O, 0));
        s.gira(1.0), titolo = "Granata da campagna a due metri, tempo rallentato", dura = 9, rallenta = 0.4;
        ogni = [O](Scena& z) { if (z.botti.empty() && z.t > 1.4) z.granata(O + V3{0.4, 2.9, 0.15}, 5.0); };
        camera = [=](double t, V3& da, V3& v) { da = O + gira(0.03, 9.6, 2.6, t, -0.95), v = O + V3{-0.2, 0, 1.3}; };
    } else if (scena == "incendio") {
        s.z.metti_mezzo(mezzo("fiat_18bl"), O, 0);
        s.z.a_caccia = false;
        s.gira(0.5), s.z.mezzi[0].incendia(s.z.mezzi[0].trova(Organo::serbatoio), 0.6);
        titolo = "Fuoco al serbatoio: il telone, poi il legno", dura = 11, rallenta = 3;
        camera = [=](double t, V3& da, V3& v) { da = O + gira(0.05, 8.6, 2.8, t, -0.95), v = O + V3{-0.4, 0, 1.5}; };
    } else if (scena == "pilota") {
        s.z.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 1500}, 0, 44);
        s.z.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), 4), {60, -90, 1530}, 0.1, 44);
        pil.quota = 1500, titolo = "Hanriot HD.1: il pilota tiene d'occhio l'altro", dura = 9;
        ogni = [&pil, altro = Automatico{}](Scena& z) mutable {
            pil.prua = 0.5 * std::sin(z.t * 0.6), z.corpi[0].comandi = pil.comanda(z.corpi[0]);
            altro.quota = 1530, altro.prua = 0.35 * std::sin(z.t * 0.5 + 1), z.corpi[1].comandi = altro.comanda(z.corpi[1]);
        };
        s.gira(2, ogni);
        camera = [&s](double t, V3& da, V3& v) {
            const auto& c = s.z.corpi[0];
            da = c.pos + c.q.ruota({0.95 - 0.08 * t, -1.95, 0.70}), v = c.pos + c.q.ruota({-0.62, 0, 0.42});   // fissata all'aereo, fra le due ali
        };
    } else if (scena == "fiamme" || scena == "scoppio" || scena == "schianto") {
        const bool cade = scena == "schianto";
        s.z.metti(Velivolo::costruisci(leggi(n > 3 ? a[3] : "albatros_d3_oef153"), n > 4 ? std::strtoull(a[4], nullptr, 10) : 3), O + V3{0, 0, cade ? 75.0 : 1500}, 0, cade ? 40 : 44, cade ? -0.65 : 0);
        pil.quota = 1500;
        const auto vola = [&pil](Scena& z) { z.corpi[0].comandi = pil.comanda(z.corpi[0]); };
        if (!cade) {
            s.gira(1, vola);
            auto& v = s.z.corpi[0];
            v.serbatoi[0].kg *= 0.5, v.serbatoi[0].buchi.push_back({0.3, 6.4e-5}), v.incendia(v.serbatoi[0].parte, 0.45);
        }
        if (scena == "fiamme") s.gira(9, vola);
        ogni = [vola, cade, scoppia = scena == "scoppio", fatto = false](Scena& z) mutable {
            auto& v = z.corpi[0];
            if (cade) return void(v.comandi.manetta = 0.4);
            vola(z);
            if (scoppia && !fatto && z.t > 4.5) fatto = true, v.serbatoi[0].cotto = 1e9, v.serbatoi[0].buchi.clear(), v.serbatoi[0].gradi = 95;
        };
        titolo = scena == "fiamme" ? "Fuoco al serbatoio" : cade ? "Schianto" : "Il serbatoio cede nel fuoco", dura = cade ? 9 : 7, rallenta = scena == "scoppio" ? 0.5 : 1;
        const V3 giu = O + V3{75.0 / std::tan(0.65), 0, 0};
        camera = [&s, cade, giu, gira](double t, V3& da, V3& v) {
            const auto& c = s.z.corpi[0];
            if (cade) v = V3{std::max(giu.x + 4, c.pos.x), giu.y, 1.6}, da = v + V3{-2 + 0.4 * t, -21, 2.4};
            else da = c.pos + gira(0.10, 13, 3.0, t, -1.9), v = c.pos + V3{-3.0, 0, 0};
        };
    } else return std::fprintf(stderr, "scena sconosciuta: %s\n", scena.c_str()), 2;

    if (n > 2) dura = std::atof(a[2]);
    std::vector<std::uint8_t> riga(static_cast<std::size_t>(LARGHEZZA_TELA) * 3);
    double avanza = 0;                                           // sessantesimi di simulazione ancora da fare
    for (int q = 0; q < static_cast<int>(dura * 30); ++q) {
        for (avanza += 2 * rallenta; avanza >= 1; avanza -= 1) s.gira(1 / 60.0, ogni);
        V3 da, v;
        camera(q / 30.0, da, v);
        s.foto(p, da, v, luce, focale);
        g.disegna(tela, 14, ALTEZZA_TELA - 26, titolo, 1, Allinea::sinistra, 0);
        for (int y = 0; y < ALTEZZA_TELA; ++y) {
            for (int x = 0; x < LARGHEZZA_TELA; ++x) {
                const auto c = pal.rgb(*(tela.riga(y) + x));
                for (std::size_t k = 0; k < 3; ++k) riga[static_cast<std::size_t>(x) * 3 + k] = c[k];
            }
            if (std::fwrite(riga.data(), 1, riga.size(), stdout) != riga.size()) return 1;
        }
    }
}
