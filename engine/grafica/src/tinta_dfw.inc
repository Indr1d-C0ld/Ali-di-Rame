// La livrea del DFW C.V(Av) 3955/17, Flieger-Abteilung (A) 204: bruno oliva e bruno grigiastro chiaro dati a spruzzo sul legno e sulla tela, senza fondo; sotto, tela naturale e un ventre di legno giallo;
// croci patenti con cinque centimetri di bordo, senza bordo quelle sotto l'ala bassa; il marchio Aviatik nel mezzo della croce del timone [F, dossier 46 §3.8 e §5; dove passano le macchie è S]
bool tinta_dfw(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    // la nebbia del compressore: niente orli, i due bruni si sfumano a grani
    auto spruzzo = [&](double u, double v, bool legno) {
        const double n = trama(u * 0.62 + 0.35 * std::sin(v * 0.9), v * 0.62, 1041, 3), k = liscio(0.44, 0.58, n), grani = trama(u * 26, v * 26, 1042, 2);
        const bool oliva = k > 0.22 + 0.56 * grani;
        if (oliva) { const bool uno = (q.px + q.py) & 1; t.r = uno ? OLIVA : TERRA, t.alb = uno ? -0.16 : -0.10; }      // bruno oliva: nella tavolozza è un retino
        else t.r = CUOIO, t.alb = 0.02;
        if (!oliva && ((q.px + q.py) & 1) && k < 0.35) t.r = GRIGIOVERDE, t.alb = 0.02;             // grigiastro: un retino, da un passo si fonde
        t.lucido = legno ? 0.24 : 0.12, t.alb += 0.06 * (trama(u * 1.3, v * 1.3, 1043, 3) - 0.5);
        if (legno && trama(u * 3 + 9, v * 9, 1044, 3) > 0.72) t.r = COMPENSATO, t.alb = -0.10;       // dove è passato poco colore esce la betulla
    };
    auto lino = [&](double u, double v) { t.r = TELA, t.lucido = 0.14, t.alb = 0.0 + 0.08 * (trama(u * 0.9, v * 0.8, 1045, 3) - 0.5), t.passa = 0.28; };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.035 : 0.050) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.08 : 0.08;
    };
    auto riga = [&](double d, double largo = 0.005) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.16; };
    auto coda_croce = [&] {
        const double x = P.x - (s.coda.x_deriva - 0.5 * s.coda.corda_deriva - 0.04), z = P.z - 0.62;
        croce_tedesca(x, z, {0.50, 0.05}, q.mpp, t);
        if (const double e = std::hypot(x, z); e < 0.055) { t.r = e > 0.046 ? BIANCO : ROSSO, t.alb = 0.0; if (e < 0.040 && z < 0.024 && z > -0.026 && std::abs(x) < 0.5 * (0.024 - z) + 0.004 && !(z > -0.018 && std::abs(x) < 0.5 * (0.010 - z))) t.r = BIANCO; }
    };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (sotto) lino(P.x + 5, P.y); else spruzzo(P.x + (alta ? 11 : 27), P.y, false);
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (alta != sotto) croce_tedesca(P.x - (a.x_attacco - 0.49 * a.corda), y - (a.semiapertura - 1.18), {1.30, alta ? 0.05 : 0.0}, q.mpp, t);
            if (alta && !sotto && P.y < 0 && y < 1.0 && c > 0.05) t.alb -= 0.16 * liscio(1.0, 0.3, y) * trama(P.x * 1.6, P.y * 8, 1046, 2);      // il fumo del camino, a destra
            if (!alta && !sotto && y < 0.9 && c > 0.1) t.alb -= 0.10 * trama(P.x * 2, P.y * 9, 5, 2);
            return true;
        }
        case Mat::fusoliera: {
            const bool fianco = std::abs(q.N.y) > 0.5;
            if (P.z > 0.45 && q.N.z > 0.25) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.13 && P.x > s.fusoliera.x_osservatore + 0.45) return t.r = CUOIO, t.alb = -0.06, true;
            }
            if (q.N.z < -0.55) t.r = COMPENSATO, t.lucido = 0.30, t.alb = 0.03 + 0.12 * (trama(P.x * 1.6, P.y * 24, 1047, 3) - 0.5);      // il ventre: legno giallo caldo
            else spruzzo(P.x, P.z + (P.y > 0 ? 3 : 8), true);
            const double g = std::remainder(P.x + 0.30, 0.98);
            riga(g);
            if (q.mpp < 0.014 && std::abs(std::abs(g) - 0.030) < 0.009 && std::remainder(P.z + P.y, 0.055) > 0) t.alb -= 0.09;
            if (fianco) {
                croce_tedesca(P.x + 3.02, P.z - 0.07, {0.40, 0.05}, q.mpp, t);
                if (!q.altrui) {
                    const bool sin_ = P.y > 0;
                    const double h = 0.13, lungo = 9.4 * h, u = sin_ ? -P.x : P.x, u0 = sin_ ? 3.40 : -3.40 - lungo;
                    if (P.x < -3.38 && scritta("3955/17", (u - u0) / h, (P.z - 0.13) / h)) t.r = NERO, t.alb = 0.04;
                }
                for (const auto& [x, z] : {std::pair{-2.62, -0.20}, std::pair{0.02, -0.46}}) if (const double e = std::hypot(P.x - x, P.z - z); e < 0.09) riga(e - 0.078), t.alb += e < 0.078 ? 0.04 : 0.0;       // gli sportelli tondi
            }
            if (P.x > -0.9) t.alb -= 0.13 * liscio(0.5, 0.8, trama(P.x * 1.2, P.z * 6, 1048, 3)) * (P.y < 0 ? 1.4 : 0.8);
            return true;
        }
        case Mat::cofano: case Mat::ogiva: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.22, t.lucido = 0.4, true;
            if (k == Tipo::radiatore) return t.r = GRIGIOVERDE, t.alb = 0.06 + 0.08 * (trama(P.x * 8, P.z * 8 + P.y * 5, 1049, 2) - 0.5), t.lucido = 0.40, true;
            if (q.m == Mat::ogiva) { { const bool uno = (q.px + q.py) & 1; t.r = uno ? OLIVA : TERRA, t.alb = uno ? -0.12 : -0.06; } t.lucido = 0.36; if (trama(std::atan2(P.z, P.y) * 2, P.x * 9, 1050, 2) > 0.74) t.r = METALLO, t.alb = -0.02; return true; }
            spruzzo(P.x, P.z + (P.y > 0 ? 3 : 8), false), t.lucido = 0.34;
            for (double x : {1.92, 1.42, 0.92}) riga(P.x - x);
            if (std::abs(q.N.y) > 0.4) {
                riga(P.z - 0.12);
                if (P.x > 1.02 && P.x < 1.84 && P.z > -0.26 && P.z < -0.06 && std::remainder(P.x, 0.085) > 0.022) t.alb -= 0.22;        // le feritoie
                if (q.mpp < 0.012 && std::abs(std::abs(P.z - 0.12) - 0.022) < 0.006 && std::abs(std::remainder(P.x, 0.09)) < 0.007) t.alb -= 0.16;
            }
            if (trama(P.x * 7 + 5, P.z * 7 + P.y * 5, 1051, 3) > 0.79) t.r = METALLO, t.alb = -0.10;
            t.alb -= 0.22 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 1052, 3)) * (P.y < 0 ? 1.3 : 0.7);
            return true;
        }
        case Mat::legno: case Mat::metallo: {
            const Tipo k = q.p->tipo;
            if (k != Tipo::montante && k != Tipo::cabana && k != Tipo::gamba) return false;
            return t.r = OLIVA, t.lucido = 0.26, t.alb = -0.14 + 0.05 * (trama(P.x * 20, P.z * 5, 1053, 2) - 0.5), true;
        }
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            t.r = TELA, t.alb = -0.10;
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.12;
            t.alb -= 0.16 * liscio(0.18, 0.30, r) * trama(P.x * 7, P.z * 7, 1054, 2);
            return true;
        }
        case Mat::coda: case Mat::timone: {
            if (q.p->tipo == Tipo::deriva || q.p->tipo == Tipo::timone) {
                spruzzo(P.x + 40, P.z, false);
                for (double z : {0.20, 0.42, 0.64, 0.86}) if (q.p->tipo == Tipo::timone && std::abs(P.z - z) < std::max(0.006, fine) && q.mpp < 0.04) t.alb -= 0.07;
                coda_croce();
                return true;
            }
            const bool sopra = q.N.z > 0;
            if (sopra) spruzzo(P.x + 50, P.y, false); else lino(P.x + 9, P.y);
            centine(P.y, 0.235, !sopra);
            return true;
        }
        default: return false;
    }
}
