#pragma once
// Il topo in volo: gira la testa di chi guida, muove l'arma di chi sta dietro. Che cosa se ne vuole lo decide chi gioca, nella pagina dei comandi (F2). Senza SDL.

#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>

#include "nucleo/scrittura.hpp"
#include "volo.hpp"

namespace kots {

struct Topo {
    static constexpr double TESTA = 0.0030, ARMA = 0.0021;    // rad per punto, alla sensibilità di fabbrica: la testa è più svelta della canna
    bool guarda = true;            // il topo gira la testa del pilota; se no resta libero sullo schermo
    double svelto = 1.0;           // sensibilità, da 0.25 a 3
    bool rovescio = false;         // in avanti si guarda in giù

    // quello che si è raccolto dagli eventi, e che il prossimo passo della fisica consuma
    double testa_x = 0, testa_y = 0, arma_x = 0, arma_y = 0;

    void mosso(double dx, double dy, bool all_arma, bool altrove) {      // punti dello schermo, a destra e in basso positivi; altrove: il tasto destro è giù
        const double x = -dx * svelto, y = (rovescio ? dy : -dy) * svelto;
        if (all_arma && !altrove) arma_x += x * ARMA, arma_y += y * ARMA;
        else if (all_arma || guarda) testa_x += x * TESTA, testa_y += y * TESTA;
    }
    void consuma(Tasti& t) { t.sguardo_x = testa_x, t.sguardo_y = testa_y, t.mira_x = arma_x, t.mira_y = arma_y, dimentica(); }      // una volta sola, anche se il tempo corre
    void dimentica() { testa_x = testa_y = arma_x = arma_y = 0; }

    void regola(int voce, int d) {
        if (voce == 0) guarda = !guarda;
        else if (voce == 1) svelto = std::clamp(std::round((svelto + 0.1 * d) * 10) / 10, 0.3, 3.0);
        else rovescio = !rovescio;
    }
    static Topo leggi(const std::string& dove) {                         // un file che manca o è scritto male lascia le cose di fabbrica
        Topo t;
        std::ifstream f(dove);
        for (std::string r; std::getline(f, r);) {
            const auto u = r.find('=');
            if (u == std::string::npos || r[0] == '#') continue;
            const std::string nome = r.substr(0, r.find_last_not_of(" \t", u - (u > 0)) + 1), v = r.substr(std::min(r.size(), r.find_first_not_of(" \t", u + 1)));
            if (nome == "guarda") t.guarda = v.starts_with("true");
            else if (nome == "rovescio") t.rovescio = v.starts_with("true");
            else if (nome == "sensibilita") {
                const double x = std::strtod(v.c_str(), nullptr);        // col punto: il gioco non cambia lingua ai numeri
                if (std::isfinite(x) && x > 0) t.svelto = std::clamp(x, 0.3, 3.0);
            }
        }
        return t;
    }
    bool salva(const std::string& dove) const {
        return scrivi_intero(dove, [&](std::ofstream& f) {
            f << "# Il topo in volo. Si cambia anche dal gioco, con F2.\nguarda = " << (guarda ? "true" : "false") << "      # il topo gira la testa del pilota\nsensibilita = " << svelto << "\nrovescio = " << (rovescio ? "true" : "false") << "   # in avanti si guarda in giù\n";
        });
    }
};

}  // namespace kots
