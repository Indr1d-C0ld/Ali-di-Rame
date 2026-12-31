#include "ritratti.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/avieri.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/sortita.hpp"
#include "set.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;

namespace { std::size_t S(int i) { return static_cast<std::size_t>(i); } }

// Davanti alla macchina fotografica, col suo aereo dietro. Il volto è suo, sempre lo stesso; ma è di fantasia, e il foglio lo dice
Tela ritratto(const Persona& p, int giorno, int w, int h, const Tavolozza& pal, Hangar& modelli, const std::string& pittura) {
    const Schieramento& sc = Schieramento::piave();
    const auto seme = static_cast<std::uint64_t>(p.id) * 7 + 11;
    Casuale k(seme * 977);
    Set s(seme, Terreno::prato);
    const V3 O{0, -2600, 0};
    s.z.tempo_che_fa(Meteo::sereno());
    const double az = k.uniforme(-0.45, 0.45);
    const int tipo = p.preferito() >= 0 ? p.preferito() : p.reparto >= 0 ? sc.reparti[S(p.reparto)].tipo(giorno) : -1;
    if (tipo >= 0 && !sc.tipi[S(tipo)].modello.empty()) {
        const std::string& m = sc.tipi[S(tipo)].modello;
        Velivolo v = Velivolo::costruisci(leggi(m), seme);
        for (int a = 0; a < AEREI_IN_VOLO; ++a) if (m == file_di(a)) v.pittura = pittura.empty() ? pittura_di(p, a) : pittura;
        posa_a_terra(v, O + V3{-5.2, (k.uniforme() < 0.5 ? -1 : 1) * k.uniforme(0.3, 1.5), 0}, k.uniforme(-0.55, 0.55)), v.spegni_e_raffredda();
        if (!modelli.contains(m)) modelli.emplace(m, Modello::costruisci(Velivolo::costruisci(v.scheda())));
        s.modelli.emplace(v.numero, modelli.at(m));
        s.z.corpi.push_back(std::move(v));
    }
    Uomo u(alleata(p.parte) ? Divisa::pilota_it : Divisa::pilota_au, seme);
    u.elmetto = false, u.occhiali_su = true;
    s.z.metti_uomo(u, O, az * k.uniforme(0.2, 1.2)), s.gira(0.15);
    Tela t(w, h);
    Pittore pi(t, pal);
    const V3 T = s.z.uomini[0].posa.s[TESTA], c{T.x, T.y, T.z - 0.12};
    Occhio o = Occhio::guarda(c + V3{std::cos(az), std::sin(az), 0.02} * 1.7, c, 390);
    o.cx = t.larghezza() / 2.0, o.cy = t.altezza() / 2.0;
    s.foto(pi, o, unita(V3{0.55, k.uniforme() < 0.5 ? 0.75 : -0.75, 0.55}));
    in_seppia(t, pal, static_cast<std::uint32_t>(seme));
    if (p.stato == Stato::caduto)          // il lutto: un nastro nero sull'angolo
        for (int y = 0; y < t.altezza(); ++y)
            for (int x = 0; x < t.larghezza(); ++x)
                if (const int q = x + y - (t.larghezza() + t.altezza() - 34); q >= 0 && q < 11) t.pixel(x, y, q == 0 || q == 10 ? NERO.in(3) : NERO.in(0));
    return t;
}

Tela foto_aereo(int aereo, const std::string& pittura, int giorno, int w, int h, const Tavolozza& pal, Hangar& modelli, double az) {
    const std::string m = file_di(aereo);
    Set s(7, Terreno::prato);
    const V3 O{0, -2600, 0};
    s.z.tempo_che_fa(Meteo::sereno());
    Velivolo v = Velivolo::costruisci(leggi(m).al(giorno), 7);
    v.pittura = pittura;
    posa_a_terra(v, O, 0), v.spegni_e_raffredda(), v.senza_equipaggio();
    if (!modelli.contains(m)) modelli.emplace(m, Modello::costruisci(Velivolo::costruisci(v.scheda())));
    s.modelli.emplace(v.numero, modelli.at(m));
    const double lungo = std::max(1.9 * v.scheda().superiore.semiapertura * std::abs(std::cos(az)) + 6.6 * std::abs(std::sin(az)), 6.0);
    s.z.corpi.push_back(std::move(v)), s.gira(0.3);
    Tela t(w, h);
    Pittore pi(t, pal);
    const double lontano = 2.1 * lungo, f = std::min(0.86 * w * lontano / lungo, 0.80 * h * lontano / 3.0);
    const V3 c = s.z.corpi[0].pos + V3{-0.9 * std::abs(std::sin(az)), 0, 0.25};
    Occhio o = Occhio::guarda(c + V3{std::cos(az), std::sin(az), 0.16} * lontano, c, f);
    o.cx = w / 2.0, o.cy = h / 2.0;
    s.foto(pi, o, unita(V3{0.35, az > 0 ? 0.85 : -0.85, 0.75}));
    return t;
}

std::string nome_aereo(int tipo) {
    static const char* const N[]{"Hanriot HD.1", "Albatros D.III", "SAML S.2", "Brandenburg C.I", "Caproni Ca.3", "Brandenburg notturno", "Aviatik D.I", "UFAG C.I", "SPAD VII", "Phönix D.I", "Sopwith Camel", "Phönix C.I", "SPAD XIII", "Phönix D.II", "Nieuport 11", "Pomilio PE", "R.E.8", "SVA 5", "Albatros D.V", "DFW C.V", "SIA 7B", "SP.3", "Nieuport 27", "Bristol F.2b", "AEG G.IV", "Gotha G.IV", "Voisin", "Macchi M.5", "Brandenburg W.18", "Lohner L"};
    static_assert(std::size(N) == AEREI_IN_VOLO);
    static_assert(std::size(N) == AEREI_IN_VOLO);
    return tipo < 0 || tipo >= AEREI_IN_VOLO ? "nessun aereo" : N[tipo];
}

}  // namespace kots
