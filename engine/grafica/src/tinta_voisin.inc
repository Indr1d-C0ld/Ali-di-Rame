// Il Voisin della SIT (sta dentro pittore.cpp): «voisin_sit», il V.1309 della 25ª Squadriglia. Navicella di lamiera nuda con SQUADRIGLIA e la matricola in nero [F: fotografia], tele chiare verniciate e lucide [F],
// ferri grigi; il tricolore del timone e i due colori sotto l'ala bassa sono S. Dossier 62
bool tinta_voisin(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto tela = [&](double u, double v) { t.r = TELA, t.lucido = 0.24, t.alb = 0.02 + 0.08 * (trama(u * 0.9, v * 0.8, 1301, 3) - 0.5); };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.16; };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.035 : 0.050) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.07;
    };
    const bool fianco = std::abs(q.N.y) > 0.5, sinistro = P.y > 0;
    const Tipo k = q.p->tipo;
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            tela(P.x + (sotto ? 5 : 0), P.y);
            if (sotto) t.passa = 0.28, t.lucido = 0.06;
            if (sotto && !alta && y > 4.7) t.r = P.y > 0 ? ROSSO : VERDE, t.alb = 0.04, t.passa = 0.12;
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.013, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (P.x < -0.10 && y < 0.85 && alta == sotto) t.alb -= 0.17 * liscio(0.85, 0.2, y) * trama(P.x * 2, P.y * 8, 1304, 2);      // olio e fumo, fra le due ali
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > -0.30 && apertura(s, P.x, P.y) < 1) return t.buco = true;
            t.r = METALLO, t.lucido = 0.46, t.alb = -0.07 + 0.08 * (trama(P.x * 2.2, P.z * 9 + P.y * 9, 1302, 3) - 0.5) + 0.05 * (trama(P.x * 0.9, P.z * 1.4, 1303, 2) - 0.5);      // alluminio passato a mano, coi giri dello straccio
            for (double x : {2.42, 1.97, 1.36, 0.70, 0.05}) {      // le giunte dei fogli, coi chiodi
                riga(P.x - x, 0.004);
                if (q.mpp < 0.012 && std::abs(std::abs(P.x - x) - 0.018) < 0.005 && std::abs(std::remainder(P.z + P.y, 0.055)) < 0.006) t.alb -= 0.14;
            }
            if (fianco) {
                riga(P.z + 0.835, 0.004);
                if (P.x < 0.98 && P.x > 0.80 && P.z > -0.62 && P.z < -0.44) { riga(P.x - 0.97, 0.005), riga(P.x - 0.81, 0.005), riga(P.z + 0.45, 0.005), riga(P.z + 0.61, 0.005); if (std::hypot(P.x - 0.835, P.z + 0.53) < 0.012) t.alb -= 0.25; }      // lo sportello per frugare fra i serbatoi [S]
                if (!q.altrui) {
                    const double v = sinistro ? -P.x : P.x;
                    const double h1 = 0.092, da1 = sinistro ? -2.18 : 1.28, h2 = 0.150, da2 = sinistro ? -2.02 : 1.42;
                    if (scritta("SQUADRIGLIA", (v - da1) / h1, (P.z + 0.365) / h1) || scritta("V.1309", (v - da2) / h2, (P.z + 0.560) / h2)) t.r = NERO, t.alb = 0.03, t.lucido = 0.25;
                }
            }
            if (P.x < 0.30) t.alb -= 0.24 * liscio(0.42, 0.75, trama(P.x * 1.6, P.z * 7 + P.y * 3, 1305, 3)) * liscio(0.3, -0.8, P.x);      // l'olio che cola dal motore
            if (q.N.z < -0.6 || P.z < -0.80) t.alb -= 0.10 * trama(P.x * 1.2, P.y * 9, 1307, 3);
            return true;
        }
        case Mat::cofano: {
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            if (k == Tipo::radiatore) return t.r = OCRA, t.lucido = 0.45, t.alb = -0.20 + 0.10 * (trama(P.x * 8, P.z * 8 + P.y * 5, 1308, 2) - 0.5), true;
            t.r = METALLO, t.lucido = 0.36, t.alb = -0.04 + 0.08 * (trama(P.x * 5, P.y * 5 + P.z * 5, 1306, 2) - 0.5);
            if (k == Tipo::cofano) t.alb -= 0.10 + 0.24 * liscio(0.42, 0.75, trama(P.x * 2.2, P.z * 7 + P.y, 1309, 3));
            return true;
        }
        case Mat::radiatore: {
            if (k == Tipo::radiatore) {
                const V3 d = P - q.p->cg;
                if (std::abs(d.x) > 0.150 || std::abs(d.z) > q.p->semi.z * 1.10) return t.r = OCRA, t.lucido = 0.55, t.alb = -0.10, true;      // i tubi dell'acqua
                t.r = METALLO, t.lucido = 0.22, t.alb = -0.22 + 0.06 * (trama(P.x * 4, P.z * 3, 1310, 2) - 0.5);
                if (q.mpp < 0.018) t.alb += std::remainder(std::abs(q.N.x) > 0.6 ? P.y + 0.45 * P.z : P.x, 0.022) > 0 ? 0.09 : -0.12;
                return true;
            }
            const double giu = P.z - q.p->cg.z;      // collettore e silenziatore: ferro che si è arroventato e raffreddato cento volte
            t.r = trama(P.x * 5, P.z * 7 + P.y * 5, 125, 2) > 0.5 ? TERRA : CUOIO, t.lucido = 0.12, t.alb = -0.05 + 0.18 * (trama(P.x * 11, P.z * 11 + P.y * 4, 126, 3) - 0.5) - (giu < 0.3 ? 0.04 : 0.0);
            return true;
        }
        case Mat::vetro: {
            if (P.z > -0.4) return t.r = NUBE, t.alb = 0.16, t.lucido = 0.8, true;      // il vetro del faro
            return t.r = CIELO, t.alb = -0.25, t.lucido = 0.6, true;
        }
        case Mat::cilindro: return t.r = NERO, t.lucido = 0.40, t.alb = 0.16 + 0.10 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5) - (q.mpp < 0.02 && std::abs(std::remainder(P.z, 0.11)) < 0.005 ? 0.10 : 0.0), true;
        case Mat::metallo:
            if (k == Tipo::motore || k == Tipo::mozzo || k == Tipo::arma) return false;
            return t.r = GRIGIOAZZURRO, t.alb = -0.04 + 0.05 * (trama(P.x * 20, P.z * 12 + P.y * 9, 1311, 2) - 0.5), t.lucido = 0.38, true;      // tubo d'acciaio verniciato [F: l'acciaio; la vernice è S]
        case Mat::cuoio:
            if (k != Tipo::sedile) return false;
            t.r = OCRA, t.lucido = 0.16, t.alb = -0.06;      // vimini intrecciati
            if (q.mpp < 0.012) { const double u = std::atan2(P.y, P.x - q.p->cg.x) * 0.20 / 0.018, v = P.z / 0.014; t.alb += (static_cast<int>(std::floor(u) + std::floor(v)) & 1) ? 0.10 : -0.14; }
            return true;
        case Mat::disco:
            if (std::abs(P.z - s.carrello.z_asse) > s.carrello.raggio_ruota || P.x > 1) return false;
            tela(P.x, P.z), t.alb -= 0.02 + 0.14 * liscio(0.20, 0.36, std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse)) * trama(P.x * 7, P.z * 7, 1314, 2);
            return true;
        case Mat::coda:
            tela(P.x + 9, P.y), t.passa = q.N.z > 0 ? 0.0 : 0.28;
            centine(P.y, 0.30, q.N.z <= 0);
            return true;
        case Mat::timone: {
            const double u = s.coda.x_deriva - P.x;
            t.r = u < 0.27 ? VERDE : u < 0.55 ? BIANCO : ROSSO, t.lucido = 0.18, t.alb = (t.r.base == BIANCO.base ? -0.05 : -0.02) + 0.05 * (trama(P.x * 5, P.z * 5, 1315, 2) - 0.5);
            if (q.mpp < 0.04 && std::abs(std::remainder(P.z + 0.1, 0.36)) < std::max(0.007, fine)) t.alb -= 0.07;
            return true;
        }
        default: return false;
    }
}
