#include "nucleo/manovra.hpp"

#include <algorithm>
#include <cmath>

namespace kots {

namespace {
double verso(double a, double b, double passo) { return a < b ? std::min(b, a + passo) : std::max(b, a - passo); }
struct Assetto_ { V3 avanti, su, sin; double muso, rollio; };
Assetto_ guarda(const Velivolo& io) {
    Assetto_ a{io.q.ruota({1, 0, 0}), io.q.ruota({0, 0, 1}), io.q.ruota({0, 1, 0}), 0, 0};
    a.muso = std::asin(std::clamp(a.avanti.z, -1.0, 1.0)), a.rollio = std::atan2(a.sin.z, a.su.z);
    return a;
}
}  // namespace

const char* nome_di(Acrobazia f) {
    static constexpr const char* N[FIGURE]{"", "scivolata", "candela", "vite", "Immelmann", "rovesciata", "looping", "tonneau"};
    return N[static_cast<std::size_t>(f)];
}

double Manovra::stallo(const Velivolo& io) {
    const auto& s = io.scheda();
    const double S = 2 * (s.superiore.semiapertura * s.superiore.corda + s.inferiore.semiapertura * s.inferiore.corda) * 0.95;
    return std::sqrt(2 * io.massa() * G0 / (1.225 * aria_rada(io.pos.z) * S * s.profilo.cl_max * 0.92));
}
double Manovra::abilita(Acrobazia f) {
    static constexpr double A[FIGURE]{0, 0.15, 0.20, 0.25, 0.42, 0.50, 0.58, 0.68};
    return A[static_cast<std::size_t>(f)];
}
double Manovra::velocita_che_serve(Acrobazia f, const Velivolo& io) {
    static constexpr double K[FIGURE]{0, 1.15, 1.75, 0, 1.70, 1.10, 2.05, 1.40};
    return K[static_cast<std::size_t>(f)] * stallo(io);
}
double Manovra::quota_che_serve(Acrobazia f, const Velivolo& io) {
    static constexpr double Q[FIGURE]{0, 180, 90, 520, 160, 420, 330, 240};
    return Q[static_cast<std::size_t>(f)] * std::clamp(stallo(io) / 21.0, 0.8, 1.6);       // chi stalla più veloce perde di più
}

void Manovra::comincia(Acrobazia quale, const Velivolo& io, int lato_, double mano, double caso) {
    *this = Manovra{};
    f = quale, fine = Fine::in_corso, lato = lato_ < 0 ? -1 : 1, mano_ = std::clamp(mano, 0.0, 1.0);
    quota0 = io.pos.z, vel0 = io.velocita, c_ = io.comandi;
    giri_ = 1.2 + 1.6 * (1 - mano_);
    // chi prova una figura più grande di lui strappa la barra, sente tardi lo stallo e usa male il piede; non ogni volta allo stesso modo
    goffo_ = std::clamp((abilita(quale) + 0.22 - mano_) * 1.7, 0.0, 1.0) * (0.35 + 0.65 * std::clamp(caso, 0.0, 1.0));
}

// La barra che dà un certo carico: in velocità la stessa corsa ne porta molto di più, e la mano lo sa
double Manovra::tira(const Velivolo& io, double g, double dt) {
    const double v = std::max(24.0, io.velocita), dolce = std::clamp((42 / v) * (42 / v), 0.22, 1.0);
    g = 1 + (g - 1) * (1 + 0.9 * goffo_);
    integ_ = std::clamp(integ_ + dt * 1.1 * dolce * (g - io.carico), -0.45 * dolce, 0.9);
    double b = integ_ + 0.18 * dolce * (g - io.carico) + io.w.y * 0.35 * dolce;
    b -= std::max(0.0, io.alfa - (0.17 + 0.05 * mano_ + 0.16 * goffo_)) * (3 + 5 * mano_);        // chi ha mano sente lo stallo prima che arrivi
    b -= std::max(0.0, io.carico - io.scheda().tirabile() * (0.62 + 0.08 * mano_ + 0.22 * goffo_)) * 0.45;
    return std::clamp(b, -0.6, std::clamp(1.25 * (38 / v) * (38 / v), 0.12, 1.0));
}

Comandi Manovra::passo(const Velivolo& io, double alto, double dt) {
    Comandi c;
    c.rubinetto = io.comandi.rubinetto, c.pompa = io.comandi.pompa, c.persiana = io.comandi.persiana, c.manetta = 1;
    if (!in_corso()) return c;
    const Assetto_ a = guarda(io);
    const double vs = stallo(io), piano = std::hypot(a.avanti.x, a.avanti.y), prua = std::atan2(a.avanti.y, a.avanti.x);
    girato += -io.w.y * dt, rollato += io.w.x * dt;
    if (da > 0 && piano > 0.25) voltato += std::remainder(prua - prua_, 2 * PI);
    if (piano > 0.25 || da == 0) prua_ = prua;
    da += dt, in_fase += dt;
    // le ali in pari con l'orizzonte, dritte o a rovescio; quando il muso è a picco non c'è orizzonte: si smorza e basta
    const double pari = -a.sin.z * (a.su.z > 0.15 ? 1.0 : a.su.z < -0.15 ? -1.0 : 0.0);
    const double leggero = std::clamp((48 / std::max(20.0, io.velocita)) * (48 / std::max(20.0, io.velocita)), 0.35, 1.0);
    auto inclina = [&](double quanto) { c.rollio = std::clamp(std::remainder(quanto - a.rollio, 2 * PI) * 1.9 - io.w.x * 0.55, -1.0, 1.0) * leggero; };
    auto piede = [&] { c.imbardata = std::clamp(-io.beta * 2.5, -0.6, 0.6); };
    auto livella = [&](double muso) {                 // raddrizzare: prima le ali, poi la barra
        inclina(0), piede();
        c.beccheggio = tira(io, std::abs(a.rollio) < 1.0 ? std::clamp(1 + (muso - a.muso) * 3.2, 0.2, 0.5 * io.scheda().tirabile()) : 0.7, dt);
    };
    auto finita = [&](bool bene) { fine = bene ? Fine::riuscita : Fine::mancata; };
    // dove si rolla: verso il lato scelto; positivo vuol dire ala destra giù
    const double giro = lato > 0 ? -1 : 1;
    const double forza = std::min(0.5 * io.scheda().tirabile(), 3.0 + 0.6 * mano_);

    switch (f) {
        case Acrobazia::nessuna: break;
        case Acrobazia::scivolata:        // inclinati, col piede contrario che tiene il muso: si cade di fianco, e chi mira davanti al muso spara nel vuoto
            if (fase == 0) {
                inclina(giro * (0.75 + 0.25 * mano_)), c.imbardata = -giro * (0.55 + 0.45 * mano_), c.manetta = 0.45;
                c.beccheggio = tira(io, 0.8, dt);
                if (in_fase > 2.2 + 1.2 * mano_ || alto < 110) dopo(1);
            } else {
                livella(0.02);
                if (std::abs(a.rollio) < 0.25 && in_fase > 0.4) finita(true);
                else if (in_fase > 4) finita(false);
            }
            break;
        case Acrobazia::candela:          // la velocità che si aveva diventa quota
            if (fase == 0) {
                inclina(0), piede(), c.beccheggio = tira(io, std::clamp(1 + (0.80 - a.muso) * 4.0, 0.7, forza), dt);
                if (io.velocita < (1.30 - 0.15 * mano_) * vs || in_fase > 9) dopo(1);
            } else {
                inclina(0), piede(), c.beccheggio = tira(io, a.muso > 0.12 ? 0.25 : 1.0, dt);
                if (a.muso < 0.15) finita(true);
                else if (in_fase > 5) finita(false);
            }
            break;
        case Acrobazia::vite: {           // gas via, muso su finché l'ala molla, tutto piede e barra in pancia; per uscire piede al centro e barra avanti
            const double serve = quota_che_serve(f, io) * (0.62 - 0.12 * mano_);
            if (fase == 0) {           // prima si perde la velocità: buttarcisi dentro in corsa sarebbe uno strappo, e le ali non perdonano
                c.manetta = 0, inclina(giro * 0.2), c.beccheggio = tira(io, std::clamp(1 + (0.62 - a.muso) * 4.0, 0.6, 3.0), dt), piede();
                if (io.velocita < (1.62 - 0.1 * mano_) * vs || in_fase > 5) dopo(1), rollato = 0;
            } else if (fase == 1) {
                c.manetta = 0, c.imbardata = giro, c.beccheggio = 1, c.rollio = 0;
                if (std::abs(rollato) > giri_ * 2 * PI || alto < serve || in_fase > 9) dopo(2);
            } else if (fase == 2) {
                c.manetta = 0.1, c.beccheggio = -0.35 - 0.15 * mano_, c.rollio = 0, c.imbardata = std::clamp(io.w.z * 1.6 + io.w.x * 0.30, -1.0, 1.0) * (0.5 + 0.5 * mano_);
                if (std::abs(io.w.x) < 0.9 && io.alfa < 0.16 && in_fase > 0.4) dopo(3), integ_ = 0;
                else if (in_fase > 9) finita(false);
            } else {
                livella(0.0), c.manetta = io.velocita < 45 ? 1.0 : 0.4;
                if (a.muso > -0.12 && std::abs(a.rollio) < 0.4) finita(true);
                else if (in_fase > 9) finita(false);
            }
            break;
        }
        case Acrobazia::immelmann:        // quella del 1918: virata secca in salita, e in cima il piede fa cadere il muso dall'altra parte
            if (fase == 0) {           // con la velocità giusta, su, e già un poco di fianco
                inclina(giro * 0.30), piede(), c.beccheggio = tira(io, forza, dt);
                if (a.muso > 0.40 || in_fase > 2.5) dopo(1);
            } else if (fase == 1) {    // su e di fianco finché la velocità è quasi finita. L'ala alta corre di più e vuole rovesciarci: la barra va tenuta contro
                // tirare con le ali di traverso e il muso alto inclina da sé: si tira solo quanto la barra riesce a tener contro
                const double troppo_ = std::max(0.0, giro * a.rollio - 0.95), sale = std::clamp(1 + (0.62 - a.muso) * 3.0, 0.5, 1.4);
                inclina(giro * (0.85 - 0.7 * std::max(0.0, a.muso - 0.5))), c.imbardata = std::clamp(-io.beta * 1.2, -0.2, 0.2);
                c.beccheggio = tira(io, std::clamp(forza * sale * (io.velocita / (1.9 * vs)), 0.8, forza) * std::clamp(1 - 1.5 * troppo_, 0.1, 1.0), dt);
                if (io.velocita < (1.30 - 0.12 * mano_) * vs || std::abs(voltato) > 2.0 || in_fase > 7) dopo(2);
            } else if (fase == 2) {    // in cima: piede in basso, barra in pancia, e di traverso dalla parte alta per non rovesciarsi
                const double troppo_ = std::max(0.0, giro * a.rollio - 1.15);
                inclina(giro * 0.90), c.imbardata = giro * (0.30 + 0.55 * mano_) * std::clamp(1 - 2.0 * troppo_, -0.4, 1.0), c.beccheggio = tira(io, 1.5 * std::clamp(1 - 1.5 * troppo_, 0.1, 1.0), dt);
                if (std::abs(voltato) > 2.7 || a.muso < -0.45 || in_fase > 6) dopo(3);
            } else {
                livella(-0.03);
                if (std::abs(a.rollio) < 0.35) finita(std::abs(voltato) > 2.2);
                else if (in_fase > 5) finita(false);
            }
            break;
        case Acrobazia::rovesciata:       // muso su, mezzo giro attorno alla fusoliera, gas via e si esce come da un looping: di là, e più in basso
            if (fase == 0) {
                inclina(0), piede(), c.beccheggio = tira(io, std::clamp(1 + (0.36 - a.muso) * 4.5, 0.6, 2.4), dt);
                if (a.muso > 0.22 || in_fase > 1.8) dopo(1), rollato = 0;
            } else if (fase == 1) {
                c.rollio = giro, c.beccheggio = tira(io, 0.5, dt), c.imbardata = std::abs(a.rollio) > 1.0 && std::abs(a.rollio) < 2.2 ? giro * 0.5 * mano_ : 0.0;
                if (std::abs(rollato) > 2.55 || in_fase > 6) dopo(2), girato = 0, integ_ = 0.2;
            } else if (fase == 2) {
                c.manetta = 0.05, c.rollio = std::clamp(pari * 1.4 - io.w.x * 0.55, -1.0, 1.0) * leggero, piede(), c.beccheggio = tira(io, forza, dt);
                if (a.su.z > 0.3 && a.muso > -0.45) dopo(3);
                else if (in_fase > 11) finita(false);
            } else {
                livella(0.0), c.manetta = io.velocita > 55 ? 0.4 : 1.0;
                if (a.muso > -0.10 && std::abs(a.rollio) < 0.4) finita(true);
                else if (in_fase > 6) finita(false);
            }
            break;
        case Acrobazia::looping:          // Barber: un quarto in più della velocità di crociera, e poi su senza strappare
            if (fase == 0) {
                inclina(0), piede();
                const double manca = velocita_che_serve(f, io) * (0.90 + 0.12 * mano_) - io.velocita;
                c.beccheggio = tira(io, std::clamp(1 + (-0.55 - a.muso) * 3.0, 0.1, 1.3), dt);
                if (manca < 0 || in_fase > 7) dopo(1), girato = 0;
            } else if (fase == 1) {
                c.rollio = std::clamp(pari * 1.6 - io.w.x * 0.55, -1.0, 1.0) * leggero, piede();
                const double g = std::clamp(forza * std::pow(io.velocita / velocita_che_serve(f, io), 1.3), 0.5, forza);
                c.beccheggio = tira(io, g, dt), c.manetta = girato > 3.4 ? 0.2 : 1.0;
                if (girato > 3.4 && a.su.z > 0.3 && a.muso > -0.5) dopo(2);
                else if (in_fase > 16) finita(false);
            } else {
                livella(0.0), c.manetta = io.velocita > 55 ? 0.4 : 1.0;
                if (a.muso > -0.10 && std::abs(a.rollio) < 0.4) finita(girato > 5.0);
                else if (in_fase > 6) finita(false);
            }
            break;
        case Acrobazia::tonneau:          // un giro intero attorno alla fusoliera col motore dentro
            if (fase == 0) {
                inclina(0), piede(), c.beccheggio = tira(io, std::clamp(1 + (0.36 - a.muso) * 4.5, 0.6, 2.4), dt);
                if (a.muso > 0.24 || in_fase > 1.8) dopo(1), rollato = 0;
            } else if (fase == 1) {    // il piede aiuta vicino al coltello; a rovescio la barra va avanti
                c.rollio = giro, c.beccheggio = a.su.z < -0.3 ? std::clamp((-0.8 - io.carico) * 0.25 - 0.10, -0.35, 0.1) * mano_ : tira(io, 0.8, dt);
                c.imbardata = std::abs(std::abs(a.rollio) - PI / 2) < 0.6 ? (std::abs(rollato) < PI ? -giro : giro) * 0.55 * mano_ : 0.0;
                if (std::abs(rollato) > 5.5) dopo(2);
                else if (in_fase > 9) finita(false);
            } else {
                livella(0.0);
                if (std::abs(a.rollio) < 0.35 && in_fase > 0.3) finita(true);
                else if (in_fase > 5) finita(false);
            }
            break;
    }
    c.imbardata = std::clamp(c.imbardata + goffo_ * 0.55 * giro * (fase > 0 ? 1.0 : 0.0), -1.0, 1.0) * std::clamp((46 / std::max(20.0, io.velocita)) * (46 / std::max(20.0, io.velocita)), 0.25, 1.0);
    // l'ala ha mollato e si gira: la figura è finita male, adesso c'è da uscire dalla vite
    avvita_ = f != Acrobazia::vite && std::abs(io.alfa) > 0.27 && std::abs(io.w.x) > 1.7 ? avvita_ + dt : std::max(0.0, avvita_ - 2 * dt);
    if (avvita_ > 0.5) finita(false);
    // mani di carne, e più pronte in chi ci ha fatto l'abitudine
    const double passo_ = dt * (4.0 + 2.5 * mano_) * std::max(0.2, io.pilota.forza_braccia());
    c.rollio = verso(c_.rollio, c.rollio, passo_), c.beccheggio = verso(c_.beccheggio, c.beccheggio, passo_), c.imbardata = verso(c_.imbardata, c.imbardata, passo_);
    return c_ = c;
}

}  // namespace kots
