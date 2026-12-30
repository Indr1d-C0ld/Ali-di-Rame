// Officina: fotografa i modelli e le scene, senza finestra. officina <scena> <uscita.bmp> [aereo] [t]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "set.hpp"

int main(int n, char** a) {
    if (n < 3) return std::puts("officina <ritratto|sotto|dietro|muso|fianco|ala|fuoco|flak|pancia|fori> <uscita.bmp> [aereo] [istante]"), 2;
    const std::string quale = a[1], aereo = n > 3 ? a[3] : "hanriot_hd1";
    const double ist = n > 4 ? std::atof(a[4]) : -1;
    auto apri = [](std::string q) {      // «nieuport27+»: con quello che il reparto può montare in più
        const bool piu = q.ends_with('+');
        if (piu) q.pop_back();
        Scheda s = leggi(q);
        s.aggiunta = piu;
        return s;
    };
    Tela tela;
    const Tavolozza pal = Tavolozza::piave();
    Pittore p(tela, pal);
    const V3 luce{0.35, -0.70, 0.62};
    if (quale == "ala" || quale == "fuoco" || quale == "flak" || quale == "pancia" || quale == "fori" || quale == "segni" || quale == "segni_muso" || quale == "olio" || quale == "flette" || quale == "schizzi") {
        Set s(7, quale == "pancia" ? Terreno::vigneto : Terreno::prato);
        const Scheda sc = apri(aereo);
        Automatico pil;
        auto tieni = [&](Scena& z) { z.corpi[0].comandi = pil.comanda(z.corpi[0]); };
        if (quale == "ala") {
            s.z.metti(Velivolo::costruisci(sc, 3), {0, 0, 1800}, 0, 47);
            auto& v = s.z.corpi[0];
            pil.quota = 1800;
            s.gira(1.0, tieni);
            for (auto& c : v.cavi)
                if (c.tipo == Fune::volo && c.lato < 0) c.integro = false, s.z.cronaca.scrivi(1, "tranciato: " + c.nome, Evento::Peso::grave);
            s.gira(3.0, [&](Scena& z) { if (z.corpi.size() == 1) z.corpi[0].comandi.beccheggio = std::min(1.0, z.corpi[0].comandi.beccheggio + 0.05); });
            Set s2(7);
            s2.z.metti(Velivolo::costruisci(sc, 3), {0, 0, 1800}, 0, 47);
            const double quando = [&] { for (const auto& e : s.z.cronaca.eventi) if (e.testo.starts_with("si stacca")) return e.t; return 2.0; }() + (ist < 0 ? 0.16 : ist);
            pil = Automatico{}, pil.quota = 1800;
            s2.gira(1.0, tieni);
            for (auto& c : s2.z.corpi[0].cavi)
                if (c.tipo == Fune::volo && c.lato < 0) c.integro = false, s2.z.cronaca.scrivi(1, "tranciato: " + c.nome, Evento::Peso::grave);
            s2.gira(quando - 1.0, [&](Scena& z) { if (z.corpi.size() == 1) z.corpi[0].comandi.beccheggio = std::min(1.0, z.corpi[0].comandi.beccheggio + 0.05); });
            const V3 c = s2.z.corpi[0].pos;
            s2.foto(p, c + V3{6.5, -8.0, 2.6}, c + V3{-1.2, -0.8, 0.4}, luce);
            didascalia(tela, s2, sc.nome + ": tiranti di volo tranciati, richiamata");
        } else if (quale == "fuoco") {
            s.z.metti(Velivolo::costruisci(sc, 3), {0, 0, 1800}, 0, 42);
            pil.quota = 1800;
            auto& v = s.z.corpi[0];
            s.gira(1.0, tieni);
            v.serbatoi[0].buchi.push_back({0.3, 9e-5}), v.incendia(v.serbatoi[0].parte, 0.4), s.z.cronaca.scrivi(1, "la benzina prende fuoco", Evento::Peso::grave);
            s.gira(ist < 0 ? 8.0 : ist, tieni);
            s.foto(p, v.pos + V3{5.0, -9.5, 2.2}, v.pos + V3{-3.0, 0, 0.5}, luce);
            didascalia(tela, s, sc.nome + ": serbatoio in fiamme");
        } else if (quale == "flak") {
            s.z.metti(Velivolo::costruisci(sc, 3), {-700, 0, 1800}, 0, 42);
            pil.quota = 1800;
            for (int k = 0; k < 7; ++k) s.z.batterie.emplace_back(LFA_M5_8, V3{300.0 * k - 700, 500 - 130.0 * k, 0}, 4, static_cast<std::uint64_t>(40 + k));
            for (auto& b : s.z.batterie) b.err_quota = 0.016, b.err_rotta = 0.03, b.err_velocita = 0.03, b.err_mira = 0.012, b.err_spoletta = 0.008, b.parte_granate = 0.55;
            s.gira(ist < 0 ? 15.6 : ist, tieni);
            const V3 c = s.z.corpi[0].pos;
            s.foto(p, c + V3{12.0, -13.0, 3.5}, c + V3{-6.0, 6.0, 0.5}, luce);
            didascalia(tela, s, sc.nome + ": sotto il tiro della contraerea");
        } else if (quale == "pancia") {
            s.z.metti(Velivolo::costruisci(sc, 3), {-150, -2620, 2.6}, 0, 28, 0.03);
            auto& v = s.z.corpi[0];
            std::vector<Velivolo> via;
            for (int i : {v.id.gamba[0], v.id.gamba[1], v.id.asse}) v.spezza(i, s.z.amb, via, "perso in combattimento");
            s.gira(ist < 0 ? 14.0 : ist, [&](Scena& z) { z.corpi[0].comandi = pil.atterra(z.corpi[0], 0); });
            s.foto(p, v.pos + V3{6.5, -8.0, 2.2}, v.pos + V3{-0.8, 0, 0.2}, luce);
            didascalia(tela, s, sc.nome + ": sulla pancia, senza carrello");
        } else if (quale == "segni" || quale == "segni_muso" || quale == "schizzi") {   // da vicino: ogni tipo di colpo su ogni materiale
            s.z.metti(Velivolo::costruisci(sc, 3), {0, 0, 1800}, 0, 42);
            pil.quota = 1800;
            auto& v = s.z.corpi[0];
            s.gira(0.5, tieni);
            Casuale c(21);
            const bool muso = quale == "segni_muso";
            const Munizione tipi[]{Munizione::ordinaria, Munizione::perforante, Munizione::tracciante, Munizione::ordinaria, Munizione::esplosiva, Munizione::scheggia};
            for (int k = 0; k < (muso ? 34 : 40); ++k) {
                const V3 m = muso ? V3{c.uniforme(0.4, 1.9), c.uniforme(-0.4, 0.3), c.uniforme(-0.4, 0.5)} : V3{c.uniforme(-1.8, 0.9), c.uniforme(-2.6, -0.2), c.uniforme(-0.2, 1.0)}, d = m + (muso ? V3{c.uniforme(2, 20), -30, 6} : V3{-26, -14, 17});
                Colpo q;
                q.tipo = tipi[k % 6], q.massa = q.tipo == Munizione::scheggia ? 0.005 : 0.0113, q.calibro = q.tipo == Munizione::scheggia ? 0.013 : 0.0077;
                q.p = v.in_mondo(d), q.v = v.vel + v.q.ruota(unita(m - d)) * 600;
                v.colpisci(q, 45, s.z.amb);
                for (auto& f : v.parti) f.fuoco = 0;
            }
            s.gira(quale == "schizzi" ? 0.09 : 6.0, tieni);
            for (auto& f : v.parti) f.fuoco = 0;
            if (quale != "schizzi") s.fumi.s.clear();
            if (muso) s.foto(p, v.pos + V3{2.6, -3.0, 0.9}, v.pos + V3{0.9, 0, 0.1}, luce);
            else if (quale == "schizzi") s.foto(p, v.pos + V3{-2.6, -4.6, 2.4}, v.pos + V3{-0.4, -0.6, 0.4}, luce);
            else s.foto(p, v.pos + V3{-1.6, -3.1, 2.7}, v.pos + V3{-0.1, -1.1, 0.7}, luce);
            didascalia(tela, s, sc.nome + ": i segni dei colpi");
        } else if (quale == "olio") {
            s.z.metti(Velivolo::costruisci(sc, 3), {0, 0, 1800}, 0, 42);
            pil.quota = 1800;
            auto& v = s.z.corpi[0];
            s.gira(0.5, tieni);
            for (auto& c : v.cavi)
                if (c.tipo == Fune::olio) c.integro = false;
            v.motore.perdita_acqua = 0.12;
            s.gira(ist < 0 ? 24 : ist, tieni);
            s.foto(p, v.pos + V3{2.3, -5.2, 1.0}, v.pos + V3{-0.3, 0, 0.0}, luce);
            didascalia(tela, s, sc.nome + ": tranciato il tubo dell'olio");
        } else if (quale == "flette") {
            s.z.metti(Velivolo::costruisci(sc, 3), {0, 0, 1800}, 0, 50);
            pil.quota = 1800;
            auto& v = s.z.corpi[0];
            s.gira(0.5, tieni);
            for (std::size_t j = 0; j < 2; ++j) v.parti[static_cast<std::size_t>(v.id.sup[1][1])].giunto.vivo[j] = 0.75;
            s.gira(ist < 0 ? 0.75 : ist, [&](Scena& z) { z.corpi[0].comandi.beccheggio = 1; });
            s.foto(p, v.in_mondo({9.0, 0.6, 1.2}), v.in_mondo({0, 0, 0.4}), luce);
            didascalia(tela, s, sc.nome + ": le ali sotto carico");
        } else {
            s.z.metti(Velivolo::costruisci(sc, 3), {0, 0, 1800}, 0, 42);
            pil.quota = 1800;
            auto& v = s.z.corpi[0];
            s.gira(0.5, tieni);
            Casuale c(11);
            for (int k = 0; k < 42; ++k) {
                const V3 m = V3{c.uniforme(-2.5, 0.6), c.uniforme(-3.0, 0.8), c.uniforme(-0.3, 1.0)}, d = m + V3{-30, -7, 9};
                Colpo q;
                q.p = v.in_mondo(d), q.v = v.vel + v.q.ruota(unita(m - d)) * 640;
                v.colpisci(q, 45, s.z.amb);
            }
            for (int i : {v.id.sup[1][0], v.id.inf[1][1]}) v.parti[static_cast<std::size_t>(i)].tela = 0.62;
            s.gira(0.6, tieni);
            s.foto(p, v.pos + V3{-3.6, -5.6, 3.0}, v.pos + V3{-0.7, -0.7, 0.3}, luce);
            didascalia(tela, s, sc.nome + ": crivellato");
        }
        tela.salva_bmp(a[2], pal);
        return 0;
    }
    Velivolo v = Velivolo::costruisci(apri(aereo), 3);
    const Modello m = Modello::costruisci(v);
    v.pos = {0, 0, 1800}, v.q = Quat::assetto(0.0, 0.04, 0.0), v.motore.giri = 0;
    for (auto& g : v.altri) g.motore.giri = 0;          // eliche ferme anche sui plurimotori
    V3 da{6.0, -6.2, 1801.9};
    if (v.scheda().grande() && quale == "ritratto") da = {9.0, -9.8, 1803.0};
    if (quale == "sotto") v.q = Quat::assetto(0.15, 0.10, -0.95), da = {4.0, -8.5, 1797.5};
    if (quale == "dietro") da = {-7.0, -4.6, 1802.8};
    if (quale == "muso") da = {3.6, -2.2, 1800.9};
    if (quale == "fianco") da = {-0.8, -8.5, 1800.5};
    p.comincia(Occhio::guarda(da, v.pos + V3{quale == "muso" ? 0.4 : -0.7, 0, 0.1}), luce);
    paesaggio(p, 0);
    p.aereo(v, m), p.aviatore(v, v.q.ruota({1, 0.25, 0.05})), p.contorni();
    tela.salva_bmp(a[2], pal);
    std::printf("%zu vertici, %zu triangoli\n", m.v.size(), m.t.size());
}
