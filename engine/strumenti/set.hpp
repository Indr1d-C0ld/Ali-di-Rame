#pragma once
// Il set delle scene fotografate sta col gioco (app/set.hpp): qui c'è solo la didascalia degli strumenti
#include "../app/set.hpp"
#include "grafica/caratteri.hpp"

using namespace kots;

inline void didascalia(Tela& t, const Set& s, const std::string& titolo) {
    const Carattere g = Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt"), c = Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt");
    g.disegna(t, 14, 12, titolo, 1, Allinea::sinistra, 0);
    int y = 34;
    std::size_t da = s.z.cronaca.eventi.size() > 9 ? s.z.cronaca.eventi.size() - 9 : 0;
    for (; da < s.z.cronaca.eventi.size(); ++da) {
        const auto& e = s.z.cronaca.eventi[da];
        char r[200];
        std::snprintf(r, sizeof r, "%6.2f s  %s", e.t, e.testo.c_str());
        c.disegna(t, 14, y, r, e.peso == Evento::Peso::fine ? 4 : e.peso == Evento::Peso::grave ? 5 : 1, Allinea::sinistra, 0), y += 11;
    }
}
