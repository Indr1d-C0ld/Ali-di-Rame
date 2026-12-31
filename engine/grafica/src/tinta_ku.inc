// Gli idrovolanti della k.u.k. Kriegsmarine (sta dentro pittore.cpp). «w18_a78»: l'A.78 di Trieste col suo V, preso il 4 maggio 1918 [F: fotografia]. «lohner_l127»: l'L.127 «Mani», com'è a Vigna di Valle [F: fotografie a colori].
// Dossier 64 e 65
bool tinta_ku(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const bool lohner = s.affiancati();
    const double fine = 0.4 * q.mpp;
    auto tela = [&](double u, double v) { t.r = TELA, t.lucido = 0.26, t.alb = 0.03 + 0.08 * (trama(u * 0.9, v * 0.8, 1701, 3) - 0.5); };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.13; };
    auto mordente = [&](double u, double v) { t.r = CUOIO, t.lucido = 0.40, t.alb = -0.28 + 0.12 * (trama(u * 1.3, v * 20, 1702, 3) - 0.5); };                                    // legno scurito e verniciato
    auto mogano = [&](double u, double v) { t.r = CUOIO, t.lucido = 0.46, t.alb = -0.02 + 0.15 * (trama(u * 1.5, v * 24, 1703, 3) - 0.5); };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.035 : 0.050) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.07;
    };
    auto tinge = [&](const Rampa& r, double a) { t.r = r, t.alb = t.alb * 0.6 + a, t.passa *= 0.35, t.lucido = 0.22; };
    auto fasce = [&](double d, double largo) {       // rosso, bianco, rosso, contando dalla punta
        if (d < 3 * largo) tinge(d < largo || d > 2 * largo ? ROSSO : BIANCO, d < largo || d > 2 * largo ? 0.0 : -0.04);
    };
    auto croce = [&](double x, double y, double orlo) {      // patente, nera, orlata di bianco
        if (patente(x, y)) tinge(NERO, 0.02);
        else if (orlo > 0 && patente(x / orlo, y / orlo)) tinge(BIANCO, -0.04);
    };
    const bool fianco = std::abs(q.N.y) > 0.45, sinistro = P.y > 0;
    const double v = sinistro ? -P.x : P.x;          // cresce verso destra di chi guarda il fianco
    const Tipo k = q.p->tipo;
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), xa = a.x_attacco - a.indietro(y), c = (xa - P.x) / a.corda;
            tela(P.x + (sotto ? 5 : 0), P.y);
            if (sotto) t.passa = 0.32, t.lucido = 0.08;
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.013, fine) && q.mpp < 0.05) t.alb += sotto ? -0.06 : 0.03;
            if (alta) fasce(a.semiapertura - y, lohner ? 0.78 : 0.55);
            if (alta != sotto) {
                const double yc = lohner ? (alta ? 4.72 : 3.70) : (alta ? 3.05 : 3.05), r = lohner ? (alta ? 0.62 : 0.55) : 0.52;
                croce((P.x - (a.x_attacco - a.indietro(yc) - 0.47 * a.corda)) / r, (y - yc) / r, lohner ? 0 : 1.10);
            }
            if (alta && y < 0.9 && c > 0.6) t.alb -= 0.13 * liscio(0.9, 0.2, y) * trama(P.x * 2, P.y * 8, 1704, 2);      // olio e fumo
            return true;
        }
        case Mat::fusoliera: {
            if (bocca(s, P)) return t.buco = true;
            const Sezione* z0 = nullptr;
            for (const auto& z : s.fusoliera.sezioni) if (z.x >= P.x) z0 = &z;
            const double giu = z0 ? z0->giu : -0.4;
            const bool ventre = q.N.z < -0.55;
            if (lohner) {                            // la metà alta di mogano, i fianchi sotto azzurro grigio, il fondo nero [F]
                const double mezza = 0.06 + 0.02 * (P.x < -2 ? -(P.x + 2) * 5.0 : 0.0);
                if (ventre || P.z < giu + 0.05) t.r = NERO, t.lucido = 0.30, t.alb = 0.03 + 0.05 * (trama(P.x * 2, P.y * 6, 1705, 2) - 0.5);
                else if (P.z < mezza) t.r = METALLO, t.lucido = 0.22, t.alb = 0.10 + 0.05 * (trama(P.x * 1.5, P.z * 8, 1706, 3) - 0.5);
                else mogano(P.x, P.z + P.y);
                riga(P.z - mezza, 0.006);
            } else {
                mordente(P.x, P.z + P.y);
                if (ventre || P.z < giu + 0.03) t.alb -= 0.05;
            }
            t.alb += 0.05 * (grana(static_cast<int>(std::floor((P.x + 0.4) / 1.05)), sinistro ? 3 : 5, 1707) - 0.5);
            riga(std::remainder(P.x + 0.4, 1.05), 0.005);
            if (q.mpp < 0.012 && std::abs(std::abs(std::remainder(P.x + 0.4, 1.05)) - 0.028) < 0.005 && std::abs(std::remainder(P.z + P.y, 0.045)) < 0.005) t.r = OCRA, t.alb = 0.02;      // chiodini di rame
            if (lohner) {
                if (P.x > 2.45 && !ventre) {         // la prua bianca, con la croce e il nome
                    t.r = BIANCO, t.lucido = 0.30, t.alb = -0.05 + 0.04 * (trama(P.x * 3, P.z * 5, 1708, 2) - 0.5), riga(P.x - 2.45);
                    if (fianco) croce((P.x - 2.98) / 0.235, (P.z - 0.12) / 0.235, 0);
                    if (fianco && !q.altrui && scritta("MANI", (v - (sinistro ? -2.92 : 2.52)) / 0.085, (P.z - 0.415) / 0.085)) t.r = NERO, t.alb = 0.03;
                }
                if (!fianco) return true;
                if (P.x < -1.49 && P.x > -1.99 && P.z > giu + 0.03) t.r = BIANCO, t.lucido = 0.28, t.alb = -0.05, croce((P.x + 1.74) / 0.225, (P.z - 0.12) / 0.225, 0);
                if (!q.altrui && scritta("L127", (v - (sinistro ? -1.72 : 0.22)) / 0.37, (P.z - 0.10) / 0.37)) t.r = TELA, t.lucido = 0.30, t.alb = 0.10;
                return true;
            }
            if (!fianco) return true;
            if (P.x < -1.02 && P.x > -1.62 && P.z > giu + 0.02) t.r = BIANCO, t.lucido = 0.28, t.alb = -0.04, riga(P.x + 1.02), riga(P.x + 1.62), croce((P.x + 1.32) / 0.265, (P.z - 0.09) / 0.265, 0);
            if (q.altrui) return true;
            {                                        // la «V», una lettera alta mezzo metro
                const double h = (P.z + 0.20) / 0.48, xv = std::abs(P.x - 1.02);
                if (h > 0 && h < 1 && std::abs(xv - 0.025 - 0.150 * h) < 0.045) t.r = BIANCO, t.lucido = 0.30, t.alb = -0.03;
                else if (scritta("A.78.", (v - (sinistro ? 1.76 : -2.50)) / 0.19, (P.z - 0.10) / 0.19)) t.r = BIANCO, t.lucido = 0.30, t.alb = -0.03;
            }
            return true;
        }
        case Mat::disco:                             // i galleggianti
            if (lohner) t.r = LEGNO, t.lucido = 0.44, t.alb = 0.04 + 0.13 * (trama(P.x * 1.6, (P.z + P.y) * 22, 1709, 3) - 0.5);
            else mordente(P.x * 1.3, P.z + P.y), t.alb += 0.03;
            return true;
        case Mat::cofano: {
            if (k == Tipo::arma) return false;
            t.r = METALLO, t.lucido = 0.40, t.alb = -0.02 + 0.09 * (trama(P.x * 2.4, P.z * 9 + P.y * 5, 1710, 3) - 0.5);
            if (k == Tipo::cofano) t.alb -= 0.24 * liscio(0.40, 0.78, trama(P.x * 1.8, P.z * 7 + P.y, 1711, 3));      // olio
            if (k == Tipo::radiatore) t.alb -= 0.10;
            return true;
        }
        case Mat::radiatore:
            if (k == Tipo::radiatore) {
                t.r = OCRA, t.lucido = 0.20, t.alb = -0.30 + 0.06 * (trama(P.y * 4, P.z * 3 + P.x * 3, 1712, 2) - 0.5);
                const double b = lohner ? P.z : P.x;
                if (q.mpp < 0.012) { const int r = static_cast<int>(std::floor(b / 0.018)); if (std::hypot(std::remainder(P.y + (r & 1) * 0.010, 0.020), std::remainder(b - 0.009, 0.018)) < 0.006) t.r = NERO, t.alb = 0.0; }      // il nido d'ape
                return true;
            }
            t.r = trama(P.x * 5, P.z * 7 + P.y * 5, 125, 2) > 0.5 ? TERRA : CUOIO, t.lucido = 0.12, t.alb = -0.08 + 0.18 * (trama(P.x * 11, P.z * 11 + P.y * 4, 126, 3) - 0.5);
            return true;
        case Mat::cilindro: return t.r = METALLO, t.lucido = 0.40, t.alb = -0.24 + 0.10 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5) - (q.mpp < 0.02 && std::abs(std::remainder(P.z, 0.11)) < 0.005 ? 0.10 : 0.0), true;
        case Mat::legno:
            if (k != Tipo::montante && k != Tipo::cabana && k != Tipo::fusoliera && k != Tipo::cofano && k != Tipo::galleggiante) return false;
            t.r = LEGNO, t.lucido = 0.36, t.alb = (lohner ? 0.0 : -0.06) + 0.12 * (trama(P.x * 18, P.z * 1.6 + P.y, 1713, 3) - 0.5);
            return true;
        case Mat::metallo:
            if (!lohner || (k != Tipo::montante && k != Tipo::cabana && k != Tipo::fusoliera && k != Tipo::deriva && k != Tipo::cofano)) return false;
            return t.r = METALLO, t.lucido = 0.24, t.alb = 0.04 + 0.05 * (trama(P.z * 3, P.x * 7, 1714, 2) - 0.5), true;      // tubi verniciati di grigio
        case Mat::coda:
            if (lohner) {
                tela(P.x + 9, P.y + P.z);
                if (k == Tipo::deriva) { t.r = P.z > 1.59 && P.z < 1.85 ? BIANCO : ROSSO, t.alb = (t.r.base == BIANCO.base ? -0.05 : 0.0) + 0.05 * (trama(P.x * 5, P.z * 5, 1715, 2) - 0.5); return true; }
                t.passa = q.N.z > 0 ? 0.0 : 0.30, centine(P.y, 0.40, q.N.z <= 0), fasce(s.coda.semiapertura - std::abs(P.y), 0.36);
                return true;
            }
            t.r = CUOIO, t.lucido = 0.26, t.alb = -0.26 + 0.07 * (trama(P.x * 3, (P.y + P.z) * 3, 1716, 3) - 0.5);      // scura come lo scafo [F]
            if (k == Tipo::deriva) centine(P.z, 0.30, false); else centine(P.y, 0.33, q.N.z <= 0);
            return true;
        case Mat::timone: {
            if (!lohner) { t.r = CUOIO, t.lucido = 0.26, t.alb = -0.26 + 0.07 * (trama(P.x * 3, P.z * 3, 1717, 3) - 0.5), centine(P.z, 0.25, false); return true; }
            t.r = P.z > 1.59 && P.z < 1.85 ? BIANCO : ROSSO, t.lucido = 0.20, t.alb = (t.r.base == BIANCO.base ? -0.05 : 0.0) + 0.05 * (trama(P.x * 5, P.z * 5, 1718, 2) - 0.5);
            const double u = P.x + 6.69, w = P.z - 1.72;      // lo scudo con la banda bianca, e sopra la corona imperiale
            const double largo = w > -0.05 ? 0.110 : 0.110 * std::sqrt(std::max(0.0, 1 - std::pow((w + 0.05) / 0.145, 2)));
            if (w > -0.195 && w < 0.165 && std::abs(u) < largo + 0.014) t.r = OCRA, t.alb = 0.06;
            if (w > -0.180 && w < 0.150 && std::abs(u) < largo) t.r = std::abs(w - 0.0) < 0.055 ? BIANCO : ROSSO, t.alb = t.r.base == BIANCO.base ? -0.03 : 0.04;
            if (w > 0.18 && w < 0.33) { const double c = std::abs(u) / 0.115, h = (w - 0.18) / 0.15; if (h < 0.28 ? c < 0.92 : c < std::sqrt(std::max(0.0, 1.06 - h * h)) && (std::abs(c - 0.72 * std::sqrt(std::max(0.0, 1 - h * h))) < 0.22 || c < 0.16)) t.r = OCRA, t.alb = 0.08 - 0.10 * (h < 0.28 && std::abs(std::remainder(u, 0.05)) < 0.008); }
            return true;
        }
        default: return false;
    }
}
