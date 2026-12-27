// La livrea dello SVA 5 dell'87ª Squadriglia, «la Serenissima» (sta dentro pittore.cpp): compensato verniciato lucido, lamiera nuda sul dorso del muso, tele chiare,
// e sui fianchi la bandiera di Venezia: il leone d'oro in campo rosso, la coccarda, le fiamme che si assottigliano verso la coda [dal profilo a colori della 11779: dossier 44]
int leone(double x, double y) {                  // x, y in −1…1, la testa verso x negativa: 1 oro, 2 oro scuro, 3 le pagine del libro
    static constexpr const char* A[]{
        ".....................##...........",
        "...................####.......##..",
        "....####.........#######.....####.",
        "..##....##.....#####.###....##..#.",
        ".#..####..#...#######.##....#...##",
        ".#.######.#..#####.#####.........#",
        "#.########.#.########.##........##",
        "#.##o#####.######.######.......##.",
        "#.########.#######.####.......##..",
        ".######o##########.##........##...",
        "..o###o###############......##....",
        "...##########################.....",
        "....#########################.....",
        "....#########################.....",
        "...###########################....",
        "..####..########o#############....",
        ".####....######..........#####....",
        "WWWWWW...#####............#####...",
        "WooWWW...####.............##.###..",
        "WWWooW...###.............###..##..",
        "WooWWW...###.............##...##..",
        "WWWWWW..#####...........###..###.."};
    const int i = static_cast<int>(std::floor((x + 1) * 17)), j = static_cast<int>(std::floor((1 - y) * 11));
    if (i < 0 || j < 0 || i > 33 || j > 21) return 0;
    const char c = A[j][i];
    return c == '#' ? 1 : c == 'o' ? 2 : c == 'W' ? 3 : 0;
}
bool tinta_sva(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto tela = [&](double u, double v) { t.r = TELA, t.lucido = 0.16, t.alb = 0.02 + 0.08 * (trama(u * 0.9, v * 0.8, 971, 3) - 0.5); };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.17; };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.035 : 0.050) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.07;
    };
    auto lamiera = [&](double u, double v) {      // alluminio spazzolato
        t.r = METALLO, t.lucido = 0.50, t.alb = 0.08 + 0.13 * (trama(u * 7, v * 7, 972, 2) - 0.5);
        if (q.mpp < 0.010) t.alb += 0.05 * std::sin(u * 420) * (1 - q.mpp / 0.010);
    };
    auto coccarda = [&](double r) { t.r = r > 0.67 ? VERDE : r > 0.34 ? BIANCO : ROSSO, t.alb = t.alb * 0.4 + (t.r.base == BIANCO.base ? -0.02 : -0.02), t.passa *= 0.4; };
    auto cassa = [&]() {                           // il compensato: venatura lungo la fusoliera, vernice da barca
        const double v = trama(P.x * 1.3, P.z * 10 + P.y * 10, 973, 3);
        t.r = COMPENSATO, t.lucido = 0.42, t.alb = -0.12 + 0.18 * (v - 0.5);
        for (double x : {-0.41, -1.95, -2.86, -3.90, -4.85}) {
            riga(P.x - x, 0.005);
            if (q.mpp < 0.012 && std::abs(std::abs(P.x - x) - 0.020) < 0.005 && std::abs(std::remainder(P.z + P.y, 0.055)) < 0.006) t.alb -= 0.12;
        }
    };
    const bool fianco = std::abs(q.N.y) > 0.5, sinistro = P.y > 0;
    auto muso = [&] {                              // sopra il corrente è lamiera, coi bulloncini sul giunto; sotto è cassa
        if (P.z > 0.205) {
            lamiera(P.x, P.y + P.z), riga(P.z - 0.209, 0.004);
            for (double x : {1.44, 0.44, -0.03, -0.405}) riga(P.x - x, 0.004);
            if (q.mpp < 0.010 && std::abs(P.z - 0.228) < 0.006 && std::abs(std::remainder(P.x, 0.060)) < 0.006) t.alb -= 0.20;
            if (P.y > 0 && P.z > 0.33 && P.z < 0.50 && P.x > 0.52 && P.x < 1.36) {      // a sinistra le feritoie
                const double e = std::remainder(P.x - 0.55, 0.095);
                if (std::abs(e) < 0.020) t.alb += e > 0 ? 0.08 : -0.28;
            }
            if (P.y < 0) {                         // a destra sei fori tondi, anneriti
                const double e = std::hypot(std::remainder(P.x - 1.35, 0.17), P.z - 0.50);
                if (P.x > 0.40 && P.x < 1.44) { if (e < 0.050) t.r = NERO, t.alb = 0.0; else riga(e - 0.058, 0.004); }
                t.alb -= 0.26 * liscio(1.45, 0.3, P.x) * trama(P.x * 1.5, P.z * 9, 974, 3) * liscio(0.30, 0.45, P.z);
            }
        } else {
            cassa();
            if (const double e = std::hypot((P.x - 1.0) / 1.5, P.z) ; fianco) riga(e - 0.055, 0.004);      // lo sportellino ovale
        }
    };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            tela(P.x + (sotto ? 5 : 0), P.y);
            if (sotto) t.passa = 0.28, t.lucido = 0.05;
            if (sotto && !alta && y > 2.55) t.r = P.y > 0 ? ROSSO : VERDE, t.alb = 0.04;      // rosso a sinistra, verde a destra
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (alta && !sotto) if (const double r = std::hypot(P.x - (a.x_attacco - 0.48 * a.corda), y - 3.45) / 0.56; r < 1) coccarda(r);
            if (P.y < -0.35 && P.y > -1.4 && alta == sotto) t.alb -= 0.15 * liscio(1.4, 0.6, y) * trama(P.x * 1.5, P.y * 8, 975, 2);      // il fumo dei sei tubi, a destra
            if (!sotto && !alta && y < 0.85 && c > 0.1) t.alb -= 0.08 * trama(P.x * 2, P.y * 9, 5, 2);
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.38 && q.N.z > -0.2) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.15) return t.r = NERO, t.alb = 0.12 + 0.05 * std::sin(P.x * 60 + P.y * 40), t.lucido = 0.3, true;      // il rotolo di cuoio nero
            }
            if (P.x > -0.41) { muso(); return true; }
            cassa();
            if (fianco) {
                const double u = -P.x, z = P.z;
                if (!q.altrui) {
                    const double pu = (u - 2.14) / 0.52, pz = (z + 0.02) / 0.265;      // il campo rosso, orlato d'oro
                    if (const double e = std::max(std::abs(pu), std::abs(pz)); e < 1) {
                        t.r = ROSSO, t.alb = -0.06, t.lucido = 0.24;
                        const double bordo = std::min((1 - std::abs(pu)) * 0.52, (1 - std::abs(pz)) * 0.265);
                        if (bordo < 0.018) t.r = OCRA, t.alb = 0.10;
                        else if (const int k = leone(pu / 0.86, pz / 0.82); k) t.r = k == 3 ? BIANCO : OCRA, t.alb = k == 2 ? -0.20 : k == 3 ? 0.0 : 0.13;
                    }
                    if (u > 3.10 && u < 4.95) {      // le sei code della bandiera, fiamme rosse orlate d'oro
                        const double k = (u - 3.10) / 1.85, h = misto(0.25, 0.10, k), zz = (z + 0.10 - 0.02 * k + 0.018 * std::sin(u * 7.5)) / h;
                        if (std::abs(zz) < 1) {
                            const double g = std::abs(std::remainder(zz * 1.5 - 0.5, 1.0)) * 2, largo = 1 - std::pow(k, 1.6);       // tre fiamme, che finiscono in punta
                            if (g < largo) t.r = g > largo - 0.30 ? OCRA : ROSSO, t.alb = t.r.base == OCRA.base ? 0.10 : -0.06;
                        }
                    }
                    const double hh = 0.115, us = sinistro ? u : -u, u0 = sinistro ? 0.62 : -0.62 - 3.6 * hh;
                    if (scritta("11779", (us - u0) / hh, (z + 0.36) / hh)) t.r = NERO, t.alb = 0.06;
                    if (scritta("S.V.A.", (us - u0) / hh, (z + 0.20) / hh)) t.r = NERO, t.alb = 0.06;
                }
                if (const double r = std::hypot(P.x + 2.90, P.z + 0.10) / 0.255; r < 1) coccarda(r);
                for (const auto& [x, z0] : {std::pair{-1.62, -0.10}, std::pair{-1.60, -0.52}})      // le staffe per salire: due mezze lune
                    if (const double e = std::hypot(P.x - x, P.z - z0); P.z > z0 - 0.012 && e < 0.095) { if (e < 0.080 && P.z > z0) t.r = NERO, t.alb = 0.04; else riga(e - 0.088, 0.005); }
                if (P.x > -1.6 && P.y < 0 && P.z > 0.0) t.alb -= 0.14 * liscio(-1.6, 0.0, P.x) * trama(P.x * 1.5, P.z * 8, 976, 3);
            } else if (q.N.z < -0.6) {           // sotto: le due finestre delle macchine fotografiche, davanti al pilota [F che erano due, dietro il serbatoio]
                for (double x : {-0.84, -1.00}) { const double e = std::hypot(P.x - x, P.y); if (e < 0.055) t.r = GRIGIOAZZURRO, t.alb = -0.14, t.lucido = 0.6; riga(e - 0.064, 0.005); }
            }
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            if (k == Tipo::radiatore) return t.r = OCRA, t.alb = -0.06 + 0.08 * (trama(P.x * 8, P.z * 8 + P.y * 5, 977, 2) - 0.5), t.lucido = 0.50, true;      // ottone
            if (k == Tipo::serbatoio) return t.r = METALLO, t.alb = 0.0 + 0.10 * (trama(P.x * 8, P.y * 8, 978, 2) - 0.5), t.lucido = 0.42, true;
            muso();
            return true;
        }
        case Mat::radiatore: {
            if (q.p->tipo != Tipo::radiatore) return false;
            t.r = METALLO, t.lucido = 0.25, t.alb = -0.16;      // il nido d'ape: tubetti esagonali d'ottone brunito
            if (q.mpp < 0.012) { const double f = std::floor(P.z / 0.017), a_ = std::remainder(P.y / 0.020 + 0.5 * std::fmod(std::abs(f), 2.0), 1.0), b_ = P.z / 0.017 - f - 0.5; if (std::hypot(a_, b_) < 0.36) t.r = NERO, t.alb = 0.0; else t.r = OCRA, t.alb = -0.18; }
            return true;
        }
        case Mat::vetro: {             // vetro piano: due riflessi di sbieco, il resto è aria
            const double e = std::remainder(P.y * 0.8 + P.z - 0.62, 0.30);
            if ((std::abs(e) > 0.005 && std::abs(e - 0.014) > 0.002) || std::fmod(std::abs(P.y * 900 + P.z * 700), 2.0) > 0.45) return t.buco = true;
            t.r = NUBE, t.alb = 0.25, t.passa = 0.3;
            return true;
        }
        case Mat::cilindro: return t.r = METALLO, t.lucido = 0.5, t.alb = -0.04 + 0.12 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5), true;
        case Mat::metallo: {
            const Tipo k = q.p->tipo;
            if (k != Tipo::montante && k != Tipo::cabana && k != Tipo::gamba && k != Tipo::stabilizzatore && !(k == Tipo::fusoliera && std::abs(P.y) > 0.46)) return false;
            t.r = GRIGIOAZZURRO, t.lucido = 0.32, t.alb = 0.03 + 0.07 * (trama(P.x * 20, P.z * 5, 979, 2) - 0.5);      // tutti i tubi smaltati di grigio chiaro
            return true;
        }
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            tela(P.x, P.z);
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.12;
            t.alb -= 0.13 * liscio(0.18, 0.28, r) * trama(P.x * 7, P.z * 7, 980, 2);
            return true;
        }
        case Mat::coda: {
            if (q.p->tipo == Tipo::deriva) {       // verde, col 5 bianco
                t.r = VERDE, t.lucido = 0.18, t.alb = -0.02 + 0.05 * (trama(P.x * 5, P.z * 5, 981, 2) - 0.5);
                const double h = 0.26, u = (sinistro ? 1 : -1) * (-P.x - 5.44) / h;
                if (!q.altrui && scritta("5", u + 0.30, (P.z - 0.24) / h)) t.r = BIANCO, t.alb = 0.0;
                return true;
            }
            tela(P.x + 9, P.y);
            if (q.N.z < 0) t.passa = 0.28;
            centine(P.y, 0.205, q.N.z < 0);
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = xt - P.x;
            t.r = u < 0.215 ? VERDE : u < 0.43 ? BIANCO : ROSSO, t.lucido = 0.16, t.alb = (t.r.base == BIANCO.base ? -0.02 : -0.02) + 0.05 * (trama(P.x * 5, P.z * 5, 982, 2) - 0.5);
            for (int k = 0; k < 5; ++k) if (std::abs(P.z + 0.14 - 0.24 * k) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.07;
            return true;
        }
        default: return false;
    }
}
