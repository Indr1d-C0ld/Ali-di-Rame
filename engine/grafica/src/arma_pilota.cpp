#include "grafica/arma_pilota.hpp"

#include <algorithm>

#include "grafica/arma_vicina.hpp"
#include "officina.hpp"

namespace kots {

namespace {
using namespace officina;
const V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
constexpr V3 PERNO_V{-0.305, 0, 0.012}, PERNO_S{-0.215, 0, 0.052};
constexpr double FUORI = 0.0335;                       // mezza larghezza del castello

// mezza canna: i coperchi bombati
void bombato(Officina& o, double x0, double x1, double w, double z, double h) {
    const int n = 14;
    o.m.griglia(0, Mat::arma, n, 1, [&](double u, double q) {
        const double g = PI * u, c = std::cos(g), s = std::sin(g);
        return V3{misto(x0, x1, q), w * std::copysign(std::pow(std::abs(c), 0.55), c), z + h * std::pow(std::max(0.0, s), 0.55)};
    }, true);
    o.fine(Ferro::brunito), --o.pezzo;
    for (double x : {x0, x1}) {
        const int b = static_cast<int>(o.m.v.size());
        for (int i = 0; i <= n; ++i) {
            const double g = PI * i / n, c = std::cos(g), s = std::sin(g);
            o.m.v.push_back({{x, w * std::copysign(std::pow(std::abs(c), 0.55), c), z + h * std::pow(std::max(0.0, s), 0.55)}, {x == x0 ? -1.0 : 1.0, 0, 0}});
        }
        for (int i = 1; i < n; ++i) o.m.t.push_back({{b, b + i, b + i + 1}, 0, Mat::arma});
    }
    o.fine(Ferro::filo);
}
void bullone(Officina& o, V3 c, V3 d, double r) { o.tornito(Ferro::acciaio, c, d, {{0, r}, {0.0035, r}, {0.0050, 0.75 * r}}, 6); }

// La Vickers: asse della canna z = 0, origine come nel modello dell'aereo
void vickers(Modello& m, int nastro, bool lunga, bool idraulico) {
    Officina o{m};
    const double s = nastro;
    // --- il castello: due guance chiodate, il ceppo di dietro, il collare dove s'avvita il manicotto
    o.blocco(Ferro::brunito, {-0.285, 0, -0.012}, {0.205, FUORI, 0.068}, 0.0030);
    for (int l : {1, -1}) {
        o.blocco(Ferro::brunito, {-0.300, l * (FUORI + 0.0015), -0.052}, {0.180, 0.0025, 0.020}, 0.0012);          // il rinforzo in basso
        for (double x : {-0.465, -0.405, -0.345, -0.225, -0.165, -0.125}) o.tornito(Ferro::filo, {x, l * (FUORI + 0.0035), -0.044}, Y * l, {{0, 0.0036}, {0.0012, 0.0032}, {0.0020, 0.0014}}, 8);
        for (double x : {-0.470, -0.115}) o.tornito(Ferro::filo, {x, l * FUORI, 0.038}, Y * l, {{0, 0.0042}, {0.0014, 0.0038}, {0.0024, 0.0016}}, 8);
    }
    o.blocco(Ferro::brunito, {-0.083, 0, -0.004}, {0.013, 0.0400, 0.0500}, 0.0060);
    // --- la piastra di dietro: quattro bulloni, le due orecchie rimaste delle impugnature, la barra di sicura e il bottone di sparo
    o.blocco(Ferro::brunito, {-0.4975, 0, -0.012}, {0.0085, 0.0385, 0.0640}, 0.0035);
    for (int l : {1, -1}) for (double z : {0.0365, -0.0590}) bullone(o, {-0.506, l * 0.0290, z}, X * -1.0, 0.0056);
    for (int l : {1, -1}) o.blocco(Ferro::brunito, {-0.5145, l * 0.0275, -0.0230}, {0.0100, 0.0050, 0.0095}, 0.0022), o.tornito(Ferro::nero, {-0.5180, l * (0.0275 + 0.0051), -0.0230}, Y * l, {{0, 0.0040}, {0.0002, 0.0036}}, 10);
    o.cilindro(Ferro::acciaio, {-0.5180, 0.0225, -0.0230}, {-0.5180, -0.0225, -0.0230}, 0.0036, 10);
    // --- la cassetta della molla di recupero, a sinistra: lunga, bombata, col registro davanti
    o.blocco(Ferro::brunito, {-0.340, FUORI + 0.0105, -0.0060}, {0.128, 0.0105, 0.0260}, 0.0070);
    o.blocco(Ferro::filo, {-0.340, FUORI + 0.0215, -0.0060}, {0.104, 0.0008, 0.0030}, 0.0005);                   // la nervatura
    o.tornito(Ferro::acciaio, {-0.212, FUORI + 0.0105, -0.0060}, X, {{0, 0.0090}, {0.010, 0.0090}, {0.012, 0.0060}, {0.026, 0.0060}, {0.027, 0.0040}}, 12);
    for (double x : {-0.452, -0.228}) o.tornito(Ferro::ottone, {x, FUORI + 0.0210, -0.0060}, Y, {{0, 0.0045}, {0.0012, 0.0042}, {0.0022, 0.0020}}, 8);
    // --- in cima: il coperchio posteriore, quello del nastro con le sue molle, i due perni, il gancio
    bombato(o, -0.480, -0.264, 0.0335, 0.0555, 0.0125);
    bombato(o, -0.256, -0.098, 0.0365, 0.0540, 0.0190);
    for (int l : {1, -1}) o.blocco(Ferro::filo, {-0.178, l * 0.0155, 0.0735}, {0.058, 0.0024, 0.0018}, 0.0008);
    o.blocco(Ferro::acciaio, {-0.128, 0, 0.0745}, {0.013, 0.0070, 0.0024}, 0.0012);
    o.cilindro(Ferro::acciaio, {-0.260, 0.0415, 0.0610}, {-0.260, -0.0415, 0.0610}, 0.0054, 12), o.cilindro(Ferro::acciaio, {-0.092, 0.0415, 0.0560}, {-0.092, -0.0415, 0.0560}, 0.0050, 12);
    for (int l : {1, -1}) o.tornito(Ferro::ottone, {-0.260, l * 0.0415, 0.0610}, Y * l, {{0, 0.0070}, {0.0030, 0.0070}, {0.0045, 0.0045}}, 10);
    o.blocco(Ferro::acciaio, {-0.4870, 0, 0.0640}, {0.0060, 0.0145, 0.0075}, 0.0020);
    for (int i = -2; i <= 2; ++i) o.blocco(Ferro::brunito, {-0.4935, i * 0.0052, 0.0640}, {0.0008, 0.0011, 0.0058}, 0.0003);      // zigrinato: si apre coi guanti
    o.blocco(Ferro::brunito, {-0.385, 0, 0.0685}, {0.030, 0.0105, 0.0024}, 0.0010);                                                // la slitta dell'alzo da terra, tolto
    for (double x : {-0.405, -0.365}) o.tornito(Ferro::acciaio, {x, 0, 0.0705}, Z, {{0, 0.0040}, {0.0012, 0.0036}, {0.0016, 0.0010}}, 10);
    // --- il blocco del nastro e i suoi scivoli di lamiera: le cartucce di qua, le maglie vuote di là
    o.blocco(Ferro::brunito, {-0.178, 0, 0.0260}, {0.0440, 0.0500, 0.0235}, 0.0030);
    o.blocco(Ferro::nero, {-0.178, s * 0.0502, 0.0290}, {0.0385, 0.0004, 0.0125}, 0.0002, Ferro::nero), o.blocco(Ferro::nero, {-0.178, -s * 0.0502, 0.0290}, {0.0200, 0.0004, 0.0095}, 0.0002, Ferro::nero);
    o.blocco(Ferro::acciaio, {-0.146, s * 0.0460, 0.0520}, {0.0120, 0.0100, 0.0028}, 0.0010);                                      // il nottolino che si alza per sfilarlo
    {
        const V3 giu = unita(V3{0, s * 0.80, -0.60}), via = unita(V3{0, -s * 0.62, -0.78});
        const V3 a = V3{-0.178, s * 0.0500, 0.0120}, b = V3{-0.178, -s * 0.0500, 0.0150};
        o.blocco(Ferro::lamiera, a + giu * 0.070, {0.0430, 0.0700, 0.0016}, 0.0007, Ferro::filo, X, giu);
        for (int l : {1, -1}) o.blocco(Ferro::lamiera, a + giu * 0.070 + V3{l * 0.0430, 0, 0} + vett(X, giu) * (s > 0 ? 0.0060 : -0.0060), {0.0014, 0.0700, 0.0075}, 0.0006, Ferro::filo, X, giu);
        o.blocco(Ferro::lamiera, b + via * 0.055, {0.0240, 0.0550, 0.0016}, 0.0007, Ferro::filo, X, via);
        for (int l : {1, -1}) o.blocco(Ferro::lamiera, b + via * 0.055 + V3{l * 0.0240, 0, 0} + vett(X, via) * (s > 0 ? -0.0060 : 0.0060), {0.0012, 0.0550, 0.0070}, 0.0005, Ferro::filo, X, via);
    }
    // --- il manicotto finestrato, la canna dentro, la bocca con la sua coppa
    o.tornito(Ferro::brunito, {-0.071, 0, 0}, X, {{0, 0.0440}, {0.016, 0.0440}, {0.020, 0.0405}}, 32);
    o.tornito(Ferro::persiane, {-0.054, 0, 0}, X, {{0, 0.0398}, {0.516, 0.0398}}, 36, false);
    o.tornito(Ferro::acciaio, {-0.070, 0, 0}, X, {{0, 0.0150}, {0.545, 0.0135}}, 16, false);
    o.tornito(Ferro::brunito, {0.460, 0, 0}, X, {{0, 0.0420}, {0.018, 0.0420}, {0.030, 0.0300}, {0.036, 0.0185}}, 32);
    o.tornito(Ferro::brunito, {0.494, 0, 0}, X, {{0, 0.0130}, {0.040, 0.0130}, {0.042, 0.0180}, {0.082, 0.0190}, {0.110, 0.0235}, {0.111, 0.0195}}, 20, false);
    o.tornito(Ferro::nero, {0.590, 0, 0}, X, {{0, 0.0001}, {0.0008, 0.0180}}, 16, false);
    // --- i sostegni: due tubi davanti, uno dietro, coi collari
    o.tornito(Ferro::acciaio, {-0.030, 0, 0}, X, {{0, 0.0425}, {0.012, 0.0425}}, 28);
    for (int l : {1, -1}) o.cilindro(Ferro::vernice, {-0.024, l * 0.036, -0.020}, {-0.010, l * 0.070, -0.190}, 0.0085, 10), o.cilindro(Ferro::vernice, {-0.420, l * 0.030, -0.078}, {-0.420, l * 0.055, -0.200}, 0.0080, 10);
    // --- il comando del sincronizzatore: olio in pressione in un tubetto di rame, o un'asta che va al motore
    if (idraulico) {
        o.tornito(Ferro::ottone, {-0.500, -0.0100, -0.0620}, X * -1.0, {{0, 0.0100}, {0.014, 0.0100}, {0.017, 0.0065}, {0.026, 0.0060}}, 12);
        o.cilindro(Ferro::rame, {-0.518, -0.0100, -0.0700}, {-0.490, -0.0400, -0.0860}, 0.0032, 8), o.cilindro(Ferro::rame, {-0.490, -0.0400, -0.0860}, {0.120, -0.0440, -0.0900}, 0.0032, 8);
    } else {
        o.blocco(Ferro::acciaio, {-0.480, -0.0420, -0.0500}, {0.0120, 0.0050, 0.0110}, 0.0018);
        o.cilindro(Ferro::acciaio, {-0.470, -0.0430, -0.0500}, {0.300, -0.0430, -0.0720}, 0.0042, 8);
    }
    // --- quel che si muove
    o.chi = grilletto;
    o.tornito(Ferro::ottone, {-0.506, 0, 0.0060}, X * -1.0, {{0, 0.0085}, {0.006, 0.0085}, {0.009, 0.0060}}, 14);
    o.blocco(Ferro::acciaio, {-0.5100, 0, 0.0215}, {0.0030, 0.0170, 0.0040}, 0.0012);
    o.chi = manovella;
    const V3 pie{PERNO_V.x, -FUORI, PERNO_V.z};
    o.tornito(Ferro::acciaio, pie, Y * -1.0, {{0, 0.0190}, {0.0060, 0.0190}, {0.0085, 0.0135}, {0.0170, 0.0130}, {0.0190, 0.0100}}, 20);
    if (lunga) {                       // la maniglia Hyland: una leva che si afferra col guanto pieno
        const V3 a{pie.x, pie.y - 0.0130, pie.z}, b{-0.372, pie.y - 0.0160, 0.0600}, c{-0.400, pie.y - 0.0210, 0.0980};
        o.cilindro(Ferro::acciaio, a, b, 0.0062, 10), o.cilindro(Ferro::acciaio, b, c, 0.0058, 10);
        o.tornito(Ferro::legno, b + (c - b) * 0.40, c - b, {{0, 0.0075}, {0.004, 0.0105}, {0.020, 0.0120}, {0.036, 0.0105}, {0.040, 0.0070}}, 14);
    } else {
        o.blocco(Ferro::acciaio, {-0.338, pie.y - 0.0140, 0.0160}, {0.0370, 0.0036, 0.0085}, 0.0018, Ferro::filo, unita(V3{-1, 0, 0.12}));
        o.tornito(Ferro::acciaio, {-0.372, pie.y - 0.0150, 0.0200}, Y * -1.0, {{0, 0.0080}, {0.003, 0.0098}, {0.022, 0.0110}, {0.030, 0.0095}, {0.033, 0.0050}}, 16);
    }
}

// La LMG 08/15 alleggerita per gli aerei: una Maxim anche lei, ma col castello più alto e stretto, il manicotto pieno di feritoie lunghe, la bocca nuda, il nastro di canapa [F68; dossier 46].
// Stessi assi della Vickers: canna a z = 0. nastro: da che lato entra
void spandau(Modello& m, int nastro) {
    Officina o{m};
    const double s = nastro;
    constexpr double L = 0.0300;
    // --- il castello: due guance lisce con le finestre di alleggerimento, i ribattini in fila, il piede dove si attacca al sostegno
    o.blocco(Ferro::brunito, {-0.285, 0, -0.020}, {0.205, L, 0.078}, 0.0030);
    for (int l : {1, -1}) {
        for (double x : {-0.430, -0.375, -0.175, -0.125}) o.blocco(Ferro::nero, {x, l * (L + 0.0004), -0.062}, {0.0190, 0.0005, 0.0130}, 0.0002, Ferro::acciaio);      // le finestre: tre etti in meno l'una
        for (double x : {-0.470, -0.400, -0.300, -0.240, -0.150, -0.100}) o.tornito(Ferro::filo, {x, l * L, 0.044}, Y * l, {{0, 0.0036}, {0.0012, 0.0032}, {0.0020, 0.0014}}, 8);
        o.blocco(Ferro::brunito, {-0.300, l * (L + 0.0012), -0.092}, {0.178, 0.0016, 0.0050}, 0.0008);
    }
    o.blocco(Ferro::brunito, {-0.083, 0, -0.006}, {0.013, 0.0420, 0.0540}, 0.0060);
    // --- la piastra di dietro, senza impugnature: il coperchietto, i due fermi, il tirante del motorino di sparo
    o.blocco(Ferro::brunito, {-0.4965, 0, -0.016}, {0.0075, 0.0345, 0.0700}, 0.0035);
    for (int l : {1, -1}) for (double z : {0.0380, -0.0700}) bullone(o, {-0.504, l * 0.0250, z}, X * -1.0, 0.0050);
    o.blocco(Ferro::acciaio, {-0.5050, 0, 0.0170}, {0.0020, 0.0170, 0.0150}, 0.0008);
    for (int l : {1, -1}) o.blocco(Ferro::brunito, {-0.5080, l * 0.0210, -0.0330}, {0.0050, 0.0045, 0.0085}, 0.0015);
    o.cilindro(Ferro::acciaio, {-0.5085, 0.0200, -0.0330}, {-0.5085, -0.0200, -0.0330}, 0.0030, 10);
    // --- la cassetta della molla, a sinistra: diritta, col registro a farfalla davanti
    o.blocco(Ferro::brunito, {-0.330, L + 0.0095, -0.0100}, {0.112, 0.0095, 0.0215}, 0.0045);
    for (double x : {-0.425, -0.235}) o.tornito(Ferro::acciaio, {x, L + 0.0190, -0.0100}, Y, {{0, 0.0042}, {0.0012, 0.0038}, {0.0020, 0.0018}}, 8);
    o.tornito(Ferro::acciaio, {-0.218, L + 0.0095, -0.0100}, X, {{0, 0.0080}, {0.008, 0.0080}, {0.010, 0.0050}, {0.024, 0.0050}}, 12);
    o.blocco(Ferro::acciaio, {-0.196, L + 0.0095, -0.0100}, {0.0030, 0.0025, 0.0130}, 0.0010);
    // --- in cima due coperchi piatti, più squadrati di quelli della Vickers, con la nervatura e il gancio
    o.blocco(Ferro::brunito, {-0.372, 0, 0.0640}, {0.108, 0.0305, 0.0065}, 0.0040);
    bombato(o, -0.256, -0.098, 0.0345, 0.0560, 0.0170);
    o.blocco(Ferro::filo, {-0.372, 0, 0.0712}, {0.090, 0.0045, 0.0012}, 0.0005);
    for (double x : {-0.450, -0.300}) o.blocco(Ferro::brunito, {x, 0, 0.0708}, {0.0050, 0.0240, 0.0012}, 0.0005);
    o.cilindro(Ferro::acciaio, {-0.260, 0.0385, 0.0610}, {-0.260, -0.0385, 0.0610}, 0.0052, 12), o.cilindro(Ferro::acciaio, {-0.092, 0.0385, 0.0560}, {-0.092, -0.0385, 0.0560}, 0.0046, 12);
    o.blocco(Ferro::acciaio, {-0.4830, 0, 0.0655}, {0.0055, 0.0125, 0.0080}, 0.0020);
    // --- il blocco del nastro: a destra la canapa sale dalla cassetta per uno scivolo stretto, a sinistra se ne va in un altro
    o.blocco(Ferro::brunito, {-0.178, 0, 0.0260}, {0.0400, 0.0470, 0.0225}, 0.0030);
    o.blocco(Ferro::nero, {-0.178, s * 0.0472, 0.0290}, {0.0350, 0.0004, 0.0120}, 0.0002, Ferro::nero), o.blocco(Ferro::nero, {-0.178, -s * 0.0472, 0.0270}, {0.0320, 0.0004, 0.0100}, 0.0002, Ferro::nero);
    {
        const V3 giu = unita(V3{0, s * 0.80, -0.60}), via = unita(V3{0, -s * 0.70, -0.72});
        const V3 a = V3{-0.178, s * 0.0470, 0.0120}, b = V3{-0.178, -s * 0.0470, 0.0130};
        for (const auto& [p, d, lungo] : {std::tuple{a, giu, 0.062}, std::tuple{b, via, 0.066}}) {
            o.blocco(Ferro::lamiera, p + d * lungo, {0.0400, lungo, 0.0014}, 0.0006, Ferro::filo, X, d);
            const double g = vett(X, d).z > 0 ? 0.0070 : -0.0070;
            for (int l : {1, -1}) o.blocco(Ferro::lamiera, p + d * lungo + V3{l * 0.0400, 0, 0} + vett(X, d) * g, {0.0012, lungo, 0.0075}, 0.0005, Ferro::filo, X, d);
        }
    }
    // --- il manicotto a feritoie lunghe con la canna dentro, il cappello davanti, la bocca nuda che sporge
    o.tornito(Ferro::brunito, {-0.071, 0, 0}, X, {{0, 0.0470}, {0.014, 0.0470}, {0.018, 0.0440}}, 32);
    o.tornito(Ferro::feritoie, {-0.054, 0, 0}, X, {{0, 0.0435}, {0.566, 0.0435}}, 36, false);
    o.tornito(Ferro::acciaio, {-0.070, 0, 0}, X, {{0, 0.0150}, {0.590, 0.0130}}, 16, false);
    o.tornito(Ferro::brunito, {0.510, 0, 0}, X, {{0, 0.0455}, {0.016, 0.0455}, {0.026, 0.0360}, {0.030, 0.0190}}, 32);
    o.tornito(Ferro::brunito, {0.538, 0, 0}, X, {{0, 0.0125}, {0.044, 0.0120}, {0.045, 0.0150}, {0.062, 0.0150}, {0.063, 0.0060}}, 20, false);
    o.tornito(Ferro::nero, {0.6005, 0, 0}, X, {{0, 0.0001}, {0.0008, 0.0065}}, 14, false);
    // --- i sostegni: due staffe di tubo
    o.tornito(Ferro::acciaio, {-0.030, 0, 0}, X, {{0, 0.0458}, {0.012, 0.0458}}, 28);
    for (int l : {1, -1}) o.cilindro(Ferro::vernice, {-0.024, l * 0.036, -0.022}, {-0.006, l * 0.055, -0.200}, 0.0080, 10), o.cilindro(Ferro::vernice, {-0.420, l * 0.026, -0.094}, {-0.430, l * 0.040, -0.200}, 0.0075, 10);
    o.cilindro(Ferro::acciaio, {-0.490, -0.0250, -0.0560}, {0.250, -0.0420, -0.0740}, 0.0036, 8);        // l'asta che porta il tempo dall'albero a camme
    // --- quel che si muove
    o.chi = grilletto;
    o.blocco(Ferro::acciaio, {-0.5080, 0, 0.0040}, {0.0035, 0.0100, 0.0060}, 0.0015);
    o.chi = manovella;
    const V3 pie{PERNO_V.x, -L, PERNO_V.z};
    o.tornito(Ferro::acciaio, pie, Y * -1.0, {{0, 0.0180}, {0.0060, 0.0180}, {0.0085, 0.0130}, {0.0170, 0.0125}, {0.0190, 0.0090}}, 20);
    o.blocco(Ferro::acciaio, {-0.342, pie.y - 0.0140, 0.0180}, {0.0400, 0.0036, 0.0080}, 0.0018, Ferro::filo, unita(V3{-1, 0, 0.14}));
    o.tornito(Ferro::acciaio, {-0.380, pie.y - 0.0150, 0.0225}, Y * -1.0, {{0, 0.0075}, {0.003, 0.0105}, {0.010, 0.0085}, {0.020, 0.0105}, {0.030, 0.0100}, {0.034, 0.0050}}, 16);
}

// L'anello a croce e la perla: il raggio è l'anticipo su chi attraversa a 160 all'ora. `o` è l'occhio negli assi dell'arma, la mira passa di lì ed è parallela all'aereo
void anello_e_perla(Modello& m, V3 occhio, double xa, double xp, double v0, double cima_a, double cima_p) {
    Officina o{m};
    o.pezzo = 120;
    const double d = xa - occhio.x, R = d * 44.4 / v0, su = 2.0 / 520;
    const V3 c{xa, occhio.y, occhio.z + d * su}, perla{xp, occhio.y, occhio.z + (xp - occhio.x) * su};
    o.toro(Ferro::brunito, c, Y, Z, R, 0.0021, 56), o.toro(Ferro::brunito, c, Y, Z, R * 0.33, 0.0012, 32);
    for (int g = 0; g < 4; ++g) {
        const V3 e = Y * std::cos(g * PI / 2) + Z * std::sin(g * PI / 2);
        o.cilindro(Ferro::brunito, c + e * (R * 0.33), c + e * R, 0.0011, 6);
    }
    const V3 pie{xa, 0, cima_a}, sotto{xa, occhio.y, c.z - R};
    const V3 gomito{xa, occhio.y, std::min(c.z - R - 0.004, cima_a + 0.010)};
    o.blocco(Ferro::brunito, pie + V3{0, 0, 0.002}, {0.010, 0.010, 0.004}, 0.0015);
    if (std::abs(occhio.y) > 0.01) o.cilindro(Ferro::brunito, pie + V3{0, 0, 0.004}, gomito, 0.0034, 10);
    o.cilindro(Ferro::brunito, std::abs(occhio.y) > 0.01 ? gomito : pie, sotto, 0.0030, 10);
    o.tornito(Ferro::brunito, {xp - 0.007, 0, 0}, X, {{0, cima_p}, {0.014, cima_p}}, 28);
    const V3 pp{xp, 0, cima_p}, gp{xp, occhio.y, cima_p + 0.010};
    if (std::abs(occhio.y) > 0.01) o.cilindro(Ferro::brunito, pp, gp, 0.0030, 8);
    o.cilindro(Ferro::brunito, std::abs(occhio.y) > 0.01 ? gp : pp, perla - V3{0, 0, 0.004}, 0.0022, 8);
    o.tornito(Ferro::ottone, perla - V3{0, 0, 0.0048}, Z, {{0, 0.0012}, {0.0016, 0.0040}, {0.0048, 0.0048}, {0.0080, 0.0040}, {0.0096, 0.0010}}, 12);
}

// Una cartuccia, il fondello in p, la punta verso x
void cartuccia(Officina& o, V3 p, bool inglese, Ferro punta) {
    if (inglese) {
        o.tornito(Ferro::ottone, p, X, {{0, 0.0067}, {0.0016, 0.0067}, {0.0020, 0.0058}, {0.0450, 0.0054}, {0.0490, 0.0043}, {0.0560, 0.0043}}, 10);
        o.tornito(punta, p + X * 0.056, X, {{0, 0.0040}, {0.0080, 0.0039}, {0.0160, 0.0027}, {0.0215, 0.0004}}, 8, false);
    } else {
        o.tornito(Ferro::ottone, p, X, {{0, 0.0070}, {0.0018, 0.0070}, {0.0022, 0.0061}, {0.0390, 0.0057}, {0.0440, 0.0045}, {0.0500, 0.0045}}, 10);
        o.tornito(punta, p + X * 0.050, X, {{0, 0.0041}, {0.0130, 0.0040}, {0.0220, 0.0028}, {0.0260, 0.0008}}, 8, false);
    }
}
Ferro punta_di(Munizione m) { return m == Munizione::tracciante ? Ferro::punta_rossa : m == Munizione::perforante ? Ferro::nero : m == Munizione::incendiaria ? Ferro::vernice : Ferro::acciaio; }
bool albatros(const Scheda& s) { return !e_italiana(s.nazione) && !e_tedesca(s.nazione) && s.fusoliera.stile == "compensato"; }
}  // namespace

V3 ArmiDelPilota::occhio(const Velivolo& v) {
    for (const auto& p : v.parti) if (p.membro == Membro::testa && p.posto == 0) return p.cg + V3{0.16, 0, 0.04};
    return {};
}
bool ArmiDelPilota::si_vede(const Scheda& s, const Arma& a) {
    const auto& f = s.fusoliera.stile;
    return !a.mobile && !s.grande() && f != "phonix" && f != "phonix_c" && f != "ufag" && f != "scafo" && f != "bristol" && !(f == "nieuport" && a.cambio > 0) && !albatros(s);      // sotto il cofano non c'è niente da vedere
}

ArmiDelPilota::ArmiDelPilota(const Scheda& s) {
    const auto& stile = s.fusoliera.stile;
    const bool camel = stile == "camel", spad = stile == "spad", hanriot = e_italiana(s.nazione) && !s.biposto() && !camel && !spad && (stile != "nieuport" || s.nieuport27()) && stile != "sva" && stile != "scafo", sva = stile == "sva";      // la Lewis sull'ala è quella del modello intero: dall'abitacolo se ne vede il sotto
    dentro_ = albatros(s), anello_ = hanriot || spad || sva || s.fusoliera.tondo;
    const Velivolo v = Velivolo::costruisci(s);
    const V3 o = occhio(v);
    for (std::size_t k = 0; k < v.armi.size(); ++k) {
        const Arma& a = v.armi[k];
        const V3 cg = v.parti[S(static_cast<int>(a.parte))].cg;
        Posto q;
        Modello m;
        if (a.mobile || s.grande() || (!si_vede(s, a) && !dentro_)) { q_.push_back(q), m_.push_back({}); continue; }
        q.tipo = e_tedesca(s.nazione) ? Tipo::spandau : hanriot || spad || camel || sva || stile == "re8" ? Tipo::vickers : e_italiana(s.nazione) ? Tipo::revelli : Tipo::schwarzlose;
        q.nastro = ((camel || sva) && cg.y > 0) || (s.spad13() && cg.y < 0) ? 1 : -1;       // sullo SPAD XIII la cassetta sta in mezzo, fra le due armi [B4]; sul Camel i nastri entrano da fuori, uno per parte [S]
        q.lunga = camel;
        if (q.tipo == Tipo::spandau) q.nastro = -1;
        q.da = q.tipo == Tipo::spandau ? V3{0.10, 0, 0} : q.tipo == Tipo::vickers ? V3{hanriot ? 0.37 : camel ? 0.46 : 0.0, 0, 0} : V3{0.02, 0, -0.06};
        const V3 e = o - cg - q.da;                        // l'occhio, negli assi dell'arma
        if (q.tipo == Tipo::vickers) {
            vickers(m, q.nastro, q.lunga, camel);
            if (anello_ && ((!s.spad13() && !sva) || cg.y > 0)) anello_e_perla(m, e, -0.105, 0.478, a.v0, 0.073, 0.0425);
            Officina f{m};
            f.pezzo = 140, f.da_ = m.t.size();
            if (camel && cg.y < 0) {                       // l'anello grande sulla destra, per quando il cannocchiale si sporca [fotografie]
                const V3 c{0.10, 0, 0.128};
                for (double r : {0.055, 0.019}) f.toro(Ferro::brunito, c, Y, Z, r, r > 0.03 ? 0.0030 : 0.0022, 48);
                for (int i = 0; i < 4; ++i) { const V3 d = Y * std::cos(PI / 4 + i * PI / 2) + Z * std::sin(PI / 4 + i * PI / 2); f.cilindro(Ferro::brunito, c + d * 0.019, c + d * 0.055, 0.0018, 6); }
                f.cilindro(Ferro::brunito, {0.10, 0, 0.040}, c - Z * 0.055, 0.0036, 10), f.tornito(Ferro::brunito, {0.093, 0, 0}, X, {{0, 0.0425}, {0.014, 0.0425}}, 28);
                f.cilindro(Ferro::brunito, {0.478, 0, 0.040}, {0.478, 0, 0.114}, 0.0024, 8), f.tornito(Ferro::ottone, {0.478, 0, 0.114}, Z, {{0, 0.0014}, {0.0020, 0.0046}, {0.0055, 0.0055}, {0.0090, 0.0046}, {0.0110, 0.0012}}, 12);
            } else if (spad && !s.spad13()) {              // il tubo di mira, a sinistra dell'arma
                const double y = 0.105 - cg.y, z = 0.105;
                f.tornito(Ferro::brunito, {-0.360, y, z}, X, {{0, 0.0255}, {0.018, 0.0255}, {0.021, 0.0215}, {0.600, 0.0215}, {0.603, 0.0255}, {0.620, 0.0255}}, 24, false);
                f.tornito(Ferro::cuoio, {-0.366, y, z}, X, {{0, 0.0205}, {0.002, 0.0265}, {0.012, 0.0270}}, 24, false), f.tornito(Ferro::nero, {-0.352, y, z}, X, {{0, 0.0001}, {0.0006, 0.0205}}, 20, false);
                for (double x : {-0.255, 0.155}) f.tornito(Ferro::ottone, {x, y, z}, X, {{0, 0.0240}, {0.014, 0.0240}}, 24), f.cilindro(Ferro::vernice, {x + 0.007, y, z - 0.022}, {x + 0.007, y, z - 0.190}, 0.0062, 10);
            }
        } else if (q.tipo == Tipo::spandau) {
            spandau(m, q.nastro);
            if (cg.y > 0 || v.armi.size() < 2 || s.biposto()) anello_e_perla(m, e, -0.105, 0.500, a.v0, 0.073, 0.0455);
        } else if (q.tipo == Tipo::schwarzlose) {
            fai_schwarzlose(m, 0.1, false);
            Officina f{m};
            f.pezzo = 140, f.da_ = m.t.size();
            for (double x : {-0.26, 0.10}) f.cilindro(Ferro::vernice, {x, 0, -0.015}, {x, 0, -0.15}, 0.0120, 12);
            f.blocco(Ferro::acciaio, {-0.377, 0, 0.052}, {0.0045, 0.0230, 0.0060}, 0.0020), f.cilindro(Ferro::acciaio, {-0.385, 0, 0.044}, {-0.385, 0, -0.030}, 0.0032, 8);        // la leva a cui arriva il filo dello sparo
        } else {
            fai_revelli(m, 0.1, false);
            Officina f{m};
            f.pezzo = 140, f.da_ = m.t.size();
            const double tetto = s.superiore.z + 0.03 - cg.z + 0.06;
            for (double x : {0.30, -0.24}) for (int l : {1, -1}) f.cilindro(Ferro::vernice, {x, l * 0.018, 0.010}, {x, l * 0.10, tetto}, 0.0095, 10);     // il cavalletto sul piano centrale
        }
        q_.push_back(q), m_.push_back(std::move(m));
    }
}

V3 ArmiDelPilota::bocca(const Velivolo& v, int k) const {
    if (k < 0 || k >= static_cast<int>(q_.size())) return {};
    const Posto& q = q_[S(k)];
    const Arma& a = v.armi[S(k)];
    if (a.mobile || m_[S(k)].t.empty() || dentro_) return a.bocca;
    const V3 b = q.tipo == Tipo::vickers || q.tipo == Tipo::spandau ? V3{0.606, 0, 0} : q.tipo == Tipo::schwarzlose ? V3{0.565, 0, 0.070} : V3{0.725, 0, 0.065};
    return v.parti[S(a.parte)].cg + q.da + Quat::asse({0, 1, 0}, -a.alzo).ruota(b);
}
V3 ArmiDelPilota::manovella(const Velivolo& v, int k, double tira) const {
    if (k >= 0 && k < static_cast<int>(v.armi.size()) && v.armi[S(k)].parte >= 0 && v.scheda().fusoliera.stile == "nieuport" && v.armi[S(k)].cambio > 0) {      // sopra la testa: il tamburo mentre si cambia, la leva dell'otturatore quando si libera
        const Arma& a = v.armi[S(k)];
        const V3 cg = v.parti[S(a.parte)].cg, perno = cg + V3{-0.07, 0, -0.045}, dove = a.inceppata ? cg + V3{-0.16 - 0.06 * tira, -0.035, 0.0} : cg + V3{-0.12, 0.05, 0.075};
        return perno + Quat::asse(Y, -a.ribaltata()).ruota(dove - perno) - occhio(v);
    }
    if (k < 0 || k >= static_cast<int>(q_.size()) || m_[S(k)].t.empty()) return {0.5, -0.05, -0.15};
    const Posto& q = q_[S(k)];
    const bool vic = q.tipo == Tipo::vickers || q.tipo == Tipo::spandau;
    const V3 perno = vic ? PERNO_V : PERNO_S, pomo = vic ? (q.lunga ? V3{-0.390, -0.054, 0.084} : V3{-0.372, -0.066, 0.020}) : V3{-0.215, -0.076, -0.012};
    return v.parti[S(v.armi[S(k)].parte)].cg + q.da + perno + Quat::asse(Y, (vic ? 1.35 : 1.5) * tira).ruota(pomo - perno) - occhio(v);
}

void ArmiDelPilota::disegna(Pittore& p, const Velivolo& v) const {
    if (dentro_) return;
    for (std::size_t k = 0; k < v.armi.size() && k < m_.size(); ++k) {
        const Arma& a = v.armi[k];
        if (m_[k].t.empty() || a.mobile || a.parte < 0 || !v.parti[S(a.parte)].attiva) continue;
        posa(p, v, k, {v.q * Quat::asse({0, 1, 0}, -a.alzo), v.in_mondo(v.parti[S(a.parte)].cg + q_[k].da), {}}, false);
    }
}

void ArmiDelPilota::nel_cruscotto(Pittore& p, const Velivolo& v, int dx, int dy) const {
    if (!dentro_) return;
    const Occhio& o = p.occhio();
    Tela& t = p.tela();
    const int x0 = std::max(0, 480 + dx - 250), x1 = std::min(t.larghezza() - 1, 480 + dx + 250), y0 = std::max(0, 384 + dy), y1 = std::min(t.altezza() - 1, 540 + dy);
    for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) p.prof(x, y) = 60.f;
    for (std::size_t k = 0; k < v.armi.size() && k < m_.size(); ++k) {
        if (!v.parti[S(v.armi[k].parte)].attiva) continue;
        const double lato = v.parti[S(v.armi[k].parte)].cg.y > 0 ? 1 : -1, d = 0.52;      // la piastra di dietro, a questa distanza dall'occhio
        // la tavola è dipinta: scivola con la testa ma non gira. Le armi la seguono
        posa(p, v, k, {o.q, o.pos + o.q.ruota({d + 0.385, lato * 0.128 - dx * d / o.f, -0.335 - dy * d / o.f}), {}}, true);
    }
    for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) p.prof(x, y) = Pittore::COPERTO;
}

void ArmiDelPilota::posa(Pittore& p, const Velivolo& v, std::size_t k, const Telaio& t0, bool cruscotto) const {
    const Arma& a = v.armi[k];
    const Posto& q = q_[k];
    const bool vic = q.tipo == Tipo::vickers || q.tipo == Tipo::spandau;
    const bool preme = v.comandi.fuoco && v.comandabile(), spara = preme && a.attesa > 0 && a.colpi > 0 && !a.inceppata, libera = a.inceppata && a.mani > 0;
    const double giro = spara ? std::clamp(1 - a.attesa * a.ritmo / 60, 0.0, 1.0) : 0.0, indietro = std::sin(PI * std::min(1.0, giro * 1.5));
    const double tira = libera ? std::abs(std::sin(v.tempo * 6)) : 0.0;
    static thread_local std::vector<Vertice> can, pos;
    static thread_local std::vector<Triangolo> t;
    static thread_local std::vector<char> fatto;
    Modello vivo;
    Officina o{vivo};
    o.pezzo = 200;
    // --- il nastro: ogni cartuccia è quella che partirà davvero, a quel posto
    const double corre = spara ? passo(giro, 0.15, 0.75) : 0.0, s = q.nastro;
    auto quale = [&](int i) { const int n = a.colpi - 1 - i; return a.cartucce.empty() ? (n % 5 == 0 ? Munizione::tracciante : n % 5 == 2 ? Munizione::perforante : Munizione::ordinaria) : a.cartucce[S(std::max(0, n) % static_cast<int>(a.cartucce.size()))]; };
    const bool canapa = q.tipo == Tipo::spandau;
    if (vic) {
        const V3 giu = unita(V3{0, s * 0.80, -0.60}), su = V3{0, s * 0.60, 0.80};
        const V3 orlo = V3{-0.216, s * 0.0500, 0.0120} + su * 0.0088;
        for (int i = 0; i < std::min(9, a.colpi); ++i) {
            const double e = 0.0157 * (i + 1 - corre);
            const V3 c = e < 0.012 ? V3{-0.216, s * (0.0380 + e), 0.0290 - 0.35 * e} : orlo + giu * (e - 0.010);
            cartuccia(o, c, !canapa, punta_di(quale(i)));
            if (canapa) { o.blocco(Ferro::tela, c + giu * 0.0020 + su * 0.0062 + X * 0.024, {0.0170, 0.0060, 0.0010}, 0.0004, Ferro::tela, X, giu); continue; }      // il nastro di canapa, cucito fra una cartuccia e l'altra
            for (double x : {0.010, 0.030}) o.tornito(Ferro::filo, c + X * x, X, {{0, 0.0070}, {0.009, 0.0069}}, 10, false);       // le maglie: due anelli per cartuccia
            o.blocco(Ferro::filo, c + giu * -0.0078 + X * 0.0245, {0.0125, 0.0022, 0.0010}, 0.0004, Ferro::filo, X, giu);
        }
        if (canapa) vivo.griglia(0, Mat::arma, 1, 10, [&](double e, double u) { return V3{-0.178, -s * (0.050 + 0.085 * u), 0.026 - 0.11 * u * u - 0.02 * u + (spara ? 0.004 * std::sin(9 * u - v.tempo * 23) : 0.0)} + X * misto(-0.022, 0.022, e); }), o.fine(Ferro::tela);
        else if (spara) {                  // le maglie vuote se ne vanno dall'altra parte, a una a una
            const V3 via = unita(V3{0, -s * 0.62, -0.78}), b = V3{-0.204, -s * 0.0500, 0.0150} + vett(X, via) * (s > 0 ? -0.0085 : 0.0085);
            for (int i = 0; i < 5; ++i) {
                const V3 c = b + via * (0.020 * (i + corre) + 0.0012 * i * i);
                const V3 d = unita(X + via * (0.25 * std::sin(a.colpi * 1.7 + i * 2.3)));
                for (double x : {0.0, 0.020}) o.tornito(Ferro::filo, c + d * x, d, {{0, 0.0064}, {0.009, 0.0063}}, 9, false);
            }
        }
    } else if (q.tipo == Tipo::schwarzlose) {
        const V3 da{-0.060, -0.165, -0.060}, alto{-0.060, -0.105, 0.030}, b{-0.060, -0.058, 0.012};
        auto via = [&](double u) { return da * ((1 - u) * (1 - u)) + alto * (2 * u * (1 - u)) + b * (u * u); };
        if (a.colpi > 0) {
            vivo.griglia(0, Mat::arma, 1, 12, [&](double e, double u) { return via(u) + X * misto(-0.020, 0.012, e); }), o.fine(Ferro::tela);
            for (int i = 0; i < std::min(9, a.colpi); ++i) if (const double u = 1 - (i + 1 - corre) / 9.5; u > 0) cartuccia(o, via(u) + V3{-0.036, 0, 0.0065}, false, punta_di(quale(i)));
        }
        if (!cruscotto || spara) vivo.griglia(0, Mat::arma, 1, 10, [&](double e, double u) { return V3{-0.060, 0.058 + 0.05 * u - 0.03 * u * u, 0.004 - 0.17 * u * u - 0.02 * u + 0.004 * std::sin(9 * u - v.tempo * 23)} + X * misto(-0.020, 0.012, e); }), o.fine(Ferro::tela);
    }
    if (a.inceppata) o.tornito(Ferro::ottone, vic ? V3{-0.200, s * 0.030, 0.050} : V3{-0.20, 0.046, 0.066}, unita(V3{0.35, s * 0.5, 0.8}), {{0, 0.0067}, {0.002, 0.0058}, {0.045, 0.0054}, {0.052, 0.0042}}, 10);     // il bossolo di traverso
    // --- la posa
    const Modello& m = m_[k];
    can = m.v, pos = m.v, t = m.t, fatto.assign(pos.size(), 0);
    const V3 perno = vic ? PERNO_V : PERNO_S;
    const Quat gira = Quat::asse(Y, spara ? (vic ? 0.62 : 1.35) * indietro : (vic ? 1.35 : 1.5) * tira);
    for (const auto& x : t) {
        if (x.chi != officina::manovella && x.chi != grilletto && x.chi != otturatore) continue;
        for (int i : x.v) {
            if (fatto[S(i)]) continue;
            fatto[S(i)] = 1;
            Vertice& w = pos[S(i)];
            if (x.chi == officina::manovella) w.p = perno + gira.ruota(w.p - perno), w.n = gira.ruota(w.n);
            else if (x.chi == grilletto) w.p.x += preme ? 0.004 : 0.0;
            else w.p.x -= 0.062 * (spara ? indietro : tira);
        }
    }
    const int base = static_cast<int>(can.size());
    can.insert(can.end(), vivo.v.begin(), vivo.v.end()), pos.insert(pos.end(), vivo.v.begin(), vivo.v.end());
    for (Triangolo x : vivo.t) {
        for (int& i : x.v) i += base;
        t.push_back(x);
    }
    Telaio te = t0;
    // il rinculo la scuote sul suo castello: due millimetri, ma a mezzo metro si vedono
    if (spara) te.pos += te.q.ruota(V3{-0.0022 * indietro, 0.0008 * std::sin(a.colpi * 2.1), 0.0010 * indietro * std::cos(a.colpi * 1.3)});
    p.ferro_vicino(te, 0.95, can, pos, t, {q.tipo == Tipo::revelli, 50, a.calore, vic});
}

}  // namespace kots
