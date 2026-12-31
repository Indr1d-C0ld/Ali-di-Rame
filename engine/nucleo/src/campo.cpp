// La pianta dei campi, e l'urto fra scatole orientate.

#include "nucleo/crateri.hpp"
#include "nucleo/campo.hpp"

#include "nucleo/casuale.hpp"

namespace kots {

// Assi separatori: tre facce, tre facce, nove spigoli. Quello con la compenetrazione minore dice da che parte si esce
bool si_toccano(const Scatola& a, const Scatola& b, Contatto& c) {
    const V3 d = a.c - b.c;
    double meglio = 1e9;
    V3 verso;
    auto prova = [&](V3 n, double sconto) {
        const double l = norma(n);
        if (l < 1e-6) return true;
        n = n * (1 / l);
        const double s = punto(d, n), f = a.lungo(n) + b.lungo(n) - std::abs(s);
        if (f <= 0) return false;
        if (f * sconto < meglio) meglio = f * sconto, verso = s < 0 ? -n : n, c.fondo = f;
        return true;
    };
    for (const V3& n : a.a)
        if (!prova(n, 1)) return false;
    for (const V3& n : b.a)
        if (!prova(n, 1)) return false;
    for (const V3& x : a.a)
        for (const V3& y : b.a)
            if (!prova(vett(x, y), 1.05)) return false;
    c.n = verso;
    // il punto: si rimbalza due volte fra le due scatole, e si finisce nella zona comune
    V3 p = b.vicino(a.c);
    p = b.vicino(a.vicino(p));
    c.p = (p + a.vicino(p)) * 0.5;
    return true;
}

V3 Cosa::in_strada(int i) const {
    const auto dado = [&](int k) { return static_cast<double>((seme * 2654435761u + static_cast<std::uint32_t>(i * 97 + k) * 2246822519u) >> 8 & 1023) / 1023.0 - 0.5; };
    if (sella == Sella::bici) return {semi.x - 1.1 - 2.45 * (i / 2) + 0.35 * dado(1), (i % 2 ? -0.52 : 0.52) + 0.16 * dado(2), 0};      // due file, a una bicicletta di distanza [S]
    if (sella == Sella::moto) return {};
    if (sella == Sella::mitraglia) return i == 1 ? V3{0.04, 0.22, 0} : i ? V3{-0.85, -0.35, 0} : V3{0, -0.35, 0};      // chi guida; il tiratore, seduto sul pianale di sinistra con le spalle alla strada; il servente, dietro [F, fotografia]
    return fante(i);
}
V3 Cosa::fante(int i) const {
    if (sella != Sella::piedi) {       // in sella finché non c'è pericolo; poi ognuno nel fosso dalla sua parte, e le biciclette restano lì
        const V3 p = in_strada(i);
        const double giu = di_colpo >> i & 1 ? 0.0 : std::clamp(scarto, 0.0, 1.0), k = static_cast<double>((seme * 2654435761u + static_cast<std::uint32_t>(i * 97 + 3) * 2246822519u) >> 8 & 1023) / 1023.0;
        if (caduti >> i & di_colpo >> i & 1) return p + V3{0.35, i % 2 ? -0.7 : 0.7, 0};
        if (sella == Sella::mitraglia && i) return p + V3{-0.9, -0.5, 0} * giu;      // resta alla sua arma
        return p + V3{1.4 * (k - 0.5), (sella != Sella::bici || i % 2 ? -1.0 : 1.0) * (1.9 + 1.3 * k), 0} * giu;
    }
    const auto dado = [&](int k) { return static_cast<double>((seme * 2654435761u + static_cast<std::uint32_t>(i * 97 + k) * 2246822519u) >> 8 & 1023) / 1023.0 - 0.5; };
    if (sparsi) return {(i % 2 ? -4.5 : 4.0) + 3.4 * dado(1), (i - 7.5) * 3.9 + 2.2 * dado(2), 0};
    const double fuga = di_colpo >> i & 1 ? 0.0 : 5.0 * std::clamp(scarto, 0.0, 1.0);      // giù dalla strada, nei due fossi, ognuno dalla sua parte
    const int fila = i % 4, riga = i / 4;
    return {1.95 - 1.30 * riga + 0.22 * dado(1) + fuga * 0.5 * dado(3), (fila - 1.5) * 0.66 + 0.10 * dado(2) + fuga * ((fila < 2 ? -0.55 : 0.55) + 0.7 * dado(4)), 0};
}

// Le bestie di un carro, di un filare, di una salmeria: lo stesso posto per chi le disegna e per chi ci spara
std::vector<Posto_b> Cosa::postazioni() const {
    std::vector<Posto_b> r;
    if (tipo == Arredo::traino) r = {{{1.75, 0.47, 0}, 0, false}, {{1.75, -0.47, 0}, 0, false}};
    if (tipo == Arredo::soma) r = {{{-0.15, 0.02, 0}, 0, true}};
    if (tipo == Arredo::filare)
        for (int i = 0; i < 6; ++i) {
            const std::uint32_t d = (seme >> 3) * (2 * static_cast<std::uint32_t>(i) + 3) + static_cast<std::uint32_t>(i) * 977;
            r.push_back({{-4.35 + 1.74 * i, -0.62 - (paura > 0 ? 0.35 : 0.0) - 0.05 * (d % 4), 0}, PI / 2 + 0.05 * (static_cast<int>(d % 5) - 2), d % 10 < (seme >> 20 & 1 ? 2u : 4u)});
        }
    return r;
}
void Cosa::prepara_bestie() {
    if (!ferite.empty()) return;
    const auto p = postazioni();
    const int giu = tipo == Arredo::filare ? static_cast<int>(std::floor(rotta * 6 + 0.01)) : rotta > 0.68 ? static_cast<int>(p.size()) : 0;       // quelle che erano già a terra restano a terra
    for (std::size_t i = 0; i < p.size(); ++i) {
        Bestia b;
        b.mulo = p[i].mulo, b.fianco = tipo == Arredo::filare ? -1 : p[i].p.y > 0 ? 1 : -1;
        if (b.mulo) b.sangue = b.pieno = 30;
        const int posto = tipo == Arredo::filare ? (static_cast<int>(i) * 5 + static_cast<int>(seme % 6)) % 6 : static_cast<int>(i);
        if (posto < giu) b.vivo = false, b.giu = true, b.caduta = 1, b.coscienza = 0;
        ferite.push_back(b);
    }
}

double tenuta(Arredo a) {   // [S] abete, tela e corde: cedono prima di un longherone di fusoliera, dopo una centina
    switch (a) {
        case Arredo::hangar: return 2.2e4;
        case Arredo::tenda: return 7e3;
        case Arredo::baracca: return 3.5e4;
        case Arredo::manica: return 4e3;
        case Arredo::fusto: return 1.6e3;
        case Arredo::cassa: case Arredo::cavalletto: case Arredo::invaso: return 9e2;
        case Arredo::catasta: return 2e4;
        case Arredo::casa: case Arredo::campanile: return 6e5;   // muri di mattoni di due teste
        case Arredo::rudere: return 2.5e5;
        case Arredo::telo: return 0;
        case Arredo::conica: case Arredo::tendina: return 2.5e3;
        case Arredo::rete: return 1.2e3;
        case Arredo::carro: case Arredo::autolettiga: case Arredo::traino: case Arredo::autocarro: case Arredo::cucina: return 1.1e4;
        case Arredo::filare: case Arredo::soma: case Arredo::plotone: case Arredo::ciclo: return 2.5e3;
        case Arredo::corsia: return 7e3;
        case Arredo::villa: case Arredo::barchessa: return 6e5;
        case Arredo::pennone: return 4e3;
        case Arredo::piazzola: case Arredo::fossa: case Arredo::ricovero: return 9e4;
        case Arredo::mucchio: return 6e4;
        case Arredo::vagone: return 1.6e5;
        case Arredo::locomotiva: return 6e5;
    }
    return 0;
}

const PezzoDiLinea& bocca_di(Pezzo p) {      // alzi: metà circa di quello che le tavole danno come massimo; gli orecchioni e la sporgenza sono misurati a occhio sulle fotografie [S]
    static constexpr PezzoDiLinea B[]{{"75/27 mod. 906", 0.24, 0.98, 1.55, true, false}, {"75/27 mod. 911", 0.36, 1.02, 1.45, true, false}, {"149/35", 0.45, 1.95, 3.55, false, true},
                               {"8 cm M.5", 0.26, 0.98, 1.60, true, false}, {"10 cm M.14", 0.58, 1.08, 1.20, true, false}, {"15 cm M.14", 0.70, 1.28, 1.30, true, true}};
    return B[static_cast<std::size_t>(p)];
}
Pezzo pezzo_di(bool nostra, int quanti, std::uint32_t seme) {
    const auto dado = [&](std::uint64_t k) { return Casuale(seme * 6364136223846793005ull + 5 * 1442695040888963407ull + k * 12345678901ull + 77).uniforme(); };
    if (quanti == 4 && dado(1) < 0.36) return nostra ? Pezzo::c149_35 : Pezzo::h15_m14;                  // un pezzo su quattro, o poco più [S]
    return nostra ? (dado(2) < 0.55 ? Pezzo::c75_06 : Pezzo::c75_11) : dado(2) < 0.60 ? Pezzo::h10_m14 : Pezzo::m5;       // una divisione austro-ungarica, sulla carta: 36 obici da dieci [F]; le quote sono [S]
}

std::vector<Scatola> pareti(const Cosa& c) {
    std::vector<Scatola> r;
    const V3 s = c.semi;
    auto box = [&](V3 l, V3 semi, double alza = 0) {   // alza: pendenza lungo il fianco
        Scatola q;
        q.c = c.mondo(l), q.semi = semi;
        const Quat z = Quat::asse({0, 0, 1}, c.prua) * Quat::asse({1, 0, 0}, alza);
        q.a = {z.ruota({1, 0, 0}), z.ruota({0, 1, 0}), z.ruota({0, 0, 1})};
        r.push_back(q);
    };
    if (c.rotta > 0.95) return r;
    switch (c.tipo) {
        case Arredo::hangar: case Arredo::tenda: case Arredo::corsia: {
            const double gronda = c.tipo == Arredo::hangar ? s.z * 1.04 : c.tipo == Arredo::corsia ? s.z : s.z * 0.80, h = 2 * s.z, a = std::atan2(h - gronda, s.y), l = std::hypot(s.y, h - gronda) / 2;   // muri fino alla gronda, poi due falde
            for (double k : {1.0, -1.0}) {
                box({0, k * s.y, gronda / 2}, {s.x, 0.12, gronda / 2});
                box({0, k * s.y / 2, (gronda + h) / 2}, {s.x, l, 0.10}, -k * a);
            }
            box({-s.x, 0, h * 0.42}, {0.12, s.y, h * 0.42});
            break;
        }
        case Arredo::casa: {          // muri fino alla gronda, poi due falde
            const double g = 2 * s.z, alza = s.y * FALDA, a = std::atan2(alza, s.y), l = std::hypot(s.y, alza) / 2;
            box({0, 0, s.z}, s);
            for (double k : {1.0, -1.0}) box({0, k * s.y / 2, g + alza / 2 - 0.15}, {s.x, l, 0.15}, -k * a);
            break;
        }
        case Arredo::rudere:          // quattro muri smozzicati, dentro niente
            for (double k : {1.0, -1.0}) box({0, k * (s.y - 0.2), s.z * 0.6}, {s.x, 0.2, s.z * 0.6}), box({k * (s.x - 0.2), 0, s.z * 0.6}, {0.2, s.y, s.z * 0.6});
            break;
        case Arredo::manica: case Arredo::pennone: box({0, 0, s.z}, {0.07, 0.07, s.z}); break;
        case Arredo::telo: case Arredo::plotone: case Arredo::ciclo: break;
        case Arredo::rete: box({0, 0, 2 * s.z - 0.1}, {s.x, s.y, 0.12}); break;
        case Arredo::piazzola: case Arredo::fossa:        // un anello di sacchi, aperto dietro
            for (double k : {1.0, -1.0}) box({0, k * (s.y - 0.4), 0.45}, {s.x * 0.8, 0.4, 0.45});
            box({s.x - 0.4, 0, 0.40}, {0.4, s.y * 0.8, 0.40});
            if (c.tipo == Arredo::piazzola) box({0.1, 0, 0.75}, {1.3, 0.9, 0.75});
            break;
        default: box({0, 0, s.z}, s);
    }
    return r;
}

// Undici posti davanti al prato, a 46 m l'uno dall'altro. Due o tre hanno un hangar grande [F44: uno, a San Luca], gli altri una tenda per aereo;
// in mezzo le baracche, i fusti di benzina lontano da tutto il resto
std::vector<Cosa> Base::pianta(const Teatro::Campo& c) {
    std::vector<Cosa> r;
    Casuale k(static_cast<std::uint64_t>(std::abs(c.x) * 3 + std::abs(c.y) * 7 + 11));
    const V3 ax{std::cos(c.prua), std::sin(c.prua), 0}, ay{-ax.y, ax.x, 0};
    const double fuori = c.prua - PI / 2;                                        // gli ingressi guardano il prato
    auto metti = [&](Arredo t, double u, double v, double prua, V3 semi) {
        r.push_back({t, V3{c.x, c.y, quota_vera(c.x, c.y)} + ax * u + ay * v, prua, semi, static_cast<std::uint32_t>(k.prossimo() >> 40)});
    };
    if (c.acqua) {            // hangar di lamiera in fila sulla riva, ognuno col suo scivolo [F63]; quanti e quanto distanti è [S]
        for (int i = 0; i < 5; ++i) metti(Arredo::hangar, (i - 2) * 92.0, 187, fuori, {13, 11.2, 3.1}), r.back().lamiera = true;
        for (int i = 0; i < 4; ++i) metti(Arredo::baracca, (i - 1.5) * 92.0, 196, fuori, {2.6, 5.5, 1.75});
        for (const int i : {3, 4, 6, 7}) metti(Arredo::invaso, (i % 11 - 5) * 46.0, 156, fuori, {1.6, 0.85, 0.34});      // sotto gli idrovolanti in secco (Base::linea)
        for (int i = 0; i < 7; ++i) metti(Arredo::fusto, 252 + 0.75 * (i % 4) + 0.1 * (i / 4), 172 + 0.72 * (i / 4), 0, {0.29, 0.29, 0.44});
        for (int i = 0; i < 6; ++i) metti(Arredo::cassa, -254 + 1.3 * (i % 3), 176 + 0.9 * (i / 3), 0.1 * i, {0.45, 0.28, 0.22});
        for (int i = 0; i < 3; ++i) metti(Arredo::cavalletto, -46.0 + 9 + 1.8 * i, 168, 0.4 * i, {0.45, 0.35, 0.45});
        metti(Arredo::catasta, -262, 181, c.prua, {2.0, 0.8, 0.6}), metti(Arredo::manica, 270, 118, c.prua, {0.1, 0.1, 3.6});
        return r;
    }
    const int grandi = c.nostro ? 3 : 2, primo = static_cast<int>(k.uniforme(0, 4));
    for (int i = 0; i < 11; ++i) {
        const double u = (i - 5) * 46.0;
        const bool grande = i >= primo * 2 + 1 && i < primo * 2 + 1 + grandi;
        if (grande) metti(Arredo::hangar, u, 187, fuori, {13, 11.2, 3.1});
        else if (k.uniforme() < (c.nostro ? 0.85 : 0.70)) metti(Arredo::tenda, u + k.uniforme(-2, 2), 178, fuori + k.uniforme(-0.03, 0.03), {5.2, 6.1, 2.0});
        if (!grande && k.uniforme() < 0.45) metti(Arredo::baracca, u + 12, 203, fuori, {2.6, 5.5, 1.75});
    }
    for (int i = 0; i < 7; ++i) metti(Arredo::fusto, 252 + 0.75 * (i % 4) + 0.1 * (i / 4), 172 + 0.72 * (i / 4), 0, {0.29, 0.29, 0.44});
    for (int i = 0; i < 6; ++i) metti(Arredo::cassa, -254 + 1.3 * (i % 3), 176 + 0.9 * (i / 3), 0.1 * i, {0.45, 0.28, 0.22});
    metti(Arredo::catasta, -262, 181, c.prua, {2.0, 0.8, 0.6});
    for (int i = 0; i < 3; ++i) metti(Arredo::cavalletto, (primo * 2 - 3) * 46.0 + 9 + 1.8 * i, 168, 0.4 * i, {0.45, 0.35, 0.45});
    metti(Arredo::manica, 270, 150, c.prua, {0.1, 0.1, 3.6});
    return r;
}

Base Base::apri(const Teatro::Campo& c) {
    Base b;
    b.campo = &c, b.quota = quota_vera(c.x, c.y), b.cose = pianta(c);
    return b;
}
// Un campo di allora non aveva piste: era un prato, e la T di teli si metteva dove tirava il vento. Finché il vento è poco si usa il lato lungo;
// quando soffia forte di fianco si corre di traverso al prato, e basta un terzo dello spazio
void Base::volta(const Meteo& m) {
    const double lungo = m.vento.x * std::cos(campo->prua) + m.vento.y * std::sin(campo->prua), fianco = -m.vento.x * std::sin(campo->prua) + m.vento.y * std::cos(campo->prua);
    verso = lungo > 0.3 ? -1 : 1, traverso = std::abs(fianco) > 5.5, contro = std::atan2(-m.vento.y, -m.vento.x);
    // in fondo a una valle si arriva dalla parte aperta, anche con un po' di vento in coda
    if (!traverso && std::abs(lungo) < 3.5 && sporge(verso) > 40 && sporge(-verso) < sporge(verso) - 40) verso = -verso;
}
double Base::sporge(int v) const {
    const double g = campo->prua + (v > 0 ? PI : 0.0), c = std::cos(g), s = std::sin(g);
    double m = -1e9;
    for (double d = 200; d <= 3000; d += 100)
        for (const double l : {-150.0, 0.0, 150.0}) m = std::max(m, quota_vera(campo->x + c * d - s * l, campo->y + s * d + c * l) - quota - 0.10 * d);
    return m;
}
V3 Base::partenza() const {
    if (!traverso) return mondo(-240.0 * verso, campo->acqua ? (verso > 0 ? -12 : 44) : 40);      // gli idrovolanti si mettono in moto coi marinai in acqua; con la calma la coppia li porta a sinistra, e da quella parte si lascia più spazio
    if (campo->acqua) {            // la laguna non finisce dove finisce il campo: si prende l'acqua che serve, lontano dall'isola
        const double g = contro - campo->prua;
        return mondo(-260 * std::cos(g), -60 - (std::sin(g) > 0 ? 460 : 60) * std::sin(g));
    }
    const double g = contro - campo->prua, cu = std::cos(g), cv = std::sin(g);      // indietro dal centro finché c'è prato: da una parte la strada, dall'altra le tende
    const double k = std::min(std::abs(cu) > 0.01 ? 260 / std::abs(cu) : 1e9, cv > 0 ? 160 / cv : 150 / std::max(0.01, -cv));
    return mondo(-k * cu, -40 - k * cv);
}
V3 Base::aspetto(int i) const {
    const V3 p = partenza();
    return mondo(u(p) + (traverso ? 45 : 0) + 2.2 * i * (traverso ? 1 : verso), (campo->acqua ? 104.0 : std::min(v(p) + 80, 124.0)) + 1.1 * (i % 2));
}
void Base::cerca_il_sano(const Crateri& buche) {
    if (traverso) return;
    double meglio = 1e18, dove = sposta;
    for (const double s : {0.0, 14.0, -12.0, 28.0, 42.0}) {
        double n = 0.02 * std::abs(s) + (s == sposta ? 0.0 : 0.3);               // non si sposta per niente
        for (const auto& c : buche.tutti()) {
            const double a = u(c.p) * verso, l = std::abs(v(c.p) - (-38 + s));      // la striscia di Automatico::rientra: ventidue metri di fianco alla T
            if (c.fondo > 0.12 && a > -260 && a < 260 && l < c.r * c.lungo + 6) n += c.fondo * (l < c.r + 2 ? 3 : 1) * (a < 60 ? 2 : 1);      // le prime centinaia di metri sono le più veloci
        }
        if (n < meglio) meglio = n, dove = s;
    }
    sposta = dove;
}
V3 Base::t() const {
    if (!traverso) return mondo(-150.0 * verso, -60 + sposta);
    const V3 av{std::cos(contro), std::sin(contro), 0}, p = partenza() + av * 60 + V3{av.y, -av.x, 0} * 60;
    return mondo(u(p), std::min(v(p), 55.0));                                       // chi scende sopra gli hangar tocca più in là
}
// Benzina accesa in terra per far vedere la striscia [F65]; la disposizione a L è [S]: si posa accanto alla fila, verso il braccio corto
std::vector<V3> Base::fuochi() const {
    const double p = prua();
    const V3 av{std::cos(p), std::sin(p), 0}, si{-av.y, av.x, 0}, q = t();
    const double lato = traverso || verso > 0 ? 1 : -1;            // dalla parte dove si corre (Automatico::rientra)
    std::vector<V3> r;
    for (int i = 0; i < 6; ++i) r.push_back(q + av * (-70.0 + 62 * i));
    for (int i = 1; i < 3; ++i) r.push_back(q + av * 240.0 + si * (lato * 22.0 * i));
    return r;
}
V3 Base::linea(int i) const { return mondo((i % 11 - 5) * 46.0, 156); }

}  // namespace kots
