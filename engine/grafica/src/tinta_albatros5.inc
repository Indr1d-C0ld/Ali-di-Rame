// La livrea dell'Albatros D.V (sta dentro pittore.cpp): fuselaggio di betulla verniciata trasparente, muso di lamiera grigioverde, ali a grandi campi verdi e malva, rovesci celesti,
// croci patenti nere coi cinque centimetri di bordo bianco [dossier 46, §4.5 e §5; la spartizione dei campi è S]
struct Croce { double larga, bordo; };
bool croce_tedesca(double x, double y, Croce c, double mpp, Tinta& t) {      // metri dal mezzo. Falso: qui la croce non c'è
    const double l = 0.5 * c.larga, fuori = l + c.bordo;
    if (std::max(std::abs(x), std::abs(y)) > fuori) return false;
    if (patente(x / l, y / l)) return t.r = NERO, t.alb = 0.4 * t.alb + 0.10, t.passa *= 0.3, true;
    if (c.bordo <= 0) return false;
    // il bordo segue la croce tutto attorno: si cerca il nero a cinque centimetri, in sedici direzioni
    const double b = std::max(c.bordo, 0.8 * mpp);
    for (int k = 0; k < 16; ++k) if (const double g = k * PI / 8; patente((x + b * std::cos(g)) / l, (y + b * std::sin(g)) / l)) return t.r = BIANCO, t.alb = 0.4 * t.alb - 0.02, t.passa *= 0.5, true;
    return false;
}
Tinta malva(const Pezza& q) {     // nella tavolozza non c'è: è un retino di grigioazzurro e di bruno, che da un passo si fondono
    Tinta t;
    const bool uno = (q.px + q.py) & 1;
    t.r = uno ? GRIGIOAZZURRO : CUOIO, t.alb = uno ? -0.10 : -0.03;
    return t;
}
bool tinta_albatros5(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto celeste = [&](double u, double v) { t.r = GRIGIOAZZURRO, t.lucido = 0.10, t.alb = 0.24 + 0.07 * (trama(u * 0.9, v * 0.8, 1011, 3) - 0.5); };
    auto campi = [&](double u, double v, double sbieco) {      // tre campi per semiala, tagliati di sbieco: malva, verde, malva
        const double y = std::abs(v) + sbieco * u, onda = 0.05 * std::sin(u * 5 + v);
        const bool verde = v > 0 ? (y + onda > 0.95 && y + onda < 2.65) || y + onda > 4.05 : (y + onda < 0.70) || (y + onda > 2.15 && y + onda < 3.60);
        if (verde) t.r = OLIVA, t.alb = -0.06; else t = malva(q);
        t.lucido = 0.14, t.alb += 0.07 * (trama(u * 1.2, v * 1.2, 1012, 3) - 0.5) + 0.04 * (trama(u * 9, v * 9, 1013, 2) - 0.5);
    };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.035 : 0.050) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.08 : 0.08;
    };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (sotto) celeste(P.x + 5, P.y), t.passa = 0.20; else campi(P.x + (alta ? 0 : 0.6), P.y, alta ? 0.35 : -0.35);
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (alta != sotto) croce_tedesca(P.x - (a.x_attacco - 0.49 * a.corda), y - (a.semiapertura - 0.98), alta ? Croce{1.12, 0.05} : Croce{0.80, 0.05}, q.mpp, t);
            if (!sotto && P.y < 0 && y < 0.9 && c > 0.35) t.alb -= 0.12 * liscio(0.9, 0.3, y) * trama(P.x * 2, P.y * 9, 1014, 2);      // il vapore e l'olio, dietro il radiatore
            return true;
        }
        case Mat::fusoliera: {
            const bool fianco = std::abs(q.N.y) > 0.5;
            if (P.z < -0.30 && P.x < -3.45 && std::abs(P.y) < 0.05) { t.r = OLIVA, t.alb = -0.05, t.lucido = 0.2; return true; }        // la pinna ventrale
            const double xa = P.x - (s.fusoliera.x_abitacolo - 0.52);
            if (bocca(s, P)) return t.buco = true;
            if (xa * xa / (0.52 * 0.52) + P.y * P.y / (0.325 * 0.325) < 1 && P.z > 0.30) return t.r = CUOIO, t.alb = 0.03, true;
            // i fogli di betulla, con la coppale che ha preso il giallo
            t.r = COMPENSATO, t.lucido = 0.36, t.alb = 0.06 + 0.12 * (trama(P.x * 1.6, P.z * 24 + P.y * 24, 1015, 3) - 0.5);
            const double g = std::remainder(P.x - 0.05, 0.86);
            if (std::abs(g) < std::max(0.006, 0.5 * q.mpp)) t.alb -= 0.17;
            else if (std::abs(std::abs(g) - 0.032) < 0.009 && std::remainder(P.z + P.y, 0.055) > 0 && q.mpp < 0.014) t.alb -= 0.10;
            t.alb += 0.05 * (grana(static_cast<int>(std::floor((P.x - 0.05) / 0.86 + 0.5)), P.z > 0 ? 3 : 5, 1016) - 0.5);
            if (std::abs(P.z - 0.04) < std::max(0.005, fine) && P.x > -3.6) t.alb -= 0.10;
            if (fianco) croce_tedesca(P.x + 2.92, P.z - 0.02, {0.46, 0.05}, q.mpp, t);
            if (fianco && P.y > 0) if (const double e = std::hypot(P.x + 0.62, P.z + 0.30); e < 0.075) t.alb -= e < 0.062 ? 0.30 : 0.05;      // la staffa per salire, a sinistra
            if (P.x > -0.2) t.alb -= 0.15 * liscio(0.5, 0.8, trama(P.x * 1.2, P.z * 6, 1017, 3));
            return true;
        }
        case Mat::cofano: case Mat::ogiva: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.24, t.lucido = 0.4, true;
            t.r = GRIGIOVERDE, t.lucido = 0.36, t.alb = 0.10 + 0.07 * (trama(P.x * 6, P.z * 6 + P.y * 6, 1018, 2) - 0.5);
            if (k == Tipo::radiatore) return true;
            if (q.m == Mat::ogiva) { if (trama(std::atan2(P.z, P.y) * 2, P.x * 9, 1019, 2) > 0.74) t.r = METALLO, t.alb = -0.02; return true; }
            if (std::abs(std::remainder(P.x - 0.03, 0.40)) < std::max(0.005, 0.5 * q.mpp)) t.alb -= 0.20;
            if (trama(P.x * 7 + 5, P.z * 7 + P.y * 5, 1020, 3) > 0.80) t.r = METALLO, t.alb = -0.06;       // dove la vernice è saltata
            if (P.x < 1.88 && P.x > 1.30 && P.z > -0.14 && P.z < 0.06 && std::remainder(P.x, 0.075) > 0.016) t.alb -= 0.22;       // le feritoie
            t.alb -= 0.20 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 1021, 3)) * (P.y < 0 ? 1.3 : 0.6);
            return true;
        }
        case Mat::legno: case Mat::metallo: {
            const Tipo k = q.p->tipo;
            if (k != Tipo::montante && k != Tipo::cabana && k != Tipo::gamba) return false;
            return t.r = GRIGIOVERDE, t.lucido = 0.32, t.alb = 0.02 + 0.06 * (trama(P.x * 20, P.z * 5, 1022, 2) - 0.5), true;
        }
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            t.r = OLIVA, t.alb = -0.02;
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.12;
            t.alb -= 0.12 * liscio(0.18, 0.28, r) * trama(P.x * 7, P.z * 7, 1023, 2);
            return true;
        }
        case Mat::coda: case Mat::timone: {
            const bool vert = q.p->tipo == Tipo::deriva || q.p->tipo == Tipo::timone;
            if (vert) {
                t.r = OLIVA, t.lucido = 0.18, t.alb = -0.06 + 0.06 * (trama(P.x * 4, P.z * 4, 1024, 2) - 0.5);
                croce_tedesca(P.x - (s.coda.x_deriva - 0.5 * s.coda.corda_deriva - 0.02), P.z - (0.12 + 0.55 * s.coda.altezza), {0.46, 0.05}, q.mpp, t);      // a cavallo fra deriva e timone
                if (q.p->tipo == Tipo::timone && std::abs(std::remainder(P.z, 0.22)) < std::max(0.006, fine) && q.mpp < 0.04) t.alb -= 0.07;
                return true;
            }
            const bool sopra = q.N.z > 0;
            if (sopra) { if (P.y > 0) t.r = OLIVA, t.alb = -0.06; else t = malva(q); t.alb += 0.06 * (trama(P.x * 3, P.y * 3, 1025, 2) - 0.5); }
            else celeste(P.x + 9, P.y), t.passa = 0.20;
            centine(P.y, 0.225, !sopra);
            return true;
        }
        default: return false;
    }
}
