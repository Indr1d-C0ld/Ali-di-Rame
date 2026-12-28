#include "grafica/arma_vicina.hpp"

#include <algorithm>

#include "officina.hpp"
#include "raster.hpp"

namespace kots {

namespace {
using namespace rampa;
using namespace officina;
// Le viti e i ribattini: dove sono, e su quale fianco
struct Vite { double x, z, r; };
constexpr Vite VITI_R[]{{-0.305, 0.022, 0.0052}, {-0.305, 0.090, 0.0052}, {-0.225, 0.090, 0.0042}, {-0.150, 0.092, 0.0042}, {0.040, 0.092, 0.0050}, {0.040, 0.020, 0.0050}, {-0.090, 0.018, 0.0040}};
constexpr Vite VITI_S[]{{-0.345, 0.000, 0.0055}, {-0.345, 0.098, 0.0055}, {-0.250, 0.104, 0.0045}, {-0.120, 0.104, 0.0045}, {0.018, 0.098, 0.0055}, {0.018, 0.000, 0.0055}, {-0.200, -0.006, 0.0045}, {-0.090, -0.006, 0.0045}};
}  // namespace

const Arma* PostoDietro::sua(const Velivolo& v, int posto) {
    for (const auto& m : v.armi)
        if (m.mobile && m.posto == posto) return &m;
    return nullptr;
}

PostoDietro::PostoDietro(const Scheda& s) : revelli_(e_italiana(s.nazione)), parabellum_(e_tedesca(s.nazione)), corpo_(!e_italiana(s.nazione)) {
    for (const auto& a : s.armi)
        if (a.mobile) v0_ = a.v0;
    costruisci();
}

double PostoDietro::mirino_raggio() const { return ((revelli_ ? 0.10 : 0.42) - OCCHIO_X) * 44.4 / v0_; }   // l'anticipo su chi attraversa a 160 km/h: si legge, non si indovina

}  // namespace kots

namespace kots::officina {

void fai_revelli(Modello& m_, double R, bool a_mano) {
    Officina o{m_};
    const double za = PostoDietro::OCCHIO_Z;
    const V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
    // --- il castello, coi suoi alleggerimenti; dietro, la finestra da cui l'otturatore esce a ogni colpo
    o.blocco(Ferro::brunito, {-0.13, 0, 0.052}, {0.190, 0.033, 0.050}, 0.0035);
    o.blocco(Ferro::brunito, {0.052, 0, 0.055}, {0.016, 0.037, 0.054}, 0.004);                       // il collare dove si avvita il manicotto
    for (int l : {1, -1}) o.blocco(Ferro::brunito, {-0.240, l * 0.0215, 0.108}, {0.078, 0.0085, 0.0085}, 0.002);   // le due guide
    o.blocco(Ferro::nero, {-0.240, 0, 0.1035}, {0.078, 0.013, 0.002}, 0.0005, Ferro::nero);
    o.blocco(Ferro::brunito, {-0.326, 0, 0.084}, {0.009, 0.030, 0.034}, 0.003);                      // il ceppo col feltro che ferma l'otturatore
    o.blocco(Ferro::cuoio, {-0.3155, 0, 0.116}, {0.004, 0.012, 0.009}, 0.001, Ferro::cuoio);
    o.blocco(Ferro::brunito, {-0.326, 0, 0.026}, {0.006, 0.031, 0.022}, 0.002);
    // il selettore a tre posizioni, sulla piastra
    o.tornito(Ferro::acciaio, {-0.333, 0.016, 0.030}, {-1, 0, 0}, {{0, 0.0065}, {0.004, 0.0065}, {0.005, 0.005}}, 14);
    o.blocco(Ferro::acciaio, {-0.336, 0.016, 0.041}, {0.0014, 0.0028, 0.011}, 0.0008);
    // --- manicotto traforato, canna alettata, rompifiamma
    o.tornito(Ferro::acciaio, {0.066, 0, 0.065}, X, {{0, 0.0385}, {0.016, 0.0385}, {0.018, 0.0345}}, 28);
    o.tornito(Ferro::traforo, {0.080, 0, 0.065}, X, {{0, 0.0335}, {0.465, 0.0335}}, 32, false);
    o.tornito(Ferro::brunito, {0.540, 0, 0.065}, X, {{0, 0.0345}, {0.018, 0.0345}, {0.030, 0.022}, {0.034, 0.0145}}, 28);
    o.tornito(Ferro::alette, {0.070, 0, 0.065}, X, {{0, 0.0190}, {0.475, 0.0165}}, 20, false);
    o.tornito(Ferro::brunito, {0.560, 0, 0.065}, X, {{0, 0.0115}, {0.075, 0.0110}, {0.080, 0.0150}, {0.092, 0.0150}, {0.160, 0.0265}, {0.161, 0.0225}}, 22, false);
    o.tornito(Ferro::nero, {0.640, 0, 0.065}, X, {{0, 0.0100}, {0.080, 0.0240}}, 18, false);
    // --- la bocca della scatola: un ponte che passa sotto da parte a parte
    for (double z : {-0.0095, 0.0815}) o.blocco(Ferro::brunito, {-0.022, 0, z}, {0.050, 0.046, 0.004}, 0.0015);
    for (double x : {-0.0745, 0.0305}) o.blocco(Ferro::brunito, {x, 0.0395, 0.036}, {0.0045, 0.0065, 0.048}, 0.0015), o.blocco(Ferro::brunito, {x, -0.0395, 0.036}, {0.0045, 0.0065, 0.048}, 0.0015);
    o.tornito(Ferro::acciaio, {-0.080, 0.041, 0.066}, {-1, 0, 0}, {{0, 0.006}, {0.010, 0.006}, {0.012, 0.004}}, 14);            // il nottolino
    if (a_mano) {
    // --- le due impugnature dritte, di legno, fra due staffe
    for (double z : {0.0005, 0.1105}) o.blocco(Ferro::brunito, {-0.352, 0, z}, {0.026, 0.061, 0.0035}, 0.0015);
    for (int l : {1, -1}) {
        o.tornito(Ferro::legno, {-0.367, l * 0.050, 0.004}, Z, {{0, 0.0125}, {0.004, 0.0145}, {0.022, 0.0158}, {0.050, 0.0168}, {0.078, 0.0156}, {0.098, 0.0140}, {0.103, 0.0125}}, 20, false);
        o.tornito(Ferro::ottone, {-0.367, l * 0.050, 0.1135}, Z, {{0, 0.0070}, {0.004, 0.0070}, {0.0065, 0.0045}}, 14);
    }
    // --- la forcella, il perno, la morsa sul cerchio d'acciaio: girano con l'arma ma non si alzano con lei
    o.blocco(Ferro::brunito, {-0.022, 0, -0.018}, {0.020, 0.017, 0.010}, 0.002);
    o.chi = forcella;
    for (int l : {1, -1}) o.blocco(Ferro::brunito, {-0.022, l * 0.0235, -0.030}, {0.015, 0.0042, 0.034}, 0.0018), o.tornito(Ferro::acciaio, {-0.022, l * 0.027, 0}, Y * l, {{0, 0.0100}, {0.005, 0.0100}, {0.007, 0.007}}, 6);
    o.blocco(Ferro::brunito, {-0.022, 0, -0.064}, {0.016, 0.028, 0.005}, 0.002);
    o.tornito(Ferro::acciaio, {-0.010, 0, -0.069}, Z * -1.0, {{0, 0.0130}, {0.010, 0.0130}, {0.012, 0.0165}, {0.022, 0.0165}}, 18);
    o.blocco(Ferro::brunito, {0, 0, -0.100}, {0.021, 0.028, 0.0185}, 0.004);
    o.tornito(Ferro::acciaio, {-0.021, 0, -0.100}, X * -1.0, {{0, 0.0060}, {0.022, 0.0055}}, 12);
    o.tornito(Ferro::ottone, {-0.043, 0, -0.100}, X * -1.0, {{0, 0.0060}, {0.001, 0.0170}, {0.008, 0.0185}, {0.010, 0.0150}}, 9);   // il galletto che la stringe
    o.chi = ferma;
    }
    if (a_mano) {
    // --- il mirino: anello su una fascia del manicotto, perla d'ottone in cima alla canna
    const V3 c{0.10, 0, za};
    o.tornito(Ferro::brunito, {0.090, 0, 0.065}, X, {{0, 0.0365}, {0.020, 0.0365}}, 26);
    o.blocco(Ferro::brunito, {0.10, 0, 0.106}, {0.008, 0.0065, 0.007}, 0.0015);
    o.cilindro(Ferro::brunito, {0.10, 0, 0.110}, {0.10, 0, za - R}, 0.0030, 10);
    o.toro(Ferro::brunito, c, Y, Z, R, 0.0021);
    o.toro(Ferro::brunito, c, Y, Z, R * 0.30, 0.0013, 28);
    for (int g = 0; g < 4; ++g) {
        const V3 d = Y * std::cos(g * PI / 2) + Z * std::sin(g * PI / 2);
        o.cilindro(Ferro::brunito, c + d * (R * 0.30), c + d * R, 0.0011, 6);
    }
    o.tornito(Ferro::brunito, {0.515, 0, 0.065}, X, {{0, 0.0365}, {0.014, 0.0365}}, 26);
    o.cilindro(Ferro::brunito, {0.522, 0, 0.100}, {0.522, 0, za - 0.004}, 0.0022, 8);
    o.tornito(Ferro::ottone, {0.522, 0, za - 0.0048}, Z, {{0, 0.0012}, {0.0016, 0.0040}, {0.0048, 0.0048}, {0.0080, 0.0040}, {0.0096, 0.0010}}, 12);
    }
    // --- ciò che si muove
    o.chi = grilletto;             // la piastra che premono i pollici
    o.blocco(Ferro::acciaio, {-0.339, 0, 0.074}, {0.0035, 0.016, 0.015}, 0.0018);
    o.blocco(Ferro::brunito, {-0.334, 0, 0.096}, {0.0035, 0.004, 0.010}, 0.001);
    o.chi = otturatore;            // avanti, a colpo chiuso
    o.tornito(Ferro::acciaio, {-0.236, 0, 0.1135}, X, {{0, 0.0085}, {0.004, 0.0105}, {0.075, 0.0105}}, 20);
    o.blocco(Ferro::acciaio, {-0.216, 0, 0.1265}, {0.012, 0.0050, 0.0060}, 0.0015);
    o.tornito(Ferro::acciaio, {-0.216, -0.004, 0.129}, Y * -1.0, {{0, 0.0045}, {0.026, 0.0045}, {0.028, 0.0080}, {0.040, 0.0080}, {0.042, 0.0055}}, 14);   // il pomello per armare
    o.chi = coperchio;             // sopra la finestra da cui escono i bossoli
    o.blocco(Ferro::brunito, {-0.058, 0, 0.1085}, {0.094, 0.0300, 0.0070}, 0.0035);
    o.blocco(Ferro::brunito, {-0.058, 0, 0.1165}, {0.080, 0.0125, 0.0030}, 0.0020);
    o.cilindro(Ferro::acciaio, {0.034, 0.033, 0.106}, {0.034, -0.033, 0.106}, 0.0052, 12);
    o.chi = scatola;               // piena: lo scomparto di destra è in linea con la canna. Dietro si vedono i fondelli
    o.blocco(Ferro::lamiera, {-0.022, 0.0565, 0.036}, {0.0425, 0.0640, 0.0375}, 0.0020, Ferro::lamiera);
    o.faccia({{-0.0648, -0.0065, 0.0055}, {-0.0648, 0.1185, 0.0055}, {-0.0648, 0.1185, 0.0665}, {-0.0648, -0.0065, 0.0665}}, X * -1.0), o.fine(Ferro::fondelli);
    o.blocco(Ferro::lamiera, {-0.022, 0.1220, 0.036}, {0.020, 0.0030, 0.020}, 0.0015, Ferro::filo);
}

void fai_schwarzlose(Modello& m_, double R, bool a_mano) {
    Officina o{m_};
    const double za = PostoDietro::OCCHIO_Z;
    const V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
    // --- il castello alto, con le guance e la piastra di dietro
    o.blocco(Ferro::brunito, {-0.16, 0, 0.049}, {0.200, 0.044, 0.069}, 0.005);
    o.blocco(Ferro::brunito, {0.030, 0, 0.060}, {0.016, 0.049, 0.062}, 0.006);
    o.blocco(Ferro::brunito, {-0.363, 0, 0.049}, {0.006, 0.047, 0.071}, 0.003);
    for (int l : {1, -1}) for (double z : {-0.008, 0.106}) o.tornito(Ferro::acciaio, {-0.369, l * 0.036, z}, {-1, 0, 0}, {{0, 0.0060}, {0.0025, 0.0060}, {0.0035, 0.0045}}, 6);
    // --- la camicia con le feritoie, e la canna corta senza rompifiamma
    o.tornito(Ferro::brunito, {0.044, 0, 0.070}, X, {{0, 0.0480}, {0.014, 0.0480}, {0.018, 0.0435}}, 30);
    o.tornito(Ferro::feritoie, {0.060, 0, 0.070}, X, {{0, 0.0425}, {0.390, 0.0425}}, 36, false);
    o.tornito(Ferro::brunito, {0.448, 0, 0.070}, X, {{0, 0.0440}, {0.016, 0.0440}, {0.030, 0.0300}, {0.036, 0.0190}}, 30);
    o.tornito(Ferro::acciaio, {0.050, 0, 0.070}, X, {{0, 0.0200}, {0.405, 0.0165}}, 18, false);
    o.tornito(Ferro::brunito, {0.480, 0, 0.070}, X, {{0, 0.0135}, {0.060, 0.0130}, {0.061, 0.0175}, {0.082, 0.0175}, {0.083, 0.0060}}, 20, false);
    o.tornito(Ferro::nero, {0.5625, 0, 0.070}, X, {{0, 0.0001}, {0.0008, 0.0070}}, 14, false);
    // --- la bocca del nastro a destra, lo scivolo a sinistra
    o.blocco(Ferro::brunito, {-0.060, -0.0500, 0.012}, {0.052, 0.0090, 0.018}, 0.0025), o.blocco(Ferro::nero, {-0.060, -0.0592, 0.012}, {0.044, 0.0004, 0.011}, 0.0002, Ferro::nero);
    o.blocco(Ferro::brunito, {-0.060, 0.0500, 0.004}, {0.052, 0.0090, 0.014}, 0.0025);
    if (a_mano) {
    // --- le due impugnature stese di lato, sulla cerniera che le ripiega
    for (int l : {1, -1}) {
        o.blocco(Ferro::brunito, {-0.379, l * 0.034, 0.036}, {0.011, 0.012, 0.014}, 0.003);
        o.tornito(Ferro::acciaio, {-0.381, l * 0.045, 0.036}, {-0.10, l * 1.0, -0.06}, {{0, 0.0085}, {0.010, 0.0085}, {0.012, 0.0110}}, 16);
        o.tornito(Ferro::legno, {-0.382, l * 0.056, 0.0353}, {-0.10, l * 1.0, -0.06}, {{0, 0.0120}, {0.004, 0.0150}, {0.030, 0.0170}, {0.062, 0.0165}, {0.088, 0.0150}, {0.098, 0.0160}, {0.104, 0.0130}, {0.106, 0.0070}}, 20);
    }
    // --- la forcella d'ottone sul cerchio di legno
    o.blocco(Ferro::brunito, {0, 0, -0.026}, {0.022, 0.020, 0.010}, 0.002);
    o.chi = forcella;
    for (int l : {1, -1}) o.blocco(Ferro::ottone, {0, l * 0.0265, -0.030}, {0.016, 0.0045, 0.036}, 0.0020, Ferro::ottone), o.tornito(Ferro::acciaio, {0, l * 0.031, 0}, Y * l, {{0, 0.0105}, {0.005, 0.0105}, {0.007, 0.008}}, 6);
    o.blocco(Ferro::ottone, {0, 0, -0.068}, {0.024, 0.034, 0.005}, 0.002, Ferro::ottone);
    o.blocco(Ferro::brunito, {0, 0, -0.100}, {0.031, 0.036, 0.0275}, 0.004);
    o.blocco(Ferro::acciaio, {-0.036, 0.018, -0.094}, {0.004, 0.026, 0.0045}, 0.0015);                 // la leva del freno
    o.tornito(Ferro::legno, {-0.040, 0.050, -0.094}, Y, {{0, 0.0060}, {0.004, 0.0100}, {0.016, 0.0105}, {0.021, 0.0060}}, 14);
    o.chi = ferma;
    }
    if (a_mano) {
    // --- il mirino speciale: due anelli in cima, un foro davanti all'occhio
    const V3 c{0.42, 0, za};
    o.tornito(Ferro::brunito, {0.410, 0, 0.070}, X, {{0, 0.0455}, {0.020, 0.0455}}, 28);
    o.cilindro(Ferro::brunito, {0.42, 0, 0.113}, {0.42, 0, za - R}, 0.0034, 10);
    o.toro(Ferro::brunito, c, Y, Z, R, 0.0026, 56), o.toro(Ferro::brunito, c, Y, Z, R * 0.5, 0.0018, 40);
    for (int g = 0; g < 8; ++g) {
        const V3 d = Y * std::cos(g * PI / 4) + Z * std::sin(g * PI / 4);
        o.cilindro(Ferro::brunito, c + d * (g % 2 ? R * 0.5 : 0.006), c + d * R, 0.0014, 6);
    }
    o.toro(Ferro::ottone, c, Y, Z, 0.0055, 0.0013, 16);
    o.blocco(Ferro::brunito, {-0.300, 0, 0.128}, {0.016, 0.010, 0.010}, 0.002);
    o.cilindro(Ferro::brunito, {-0.300, 0, 0.134}, {-0.300, 0, za - 0.0100}, 0.0021, 8);
    o.toro(Ferro::brunito, {-0.300, 0, za}, Y, Z, 0.0098, 0.0013, 20);
    }
    // --- ciò che si muove
    o.chi = grilletto;
    o.blocco(Ferro::acciaio, {-0.374, 0, 0.066}, {0.0045, 0.012, 0.017}, 0.002);
    o.blocco(Ferro::acciaio, {-0.374, 0, 0.040}, {0.0030, 0.005, 0.010}, 0.001);
    o.chi = coperchio;             // bombato, incernierato davanti: si alza per infilare il nastro e per l'olio
    m_.griglia(0, Mat::arma, 18, 1, [&](double u, double q) { const double g = PI * u; return V3{misto(-0.340, 0.010, q), 0.0425 * std::cos(g), 0.117 + 0.021 * std::sin(g)}; }, true), o.fine(Ferro::brunito), --o.pezzo;
    for (double x : {-0.340, 0.010}) {
        const int b = static_cast<int>(m_.v.size());
        for (int i = 0; i <= 18; ++i) m_.v.push_back({{x, 0.0425 * std::cos(PI * i / 18), 0.117 + 0.021 * std::sin(PI * i / 18)}, {x < -0.1 ? -1.0 : 1.0, 0, 0}});
        for (int i = 1; i < 18; ++i) m_.t.push_back({{b, b + i, b + i + 1}, 0, Mat::arma});
    }
    o.fine(Ferro::filo);
    o.cilindro(Ferro::acciaio, {0.012, 0.043, 0.119}, {0.012, -0.043, 0.119}, 0.0062, 14);
    o.tornito(Ferro::ottone, {-0.140, 0, 0.1375}, Z, {{0, 0.0110}, {0.004, 0.0110}, {0.0055, 0.0085}}, 6);              // il tappo dell'olio
    o.blocco(Ferro::acciaio, {-0.330, 0, 0.1400}, {0.0070, 0.0160, 0.0035}, 0.0015);                       // il gancio
    // il rovescio, che si vede solo a coperchio alzato: lamiera nuda e lucida d'olio, le due guide, la molla che tiene giù il nastro, i ribattini
    o.blocco(Ferro::lamiera, {-0.165, 0, 0.1182}, {0.170, 0.0395, 0.0010}, 0.0004);
    for (double y : {-0.030, 0.030}) o.blocco(Ferro::acciaio, {-0.165, y, 0.1140}, {0.150, 0.0030, 0.0036}, 0.0008);
    o.blocco(Ferro::acciaio, {-0.075, 0, 0.1145}, {0.052, 0.0095, 0.0016}, 0.0008), o.blocco(Ferro::acciaio, {-0.030, 0, 0.1120}, {0.0070, 0.0140, 0.0030}, 0.0010);
    o.blocco(Ferro::acciaio, {-0.235, 0, 0.1140}, {0.030, 0.0150, 0.0034}, 0.0012), o.blocco(Ferro::ottone, {-0.235, 0, 0.1098}, {0.014, 0.0070, 0.0012}, 0.0006);
    for (double x : {-0.322, -0.285, -0.150, -0.108}) for (double y : {-0.017, 0.017}) o.tornito(Ferro::acciaio, {x, y, 0.1172}, Z * -1.0, {{0, 0.0034}, {0.0012, 0.0030}, {0.0018, 0.0012}}, 8);
    o.chi = manovella;             // a destra: gira a ogni colpo
    o.tornito(Ferro::acciaio, {-0.215, -0.044, 0.052}, Y * -1.0, {{0, 0.0170}, {0.007, 0.0170}, {0.009, 0.0120}, {0.016, 0.0120}}, 18);
    o.blocco(Ferro::acciaio, {-0.215, -0.0555, 0.018}, {0.0075, 0.0040, 0.036}, 0.0020);
    o.tornito(Ferro::legno, {-0.215, -0.0590, -0.012}, Y * -1.0, {{0, 0.0070}, {0.003, 0.0105}, {0.018, 0.0125}, {0.030, 0.0105}, {0.034, 0.0060}}, 16);
    if (a_mano) {
    o.chi = scatola;               // il tamburo di lamiera col nastro arrotolato
    const V3 d{-0.060, -0.078, -0.016};
    o.tornito(Ferro::vernice, d, Y * -1.0, {{0, 0.0880}, {0.003, 0.0910}, {0.078, 0.0910}, {0.081, 0.0880}}, 40, false);
    for (double y : {0.0, 0.081}) o.tornito(Ferro::vernice, d - Y * y, Y * (y > 0 ? -1.0 : 1.0), {{-0.001, 0.0880}, {0.0, 0.0700}, {-0.002, 0.0670}, {-0.002, 0.0200}, {0.003, 0.0160}, {0.003, 0.0001}}, 40, false);
    for (double y : {0.012, 0.068}) o.tornito(Ferro::filo, d - Y * y, Y * -1.0, {{0, 0.0915}, {0.004, 0.0915}}, 40, false);
    o.toro(Ferro::cuoio, d + V3{-0.074, -0.040, 0.052}, Y, unita(V3{-0.82, 0, 0.57}), 0.030, 0.0050, 20, 0, PI);     // la maniglia di cuoio
    o.blocco(Ferro::vernice, {-0.060, -0.080, 0.071}, {0.044, 0.0150, 0.0060}, 0.002);
    }
}

// La Parabellum MG 14: la Maxim alleggerita e capovolta di chi volava per i tedeschi. Stessi pezzi mobili della Schwarzlose, agli stessi posti: coperchio, manovella a destra, tamburo col nastro.
// Che avesse calcio, impugnatura a pistola, manicotto traforato e nastro da 250 in tamburo è F (dossier 46); le misure sono S
void fai_parabellum(Modello& m_, double R) {
    Officina o{m_};
    const double za = PostoDietro::OCCHIO_Z;
    const V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
    o.blocco(Ferro::brunito, {-0.160, 0, 0.046}, {0.200, 0.029, 0.052}, 0.0035);
    o.blocco(Ferro::brunito, {0.030, 0, 0.060}, {0.016, 0.034, 0.048}, 0.004);
    o.blocco(Ferro::brunito, {-0.363, 0, 0.046}, {0.006, 0.031, 0.054}, 0.003);
    for (int l : {1, -1}) for (double z : {0.004, 0.088}) o.tornito(Ferro::acciaio, {-0.369, l * 0.023, z}, {-1, 0, 0}, {{0, 0.0050}, {0.0025, 0.0050}, {0.0035, 0.0036}}, 6);
    // --- manicotto sottile e traforato, rompifiamma corto
    o.tornito(Ferro::brunito, {0.044, 0, 0.065}, X, {{0, 0.0360}, {0.014, 0.0360}, {0.018, 0.0315}}, 28);
    o.tornito(Ferro::traforo, {0.060, 0, 0.065}, X, {{0, 0.0305}, {0.560, 0.0305}}, 30, false);
    o.tornito(Ferro::brunito, {0.618, 0, 0.065}, X, {{0, 0.0318}, {0.016, 0.0318}, {0.028, 0.0200}, {0.032, 0.0140}}, 26);
    o.tornito(Ferro::acciaio, {0.050, 0, 0.065}, X, {{0, 0.0150}, {0.570, 0.0120}}, 16, false);
    o.tornito(Ferro::brunito, {0.645, 0, 0.065}, X, {{0, 0.0110}, {0.030, 0.0110}, {0.075, 0.0215}, {0.076, 0.0180}}, 20, false);
    o.tornito(Ferro::nero, {0.680, 0, 0.065}, X, {{0, 0.0080}, {0.040, 0.0195}}, 16, false);
    // --- il nastro entra da destra, le tasche vuote escono a sinistra
    o.blocco(Ferro::brunito, {-0.060, -0.0400, 0.012}, {0.050, 0.0160, 0.017}, 0.0025), o.blocco(Ferro::nero, {-0.060, -0.0564, 0.012}, {0.042, 0.0004, 0.011}, 0.0002, Ferro::nero);
    o.blocco(Ferro::brunito, {-0.060, 0.0400, 0.004}, {0.050, 0.0160, 0.013}, 0.0025);
    // --- l'impugnatura a pistola col suo ponticello, e il calcio di noce
    o.blocco(Ferro::brunito, {-0.322, 0, -0.012}, {0.032, 0.0150, 0.008}, 0.002);
    o.tornito(Ferro::legno, {-0.326, 0, -0.016}, {-0.25, 0, -1}, {{0, 0.0145}, {0.010, 0.0165}, {0.040, 0.0170}, {0.075, 0.0165}, {0.092, 0.0180}, {0.098, 0.0140}, {0.100, 0.0060}}, 20);
    o.toro(Ferro::brunito, {-0.284, 0, -0.022}, X, Z * -1.0, 0.024, 0.0026, 22, 0, PI);
    o.tornito(Ferro::legno, {-0.368, 0, 0.044}, unita(V3{-1, 0, -0.18}), {{0, 0.0200}, {0.006, 0.0235}, {0.060, 0.0225}, {0.110, 0.0240}, {0.130, 0.0300}}, 22);
    o.blocco(Ferro::legno, {-0.548, 0, 0.000}, {0.056, 0.0190, 0.044}, 0.009, Ferro::legno), o.blocco(Ferro::brunito, {-0.606, 0, 0.000}, {0.0035, 0.0195, 0.046}, 0.001);
    // --- la forcella sul cerchio di legno
    o.blocco(Ferro::brunito, {0, 0, -0.018}, {0.020, 0.018, 0.010}, 0.002);
    o.chi = forcella;
    for (int l : {1, -1}) o.blocco(Ferro::brunito, {0, l * 0.0245, -0.030}, {0.014, 0.0042, 0.036}, 0.0018), o.tornito(Ferro::acciaio, {0, l * 0.029, 0}, Y * l, {{0, 0.0100}, {0.005, 0.0100}, {0.007, 0.007}}, 6);
    o.blocco(Ferro::brunito, {0, 0, -0.068}, {0.020, 0.030, 0.005}, 0.002), o.blocco(Ferro::brunito, {0, 0, -0.100}, {0.028, 0.032, 0.0275}, 0.004);
    o.tornito(Ferro::ottone, {-0.030, 0.0, -0.100}, X * -1.0, {{0, 0.0060}, {0.001, 0.0160}, {0.008, 0.0175}, {0.010, 0.0140}}, 9);
    o.chi = ferma;
    // --- il mirino: un anello solo col suo cerchietto, e la perla in fondo al manicotto
    const V3 c{0.42, 0, za};
    o.tornito(Ferro::brunito, {0.410, 0, 0.065}, X, {{0, 0.0335}, {0.020, 0.0335}}, 26);
    o.cilindro(Ferro::brunito, {0.42, 0, 0.096}, {0.42, 0, za - R}, 0.0030, 10);
    o.toro(Ferro::brunito, c, Y, Z, R, 0.0024, 56), o.toro(Ferro::brunito, c, Y, Z, R * 0.22, 0.0015, 28);
    for (int g = 0; g < 4; ++g) { const V3 d = Y * std::cos(PI / 4 + g * PI / 2) + Z * std::sin(PI / 4 + g * PI / 2); o.cilindro(Ferro::brunito, c + d * (R * 0.22), c + d * R, 0.0013, 6); }
    o.cilindro(Ferro::brunito, {-0.290, 0, 0.116}, {-0.290, 0, za - 0.0070}, 0.0020, 8), o.toro(Ferro::brunito, {-0.290, 0, za}, Y, Z, 0.0070, 0.0012, 18);
    // --- ciò che si muove
    o.chi = grilletto, o.blocco(Ferro::acciaio, {-0.288, 0, -0.028}, {0.0028, 0.0040, 0.0130}, 0.001);
    o.chi = coperchio;
    o.blocco(Ferro::brunito, {-0.165, 0, 0.1060}, {0.176, 0.0275, 0.0080}, 0.0035), o.blocco(Ferro::brunito, {-0.120, 0, 0.1160}, {0.085, 0.0140, 0.0030}, 0.002);
    o.cilindro(Ferro::acciaio, {0.012, 0.030, 0.110}, {0.012, -0.030, 0.110}, 0.0055, 12), o.blocco(Ferro::acciaio, {-0.334, 0, 0.1160}, {0.0060, 0.0130, 0.0032}, 0.0014);
    o.blocco(Ferro::lamiera, {-0.165, 0, 0.0978}, {0.168, 0.0255, 0.0008}, 0.0003), o.blocco(Ferro::acciaio, {-0.062, 0, 0.0950}, {0.048, 0.0090, 0.0020}, 0.0008);
    o.chi = manovella;
    o.tornito(Ferro::acciaio, {-0.215, -0.029, 0.052}, Y * -1.0, {{0, 0.0140}, {0.018, 0.0140}, {0.020, 0.0100}, {0.028, 0.0100}}, 18);
    o.blocco(Ferro::acciaio, {-0.215, -0.0555, 0.018}, {0.0065, 0.0038, 0.036}, 0.0018);
    o.tornito(Ferro::acciaio, {-0.215, -0.0590, -0.012}, Y * -1.0, {{0, 0.0050}, {0.010, 0.0060}, {0.016, 0.0105}, {0.026, 0.0110}, {0.032, 0.0060}}, 16);
    o.chi = scatola;               // il tamburo: quattro razze e la maniglia di cuoio
    const V3 d{-0.060, -0.078, -0.016};
    o.tornito(Ferro::vernice, d, Y * -1.0, {{0, 0.0880}, {0.003, 0.0910}, {0.078, 0.0910}, {0.081, 0.0880}}, 40, false);
    for (double y : {0.0, 0.081}) o.tornito(Ferro::vernice, d - Y * y, Y * (y > 0 ? -1.0 : 1.0), {{-0.001, 0.0880}, {0.0, 0.0720}, {-0.004, 0.0690}, {-0.004, 0.0180}, {0.004, 0.0150}, {0.004, 0.0001}}, 40, false);
    for (double y : {0.012, 0.068}) o.tornito(Ferro::filo, d - Y * y, Y * -1.0, {{0, 0.0915}, {0.004, 0.0915}}, 40, false);
    for (int g = 0; g < 4; ++g) { const V3 r = X * std::cos(PI / 4 + g * PI / 2) + Z * std::sin(PI / 4 + g * PI / 2); o.cilindro(Ferro::filo, d - Y * 0.080 + r * 0.016, d - Y * 0.080 + r * 0.080, 0.0032, 6); }
    o.toro(Ferro::cuoio, d + V3{-0.074, -0.040, 0.052}, Y, unita(V3{-0.82, 0, 0.57}), 0.030, 0.0050, 20, 0, PI);
}

}  // namespace kots::officina

namespace kots {

void PostoDietro::costruisci() { revelli_ ? officina::fai_revelli(m_, mirino_raggio(), true) : parabellum_ ? officina::fai_parabellum(m_, mirino_raggio()) : officina::fai_schwarzlose(m_, mirino_raggio(), true), void(); costruisci_moschetto(); }

Occhio PostoDietro::occhio(const Velivolo& v, const Arma& m, double gg, double ga, double tx, double ty) const {
    const V3 ax = m.asse(), lato{-std::sin(m.giro), std::cos(m.giro), 0}, su = vett(ax, lato);
    // il corpo segue i g, la testa trema col motore e con l'arma
    const double trema = 0.3 + 3 * v.batte(), botta = m.attesa > 0 ? 1.0 : 0.0;
    const V3 scossa{0, 0.0015 * std::sin(v.tempo * 71) * trema + botta * 0.0010 * std::sin(v.tempo * 173), 0.0018 * std::sin(v.tempo * 83) * trema - 0.006 * std::clamp(v.carico - 1, -2.0, 4.0) + botta * 0.0012 * std::sin(v.tempo * 149)};
    Occhio h;
    const Moschetto* f = v.imbracciato(m.posto);
    const double su_ = f ? liscio(0.0, 1.0, f->presa) : 0.0;
    // chi mira in alto si accuccia: la testa passa dentro il cerchio, non attraverso, e per farlo si avvicina all'arma
    const double c = std::cos(m.alzo), s = std::sin(m.alzo), z = 0.100 + OCCHIO_X * s + OCCHIO_Z * c, dentro = std::min(-OCCHIO_X, (m.raggio + 0.29 - OCCHIO_Z * s) / std::max(0.2, c));
    const double x = OCCHIO_X + (-OCCHIO_X - dentro) * (1 - liscio(0.03, 0.17, z));
    h.pos = v.in_mondo(m.culla() + ax * (x + scossa.x) + lato * scossa.y + su * (OCCHIO_Z + scossa.z) - V3{0, 0, m.posto == 1 ? 0.55 * (1 - v.ritto) : 0.0});      // a prua, finché non è in piedi, guarda da seduto
    h.f = 520, h.cy = 208;
    if (f) {                           // si raddrizza, e porta il viso al calcio
        const V3 fl{-std::sin(f->giro), std::cos(f->giro), 0}, fs = vett(f->asse(), fl);
        const double rinc = f->attesa > 0 ? std::exp(-11 * (Moschetto::CICLO - f->attesa)) : 0.0;
        const V3 q = v.in_mondo(f->occhio() - f->asse() * (0.020 * rinc + 0.150 * f->stacca()) + fs * (0.030 * f->stacca()) + fl * (0.0015 * std::sin(v.tempo * 71) * trema) + fs * (0.0018 * std::sin(v.tempo * 83) * trema - 0.006 * std::clamp(v.carico - 1, -2.0, 4.0)));
        h.pos = h.pos + (q - h.pos) * su_, h.f = 520, h.cy = 208;
        h.q = v.q * Quat::asse({0, 0, 1}, f->giro + gg + tx) * Quat::asse({0, 1, 0}, -(f->alzo + ga + ty + 0.030 * rinc));
        return h;
    }
    h.q = v.q * Quat::asse({0, 0, 1}, m.giro + gg + tx) * Quat::asse({0, 1, 0}, -(m.alzo + ga + ty));
    return h;
}

void PostoDietro::disegna(Pittore& p, const Velivolo& v, const Arma& m) {
    const auto& u = v.uomo(m.posto);
    const double dt = visto_ < 0 || v.tempo < visto_ || v.tempo > visto_ + 0.5 ? 1e3 : v.tempo - visto_;
    visto_ = v.tempo;
    const Moschetto* f = v.imbracciato(m.posto);
    if (!v.parti[S(m.parte)].attiva) { if (f) disegna_moschetto(p, v, *f, dt); return; }
    const Quat q = Quat::asse({0, 0, 1}, m.giro) * Quat::asse({0, 1, 0}, -m.alzo);
    const bool spara = m.attesa > 0 && v.preme(m), sveglio = u.presente && u.vivo && u.coscienza > 0.25, libera = m.inceppata && m.mani > 0, cambia = !m.inceppata && m.mani > 0 && m.dentro <= 0;
    const double giro_colpo = spara ? std::clamp(1 - m.attesa * m.ritmo / 60, 0.0, 1.0) : 0.0, indietro = std::sin(PI * std::min(1.0, giro_colpo * 1.5));
    const double tutto = m.caricatore > 150 ? 9.0 : 4.0, k = cambia ? std::clamp(1 - m.mani / tutto, 0.0, 1.0) : 0.0, tira = libera ? 0.5 - 0.5 * std::cos(v.tempo * 9.5) : 0.0;
    const V3 vento = q.inversa(v.q.inversa(v.vel * -1.0));        // l'aria, negli assi dell'arma
    // --- dove vanno le mani: tutto negli assi dell'arma
    std::array<Presa, 2> dove;
    for (int l = 0; l < 2; ++l) {
        const double s = l == 0 ? 1 : -1;
        Presa& g = dove[S(l)];
        if (revelli_) g = {{-0.367, s * 0.050, 0.052}, {0, -s * 0.05, 1}, {0.50, -s * 0.86, 0}, 0.0165, 1, 1, 0};
        else if (parabellum_) {        // la destra sull'impugnatura, la sinistra a cavallo del calcio, che tiene l'arma alla spalla
            if (l == 0) g = {{-0.470, 0.004, 0.026}, {1, 0, 0.18}, {0.15, -1, -0.35}, 0.0240, 1, 1, 0};
            else g = {{-0.334, -0.002, -0.052}, {0.25, 0, 1}, {0.60, 0.80, 0}, 0.0170, 1, 1, 0};
        }
        else g = {{-0.388, s * 0.104, 0.033}, {0.10, -s, 0.06}, {1, 0, -0.25}, 0.0165, 1, 1, 0};
        const bool regge = sveglio && (m.posto != 1 || v.ritto > 0.8) && u.braccio[S(l)] * u.mano[S(l)] > 0.3;
        if (!regge) g = {{-0.40, s * 0.17, -0.34}, {0.25, -s, 0.10}, {1, -s * 0.2, -0.15}, 0.020, 0.30, 0, 1};    // chi è ferito la lascia andare
    }
    double otturato = spara ? indietro : 0.0, gira = spara ? 1.35 * indietro : 0.0, alzato = 0;
    V3 sposta;                          // la scatola, rispetto a dove sta quando è piena
    bool c_e = true;
    int pieni = std::max(0, m.dentro);
    bool lingua = true;                 // il nastro fra il tamburo e l'arma
    if (revelli_) {
        sposta.y = -0.0125 * std::min(10, (std::max(0, m.caricatore - m.dentro)) / 5);
        const V3 pomo{-0.216 - 0.062 * otturato, -0.034, 0.129};
        if (libera) otturato = tira, dove[1] = {{-0.216 - 0.062 * tira, -0.030, 0.129}, {0, 1, 0.1}, {1, 0, -0.5}, 0.0085, 0.9, 0, 2};
        if (cambia) {                  // la vuota cade da sola a destra; la sinistra scende, torna con la piena, la infila; la destra arma
            const double t = k * tutto;
            const V3 giu{-0.42, 0.36, -0.40}, davanti{-0.050, 0.265, 0.030}, dentro_{-0.050, 0.128, 0.030};
            if (k < 0.34) sposta = V3{0, -0.125 - 0.35 * t, -4.6 * t * t} + unita(vento) * (5.0 * t * t), c_e = t < 0.7, pieni = 0;
            if (k > 0.04 && k < 0.82) {
                const V3 a = k < 0.34 ? dove[0].p + (giu - dove[0].p) * passo(k, 0.04, 0.26) : k < 0.62 ? giu + (davanti - giu) * passo(k, 0.34, 0.60) : davanti + (dentro_ - davanti) * passo(k, 0.64, 0.78);
                dove[0] = {a, {0.15, 0.1, 1}, {0.55, -1, 0}, 0.026, 0.45, 0, 3};
            }
            if (k >= 0.34) pieni = m.caricatore;
            if (k > 0.80 && k < 0.95) otturato = passo(k, 0.83, 0.89) * (1 - passo(k, 0.90, 0.925)), dove[1] = {{-0.216 - 0.062 * otturato, -0.030, 0.129}, {0, 1, 0.1}, {1, 0, -0.5}, 0.0085, 0.9, 0, 2};
            else if (k >= 0.95) dove[1].dove = 0;
        }
        (void)pomo;
    } else {
        const V3 leva{-0.215, -0.076, 0.052};
        auto a_manovella = [&](double g) { return leva + V3{-0.064 * std::sin(g), 0, -0.064 * std::cos(g)}; };
        if (libera) gira = 1.5 * tira, dove[1] = {a_manovella(gira), {0, 1, 0.1}, {1, 0, -0.3}, 0.0120, 0.95, 0, 2};
        if (cambia) {
            const V3 maniglia{-0.150, -0.118, 0.052}, via{-0.34, -0.42, -0.42};
            alzato = passo(k, 0.05, 0.13) * (1 - passo(k, 0.63, 0.70));
            c_e = k < 0.23 || k > 0.32, pieni = k > 0.32 ? m.caricatore : 0, lingua = k > 0.50;
            if ((k > 0.02 && k < 0.095) || (k > 0.635 && k < 0.72)) {                                     // il coperchio
                const double g = std::min(0.55, 1.15 * alzato);        // gli dà la spinta e lo lascia: l'ultimo tratto lo fa da solo, contro il suo fermo
                dove[0] = {V3{0.012, 0.030, 0.119} + V3{-0.345 * std::cos(g) - 0.018 * std::sin(g), 0, 0.345 * std::sin(g) + 0.018 * std::cos(g)}, {-0.2, -1, 0}, {1, 0, -0.2}, 0.012, 0.75, 0, 2};
            } else if (k >= 0.44 && k <= 0.60) dove[0] = {{-0.080, 0.075 + 0.10 * passo(k, 0.52, 0.59), 0.020 - 0.02 * passo(k, 0.52, 0.59)}, {0.3, 0.2, 1}, {0.3, -1, 0}, 0.010, 0.85, 0, 3};       // tira la lingua del nastro
            if (k > 0.08 && k < 0.48) {
                const double t = k < 0.32 ? passo(k, 0.16, 0.26) : 1 - passo(k, 0.32, 0.43);
                dove[1] = {maniglia + (via - maniglia) * t, {0, 1, 0.15}, {0.8, 0, -0.6}, 0.0090, 1, 0, 3}, sposta = (via - maniglia) * t;
            } else if (k > 0.70 && k < 0.95) gira = 1.5 * (0.5 - 0.5 * std::cos(2 * PI * 2 * std::clamp((k - 0.74) / 0.18, 0.0, 1.0))), dove[1] = {a_manovella(gira), {0, 1, 0.1}, {1, 0, -0.3}, 0.0120, 0.95, 0, 2};
        }
    }
    // la mano non salta: ci arriva, e per strada si apre
    for (int l = 0; l < 2 && !f; ++l) {
        Presa &a = ora_[S(l)], &g = dove[S(l)];
        const double e = 1 - std::exp(-dt * (g.dove == 3 ? 22 : 13)), lontana = norma(g.p - a.p);
        const V3 p1 = a.p + (g.p - a.p) * e, s1 = unita(unita(a.asse) + (unita(g.asse) - unita(a.asse)) * e + V3{1e-3, 0, 0}), v1 = unita(unita(a.avanti) + (unita(g.avanti) - unita(a.avanti)) * e + V3{0, 1e-3, 0});
        const double r1 = misto(a.r, g.r, e), c1 = g.chiusa * (1 - 0.7 * std::clamp((lontana - 0.015) / 0.10, 0.0, 1.0));
        a = g, a.p = p1, a.asse = s1, a.avanti = v1, a.r = r1, a.chiusa = c1;
    }
    if (cambia && revelli_ && k >= 0.34 && k < 0.80) sposta = ora_[0].p - V3{-0.050, 0.128, 0.030};       // finché la tiene, la scatola va con la mano
    if (cambia && !revelli_ && ((k > 0.14 && k < 0.24) || (k > 0.32 && k < 0.44))) sposta = ora_[1].p - V3{-0.150, -0.118, 0.052};
    // --- posa
    static thread_local std::vector<Vertice> can, pos;
    static thread_local std::vector<Triangolo> t;
    Modello vivo;
    Officina o{vivo};
    o.pezzo = 200;
    const V3 X{1, 0, 0}, Y{0, 1, 0};
    if (!revelli_) {
        // il nastro: le cartucce salgono dal tamburo e spariscono nell'arma; di qua escono le tasche vuote, e l'aria se le porta
        const double corre = spara ? giro_colpo : 0.0;
        const V3 a = V3{-0.060, -0.095, 0.070} + sposta, b{-0.060, -0.060, 0.012}, alto{-0.060, -0.088, 0.045};
        if (lingua && pieni > 0 && c_e) {
            auto via = [&](double s) { return a * ((1 - s) * (1 - s)) + alto * (2 * s * (1 - s)) + b * (s * s); };
            vivo.griglia(0, Mat::arma, 1, 10, [&](double e, double s) { return via(s) + X * misto(-0.020, 0.012, e); }), o.fine(Ferro::tela);
            for (int i = 0; i < std::min(6, pieni); ++i) {
                const double s = 1 - (i + 1 - corre) / 6.0;
                if (s < 0) break;
                const V3 c = via(s);
                o.tornito(Ferro::ottone, c + X * -0.036, X, {{0, 0.0062}, {0.0015, 0.0062}, {0.002, 0.0055}, {0.044, 0.0053}, {0.050, 0.0042}}, 10);
                o.tornito(Ferro::acciaio, c + X * 0.014, X, {{0, 0.0040}, {0.016, 0.0038}, {0.024, 0.0022}, {0.026, 0.0003}}, 8, false);
            }
        }
        const int usati = cambia ? 0 : m.caricatore - m.dentro;
        if (usati > 0) {
            const double L = std::min(0.42, usati * 0.0125);
            const V3 g = q.inversa({0, 0, -1}), w = unita(vento);
            const int n = 16;
            std::array<V3, 17> z{};
            z[0] = {-0.060, 0.058, 0.004};
            for (int i = 1; i <= n; ++i) {
                const double s = static_cast<double>(i) / n;
                z[S(i)] = z[S(i - 1)] + unita(Y * std::max(0.0, 0.7 - 3 * s) + g * 0.75 + w * (0.55 + 0.5 * s) + Y * (0.35 * s * std::sin(v.tempo * 23 - 7 * s)) + g * (0.30 * s * std::sin(v.tempo * 31 - 9 * s))) * (L / n);
            }
            vivo.griglia(0, Mat::arma, 1, n, [&](double e, double s) {
                const double g_ = s * n;
                const int i = std::min(n - 1, static_cast<int>(g_));
                return z[S(i)] + (z[S(i + 1)] - z[S(i)]) * (g_ - i) + X * misto(-0.020, 0.012, e);
            }), o.fine(Ferro::tela);
        }
    }
    if (m.inceppata) o.tornito(Ferro::ottone, revelli_ ? V3{-0.150, 0.004, 0.118} : V3{-0.20, 0.046, 0.066}, revelli_ ? unita(V3{0.4, 0.2, 1}) : unita(V3{0.3, 1, 0.5}), {{0, 0.0058}, {0.040, 0.0052}, {0.046, 0.0038}}, 10);   // il bossolo di traverso
    can = m_.v, pos = m_.v, t.clear(), t.reserve(m_.t.size() + vivo.t.size());
    const Quat giu = Quat::asse({0, 1, 0}, m.alzo);               // la forcella non si alza con l'arma
    static thread_local std::vector<char> fatto;
    fatto.assign(pos.size(), 0);
    const Quat qc = Quat::asse(Y, 1.15 * alzato), qm = Quat::asse(Y, gira);
    const double preme = spara || (v.preme(m) && m.mani <= 0) ? 1.0 : 0.0;
    for (const auto& x : m_.t) {
        if (x.chi == scatola && !c_e) continue;
        t.push_back(x);
        if (x.chi == ferma) continue;
        for (int i : x.v) {
            if (fatto[S(i)]) continue;
            fatto[S(i)] = 1;
            Vertice& a = pos[S(i)];
            auto gira_ = [&](V3 perno, const Quat& r) { a.p = perno + r.ruota(a.p - perno), a.n = r.ruota(a.n); };
            switch (x.chi) {
                case forcella: gira_({}, giu); break;
                case otturatore: a.p.x -= 0.062 * otturato; break;
                case scatola: a.p += sposta; break;
                case coperchio: gira_({revelli_ ? 0.034 : 0.012, 0, revelli_ ? 0.106 : 0.119}, qc); break;
                case grilletto: a.p.x += (revelli_ ? 0.0045 : 0.0035) * preme; break;
                case manovella: gira_({-0.215, 0, 0.052}, qm); break;
                default: break;
            }
        }
    }
    const int base = static_cast<int>(can.size());
    can.insert(can.end(), vivo.v.begin(), vivo.v.end()), pos.insert(pos.end(), vivo.v.begin(), vivo.v.end());
    for (Triangolo x : vivo.t) {
        for (int& i : x.v) i += base;
        t.push_back(x);
    }
    const double rincula = spara ? 0.0035 * indietro : 0.0;
    const Telaio te{v.q * q, v.in_mondo(m.culla() - m.asse() * rincula), {}};
    p.ferro_vicino(te, 0.95, can, pos, t, {revelli_, pieni, m.calore});
    // --- la vampa alla bocca, una su tre: il rompifiamma ne lascia vedere poca
    if (spara && giro_colpo < 0.30) {
        const Occhio& h = p.occhio();
        double x, y, z;
        const auto seme = static_cast<std::uint32_t>(m.colpi);
        if (h.proietta(te.mondo({revelli_ ? 0.735 : parabellum_ ? 0.725 : 0.585, 0, revelli_ ? 0.065 : 0.070}), x, y, z)) {
            const double r = h.f / z * (revelli_ ? 0.035 : parabellum_ ? 0.042 : 0.060) * (0.7 + 0.6 * grana(m.colpi, 1, 71));
            Tela& tela = p.tela();
            for (int j = static_cast<int>(-r * 1.6); j <= r * 1.6; ++j)
                for (int i = static_cast<int>(-r * 1.6); i <= r * 1.6; ++i) {
                    const int a = static_cast<int>(x) + i, b = static_cast<int>(y) + j;
                    if (a < 0 || b < 0 || a >= tela.larghezza() || b >= tela.altezza() || static_cast<double>(p.prof(a, b)) < z - 0.01) continue;
                    const double g = std::atan2(j, i), d = std::hypot(i, j) / (r * (0.55 + 0.75 * std::pow(std::abs(std::sin(2.5 * g + seme % 7)), 3.0)));
                    if (d > 1 || retino(a, b) < d * d - 0.25) continue;
                    tela.pixel(a, b, d < 0.55 ? VAMPA.in(static_cast<int>(3.9 * (1 - d))) : FUOCO.in(static_cast<int>(11 - 8 * (d - 0.5))));
                }
        }
    }
    // --- le mani
    if (f) return disegna_moschetto(p, v, *f, dt);
    if (!u.presente) return;
    const Occhio& h = p.occhio();
    std::array<Presa, 2> viste = ora_;
    for (auto& g : viste) g.p = h.q.inversa(te.mondo(g.p) - h.pos), g.asse = h.q.inversa(te.q.ruota(g.asse)), g.avanti = h.q.inversa(te.q.ruota(g.avanti));
    corpo_.disegna(p, v, u, m.posto, viste, preme);
}

void Pittore::ferro_vicino(const Telaio& k, double raggio, const std::vector<Vertice>& can, const std::vector<Vertice>& pos, const std::vector<Triangolo>& t, const ArmaInMano& a) {
    static thread_local std::vector<bool> usati;
    usati.assign(pos.size(), true);
    Lavoro l;
    l.k = k, l.raggio = raggio, l.can = &can, l.pos = &pos, l.t = &t, l.usati = &usati, l.fine = true, l.lato = 384, l.sbieco = 0.0075;
    const Vite* const viti = a.revelli ? VITI_R : VITI_S;
    const int quante = a.revelli ? static_cast<int>(std::size(VITI_R)) : static_cast<int>(std::size(VITI_S));
    const double rosso = std::clamp((a.calda - 0.9) / 1.2, 0.0, 1.0);
    auto buco = [&](const Triangolo& x, V3 P) {
        const auto f = static_cast<Ferro>(x.stoffa);
        if (f == Ferro::traforo) {     // file di fori sfalsate
            const double g = std::atan2(P.y, P.z - 0.065) / (2 * PI) * 10, r = (P.x - 0.098) / 0.030;
            const int fila = static_cast<int>(std::floor(r));
            if (fila < 0 || fila > 14) return false;
            const double e = g + (fila & 1 ? 0.5 : 0.0), dg = (e - std::floor(e) - 0.5) * 0.02105, dx = (r - fila - 0.5) * 0.030;
            return std::hypot(dg, dx) < 0.0078;
        }
        if (f == Ferro::persiane) {    // la Vickers: quattro ordini di finestre lunghe attorno al manicotto
            const double g = std::atan2(P.y, P.z) / (2 * PI) * 9, r = (P.x + 0.040) / 0.123;
            const int fila = static_cast<int>(std::floor(r));
            if (fila < 0 || fila > 3) return false;
            const double e = g + 0.5, dg = std::abs(e - std::floor(e) - 0.5) * 0.02779, dx = std::max(0.0, std::abs(r - fila - 0.5) * 0.123 - 0.045);
            return std::hypot(dg, dx) < 0.0060;
        }
        if (f == Ferro::feritoie) {    // tre ordini di tagli lunghi
            const double g = std::atan2(P.y, P.z - 0.070) / (2 * PI) * 9, r = (P.x - 0.075) / 0.122;
            const int fila = static_cast<int>(std::floor(r));
            if (fila < 0 || fila > 2) return false;
            const double e = g + (fila & 1 ? 0.5 : 0.0), dg = std::abs(e - std::floor(e) - 0.5) * 0.02967, dx = std::max(0.0, std::abs(r - fila - 0.5) * 0.122 - 0.046);
            return std::hypot(dg, dx) < 0.0062;
        }
        return false;
    };
    stendi(l, [](const Triangolo&) { return true; }, [](const Triangolo& x) { return static_cast<Ferro>(x.stoffa) != Ferro::fondelli; },
        [&](const Triangolo& x, V3 P, V3& N, V3, V3 vista, double mpp, int, int, Tinta& c) {
            const auto f = static_cast<Ferro>(x.stoffa);
            if (buco(x, P)) return c.buco = true, false;
            if (c.chiede) return true;
            const V3 n0 = can[S(x.v[0])].n;
            const double g1 = grana(static_cast<int>(P.x * 900), static_cast<int>((P.y + 1.3 * P.z) * 900), 611) - 0.5, nube = trama(P.x * 14 + 3, P.z * 14 + P.y * 11, 613) - 0.5;
            auto ferro = [&](double alb, double lucido, double punta) { c.r = METALLO, c.alb = alb + 0.10 * nube + 0.03 * g1, c.lucido = lucido, c.punta = punta; };
            switch (f) {
                case Ferro::brunito: {
                    ferro(-0.36, std::abs(n0.x) > 0.9 ? 0.30 : 0.50, 16);
                    // dove la mano e il vento passano sempre la brunitura se ne va
                    if (nube > 0.17) c.alb += 1.2 * (nube - 0.17), c.lucido = 0.65;
                    if (a.vickers && std::abs(n0.z) > 0.5 && x.chi == ferma && P.z > 0.060 && P.x > -0.250 && P.x < -0.105) {      // inciso sul coperchio: il monogramma del costruttore e il numero
                        const double dy = std::abs(P.y), rigo = std::remainder(P.x + 0.200, 0.016);
                        if (P.x < -0.150 && dy < 0.012 && std::abs(rigo) < 0.0038 && grana(static_cast<int>((P.y + 1) * 420), static_cast<int>((P.x + 1) * 63), 641) > 0.45) c.alb += 0.20;
                    }
                    if (!a.vickers && std::abs(n0.y) > 0.8 && x.chi == ferma) {
                        for (int i = 0; i < quante; ++i) {
                            const double dx = P.x - viti[i].x, dz = P.z - viti[i].z, d = std::hypot(dx, dz);
                            if (d > viti[i].r * 1.25) continue;
                            if (d > viti[i].r) c.alb = -0.42;
                            else c.alb = std::abs(dx * std::cos(i * 1.9) + dz * std::sin(i * 1.9)) < std::max(0.0009, 0.5 * mpp) ? -0.42 : -0.06 - 20 * (dz * -1 + dx) * 0.4, c.lucido = 0.9;
                            return true;
                        }
                        if (a.revelli && P.x < -0.095 && P.x > -0.300) {   // gli alleggerimenti fresati nel fianco
                            const double e = std::remainder(P.x + 0.135, 0.062), d = std::hypot(std::max(0.0, std::abs(e) - 0.012), P.z - 0.052) / 0.016;
                            if (d < 1) c.alb = -0.33 + (P.z < 0.052 && d > 0.8 ? 0.20 : 0.0), c.lucido = 0.2;
                            else if (d < 1.14) c.alb += P.z > 0.052 ? 0.02 : 0.12;
                        }
                        if (!a.revelli && std::abs(P.x + 0.13) < 0.052 && std::abs(P.z - 0.066) < 0.015) {    // la targhetta con lo stemma e il numero
                            c.r = OCRA, c.alb = -0.10 + 0.06 * nube, c.lucido = 0.7;
                            if (std::max(std::abs(P.x + 0.13) / 0.052, std::abs(P.z - 0.066) / 0.015) > 0.92) c.alb = -0.32;
                            else if (std::abs(std::remainder(P.z - 0.066, 0.0085)) < 0.0018 && grana(static_cast<int>(P.x * 420), static_cast<int>(P.z * 118), 617) > 0.42) c.alb = -0.38;
                        }
                    }
                    break;
                }
                case Ferro::filo: ferro(-0.10, 0.95, 14); break;
                case Ferro::acciaio: ferro(-0.03 - (std::abs(std::remainder(P.x, 0.021)) < 0.0007 ? 0.06 : 0.0), 1.0, 20); break;
                case Ferro::traforo: case Ferro::feritoie: case Ferro::persiane: {
                    ferro(-0.32, 0.75, 18);
                    if (punto(N, vista) < 0) c.scala = 0.40;               // l'altra parete, vista da dentro i fori
                    V3 qui = P;
                    qui.z += 1.8 * mpp;
                    if (buco(x, qui)) c.alb += 0.14;                       // il labbro del foro
                    break;
                }
                case Ferro::alette: ferro(-0.16 + 0.22 * std::sin(P.x * 2 * PI / 0.0085), 0.35, 12); c.scala = 0.72; if (rosso > 0) c.r = FUOCO, c.brace = 0.10 + 0.30 * rosso; break;
                case Ferro::legno: {
                    c.r = LEGNO, c.alb = -0.03 + 0.24 * (trama(P.x * 30 + P.y * 26, P.z * 8 + P.y * 40, 619) - 0.5) + 0.04 * g1, c.lucido = 0.5, c.punta = 16;
                    const double s = std::abs(P.z - 0.055) / 0.05;         // unto dove si stringe
                    if (a.revelli) c.alb -= 0.10 * (1 - std::min(1.0, s * s));
                    break;
                }
                case Ferro::calcio: {          // noce unta: la vena corre lungo il fusto
                    const double vena = trama(P.x * 7, P.z * 95 + P.y * 60, 643), macchia = trama(P.x * 4 + 2, P.z * 14 + P.y * 9, 645);
                    c.r = LEGNO, c.alb = -0.34 + 0.24 * (vena - 0.5) + 0.12 * (macchia - 0.5) + 0.03 * g1, c.lucido = 0.45, c.punta = 18;
                    if (trama(P.x * 55, P.z * 130 + P.y * 80, 647) > 0.80) c.alb -= 0.12;        // i pori, e qualche botta
                    break;
                }
                case Ferro::ottone: c.r = OCRA, c.alb = -0.03 + 0.10 * nube, c.lucido = 1.0, c.punta = 18; break;
                case Ferro::lamiera: {
                    c.r = GRIGIOVERDE, c.alb = -0.08 + 0.10 * nube + 0.03 * g1, c.lucido = 0.45, c.punta = 14;
                    if (std::abs(n0.z) > 0.8 || std::abs(n0.x) > 0.8) {    // le nervature degli scomparti
                        const double e = std::abs(std::remainder(P.y - 0.00625, 0.0125));
                        if (e < 0.0011) c.alb -= 0.16; else if (e < 0.0024) c.alb += 0.08;
                    }
                    if (nube > 0.22) c.r = METALLO, c.alb = -0.05, c.lucido = 0.8;
                    break;
                }
                case Ferro::fondelli: {
                    // dieci scomparti da cinque: quello di destra si vuota per primo, dall'alto. Chi guarda conta
                    const double u = (P.y + 0.00625) / 0.0125, w = (0.0650 - P.z) / 0.0117;
                    const int col = std::clamp(static_cast<int>(std::floor(u)), 0, 9), riga = static_cast<int>(std::floor(w));
                    const double d = std::hypot((u - col - 0.5) * 0.0125, (w - riga - 0.5) * 0.0117);
                    c.r = METALLO, c.alb = -0.34, c.lucido = 0.1;
                    if (std::abs(u - std::round(u)) * 0.0125 < 0.0010) c.r = GRIGIOVERDE, c.alb = 0.02, c.lucido = 0.4;
                    else if (riga >= 0 && riga < 5 && d < 0.0056) {
                        if (col * 5 + riga >= 50 - a.pieni) c.r = OCRA, c.alb = d < 0.0017 ? 0.16 : d < 0.0024 ? -0.24 : d > 0.0049 ? -0.14 : 0.03, c.lucido = 1.0, c.punta = 14;
                        else c.r = NERO, c.alb = -0.30, c.lucido = 0;
                    }
                    break;
                }
                case Ferro::tela: c.r = OCRA, c.alb = 0.02 + ((static_cast<int>((P.x + 1) * 700) + static_cast<int>((P.z + P.y + 2) * 700)) % 2 ? 0.03 : -0.03) + 0.10 * nube, c.passa = 0.25; if (std::abs(std::remainder(P.z + P.y, 0.0125)) < 0.0012) c.alb -= 0.18; break;
                case Ferro::rame: c.r = CUOIO, c.alb = 0.10 + 0.10 * nube, c.lucido = 1.0, c.punta = 18; break;
                case Ferro::punta_rossa: c.r = ROSSO, c.alb = -0.02, c.lucido = 0.6, c.punta = 16; break;
                case Ferro::piombo: c.r = METALLO, c.alb = 0.0, c.lucido = 0.6; break;
                case Ferro::cuoio: c.r = CUOIO, c.alb = -0.04 + 0.12 * nube, c.lucido = 0.35; break;
                case Ferro::nero: c.r = NERO, c.alb = -0.30; break;
                case Ferro::assi: {            // il pavimento: assi d'abete, consumate dagli scarponi
                    const double e = std::remainder(P.y - 0.031, 0.094), fibra = trama(P.x * 9 + std::floor((P.y - 0.031) / 0.094 + 0.5) * 3.7, P.y * 85, 621);
                    c.r = LEGNO, c.alb = -0.13 + 0.26 * (fibra - 0.5) + 0.03 * g1, c.lucido = 0.15;
                    if (std::abs(e) > 0.0455) c.alb = -0.44;                       // la fessura fra un'asse e l'altra
                    if (const double u = trama(P.x * 5 + 9, P.y * 5, 623); u > 0.60) c.alb += 0.30 * (u - 0.60);       // consumato
                    if (trama(P.x * 3 + 4, P.y * 4 + 7, 627) > 0.66) c.alb -= 0.09;    // olio
                    if (const double dx = std::remainder(P.x - 0.11, 0.24), dy = std::abs(e) - 0.031; std::hypot(dx, dy) < 0.0038) c.r = METALLO, c.alb = -0.16, c.lucido = 0.8;
                    break;
                }
                case Ferro::feltro: c.r = GRIGIOVERDE, c.alb = -0.22 + 0.16 * (trama(P.x * 260, P.y * 260 + P.z * 200, 629) - 0.5); break;
                case Ferro::lino: {            // la tela dei fianchi vista da dentro: la luce ci passa attraverso, e si vede la trama
                    const double tr = trama(P.x * 700, P.z * 90, 633) + trama(P.x * 90, P.z * 700, 635) - 1;
                    c.r = TELA, c.alb = -0.10 + 0.10 * tr + 0.10 * (trama(P.x * 6, P.z * 6, 637) - 0.5), c.lucido = 0.05, c.passa = 0.42;
                    if (const double u = trama(P.x * 9 + 3, P.z * 7, 639); u > 0.70) c.alb -= 0.5 * (u - 0.70);     // la vernice che ha passato
                    break;
                }
                case Ferro::foglia: {          // la fascia graduata: ottone, una tacca al centimetro, una lunga ogni cinque
                    c.r = OCRA, c.alb = 0.04 + 0.08 * nube, c.lucido = 0.8, c.punta = 16;
                    const double lungo = std::abs(std::remainder(P.y, 0.05));
                    if (std::abs(std::remainder(P.y, 0.01)) < std::max(0.0005, 0.45 * mpp)) c.alb = lungo < 0.002 ? -0.44 : -0.22;
                    break;
                }
                case Ferro::vernice: c.r = GRIGIOAZZURRO, c.alb = -0.14 + 0.10 * nube + 0.03 * g1, c.lucido = 0.5, c.punta = 14; if (nube > 0.20) c.r = METALLO, c.alb = -0.10, c.lucido = 0.8; break;
            }
            return true;
        },
        [&](const Triangolo& x) { return static_cast<Ferro>(x.stoffa) == Ferro::traforo || static_cast<Ferro>(x.stoffa) == Ferro::feritoie || static_cast<Ferro>(x.stoffa) == Ferro::persiane; });
}

}  // namespace kots
