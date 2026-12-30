// Le due vernici dell'AEG G.IV viste in Italia. La prima: nuvole ardesia e grigio azzurro, croci patenti bordate di bianco, una banda bianca di sbieco dietro il posto di poppa (un 1xx/16 della Kagohl IV, inizio 1918).
// La seconda, per gli altri: esagoni larghi quarantasei centimetri, verde salvia, malva rossiccio, malva bluastro, nero, blu e grigio, picchiettati di una tinta più chiara (1114/16) [F, dossier 59; dove passano le macchie è S]
bool tinta_aeg(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    const bool uno = (q.px + q.py) & 1, due = (q.px + 2 * q.py) & 3;
    auto nuvole = [&](double u, double v) {
        const double n = trama(u * 0.95 + 0.40 * std::sin(v * 1.3), v * 0.95, 1301, 4), k = liscio(0.485, 0.525, n), grani = trama(u * 30, v * 30, 1302, 2);
        if (k > 0.30 + 0.40 * grani) t.r = GRIGIOAZZURRO, t.alb = -0.38;       // una tinta sola: due a scacchi litigano col retino della luce, e il colore cambia da una faccia all'altra
        else t.r = GRIGIOAZZURRO, t.alb = trama(u * 0.6 + 7, v * 0.6, 1303, 2) > 0.54 ? 0.20 : 0.06;      // il chiaro ha due toni, uno più freddo
        t.lucido = 0.14, t.alb += 0.05 * (trama(u * 1.3, v * 1.3, 1304, 3) - 0.5);
    };
    auto esagoni = [&](double u, double v) {
        constexpr double L = 0.46, H = L * 0.8660254;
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
        const int c = static_cast<int>(grana(ci, cj, 1311) * 5.999);
        switch (c) {
            case 0: t.r = due ? GRIGIOVERDE : VERDE, t.alb = due ? 0.02 : 0.05; break;               // verde salvia
            case 1: t.r = uno ? ROSSO : GRIGIOAZZURRO, t.alb = uno ? -0.12 : -0.10; break;           // malva rossiccio
            case 2: t.r = due ? GRIGIOAZZURRO : ROSSO, t.alb = due ? -0.10 : -0.16; break;           // malva bluastro
            case 3: t.r = NERO, t.alb = 0.10; break;
            case 4: t.r = ACQUA, t.alb = -0.14; break;
            default: t.r = GRIGIOAZZURRO, t.alb = 0.05; break;
        }
        t.lucido = 0.12;
        if (q.mpp < 0.030 && trama(u * 34, v * 34, 1312, 2) > 0.66) t.alb += 0.13;                   // spruzzati di una tinta più chiara
        if (orlo - meglio < 2 * L * std::max(0.004, 0.5 * q.mpp) && q.mpp < 0.02) t.alb -= 0.05;
    };
    auto vernice = [&](double u, double v) { if (q.altrui) esagoni(u, v); else nuvole(u, v); };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.030 : 0.045) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.07 : 0.08;
    };
    auto riga = [&](double d, double largo = 0.005) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.14; };
    auto fuliggine = [&](double y0, double largo, double x0) {      // lo scarico, a destra di ogni motore, corre sopra l'ala
        const double d = std::abs(P.y - y0) / largo;
        if (d < 1 && P.x < x0) t.alb -= 0.16 * (1 - d * d) * liscio(x0, x0 - 0.5, P.x) * trama(P.x * 1.6, P.y * 9, 1305, 2);
    };
    const auto& c = s.coda;
    const double my = s.gruppi.empty() ? 2.4 : std::abs(s.gruppi[0].y);
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), k = (a.x_attacco - a.indietro(y) - P.x) / a.corda;
            vernice(P.x + (alta ? 11 : 27) + (sotto ? 50 : 0), P.y);
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(k - g) * a.corda < std::max(0.014, fine) && q.mpp < 0.05) t.alb += sotto ? -0.06 : 0.03;
            if (alta != sotto) croce_tedesca(P.x - (a.x_attacco - a.indietro(y) - 0.46 * a.corda), y - (a.semiapertura - (alta ? 1.95 : 1.45)), {1.45, 0.06}, q.mpp, t);
            if (!sotto && !alta) fuliggine(my - 0.26, 0.5, 0.1), fuliggine(-my - 0.26, 0.5, 0.1);
            if (!alta && sotto && y > 0.80 && y < 1.64) for (double yb : {1.00, 1.44}) if (std::abs(y - yb) < 0.075 && std::abs(P.x - s.bombe.x) < 0.11) t.r = NERO, t.alb = -0.04;      // gli sportelli tondi degli attacchi delle bombe [foto B]
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.45 && q.N.z > 0.25) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.07) return t.r = CUOIO, t.alb = -0.06, true;
            }
            const bool fianco = std::abs(q.N.y) > 0.5;
            // la tela si svolge: sul dorso e sul ventre si misura di traverso, sui fianchi in altezza
            vernice(P.x, fianco ? P.z + (P.y > 0 ? 3 : 8) : P.y + (q.N.z > 0 ? 15 : 21));
            if (P.x > 1.12) {          // il muso è di compensato: cuciture e viti, niente centine
                for (double x : {1.16, 1.62, 2.02}) riga(P.x - x);
                t.lucido = 0.24;
            } else {
                const double e = std::remainder(P.x + 0.21, 0.62);
                if (q.mpp < 0.05 && std::abs(e) < std::max(0.012, fine)) t.alb += 0.05;               // il traliccio sotto la tela
                if (fianco && std::abs(P.z - (s.fusoliera.semialtezza - 0.10)) < std::max(0.010, fine)) t.alb += 0.05;
                if (q.mpp < 0.010 && fianco && P.y > 0 && std::abs(P.z + 0.30) < 0.012 && std::remainder(P.x, 0.05) > 0) t.alb -= 0.14;      // l'allacciatura
            }
            for (double x : {0.50, -0.62, -3.95}) riga(P.x - x);
            if (fianco) {
                if (!q.altrui) {       // la banda bianca, di sbieco: dall'alto davanti al basso dietro
                    const double b = P.x + 2.35 + 0.80 * (0.64 - P.z) / 1.12;
                    if (b < 0.0 && b > -0.40 && P.x > -3.8) t.r = BIANCO, t.alb = -0.02 + 0.05 * (trama(P.x * 2, P.z * 3, 1306, 2) - 0.5);
                }
                croce_tedesca(P.x + 4.38, P.z - 0.16, {0.56, 0.05}, q.mpp, t);
                if (P.x < 1.0 && P.x > -2.2) t.alb -= 0.08 * liscio(0.5, 0.8, trama(P.x * 1.2, P.z * 6, 1307, 3));
            }
            if (q.N.z < -0.6 && P.x > -3.0 && P.x < -2.2 && std::abs(P.y) < 0.34) { riga(std::abs(P.y) - 0.31), riga(P.x + 2.26), riga(P.x + 2.98); }
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.22, t.lucido = 0.4, true;
            if (k == Tipo::radiatore) return t.r = GRIGIOAZZURRO, t.alb = 0.10 + 0.08 * (trama(P.x * 8, P.z * 8 + P.y * 5, 1308, 2) - 0.5), t.lucido = 0.36, true;
            if (k == Tipo::serbatoio && P.z < 1.0) return t.r = METALLO, t.lucido = 0.45, t.alb = 0.02 + 0.10 * (trama(P.x * 5, P.z * 9, 1309, 2) - 0.5), true;
            const double my_ = P.y > 0 ? my : -my;
            if (k == Tipo::serbatoio) nuvole(P.x + 11, P.y); else vernice(P.x + 60, std::abs(q.N.y) > 0.4 ? P.z + (P.y > my_ ? 4 : 13) : P.y);
            t.lucido = 0.34;
            if (k == Tipo::cofano) {   // i pannelli: le giunte, le girelle, il metallo dove la mano consuma la vernice, l'olio che cola
                for (double x : {0.62, 0.10, -0.42, -0.80}) riga(P.x - x);
                if (std::abs(q.N.y) > 0.4) riga(P.z - 0.42), riga(P.z - 0.79);
                if (trama(P.x * 7 + 5, P.z * 7 + P.y * 5, 1310, 3) > 0.80) t.r = METALLO, t.alb = -0.04;
                t.alb -= 0.20 * liscio(0.45, 0.75, trama(P.x * 1.3, P.z * 7 + P.y, 1313, 3)) * (P.y < my_ ? 1.3 : 0.7);
            }
            return true;
        }
        case Mat::gomma: if (q.p->tipo == Tipo::cofano) return t.r = NERO, t.alb = -0.02, true; return false;      // dentro il cofano
        case Mat::persiana: return t.r = GRIGIOAZZURRO, t.alb = -0.10, t.lucido = 0.3, true;
        case Mat::legno: case Mat::metallo: {
            const Tipo k = q.p->tipo;
            if (q.m == Mat::metallo && (k == Tipo::montante || k == Tipo::cabana || k == Tipo::gamba || k == Tipo::ala || k == Tipo::stabilizzatore)) return t.r = GRIGIOAZZURRO, t.lucido = 0.30, t.alb = 0.02 + 0.06 * (trama(P.x * 20, P.z * 5, 1314, 2) - 0.5), true;
            if (q.m == Mat::metallo && k == Tipo::fusoliera) return t.r = GRIGIOVERDE, t.lucido = 0.30, t.alb = -0.02, true;      // il tubo è verniciato di grigio
            return false;
        }
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            t.r = P.z > s.carrello.z_asse ? GRIGIOAZZURRO : ACQUA, t.alb = P.z > s.carrello.z_asse ? 0.08 : -0.08;
            if (r < 0.055) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - 0.29) < 0.008) t.alb -= 0.12;
            t.alb -= 0.16 * liscio(0.18, 0.30, r) * trama(P.x * 7, P.z * 7, 1315, 2);
            return true;
        }
        case Mat::coda: case Mat::timone: {
            if (q.p->tipo == Tipo::deriva || q.p->tipo == Tipo::timone) {
                vernice(P.x + 40, P.z + (P.y > 0 ? 0 : 9));
                if (q.mpp < 0.04) for (double z : {0.35, 0.68, 1.01, 1.34, 1.67, 2.00, 2.30}) if (std::abs(P.z - z) < std::max(0.007, fine)) t.alb += 0.06;
                if (q.p->tipo == Tipo::timone) croce_tedesca(P.x + 6.84, P.z - 0.92, {0.60, 0.05}, q.mpp, t);
                if (q.altrui && q.p->tipo == Tipo::deriva && P.x < -5.4) {       // il numero in bianco sulla deriva [F: 1114/16]
                    const double h = 0.15, u = P.y > 0 ? -P.x : P.x, u0 = P.y > 0 ? 5.56 : -6.36;
                    if (scritta("1114/16", (u - u0) / h, (P.z - 0.78) / h)) t.r = BIANCO, t.alb = 0.0;
                }
                return true;
            }
            const bool sopra = q.N.z > 0;
            vernice(P.x + 50, P.y + (sopra ? 0 : 7)), centine(P.y, 0.28, !sopra);
            if (std::abs(P.x - (c.x_stabilizzatore - c.corda_stabilizzatore / 2)) < std::max(0.008, fine)) t.alb -= 0.10;
            return true;
        }
        default: return false;
    }
}
