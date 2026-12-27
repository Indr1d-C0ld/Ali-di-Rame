// Ripresa: il gioco vero, guidato da solo, quadro per quadro a 30 al secondo, RGB grezzo sull'uscita. ripresa <scena> [foto.bmp secondo] | ffmpeg …
// Se seguono un nome e un tempo (del filmato), scrive solo quel quadro. Con --suono <file.wav> scrive anche ciò che si sente, a passo con le immagini; con --solo-suono non disegna, e fa presto.
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

#include "../app/volo.hpp"
#include "onda.hpp"
#include "suono/sintesi.hpp"

using namespace kots;

int main(int n, char** a) try {
    if (n < 2) return std::fputs("ripresa <duello|vittoria|cabina|olio|schianto|rapporto> [foto.bmp secondo | --suono file.wav | --solo-suono file.wav]\n", stderr), 2;
    const std::string scena = a[1];
    struct Taglio { double da, a; int vista; double guarda_x = 0, guarda_y = 0; };        // pezzi di volo da mostrare, in secondi di gioco
    std::vector<Taglio> tagli;
    int aereo = 0, duello = 2;
    std::function<void(Volo&, double)> succede = [](Volo&, double) {};
    double rapporto = 0;
    if (scena == "duello") tagli = {{5.5, 10.5, 2}, {10.5, 15, 0}, {27.5, 36.5, 2}, {40, 47.5, 2}};
    else if (scena == "vittoria") tagli = {{66, 84, 3}};
    else if (scena == "cabina") aereo = 1, duello = 0, tagli = {{1, 4, 2}, {4, 10, 2, 0, -0.62}, {10, 12.5, 2, -0.8, -0.1}};
    else if (scena == "olio") {            // l'Hanriot: gli strumenti, poi il tubo dell'olio reciso davanti al pilota
        duello = 0, tagli = {{1, 4, 2, 0, -0.55}, {4, 6.5, 2}, {14, 18, 2}, {37, 45, 2}};
        succede = [](Volo& v, double t) { if (std::abs(t - 5) < 0.01) v.danno(Danno::acqua); };
    } else if (scena == "schianto") {
        duello = 0, tagli = {{2, 7, 0}, {20, 25, 0}, {44, 58, 0}};
        succede = [](Volo& v, double t) { if (std::abs(t - 3) < 0.01) v.danno(Danno::fuoco); };
    } else if (scena == "rapporto") tagli = {}, rapporto = 34;
    else return std::fputs("scena sconosciuta\n", stderr), 2;

    Volo v(aereo);
    if (duello) v.avversario(duello);
    v.automatico(), v.aiuto();
    Tela tela;
    Pittore p(tela, v.tavolozza());
    std::vector<unsigned char> riga(static_cast<std::size_t>(LARGHEZZA_TELA * ALTEZZA_TELA * 3));
    const bool cieco = n > 3 && std::string(a[2]) == "--solo-suono", sonoro = cieco || (n > 3 && std::string(a[2]) == "--suono");
    const double foto = n > 3 && !sonoro ? std::atof(a[3]) : -1;
    std::unique_ptr<Onda16> nastro;
    if (sonoro) nastro = std::make_unique<Onda16>(a[3]);
    Sintesi sintesi;               // suona sempre, anche fuori dai tagli: al taglio le code ci sono già
    std::vector<float> onda(2 * 1600);
    auto registra = [&](const QuadroSonoro& q, int coppie, bool scrivi, float su, float giu) {
        if (!nastro) return;
        sintesi.ricevi(q), sintesi.suona(onda.data(), coppie);
        if (scrivi) nastro->scrivi(onda.data(), coppie, su, giu);
    };
    double film = 0;
    auto mostra = [&](const std::function<void()>& disegna) {
        if (cieco) return false;
        const bool qui = foto >= 0 && film <= foto && foto < film + 1 / 30.0;
        film += 1 / 30.0;
        if (foto >= 0 && !qui) return false;
        disegna();
        if (qui) return tela.salva_bmp(a[2], v.tavolozza()), true;
        for (std::size_t i = 0; i < riga.size() / 3; ++i) {
            const auto c = v.tavolozza().rgb(tela.dati()[i]);
            riga[3 * i] = c[0], riga[3 * i + 1] = c[1], riga[3 * i + 2] = c[2];
        }
        std::fwrite(riga.data(), 1, riga.size(), stdout);
        return false;
    };
    Tasti t;
    const double fino = rapporto > 0 ? 100 : tagli.back().a;
    for (long k = 0; k < std::lround(fino * 60); ++k) {
        const double ora = static_cast<double>(k) / 60;
        const Taglio* c = nullptr;
        for (const auto& q : tagli)
            if (ora >= q.da - 0.4 && ora < q.a) c = &q;
        if (c) v.guarda(c->vista), t.guarda_x = c->guarda_x, t.guarda_y = c->guarda_y;
        succede(v, ora), v.avanza(1 / 60.0, t);
        const bool primo = c && std::abs(ora - c->da) < 0.004, ultimo = c && std::abs(ora + 1 / 60.0 - c->a) < 0.004;
        registra(v.suono(), 800, c && ora >= c->da - 0.004, primo ? 0.0f : 1.0f, ultimo ? 0.0f : 1.0f);
        if (c && ora >= c->da && k % 2 == 0 && mostra([&] { v.disegna(p); })) return 0;
    }
    if (rapporto > 0) {
        const auto r = v.rapporto();
        using T = Rapporto::Tasto;
        const std::vector<std::pair<double, T>> mosse{{3, T::veloce}, {6, T::avanti}, {6.1, T::avanti}, {11, T::foglio}, {11.2, T::veloce}, {15, T::vicino}, {20, T::foglio}, {21, T::avanti}, {25, T::avanti}, {28, T::lontano}, {29.5, T::fine}, {30, T::foglio}};
        std::size_t m = 0;
        for (long k = 0; k < std::lround(rapporto * 30); ++k) {
            while (m < mosse.size() && static_cast<double>(k) / 30 >= mosse[m].first) r->premi(mosse[m++].second);
            r->avanza(1 / 30.0), registra(r->suono(), 1600, true, k ? 1.0f : 0.0f, 1.0f);
            if (mostra([&] { r->disegna(tela); })) return 0;
        }
    }
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "ripresa: %s\n", e.what());
    return 1;
}
