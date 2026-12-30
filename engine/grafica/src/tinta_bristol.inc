// La livrea del Bristol (sta dentro pittore.cpp): «bristol_139», il D8084 «S» del 139 Squadron a Villaverla. PC10 sui dorsi, sui fianchi e sulla pinna, rovesci di lino, cofano grigio di fabbrica,
// lettera bianca davanti alla coccarda, nove strisce bianche fino alla coda, matricola bianca sulla pinna e un omino bianco sul cofano [F: fotografia, dossier 58]
bool omino(double x, double y) {
    static constexpr const char* A[]{"...##...", "...##...", "..####.#", ".######.", "#.####..", "#.####..", "..####..", "..####..", ".##..##.", ".##...##", ".#.....#", "##....##"};
    const int i = static_cast<int>((x + 1) * 4), j = static_cast<int>((1 - y) * 6);
    return i >= 0 && j >= 0 && i < 8 && j < 12 && x > -1 && y < 1 && A[j][i] == '#';
}
// La S del D8084: due archi tondi, di pennello largo. x, y in mezze altezze, dal centro
bool esse(double x, double y) {
    x /= 1.12;
    auto arco = [&](double cy, double da, double a) {
        const double g = std::remainder(std::atan2(y - cy, x) - 0.5 * (da + a), 2 * PI), m = 0.5 * (a - da), h = 0.5 * (da + a) + std::clamp(g, -m, m);
        return std::hypot(x - 0.43 * std::cos(h), y - cy - 0.43 * std::sin(h));
    };
    return std::min(arco(0.43, 0.10 * PI, 1.52 * PI), arco(-0.43, -0.90 * PI, 0.52 * PI)) < 0.135;
}
bool tinta_bristol(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto pc10 = [&](double u, double v) { t.r = OCRA, t.lucido = 0.14, t.alb = -0.39 + 0.045 * (trama(u * 0.8, v * 0.7, 1301, 3) - 0.5) + 0.035 * (trama(u * 8, v * 8, 1302, 2) - 0.5); };
    auto lino = [&](double u, double v) { t.r = TELA, t.lucido = 0.05, t.passa = 0.28, t.alb = 0.02 + 0.07 * (trama(u * 0.9, v * 0.8, 1303, 3) - 0.5); };
    auto grigio = [&] { t.r = GRIGIOVERDE, t.lucido = 0.30, t.alb = 0.05 + 0.08 * (trama(P.x * 5, P.z * 6 + P.y * 5, 1304, 3) - 0.5); };
    auto bianco = [&](double lucido) { t.r = BIANCO, t.lucido = lucido, t.alb = -0.06 + 0.05 * (trama(P.x * 6, P.z * 6, 1305, 2) - 0.5); };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.18; };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.030 : 0.040) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.07;
    };
    const bool fianco = std::abs(q.N.y) > 0.5, sinistro = P.y > 0;
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (sotto) lino(P.x + (alta ? 0 : 5), P.y); else pc10(P.x + (alta ? 0 : 5), P.y);
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            const double xm = a.x_attacco - 0.50 * a.corda;
            if (alta && !sotto) coccarda_raf(std::hypot(P.x - xm, y - 4.95) / 0.72, true, t);
            if (!alta && sotto) coccarda_raf(std::hypot(P.x - xm, y - 5.02) / 0.62, false, t);
            if (!alta && y < 0.9 && P.x < 0.1) t.alb -= 0.13 * liscio(0.9, 0.2, y) * trama(P.x * 1.6, P.y * 8, 1306, 2);      // olio e fumo
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.20) {
                if (P.z > 0.435 && std::abs(P.x + 1.22) < 0.46) return pc10(P.x, P.y * 2 + P.z), t.lucido = 0.24, true;      // il collare dell'anello
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.14) return t.r = CUOIO, t.lucido = 0, t.alb = 0.0 + 0.05 * std::sin(P.x * 60 + P.y * 40), true;
            }
            const bool ventre = q.N.z < -0.62;
            if (ventre) lino(P.x, P.y), t.passa = 0.10, t.alb -= 0.05; else pc10(P.x + 3, P.z * 1.2 + P.y);
            if (P.x > -0.30) {                         // davanti, compensato e lamiera a pannelli
                t.lucido = 0.24, t.passa = 0;
                if (fianco) riga(P.x + 0.29), riga(P.x - 0.46), riga(P.z - 0.30);
                if (fianco && q.mpp < 0.010 && std::abs(P.x + 0.27) < 0.005 && std::abs(std::remainder(P.z, 0.07)) < 0.006) t.alb += 0.14;
                if (P.z < 0.35) t.alb -= 0.16 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 1307, 3));
            } else {
                t.lucido = 0.12;
                const Sezione z = [&] {                // i correnti del traliccio sotto la tela
                    const auto& f = s.fusoliera.sezioni;
                    for (std::size_t i = 1; i < f.size(); ++i) if (P.x >= f[i].x) { const double k = (f[i - 1].x - P.x) / (f[i - 1].x - f[i].x); Sezione r = f[i]; r.su = misto(f[i - 1].su, f[i].su, k), r.giu = misto(f[i - 1].giu, f[i].giu, k); return r; }
                    return f.back();
                }();
                if (fianco) for (double k : {z.su - 0.10 * (z.su - z.giu), z.giu + 0.06 * (z.su - z.giu)}) if (std::abs(P.z - k) < std::max(0.010, fine) && q.mpp < 0.04) t.alb += 0.07;
                const double g = std::remainder(P.x + 1.75, 0.58);
                if (fianco && std::abs(g) < std::max(0.009, fine) && q.mpp < 0.03) t.alb += 0.05;
                else if (fianco && std::abs(g) < 0.030 && q.mpp < 0.02) t.alb -= 0.05;
                if (fianco && q.mpp < 0.012 && std::abs(P.z + 0.02) < 0.004 && P.x < -1.8 && std::abs(std::remainder(P.x, 0.055)) < 0.016 && sinistro) t.alb += 0.08;      // l'allacciatura
            }
            // il segno del 139: nove strisce bianche che girano attorno alla fusoliera, dalla coccarda alla coda [F]
            if (P.x < -2.72 && P.x > -4.62 && !ventre) { const double k = (-2.72 - P.x) / 0.216; if (k - std::floor(k) < 0.52) bianco(0.12); }
            if (fianco) {
                if (coccarda_raf(std::hypot(P.x + 2.20, P.z + 0.05) / 0.30, true, t)) return true;
                if (!q.altrui && esse((sinistro ? -P.x - 1.66 : P.x + 1.66) / 0.34, (P.z + 0.06) / 0.34)) bianco(0.12);
            }
            return true;
        }
        case Mat::cofano: {
            if (q.p->tipo == Tipo::arma) return pc10(P.x, P.z), t.lucido = 0.3, true;
            grigio();
            if (q.p->tipo == Tipo::radiatore) return t.alb += 0.04, true;
            riga(P.x - 1.64, 0.006), riga(P.x - 0.50), riga(P.x - 1.06);
            if (fianco) {
                riga(P.z - 0.19), riga(P.z + 0.27);
                if (q.mpp < 0.010 && std::abs(P.z - 0.165) < 0.005 && std::abs(std::remainder(P.x, 0.09)) < 0.006) t.alb += 0.16;
                if (P.z > 0.33 && P.z < 0.47 && P.x > 0.62 && P.x < 1.58) t.alb -= 0.16 * (std::remainder(P.x, 0.055) > 0.0) - 0.05;      // le feritoie
                if (!q.altrui && omino((sinistro ? P.x - 1.22 : 1.22 - P.x) / 0.075, (P.z + 0.02) / 0.115)) return bianco(0.2), true;
            }
            t.alb -= 0.22 * liscio(0.46, 0.76, trama(P.x * 2.2, P.z * 7 + P.y * 3, 1308, 3)) * (P.z < 0 ? 1.0 : 0.4);
            return true;
        }
        case Mat::legno:
            if (q.p->tipo == Tipo::montante || q.p->tipo == Tipo::cabana) {
                t.r = LEGNO, t.lucido = 0.38, t.alb = 0.02 + 0.12 * (trama(P.x * 34 + P.y * 6, P.z * 3, 1309, 2) - 0.5);
                if (std::abs(std::abs(punto(P - q.p->cg, q.p->az)) - q.p->semi.z + 0.10) < 0.018) t.r = METALLO, t.alb = -0.10;
                return true;
            }
            return false;
        case Mat::metallo:
            if (q.p->tipo == Tipo::gamba) return t.r = GRIGIOVERDE, t.alb = -0.02, t.lucido = 0.3, true;
            return false;
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            t.r = BIANCO, t.alb = -0.07;               // chiari, come nella fotografia
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.12;
            t.alb -= 0.10 * liscio(0.20, 0.36, r) * trama(P.x * 7, P.z * 7, 1310, 2);
            return true;
        }
        case Mat::coda: {
            const bool vert = q.p->tipo == Tipo::deriva, sopra = q.N.z > 0;
            if (vert || sopra) pc10(P.x + 9, vert ? P.z : P.y); else lino(P.x + 9, P.y);
            if (!vert) centine(P.y, 0.28, !sopra);
            if (vert && !q.altrui && P.z > 0.20) { const double h = 0.185, u = sinistro ? -P.x : P.x; if (scritta("D8084", (u - (sinistro ? 4.16 : -4.96)) / h, (P.z - 0.36) / h)) bianco(0.1); }
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = (xt - P.x) / 0.615;
            t.r = u < 0.335 ? BLU : u < 0.665 ? BIANCO : ROSSO, t.alb = (t.r.base == BLU.base ? -0.10 : t.r.base == BIANCO.base ? -0.05 : -0.02) + 0.06 * (trama(P.x * 4, P.z * 4, 1311, 2) - 0.5);
            if (std::abs(std::remainder(P.z - 0.05, 0.22)) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.08;
            return true;
        }
        default: return false;
    }
}
