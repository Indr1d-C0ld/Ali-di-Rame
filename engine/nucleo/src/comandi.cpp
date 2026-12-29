// Che cosa vogliono i comandi, e perché. Fonti e stime in docs/ricerca/35_comandi.md.

#include "nucleo/comandi.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/albo.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/guerra.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double piano_(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
double carattere(std::uint64_t a, std::uint64_t b, std::uint64_t c) { return Casuale(a * 6364136223846793005ull + b * 1442695040888963407ull + c * 12345678901ull + 35).uniforme(); }
struct Capi { double da, a; };
Capi capi() {                          // dalla foce all'Altopiano
    static const Capi c = [] {
        Capi q{1e18, 0};
        for (const auto& s : Schieramento::piave().settori) q.da = std::min({q.da, s.da, s.a}), q.a = std::max({q.a, s.da, s.a});
        return q;
    }();
    return c;
}
std::string quanti(int n, const char* uno, const char* molti) { return n == 1 ? uno : std::to_string(n) + " " + molti; }
}  // namespace

const char* nome_di(Mira m) {
    static constexpr const char* N[]{"guardare", "far tacere le batterie", "tagliare le granate", "liberare il cielo", "appoggiare chi combatte", "aspettare l'attacco", "risparmiare"};
    return N[static_cast<std::size_t>(m)];
}

namespace comandi {

std::string sul(const std::string& s) { return s == "mare" ? "verso il mare" : s == "piave" ? "sul Piave" : s == "montello" ? "sul Montello" : s == "grappa" ? "sul Grappa" : s == "altopiano" ? "sull'Altopiano" : s; }

double metro_di(V3 p) {
    const auto& n = Teatro::piave().fronte.n;
    double corre = 0, meglio = 1e18, r = 0;
    for (std::size_t i = 0; i + 1 < n.size(); ++i) {
        const V3 a{n[i].x, n[i].y, 0}, l = V3{n[i + 1].x, n[i + 1].y, 0} - a;
        const double lungo = norma(l), u = std::clamp(punto(V3{p.x, p.y, 0} - a, l) / std::max(1.0, lungo * lungo), 0.0, 1.0);
        if (const double d = piano_(a + l * u, p); d < meglio) meglio = d, r = corre + u * lungo;
        corre += lungo;
    }
    return r;
}
int settore_di(double metro) {
    const auto& s = Schieramento::piave().settori;
    int r = 0;
    double meglio = 1e18;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const double a = std::min(s[i].da, s[i].a), b = std::max(s[i].da, s[i].a), d = std::max({0.0, a - metro, metro - b});
        if (d < meglio) meglio = d, r = static_cast<int>(i);
    }
    return r;
}
int striscia_di(double metro) { return std::clamp(static_cast<int>((metro - capi().da) / (capi().a - capi().da) * STRISCE), 0, STRISCE - 1); }
double metro_della(int s) { return capi().da + (capi().a - capi().da) * (s + 0.5) / STRISCE; }

void fotografata(Linee& t, V3 p, bool alleati, double ora) {
    auto& f = t.foto[alleati ? 0 : 1];
    if (f.empty()) return;
    double& x = f[S(striscia_di(metro_di(p)))];
    x = std::max(x, ora);
}

const Disegno* di(const std::vector<Disegno>& v, bool alleati, int settore) {
    for (const auto& d : v) if (d.alleati == alleati && d.settore == settore) return &d;
    return nullptr;
}

// Il Comando Supremo seppe dell'offensiva per tempo: preparativi notati fra marzo e aprile, il Piave dato per certo il 28 maggio, metà giugno saputo il 4, tutto quasi pronto il 9, l'ora esatta il 14 [F].
// Prima di Vittorio Veneto gli austro-ungarici aspettavano un attacco da un momento all'altro, senza sapere quando [F]. I numeri sono una scala nostra [S]
double allarme(int g, bool alleati) {
    if (alleati) return g >= giorno_di(1918, 6, 24) ? 0 : g >= giorno_di(1918, 6, 14) ? 1 : g >= giorno_di(1918, 6, 9) ? 0.85 : g >= giorno_di(1918, 6, 4) ? 0.7 : g >= giorno_di(1918, 5, 28) ? 0.5 : g >= giorno_di(1918, 4, 1) ? 0.2 : 0;
    return g >= giorno_di(1918, 10, 18) && g < giorno_di(1918, 11, 1) ? 0.65 : 0;
}

void alba(Linee& t, int g, std::uint64_t seme, const Organici& aria) {
    const auto& settori = Schieramento::piave().settori;
    const int n = static_cast<int>(settori.size());
    for (auto& f : t.foto)
        if (f.empty()) for (int i = 0; i < STRISCE; ++i) f.push_back((g - 2 - 9 * carattere(seme, static_cast<std::uint64_t>(i), t.foto[0].size() == S(STRISCE) ? 2 : 1)) * 24.0);
    for (auto& b : t.v) if (b.settore < 0) b.settore = settore_di(metro_di(b.p));
    const std::vector<Disegno> prima = t.comandi;
    t.comandi.clear();
    for (int parte = 0; parte < 2; ++parte)
        for (int s = 0; s < n; ++s) {
            const bool noi = parte == 0;
            Disegno d;
            d.alleati = noi, d.settore = s, d.dal = g, d.allarme = allarme(g, noi);
            const double a = std::min(settori[S(s)].da, settori[S(s)].a), b = std::max(settori[S(s)].da, settori[S(s)].a);
            // --- le lastre: quanto terreno, e di quando
            int strisce = 0;
            double eta_max = -1;
            for (int i = 0; i < STRISCE; ++i) {
                const double m = metro_della(i), eta = std::max(0.0, g - t.foto[S(parte)][S(i)] / 24.0);
                if (m < a || m > b) continue;
                ++strisce, d.visto += std::exp(-eta / 6);
                if (eta > eta_max) eta_max = eta, d.buio = m;
            }
            d.visto /= std::max(1, strisce), d.vecchie = static_cast<int>(std::max(0.0, eta_max));
            if (!strisce) d.buio = 0.5 * (a + b), d.visto = 0.5;
            // --- la carta: quello che si conosce di loro, quello che si sa dei propri
            double scorte = 0, mie = 0, fuori = 0;
            std::vector<const Postazione*> note;
            for (const auto& x : t.v) {
                if (x.settore != s) continue;
                if (x.nostra == noi) { if (!x.deposito && !x.finta) scorte += x.scorta / x.piena(), fuori += x.fuori, ++mie; continue; }
                if (x.nota < 0.5) continue;
                x.deposito ? ++d.depositi : ++d.batterie;
                if (!x.deposito) note.push_back(&x);
            }
            d.granate = mie > 0 ? scorte / mie : 1, d.fuori = static_cast<int>(fuori + 0.5);
            // la batteria che dà più noia: la più sicura, coi pezzi grossi, se tira ancora
            double meglio = 0;
            for (const Postazione* x : note)
                if (const double voto = x->nota * (x->media ? 1.35 : 1.0) * x->in_piedi() * (0.8 + 0.4 * carattere(seme, static_cast<std::uint64_t>(x->chi), static_cast<std::uint64_t>(parte))); voto > meglio) meglio = voto, d.batteria = x->chi, d.batteria_p = x->p;
            // il deposito che serve più cannoni, a giudicare dalla carta: chi comanda conta quelli che gli stanno davanti, il resto non lo sa
            meglio = 0;
            for (const auto& x : t.v) {
                if (x.nostra == noi || !x.deposito || x.settore != s || x.nota < 0.5 || x.fuori > 0.5 * x.quanti) continue;
                double voto = 1;
                for (const Postazione* y : note) voto += piano_(y->p, x.p) < 12000 ? 0.4 : 0;
                if (voto * x.nota > meglio) meglio = voto * x.nota, d.deposito = x.chi, d.deposito_p = x.p;
            }
            const double persi = S(s) < aria.persi[S(parte)].size() ? aria.persi[S(parte)][S(s)] : 0, forza = S(s) < aria.forza[S(parte)].size() ? aria.forza[S(parte)][S(s)] : 1;
            d.persi = static_cast<int>(persi + 0.5);
            // --- si pesa. Sono proporzioni nostre [S]: ogni comando ha le sue fisse, e un'idea nuova deve valere più di quella di ieri
            const bool lotta = guerra::razione(g, noi) > 14 || guerra::razione(g, !noi) > 14;
            int passano = 0;
            for (std::size_t i = 0; i < passaggi().size(); ++i) passano += passaggi()[i].nostro != noi && guerra::su(t, static_cast<int>(i), g, 6) && settore_di(metro_di(passaggi()[i].p)) == s;
            std::array<double, MIRE> v{};
            v[S(static_cast<int>(Mira::vedere))] = 0.35 + 1.0 * (1 - d.visto) + 0.35 * (d.allarme > 0.15 && d.allarme < 0.9);
            v[S(static_cast<int>(Mira::battere))] = (0.08 * std::min(10, d.batterie) + 0.10 * std::min(8, d.fuori) + (d.batterie ? 0.25 : 0.0)) * misto(0.4, 1.0, std::min(1.0, 2 * d.granate));
            v[S(static_cast<int>(Mira::affamare))] = d.depositi ? 0.55 + 0.07 * std::min(6, d.depositi) + 0.3 * d.allarme : 0;
            v[S(static_cast<int>(Mira::cielo))] = 0.34 + 0.30 * std::min(5.0, persi);
            v[S(static_cast<int>(Mira::battaglia))] = lotta ? 1.7 + 0.2 * std::min(3, passano) : 0;
            v[S(static_cast<int>(Mira::prepararsi))] = d.allarme >= 0.6 && !lotta ? 2.4 * d.allarme : 0;
            v[S(static_cast<int>(Mira::risparmiare))] = 1.5 * std::max(0.0, 0.45 - d.granate) / 0.45 + 1.8 * std::max(0.0, 0.70 - forza);
            const Disegno* era = di(prima, noi, s);
            double il_meglio = -1;
            for (int i = 0; i < MIRE; ++i) {
                double w = v[S(i)] * (0.86 + 0.28 * carattere(seme, static_cast<std::uint64_t>(parte * 16 + s), static_cast<std::uint64_t>(i + 100)));
                if (era && static_cast<int>(era->che) == i) w *= g - era->dal < 4 ? 1.30 : g - era->dal < 8 || i >= static_cast<int>(Mira::battaglia) ? 1.0 : 0.72;      // dopo una settimana si guarda anche altro
                if (w > il_meglio) il_meglio = w, d.che = static_cast<Mira>(i);
            }
            if (era && era->che == d.che) d.dal = era->dal;
            const std::string dove = sul(settori[S(s)].nome);
            switch (d.che) {
                case Mira::vedere: d.perche = d.vecchie > 1 ? "Di un tratto " + dove + " le ultime lastre hanno " + std::to_string(d.vecchie) + " giorni: bisogna tornarci." : "Il comando vuole lastre nuove ogni giorno " + dove + "."; break;
                case Mira::battere: d.perche = "Sulla carta " + quanti(d.batterie, "c'è una batteria nemica", "batterie nemiche") + " " + dove + (d.fuori ? "; " + quanti(d.fuori, "uno dei nostri pezzi è fuori uso", "nostri pezzi sono fuori uso") : std::string()) + ": vanno fatte tacere."; break;
                case Mira::affamare: d.perche = quanti(d.depositi, "Un deposito nemico è segnato", "depositi nemici sono segnati") + " sulla carta " + dove + ": senza granate i loro cannoni tacciono."; break;
                case Mira::cielo: d.perche = d.persi > 1 ? "In una settimana mancano " + std::to_string(d.persi) + " equipaggi " + dove + ": la caccia deve coprire chi lavora." : "Il cielo " + dove + " va tenuto sgombro."; break;
                case Mira::battaglia:
                    if (const double va = t.linea.avanti_a(0.5 * (a + b)) * (noi ? 1 : -1); va > 3500) { d.perche = "Il nemico si ritira " + dove + ": la linea è " + std::to_string(static_cast<int>(va / 1000 + 0.5)) + " chilometri più avanti. Colpirlo sulle strade."; break; }
                    else if (va < -3500) { d.perche = "Ci si ritira " + dove + ", di " + std::to_string(static_cast<int>(-va / 1000 + 0.5)) + " chilometri: tenere lontano chi insegue."; break; }
                    d.perche = passano ? "Il nemico passa il fiume su " + quanti(passano, "una passerella", "passerelle") + " " + dove + ": tutto quello che vola serve lì." : "Si combatte " + dove + ": tutto quello che vola serve alla fanteria."; break;
                case Mira::prepararsi: d.perche = d.allarme >= 1 ? "I disertori dicono anche l'ora: domani alle tre " + dove + "." : "Prigionieri e disertori parlano di un attacco vicino " + dove + ": trovare le loro batterie prima che aprano il fuoco."; break;
                case Mira::risparmiare: d.perche = d.granate < 0.45 ? "Le granate " + dove + " sono poche: si tira solo su quello che vale." : "Gli equipaggi " + dove + " sono pochi: si vola solo per quello che serve."; break;
            }
            t.comandi.push_back(std::move(d));
        }
}

}  // namespace comandi
}  // namespace kots
