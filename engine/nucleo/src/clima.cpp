// Il tempo del Piave, giorno per giorno. Le formule e le loro fonti stanno in docs/ricerca/08_meteo.md; i numeri senza sigla sono stime [S].
#include "nucleo/clima.hpp"

#include "nucleo/astri.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <stdexcept>

#include <toml.hpp>

#include "dati_toml.hpp"

#include "nucleo/rumore.hpp"

namespace kots {

namespace {
constexpr double LAT = 45.75, LON = 12.40;
constexpr const char* MESI[12]{"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
constexpr const char* TIPI[9]{"nebbia", "sereno", "bora", "cumuli", "afa", "temporale", "pioggia", "bora_scura", "fohn"};
constexpr int CUM[12]{0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};   // né il 1917 né il 1918 sono bisestili
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double caso(int n, std::uint32_t s) { return grana(n, 1917, s); }
double es(double t) { return 6.112 * std::exp(17.62 * t / (243.12 + t)); }      // hPa

double declino(int n) { return 23.45 * GRADI * std::sin(2 * PI * (284 + n % 365 + 1) / 365.0); }
double equazione(int n) {                        // minuti
    const double b = 2 * PI * (n % 365 + 1 - 81) / 364.0;
    return 9.87 * std::sin(2 * b) - 7.53 * std::cos(b) - 1.5 * std::sin(b);
}
double mezzogiorno(int n) { return 12 + (15 - LON) / 15 - equazione(n) / 60; }
double mezza_giornata(int n) {                   // ore, col bordo del sole e la rifrazione
    const double d = declino(n), f = LAT * GRADI;
    return std::acos(std::clamp((std::sin(-0.833 * GRADI) - std::sin(f) * std::sin(d)) / (std::cos(f) * std::cos(d)), -1.0, 1.0)) * 12 / PI;
}
Tempo tipo_di(const std::string& s, const std::string& dove) {
    for (int k = 0; k < 9; ++k) if (s == TIPI[k]) return static_cast<Tempo>(k);
    throw std::runtime_error(dove + ": tipo di tempo sconosciuto: " + s);
}
int giorno_da(const std::string& s, const std::string& dove) {
    int a = 0, m = 0, g = 0;
    if (std::sscanf(s.c_str(), "%d-%d-%d", &a, &m, &g) != 3 || a < 1917 || a > 1918 || m < 1 || m > 12 || g < 1 || g > 31) throw std::runtime_error(dove + ": data non valida: " + s);
    return giorno_di(a, m, g);
}
double di_giorno(const Giornata& g, double h) { return g.tn + (g.tx - g.tn) * std::sin(PI * std::clamp((h - g.alba) / (2 * (14.5 - g.alba)), 0.0, 1.0)); }
double di_notte(const Giornata& g, const Giornata& domani, double h) {      // h dal tramonto di g, anche oltre le 24
    return domani.tn + (di_giorno(g, g.tramonto) - domani.tn) * std::exp(-3 * (h - g.tramonto) / (24 - g.tramonto + domani.alba));
}
double temperatura(const Giornata& ieri, const Giornata& g, const Giornata& domani, double h) {
    if (h < g.alba) return di_notte(ieri, g, h + 24);
    if (h > g.tramonto) return di_notte(g, domani, h);
    return misto(di_notte(ieri, g, g.alba + 24), g.tn, liscio(0, 1, h - g.alba)) - g.tn + di_giorno(g, h);
}
// Un giorno tutto dello stesso tipo, a quell'ora
Meteo puro(Tempo t, const Giornata& g, double h, double T) {
    Meteo m;
    m.nome = nome_di(t), m.t0 = T, m.p0 = g.p0;
    const double sole = std::clamp(std::sin(PI * std::clamp((h - g.alba) / std::max(1.0, g.tramonto - g.alba), 0.0, 1.0)), 0.0, 1.0);
    const double caldo = liscio(g.alba + 2.0, 13.5, h) * liscio(g.tramonto, g.tramonto - 2.5, h);   // quando le termiche lavorano
    const double onda = nuvole(h * 1.7 + g.n, g.n * 0.37, 311, 3);                                  // quello che cambia da un quarto d'ora all'altro
    double td = std::min(g.td, T), forza = g.forza, dir = g.dir, rugoso = 0.20;
    const double H = 40 + 260 * std::pow(std::max(0.0, std::sin(2 * PI * (g.n % 365 - 80) / 365.0) * 0.5 + 0.5), 1.2);  // W/m² a mezzogiorno
    auto termiche = [&](double q) {
        m.zi = std::clamp(125 * (T - td), 350.0, 2200.0) * (0.55 + 0.45 * caldo);
        m.termica = q * std::cbrt(9.81 / (T + 273) * H * sole * caldo / 1210 * m.zi);
    };
    switch (t) {
        case Tempo::nebbia:
            m.nubi = 0.15 + 0.2 * caldo * (g.scioglie < g.tramonto), forza *= 0.4;
            m.inversione = 5 * liscio(g.scioglie + 2, g.scioglie - 1, h) + 2, m.inv_cima = g.cima * 1.6;
            // dalla cima in giù finché il sole non l'asciuga; poi resta la foschia
            m.nebbia_cima = g.cima * liscio(g.scioglie + 0.7, g.scioglie - 0.6, h) * (0.85 + 0.3 * onda), m.nebbia_vis = 130 + 260 * onda + 1200 * liscio(g.scioglie - 1.0, g.scioglie + 0.7, h);
            if (m.nebbia_cima < 25) m.nebbia_cima = 0;
            m.visibile = misto(9000, 16000, caldo), termiche(0.6);
            break;
        case Tempo::sereno: m.nubi = 0.06 + 0.16 * caldo, m.visibile = 24000 + 20000 * caso(g.n, 21) - 6000 * (1 - sole), termiche(0.9); break;
        case Tempo::bora: td -= 5, m.nubi = 0.08 + 0.06 * onda, m.visibile = 55000 + 10000 * onda, rugoso = 0.26, forza *= 0.8 + 0.5 * onda, termiche(0.5); break;
        case Tempo::cumuli: m.nubi = 0.16 + 0.44 * caldo + 0.12 * (onda - 0.5), m.visibile = 26000, termiche(1.1); break;
        case Tempo::afa: {
            m.nubi = 0.08 + 0.18 * caldo, m.visibile = 7500 + 5000 * caso(g.n, 22), termiche(0.9);
            const double brezza = liscio(10.5, 13, h) * liscio(g.tramonto + 1, g.tramonto - 2, h);  // dal mare, dal primo pomeriggio
            forza = misto(forza * 0.5, 4.5, brezza), dir = misto(dir, 2.36, brezza);
            break;
        }
        case Tempo::temporale: m.nubi = 0.25 + 0.38 * caldo + 0.14 * liscio(13, 17, h), m.visibile = 15000, termiche(1.35); break;
        case Tempo::pioggia:
            td = T - 1.2, m.nubi = 0.97, m.base = 420 + 500 * nuvole(h * 0.6 + g.n * 3.1, 2.2, 313, 2), m.pioggia = g.mm / 13 * std::max(0.0, 3.0 * (onda - 0.24)), m.visibile = std::clamp(11000 - 2600 * m.pioggia, 1800.0, 11000.0), rugoso = 0.24;
            break;
        case Tempo::bora_scura:
            td = T - 1.6, m.nubi = 0.96, m.base = 520 + 480 * nuvole(h * 0.6 + g.n * 3.1, 7.2, 314, 2), m.pioggia = g.mm / 14 * std::max(0.0, 3.0 * (onda - 0.30)), m.visibile = std::clamp(12000 - 3500 * m.pioggia, 1200.0, 12000.0), rugoso = 0.28, forza *= 0.85 + 0.4 * onda;
            break;
        case Tempo::fohn: td -= 8, m.nubi = 0.12, m.visibile = 65000, rugoso = 0.27, termiche(0.4); break;
    }
    {                                                        // che nubi fa quel giorno [S]: le specie vengono dal tipo di tempo, le proporzioni dal giorno
        static constexpr double DI[9][5]{/* slancio, stesura, stracci, alte, pecorelle */ {0.10, 0.60, 0.25, 0.15, 0.3}, {0.12, 0.08, 0.15, 0.22, 0.3}, {0.08, 0.12, 0.45, 0.10, 0.1}, {0.42, 0.18, 0.12, 0.18, 0.5}, {0.62, 0.06, 0.10, 0.25, 0.4},
            {0.85, 0.12, 0.14, 0.35, 0.6}, {0.45, 0.45, 0.35, 0.5, 0.5}, {0.25, 0.50, 0.45, 0.4, 0.4}, {0.08, 0.45, 0.25, 0.45, 0.2}};
        const auto& d = DI[static_cast<std::size_t>(t)];
        auto attorno = [&](double x, int k, double di) { return std::clamp(x + di * (caso(g.n, k) - 0.5), 0.0, 1.0); };
        m.slancio = attorno(d[0], 41, 0.40), m.stesura = attorno(d[1], 42, 0.40), m.stracci = attorno(d[2], 43, 0.16);
        m.alte = std::clamp(attorno(d[3], 44, 0.6) * (0.5 + nuvole(h * 0.35 + g.n * 1.7, 4.4, 317, 2)), 0.0, 1.0), m.alte_a = attorno(d[4], 45, 1.0);
    }
    m.umido = std::clamp(es(td) / es(T), 0.12, 1.0), m.foschia = std::clamp(1.15 * std::max(m.zi, 125 * (g.tx - td) * 0.8), 700.0, 2100.0);
    if (m.nubi <= 0.8) m.base = std::clamp(125 * (misto(T, g.tx, 0.75) - td), 420.0, 2600.0) + (t == Tempo::sereno ? 250 : 0);   // all'alba restano le nubi di ieri: non stanno sull'erba
    if (m.nebbia_cima > 0) m.umido = 1;
    m.umido_legno = std::clamp(es(std::min(g.td, g.tn)) / es((g.tn + g.tx) / 2) + (t == Tempo::pioggia ? 0.08 : 0.0), 0.3, 1.0);
    m.vento = V3{std::cos(dir), std::sin(dir), 0} * forza, m.raffica = 0.25 + rugoso * forza;
    return m;
}
Meteo mescola(const Meteo& a, const Meteo& b, double k) {
    Meteo m = k < 0.5 ? a : b;
    auto x = [&](double Meteo::*c) { m.*c = misto(a.*c, b.*c, k); };
    for (auto c : {&Meteo::t0, &Meteo::umido, &Meteo::pioggia, &Meteo::nubi, &Meteo::raffica, &Meteo::p0, &Meteo::inversione, &Meteo::termica, &Meteo::zi, &Meteo::foschia, &Meteo::slancio, &Meteo::stesura, &Meteo::stracci, &Meteo::alte, &Meteo::alte_a}) x(c);
    m.visibile = std::exp(misto(std::log(a.visibile), std::log(b.visibile), k)), m.vento = a.vento * (1 - k) + b.vento * k;
    m.nebbia_cima = misto(a.nebbia_cima, b.nebbia_cima, k), m.nebbia_vis = std::max(a.nebbia_cima > 0 ? a.nebbia_vis : 0.0, b.nebbia_cima > 0 ? b.nebbia_vis : 0.0) + 1;
    // un soffitto che si rompe non sale: si buca. La base resta quella dello strato finché è uno strato
    m.base = m.nubi > 0.8 ? (a.nubi > b.nubi ? a.base : b.base) : (a.nubi > b.nubi ? b.base : a.base);
    return m;
}
}  // namespace

const char* nome_di(Tempo t) {
    static constexpr const char* N[]{"nebbia e foschia", "sereno", "bora chiara", "cumuli", "afa", "temporali", "pioggia", "bora scura", "vento caldo da nord"};
    return N[static_cast<std::size_t>(t)];
}
int giorno_di(int a, int m, int g) { return (a - 1917) * 365 + CUM[S(m - 1)] + g - 1; }
Data data_di(int n) {
    Data d;
    const int a = n >= 0 ? n / 365 : -((364 - n) / 365);          // anche chi è nato prima: gli anni qui hanno tutti 365 giorni
    d.anno = 1917 + a, n -= a * 365, d.mese = 12;
    while (CUM[S(d.mese - 1)] > n) --d.mese;
    d.giorno = n - CUM[S(d.mese - 1)] + 1;
    return d;
}
std::string data_scritta(int n) {
    const Data d = data_di(n);
    return std::to_string(d.giorno) + (d.giorno == 1 ? "° " : " ") + MESI[S(d.mese - 1)] + " " + std::to_string(d.anno);
}
double legale(int n) { return (n >= giorno_di(1917, 4, 1) && n <= giorno_di(1917, 9, 30)) || (n >= giorno_di(1918, 3, 10) && n <= giorno_di(1918, 10, 6)) ? 1 : 0; }
double legale_austriaca(int n) { return (n >= giorno_di(1917, 4, 16) && n <= giorno_di(1917, 9, 16)) || (n >= giorno_di(1918, 4, 15) && n <= giorno_di(1918, 9, 15)) ? 1 : 0; }
double alba_di(int n) { return mezzogiorno(n) - mezza_giornata(n); }
double tramonto_di(int n) { return mezzogiorno(n) + mezza_giornata(n); }
V3 sole_alle(int n, double ora) {
    const double d = declino(n), f = LAT * GRADI, h = (ora - mezzogiorno(n)) * PI / 12;     // est +x, nord +y
    return {-std::cos(d) * std::sin(h), std::cos(f) * std::sin(d) - std::sin(f) * std::cos(d) * std::cos(h), std::sin(f) * std::sin(d) + std::cos(f) * std::cos(d) * std::cos(h)};
}

void metti_gli_astri(Meteo& m, int n, double ora) {
    const Luna l = luna_alle(n, ora);
    m.sole = sole_alle(n, ora), m.giorno = n, m.luna = l.verso, m.piena = l.piena;
}

const Clima& Clima::piave() {
    static const Clima c = carica(std::string(KOTS_DATI) + "/clima/piave.toml");
    return c;
}

Clima Clima::carica(const std::string& percorso) {
    toml::table r;
    try {
        r = dati::tabella(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    auto dodici = [&](const char* a, const char* b) {
        std::array<double, 12> v{};
        const auto* x = r[a][b].as_array();
        if (!x || x->size() < 12) throw std::runtime_error(percorso + ": servono dodici numeri in " + a + "." + b);
        for (std::size_t k = 0; k < 12; ++k) v[k] = x->get(k)->value_or(0.0);
        return v;
    };
    const auto tx = dodici("mesi", "massima"), tn = dodici("mesi", "minima"), td = dodici("mesi", "rugiada"), mm = dodici("mesi", "piove"), p0 = dodici("mesi", "pressione");
    const double freddo = r["mesi"]["freddo"].value_or(0.0);
    std::array<std::array<double, 12>, 9> quanti{};
    for (std::size_t k = 0; k < 9; ++k) quanti[k] = dodici("tipi", TIPI[k]);
    std::map<int, Giornata> noti;
    if (const auto* a = r["giorni"].as_array())
        for (const auto& e : *a) {
            const auto& t = *e.as_table();
            Giornata g;
            g.n = giorno_da(t["data"].value_or(std::string()), percorso), g.tipo = g.dopo = tipo_di(t["tipo"].value_or(std::string()), percorso);
            if (t.contains("dopo")) g.dopo = tipo_di(t["dopo"].value_or(std::string()), percorso), g.cambia = t["cambia"].value_or(14.0);
            g.documentata = true, g.nota = t["nota"].value_or(std::string()), g.fonte = t["fonte"].value_or(std::string());
            noti[g.n] = g;
        }
    std::map<int, double> acqua;
    if (const auto* a = r["piave"].as_table())
        for (const auto& [k, v] : *a) {
            const int da = giorno_da(std::string(k.str()), percorso);
            int i = 0;
            if (const auto* w = v.as_array()) for (const auto& e : *w) acqua[da + i++] = e.value_or(0.0);
        }
    Clima c;
    double eccesso = 0.3, neve = 0, suolo = 6, ieri = 0;
    Tempo prima = Tempo::pioggia;
    for (int n = DA; n <= A; ++n) {
        const auto it = noti.find(n);
        Giornata g = it != noti.end() ? it->second : Giornata{};
        g.n = n;
        const Data d = data_di(n);
        const std::size_t M = S(d.mese - 1);
        if (!g.documentata) {      // la catena: il tempo di ieri dura, o cede il posto a quello che di solito lo segue
            const double x = caso(n, 1);
            auto segue = [&](Tempo a, Tempo b) {
                using enum Tempo;
                if ((a == pioggia || a == temporale || a == bora_scura) && (b == bora || b == cumuli)) return 2.4;
                if ((a == bora || a == sereno) && (b == nebbia || b == afa || b == fohn)) return 1.6;
                if ((a == nebbia || a == afa) && (b == cumuli || b == temporale)) return 2.0;
                if (a == cumuli && (b == pioggia || b == temporale)) return 1.8;
                return 1.0;
            };
            if (x < (prima == Tempo::nebbia && (d.mese < 3 || d.mese > 10) ? 0.62 : 0.42)) g.tipo = prima;
            else {
                double somma = 0, u;
                for (int k = 0; k < 9; ++k) somma += quanti[S(k)][M] * segue(prima, static_cast<Tempo>(k));
                u = caso(n, 2) * somma;
                for (int k = 0; k < 9; ++k)
                    if ((u -= quanti[S(k)][M] * segue(prima, static_cast<Tempo>(k))) <= 0) { g.tipo = static_cast<Tempo>(k); break; }
            }
            g.dopo = g.tipo;
            const auto poi = noti.find(n + 1);           // il tempo di domani a volte arriva stasera
            if (poi != noti.end() && poi->second.tipo != g.tipo && caso(n, 3) < 0.5) g.dopo = poi->second.tipo, g.cambia = 13 + 8 * caso(n, 4);
        }
        // fra le normali di questo mese e quelle del vicino
        const double q = (d.giorno - 15.5) / 30.4;
        const std::size_t V = (M + (q < 0 ? 11u : 1u)) % 12;
        auto normale = [&](const std::array<double, 12>& v) { return misto(v[M], v[V], std::abs(q)); };
        using enum Tempo;
        const double giu = normale(tn) + freddo, su = normale(tx) + freddo, meta = (giu + su) / 2;
        const double ampia = g.tipo == pioggia || g.tipo == bora_scura ? 0.28 : g.tipo == nebbia ? 0.6 : g.tipo == sereno || g.tipo == fohn ? 1.25 : 1.0;
        const double scarto = 2.2 * (nuvole(n * 0.21, 4.4, 303, 2) - 0.5) * 2 + (g.tipo == bora ? -2.5 : g.tipo == bora_scura ? -3.5 : g.tipo == fohn ? 5 : g.tipo == afa ? 2 : 0.0);
        g.tn = meta + scarto - ampia * (su - giu) / 2, g.tx = meta + scarto + ampia * (su - giu) / 2;
        g.td = std::min(normale(td) + 0.6 * scarto, g.tn + 1.5), g.p0 = normale(p0) + (g.tipo == pioggia || g.tipo == temporale ? -11 : g.tipo == nebbia || g.tipo == bora ? 8 : 0.0) + 4 * (caso(n, 5) - 0.5);
        g.alba = alba_di(n), g.tramonto = tramonto_di(n);
        g.mm = g.tipo == pioggia || g.dopo == pioggia ? normale(mm) * (0.5 + 1.3 * caso(n, 6)) : g.tipo == bora_scura ? 0.7 * normale(mm) * (0.5 + caso(n, 6)) : g.tipo == temporale ? 14 * caso(n, 6) : 0.0;
        g.neve = neve, g.fango = liscio(4, 26, suolo) * (g.tn < -2 ? 0.35 : 1.0);       // gelato regge
        if (acqua.contains(n)) g.piave = acqua[n], g.piave_misurato = true;
        else {
            static constexpr double MAGRA[12]{0.35, 0.35, 0.45, 0.9, 1.3, 0.35, 0.75, 0.75, 0.75, 1.05, 0.8, 0.5};   // [S] sulle misure di §4
            g.piave = MAGRA[M] + eccesso;
        }
        // il vento, secondo il tipo: 0 va verso est, π/2 verso nord
        const double u = caso(n, 7) - 0.5;
        switch (g.tipo) {
            case bora: g.dir = -2.36 + 0.5 * u, g.forza = 6.5 + 4 * caso(n, 8); break;
            case bora_scura: g.dir = -2.75 + 0.4 * u, g.forza = 5.5 + 4 * caso(n, 8); break;
            case pioggia: g.dir = 2.7 + 0.8 * u, g.forza = 2.5 + 3.5 * caso(n, 8); break;
            case fohn: g.dir = -1.57 + 0.4 * u, g.forza = 5 + 3.5 * caso(n, 8); break;
            default: g.dir = -2.6 + 2.6 * u, g.forza = 1.0 + 1.9 * caso(n, 8);
        }
        // la nebbia: il sole d'inverno ci mette ore, o non ce la fa [C §2.5]
        g.cima = 90 + 190 * caso(n, 9);
        const double H = d.mese == 12 || d.mese == 1 || d.mese == 11 ? 40 : d.mese == 2 || d.mese == 10 ? 80 : d.mese == 3 || d.mese == 9 ? 150 : 250;
        g.scioglie = g.alba + 1.2 + (1.21 * g.cima * (1.2 + g.cima / 110) + 0.2 * 2.5e3 * g.cima * 1e-3) * 1000 / (H * 3600);
        if (g.tipo == temporale) {
            const bool mattina = g.dopo != temporale;                                   // il 20 giugno piovve la mattina
            for (int k = 0; k < 5; ++k) {
                Giornata::Nata z;
                z.ora = mattina ? 5.5 + 4.5 * caso(n * 8 + k, 31) : 13.2 + 6.5 * std::sqrt(caso(n * 8 + k, 31)), z.dura = 0.7 + 0.8 * caso(n * 8 + k, 32);
                z.x = -26000 + 52000 * caso(n * 8 + k, 33), z.y = 2000 + 24000 * caso(n * 8 + k, 34);      // nascono verso le Prealpi e scendono
                z.raggio = 2600 + 3200 * caso(n * 8 + k, 35), z.vx = 3 + 5 * caso(n * 8 + k, 36), z.vy = -4 - 6 * caso(n * 8 + k, 37);
                g.temporali.push_back(z);
            }
        }
        // che cosa resta a terra domani
        const double fonde = std::max(0.0, meta + scarto) * 1.6;
        const bool bianca = (g.tipo == bora_scura || g.tipo == pioggia) && meta + scarto < 1.5;
        neve = std::max(0.0, neve - fonde) + (bianca ? g.mm * 0.9 : 0.0);
        suolo = std::max(0.0, suolo * 0.72 - 0.10 * std::max(0.0, g.tx)) + (bianca ? 0.0 : g.mm) + 0.25 * std::min(neve, fonde);
        eccesso = eccesso * (eccesso > 2 ? 0.8 : 0.5) + (suolo > 14 ? 0.05 : 0.02) * ieri, ieri = bianca ? 0.0 : g.mm;
        prima = g.dopo;
        c.g_.push_back(std::move(g));
    }
    return c;
}

const Giornata& Clima::giornata(int n) const { return g_[S(std::clamp(n, DA, A) - DA)]; }

double Clima::livello(int n, double ora) const { return misto(giornata(n).piave, giornata(n + 1).piave, std::clamp(ora / 24, 0.0, 1.0)); }

// Da che quota c'è neve, giorno per giorno dell'anno. I soldati dell'Altopiano la raccontano spessa ancora in aprile [F]; il resto è la media delle Prealpi, meno i cento metri della pianura [S]
static double neve_sui_monti(int anno, double a_terra) {
    if (a_terra > 1) return 0;
    static constexpr double LIMITE[][2]{{0, 700}, {45, 650}, {80, 850}, {105, 1100}, {135, 1550}, {160, 2000}, {180, 2500}, {200, 4000}, {265, 4000}, {285, 2200}, {305, 1800}, {330, 1250}, {365, 700}};
    for (std::size_t i = 0; i + 1 < std::size(LIMITE); ++i)
        if (anno <= LIMITE[i + 1][0]) return misto(LIMITE[i][1], LIMITE[i + 1][1], (anno - LIMITE[i][0]) / (LIMITE[i + 1][0] - LIMITE[i][0]));
    return LIMITE[0][1];
}
Meteo Clima::alle(int n, double h) const {
    n = std::clamp(n, DA, A);
    const Giornata &g = giornata(n), &domani = giornata(n + 1);
    const double T = temperatura(giornata(n - 1), g, domani, h);
    Meteo m = puro(g.tipo, g, h, T);
    if (g.dopo != g.tipo) {
        const double k = liscio(g.cambia - 0.9, g.cambia + 0.9, h);
        if (k > 0) m = mescola(m, puro(g.dopo, g, h, T), k);
    }
    m.cumuli = true, m.seme = static_cast<std::uint32_t>(n), m.ora = h, m.anno = n % 365, m.neve = g.neve, m.neve_da = neve_sui_monti(n % 365, g.neve), m.fango = g.fango;
    m.nevica = m.t0 < 1.5 && m.pioggia > 0;
    if (m.nubi <= 0.8) {                                     // la pioggia si annuncia: prima i cirri, poi il velo (dossier 08)
        auto bagna = [](Tempo t) { return t == Tempo::pioggia || t == Tempo::bora_scura || t == Tempo::temporale; };
        if (bagna(g.dopo) && !bagna(g.tipo)) m.alte = std::max(m.alte, 0.85 * liscio(g.cambia - 9, g.cambia - 1, h));
        else if (bagna(domani.tipo) && !bagna(g.dopo)) m.alte = std::max(m.alte, 0.75 * liscio(9, 22, h));
    }
    m.visibile *= 1 - 0.5 * liscio(0, 0.8, m.pioggia) * liscio(2.2, 1.2, m.t0);          // i fiocchi nascondono più delle gocce
    if (m.nevica) m.neve += 0.9 * g.mm * std::clamp(h / 24, 0.0, 1.0);
    else if (m.pioggia > 0) m.fango = std::min(1.0, m.fango + 0.02 * m.pioggia * h / 4);
    metti_gli_astri(m, n, h);
    for (const auto& z : g.temporali) {
        const double e = (h - z.ora) / z.dura;
        if (e <= 0 || e >= 1 || m.quante_celle >= static_cast<int>(m.celle.size())) continue;
        m.celle[S(m.quante_celle++)] = {{z.x + z.vx * (h - z.ora) * 3600, z.y + z.vy * (h - z.ora) * 3600, 0}, z.raggio * (0.6 + 0.4 * std::sin(PI * e)), std::pow(std::sin(PI * e), 0.7)};
    }
    return m;
}

std::string Clima::bollettino(int n) const {
    const Giornata& g = giornata(n);
    char r[200];
    std::string s = g.documentata ? g.nota + "." : std::string();
    if (!g.documentata) {
        s = nome_di(g.tipo), s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])));
        if (g.dopo != g.tipo) std::snprintf(r, sizeof r, ", verso le %d %s", static_cast<int>(g.cambia + legale(n)), nome_di(g.dopo)), s += r;
        s += ".";
    }
    std::snprintf(r, sizeof r, " Minima %.0f, massima %.0f gradi. Il Piave a Zenson: %d,%02d.", g.tn, g.tx, static_cast<int>(g.piave), static_cast<int>(std::lround(g.piave * 100)) % 100);
    return s + r;
}

}  // namespace kots
