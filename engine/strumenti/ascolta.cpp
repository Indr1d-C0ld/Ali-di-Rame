// Ascolta: la sintesi in laboratorio. ascolta <scena> <uscita.wav> [secondi]: vola senza schermo, scrive ciò che sente il pilota (o chi guarda da fuori) e i livelli.
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>

#include "onda.hpp"
#include "suono/aria.hpp"
#include "suono/ascolto.hpp"
#include "suono/sintesi.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Velivolo aereo(const char* n, std::uint64_t seme) { return Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + n + ".toml"), seme); }
Orecchio in_cabina(const Velivolo& v) {
    Orecchio o;
    for (const auto& p : v.parti)
        if (p.membro == Membro::testa) o.pos = v.in_mondo(p.cg + V3{0.08, 0, 0.02});
    o.vel = v.vel, o.q = v.q, o.a_bordo = v.numero;
    return o;
}
}  // namespace

int main(int n, char** a) try {
    if (n < 3) return std::fputs("ascolta <hanriot|albatros|cilindri|picchiata|planata|spari[:aereo]|segno|fanteria|cannoni|colpiti|secco|passaggio|flak|fuoco|bronzine|pala|ala|fortuna[:aereo]|acqua> <uscita.wav> [secondi]\n", stderr), 2;
    const std::string tutto = a[1], s = tutto.substr(0, tutto.find(':')), quale = tutto.find(':') == std::string::npos ? "hanriot_hd1" : tutto.substr(tutto.find(':') + 1);
    if (!std::getenv("SENZA_CAMPIONI")) { const char* dove = std::getenv("SUONI"); banca(Banca::leggi({dove ? dove : KOTS_DATI "/suoni"})); }
    const double durata = n > 3 ? std::atof(a[3]) : 8;
    const bool alb = s == "albatros" || s == "bronzine";
    Scena z(7);
    z.tempo_che_fa(Meteo::sereno());
    z.metti(aereo(alb ? "albatros_d3_oef153" : quale.c_str(), 3), {0, 0, 1500}, 0, 45);
    Automatico pilota;
    pilota.quota = 1500, pilota.prua = 0;
    std::function<void(double)> succede = [](double) {};
    std::function<Orecchio()> orecchio = [&] { return in_cabina(z.corpi[0]); };
    std::function<void(Comandi&, double)> mano = [](Comandi&, double) {};
    auto& v = z.corpi[0];
    auto una = [](double t, double quando) { return t >= quando && t < quando + 1 / 60.0; };
    if (s == "cilindri") succede = [&](double t) { for (int i = 0; i < 4; ++i) if (una(t, 2 + i)) v.motore.cilindri[S(2 * i)] = false, v.motore.salute[S(2 * i)] = 0; };
    else if (s == "picchiata") pilota.quota = 1500, v.q = Quat::assetto(0, -1.1, 0), v.vel = v.q.ruota({45, 0, 0}), mano = [&](Comandi& c, double) { c = {}, c.manetta = 0.6, c.beccheggio = -0.05; };
    else if (s == "planata") mano = [](Comandi& c, double t) { if (t > 2) c.contatto = false, c.beccheggio = std::min(c.beccheggio, 0.1); };
    else if (s == "spari") mano = [](Comandi& c, double t) { c.fuoco = std::fmod(t, 2.0) > 0.8; };
    else if (s == "segno") {               // un bersaglio davanti, a novanta metri, che non si muove: la nostra raffica ci entra
        mano = [](Comandi& c, double t) { c.fuoco = std::fmod(t, 2.0) > 0.8; };
        z.metti(aereo("brandenburg_c1", 5), {90, 0, 1500}, 0, 45);
        succede = [&](double) { auto& b = z.corpi[1]; auto& io = z.corpi[0]; b.pos = io.pos + io.q.ruota({90, 0, -0.4}), b.vel = io.vel, b.q = io.q; };
    }
    else if (s == "fanteria") {            // un drappello che spara, sentito da terra a quaranta metri
        orecchio = [&] { Orecchio o; o.pos = {180, 40, 1.7}; return o; };
        succede = [&](double t) { if (std::fmod(t, 0.31) < 1 / 60.0) z.botti.push_back({z.t, {180 + z.caso.uniforme(-25, 25), 0, 1.4}, 0.003, z.caso.prossimo(), true, {0, -1, 0.3}}); };
    }
    else if (s == "cannoni") {             // tre colpi in partenza e tre in arrivo
        orecchio = [&] { Orecchio o; o.pos = {180, 90, 1.7}; return o; };
        succede = [&](double t) { if (std::fmod(t, 2.4) < 1 / 60.0) z.botti.push_back({z.t, {180, 0, 1.4}, 0.6, z.caso.prossimo(), true, {0, -1, 0.3}}); if (t > 1.2 && std::fmod(t - 1.2, 2.4) < 1 / 60.0) z.botti.push_back({z.t, {120, -40, 0}, 0.8, z.caso.prossimo(), false, {}}); };
    }
    else if (s == "colpiti") {             // qualcuno, da dietro, a raffiche
        succede = [&](double t) {
            if (std::fmod(t, 2.0) < 1.0 || std::fmod(t, 0.125) >= 1 / 60.0) return;
            const V3 m = v.pos + v.q.ruota({z.caso.uniforme(-3, 1), z.caso.uniforme(-2.5, 2.5), z.caso.uniforme(-0.4, 1.0)}), da = m + v.q.ruota({-140, 12, 18});
            Traccia k;
            k.c.p = da, k.c.v = v.vel + unita(m - da) * 700, k.vita = 2, k.tiratore = -3;
            z.colpi.push_back(k);
        };
    } else if (s == "secco") succede = [&](double t) { if (una(t, 2)) for (auto& b : v.serbatoi) b.kg = 0; };
    else if (s == "passaggio") orecchio = [&] { Orecchio o; o.pos = {180, 25, 1500}; return o; };
    else if (s == "flak") { for (int k = 0; k < 2; ++k) z.batterie.emplace_back(k ? M14_R : LFA_M5_8, V3{900.0 * k, 900, 0}, 4, static_cast<std::uint64_t>(80 + k)); }
    else if (s == "fuoco") succede = [&](double t) { if (una(t, 1.5)) v.serbatoi[0].buchi.push_back({0.3, 9e-5}), v.incendia(v.serbatoi[0].parte, 0.4); };
    else if (s == "bronzine") succede = [&](double t) { if (una(t, 1)) v.motore.usura = 0.5; if (una(t, 4)) v.motore.usura = 0.83; if (una(t, 5)) v.motore.usura = 0.995; };
    else if (s == "pala") succede = [&](double t) { std::vector<Velivolo> via; if (una(t, 2)) v.spezza(v.id.pala[0], z.amb, via, "colpito"); for (auto& r : via) z.corpi.push_back(std::move(r)); };
    else if (s == "ala") succede = [&](double t) {          // un'ala che se ne va a pezzi
        std::vector<Velivolo> via;
        int k = 0;
        for (std::size_t i = 0; i < v.parti.size(); ++i) if (v.parti[i].tipo == Tipo::ala && v.parti[i].attiva && una(t, 1.5 + 1.2 * k++)) { v.spezza(static_cast<int>(i), z.amb, via, "colpita"); break; }
        for (auto& x : via) z.corpi.push_back(std::move(x));
    };
    else if (s == "fortuna") {             // motore spento, troppo svelto e un'ala bassa: tocca, si trascina e si smonta. Si ascolta da sessanta metri
        v.pos = {0, 0, 14}, v.q = Quat::assetto(0.22, -0.10, 0), v.vel = v.q.ruota({38, 0, 0});
        mano = [](Comandi& c, double) { c = {}, c.contatto = false; };
        orecchio = [&] { Orecchio o; o.pos = {90, 40, 1.7}; return o; };
    }
    else if (s == "acqua") {               // una raffica nel fiume, poi una bomba da dodici chili [la scena mette l'acqua dove cadono]
        orecchio = [&] { Orecchio o; o.pos = {180, 45, 1.7}; return o; };
        succede = [&](double t) {
            const Bagnato fiume{Bagnato::Che::acqua, 1.5, 0.3, 1e9, 0};
            if (t > 0.5 && t < 1.6 && std::fmod(t, 0.12) < 1 / 60.0) { Impatto i; i.t = z.t, i.p = {180 + 6 * t, 0, 0}, i.seme = z.caso.prossimo(), i.su = Impatto::Su::acqua, i.sotto = fiume; z.impatti.push_back(i); }
            if (una(t, 3)) { Botto b; b.t = z.t, b.p = {190, -60, 0}, b.kg = 4, b.seme = z.caso.prossimo(), b.su = fiume; z.botti.push_back(b); }
        };
    }
    else if (s != "hanriot" && s != "albatros") return std::fputs("scena sconosciuta\n", stderr), 2;

    Ascolto regia;
    Sintesi sintesi;
    if (const char* solo = std::getenv("SOLO")) {          // le famiglie che si vogliono sentire, per numero: SOLO=27 armi e colpi a segno
        std::array<float, FAMIGLIE> g{};
        for (; *solo; ++solo) if (*solo >= '0' && *solo < '0' + static_cast<int>(FAMIGLIE)) g[static_cast<std::size_t>(*solo - '0')] = 1;
        sintesi.famiglie(g);
    }
    Onda16 file(a[2]);
    std::vector<float> x(1600);
    double e = 0, piu = 0;
    for (int k = 0; k < static_cast<int>(durata * 60); ++k) {
        const double t = k / 60.0;
        succede(t);
        z.avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = pilota.comanda(q.corpi[0]), mano(q.corpi[0].comandi, t); });
        const auto& q = regia.segui(z, orecchio(), 1 / 60.0);
        if (k % 60 == 59) {
            const auto p = [](double w) { return decibel(std::sqrt(w)); };
            double mot = 0, el = 0, vento = 0, fili = 0, altri = 0;
            for (const auto& m : q.motori) {
                mot += std::pow(static_cast<double>(m.scarico), 2) * std::pow(static_cast<double>(m.forza), 1.5);
                for (float h : m.elica) el += static_cast<double>(h * h);
            }
            for (const auto& f : q.fili) fili += static_cast<double>(f.p[0] * f.p[1]);
            for (const auto& f : q.soffi) (f.timbro == Timbro::vento ? vento : altri) += static_cast<double>(f.p * f.p);
            std::printf("%4.0f s  %3.0f km/h %4.0f giri  scarico %3.0f dB  elica %3.0f  vento %3.0f  tiranti %3.0f (%zu, %4.0f Hz)  altro %3.0f  colpi %zu\n", t, v.velocita * 3.6, v.motore.giri * 60 / (2 * PI), p(mot), p(el), p(vento), p(fili), q.fili.size(), q.fili.empty() ? 0.0 : static_cast<double>(q.fili[0].f), p(altri), q.impulsi.size());
        }
        sintesi.ricevi(q), sintesi.suona(x.data(), 800), file.scrivi(x.data(), 800);
        for (float w : x) e += static_cast<double>(w * w), piu = std::max(piu, std::abs(static_cast<double>(w)));
    }
    std::printf("%s: efficace %.1f dBFS, picco %.2f\n", s.c_str(), 10 * std::log10(e / (durata * 96000)), piu);
    for (const auto& c : z.cronaca.eventi) std::printf("   %5.2f %s\n", c.t, c.testo.c_str());
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "ascolta: %s\n", e.what());
    return 1;
}
