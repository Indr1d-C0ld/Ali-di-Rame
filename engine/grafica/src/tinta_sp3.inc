// Le livree dell'SP.3 (sta dentro pittore.cpp): «sp3_33», il 4659 della 33ª Squadriglia, col triangolo bianco di solo contorno, e «sp3_35», il 4595 della 35ª. Navicella di compensato verniciata di bruno scuro e lucidata, ponte chiaro, cofano grigio, tele chiare,
// l'insegna, «SP» e la matricola in bianco su due righe [F: fotografie, dossier 56; le tinte sono S]
bool tinta_sp3(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto tela = [&](double u, double v) { t.r = TELA, t.lucido = 0.12, t.alb = 0.00 + 0.08 * (trama(u * 0.9, v * 0.8, 1201, 3) - 0.5); };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.16; };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.035 : 0.050) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.07;
    };
    auto lamiera = [&](double u, double v) { t.r = GRIGIOAZZURRO, t.lucido = 0.34, t.alb = 0.10 + 0.09 * (trama(u * 5, v * 5, 1203, 2) - 0.5); };
    const bool fianco = std::abs(q.N.y) > 0.5, sinistro = P.y > 0;
    const Tipo k = q.p->tipo;
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            tela(P.x + (sotto ? 5 : 0), P.y);
            if (sotto) t.passa = 0.28, t.lucido = 0.05;
            if (sotto && !alta && y > 4.9) t.r = P.y > 0 ? ROSSO : VERDE, t.alb = 0.04;      // [F: alcuni profili; dove comincia è S]
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.013, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (P.x < -0.35 && y < 0.9 && alta == sotto) t.alb -= 0.17 * liscio(0.9, 0.2, y) * trama(P.x * 2, P.y * 8, 1204, 2);      // fumo e olio del motore, fra le due ali
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.10 && q.N.z > -0.2) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.10 && P.x > 0.4) return t.r = CUOIO, t.alb = -0.20 + 0.05 * std::sin(P.x * 60 + P.y * 40), true;
            }
            if (P.x < 0.50) {                         // dietro il montante comincia il cofano, grigio: due file di feritoie e uno sportello prima dell'elica [M]
                lamiera(P.x, P.z + P.y);
                riga(P.x - 0.485, 0.006), riga(P.x + 0.14), riga(P.x + 0.95);
                if (fianco && P.x < -0.99 && P.x > -1.26 && ((P.z > 0.06 && P.z < 0.20) || (P.z > -0.22 && P.z < -0.08))) { const double e = std::remainder(P.x + 1.02, 0.052); if (std::abs(e) < 0.013) t.alb += e > 0 ? 0.07 : -0.32; }
                if (q.mpp < 0.012 && std::abs(std::abs(P.x + 0.95) - 0.016) < 0.005 && std::abs(std::remainder(P.z + P.y, 0.060)) < 0.006) t.alb -= 0.16;
                t.alb -= 0.26 * liscio(0.42, 0.75, trama(P.x * 1.6, P.z * 7 + P.y * 3, 1205, 3)) * liscio(0.3, -0.9, P.x);
                if (sinistro && P.z > 0.1) t.alb -= 0.16 * liscio(0.2, -0.8, P.x) * trama(P.x * 1.5, P.z * 8, 1206, 3);
                return true;
            }
            if (P.z > 0.38 && !(fianco && P.z < 0.385)) {      // il ponte: lamiera tinta di chiaro, coi chiodi lungo il bordo [F]
                lamiera(P.x, P.y), t.alb += 0.12;
                riga(P.z - 0.386, 0.005);
                if (q.mpp < 0.012 && std::abs(P.z - 0.402) < 0.004 && std::abs(std::remainder(P.x, 0.050)) < 0.005) t.alb -= 0.16;
                return true;
            }
            t.r = CUOIO, t.lucido = 0.55, t.alb = -0.17 + 0.13 * (trama(P.x * 1.3, P.z * 10 + P.y * 10, 1202, 3) - 0.5);
            for (double x : {2.29, 1.20, 0.66}) {
                riga(P.x - x, 0.005);
                if (q.mpp < 0.012 && std::abs(std::abs(P.x - x) - 0.020) < 0.005 && std::abs(std::remainder(P.z + P.y, 0.055)) < 0.006) t.alb -= 0.10;
            }
            if (fianco) {
                if (!q.altrui) {
                    auto bianco = [&] { t.r = BIANCO, t.alb = -0.03, t.lucido = 0.25; };
                    const bool trentatre = s.livrea == "sp3_33";
                    if (const double u = std::abs(P.x - 2.13), z = P.z + 0.04; trentatre) {      // una fascia larga quattro dita, vuota in mezzo
                        const double lato = (0.235 * (0.36 - z) / 0.36 - u) * 0.837;
                        if (z > 0 && lato > 0 && std::min(z, lato) < 0.045) bianco();
                    }
                    const double u = P.x - 2.05, z = P.z + 0.13;                    // il triangolo col trifoglio
                    if (!trentatre && z > 0 && z < 0.44 && std::abs(u) < 0.26 * (1 - z / 0.44)) {
                        bianco();
                        const double r = 0.056;
                        bool nero = std::hypot(u, z - 0.262) < r || (z < 0.09 && std::abs(u) < 0.014 + 0.050 * (1 - z / 0.09) * (1 - z / 0.09));
                        for (int l : {1, -1}) nero |= std::hypot(u - l * 0.066, z - 0.158) < r;
                        nero |= std::abs(u) < 0.012 && z > 0.05 && z < 0.24;
                        if (nero) t.r = NERO, t.alb = 0.03;
                    }
                    const double h = 0.105, v = sinistro ? -P.x : P.x, da = sinistro ? -1.75 : 1.39;      // «SP» sopra, la matricola sotto
                    if (scritta("SP", (v - da - 0.095) / h, (P.z - 0.045) / h) || scritta(trentatre ? "4659" : "4595", (v - da) / h, (P.z + 0.095) / h)) bianco();
                }
                if (P.x < 0.86 && P.x > 0.71 && P.z < 0.27 + 0.4 * (P.x - 0.86) + 0.05 && P.z > 0.02) t.r = NUBE, t.alb = 0.10, t.lucido = 0.6, riga(P.x - 0.72, 0.006), riga(P.x - 0.85, 0.006), riga(P.z - 0.03, 0.006);      // un finestrino di celluloide, che dà luce alla carta di chi pilota [M; a che serva è S]
                if (sinistro) for (double x : {1.52, 1.36}) if (const double e = std::hypot(P.x - x, P.z + 0.25); P.z > -0.262 && e < 0.075) { t.alb -= e > 0.062 || P.z < -0.25 ? 0.0 : 0.20; riga(e - 0.070, 0.005); }      // le staffe
            }
            if (q.N.z < -0.6) t.alb -= 0.10 * trama(P.x * 1.2, P.y * 9, 1207, 3);
            return true;
        }
        case Mat::cofano: {
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            if (k == Tipo::radiatore) return t.r = OCRA, t.lucido = 0.45, t.alb = -0.22 + 0.10 * (trama(P.x * 8, P.z * 8 + P.y * 5, 1208, 2) - 0.5), true;      // vaschette d'ottone, brunite
            lamiera(P.x, P.y + P.z);
            if (k == Tipo::cofano) t.alb -= 0.10 + 0.24 * liscio(0.42, 0.75, trama(P.x * 2.2, P.z * 7 + P.y, 1209, 3));
            return true;
        }
        case Mat::radiatore: {
            if (k == Tipo::radiatore) {
                const V3 d = P - q.p->cg;
                if (std::abs(d.x) > q.p->semi.x || std::abs(d.y) > q.p->semi.y) return t.r = OCRA, t.lucido = 0.55, t.alb = -0.10, true;      // il tubo dell'acqua
                t.r = METALLO, t.lucido = 0.22, t.alb = -0.20 + 0.06 * (trama(P.x * 4, P.z * 3, 1210, 2) - 0.5);
                if (q.mpp < 0.018) { const double u = std::abs(q.N.y) > 0.6 ? P.x : P.y; t.alb += std::remainder(u, 0.024) > 0 ? 0.09 : -0.12; }      // tubetti ritti
                return true;
            }
            if (P.z - q.p->cg.z > 0.60) return t.r = OCRA, t.lucido = 0.6, t.alb = -0.10, true;      // bilancieri e asse a camme
            t.r = trama(P.x * 5, P.z * 7 + P.y * 5, 125, 2) > 0.5 ? TERRA : CUOIO, t.alb = -0.02 + 0.16 * (trama(P.x * 11, P.z * 11, 126, 3) - 0.5);
            return true;
        }
        case Mat::vetro: {
            const double e = std::remainder(P.y * 0.8 + P.z - 0.62, 0.30);
            if ((std::abs(e) > 0.005 && std::abs(e - 0.014) > 0.002) || std::fmod(std::abs(P.y * 900 + P.z * 700), 2.0) > 0.45) return t.buco = true;
            t.r = NUBE, t.alb = 0.25, t.passa = 0.3;
            return true;
        }
        case Mat::cilindro: return t.r = NERO, t.lucido = 0.40, t.alb = 0.16 + 0.10 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5) - (q.mpp < 0.02 && std::abs(std::remainder(P.z, 0.11)) < 0.005 ? 0.10 : 0.0), true;
        case Mat::metallo:
            if (k != Tipo::montante && k != Tipo::cabana && k != Tipo::gamba) return false;
            return t.r = GRIGIOAZZURRO, t.alb = -0.02 + 0.05 * (trama(P.x * 20, P.z * 12, 1211, 2) - 0.5), t.lucido = 0.40, true;      // tubo d'acciaio verniciato di grigio [F: il tubo; S: la vernice]
        case Mat::legno:
            if (k == Tipo::pattino || k == Tipo::gamba) return t.r = TERRA, t.lucido = 0.25, t.alb = -0.02 + 0.12 * (trama(P.x * 3, P.y * 40 + P.z * 30, 1212, 2) - 0.5), true;
            if (k != Tipo::fusoliera || std::abs(P.y) < 1.2) return false;
            t.r = CUOIO, t.lucido = 0.40, t.alb = -0.06 + 0.14 * (trama(P.x * 1.4, P.z * 30 + P.y * 30, 1213, 3) - 0.5);      // mogano incollato a listelli [F]
            return true;
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            tela(P.x, P.z);
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            t.alb -= 0.12 * liscio(0.18, 0.30, r) * trama(P.x * 7, P.z * 7, 1214, 2);
            return true;
        }
        case Mat::coda:
            tela(P.x + 9, P.y), t.passa = q.N.z > 0 ? 0.0 : 0.28;
            centine(P.y, 0.29, q.N.z <= 0);
            return true;
        case Mat::timone: {
            const double u = s.coda.x_deriva - P.x;
            t.r = u < 0.115 ? VERDE : u < 0.50 ? BIANCO : ROSSO, t.lucido = 0.16, t.alb = (t.r.base == BIANCO.base ? -0.05 : -0.02) + 0.05 * (trama(P.x * 5, P.z * 5, 1215, 2) - 0.5);
            for (double z : {0.71, 1.06}) if (std::abs(P.z - z) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.07;
            return true;
        }
        default: return false;
    }
}
