// La livrea del SIA 7B 5803 della 36ª Squadriglia, inverno 1917-18 (sta dentro pittore.cpp): cassa di compensato tinta di bruno rossiccio e lucidata, cofano di lamiera chiara, tele chiare,
// sui fianchi il 36 scuro, la coccarda, il disco bianco coi tre anelli intrecciati, la sigla e la matricola in bianco con la freccia rossa accanto [F: due fotografie, dossier 54; le tinte sono S]
bool cifre_36(double u, double z) {              // metri: u da sinistra, z dal piede; alte 66 centimetri, il tratto di nove
    static const auto PEZZI = [] {
        std::vector<std::array<double, 4>> r;
        auto arco = [&](double cx, double cz, double rx, double rz, double g0, double g1) {
            for (int i = 0; i < 14; ++i) { const double a = (g0 + (g1 - g0) * i / 14) * GRADI, b = (g0 + (g1 - g0) * (i + 1) / 14) * GRADI; r.push_back({cx + rx * std::cos(a), cz + rz * std::sin(a), cx + rx * std::cos(b), cz + rz * std::sin(b)}); }
        };
        arco(0.18, 0.475, 0.125, 0.135, 160, -80), arco(0.18, 0.185, 0.140, 0.145, 80, -165);
        arco(0.62, 0.185, 0.140, 0.145, 0, 360), arco(0.66, 0.300, 0.180, 0.315, 180, 75);
        return r;
    }();
    for (const auto& s : PEZZI) {
        const double dx = s[2] - s[0], dz = s[3] - s[1], k = std::clamp(((u - s[0]) * dx + (z - s[1]) * dz) / (dx * dx + dz * dz), 0.0, 1.0);
        if (std::hypot(u - s[0] - k * dx, z - s[1] - k * dz) < 0.045) return true;
    }
    return false;
}
bool tinta_sia(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto tela = [&](double u, double v) { t.r = TELA, t.lucido = 0.12, t.alb = 0.00 + 0.08 * (trama(u * 0.9, v * 0.8, 1101, 3) - 0.5); };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.17; };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.035 : 0.050) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.07;
    };
    auto coccarda = [&](double r) { t.r = r > 0.93 ? BIANCO : r > 0.62 ? ROSSO : r > 0.32 ? BIANCO : VERDE, t.alb = t.alb * 0.4 - (t.r.base == BIANCO.base ? 0.03 : 0.02), t.passa *= 0.4; };
    auto cassa = [&] {                             // bruno rossiccio: la venatura corre lungo la fusoliera, i fogli si accostano coi chiodini
        t.r = CUOIO, t.lucido = 0.40, t.alb = -0.03 + 0.15 * (trama(P.x * 1.3, P.z * 10 + P.y * 10, 1102, 3) - 0.5) + 0.05 * (grana(static_cast<int>(std::floor((P.x + 0.10) / 0.93)), P.y > 0, 9) - 0.5);
        for (double x : {0.13, -0.05, -0.92, -1.86, -2.62, -3.55, -4.48, -5.35}) {      // le giunte che si vedono sul disegno [M]
            riga(P.x - x, 0.005);
            if (q.mpp < 0.012 && std::abs(std::abs(P.x - x) - 0.020) < 0.005 && std::abs(std::remainder(P.z + P.y, 0.055)) < 0.006) t.alb -= 0.12;
        }
    };
    const bool fianco = std::abs(q.N.y) > 0.5, sinistro = P.y > 0;
    auto lamiera = [&](double u, double v) {
        t.r = METALLO, t.lucido = 0.42, t.alb = 0.03 + 0.10 * (trama(u * 6, v * 6, 1103, 2) - 0.5);
        if (q.mpp < 0.010) t.alb += 0.04 * std::sin(u * 420) * (1 - q.mpp / 0.010);
    };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (alta && y < 0.065 && c > 0.045 && !(std::abs(c - a.longheroni[0]) * a.corda < 0.035 || std::abs(c - a.longheroni[1]) * a.corda < 0.035)) return t.buco = true;      // le due semiali non si toccano: in mezzo passano tredici centimetri di luce [F]
            tela(P.x + (sotto ? 5 : 0), P.y);
            if (sotto) t.passa = 0.28, t.lucido = 0.05;
            if (sotto && !alta && y > 3.3) t.r = P.y > 0 ? ROSSO : VERDE, t.alb = 0.04;      // rosso a sinistra, verde a destra
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (alta && !sotto) if (const double r = std::hypot(P.x - (a.x_attacco - 0.48 * a.corda), y - 5.10) / 0.62; r < 1) coccarda(r);
            if (P.y < -0.35 && P.y > -1.5 && alta == sotto) t.alb -= 0.15 * liscio(1.5, 0.6, y) * trama(P.x * 1.5, P.y * 8, 1104, 2);      // il fumo dei tronchetti, a destra
            if (!sotto && !alta && y < 0.9 && c > 0.1) t.alb -= 0.09 * trama(P.x * 2, P.y * 9, 5, 2);
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.14 && q.N.z > -0.2) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.11) return t.r = CUOIO, t.alb = -0.20 + 0.05 * std::sin(P.x * 60 + P.y * 40), true;
            }
            cassa();
            if (std::abs(P.x - 0.35) < 0.012) t.r = METALLO, t.alb = -0.06;      // la bandella dove finisce il cofano
            if (fianco) {
                const double dorso = misto(0.24, -0.02, std::clamp((-0.1 - P.x) / 5.5, 0.0, 1.0));      // il corrente alto
                if (std::abs(P.z - dorso) < std::max(0.007, fine)) t.alb += 0.07;
                if (!q.altrui) {
                    const double u = sinistro ? -P.x : P.x, z0 = -0.47;
                    if (cifre_36(u - (sinistro ? 0.30 : -1.14), P.z - z0)) t.r = NERO, t.alb = 0.02, t.lucido = 0.2;
                    else for (int k = 0; k < 8; ++k) if (cifre_36(u - (sinistro ? 0.30 : -1.14) + 0.022 * std::cos(k * PI / 4), P.z - z0 + 0.022 * std::sin(k * PI / 4))) { t.r = TELA, t.alb = -0.10, t.lucido = 0.2; break; }      // il contorno chiaro
                    const double dx = P.x + 2.66, dz = P.z + 0.21;
                    if (const double r = std::hypot(dx, dz) / 0.310; r < 1) {      // i tre anelli intrecciati
                        t.r = BIANCO, t.alb = -0.03, t.lucido = 0.2;
                        for (int k = 0; k < 3; ++k) { const double g = PI / 2 + k * 2 * PI / 3; if (std::abs(std::hypot(dx / 0.310 - 0.36 * std::cos(g), dz / 0.310 - 0.36 * std::sin(g)) - 0.42) < std::max(0.042, fine / 0.31)) t.r = NERO, t.alb = 0.05; }
                    }
                    const double hh = 0.135, us = sinistro ? u : u;
                    if (scritta("S.I.A.-7B", (us - (sinistro ? 3.33 : -4.36)) / (hh * 0.80), (P.z + 0.17) / hh)) t.r = BIANCO, t.alb = -0.02;
                    if (scritta("5803", (us - (sinistro ? 3.60 : -4.10)) / hh, (P.z + 0.37) / hh)) t.r = BIANCO, t.alb = -0.02;
                    const double fx = std::abs(P.x + 4.56), fz = P.z + 0.40;       // la freccia: dice dove si alza la coda [S]
                    if (fz > 0 && fz < 0.36 && fx < (fz > 0.27 ? 0.036 * (0.36 - fz) / 0.09 : 0.011)) t.r = ROSSO, t.alb = 0.02;
                }
                if (const double r = std::hypot(P.x + 1.88, P.z + 0.16) / 0.335; r < 1) coccarda(r);
                for (const auto& [x, z] : {std::pair{-0.42, 0.02}, std::pair{-1.24, -0.21}}) if (const double e = std::hypot(P.x - x, P.z - z); P.z > z - 0.012 && e < 0.095) { t.alb -= e > 0.080 || P.z < z ? 0.0 : 0.22; riga(e - 0.090, 0.005); }      // le staffe: due mezze lune [M]
            }
            if (q.N.z < -0.6) {        // sotto: gli obiettivi delle due macchine, sul fondo dell'osservatore [F: che erano due]
                for (double x : {-1.95, -2.20}) { const double e = std::hypot(P.x - x, P.y); if (e < 0.070) t.r = GRIGIOAZZURRO, t.alb = -0.12, t.lucido = 0.6; riga(e - 0.080, 0.006); }
                t.alb -= 0.14 * liscio(-3.0, 0.3, P.x) * trama(P.x * 1.2, P.y * 9, 1105, 3);
            }
            if (P.y < 0 && P.x > -1.8 && P.z > 0.0) t.alb -= 0.13 * liscio(-1.8, 0.3, P.x) * trama(P.x * 1.5, P.z * 8, 1106, 3);
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            if (k == Tipo::serbatoio) return t.r = METALLO, t.alb = 0.0 + 0.10 * (trama(P.x * 8, P.y * 8, 1107, 2) - 0.5), t.lucido = 0.42, true;
            if (k == Tipo::radiatore) return t.r = OCRA, t.alb = -0.24 + 0.08 * (trama(P.x * 8, P.z * 8 + P.y * 5, 1108, 2) - 0.5), t.lucido = 0.50, true;
            lamiera(P.x, P.z + P.y);
            if (fianco && P.x < 1.90) {
                const bool alta = P.z > 0.16 && P.z < 0.42 && ((P.x > 0.42 && P.x < 1.00) || (P.x > 1.22 && P.x < 1.76)), bassa = P.z > -0.42 && P.z < -0.12 && P.x > 0.50 && P.x < 1.62;      // due file di feritoie: due gruppi in alto, uno lungo in basso [M]
                if (alta || bassa) { const double e = std::remainder(P.x - 0.45, 0.074); if (std::abs(e) < 0.018) t.alb += e > 0 ? 0.07 : -0.32; }
                for (double z : {-0.035, 0.475}) riga(P.z - z, 0.004);
                for (double x : {1.10, 0.36}) riga(P.x - x, 0.004);
                if (q.mpp < 0.010 && std::abs(std::abs(P.z - 0.22) - 0.238) < 0.006 && std::abs(std::remainder(P.x, 0.075)) < 0.006) t.alb -= 0.20;
                if (!sinistro) t.alb -= 0.24 * liscio(1.8, 0.4, P.x) * trama(P.x * 1.5, P.z * 9, 1109, 3) * liscio(0.30, 0.50, P.z);
            }
            t.alb -= 0.16 * liscio(0.45, 0.75, trama(P.x * 1.5, P.z * 7 + P.y * 3, 1110, 3)) * (P.z < 0 ? 1.0 : 0.5);      // olio
            return true;
        }
        case Mat::radiatore: {
            if (q.p->tipo == Tipo::cofano) return t.r = METALLO, t.alb = -0.22 + (std::abs(std::remainder(P.y, 0.022)) < 0.004 ? 0.16 : 0.0), t.lucido = 0.3, true;
            if (q.p->tipo != Tipo::radiatore) return false;
            t.r = METALLO, t.lucido = 0.25, t.alb = -0.16;
            if (q.mpp < 0.012) { const double f = std::floor(P.z / 0.017), a_ = std::remainder(P.y / 0.020 + 0.5 * std::fmod(std::abs(f), 2.0), 1.0), b_ = P.z / 0.017 - f - 0.5; if (std::hypot(a_, b_) < 0.36) t.r = NERO, t.alb = 0.0; else t.r = OCRA, t.alb = -0.34; }
            return true;
        }
        case Mat::vetro: {             // celluloide: due riflessi di sbieco, il resto è aria
            const double e = std::remainder(P.y * 0.8 + P.z - 0.62, 0.30);
            if ((std::abs(e) > 0.005 && std::abs(e - 0.014) > 0.002) || std::fmod(std::abs(P.y * 900 + P.z * 700), 2.0) > 0.45) return t.buco = true;
            t.r = NUBE, t.alb = 0.25, t.passa = 0.3;
            return true;
        }
        case Mat::cilindro: return t.r = METALLO, t.lucido = 0.5, t.alb = -0.04 + 0.12 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5), true;
        case Mat::metallo:
            if (q.p->tipo != Tipo::montante && q.p->tipo != Tipo::cabana && q.p->tipo != Tipo::gamba) return false;
            return t.r = NERO, t.alb = 0.10 + 0.04 * (trama(P.x * 20, P.z * 12, 1111, 2) - 0.5), t.lucido = 0.36, true;       // tubi d'acciaio ovali, scuri nelle fotografie
        case Mat::legno:
            if (q.p->tipo != Tipo::montante) return false;
            return t.r = NERO, t.alb = 0.10 + 0.04 * (trama(P.x * 20, P.z * 12, 1111, 2) - 0.5), t.lucido = 0.36, true;       // sono di tubo anche questi [F]
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            tela(P.x, P.z);
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.15;
            t.alb -= 0.12 * liscio(0.20, 0.32, r) * trama(P.x * 7, P.z * 7, 1112, 2);
            return true;
        }
        case Mat::coda: {
            const bool ritta = std::abs(q.N.y) > 0.7;
            if (ritta) tela(P.x, P.z); else tela(P.x + 9, P.y), t.passa = q.N.z > 0 ? 0.0 : 0.28;
            if (!ritta) centine(P.y, 0.30, q.N.z <= 0); else for (double z : {0.24, 0.47}) riga(P.z - z, 0.005);
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = xt - P.x;
            if (u < 0) tela(P.x, P.z);       // il becco del compensatore è chiaro come la deriva [F: la 5803]
            else t.r = u < 0.26 ? VERDE : u < 0.52 ? BIANCO : ROSSO, t.lucido = 0.16, t.alb = (t.r.base == BIANCO.base ? -0.05 : -0.02) + 0.05 * (trama(P.x * 5, P.z * 5, 1113, 2) - 0.5);
            for (double z : {-0.15, 0.05, 0.47, 0.78}) if (std::abs(P.z - z) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.07;
            return true;
        }
        default: return false;
    }
}
