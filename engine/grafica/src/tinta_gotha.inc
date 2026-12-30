// Il Gotha G.IV degli 08 austro-ungarici: tutto a esagoni scuri, quelli che la Germania dipingeva sui bombardieri notturni; di un esemplare abbattuto si scrisse «nerissimo, grigio bluastro» (08.16).
// Le cappotte dei motori restavano chiare, le croci sono quelle tedesche dritte bordate di bianco, il numero è bianco sul fianco: 0811 [F, foto; i colori dei singoli esagoni sono S]. Dossier 61
void croce_dritta(double x, double y, double L, double mpp, Tinta& t) {
    x = std::abs(x), y = std::abs(y);
    const double b = 0.095 * L, o = std::max(0.040 * L, 0.5 * mpp), l = 0.5 * L;
    const bool nera = (x < b && y < l) || (y < b && x < l), bianca = (x < b + o && y < l + o) || (y < b + o && x < l + o);
    if (nera) t.r = NERO, t.alb = 0.02;
    else if (bianca) t.r = BIANCO, t.alb = -0.10;
}
bool tinta_gotha(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto esagoni = [&](double u, double v) {
        constexpr double L = 0.60, H = L * 0.8660254;
        double meglio = 9, orlo = 9;
        int ci = 0, cj = 0;
        const int j0 = static_cast<int>(std::floor(v / H));
        for (int j = j0 - 1; j <= j0 + 2; ++j) {
            const double sf = j & 1 ? 0.5 * L : 0.0;
            const int i0 = static_cast<int>(std::floor((u - sf) / L));
            for (int i = i0; i <= i0 + 1; ++i) {
                const double du = u - sf - i * L, dv = v - j * H, d = du * du + dv * dv;
                if (d < meglio) orlo = meglio, meglio = d, ci = i, cj = j; else orlo = std::min(orlo, d);
            }
        }
        switch (static_cast<int>(grana(ci, cj, 1711) * 4.999)) {
            case 0: t.r = NERO, t.alb = 0.10; break;
            case 1: t.r = GRIGIOAZZURRO, t.alb = -0.34; break;
            case 2: t.r = GRIGIOAZZURRO, t.alb = -0.44; break;
            case 3: t.r = GRIGIOVERDE, t.alb = -0.44; break;           // verde nerastro
            default: t.r = METALLO, t.alb = -0.42; break;              // malva nerastro. Una tinta sola per esagono: due a scacchi litigano col retino della luce
        }
        t.lucido = 0.12, t.alb += 0.05 * (trama(u * 1.3, v * 1.3, 1712, 3) - 0.5);
        if (q.mpp < 0.02 && orlo - meglio < 2 * L * std::max(0.004, 0.5 * q.mpp)) t.alb -= 0.05;
    };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.024 : 0.036) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.05 : 0.07;
    };
    auto riga = [&](double d, double largo = 0.005) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.12; };
    const auto& c = s.coda;
    const double my = s.gruppi.empty() ? 2.12 : std::abs(s.gruppi[0].y);
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), k = (a.x_attacco - a.indietro(y) - P.x) / a.corda;
            esagoni(P.x + (alta ? 11 : 27) + (sotto ? 50 : 0), P.y);
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(k - g) * a.corda < std::max(0.014, fine) && q.mpp < 0.05) t.alb += sotto ? -0.04 : 0.03;
            if (alta != sotto) croce_dritta(P.x - (a.x_attacco - a.indietro(y) - 0.44 * a.corda), y - (a.semiapertura - (alta ? 2.10 : 1.55)), 1.50, q.mpp, t);
            if (!sotto && !alta) for (double l : {1.0, -1.0}) {       // l'olio che cola dalle gondole, e il fumo dalla parte dello scarico
                const double d = std::abs(P.y - l * my + 0.35) / 0.55;
                if (d < 1 && P.x < 0.3) t.alb -= 0.10 * (1 - d * d) * liscio(0.3, -0.4, P.x) * trama(P.x * 1.6, P.y * 9, 1713, 2);
            }
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.38 && q.N.z > 0.25) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.05) return t.r = CUOIO, t.alb = -0.08, true;
            }
            if (galleria(s, P)) return t.buco = true;
            const bool fianco = std::abs(q.N.y) > 0.5;
            esagoni(P.x, fianco ? P.z + (P.y > 0 ? 3 : 8) : P.y + (q.N.z > 0 ? 15 : 21));
            t.lucido = 0.20;           // compensato: cuciture, niente centine
            for (double x : {2.95, 1.42, 0.52, -0.62, -2.02, -3.40, -5.00, -6.40}) riga(P.x - x);
            if (fianco && P.x < -0.62 && q.mpp < 0.02) riga(P.z - 0.02, 0.004);
            if (fianco) {
                croce_dritta(P.x + 4.55, P.z - 0.01, 0.62, q.mpp, t);
                const double h = 0.30, u = P.y > 0 ? -P.x : P.x, u0 = P.y > 0 ? 2.42 : -3.50;
                if (scritta(q.altrui ? "0816" : "0811", (u - u0) / h, (P.z + 0.17) / h)) t.r = BIANCO, t.alb = -0.06;
                if (P.x < 1.0 && P.x > -2.0) t.alb -= 0.06 * liscio(0.5, 0.8, trama(P.x * 1.2, P.z * 6, 1714, 3));
            }
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.22, t.lucido = 0.4, true;
            if (k == Tipo::serbatoio && P.z < 1.0) return t.r = METALLO, t.lucido = 0.45, t.alb = 0.02 + 0.10 * (trama(P.x * 5, P.z * 9, 1715, 2) - 0.5), true;
            if (k == Tipo::serbatoio) return esagoni(P.x + 11, P.y), t.lucido = 0.30, true;
            t.r = GRIGIOAZZURRO, t.lucido = 0.34;                    // lamiera chiara: gli 08 di Aviano le hanno quasi bianche [F foto 459-2]
            t.alb = (k == Tipo::radiatore ? 0.10 : 0.16) + 0.07 * (trama(P.x * 6, P.z * 8 + P.y * 5, 1716, 2) - 0.5);
            if (k == Tipo::cofano) {
                for (double x : {0.86, 0.42, -0.16, -0.70}) riga(P.x - x);
                if (std::abs(q.N.y) > 0.4) riga(P.z - 0.18), riga(P.z + 0.44);
                if (trama(P.x * 7 + 5, P.z * 7 + P.y * 5, 1717, 3) > 0.80) t.r = METALLO, t.alb = -0.02;
                t.alb -= 0.24 * liscio(0.45, 0.75, trama(P.x * 1.3, P.z * 7 + P.y, 1718, 3)) * liscio(0.9, -0.6, P.x);      // l'olio va all'indietro
            }
            return true;
        }
        case Mat::gomma: if (q.p->tipo == Tipo::cofano) return t.r = NERO, t.alb = -0.02, true; return false;
        case Mat::persiana: return t.r = GRIGIOAZZURRO, t.alb = 0.02, t.lucido = 0.3, true;
        case Mat::legno: case Mat::metallo: {
            const Tipo k = q.p->tipo;
            if (q.m == Mat::metallo && (k == Tipo::montante || k == Tipo::cabana || k == Tipo::gamba || k == Tipo::ala || k == Tipo::stabilizzatore)) return t.r = GRIGIOAZZURRO, t.lucido = 0.30, t.alb = -0.20 + 0.06 * (trama(P.x * 20, P.z * 5, 1719, 2) - 0.5), true;
            if (q.m == Mat::metallo && k == Tipo::fusoliera) return t.r = GRIGIOVERDE, t.lucido = 0.30, t.alb = -0.10, true;
            return false;
        }
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            t.r = GRIGIOAZZURRO, t.alb = -0.28;
            if (r < 0.055) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - 0.26) < 0.008) t.alb -= 0.10;
            t.alb -= 0.10 * liscio(0.18, 0.30, r) * trama(P.x * 7, P.z * 7, 1720, 2);
            return true;
        }
        case Mat::coda: case Mat::timone: {
            if (q.p->tipo == Tipo::deriva || q.p->tipo == Tipo::timone) {
                esagoni(P.x + 40, P.z + (P.y > 0 ? 0 : 9));
                if (q.mpp < 0.04) for (double z : {0.40, 0.67, 1.14, 1.42}) if (std::abs(P.z - z) < std::max(0.007, fine)) t.alb += 0.05;
                if (q.p->tipo == Tipo::timone) croce_dritta(P.x + 8.50, P.z - 0.78, 0.56, q.mpp, t);
                return true;
            }
            const bool sopra = q.N.z > 0;
            esagoni(P.x + 50, P.y + (sopra ? 0 : 7)), centine(P.y, 0.38, !sopra);
            if (std::abs(P.x - (c.x_stabilizzatore - c.corda_stabilizzatore / 2)) < std::max(0.008, fine)) t.alb -= 0.10;
            return true;
        }
        default: return false;
    }
}
