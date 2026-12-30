// Il Nieuport 27 numero 19750 del sergente Marziale Cerutti, 79ª Squadriglia, 1918 (sta dentro pittore.cpp): mimetica francese a grandi macchie, cofano verde scuro, «MIR» bianco coi piedini, la carta bianca con l'asso di bastoni,
// la coda verde, bianca e rossa col numero sul bianco [F: fotografia e profilo a colori, dossier 57; dove cadono le macchie sull'ala e i colori del bastone sono S]
namespace {
bool segmento(double u, double v, double x0, double y0, double x1, double y1, double largo) {      // un'asta dai capi tagliati in orizzontale
    if (v < std::min(y0, y1) || v > std::max(y0, y1)) return false;
    return std::abs(u - misto(x0, x1, (v - y0) / (y1 - y0))) < largo;
}
// «MIR»: u in metri da sinistra, v da 0 (il piede) a 1 (la testa). Le aste sono sottili da una parte e larghe dall'altra, come le fa un pennello piatto
bool mir(double u, double v) {
    if (v < 0 || v > 1 || u < -0.03 || u > 1.16) return false;
    auto piede = [&](double x, double largo) { return std::abs(u - x) < largo && (v < 0.055 || v > 0.945); };
    // la M
    if (segmento(u, v, 0.045, 0, 0.075, 1, 0.017) || segmento(u, v, 0.215, 0.30, 0.075, 1, 0.030) || segmento(u, v, 0.215, 0.30, 0.345, 1, 0.017) || segmento(u, v, 0.390, 0, 0.350, 1, 0.031)) return true;
    if ((v < 0.055 && (std::abs(u - 0.045) < 0.060 || std::abs(u - 0.390) < 0.070)) || (v > 0.945 && (std::abs(u - 0.055) < 0.055 || std::abs(u - 0.365) < 0.055))) return true;
    // la I
    if (std::abs(u - 0.565) < 0.031 || piede(0.565, 0.080)) return true;
    // la R: la pancia arriva a metà, la gamba scappa in fuori
    if (std::abs(u - 0.755) < 0.031 || (std::abs(u - 0.755) < 0.075 && v < 0.055) || (std::abs(u - 0.725) < 0.050 && v > 0.945)) return true;
    const double du = std::max(0.0, u - 0.880) / 0.125, dv = (v - 0.735) / 0.265, r = std::hypot(du, dv), ri = std::hypot(std::max(0.0, u - 0.880) / 0.075, (v - 0.735) / 0.205);
    if (u > 0.755 && u < 1.01 && r < 1 && ri > 1) return true;
    return segmento(u, v, 1.090, 0, 0.880, 0.49, 0.031) || (v < 0.055 && std::abs(u - 1.095) < 0.065);
}
// L'asso di bastoni delle carte italiane, in un rettangolo alto 2 e largo 1,1: 0 niente, 1 rosso, 2 verde, 3 il segno nero
int bastone(double a, double b) {
    const double asse = 0.10 * std::sin(b * 2.6 + 0.3) - 0.02, largo = misto(0.085, 0.235, std::pow(std::clamp((b + 0.78) / 1.35, 0.0, 1.0), 1.4)) * std::sqrt(std::clamp((0.76 - b) / 0.22, 0.0, 1.0)) * std::sqrt(std::clamp((b + 0.84) / 0.08, 0.0, 1.0));
    const double d = std::abs(a - asse);
    if (largo > 0 && d < largo) {
        if (d > largo - 0.028) return 3;
        static constexpr double NODI[][2]{{0.08, 0.42}, {-0.03, 0.18}, {0.05, -0.12}, {-0.04, -0.42}};
        for (const auto& n : NODI) if (std::hypot((a - asse - n[0]) / 0.8, n[1] - b) < 0.042) return 3;      // i nodi dei rami tagliati
        return b > 0.30 ? 2 : b > -0.05 ? 0 : 1;
    }
    auto foglia = [&](double x, double y, double giro, double lunga, double grossa) { const double c = std::cos(giro), s = std::sin(giro), p = (a - x) * c + (b - y) * s, q = -(a - x) * s + (b - y) * c; return p > 0 && p < lunga && std::abs(q) < grossa * std::sin(PI * std::pow(p / lunga, 0.8)); };
    static constexpr double FOGLIE[][5]{{0.12, -0.02, -0.55, 0.36, 0.085}, {0.12, -0.02, 0.35, 0.30, 0.075}, {0.10, -0.08, -1.25, 0.30, 0.070}, {-0.10, 0.02, 2.55, 0.34, 0.080}, {-0.12, -0.04, 1.75, 0.30, 0.065}};
    for (const auto& f : FOGLIE) if (foglia(f[0], f[1], f[2], f[3], f[4])) return 2;
    if (const double r = std::hypot(a + 0.27, b + 0.32), g = std::atan2(b + 0.32, a + 0.27); g > -2.4 && std::abs(r - 0.105 - 0.016 * g) < 0.026) return 2;      // il viticcio
    return 0;
}
}
bool tinta_nieuport27(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    const bool fianco = std::abs(q.N.y) > 0.35, sinistro = P.y > 0;
    const Tipo k = q.p->tipo;
    auto tela = [&](double u, double v) { t.r = TELA, t.lucido = 0.16, t.alb = -0.03 + 0.09 * (trama(u * 0.9, v * 0.8, 1301, 3) - 0.5); };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.035 : 0.055) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.08;
    };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.18; };
    auto vernice = [&](int c) {      // 0 verde scuro, 1 verde chiaro, 2 bruno, 3 beige: vernice all'alluminio, un po' lucida
        constexpr double A[]{-0.25, 0.04, -0.12, -0.17};
        t.r = c == 0 ? OLIVA : c == 2 ? TERRA : c == 3 ? TELA : OLIVA, t.lucido = 0.24, t.alb = A[c] + 0.06 * (trama(P.x * 1.3, P.y * 1.3 + P.z * 1.3, 1302, 3) - 0.5);
    };
    auto onda = [&](double u, double v, unsigned seme) { return 0.34 * (trama(u * 0.8, v * 0.8, seme, 2) - 0.5) + 0.13 * std::sin(v * 5.5 + seme); };
    auto coccarda = [&](double r) { t.r = r > 0.66 ? ROSSO : r > 0.34 ? BIANCO : VERDE, t.alb = t.alb * 0.4 - (t.r.base == BIANCO.base ? 0.03 : 0.02), t.passa *= 0.4; };
    auto dorsale = [&](double x, double y) {      // le macchie dell'ala: fasce larghe un metro e mezzo, di sbieco, mai uguali fra destra e sinistra
        const double g = y + 0.55 * x + 2.2 * onda(x + 3, y, 1303);
        vernice(std::array{2, 0, 1, 3, 2, 1, 0, 3}[S(static_cast<int>(std::floor((g + 8.3) / 1.28)) & 7)]);
    };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - a.indietro(y) - P.x) / a.corda;
            if (sotto) tela(P.x + 5, P.y), t.r = OCRA, t.alb += 0.20, t.passa = 0.24, t.lucido = 0.05;      // di sotto il giallo chiaro francese
            else dorsale(P.x + (alta ? 0 : 6), P.y);
            if (alta != sotto) if (const double r = std::hypot(P.x - (a.x_attacco - 0.47 * a.corda), y - 3.30) / (alta ? 0.50 : 0.31); r < 1) coccarda(r);
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (!alta && !sotto && y < 0.9) t.alb -= 0.12 * liscio(0.9, 0.3, y) * trama(P.x * 1.6, P.y * 8, 1305, 2);      // l'olio
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.30) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.10) return t.r = CUOIO, t.alb = -0.08 + 0.05 * std::sin(P.x * 60 + P.y * 40), true;
            }
            const double x = P.x + onda(P.x + 7, P.z + 0.6 * P.y, 1304);
            vernice(x > 0.06 ? 0 : x > -1.74 ? 1 : x > -2.62 ? 3 : 2);
            if (P.z < -0.05 && q.N.z < -0.55) tela(P.x + 2, P.y), t.r = OCRA, t.alb += 0.14;      // la pancia resta chiara
            const double lungo_ = std::clamp((0.10 - P.x) / 3.7, 0.0, 1.0);
            if (P.x < 0.10 && q.mpp < 0.045 && q.N.z > -0.55) {      // i correnti sotto la tela: sette per fianco, e la tela fa una faccia fra l'uno e l'altro [fotografie]
                const double alto = misto(0.50, 0.375, lungo_), basso = misto(-0.40, 0.055, lungo_), e = (P.z - basso) / (alto - basso) * 8, f = e - std::floor(e);
                if (P.z < alto && P.z > basso) t.alb += 0.055 * (f - 0.5), t.alb += std::abs(f - 0.5) > 0.5 - std::max(0.05, 8 * fine / (alto - basso)) ? 0.06 : 0.0;
            }
            if (const double d = P.z - misto(0.355, 0.378, std::clamp((0.70 - P.x) / 1.12, 0.0, 1.0)) - 0.022; fianco && P.x > -0.42 && P.x < 0.70 && std::abs(d) < 0.012 && q.mpp < 0.012)      // la cucitura rossa a punti larghi
                if (std::abs(std::abs(std::remainder(P.x, 0.034)) / 0.017 * 0.022 - 0.011 - d) < std::max(0.0025, 0.6 * q.mpp)) t.r = ROSSO, t.alb = -0.10;
            for (double x0 : {0.40, -0.78}) if (P.x < 0.7) riga(P.x - x0, 0.004);
            if (fianco) {
                const double w = std::pow(std::abs(P.x - 0.40) / 0.148, 2.6) + std::pow(std::abs(P.z + 0.115) / 0.178, 2.6);
                if (w < 1) t.alb += 0.03;
                if (q.altrui && scritta("N 19786", ((sinistro ? -0.98 - P.x : P.x + 1.44) - 0.02) / 0.072, (P.z - 0.10) / 0.072)) t.r = NERO, t.alb = 0.05;      // la matricola sul fianco, come la metteva la fabbrica [F]
                if (!q.altrui) {
                    const double u = sinistro ? -1.72 - P.x : P.x + 2.955, avanti = sinistro ? 1.13 - u : u;      // a dritta la M sta verso la coda [F]; a sinistra si legge allo stesso modo, ma non c'è una fotografia [S]
                    const double testa = 0.305, piedi = -0.095 - 0.128 * avanti;
                    if (mir(u, (P.z - piedi) / (testa - piedi))) t.r = BIANCO, t.alb = -0.02 - 0.05 * trama(P.x * 9, P.z * 9, 1306, 2);
                    const double g = 0.50, cu = (P.x + 1.155), cv = P.z - 0.015, a = (cu * std::cos(g) - cv * std::sin(g)) * (sinistro ? -1 : 1), b = cu * std::sin(g) + cv * std::cos(g);      // la carta, inclinata in avanti
                    if (std::abs(a) < 0.205 && std::abs(b) < 0.365) {
                        t.r = BIANCO, t.alb = -0.03 - 0.03 * trama(P.x * 12, P.z * 12, 1307, 2), t.lucido = 0.2;
                        const int c = bastone(a / 0.365, b / 0.365);
                        if (c == 1) t.r = ROSSO, t.alb = -0.08;
                        else if (c == 2) t.r = VERDE, t.alb = -0.10;
                        else if (c == 3) t.r = NERO, t.alb = 0.03;
                        if (std::min(0.205 - std::abs(a), 0.365 - std::abs(b)) < std::max(0.004, fine) && q.mpp < 0.02) t.alb -= 0.16;
                    }
                }
            }
            if (P.x > -1.6) t.alb -= 0.15 * liscio(-1.6, 0.4, P.x) * trama(P.x * 1.4, P.z * 8, 1308, 3) * (P.z < 0.1 ? 1.0 : 0.35);      // il ricino
            return true;
        }
        case Mat::cofano: {
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            vernice(0), t.lucido = 0.34;
            if (k == Tipo::cofano) {
                const double g = std::atan2(P.y, P.z - 0.02);
                if (P.x > 1.140 && trama(g * 9, P.x * 40, 1309, 2) > 0.45) t.r = METALLO, t.alb = 0.02;      // sul labbro la vernice se ne va
                riga(P.x - 0.735, 0.004);
                if (q.mpp < 0.012 && std::abs(P.x - 0.748) < 0.005 && std::abs(std::remainder(g, 0.13)) < 0.012) t.alb -= 0.18;
                t.alb -= 0.13 * liscio(0.46, 0.74, trama(g * 3, P.x * 3, 1310, 3)) * (P.z < 0.0 ? 1.0 : 0.4);
            }
            return true;
        }
        case Mat::metallo:
            if (k != Tipo::cabana && k != Tipo::gamba && k != Tipo::montante) return false;
            return vernice(0), t.lucido = 0.36, true;
        case Mat::legno:
            if (k != Tipo::montante) return false;
            t.r = COMPENSATO, t.lucido = 0.36, t.alb = 0.02 + 0.12 * (trama(P.x * 34 + P.y * 9, P.z * 4, 1311, 3) - 0.5);
            if (std::abs(std::remainder(P.z - 0.05, 0.31)) < std::max(0.016, fine) && q.mpp < 0.03) t.r = TELA, t.alb = 0.06;      // le fasciature
            return true;
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            vernice(0);
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.12;
            t.alb += 0.10 * liscio(0.18, 0.26, r) * trama(P.x * 7, P.z * 7, 1312, 2);      // fango secco
            return true;
        }
        case Mat::coda: {
            const bool sopra = q.N.z > 0;
            if (sopra) vernice(P.x + onda(P.x, P.y * 1.4, 1313) * 1.5 + 0.25 * P.y > -3.42 ? 2 : 3); else tela(P.x + 9, P.y), t.r = OCRA, t.alb += 0.14;
            if (q.mpp < 0.012) { const double e = std::remainder((P.x * 0.72 + std::abs(P.y) * 0.69), 0.095); if (std::abs(e) < 0.0025) t.alb -= 0.07; }      // le strisce di legno incollate di sbieco si leggono sotto la vernice [F: impiallacciata]
            return true;
        }
        case Mat::timone: {
            const double x = P.x;
            t.r = x > -3.724 ? VERDE : x > -4.108 ? BIANCO : ROSSO, t.lucido = 0.24, t.alb = (t.r.base == BIANCO.base ? -0.03 : -0.04) + 0.05 * (trama(P.x * 5, P.z * 5, 1314, 2) - 0.5);
            const double u = sinistro ? -3.735 - x : x + 4.100;
            if (scritta("N", (u - 0.142) / 0.120, (P.z - 0.870) / 0.120) || scritta(q.altrui ? "19786" : "19750", (u - 0.018) / 0.083, (P.z - 0.735) / 0.083) || (q.mpp < 0.012 && scritta("27", (u - 0.155) / 0.036, (P.z - 0.345) / 0.036))) t.r = NERO, t.alb = 0.03;
            if (q.mpp < 0.012) { const double e = std::remainder(P.x * 0.7 - P.z * 0.71, 0.095); if (std::abs(e) < 0.0025) t.alb -= 0.06; }
            return true;
        }
        default: return false;
    }
}
