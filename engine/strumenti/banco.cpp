// Banco di prova: stampa che cosa esce dalla scheda di un aereo. Serve a tarare e a scrivere i dossier.
#include <cstdio>
#include <cstdlib>
#include <string>

#include <algorithm>

#include "nucleo/clima.hpp"
#include "nucleo/velivolo.hpp"

using namespace kots;

int main(int n, char** v) {
    for (int i = 1; i < n; ++i) {
        const std::string nome = v[i];                  // «brandenburg_c1_notte:1» col secondo carico, «:-1» senza bombe
        const auto due = nome.find(':'), chiocciola = nome.find('@');      // «spad7@19180601»: com'era quel giorno
        Scheda s = Scheda::carica(std::string(KOTS_DATI "/aerei/") + nome.substr(0, std::min(due, chiocciola)) + ".toml");
        if (const int g = chiocciola != std::string::npos ? std::atoi(nome.c_str() + chiocciola + 1) : 0) s = s.al(giorno_di(g / 10000, g / 100 % 100, g % 100));
        if (due != std::string::npos) s.appendi(std::atoi(nome.c_str() + due + 1));
        Velivolo a = Velivolo::costruisci(s);
        double S = 0, x = 0;
        for (const auto& t : a.strisce)
            if (t.piano < 2) S += t.area, x += t.area * t.pos.x;
        const V3 c = a.baricentro();
        const Inerzia in = a.inerzia();
        std::printf("\n== %s\npezzi %zu, massa %.1f kg, S %.2f m2, cg (%.3f %.3f %.3f), quarto medio x %.3f, I %.0f %.0f %.0f, resistenza x%.2f\n", s.nome.c_str(), a.parti.size(), a.massa(), S, c.x,
                    c.y, c.z, x / S, in.xx, in.yy, in.zz, a.cda_scala);
        const double vm = s.storia.vmax_kmh / 3.6;
        const double d1 = a.momento_a(40, 0, 0.02, 0, 0).y, d2 = a.momento_a(40, 0, 0.06, 0, 0).y;
        const double z1 = a.momento_a(40, 0, 0.04, 0.05, 0).z, r1 = a.momento_a(40, 0, 0.04, 0.05, 0).x;
        std::printf("dM/dalfa %.0f (positivo = stabile), dN/dbeta %.0f (negativo = stabile), dL/dbeta %.0f\n", (d2 - d1) / 0.04, z1 / 0.05, r1 / 0.05);
        for (double k = 0.42; k < 1.05; k += 0.07) {
            const auto e = a.equilibrio(vm * k, 0, 1);
            std::printf("  %5.0f km/h  alfa %5.1f  equil %+.2f  spinta %5.0f  resist %5.0f  giri %5.0f  salita %+5.2f m/s%s\n", vm * k * 3.6, e.alfa / GRADI, e.equilibratore, e.spinta, e.resistenza, e.giri,
                        e.salita, e.trovato ? "" : "  (!)");
        }
        for (double h = 0; h <= 6000; h += 1000) {
            double best = -99, vb = 0, vmax = 0;
            for (double k = 0.40; k < 1.2; k += 0.02) {
                const auto e = a.equilibrio(vm * k, h, 1);
                if (!e.trovato) continue;
                if (e.salita > best) best = e.salita, vb = vm * k;
                if (e.salita > 0) vmax = vm * k;
            }
            std::printf("  quota %4.0f: salita %5.2f m/s a %3.0f km/h, massima %3.0f km/h\n", h, best, vb * 3.6, vmax * 3.6);
        }
        for (double h = 0, t = 0; h < 4000; h += 250) {   // il tempo di salita, da confrontare con la scheda
            double best = 0.05;
            for (double k = 0.50; k < 0.9; k += 0.04)
                if (const auto e = a.equilibrio(vm * k, h + 125, 1); e.trovato) best = std::max(best, e.salita);
            t += 250 / best;
            for (const auto& q : s.storia.salita)
                if (std::abs(q[0] - h - 250) < 1) std::printf("  a %4.0f m in %4.0f s; storia %4.0f\n", q[0], t, q[1]);
        }
        for (const auto& c2 : a.cavi)
            if (c2.lato >= 0 && (c2.tipo == Fune::volo || c2.tipo == Fune::atterraggio)) std::printf("  %-44s %6.0f N\n", c2.nome.c_str(), c2.limite);
        for (int k : {a.id.sup[0][0], a.id.sup[0][1], a.id.sup[0][2], a.id.inf[0][0], a.id.inf[0][1], a.id.centro, a.id.fus + 1, a.id.fus + 2, a.id.fus + 3, a.id.motore, a.id.asse}) {
            const auto& p = a.parti[static_cast<std::size_t>(k)];
            std::printf("  %-34s f %8.0f  m %8.0f  t %8.0f\n", p.nome.c_str(), p.giunto.f, p.giunto.m, p.giunto.t);
        }
    }
}
