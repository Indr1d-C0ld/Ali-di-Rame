// Campo: fotografa mezzi, pezzi e uomini a terra, senza finestra. campo <scena> <uscita.bmp> [parte] [vista|istante]
#include <cstdlib>

#include "set.hpp"

static Mezzo mezzo(const std::string& n, bool mun = false, std::uint64_t s = 3) { return Mezzo::costruisci(SchedaMezzo::carica(KOTS_DATI "/mezzi/" + n + ".toml"), s, mun); }

int main(int n, char** a) {
    if (n < 3) return std::puts("campo <mezzo|servizio|parata|volto> <uscita.bmp> [quale] [vista]"), 2;
    const std::string scena = a[1], quale = n > 3 ? a[3] : "fiat_18bl", vista = n > 4 ? a[4] : "tre_quarti";
    const double ist = n > 5 ? std::atof(a[5]) : -1;
    Tela tela;
    const Tavolozza pal = Tavolozza::piave();
    Pittore p(tela, pal);
    const V3 luce = unita(V3{0.35, -0.70, 0.62});
    Set s(7);
    const V3 O{40, -2600, 0};
    if (scena == "mezzo" || scena == "servizio") {
        const int k = s.z.metti_mezzo(mezzo(quale, quale == "fiat_18bl" && vista != "truppa"), O, 0);
        if (scena == "servizio") s.z.equipaggia(k);
        auto& m = s.z.mezzi[0];
        if (m.art.c_e) m.punta(unita(V3{0.75, -0.55, 0.75}));
        s.gira(ist < 0 ? 4.0 : ist, [&](Scena& z) {
            V3 b, d;
            if (scena == "servizio" && z.t > 2.5) z.mezzi[0].spara(z.amb, z.botti, b, d);
        });
        V3 da{6.2, -6.4, 2.6}, v{-0.2, 0, 1.05};
        double foc = 614.4;
        if (vista == "fianco") da = {-0.3, -9.4, 1.7};
        if (vista == "dietro") da = {-7.4, -5.0, 3.2}, v = {-0.6, 0, 1.2};
        if (vista == "muso") da = {4.6, -2.1, 1.7}, v = {1.6, 0, 1.05};
        if (vista == "alto") da = {4.5, -4.5, 6.0};
        if (vista == "ruota") da = {-0.2, -3.6, 1.0}, v = {-1.4, -0.4, 0.7};
        if (vista == "guida") da = {-0.8, 3.4, 2.9}, v = {0.8, -0.1, 1.3};
        if (vista == "pezzo") da = {-2.4, -3.8, 2.9}, v = {-1.0, 0, 1.7};
        if (m.scheda().fisso && vista == "pezzo") da = {-2.6, -3.3, 2.5}, v = {0, 0, 1.0};
        if (m.scheda().fisso && vista == "tre_quarti") da = {-5.2, -5.6, 3.6}, v = {0, 0, 0.9};
        s.foto(p, O + da, O + v, luce, foc);
    } else if (scena == "parata") {
        const Divisa d[]{Divisa::fante_it, Divisa::artigliere_it, Divisa::autiere_it, Divisa::pilota_it, Divisa::fante_au, Divisa::artigliere_au, Divisa::fante_au, Divisa::pilota_au};
        for (int i = 0; i < 8; ++i) {
            Uomo u(d[i], static_cast<std::uint64_t>(3 + i * 3 + (n > 5 ? std::atoi(a[5]) : 0)));
            if (d[i] == Divisa::autiere_it || d[i] == Divisa::pilota_it || d[i] == Divisa::pilota_au) u.elmetto = false;
            u.zaino = i == 0 || i == 6;
            const double prua = vista == "schiena" ? PI / 2 - 0.5 : vista == "fianco" ? 0.1 : -PI / 2 + 0.35;
            s.z.metti_uomo(u, O + V3{(i - 3.5) * 0.95, 0, 0}, prua);
        }
        s.gira(0.8);
        s.foto(p, O + V3{0, -4.6, 1.45}, O + V3{0, 0, 0.92}, luce, 560);
    } else if (scena == "pallone") {   // quale: drachen|avorio; vista: fianco|cesta|terra|fuoco|vela; istante: da quando brucia
        const bool nostro = quale == "avorio";
        s.z.tempo_che_fa(Meteo::sereno());
        s.z.meteo.vento = {-4, 1.5, 0};
        const int k = s.z.metti_pallone(Pallone::alza_a(nostro ? Pallone::Tipo::avorio : Pallone::Tipo::drachen, nostro, O, vista == "terra" ? 60 : 420, 3));
        auto& b = s.z.palloni[static_cast<std::size_t>(k)];
        if (ist >= 0) b.fuoco = 0.05;
        s.gira(ist < 0 ? 1.0 : ist);
        const V3 av{std::cos(b.prua), std::sin(b.prua), 0}, si{-av.y, av.x, 0};
        V3 da = b.pos + av * 16 - si * 38 + V3{0, 0, 4}, v = b.pos + V3{0, 0, -4};
        if (vista == "cesta") da = b.cesta() + av * 3.4 - si * 3.2 + V3{0, 0, 1.4}, v = b.cesta() + V3{0, 0, 0.5};
        if (vista == "coda") da = b.pos - av * 36 - si * 18 + V3{0, 0, 6};
        if (vista == "terra") da = O + V3{11, -13, 2.2}, v = O + V3{0, 0, 9};
        if (vista == "vela") da = b.up + av * 7 - si * 11 + V3{0, 0, 3}, v = b.up + V3{0, 0, 4};
        s.foto(p, da, v, luce);
    } else if (scena == "ponte") {     // vista: tre_quarti|vicino; istante: secondi dopo la bomba
        const int k = s.z.metti_ponte(Ponte::getta(O + V3{-30, 0, 0}, O + V3{30, 0, 0}, quale == "nostro"));
        s.z.schiera(quale == "nostro" ? Divisa::fante_it : Divisa::fante_au, 14, O + V3{-6, 0, 0}, O + V3{40, 0, 0}, 5);
        if (ist >= 0) s.z.granata(s.z.ponti[static_cast<std::size_t>(k)].centro(6) + V3{0.8, 1.0, 0.1}, 4.2);
        s.gira(ist < 0 ? 2.0 : ist);
        s.foto(p, O + (vista == "vicino" ? V3{9, -7, 3.2} : V3{24, -22, 11}), O + V3{vista == "vicino" ? 1.0 : 0.0, 0, 0.8}, luce);
    } else if (scena == "nido") {
        s.z.metti_nido(O, quale == "nostro", -0.9, 5);
        if (ist >= 0) s.z.metti(Velivolo::costruisci(leggi(quale == "nostro" ? "albatros_d3_oef153" : "hanriot_hd1"), 3), O + V3{380, -420, 190}, 2.3, 42);
        Automatico pil;
        pil.quota = 190, pil.prua = 2.3;
        s.gira(ist < 0 ? 1.0 : ist, [&](Scena& z) { if (!z.corpi.empty()) z.corpi[0].comandi = pil.comanda(z.corpi[0]); });
        s.foto(p, O + (vista == "dietro" ? V3{-3.6, 2.6, 2.3} : V3{2.6, -3.6, 1.7}), O + V3{0, 0, 0.6}, luce);
    } else if (scena == "incendio") {   // il campo che brucia
        s.z.ambienta(Teatro::piave());
        auto& b = s.z.basi[3];
        for (auto& c : b.cose) if (c.tipo == Arredo::hangar || c.tipo == Arredo::fusto) { c.fuoco = 0.4; break; }
        s.gira(ist < 0 ? 12 : ist);
        const V3 c = b.linea(5);
        for (auto& q : b.cose) if (q.fuoco > 0) { s.foto(p, q.mondo({34, 16, 9}), q.mondo({0, 0, 3}), luce); break; }
        (void)c;
    } else if (scena == "volo") {   // un campo di volo: quale = base:aereo; vista; istante. Senza istante: tutti pronti, prima del contatto
        const std::size_t due = quale.find(':');
        const std::string casa = due == std::string::npos ? "S. Luca" : quale.substr(0, due), che = due == std::string::npos ? "hanriot_hd1" : quale.substr(due + 1);
        s.z.ambienta(Teatro::piave()), s.z.tempo_che_fa(Meteo::sereno());
        int bi = 0;
        for (std::size_t i = 0; i < s.z.basi.size(); ++i)
            if (s.z.basi[i].campo->nome == casa) bi = static_cast<int>(i);
        const Base& b = s.z.basi[static_cast<std::size_t>(bi)];
        const Scheda sc = leggi(che);
        for (int i = 0; i < 5; ++i) {
            Velivolo v = Velivolo::costruisci(sc, static_cast<std::uint64_t>(3 + i));
            if (i) v.pilota.presente = false;
            const int k = s.z.metti(std::move(v), {}, 0, 0);
            posa_a_terra(s.z.corpi[static_cast<std::size_t>(k)], i ? b.linea(2 + i + (i > 2)) : b.partenza(), i ? b.campo->prua - PI / 2 + 0.03 * (i % 3 - 1) : b.prua()), s.z.corpi[static_cast<std::size_t>(k)].spegni_e_raffredda();
        }
        s.avieri.schiera(s.z, 0, bi, 77);
        bool chiesto = false;
        s.gira(ist < 0 ? 2.0 : 2.0 + ist, [&](Scena& z) {
            auto& v = z.corpi[0];
            using F = Avieri::Fase;
            if (ist > 0 && !chiesto && z.t > 2.0) chiesto = true, s.avieri.contatto();
            if (s.avieri.fase == F::gira) { v.comandi.manetta = s.avieri.da < 4 ? 0.35 : s.avieri.da < 7 ? 1.0 : 0.25, v.comandi.beccheggio = 1; if (s.avieri.da > 9) s.avieri.via_i_tacchi(); }
            if (s.avieri.fase == F::liberi || (s.avieri.fase == F::via_tacchi && s.avieri.da > 2.2)) { static Automatico pil; v.comandi = pil.decolla(v, b.prua(), b.quota); }
        });
        const auto& v = s.z.corpi[0];
        const V3 f = unita([&] { V3 q = v.q.ruota({1, 0, 0}); q.z = 0; return q; }()), l{-f.y, f.x, 0};
        V3 da = v.pos + f * 8 - l * 8.5 + V3{0, 0, 1.2}, guarda = v.pos + V3{0, 0, 0.4};
        if (vista == "elica") da = v.pos + f * 5.4 - l * 3.6 + V3{0, 0, 0.7}, guarda = v.pos + f * 1.9 + V3{0, 0, 0.1};
        if (vista == "tacchi") da = v.pos + f * 3.4 + l * 6.8 + V3{0, 0, 0.6}, guarda = v.pos + f * 0.6 + l * 1.2 - V3{0, 0, 0.5};
        if (vista == "coda") da = v.pos - f * 8.6 + l * 4.4 + V3{0, 0, 0.9}, guarda = v.pos - f * 2.0;
        if (vista == "pilota") da = v.pos - f * 11.5 + V3{0, 0, 2.8}, guarda = v.pos + f * 6.0 + V3{0, 0, 0.6};
        if (vista == "linea") da = b.mondo(-190, 118) + V3{0, 0, 4.5}, guarda = b.mondo(0, 172) + V3{0, 0, 2.0};
        if (vista == "tende") da = b.mondo(-40, 128) + V3{0, 0, 2.2}, guarda = b.mondo(30, 182) + V3{0, 0, 3.0};
        if (vista == "hangar") da = b.mondo(b.cose[0].pos.x == 0 ? 0 : b.u(b.cose[0].pos) - 24, b.v(b.cose[0].pos) - 34) + V3{0, 0, 2.4}, guarda = b.cose[0].pos + V3{0, 0, 3};
        if (vista == "manica") da = b.mondo(255, 128) + V3{0, 0, 2.6}, guarda = b.mondo(270, 150) + V3{0, 0, 4.0};
        if (vista == "alto") da = b.mondo(-420, -260) + V3{0, 0, 220}, guarda = b.mondo(0, 60);
        if (vista == "altissimo") da = b.mondo(-700, -900) + V3{0, 0, 900}, guarda = b.mondo(0, 60);
        s.foto(p, da, guarda, luce, 614.4);
    } else if (scena == "marcia") {   // la colonna sulla strada bianca: camion e fanti; quale = it | au
        const Divisa d = quale == "au" ? Divisa::fante_au : Divisa::fante_it;
        s.z.strade.push_back({O + V3{-300, 0, 0}, O + V3{900, 0, 0}, 2.8}), s.z.sgombra(O + V3{-300, 0, 0}, O + V3{900, 0, 0}, 5.0);
        s.z.schiera(d, 14, O + V3{14, 0, 0}, O + V3{600, 0, 0}, 3);
        if (d == Divisa::fante_it) {
            const int k = s.z.metti_mezzo(mezzo("fiat_18bl"), O + V3{-14, 0, 0}, 0);
            s.z.equipaggia(k);
            s.z.mezzi[0].velocita_voluta = 1.45, s.z.mezzi[0].meta = O + V3{700, 0, 0}, s.z.mezzi[0].ha_meta = true;
        }
        s.gira(ist < 0 ? 9 : ist);
        const V3 c = s.z.uomini[4].pos;
        if (vista == "vicino") s.foto(p, c + V3{4.6, -3.6, 1.55}, c + V3{0, 0, 0.95}, luce);
        else if (vista == "fianco") s.foto(p, c + V3{0.5, -6.0, 1.5}, c + V3{0, 0, 0.95}, luce);
        else s.foto(p, c + V3{9.5, -7.5, 2.6}, c + V3{-3.5, 0, 0.9}, luce);
    } else if (scena == "attacco") {   // un caccia mitraglia la colonna
        const bool it = quale != "au";
        s.z.strade.push_back({O + V3{-300, 0, 0}, O + V3{900, 0, 0}, 2.8}), s.z.sgombra(O + V3{-300, 0, 0}, O + V3{900, 0, 0}, 5.0);
        s.z.schiera(it ? Divisa::fante_it : Divisa::fante_au, 14, O + V3{14, 0, 0}, O + V3{600, 0, 0}, 3);
        if (it) {
            const int k = s.z.metti_mezzo(mezzo("fiat_18bl"), O + V3{-6, 0, 0}, 0);
            s.z.equipaggia(k);
            s.z.mezzi[0].velocita_voluta = 1.5, s.z.mezzi[0].meta = O + V3{700, 0, 0}, s.z.mezzi[0].ha_meta = true;
        }
        const Scheda sc = leggi(it ? "albatros_d3_oef153" : "hanriot_hd1");
        s.gira(4);
        const double quota = 150, lon = 560;
        const V3 m = it ? s.z.mezzi[0].pos : s.z.uomini[5].pos;
        const double be = -std::atan2(quota - 1.5, lon);
        s.z.metti(Velivolo::costruisci(sc, 3), m + V3{-lon, 12, quota}, -0.02, 52, be);
        const double dur = ist < 0 ? 10 : ist;
        Automatico pil;
        pil.quota = 160;
        s.gira(dur, [&](Scena& z) {
            const auto& u = z.uomini[5];
            z.corpi[0].comandi = pil.mitraglia(z.corpi[0], (it ? z.mezzi[0].pos : u.pos) + V3{0, 0, 0.8});
            if (std::getenv("KOTS_NUMERI") && static_cast<int>(z.t * 480 + 0.5) % 240 == 0) {
                int giu = 0, male = 0;
                for (const auto& x : z.uomini) giu += x.fare == Fare::a_terra || x.fare == Fare::spara, male += !x.macchie.empty();
                const auto& v = z.corpi[0];
                V3 me;
                int nn = 0;
                for (std::size_t g = z.impatti.size() > 8 ? z.impatti.size() - 8 : 0; g < z.impatti.size(); ++g) me += z.impatti[g].p - (it ? z.mezzi[0].pos : u.pos), ++nn;
                if (nn) std::printf("  impatti: scarto medio %.1f avanti, %.1f a sinistra   ", me.x / nn, me.y / nn);
                std::printf("t %.1f  dist %.0f  quota %.0f  %.0f km/h  %.1f g  beccheggio %.0f°  fuoco %d  colpi %zu  impatti %zu  a terra %d  feriti %d\n", z.t, norma(v.pos - u.pos), v.pos.z, v.velocita * 3.6, v.carico, assetto_di(v.q).beccheggio / GRADI, v.comandi.fuoco, z.colpi.size(), z.impatti.size(), giu, male);
            }
        });
        const V3 c = it ? s.z.mezzi[0].pos : s.z.uomini[5].pos;
        if (vista == "largo") s.foto(p, c + V3{17, -14, 5.5}, c + V3{-1, 2, 1.0}, luce);
        else if (vista == "aereo") s.foto(p, s.z.corpi[0].pos + V3{-11, -3, 3.5}, c, luce);
        else s.foto(p, c + V3{8.6, -7.2, 2.4}, c + V3{0.5, 0.4, 0.9}, luce);
        didascalia(tela, s, "");
    } else if (scena == "granata") {   // una granata da campagna accanto
        const int k = s.z.metti_mezzo(mezzo(quale, quale == "fiat_18bl" && vista == "munizioni"), O, 0);
        s.z.equipaggia(k);
        s.gira(1.5);
        const double d = n > 6 ? std::atof(a[6]) : 3.0;
        s.z.granata(O + V3{0.6, -1.0 - d, 0.15}, 5.0);
        s.gira(ist < 0 ? 0.35 : ist);
        s.foto(p, O + V3{7.0, -8.6, 3.0}, O + V3{-0.3, -0.6, 1.1}, luce);
        didascalia(tela, s, "");
    } else if (scena == "crivellato" || scena == "incendio") {
        const int k = s.z.metti_mezzo(mezzo(quale, scena == "incendio"), O, 0);
        if (scena == "crivellato") s.z.equipaggia(k);
        s.gira(1.0);
        Casuale c(5);
        const auto& mi = s.z.mezzi[0].scheda();
        for (int i = 0; i < (scena == "incendio" ? 24 : 70); ++i) {
            const V3 m = O + V3{mi.fisso ? c.uniforme(-1.6, 1.4) : c.uniforme(-3.0, 2.2), c.uniforme(-0.9, 0.9), c.uniforme(0.4, 2.3)}, da = m + V3{35, -60, 42};
            Traccia t;
            t.c.p = da, t.c.v = unita(m - da) * 640, t.vita = 1, t.c.tipo = Munizione::ordinaria;
            s.z.colpi.push_back(t);
            s.gira(1 / 60.0);
        }
        if (scena == "incendio") {
            auto& m = s.z.mezzi[0];
            m.incendia(m.trova(Organo::serbatoio), 0.6);
            s.z.a_caccia = false;
        }
        s.gira(ist < 0 ? 3.0 : ist);
        V3 da{5.4, -6.0, 2.5}, v{0.1, 0, 1.0};
        if (vista == "vicino") da = {4.0, -3.4, 1.9}, v = {1.2, 0, 1.0};
        if (vista == "cassone") da = {-4.6, -4.6, 2.6}, v = {-1.2, 0, 1.3};
        s.foto(p, O + da, O + v, luce);
        didascalia(tela, s, "");
    } else if (scena == "volto") {
        const Divisa d = quale == "it" ? Divisa::fante_it : quale == "au" ? Divisa::fante_au : quale == "autiere" ? Divisa::autiere_it : quale == "pilota" ? Divisa::pilota_it : Divisa::artigliere_it;
        for (int i = 0; i < 3; ++i) {
            Uomo u(d, static_cast<std::uint64_t>(5 + i * 4));
            if (d == Divisa::autiere_it || d == Divisa::pilota_it) u.elmetto = false;
            u.zaino = i == 1;
            s.z.metti_uomo(u, O + V3{(i - 1) * 0.75, 0, 0}, -PI / 2 + (i - 1) * 0.5);
        }
        s.gira(0.8);
        s.foto(p, O + V3{0.1, -2.1, 1.62}, O + V3{0, 0, 1.36}, luce, 700);
    }
    tela.salva_bmp(a[2], pal);
}
