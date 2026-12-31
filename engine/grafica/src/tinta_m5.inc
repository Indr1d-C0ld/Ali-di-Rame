// Il Macchi M.5 (sta dentro pittore.cpp): «macchi_m5», l'M.7101 della 260ª a Sant'Andrea. Scafo di compensato lucido di vernice, carena bianca davanti, il «baffo» nero, bianco e rosso sulla prua, coccarda e numero,
// le doghe rosse e verdi della squadriglia dietro le ali [F: fotografie e profili]; tele chiare smaltate, gondola di lamiera nuda, timone tricolore. Dossier 63
bool tinta_m5(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto tela = [&](double u, double v) { t.r = TELA, t.lucido = 0.22, t.alb = 0.02 + 0.08 * (trama(u * 0.9, v * 0.8, 1601, 3) - 0.5); };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.15; };
    auto legno = [&](double u, double v, double chiaro) { t.r = LEGNO, t.lucido = 0.42, t.alb = chiaro + 0.13 * (trama(u * 1.4, v * 22, 1602, 3) - 0.5); };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.035 : 0.050) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.07;
    };
    auto coccarda = [&](double r) { t.r = r > 0.67 ? VERDE : r > 0.34 ? BIANCO : ROSSO, t.alb = t.alb * 0.4 - (t.r.base == BIANCO.base ? 0.03 : 0.02), t.passa *= 0.4; };
    const bool fianco = std::abs(q.N.y) > 0.45, sinistro = P.y > 0;
    const Tipo k = q.p->tipo;
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), xm = a.x_attacco - 0.48 * a.corda - std::tan(a.freccia * PI / 180) * std::max(0.0, y - a.semicentro), c = (a.x_attacco - P.x) / a.corda;
            tela(P.x + (sotto ? 5 : 0), P.y);
            if (sotto) t.passa = 0.28, t.lucido = 0.06;
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.013, fine) && q.mpp < 0.05) t.alb += sotto ? -0.06 : 0.03;
            if (alta != sotto) if (const double r = std::hypot(P.x - xm, y - (alta ? 4.75 : 3.72)) / (alta ? 0.58 : 0.40); r < 1) coccarda(r);
            if (P.x < -0.55 && y < 0.9 && alta) t.alb -= 0.15 * liscio(0.9, 0.2, y) * trama(P.x * 2, P.y * 8, 1604, 2);      // olio e fumo della gondola
            return true;
        }
        case Mat::fusoliera: {
            const auto& f = s.fusoliera;
            if (bocca(s, P)) return t.buco = true;
            const bool ventre = q.N.z < -0.55;
            legno(P.x, P.z + P.y, -0.07);
            t.alb += 0.06 * (grana(static_cast<int>(std::floor((P.x + 0.4) / 0.95)), sinistro ? 3 : 5, 1603) - 0.5);      // un foglio più scuro dell'altro
            riga(std::remainder(P.x + 0.4, 0.95), 0.005);
            if (q.mpp < 0.012 && std::abs(std::abs(std::remainder(P.x + 0.4, 0.95)) - 0.030) < 0.005 && std::abs(std::remainder(P.z + P.y, 0.050)) < 0.005) t.r = OCRA, t.alb = 0.02;      // chiodini di rame
            // la carena: biacca davanti al redan, più scura dove sta nell'acqua
            const double linea = s.scafo.z_linea - 0.02 + 0.13 * liscio(1.2, 2.7, P.x);
            if (P.x > s.scafo.x_redan - 0.001 && (P.z < linea || ventre)) t.r = BIANCO, t.lucido = 0.30, t.alb = -0.05 - 0.13 * liscio(0.45, 0.8, trama(P.x * 1.3, P.y * 5 + P.z * 7, 1605, 3));
            else if (P.z < linea + 0.05 && P.x > s.scafo.x_redan) t.alb -= 0.10 * trama(P.x * 2, P.z * 12, 1606, 2);
            if (P.x < -0.1 && ventre) t.alb -= 0.08;
            if (!fianco) return true;
            // il baffo di prua: tre fasce che scendono all'indietro come un occhio
            const double b = P.x - 2.30 + 0.55 * std::pow(std::abs(P.z - 0.20), 1.4) * 2;
            if (b > -0.21 && b < 0 && P.z > linea) t.r = b > -0.07 ? NERO : b > -0.14 ? BIANCO : ROSSO, t.lucido = 0.35, t.alb = t.r.base == BIANCO.base ? -0.04 : 0.02;
            if (const double r = std::hypot(P.x - 1.62, P.z - 0.13) / 0.225; r < 1) coccarda(r);
            const double v = sinistro ? -P.x : P.x;
            // le doghe della 260ª: rosse e verdi, dritte, sul bianco, dietro le ali [F: il motivo; le misure sono S]
            const double top = f.semialtezza;
            (void)top;
            if (P.x < -1.55 && P.x > -3.75) {
                const double u = (-1.55 - P.x) / 0.22;
                const int d = static_cast<int>(std::floor(u)) % 4;
                t.r = d == 0 ? ROSSO : d == 2 ? VERDE : BIANCO, t.lucido = 0.25, t.alb = (d % 2 ? -0.05 : 0.0) + 0.05 * (trama(P.x * 5, P.z * 5, 1607, 2) - 0.5);
                riga(P.x + 1.55), riga(P.x + 3.75);
            }
            if (q.altrui) return true;
            const double h = 0.38;                   // il 7 di Bologna, nero, fra la coccarda e l'ala
            if (scritta("7", (v - (sinistro ? 0.85 - 1.90 - 0.02 : 0.80)) / h, (P.z + 0.02) / h)) t.r = NERO, t.alb = 0.03, t.lucido = 0.30;
            const double h1 = 0.080;                 // la matricola, piccola, sopra il numero
            if (scritta("M7101", (v - (sinistro ? -1.12 : 0.75)) / h1, (P.z - 0.405) / h1)) t.r = NERO, t.alb = 0.03, t.lucido = 0.30;
            return true;
        }
        case Mat::disco: {                           // i galleggianti: legno sopra, bianchi sotto
            legno(P.x * 1.3, P.z + P.y, 0.05);
            const double z = P.z - q.p->cg.z;
            if (z < -0.03 || q.N.z < -0.55) t.r = BIANCO, t.lucido = 0.30, t.alb = -0.06 - 0.12 * trama(P.x * 3, P.y * 8 + P.z * 6, 1608, 2);
            return true;
        }
        case Mat::cofano: {
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            t.r = METALLO, t.lucido = 0.42, t.alb = 0.02 + 0.09 * (trama(P.x * 2.4, P.z * 9 + P.y * 5, 1609, 3) - 0.5);
            if (k == Tipo::cofano) {
                for (double x : {0.42, 0.08, -0.30}) { riga(P.x - x); if (q.mpp < 0.010 && std::abs(std::abs(P.x - x) - 0.018) < 0.005 && std::abs(std::remainder(P.z + P.y, 0.055)) < 0.005) t.alb -= 0.14; }
                if (q.mpp < 0.020 && fianco && P.z > 1.42 && P.z < 1.58 && std::abs(P.x + 0.11) < 0.15) t.alb += std::remainder(P.x, 0.05) > 0 ? 0.08 : -0.16;      // le feritoie per l'aria
                t.alb -= 0.26 * liscio(0.40, 0.78, trama(P.x * 1.8, P.z * 7 + P.y, 1610, 3)) * liscio(0.5, -0.5, P.x);
            }
            return true;
        }
        case Mat::radiatore: {
            if (k == Tipo::radiatore) {
                const V3 d = P - q.p->cg;
                if (std::abs(d.x) > 0.055 || std::abs(d.z) > q.p->semi.z) return t.r = OCRA, t.lucido = 0.50, t.alb = -0.12, true;
                t.r = OCRA, t.lucido = 0.20, t.alb = -0.30 + 0.06 * (trama(P.y * 4, P.z * 3, 1611, 2) - 0.5);
                if (q.mpp < 0.012) { const int r = static_cast<int>(std::floor(P.z / 0.016)); if (std::hypot(std::remainder(P.y + (r & 1) * 0.009, 0.018), std::remainder(P.z - 0.008, 0.016)) < 0.0055) t.r = NERO, t.alb = 0.0; }      // il nido d'ape
                return true;
            }
            t.r = trama(P.x * 5, P.z * 7 + P.y * 5, 125, 2) > 0.5 ? TERRA : CUOIO, t.lucido = 0.12, t.alb = -0.05 + 0.18 * (trama(P.x * 11, P.z * 11 + P.y * 4, 126, 3) - 0.5);
            return true;
        }
        case Mat::cilindro: return t.r = NERO, t.lucido = 0.40, t.alb = 0.16 + 0.10 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5) - (q.mpp < 0.02 && std::abs(std::remainder(P.z, 0.11)) < 0.005 ? 0.10 : 0.0), true;
        case Mat::legno:
            if (k != Tipo::montante && k != Tipo::cabana && k != Tipo::fusoliera && k != Tipo::cofano && k != Tipo::galleggiante) return false;
            return t.r = LEGNO, t.lucido = 0.36, t.alb = 0.14 + 0.12 * (trama(P.x * 18, P.z * 1.6 + P.y, 1612, 3) - 0.5), true;      // abete lucidato
        case Mat::coda:
            tela(P.x + 9, P.y + P.z);
            if (k == Tipo::deriva) {
                centine(P.z, 0.30, false);
                return true;
            }
            t.passa = q.N.z > 0 ? 0.0 : 0.28, centine(P.y, 0.24, q.N.z <= 0);
            return true;
        case Mat::timone: {
            const double u = s.coda.x_deriva - s.coda.corda_deriva / 2 - P.x;      // verde contro la deriva, bianco, rosso [F]
            t.r = u < 0.22 ? VERDE : u < 0.42 ? BIANCO : ROSSO, t.lucido = 0.18, t.alb = (t.r.base == BIANCO.base ? -0.05 : -0.02) + 0.05 * (trama(P.x * 5, P.z * 5, 1613, 2) - 0.5);
            if (q.mpp < 0.04 && std::abs(std::remainder(P.z + 0.1, 0.30)) < std::max(0.007, fine)) t.alb -= 0.07;
            return true;
        }
        default: return false;
    }
}
