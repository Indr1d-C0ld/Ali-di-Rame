// Quanto processore costa ogni tappa di un quadro. Tempo di CPU, non d'orologio: vale anche a macchina carica.
// Per ogni tappa due numeri: tutto il lavoro / la parte che resta su un filo solo. Il quadro dura circa: seconda + (prima − seconda) / fili.
#include <cstdio>
#include <ctime>
#include <functional>
#include <string>
#include <tuple>
#include <vector>

#include "grafica/figura.hpp"
#include "grafica/pittore.hpp"
#include "../grafica/src/fili.hpp"
#include "nucleo/scena.hpp"
#include "../app/volo.hpp"

using namespace kots;

namespace {
double ms(clockid_t q);
double da_solo() { return ms(CLOCK_THREAD_CPUTIME_ID); }
double ms(clockid_t q) {
    timespec t;
    clock_gettime(q, &t);
    return static_cast<double>(t.tv_sec) * 1000 + static_cast<double>(t.tv_nsec) * 1e-6;
}
struct Tappe {
    struct Voce { const char* nome; double tutti = 0, solo = 0; };
    std::vector<Voce> v;
    double t = 0, s = 0;
    void via() { t = ms(CLOCK_PROCESS_CPUTIME_ID), s = da_solo() - Squadra::diviso; }
    void segna(const char* n) {
        const double a = ms(CLOCK_PROCESS_CPUTIME_ID), b = da_solo() - Squadra::diviso;
        auto e = v.begin();
        while (e != v.end() && std::string(e->nome) != n) ++e;
        if (e == v.end()) v.push_back({n}), e = v.end() - 1;
        e->tutti += a - t, e->solo += b - s, via();
    }
    void scrivi(const char* titolo, int giri) const {
        double a = 0, b = 0;
        std::printf("%-20s", titolo);
        for (const auto& x : v) std::printf("  %s %.1f/%.1f", x.nome, x.tutti / giri, x.solo / giri), a += x.tutti, b += x.solo;
        const int k = Squadra::comune().fili();
        std::printf("  = %.1f/%.1f, con %d fili liberi circa %.1f ms\n", a / giri, b / giri, k, (b + (a - b) / k) / giri);
    }
};
}  // namespace

int main(int n, char** a) {
    const int giri = n > 1 ? std::stoi(a[1]) : 12;
    Tela tela;
    const Tavolozza pal = Tavolozza::piave();
    Pittore p(tela, pal);
    const V3 sole{0.35, -0.70, 0.62};
    std::puts("ms di processore a quadro, tutto / su un filo solo");
    Squadra::orologio = da_solo;
    auto misura = [&](const char* titolo, const std::function<void(Tappe&)>& quadro) {
        Tappe t;
        quadro(t);   // il primo giro prepara le tabelle e non conta
        t.v.clear();
        for (int i = 0; i < giri; ++i) quadro(t);
        t.scrivi(titolo, giri);
    };
    {
        Scena z(3);
        const Scheda s = Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml");
        z.metti(Velivolo::costruisci(s, 3), {0, 0, 1200}, 0, 42);
        const Modello m = Modello::costruisci(z.corpi[0]);
        Automatico pil;
        pil.quota = 1200;
        misura("aereo in volo", [&](Tappe& t) {
            t.via();
            z.avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = pil.comanda(q.corpi[0]); });
            t.segna("fisica");
            const V3 v = z.corpi[0].pos;
            p.comincia(Occhio::guarda(v + V3{-11, 3, 3}, v), sole), t.segna("pulizia");
            paesaggio(p, 0), t.segna("paesaggio");
            p.campagna(&z.campagna), t.segna("campagna");
            p.aereo(z.corpi[0], m), t.segna("aereo");
            p.aviatore(z.corpi[0], {1, 0, 0}), t.segna("pilota");
            p.contorni(), t.segna("contorni");
        });
    }
    // a terra: autocarro carico, pezzo coi serventi, colonna di quattordici uomini, visti da vicino
    auto mezzo = [](const char* q, std::uint64_t seme) { return Mezzo::costruisci(SchedaMezzo::carica(std::string(KOTS_DATI "/mezzi/") + q + ".toml"), seme, false); };
    const char* const nomi[]{"autocarro in marcia", "pezzo coi serventi", "colonna di fanti"};
    for (int q = 0; q < 3; ++q) {
        Scena y(5);
        Parco parco;
        Fumi fumi(1);
        y.strade.push_back({V3{-900, 0, 0}, V3{1400, 0, 0}, 2.8}), y.sgombra({-900, 0, 0}, {1400, 0, 0}, 9);
        if (q < 2) {
            y.equipaggia(y.metti_mezzo(mezzo(q ? "cannone_8cm_m5_8" : "fiat_18bl", 5), {0, 0, 0}, 0));
            if (!q) y.mezzi[0].velocita_voluta = 5, y.mezzi[0].meta = {900, 0, 0}, y.mezzi[0].ha_meta = true;
        } else y.schiera(Divisa::fante_it, 14, {0, 0, 0}, {900, 0, 0}, 5);
        misura(nomi[q], [&](Tappe& t) {
            t.via();
            y.avanza(1 / 60.0);
            for (const auto& mz : y.mezzi) fumi.emetti(mz, 1 / 60.0);
            fumi.avanza(1 / 60.0, V3{});
            t.segna("fisica");
            const V3 c = q < 2 ? y.mezzi[0].pos : y.uomini[6].centro();
            p.comincia(Occhio::guarda(c + V3{4.5, -6.5, 2.0}, c + V3{0, 0, 0.6}), sole), prepara_terra(p, y), t.segna("pulizia");
            paesaggio(p, 0), t.segna("paesaggio");
            p.campagna(&y.campagna), t.segna("campagna");
            disegna_terra(p, y, parco), t.segna("figure");
            p.contorni(), t.segna("contorni");
            fumi.disegna(p), t.segna("fumi");
        });
    }
    for (const bool giu : {false, true}) {      // il fuoco visto da vicino: in volo dopo dieci secondi, e fra i rottami
        Scena z(4);
        Fumi fumi(1);
        z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml"), 4), {0, 0, giu ? 30.0 : 2500.0}, 0, 44, giu ? -0.65 : 0);
        z.corpi[0].incendia(z.corpi[0].serbatoi[0].parte, 0.9);
        Automatico pil;
        pil.quota = 2500;
        const auto passo = [&] {
            z.avanza(1 / 60.0, [&](Scena& q) { if (!giu) q.corpi[0].comandi = pil.comanda(q.corpi[0]); });
            for (const auto& c : z.corpi) fumi.emetti(c, 1 / 60.0);
            fumi.avanza(1 / 60.0, V3{});
        };
        for (int i = 0; i < 600; ++i) passo();
        const Modello m = Modello::costruisci(z.corpi[0]);
        misura(giu ? "rottami che bruciano" : "aereo in fiamme", [&](Tappe& t) {
            t.via(), passo(), t.segna("fisica");
            const V3 v = z.corpi[0].pos + V3{0, 0, giu ? 1.0 : 0.0};
            p.comincia(Occhio::guarda(v + V3{-14, 6, 4}, v), sole), t.segna("pulizia");
            paesaggio(p, 0), t.segna("paesaggio");
            p.campagna(&z.campagna), t.segna("campagna");
            p.aereo(z.corpi[0], m), t.segna("aereo");
            p.contorni(), t.segna("contorni");
            fumi.disegna(p), t.segna("fumi");
        });
    }
    {   // il cielo pieno di fumo: ottanta scoppi di ogni età, e uno a venti metri
        Fumi fumi(1);
        const V3 o{0, 0, 1800};
        Casuale c(4);
        for (int k = 0; k < 81; ++k) {
            const V3 q = k ? o + V3{c.uniforme(80, 1500), c.uniforme(-600, 600), c.uniforme(-250, 250)} : o + V3{20, 2, 1};
            fumi.scoppio({0, q, {150, 90, 260}, k % 3 ? Proietto::shrapnel : Proietto::granata, c.prossimo(), k % 3 ? Carica::nera : k % 2 ? Carica::tritolo : Carica::ammonal, k % 3 ? 0.08 : 0.45, 1, 1, k % 5 == 0}, Meteo::sereno());
            if (k) for (double e = c.uniforme(0.5, 60); e > 0; e -= 0.5) fumi.nuvole.back().passo(0.5, {});
        }
        fumi.s.clear();
        misura("81 scoppi in cielo", [&](Tappe& t) {
            t.via();
            fumi.avanza(1 / 600.0, {}), t.segna("fisica");
            p.comincia(Occhio::guarda(o, o + V3{1, 0, 0}), sole), t.segna("pulizia");
            paesaggio(p, 0), t.segna("paesaggio");
            fumi.disegna(p), t.segna("fumi");
        });
    }
    // la campagna in rilievo, a volo radente: dove le case e gli alberi sono più fitti
    const std::tuple<const char*, double, double, double> luoghi[]{{"Castelfranco, 90 m", 45.6714, 11.9269, 90}, {"Montello, 60 m", 45.8080, 12.0900, 60}, {"campi, 40 m", 45.6400, 12.0300, 40}, {"campi, 600 m", 45.6400, 12.0300, 600}};
    for (const auto& [nome, lat, lon, alto] : luoghi) {
        const V3 c = Teatro::piave().da_geo(lat, lon);
        double passo = 0;
        misura(nome, [&](Tappe& t) {
            const V3 o{c.x - 500 + (passo += 8), c.y, alto};
            t.via();
            p.comincia(Occhio::guarda(o, o + V3{1, 0, -0.12}), sole), t.segna("pulizia");
            paesaggio(p, 0), t.segna("paesaggio");
            p.campagna(nullptr), t.segna("campagna");
            p.contorni(), t.segna("contorni");
        });
    }
    // il gioco vero, in duello: le viste e il rapporto
    Volo v(0);
    v.avversario(2), v.automatico();
    Tasti t;
    const std::pair<int, const char*> viste[]{{2, "duello, in cabina"}, {0, "duello, da dietro"}, {3, "duello, verso l'altro"}};
    for (const auto& [k, nome] : viste) {
        v.guarda(k);
        for (int i = 0; i < 40; ++i) v.avanza(1 / 60.0, t), v.disegna(p);
        Tappe s;
        s.via();
        for (int i = 0; i < 60; ++i) v.avanza(1 / 60.0, t), s.segna("fisica"), v.disegna(p), s.segna("disegno");
        s.scrivi(nome, 60);
    }
    const auto r = v.rapporto();
    r->disegna(tela);
    Tappe s;
    s.via();
    for (int i = 0; i < 60; ++i) r->avanza(1 / 60.0), r->disegna(tela), s.segna("tutto");
    s.scrivi("rapporto di volo", 60);
}
