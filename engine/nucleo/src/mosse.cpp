// Che cosa fare adesso: non una catena di regole sempre nello stesso ordine, ma un confronto fra le mosse che questo pilota conosce, su questo aereo,
// a questa quota, contro quell'altro. Il carattere sposta i pesi, l'esperienza decide quante mosse ci sono e quanto spesso si sbaglia a giudicare.

#include <algorithm>
#include <cmath>

#include "nucleo/avversario.hpp"

namespace kots {

namespace {
std::size_t N(Avversario::Mossa m) { return static_cast<std::size_t>(m); }
double carico_alare(const Velivolo& v) {
    const auto& s = v.scheda();
    return v.massa() / (2 * (s.superiore.semiapertura * s.superiore.corda + s.inferiore.semiapertura * s.inferiore.corda) * 0.95);
}
}  // namespace

const char* Avversario::nome(Mossa m) {
    static constexpr const char* NOMI[MOSSE]{"virata stretta", "forbice", "picchiata", "nella nube", "verso i compagni", "scivolata", "vite", "Immelmann", "rovesciata", "looping", "tonneau"};
    return NOMI[N(m)];
}
Acrobazia Avversario::figura_di(Mossa m) {
    switch (m) {
        case Mossa::scivolata: return Acrobazia::scivolata;
        case Mossa::vite: return Acrobazia::vite;
        case Mossa::immelmann: return Acrobazia::immelmann;
        case Mossa::rovesciata: return Acrobazia::rovesciata;
        case Mossa::looping: return Acrobazia::looping;
        case Mossa::tonneau: return Acrobazia::tonneau;
        default: return Acrobazia::nessuna;
    }
}

// La sa fare, ha la velocità e la quota, e l'aereo è ancora intero? Il coraggioso prova anche quello che non sa fare del tutto
bool Avversario::puo(Mossa m, const Velivolo& io, double alto) const {
    const Acrobazia f = figura_di(m);
    if (f == Acrobazia::nessuna) return true;
    if (!acrobazia || io.scheda().biposto() || io.scheda().grande() || guida() + 0.22 * (cuore() - 0.35) < Manovra::abilita(f)) return false;
    if (alto < Manovra::quota_che_serve(f, io) + 60 || io.velocita < 0.94 * Manovra::velocita_che_serve(f, io)) return false;
    if (io.pilota.forza_braccia() < 0.55 || io.motore.resa() < 0.6) return false;
    for (const auto& p : io.parti)                                            // con un'ala che scricchiola non si fanno acrobazie
        if (p.tipo == Tipo::ala && (!p.attiva || p.tela < 0.75 || std::max(p.giunto.uso, p.giunto.crepa[0]) > 0.55)) return false;
    return true;
}

Avversario::Mossa Avversario::scegli(const Velivolo& io, const Velivolo& lui, Scena& s, double alto, double male, bool addosso) {
    const V3 r = stima_p_ - io.pos, u = unita(r);
    const double l = norma(r), dv = io.velocita / Manovra::stallo(io), dq = r.z, chiude = -punto(stima_v_ - io.vel, u);
    const double gira = std::clamp(carico_alare(lui) / carico_alare(io) - 1, -0.35, 0.35);          // positivo: giriamo più stretto noi
    const double corre = std::clamp((io.scheda().storia.vmax_kmh - lui.scheda().storia.vmax_kmh) / 60.0, -0.4, 0.4);
    const bool giovane = bravura < 0.45;
    std::array<double, MOSSE> v;
    v.fill(-9);
    auto voto = [&](Mossa m, double x) {
        if (!puo(m, io, alto)) return;
        if (const Acrobazia f = figura_di(m); f != Acrobazia::nessuna) x -= 0.9 * std::max(0.0, Manovra::abilita(f) + 0.18 - guida()) * (1.3 - cuore());      // sa di non saperla bene
        v[N(m)] = x - delusa_[N(m)] + s.caso.uniforme(-1, 1) * (0.07 + 0.22 * (1 - bravura));
    };
    if (addosso) {
        voto(Mossa::virata, 0.64 + 1.0 * gira);
        if (guida() > 0.45) voto(Mossa::forbice, 0.26 + 0.035 * std::clamp(chiude, 0.0, 10.0) + (l < 180 ? 0.12 : 0.0) + 0.5 * gira);
        if (alto > 600) voto(Mossa::picchiata, 0.26 + corre + (l > 180 ? 0.12 : -0.25) + 0.25 * prudenza - (io.scheda().motore.rotativo ? 0.15 : 0.0) - (giovane ? 0.35 * disciplina : 0.0));   // l'istruzione di Piccio ai giovani: mai fuggire in picchiata dritta
        voto(Mossa::scivolata, 0.30 + (l < 160 ? 0.14 : 0.0) + 0.12 * prudenza - (giovane ? 0.25 * disciplina : 0.0));
        voto(Mossa::vite, 0.12 + 0.34 * prudenza + 0.45 * std::min(1.0, male) - 0.5 * gira - (giovane ? 0.40 * disciplina : 0.15));                                      // né in vite
        voto(Mossa::immelmann, 0.32 + (std::abs(dq) < 60 ? 0.14 : 0.0) + 0.45 * std::clamp(dv - 1.7, 0.0, 0.7) + 0.5 * corre - (l < 80 ? 0.2 : 0.0));                      // Barber: serve se chi insegue è alla stessa altezza
        voto(Mossa::looping, 0.24 + (l < 160 && chiude > 3 ? 0.32 : 0.0) + 0.35 * std::clamp(dv - 2.0, 0.0, 0.5));                                                         // Bishop: l'altro gli passa sotto
        voto(Mossa::rovesciata, 0.34 + (alto > 900 ? 0.12 : 0.0) - 0.7 * gira + 0.35 * corre);
        voto(Mossa::tonneau, 0.05 + (l < 140 && chiude > 6 ? 0.45 : 0.0));
        // una nube a portata è il rifugio di chi sta perdendo: si guarda attorno, non attraverso
        if (s.amb.meteo && (male > 0.3 || prudenza > 0.45 || gira < -0.1)) {
            double meglio = 1e9;
            const V3 o = unita(V3{io.vel.x, io.vel.y, 1e-6});
            for (int k = -3; k <= 3; ++k)
                for (double d : {350.0, 700.0, 1100.0}) {
                    const double a = k * 0.5, c = std::cos(a), z = std::sin(a);
                    const V3 p = io.pos + V3{o.x * c - o.y * z, o.x * z + o.y * c, 0} * d + V3{0, 0, d * 0.10};
                    if (d + 200 * std::abs(a) < meglio && s.meteo.velo(p, p + V3{60, 0, 0}) > 0.8) meglio = d + 200 * std::abs(a), rifugio_ = p;
                }
            if (meglio < 1e8) voto(Mossa::nube, 0.50 + 0.35 * prudenza + 0.5 * std::min(1.0, male) - meglio / 1800);
        }
        if (ha_amici) voto(Mossa::amici, 0.28 + 0.35 * prudenza + 0.35 * std::min(1.0, male) + (l > 150 ? 0.10 : -0.10) - norma(amici - io.pos) / 5000);
    } else {                           // ci è passato dietro: come ci si volta?
        voto(Mossa::virata, 0.78 + 0.4 * gira);
        voto(Mossa::immelmann, 0.38 + 0.004 * std::clamp(dq, -60.0, 60.0) + 0.35 * std::clamp(dv - 1.7, 0.0, 0.7) + 0.15 * maniera.alto);
        voto(Mossa::rovesciata, 0.12 + 0.003 * std::clamp(-dq, -60.0, 160.0) + (l > 250 ? 0.08 : 0.0));
        if (l > 250) voto(Mossa::looping, 0.10 + 0.3 * std::clamp(dv - 2.0, 0.0, 0.5));
    }
    return static_cast<Mossa>(std::max_element(v.begin(), v.end()) - v.begin());
}

// Comincia la mossa; se è una figura, da qui in poi comanda lei
bool Avversario::intraprende(Mossa m, const Velivolo& io, Scena& s) {
    mossa = m, ++fatte[N(m)];
    const Acrobazia f = figura_di(m);
    if (f == Acrobazia::nessuna) return false;
    const V3 b = io.q.inversa(stima_p_ - io.pos);
    int lato = b.y > 0 ? 1 : -1;
    if (io.scheda().motore.rotativo && s.caso.uniforme() < 0.4 + 0.4 * guida()) lato = f == Acrobazia::immelmann ? 1 : -1;
    figura.comincia(f, io, lato, guida(), s.caso.uniforme());
    return true;
}

}  // namespace kots
