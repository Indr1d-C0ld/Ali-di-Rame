// Di che cosa è fatto ogni colpo. Le frequenze vengono dalle misure del pezzo (le calcola Ascolto); i tempi di smorzamento sono [S], per materiale.
#include <algorithm>
#include <cmath>

#include "nucleo/casuale.hpp"
#include "suono/sintesi.hpp"

namespace kots {

Famiglia famiglia(Timbro t) {
    switch (t) {
        case Timbro::fuoco: case Timbro::vapore: case Timbro::sbatte: return Famiglia::danni;
        case Timbro::fischio: case Timbro::fronte: return Famiglia::scoppi;
        case Timbro::matita: return Famiglia::carte;
        default: return Famiglia::vento;
    }
}
Famiglia famiglia(Specie s) {
    switch (s) {
        case Specie::bocca: case Specie::congegno: case Specie::fronte_sonoro: return Famiglia::armi;
        case Specie::cannone: case Specie::scoppio: case Specie::shrapnel: case Specie::tonfo: case Specie::zolla: case Specie::spruzzo: return Famiglia::scoppi;
        case Specie::corpo: case Specie::passo: case Specie::cuore: return Famiglia::corpo;
        case Specie::leva: case Specie::carta: case Specie::timbro: case Specie::tasto: return Famiglia::carte;
        default: return Famiglia::danni;
    }
}


float Ricetta::totale() const {
    float t = std::max(onda != 0 ? 6 * durata : 0.0f, soffio != 0 ? sale + 7 * scende : 0.0f);
    for (const auto& m : modi)
        if (m.a != 0) t = std::max(t, 7 * m.dura);
    return std::max(t, coda != 0 ? 6 * coda_dura : 0.0f) + 2.5f * ogni * static_cast<float>(grani);
}

Ricetta ricetta(const Impulso& i) {
    Ricetta r;
    Casuale c(i.seme);
    auto fra = [&](double a, double b) { return static_cast<float>(c.uniforme(a, b)); };
    const float f = i.f, g = std::clamp(i.grande, 0.0f, 1.0f);
    auto modi = [&](std::initializer_list<Ricetta::Modo> m) { std::copy(m.begin(), m.end(), r.modi.begin()); };
    switch (i.specie) {
        case Specie::bocca:            // la vampa di un'arma leggera: uno schiaffo secco
            r.onda = 1, r.durata = i.durata, r.soffio = 0.30f, r.scende = fra(0.007, 0.010), r.basso = 250, r.alto = 5200, r.coda = 0.035f, r.coda_dura = 0.10f, r.coda_alto = 900;
            modi({{fra(118, 128), 0.014f, 0.45f}, {fra(230, 250), 0.009f, 0.25f}});
            break;
        case Specie::congegno:         // l'otturatore che va e torna: due colpi di ferro
            modi({{f * fra(0.97, 1.03), 0.010f, 0.6f}, {2.71f * f * fra(0.98, 1.02), 0.006f, 0.4f}, {4.35f * f * fra(0.97, 1.03), 0.003f, 0.22f}});
            r.soffio = 0.45f, r.scende = 0.004f, r.basso = 1200, r.alto = 9000, r.grani = 1, r.ogni = 0.045f, r.calano = 0.8f;
            break;
        case Specie::cannone:          // il pezzo da 75: la botta, il petto che la sente, l'eco
            r.onda = 1, r.durata = i.durata, r.soffio = 0.30f, r.scende = 0.07f, r.basso = 40, r.alto = 1300, r.coda = 0.14f, r.coda_dura = 0.38f, r.coda_alto = 210;
            modi({{fra(44, 54), 0.075f, 0.6f}});
            break;
        case Specie::scoppio:          // granata: nera, piena
            r.onda = 1, r.durata = i.durata, r.soffio = 0.26f, r.scende = fra(0.05, 0.08), r.basso = 60, r.alto = 1700, r.coda = 0.10f, r.coda_dura = fra(0.35, 0.55), r.coda_alto = 190;
            modi({{fra(52, 66), 0.05f, 0.5f}});
            break;
        case Specie::shrapnel:         // la carica è piccola: più secca, e il sibilo delle pallette
            r.onda = 1, r.durata = i.durata, r.soffio = 0.32f, r.scende = fra(0.03, 0.05), r.basso = 180, r.alto = 3600, r.coda = 0.07f, r.coda_dura = 0.28f, r.coda_alto = 420;
            modi({{fra(88, 110), 0.03f, 0.4f}});
            break;
        case Specie::fronte_sonoro:    // la palla che passa: la frustata, e la scia
            r.onda = 1, r.a_n = true, r.durata = i.durata, r.soffio = 0.05f, r.scende = 0.018f, r.basso = 2500, r.alto = 11000;
            break;
        case Specie::tela:             // un tamburo di lino verniciato fra due centine
            r.onda = 0.35f, r.durata = 0.0005f, r.soffio = 0.65f, r.scende = 0.0045f, r.basso = 800, r.alto = 6500;
            modi({{f, 0.024f, 0.75f}, {1.59f * f, 0.018f, 0.5f}, {2.14f * f, 0.013f, 0.4f}, {2.92f * f, 0.008f, 0.3f}});
            break;
        case Specie::legno:            // lo schianto della fibra, la barra che suona, le schegge
            r.onda = 0.3f, r.durata = 0.0004f, r.soffio = 0.7f, r.scende = 0.006f, r.basso = 1100, r.alto = 8500, r.grani = 2 + static_cast<int>(5 * g), r.ogni = 0.011f, r.calano = 0.72f;
            modi({{f, 0.030f, 0.6f}, {2.76f * f, 0.017f, 0.55f}, {5.40f * f, 0.009f, 0.45f}, {8.93f * f, 0.005f, 0.3f}});
            break;
        case Specie::metallo:          // modi non armonici, a coppie quasi uguali che battono fra loro
            r.onda = 0.35f, r.durata = 0.00018f, r.soffio = 0.30f, r.scende = 0.0025f, r.basso = 2500, r.alto = 12000;
            modi({{f, 0.085f, 0.45f}, {1.013f * f, 0.080f, 0.35f}, {2.83f * f, 0.050f, 0.5f}, {2.87f * f, 0.045f, 0.3f}, {5.42f * f, 0.028f, 0.4f}, {fra(7.6, 8.6) * f, 0.014f, 0.25f}});
            break;
        case Specie::liquido:          // un recipiente pieno: tonfo cupo, poi il gorgoglio
            r.soffio = 0.40f, r.scende = 0.05f, r.basso = 150, r.alto = 1500, r.grani = 4, r.ogni = 0.05f, r.calano = 0.6f;
            modi({{f, 0.045f, 0.8f}, {1.8f * f, 0.028f, 0.45f}, {4.6f * f, 0.010f, 0.3f}});
            break;
        case Specie::corpo:
            r.soffio = 0.7f, r.scende = 0.013f, r.basso = 60, r.alto = 650;
            modi({{fra(82, 96), 0.020f, 0.8f}});
            break;
        case Specie::vetro:
            r.soffio = 0.5f, r.scende = 0.003f, r.basso = 4000, r.alto = 15000, r.grani = 9, r.ogni = 0.035f, r.calano = 0.82f;
            modi({{fra(2900, 3300), 0.030f, 0.4f}, {fra(4400, 5000), 0.026f, 0.45f}, {fra(6900, 7700), 0.018f, 0.4f}, {fra(9000, 10500), 0.012f, 0.3f}});
            break;
        case Specie::schianto:         // un longherone che cede: la fibra si apre a lungo
            r.onda = 0.6f, r.durata = 0.0022f, r.soffio = 0.75f, r.scende = 0.030f + 0.05f * g, r.basso = 160, r.alto = 6000, r.coda = 0.20f, r.coda_dura = 0.12f + 0.2f * g, r.coda_alto = 1500;
            r.grani = 8 + static_cast<int>(16 * g), r.ogni = 0.022f, r.calano = 0.90f;
            modi({{f, 0.055f, 0.8f}, {2.76f * f, 0.030f, 0.6f}, {5.40f * f, 0.016f, 0.5f}, {fra(700, 1100), 0.012f, 0.5f}, {fra(1700, 2600), 0.008f, 0.4f}});
            break;
        case Specie::fune:             // il cavo teso che si strappa: la frusta, e la nota che muore
            r.onda = 0.5f, r.durata = 0.0003f, r.soffio = 0.45f, r.scende = 0.010f, r.basso = 1800, r.alto = 12000;
            modi({{f, 0.24f, 0.40f}, {2.003f * f, 0.17f, 0.40f}, {3.01f * f, 0.12f, 0.35f}, {4.03f * f, 0.09f, 0.30f}, {6.09f * f, 0.05f, 0.25f}, {9.2f * f, 0.03f, 0.2f}});
            break;
        case Specie::tonfo:            // la cellula che batte in terra
            r.soffio = 0.8f, r.sale = 0.002f, r.scende = 0.05f + 0.09f * g, r.basso = 30, r.alto = 260 + 500 * g, r.coda = 0.18f * g, r.coda_dura = 0.25f, r.coda_alto = 900, r.grani = static_cast<int>(9 * g), r.ogni = 0.035f;
            modi({{fra(38, 52), 0.08f, 0.8f}, {fra(210, 280), 0.020f, 0.3f}});
            break;
        case Specie::zolla:            // una palla nella terra
            r.soffio = 0.7f, r.scende = 0.012f, r.basso = 150, r.alto = 1800, r.grani = 3, r.ogni = 0.04f, r.calano = 0.5f;
            modi({{fra(120, 170), 0.014f, 0.6f}});
            break;
        case Specie::spruzzo:
            r.soffio = 0.9f, r.sale = 0.018f, r.scende = 0.18f + 0.4f * g, r.basso = 300, r.alto = 5200, r.coda = 0.25f, r.coda_dura = 0.6f, r.coda_alto = 2600;
            modi({{fra(48, 60), 0.07f, 0.7f * g}});
            break;
        case Specie::passo:            // la suola chiodata sulla ghiaia
            r.soffio = 0.8f, r.sale = 0.004f, r.scende = 0.016f, r.basso = 350, r.alto = 4200, r.grani = 3, r.ogni = 0.016f, r.calano = 0.75f;
            modi({{fra(75, 105), 0.012f, 0.35f}, {fra(2600, 3600), 0.004f, 0.12f}});
            break;
        case Specie::scricchiolio:     // legno che lavora: attrito a scatti, sempre più fitti
            r.soffio = 0.25f, r.scende = 0.002f, r.basso = 900, r.alto = 5000, r.grani = 6 + static_cast<int>(12 * g), r.ogni = fra(0.006, 0.011), r.calano = 0.95f;
            modi({{f, 0.007f, 0.6f}, {2.4f * f, 0.004f, 0.4f}, {4.1f * f, 0.003f, 0.3f}});
            break;
        case Specie::vampa:            // la benzina che prende tutta insieme
            r.soffio = 1, r.sale = 0.05f, r.scende = 0.22f + 0.35f * g, r.basso = 25, r.alto = 320, r.coda = 0.35f, r.coda_dura = 0.6f, r.coda_alto = 750;
            modi({{fra(28, 36), 0.16f, 0.5f}});
            break;
        case Specie::scoppiettio: r.soffio = 0.8f, r.scende = 0.02f, r.basso = 300, r.alto = 4000; break;
        case Specie::leva:             // un rubinetto d'ottone, uno scatto
            r.soffio = 0.4f, r.scende = 0.003f, r.basso = 900, r.alto = 7000, r.grani = 1, r.ogni = 0.07f, r.calano = 0.7f;
            modi({{f, 0.009f, 0.5f}, {2.6f * f, 0.006f, 0.4f}});
            break;
        case Specie::cuore:
            r.grani = 1, r.ogni = 0.27f, r.calano = 0.75f;
            modi({{fra(44, 48), 0.040f, 1.0f}, {fra(72, 80), 0.025f, 0.35f}});
            break;
        case Specie::respiro: r.soffio = 1, r.sale = 0.22f, r.scende = 0.17f, r.basso = 420, r.alto = 1900; break;
        case Specie::carta: r.soffio = 1, r.sale = 0.030f, r.scende = 0.035f, r.basso = 1800, r.alto = 9000, r.grani = 4, r.ogni = 0.03f, r.calano = 0.8f; break;
        case Specie::timbro:           // il timbro di gomma sul tavolo
            r.soffio = 0.5f, r.scende = 0.008f, r.basso = 80, r.alto = 1400;
            modi({{fra(98, 108), 0.028f, 0.9f}, {fra(255, 280), 0.018f, 0.4f}, {fra(640, 700), 0.007f, 0.2f}});
            break;
        case Specie::tasto:            // la macchina per scrivere
            r.soffio = 0.5f, r.scende = 0.003f, r.basso = 1500, r.alto = 9000, r.grani = 1, r.ogni = 0.05f, r.calano = 0.35f;
            modi({{fra(380, 430), 0.010f, 0.5f}, {fra(1900, 2300), 0.006f, 0.5f}, {fra(4300, 5000), 0.004f, 0.35f}});
            break;
    }
    return r;
}

}  // namespace kots
