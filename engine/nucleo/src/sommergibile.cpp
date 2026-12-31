// Il sommergibile in agguato: le sue mosse, e che cosa gli fa una bomba. I numeri della classe F sono [F], i tempi e le distanze [S] dove non è detto.

#include "nucleo/sommergibile.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/casuale.hpp"

namespace kots {

namespace {
double a_caso(std::uint64_t seme, int k) { return Casuale(seme * 6151 + static_cast<std::uint64_t>(k) * 97 + 13).uniforme(); }
}

Sommergibile Sommergibile::in_agguato(V3 dove, double prua, bool nostro, const std::string& nome, std::uint64_t seme) {
    Sommergibile s;
    s.pos = {dove.x, dove.y, 0}, s.prua = s.rotta = prua, s.nostro = nostro, s.nome = nome, s.seme = seme, s.fondale = 27 + 8 * a_caso(seme, 1);
    return s;
}

double Sommergibile::ombra() const {
    if (fa == Fa::perduto) return 0;
    return std::exp(-std::max(0.0, giu - 1.0) / 7.5);      // al largo dell'Istria l'acqua è chiara: a dieci metri se ne legge ancora un terzo [S]
}

double Sommergibile::si_vede(V3 o, double chiaro) const {
    const double d = std::max(1.0, std::hypot(o.x - pos.x, o.y - pos.y)), h = std::max(0.0, o.z - pos.z), pendio = h / std::hypot(d, h);
    const double fuori = giu < TORRE ? liscio(7500 * chiaro, 4200 * chiaro, d) : giu < PERISCOPIO ? 0.8 * liscio(1900 * chiaro, 900 * chiaro, d) : 0.0;
    const double sotto = ombra() * liscio(0.16, 0.42, pendio) * liscio(2600 * chiaro, 1200 * chiaro, std::hypot(d, h));      // di striscio l'acqua fa da specchio
    const double segni = scia.empty() ? 0.0 : 0.7 * liscio(3500 * chiaro, 1800 * chiaro, d);
    return std::max({fuori, sotto, segni});
}

V3 Sommergibile::fra(double s) const { return pos + V3{std::cos(prua), std::sin(prua), 0} * (velocita * s); }

void Sommergibile::scoppio(V3 p, double kg, double fondo, int di_chi) {
    if (fa == Fa::perduto || kg <= 0.05) return;
    const V3 av{std::cos(prua), std::sin(prua), 0}, r{p.x - pos.x, p.y - pos.y, -fondo + giu + 0.6};      // l'asse dello scafo resistente sta poco sotto il galleggiamento
    const double lungo = std::clamp(punto(r, av), -LUNGO * 0.46, LUNGO * 0.46), d = std::max(0.35, norma(r - av * lungo) - LARGO / 2);
    vicina = std::min(vicina, d);
    const double forza = std::cbrt(kg) / d;                // la stessa onda alla stessa distanza ridotta [C]; le soglie dalle bombe di profondità del 1917: 136 kg uccidono a quattro metri e mezzo e fanno danni a dieci [S]
    if (forza < 0.10) return;
    ++scoppi;
    if (forza < 0.28) return;                              // le lampade, i vetri dei manometri, un grande spavento
    chi = di_chi;
    perde = std::min(1.0, perde + 0.25 + 0.5 * liscio(0.28, 0.6, forza));
    double f = forza > 1.15 ? 1.2 : forza > 0.5 ? 0.18 + 0.75 * (forza - 0.5) / 0.65 : 0.05 * forza / 0.5;
    if (kg < 6) f = std::min(f, 0.45);                     // una bomba piccola buca, non apre
    falla += f;
}

void Sommergibile::passo(double dt, double lontano, double alto, double chiaro, double abbaglia) {
    tempo += dt, da += dt;
    if (fa == Fa::perduto) return;
    auto passa = [&](Fa f) { fa = f, da = 0; };
    const double vuole = fa == Fa::emerso ? 4.1 : fa == Fa::scende ? (giu < 3 ? 5.2 : 3.0) : fa == Fa::sotto ? 1.8 : fa == Fa::guarda ? 1.3 : fa == Fa::risale ? 1.6 : 0.0;
    velocita += std::clamp(vuole - velocita, -0.10 * dt, 0.12 * dt);
    const double storto = std::remainder(rotta - prua, 2 * PI);
    prua += std::clamp(storto, -0.022 * dt, 0.022 * dt) * std::min(1.0, velocita / 1.5);
    const V3 av{std::cos(prua), std::sin(prua), 0};
    pos += av * (velocita * dt);
    // --- l'acqua che entra: le pompe tengono testa a poco
    if (falla > 0) imbarca = std::clamp(imbarca + (falla / 190 - 0.0006) * dt, 0.0, 1.2);
    const double comodo = 12.0 + 5 * a_caso(seme, 2);
    double mira = 0;                                        // rad
    switch (fa) {
        case Fa::emerso: {
            giu = std::max(0.0, giu - 0.25 * dt);
            // le vedette: un aereo basso contro l'orizzonte si vede più tardi, e nessuno guarda dappertutto. A tre chilometri di regola l'hanno visto, e chi arriva dal sole ne guadagna la metà [S]
            const double vede = (1500 + 2600 * a_caso(seme, 3 + static_cast<int>(tempo / 25))) * chiaro * (0.65 + 0.35 * liscio(80, 500, alto)) * (1 - 0.6 * abbaglia);
            if (lontano < vede && da > 2) rotta = prua + (a_caso(seme, 40) < 0.5 ? -1 : 1) * (0.5 + 0.7 * a_caso(seme, 41)), passa(Fa::scende);
            break;
        }
        case Fa::scende: {                                  // dentro le vedette, chiuso il portello, si riempiono le casse: in un minuto e mezzo non se ne vede più niente
            const double prima = giu;
            giu = std::min(comodo, giu + (0.04 + 0.21 * liscio(12, 46, da)) * dt), mira = 0.11 * liscio(8, 40, da) * liscio(comodo, comodo - 3, giu);
            if (prima < TORRE && giu >= TORRE) spazzato = tempo, gorgo = pos;
            if (giu >= comodo - 0.05) passa(Fa::sotto);
            break;
        }
        case Fa::sotto:
            if (da > 380 + 260 * a_caso(seme, 5 + static_cast<int>(tempo / 200))) {      // non sa più niente di chi sta sopra: aspetta, e poi guarda
                const double meno = 0.10 * dt;
                giu -= meno, mira = -0.05;
                if (giu <= TORRE + 1.6) passa(Fa::guarda);
            }
            break;
        case Fa::guarda:
            if (da > 6 && lontano < 4500 * chiaro) spazzato = tempo, gorgo = pos, passa(Fa::scende), da = 46;      // è ancora lì
            else if (da > 55) passa(Fa::emerso);
            break;
        case Fa::risale:                                    // aria nelle casse, su e fuori
            giu = std::max(0.0, giu - (0.10 + 0.30 * liscio(0, 12, da)) * dt), mira = -0.13 * liscio(0, 3, giu);
            if (giu <= 0) passa(Fa::vinto);
            break;
        case Fa::vinto:                                     // a galla, fermo, la gente in coperta: affonda da sé, o l'affondano loro
            giu = 1.5 * imbarca * imbarca, mira = -0.05 * imbarca;
            if (imbarca >= 1) passa(Fa::affonda);
            break;
        case Fa::affonda:
            giu += (0.10 + 0.05 * da) * dt, mira = -0.30 * liscio(0, 20, da), perde = std::max(perde, 0.6);
            if (giu > fondale - 4) giu = fondale - 4, passa(Fa::perduto);
            break;
        case Fa::perduto: break;
    }
    becca += std::clamp(mira - becca, -0.02 * dt, 0.02 * dt);
    if (falla >= 0.30 && fa < Fa::risale) {
        if (falla >= 1.1 && giu > 6) passa(Fa::affonda);    // squarciato, e già sotto: non risale nessuno
        else passa(giu > 0.3 ? Fa::risale : Fa::vinto);
    }
    if (perde > 0 && (scia.empty() || std::hypot(scia.back().p.x - pos.x, scia.back().p.y - pos.y) > 20) && scia.size() < 220) scia.push_back({pos, tempo, 2 + 5 * perde});
    if (perde > 0 && !scia.empty() && velocita < 0.3) scia.back().r = std::min(30.0, scia.back().r + 0.05 * dt);
}

}  // namespace kots
