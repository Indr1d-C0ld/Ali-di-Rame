// Un colpo nel velivolo: quali pezzi incontra, di che cosa sono fatti, quanto passa, che cosa lascia. La materia sta in materia.cpp; qui c'è l'anatomia.
// Le misure di longheroni, lamiere e tubi sono [S] dove la scheda non le dà: sono scritte accanto a ogni pezzo.

#include <algorithm>

#include "nucleo/anatomia.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
float F(double x) { return static_cast<float>(x); }

// segmento o + d·t, t in [0, 1], contro la scatola del pezzo: entrata, uscita e faccia d'entrata
bool taglia(const Parte& p, V3 o, V3 d, double& t0, double& t1, V3* n = nullptr) {
    const V3 r = o - p.cg;
    t0 = 0, t1 = 1;
    const V3 assi[3]{p.ax, p.ay, p.az};
    const double semi[3]{p.semi.x, p.semi.y, p.semi.z};
    int faccia = -1;
    for (int k = 0; k < 3; ++k) {
        const double a = punto(r, assi[k]), b = punto(d, assi[k]);
        if (std::abs(b) < 1e-9) {
            if (std::abs(a) > semi[k]) return false;
            continue;
        }
        double u = (-semi[k] - a) / b, v = (semi[k] - a) / b;
        if (u > v) std::swap(u, v);
        if (u > t0) t0 = u, faccia = k;
        t1 = std::min(t1, v);
        if (t0 > t1) return false;
    }
    if (n) {
        if (faccia < 0) {              // si parte da dentro: la faccia più di fronte alla corsa
            double m = -1;
            for (int k = 0; k < 3; ++k)
                if (const double c = std::abs(punto(d, assi[k])); c > m) m = c, faccia = k;
        }
        *n = assi[faccia];
    }
    return true;
}
double distanza_segmenti(V3 p, V3 u, V3 q, V3 v, double* dove = nullptr) {   // p+u·s, q+v·t
    const V3 r = p - q;
    const double a = punto(u, u), e = punto(v, v), f = punto(v, r), c = punto(u, r), b = punto(u, v), den = a * e - b * b;
    double s = den > 1e-12 ? std::clamp((b * f - c * e) / den, 0.0, 1.0) : 0.0;
    double t = e > 1e-12 ? (b * s + f) / e : 0.0;
    if (t < 0) t = 0, s = a > 1e-12 ? std::clamp(-c / a, 0.0, 1.0) : 0.0;
    else if (t > 1) t = 1, s = a > 1e-12 ? std::clamp((b - c) / a, 0.0, 1.0) : 0.0;
    if (dove) *dove = s;
    return norma(r + u * s - v * t);
}
bool guscio(Tipo t) { return t == Tipo::fusoliera || t == Tipo::cofano; }   // hanno altri pezzi dentro: entrata e uscita sono due momenti
V3 locale(const Parte& p, V3 r) { return {punto(r, p.ax) / p.semi.x, punto(r, p.ay) / p.semi.y, punto(r, p.az) / p.semi.z}; }

// Quanta resistenza a flessione toglie un foro largo d in un longherone a doppio T, alto h, a quota z dall'asse neutro (−1…1).
// Il legno strappato attorno al foro conta quanto mezzo foro in più
double morso(double z, double d, double h, double b) {
    const double ala_ = 0.24 * h, anima = 0.32 * b, hi = h - 2 * ala_, I0 = (b * h * h * h - (b - anima) * hi * hi * hi) / 12;
    const double dd = std::min(1.5 * d, h), alto = std::min(0.5 * h, std::abs(z) * 0.5 * h + 0.5 * dd), basso = std::max(-0.5 * h, std::abs(z) * 0.5 * h - 0.5 * dd);
    auto I = [&](double x) {           // momento della sezione da 0 a x
        const double y = std::abs(x), k = std::min(y, 0.5 * hi), m = (anima * k * k * k + b * std::max(0.0, y * y * y - k * k * k)) / 3;
        return x < 0 ? -m : m;
    };
    return std::clamp((I(alto) - I(basso)) / I0 * 1.35, 0.0, 1.0);
}
const char* quanto(double resta) { return resta < 0.12 ? "tranciato" : resta < 0.45 ? "quasi tranciato" : resta < 0.85 ? "scheggiato" : "intaccato"; }
}  // namespace

void Velivolo::segna(int i, V3 l, const Palla& q_, Segno s, double largo) {
    auto& p = parti[S(i)];
    if (p.fori.size() >= 96) return;
    Foro f;
    f.u = F(l.x), f.v = F(l.y), f.w = F(l.z), f.sopra = l.z > 0, f.segno = s;
    f.r = F(largo > 0 ? largo : q_.foro() * 0.75);
    const double du = punto(q_.dir, p.ax), dv = punto(q_.dir, p.ay), dw = std::abs(punto(q_.dir, p.az));
    f.lungo = F(std::clamp(q_.foro_lungo() / q_.foro() * (dw < 0.7 ? std::min(3.0, 0.8 / std::max(0.2, dw)) : 1.0), 1.0, 7.0)), f.giro = F(std::atan2(dv, du));
    p.fori.push_back(f);
}

void Velivolo::batti(Botta::Che c, int i, V3 p, V3 dir, double forza, Ambiente& a) {
    if (botte.size() > 400) botte.erase(botte.begin(), botte.begin() + 200);
    botte.push_back({c, tempo, i, p, dir, F(forza), static_cast<std::uint32_t>(a.caso->prossimo() >> 33), a.tira});
}

Velivolo::Esito Velivolo::colpisci(const Colpo& c, double corsa, Ambiente& a) {
    Esito es;
    const V3 rel = q.inversa(c.v - vel), o = in_progetto(c.p);   // conta la velocità rispetto al bersaglio: di coda si perde, di fronte si somma
    Palla b;
    b.v = norma(rel), b.massa = c.massa, b.calibro = c.calibro, b.tipo = c.tipo, b.arde = arde_ancora(c.tipo, c.eta), b.sbanda = c.sbanda;
    if (b.v < 20) return es;
    b.p = o, b.dir = rel * (1 / b.v);
    {   // lontano: esci subito
        const V3 r = o - cg_;
        const double t = std::clamp(-punto(r, b.dir), 0.0, corsa);
        if (norma(r + b.dir * t) > raggio_) return es;
    }
    if (a.meteo) gradi_ = a.meteo->gradi(pos.z), umido_ = piove_ > 0.1 || nube_ ? 1.0 : a.meteo->umido;
    const double E0 = b.energia();
    strada.clear();
    percorri(b, corsa, a, es, 0, -1);
    if (!strada.empty()) strada.push_back({-1, strada.back().a, b.v > 25 ? b.p : strada.back().a, 0, Sorte::passa, false});
    es.energia_ceduta = E0 - b.energia();
    if (b.v > 25) es.esce = true, es.p = in_mondo(b.p), es.v = vel + q.ruota(b.dir * b.v);
    return es;
}

void Velivolo::percorri(Palla& b, double corsa, Ambiente& a, Esito& es, int grado, int salta) {
    static thread_local std::vector<char> visti[2];
    auto& visto = visti[S(grado)];
    visto.assign(parti.size(), 0);
    if (salta >= 0) visto[S(salta)] = 2;
    Casuale& caso = *a.caso;
    for (std::size_t i = 0; i < parti.size(); ++i) {   // si parte da dentro un guscio (una scheggia): il foro d'entrata non c'è
        double t0, t1;
        if (parti[i].attiva && guscio(parti[i].tipo) && !visto[i] && taglia(parti[i], b.p, b.dir * 1e-4, t0, t1)) visto[i] = 1;
    }
    for (int giro = 0; giro < 40 && corsa > 0.002 && b.energia() >= 15; ++giro) {
        const V3 d = b.dir * corsa;
        double presto = 2, fine = 0;
        int chi = -1;
        bool uscita = false;
        V3 n;
        for (std::size_t i = 0; i < parti.size(); ++i) {
            const auto& p = parti[i];
            if (!p.attiva || visto[i] == 2) continue;
            double t0, t1;
            V3 m;
            if (!taglia(p, b.p, d, t0, t1, &m)) {
                if (visto[i] == 1) visto[i] = 2;
                continue;
            }
            const double t = visto[i] == 1 ? t1 : t0;
            if (t < presto) presto = t, fine = t1, chi = static_cast<int>(i), uscita = visto[i] == 1, n = m;
        }
        // cavi, tiranti e tubi: sottili, si colpiscono davvero di rado
        const V3 du = d * std::min(1.0, chi < 0 ? 1.0 : std::max(presto, uscita || guscio(parti[S(chi)].tipo) ? presto : fine));
        const double largo = b.foro_lungo() * 0.5;
        for (auto& f : cavi) {
            if (!f.integro) continue;
            for (std::size_t j = 0; j + 1 < f.punti.size() && f.integro; ++j) {
                double s = 0;
                if (distanza_segmenti(b.p, du, f.punti[j], f.punti[j + 1] - f.punti[j], &s) >= f.diametro / 2 + largo) continue;
                if (f.asta && caso.uniforme() < 0.65) {      // un tubo di diciotto millimetri: il più delle volte resta un foro
                    if (a.cronaca) a.cronaca->scrivi(numero, (f.tipo == Fune::volo ? "forato: " : "forata: ") + f.nome);
                    continue;
                }
                f.integro = false, ++es.parti;
                const V3 qui = b.p + du * s;
                if (a.cronaca) a.cronaca->scrivi(numero, "tranciato: " + f.nome, Evento::Peso::grave);
                batti(f.tipo == Fune::olio ? Botta::Che::olio : f.tipo == Fune::benzina ? Botta::Che::benzina : f.tipo == Fune::acqua ? Botta::Che::acqua : Botta::Che::metallo, f.passa.empty() ? id.fus : f.passa.front(), qui, b.dir, 1, a);
                b.v *= 0.985;
                if (f.tipo == Fune::benzina && caso.uniforme() < innesca(b, true, 0.8, umido_, gradi_)) parti[S(id.fus)].fuoco = std::max(parti[S(id.fus)].fuoco, 0.25);
                if (f.tipo == Fune::acqua) motore_n(f.gruppo).perdita_acqua += 0.22;
            }
        }
        {   // la tavola degli strumenti: un piano davanti al pilota. Chi ci passa spacca quello che trova
            const double xq = scheda_->fusoliera.x_abitacolo - 0.08, den = b.dir.x;
            if (std::abs(den) > 1e-4) {
                const double via = (xq - b.p.x) / den, y = b.p.y + b.dir.y * via - (scheda_->affiancati() ? scheda_->fusoliera.y_pilota : 0.0), z = b.p.z + b.dir.z * via - scheda_->fusoliera.z_pilota;
                const bool aeg = scheda_->bimotore();
                if (via > 0 && via < corsa * std::min(1.0, chi < 0 ? 1.0 : presto) && (!scheda_->gotha() || y > -0.12) && std::abs(y) < (aeg ? 0.62 : scheda_->grande() ? 0.42 : 0.36) && z > 0.24 && z < 0.54 && fori_quadro.size() < 24) {
                    // y, z di ogni strumento, gli stessi posti dove la cabina li disegna; quelli sulle pareti stanno fuori da questo piano
                    static constexpr double HANRIOT[7][2]{{0.257, 0.36}, {0.094, 0.35}, {-0.106, 0.35}, {-0.213, 0.37}, {9, 9}, {-0.077, 0.44}, {9, 9}}, OEFFAG[7][2]{{0.0, 0.487}, {-0.251, 0.36}, {0.251, 0.36}, {-0.345, 0.34}, {9, 9}, {9, 9}, {9, 9}};
                    static constexpr double SAML[7][2]{{0.232, 0.36}, {0.126, 0.357}, {-0.138, 0.357}, {-0.240, 0.363}, {9, 9}, {0.0, 0.429}, {-0.315, 0.36}}, BRANDENBURG[7][2]{{-0.279, 0.36}, {0.0, 0.438}, {0.138, 0.385}, {-0.132, 0.394}, {0.294, 0.388}, {0.232, 0.401}, {-0.209, 0.379}};
                    static constexpr double CAPRONI[13][2]{{-0.007, 0.422}, {0.133, 0.401}, {0.305, 0.388}, {0.386, 0.407}, {-0.239, 0.404}, {-0.121, 0.351}, {-0.121, 0.422}, {0.207, 0.401}, {0.059, 0.401}, {-0.076, 0.351}, {-0.167, 0.351}, {-0.076, 0.422}, {-0.167, 0.422}};
                    static constexpr double AEG[13][2]{{0.381, 0.329}, {0.468, 0.407}, {0.539, 0.413}, {0.356, 0.397}, {0.304, 0.397}, {0.532, 0.310}, {0.121, 0.404}, {0.202, 0.407}, {9, 9}, {0.485, 0.310}, {9, 9}, {9, 9}, {9, 9}};
                    static constexpr double GOTHA[13][2]{{0.037, 0.394}, {0.266, 0.373}, {0.210, 0.307}, {0.452, 0.419}, {0.307, 0.295}, {0.450, 0.298}, {0.398, 0.373}, {0.154, 0.373}, {9, 9}, {0.411, 0.298}, {9, 9}, {9, 9}, {9, 9}};
                    static constexpr double UFAG[7][2]{{-0.279, 0.36}, {0.094, 0.404}, {-0.094, 0.404}, {0.0, 0.447}, {0.283, 0.379}, {0.221, 0.394}, {-0.209, 0.385}};
                    static constexpr double SPAD[7][2]{{0.313, 0.348}, {0.085, 0.341}, {-0.204, 0.348}, {0.244, 0.363}, {0.174, 0.351}, {-0.335, 0.332}, {-0.281, 0.351}};
                    static constexpr double SPAD13[7][2]{{0.301, 0.348}, {-0.227, 0.351}, {0.102, 0.345}, {0.231, 0.358}, {0.174, 0.351}, {-0.137, 0.353}, {-0.087, 0.356}};      // il contagiri a destra, sulla sua mensola
                    static constexpr double CAMEL[7][2]{{0.291, 0.367}, {0.145, 0.361}, {-0.243, 0.351}, {-0.319, 0.342}, {0.232, 0.361}, {0.291, 0.274}, {-0.145, 0.361}};
                    static constexpr double AVIATIK[7][2]{{-0.279, 0.363}, {0.115, 0.407}, {-0.115, 0.407}, {0.0, 0.457}, {0.262, 0.369}, {0.200, 0.388}, {-0.209, 0.385}}, PHONIX[7][2]{{0.260, 0.363}, {0.0, 0.410}, {-0.121, 0.402}, {0.194, 0.382}, {-0.207, 0.385}, {-0.262, 0.366}, {0.111, 0.402}};
                    static constexpr double PHONIX_C[7][2]{{-0.253, 0.376}, {0.162, 0.397}, {-0.162, 0.397}, {-0.074, 0.376}, {0.311, 0.363}, {0.253, 0.376}, {0.0, 0.433}};
                    static constexpr double PHONIX_DUE[7][2]{{0.0, 0.337}, {-0.236, 0.376}, {0.285, 0.371}, {0.0, 0.402}, {0.208, 0.389}, {-0.074, 0.389}, {0.074, 0.389}};
                    static constexpr double NIEUPORT[7][2]{{0.238, 0.372}, {0.0, 0.438}, {-0.134, 0.319}, {-0.247, 0.372}, {9, 9}, {0.155, 0.366}, {9, 9}};
                    static constexpr double POMILIO[7][2]{{-0.183, 0.36}, {0.087, 0.36}, {-0.087, 0.36}, {0.0, 0.404}, {9, 9}, {0.243, 0.354}, {0.183, 0.36}};
                    static constexpr double RE8[7][2]{{0.300, 0.301}, {0.151, 0.302}, {-0.323, 0.301}, {-0.266, 0.377}, {0.283, 0.394}, {0.060, 0.304}, {0.151, 0.399}};
                    static constexpr double BRISTOL[7][2]{{-0.332, 0.245}, {-0.115, 0.32}, {-0.251, 0.373}, {-0.17, 0.404}, {0.291, 0.351}, {0.221, 0.217}, {0.094, 0.32}};
                    static constexpr double SIA[7][2]{{-0.208, 0.360}, {0.0, 0.378}, {-0.119, 0.360}, {0.110, 0.360}, {9, 9}, {0.246, 0.354}, {0.187, 0.360}};
                    static constexpr double SP3[7][2]{{-0.202, 0.353}, {0.111, 0.359}, {-0.111, 0.359}, {0.0, 0.384}, {9, 9}, {0.270, 0.340}, {0.202, 0.353}};
                    static constexpr double VOISIN[7][2]{{-0.204, 0.359}, {0.111, 0.368}, {-0.111, 0.368}, {0.351, 0.375}, {9, 9}, {0.272, 0.353}, {0.204, 0.359}};
                    static constexpr double SCAFO[7][2]{{-0.202, 0.376}, {0.106, 0.385}, {-0.106, 0.385}, {0.000, 0.416}, {9, 9}, {0.268, 0.369}, {0.202, 0.376}};
                    static constexpr double W18[7][2]{{-0.208, 0.394}, {0.110, 0.401}, {-0.110, 0.401}, {0.000, 0.413}, {9, 9}, {0.276, 0.385}, {0.208, 0.394}}, LOHNER[7][2]{{-0.182, 0.351}, {0.102, 0.404}, {-0.102, 0.404}, {0.000, 0.428}, {9, 9}, {-0.182, 0.441}, {0.193, 0.394}};
                    static constexpr double DFW[7][2]{{0.205, 0.364}, {0.095, 0.375}, {-0.095, 0.375}, {0.0, 0.340}, {-0.205, 0.364}, {-0.262, 0.360}, {0.262, 0.360}};
                    static constexpr double SVA[7][2]{{-0.157, 0.372}, {0.096, 0.388}, {0.000, 0.415}, {-0.081, 0.301}, {0.089, 0.294}, {0.166, 0.344}, {-0.088, 0.394}};
                    const bool gr = scheda_->grande(), camel = scheda_->fusoliera.stile == "camel", bristol = scheda_->fusoliera.stile == "bristol";
                    const double(*const quadro)[2] = scheda_->gotha() ? GOTHA : scheda_->bimotore() ? AEG : gr ? CAPRONI : scheda_->fusoliera.stile == "sva" ? SVA : scheda_->fusoliera.stile == "dfw" ? DFW : scheda_->fusoliera.stile == "sia" ? SIA : scheda_->fusoliera.stile == "sp3" ? SP3 : scheda_->voisin() ? VOISIN : scheda_->affiancati() ? LOHNER : scheda_->idro() ? e_italiana(scheda_->nazione) ? SCAFO : W18 : scheda_->fusoliera.stile == "pomilio" ? POMILIO : scheda_->fusoliera.stile == "re8" ? RE8 : bristol ? BRISTOL : scheda_->fusoliera.stile == "ufag" ? UFAG : scheda_->fusoliera.stile == "aviatik" ? AVIATIK : scheda_->phonix_due() ? PHONIX_DUE : scheda_->fusoliera.stile == "phonix" ? PHONIX : scheda_->fusoliera.stile == "phonix_c" ? PHONIX_C : camel ? CAMEL : scheda_->spad13() ? SPAD13 : scheda_->motore.a_v ? SPAD : scheda_->biposto() ? (e_italiana(scheda_->nazione) ? SAML : BRANDENBURG) : scheda_->fusoliera.stile == "nieuport" ? NIEUPORT : scheda_->motore.rotativo ? HANRIOT : OEFFAG;
                    fori_quadro.emplace_back(y, z);
                    for (std::size_t k = 0; k < (gr ? 13u : 7u); ++k) {
                        const auto& dove = quadro[k];
                        if (!quadro_rotto[k] && std::hypot(y - dove[0], 0.8 * (z - dove[1])) < (gr ? (k < 3 || k == 7 || k == 8 ? 0.036 : 0.022) : k == 1 || k == 2 ? 0.052 : 0.032)) {
                            static constexpr const char* NOMI[13]{"l'indicatore della benzina", "il contagiri", "l'altimetro", "l'orologio", "il manometro dell'aria", "il manometro dell'olio", "il termometro dell'acqua", "il contagiri del motore sinistro", "il contagiri del motore destro", "il manometro dell'olio del sinistro", "il manometro dell'olio del destro", "il termometro del sinistro", "il termometro del destro"};
                            quadro_rotto[k] = true;
                            if (a.cronaca) a.cronaca->scrivi(numero, std::string("in frantumi ") + ((camel || bristol || scheda_->fusoliera.stile == "re8") && k == 6 ? "l'anemometro" : aeg && k == 1 ? "il contagiri del motore sinistro" : aeg && k == 5 ? "il manometro dell'olio del sinistro" : aeg && k == 7 ? "il contagiri del motore destro" : aeg && k == 9 ? "il manometro dell'olio del destro" : bristol && k == 3 ? "il termometro dell'acqua" : camel && k == 5 ? "il pulsometro dell'olio" : NOMI[k]));
                        }
                    }
                }
            }
        }
        if (scheda_->fusoliera.stile == "compensato" && std::abs(b.dir.y) > 1e-4) {   // la parete sinistra dell'Oeffag, coi manometri dell'aria e dell'olio
            const double via = (0.36 - b.p.y) / b.dir.y, x = b.p.x + b.dir.x * via - scheda_->fusoliera.x_abitacolo, z = b.p.z + b.dir.z * via;
            if (via > 0 && via < corsa && x > -0.34 && x < -0.12 && z > 0.10 && z < 0.24)
                for (std::size_t k = 4; k < 6; ++k)
                    if (!quadro_rotto[k] && std::abs(x - (k == 5 ? -0.28 : -0.18)) < 0.035) {
                        quadro_rotto[k] = true;
                        if (a.cronaca) a.cronaca->scrivi(numero, k == 4 ? "in frantumi il manometro dell'aria" : "in frantumi il manometro dell'olio");
                    }
        }
        if (chi < 0 || presto >= 1) {
            b.p += d;
            return;
        }
        auto& p = parti[S(chi)];
        const double prima = corsa;
        if (uscita) {                  // esce dal guscio: la seconda pelle
            const V3 e = b.p + d * presto - p.cg;
            visto[S(chi)] = 2;
            const V3 dir0 = b.dir;
            Passaggio r;
            if (p.tipo == Tipo::cofano) r = attraversa(b, Materia::alluminio, 0.0010, n, caso);
            else r = scheda_->compensato() ? attraversa(b, Materia::compensato, 0.0030, n, caso) : attraversa(b, Materia::tela, 0.0006, n, caso);
            const V3 l = locale(p, e);
            if (r.sorte == Sorte::passa) segna(chi, l, b, p.tipo == Tipo::cofano ? Segno::foro : b.ribalta > 0.5 ? Segno::strappo : Segno::foro), batti(p.tipo == Tipo::cofano ? Botta::Che::metallo : guscio(p.tipo) && scheda_->compensato() ? Botta::Che::legno : Botta::Che::tela, chi, p.cg + e, dir0, 0.6, a);
            else segna(chi, l, b, Segno::ammacco);
            b.p = p.cg + e + dir0 * 1e-4, corsa -= prima * presto + 1e-4;
            continue;
        }
        const V3 e0 = b.p + d * presto - p.cg, e1 = b.p + d * fine - p.cg;
        visto[S(chi)] = guscio(p.tipo) ? 1 : 2;
        const double E = b.energia();
        const V3 dir0 = b.dir;
        b.p = p.cg + (guscio(p.tipo) ? e0 + dir0 * 1e-4 : e1);
        corsa -= prima * (guscio(p.tipo) ? presto : fine) + 1e-4;
        ++es.parti;
        const bool preso_ = incontra(chi, b, e0, e1, n, a, es, grado);
        if (!preso_) --es.parti;
        else if (strada.size() < 64) {
            const bool gira = punto(dir0, b.dir) < 0.80, ferma = b.energia() < 15;
            strada.push_back({chi, p.cg + e0, guscio(p.tipo) ? p.cg + e0 : p.cg + e1, F(E - b.energia()), ferma ? Sorte::conficca : gira ? Sorte::rimbalza : Sorte::passa, grado > 0});
        }
        // il metallo rotto fa schegge: corrono avanti, a ventaglio, e colpiscono chi sta dietro
        const bool duro = p.tipo == Tipo::motore || p.tipo == Tipo::arma || p.tipo == Tipo::mozzo;
        if (duro && grado == 0 && E - b.energia() > 450) {
            const int quante = 1 + static_cast<int>(caso.uniforme() * 2.6);
            for (int k = 0; k < quante; ++k) {
                Palla s;
                s.tipo = Munizione::scheggia, s.massa = caso.uniforme(0.0004, 0.0018), s.calibro = std::cbrt(s.massa / 7800 * 1.9), s.v = caso.uniforme(160, 420) * std::sqrt(E / 2500);
                s.p = p.cg + (e0 + e1) * 0.5, s.dir = unita(dir0 + V3{caso.uniforme(-0.6, 0.6), caso.uniforme(-0.6, 0.6), caso.uniforme(-0.6, 0.6)});
                percorri(s, 2.2, a, es, 1, chi);
            }
        }
    }
}

bool Velivolo::incontra(int i, Palla& b, V3 e0, V3 e1, V3 n, Ambiente& a, Esito& es, int grado) {
    auto& p = parti[S(i)];
    if (p.gruppo > 0 && sede.numero != p.gruppo) {     // un pezzo di un altro motore: lo si mette al posto del primo, e valgono le stesse regole
        auto& g = altri[S(p.gruppo - 1)];
        scambia(g);
        const bool va = incontra(i, b, e0, e1, n, a, es, grado);
        return scambia(g), va;
    }
    Casuale& caso = *a.caso;
    auto scrivi = [&](std::string s, Evento::Peso w_ = Evento::Peso::danno) {
        if (a.cronaca) a.cronaca->scrivi(numero, std::move(s), w_);
    };
    const V3 a0 = locale(p, e0), a1 = locale(p, e1), dir = b.dir;
    const double spessore = norma(e1 - e0);
    auto strato = [&](Materia m, double s, V3 nn) {
        const Passaggio r = attraversa(b, m, s, nn, caso);
        es.rimbalzi += r.sorte == Sorte::rimbalza;
        return r;
    };
    // la carica dell'esplosiva scoppia al primo ostacolo che senta: un grammo, basta a strappare tela e centine
    auto scoppio = [&](double prob) {
        if (b.tipo != Munizione::esplosiva || caso.uniforme() > prob) return false;
        const double r = caso.uniforme(0.035, 0.075);
        segna(i, a0, b, Segno::bruciatura, r), p.tela = std::max(0.0, p.tela - 0.04), p.sano = std::max(0.0, p.sano - 0.10), batti(Botta::Che::legno, i, p.cg + e0, -dir, 2, a);
        scrivi("scoppia una pallottola esplosiva: " + p.nome);
        for (auto& f : cavi)
            for (std::size_t j = 0; j + 1 < f.punti.size() && f.integro; ++j)
                if (distanza_segmenti(p.cg + e0, dir * 0.05, f.punti[j], f.punti[j + 1] - f.punti[j]) < 0.05 && caso.uniforme() < 0.4) f.integro = false, scrivi("tranciato: " + f.nome, Evento::Peso::grave);
        b.tipo = Munizione::scheggia, b.massa = 0.004, b.v *= 0.35, b.calibro = 0.011;
        return true;
    };
    auto pelle = [&](V3 l, V3 e, bool entra) {   // tela tesa sulle centine: chi passa di punta fa un tondo, chi passa di traverso un'asola coi bordi a brani
        strato(Materia::tela, 0.0006, p.az);
        segna(i, l, b, b.ribalta > 0.45 || b.tipo == Munizione::scheggia ? Segno::strappo : Segno::foro);
        const double rf = b.foro() * 0.7;
        p.tela = std::max(0.0, p.tela - 0.001 - 0.45 * rf * b.foro_lungo() / std::max(0.05, p.semi.x * p.semi.y));
        batti(Botta::Che::tela, i, p.cg + e, dir, entra ? 0.5 : 0.8 + b.ribalta, a);
        if (p.fuoco <= 0 && caso.uniforme() < (b.tipo == Munizione::scheggia || b.tipo == Munizione::palletta ? 0.02 : 0.16) * innesca(b, false, p.unto * 0.8 + 0.25, std::max(umido_ - 0.4, bagnato), gradi_)) p.fuoco = 0.25, scrivi("la tela prende fuoco: " + p.nome, Evento::Peso::grave);
    };
    switch (p.tipo) {
        case Tipo::ala: case Tipo::stabilizzatore: case Tipo::deriva: case Tipo::alettone: case Tipo::equilibratore: case Tipo::timone: {
            pelle(a0, e0, true);
            if (scoppio(0.7)) return true;
            const bool ala = p.tipo == Tipo::ala;
            const auto& s = p.piano > 0 ? scheda_->superiore : scheda_->inferiore;
            const std::vector<double> xs = ala ? s.longheroni : std::vector<double>{0.35};
            const double h = ala ? 0.058 * s.corda * (xs.size() == 1 ? 1.15 : 1.0) : 0.030, larga = ala ? (xs.size() == 1 ? 0.040 : 0.026) : 0.016;   // longheroni d'abete a doppio T [S]
            for (std::size_t j = 0; j < xs.size(); ++j) {
                const double u = 1 - 2 * xs[j], mezza = (larga / 2 + b.foro() / 2) / p.semi.x;
                if (std::min(a0.x, a1.x) > u + mezza || std::max(a0.x, a1.x) < u - mezza) continue;
                const double corre = std::abs(a1.x - a0.x), t = corre > 1e-6 ? std::clamp((u - a0.x) / (a1.x - a0.x), 0.0, 1.0) : 0.5;
                double perde;
                const double z = std::clamp(misto(a0.z, a1.z, t) * p.semi.z / (h / 2), -1.0, 1.0);
                if (std::abs(punto(dir, p.az)) > 0.75) {   // dall'alto in basso: fora tutte e due le solette, per il largo
                    const Passaggio r = strato(Materia::abete, h * 0.62, p.az);
                    perde = std::min(1.0, 1.25 * b.foro_lungo() / larga * 0.55) * misto(0.4, 1.0, r.grado);
                } else {                                   // di faccia: conta a che altezza lo prende
                    const Passaggio r = strato(Materia::abete, larga, p.ax);
                    perde = morso(z, std::abs(punto(dir, p.ay)) > 0.6 ? b.foro() : b.foro_lungo() * misto(0.6, 1.0, caso.uniforme()), h, larga) * misto(0.4, 1.0, r.grado);
                }
                double* vivo = ala ? &p.giunto.vivo[j] : &p.sano;
                const double prima = *vivo;
                // Un foro conta dove il longherone lavora: massimo agli attacchi, metà in mezzo alla campata, quasi niente a un quinto (trave incastrata [C]); lo sbalzo lavora alla radice.
                // Dove c'è legno d'avanzo la sezione si può mordere senza che l'ala regga meno
                const double fuori = std::clamp((misto(a0.y, a1.y, t) * (p.lato < 0 ? -1 : 1) + 1) / 2, 0.0, 1.0);
                const double lavora = !ala || p.tratto < 0 ? 1.0 : p.tratto < s.campate() ? 0.30 + 0.70 * std::abs(1 - 6 * fuori + 6 * fuori * fuori) : 0.15 + 0.85 * (1 - fuori) * (1 - fuori);
                const double toglie = std::max(0.03 * perde, 1 - (1 - perde) / lavora);
                *vivo = std::max(ala ? 0.02 : 0.05, *vivo * (1 - toglie));
                if (ala) p.giunto.crepa[j] = std::min(1.0, p.giunto.crepa[j] + 0.6 * toglie + 0.05 * perde);
                es.legno = true, segna(i, {u, misto(a0.y, a1.y, t), std::copysign(1.0, a0.z)}, b, Segno::scheggia, 0.6 * b.foro_lungo() + 0.010), batti(Botta::Che::legno, i, p.cg + e0 + (e1 - e0) * t, dir, 0.6 + 2 * perde, a);
                if (prima > 0.03) scrivi(std::string(quanto(std::min(*vivo, 1 - perde))) + " il longherone" + (xs.size() == 2 ? (j == 0 ? " anteriore" : " posteriore") : "") + ": " + p.nome, *vivo < 0.45 ? Evento::Peso::grave : Evento::Peso::danno);
            }
            if (std::abs(std::remainder((p.cg.y + a0.y * p.semi.y) / 0.32, 1.0)) * 0.32 < 0.004 + b.foro_lungo() / 2) {   // centina: listelli d'abete e un'anima di compensato
                strato(Materia::abete, 0.006, p.ay), p.sano = std::max(0.1, p.sano - 0.012 * b.foro_lungo() / 0.008), es.legno = true;
                batti(Botta::Che::legno, i, p.cg + e0, dir, 0.5, a);
            }
            if (b.energia() > 15) pelle(a1, e1, false);
            return true;
        }
        case Tipo::fusoliera: {
            if (p.rada) {               // il traliccio: due listelli di mogano, alto e basso, e fra loro ritti sottili. Il resto è aria [S]
                const double dz = (1 - std::abs(a0.z)) * p.semi.z;
                const bool lungo = dz < 0.030 + b.foro() / 2;
                if (!lungo && caso.uniforme() > 0.06) return true;
                strato(Materia::frassino, 0.035, n), es.legno = true, segna(i, a0, b, Segno::scheggia, 0.010 + 0.5 * b.foro_lungo()), batti(Botta::Che::legno, i, p.cg + e0, dir, 1, a);
                if (lungo) {
                    const double k = std::min(2.5, b.foro_lungo() / 0.008);
                    p.giunto.vivo[0] = std::max(0.05, p.giunto.vivo[0] * (1 - (1 - scheda_->fusoliera.resistenza_perforata) * k)), p.giunto.crepa[0] = std::min(1.0, p.giunto.crepa[0] + 0.12 * k);
                    scrivi(std::string(k > 2 ? "tranciato" : "scheggiato") + " un longherone: " + p.nome);
                } else p.sano = std::max(0.0, p.sano - 0.08), scrivi("scheggiato un ritto: " + p.nome, Evento::Peso::nota);
                return true;
            }
            const bool compensato = scheda_->compensato();
            const Passaggio r = compensato ? strato(Materia::compensato, 0.0030, n) : strato(Materia::tela, 0.0006, n);
            segna(i, a0, b, r.sorte != Sorte::passa ? Segno::ammacco : b.ribalta > 0.45 ? Segno::strappo : Segno::foro);
            batti(compensato ? Botta::Che::legno : Botta::Che::tela, i, p.cg + e0, -dir, 0.7, a);
            p.tela = std::max(0.0, p.tela - 0.0015);
            if (compensato) p.giunto.vivo[0] = std::max(0.05, p.giunto.vivo[0] * (1 - 0.007 * b.foro_lungo() / 0.008));   // il guscio porta con tutta la pelle: ogni foro ne toglie un poco
            if (scoppio(compensato ? 1.0 : 0.7)) return true;
            const double dy = (1 - std::abs(a0.y)) * p.semi.y, dz = (1 - std::abs(a0.z)) * p.semi.z;   // i quattro correnti corrono negli spigoli, 25×25 mm di frassino [S]
            if (std::hypot(dy, dz) < 0.018 + b.foro() / 2) {
                strato(Materia::frassino, 0.025, n);
                const double k = std::min(2.5, b.foro_lungo() / 0.008);
                p.giunto.vivo[0] = std::max(0.05, p.giunto.vivo[0] * (1 - (1 - scheda_->fusoliera.resistenza_perforata) * k)), p.giunto.crepa[0] = std::min(1.0, p.giunto.crepa[0] + 0.12 * k), es.legno = true;
                scrivi(std::string(k > 2 ? "tranciato" : "scheggiato") + " un corrente: " + p.nome);
            }
            return true;
        }
        case Tipo::montante: case Tipo::gamba: case Tipo::pattino: {   // legno pieno, a goccia
            const Passaggio r = strato(p.tipo == Tipo::montante ? Materia::abete : Materia::frassino, std::min(spessore, 0.05), n);
            const double prima = p.sano, perde = std::min(1.0, 1.25 * b.foro_lungo() * misto(0.7, 1.0, caso.uniforme()) / (2 * std::min(0.06, p.semi.x))) * misto(0.35, 1.0, r.grado);
            p.sano = std::max(0.0, p.sano - perde), es.legno = true, p.giunto.crepa[0] = std::min(1.0, p.giunto.crepa[0] + 0.5 * perde);
            segna(i, a0, b, Segno::scheggia, 0.010 + 0.5 * b.foro_lungo()), batti(Botta::Che::legno, i, p.cg + e0, dir, 1 + perde, a);
            scoppio(1.0);
            if (prima > 0.12 && p.sano <= 0.12) scrivi("tranciato: " + p.nome, Evento::Peso::grave);
            else if (prima > 0.5 && p.sano <= 0.5) scrivi("quasi tranciato: " + p.nome);
            else if (prima > 0.12) scrivi("scheggiato: " + p.nome, Evento::Peso::nota);
            return true;
        }
        case Tipo::cabana: case Tipo::asse: {   // tubo d'acciaio: due pareti
            const double D = p.tipo == Tipo::asse ? 0.044 : 0.030, parete = p.tipo == Tipo::asse ? 0.0030 : 0.0012, prima = p.sano;
            const Passaggio r = strato(Materia::acciaio, parete, n);
            if (r.sorte == Sorte::rimbalza) {
                segna(i, a0, b, Segno::striscio, 0.012), p.sano = std::max(0.0, p.sano - 0.03), batti(Botta::Che::metallo, i, p.cg + e0, dir, 1.4, a);
                scrivi("un colpo rimbalza: " + p.nome, Evento::Peso::nota);
                return true;
            }
            const bool due = r.sorte == Sorte::passa && strato(Materia::acciaio, parete, n).sorte == Sorte::passa;
            p.sano = std::max(0.0, p.sano - (due ? 2.0 : 1.0) * 1.15 * b.foro_lungo() / (PI * D)), segna(i, a0, b, r.sorte == Sorte::passa ? Segno::foro : Segno::ammacco), batti(Botta::Che::metallo, i, p.cg + e0, dir, 1, a);
            if (prima > 0.5 && p.sano <= 0.5) scrivi("quasi tranciato: " + p.nome);
            return true;
        }
        case Tipo::motore: nel_motore(i, b, e0, e1, n, a); return true;
        case Tipo::cofano: {   // lamiera d'alluminio, un millimetro
            if (i == id.cerchio) {       // il cerchio di legno: in mezzo c'è solo aria
                const V3 m_ = (e0 + e1) * 0.5;
                if (std::abs(std::hypot(m_.x, m_.y) - p.semi.x) > 0.06) return false;
                strato(Materia::frassino, 0.045, n), p.sano = std::max(0.15, p.sano - 0.30), p.cede = std::min(0.95, p.cede + 0.12), es.legno = true, batti(Botta::Che::legno, i, p.cg + e0, dir, 1, a), scrivi("scheggiato: " + p.nome);
                return true;
            }
            const Passaggio r = strato(Materia::alluminio, 0.0010, n);
            segna(i, a0, b, r.sorte == Sorte::passa ? Segno::foro : Segno::striscio), batti(Botta::Che::metallo, i, p.cg + e0, -dir, 0.6, a);
            scoppio(1.0);
            return true;
        }
        case Tipo::mozzo: strato(Materia::acciaio, 0.012, n), p.sano = std::max(0.1, p.sano - 0.12 * b.schiaccia), batti(Botta::Che::metallo, i, p.cg + e0, -dir, 1.2, a); return true;
        case Tipo::pala: {
            if (caso.uniforme() > 0.22) return false;   // la pala occupa solo una parte del suo disco
            const double r = std::abs(a0.z), grossa = misto(0.050, 0.014, std::clamp(r, 0.0, 1.0));   // noce lamellare: grossa al mozzo, fine in punta
            const Passaggio x = strato(Materia::frassino, grossa, n);
            const double prima = p.sano;
            p.sano = std::max(0.0, p.sano - misto(0.35, 1.0, x.grado) * std::min(1.0, 1.2 * b.foro_lungo() / 0.12 + (r > 0.7 ? 0.08 : 0.02)) * caso.uniforme(0.7, 1.4)), es.legno = true;
            p.giunto.crepa[0] = std::min(1.0, p.giunto.crepa[0] + 0.15), segna(i, a0, b, Segno::scheggia, 0.012 + 0.5 * b.foro_lungo()), batti(Botta::Che::legno, i, p.cg + e0, dir, 1.4, a);
            scoppio(1.0);
            scrivi(std::string(p.sano < 0.3 ? "quasi spezzata" : prima - p.sano > 0.2 ? "scheggiata" : "forata") + " un'elica: " + p.nome);
            return true;
        }
        case Tipo::radiatore: {   // tubetti d'ottone e acqua calda
            strato(Materia::ottone, 0.0030, n), strato(Materia::acqua, 0.04, n);
            motore.perdita_acqua += 0.055 * std::min(3.0, b.foro_lungo() / 0.007), segna(i, a0, b, Segno::foro), batti(Botta::Che::acqua, i, p.cg + e0, dir, 1.6, a);
            scrivi("bucato il radiatore" + suo(), Evento::Peso::grave);
            if (!scheda_->doppia() && std::abs(p.cg.y) < 0.10 && pilota.vivo) pilota.ustioni = std::min(1.0, pilota.ustioni + 0.02);
            return true;
        }
        case Tipo::serbatoio: {
            for (std::size_t k = 0; k < serbatoi.size(); ++k) {
                auto& t = serbatoi[k];
                if (t.parte != i) continue;
                const double livello = t.capienza > 0 ? t.kg / t.capienza : 0, h0 = std::clamp((a0.z + 1) / 2, 0.0, 1.0), h1 = std::clamp((a1.z + 1) / 2, 0.0, 1.0);
                const Passaggio r = strato(Materia::ottone, 0.0008, n);
                if (r.sorte != Sorte::passa) {
                    segna(i, a0, b, Segno::ammacco), scrivi("ammaccato il " + p.nome, Evento::Peso::nota);
                    return true;
                }
                t.buchi.push_back({h0, PI * 0.25 * b.foro() * b.foro_lungo() * 1.1}), batti(Botta::Che::benzina, i, p.cg + e0, -dir, 1, a);
                const double sotto = std::abs(h1 - h0) > 1e-6 ? std::clamp((livello - std::min(h0, h1)) / std::abs(h1 - h0), 0.0, 1.0) : (h0 < livello ? 1.0 : 0.0);
                const Passaggio liq = strato(Materia::benzina, std::max(1e-4, spessore * sotto * std::abs(punto(b.dir, n))), n);
                if (liq.sorte == Sorte::passa && b.energia() > 40 && strato(Materia::ottone, 0.0008, n).sorte == Sorte::passa) t.buchi.push_back({h1, PI * 0.25 * b.foro() * b.foro_lungo() * (1.2 + 1.0 * b.ribalta)});   // uscendo di traverso la lamiera si apre a petali: due pollici e mezzo [R36]
                scrivi("bucato il " + p.nome + (b.ribalta > 0.5 ? ", di traverso" : ""), Evento::Peso::grave);
                if (liq.ceduta > 650 && livello > 0.45 && caso.uniforme() < 0.5) {   // colpo d'ariete: il liquido non si comprime, cedono le saldature
                    p.sano = std::max(0.0, p.sano - caso.uniforme(0.15, 0.45)), t.buchi.push_back({caso.uniforme(0.05, 0.5), caso.uniforme(1.0e-4, 2.6e-4)});
                    scrivi("il colpo d'ariete apre una saldatura: " + p.nome, Evento::Peso::grave);
                }
                if (t.kg > 0.05) {     // nel vuoto sopra la benzina il vapore è pronto; sotto, deve prima uscire
                    const bool secca = h0 > livello || h1 > livello;
                    if (caso.uniforme() < innesca(b, true, secca ? misto(1.0, 0.8, livello) : 0.66, umido_ * 0.4, gradi_)) {
                        if (secca && caso.uniforme() < infiammabile(t.vapore)) scoppia_serbatoio(k, 0.3 * t.kg, 0.0004 * std::min(80.0, (t.capienza - t.kg) / 0.72), a);     // dentro c'era la miscela giusta
                        else p.fuoco = std::max(p.fuoco, 0.35), scrivi("la benzina prende fuoco", Evento::Peso::grave);
                    }
                }
            }
            return true;
        }
        case Tipo::serbatoio_olio: {
            const double pieno = motore.olio0 > 0 ? motore.olio_kg / motore.olio0 : 0;
            if (strato(Materia::ottone, 0.0008, n).sorte != Sorte::passa) return true;
            const double ar = PI * 0.25 * b.foro() * b.foro_lungo() * 1.1;
            buchi_olio.push_back({std::clamp((a0.z + 1) / 2, 0.0, 1.0), ar});
            strato(Materia::olio, std::max(1e-4, spessore * std::min(1.0, pieno)), n);
            if (b.energia() > 40 && strato(Materia::ottone, 0.0008, n).sorte == Sorte::passa) buchi_olio.push_back({std::clamp((a1.z + 1) / 2, 0.0, 1.0), ar});
            batti(Botta::Che::olio, i, p.cg + e0, -dir, 1.6, a), scrivi("bucato il serbatoio dell'olio" + suo(), Evento::Peso::grave);
            return true;
        }
        case Tipo::arma: {
            const double dove = a0.x;  // dietro il castello con l'otturatore, davanti la canna nel manicotto
            const Passaggio r = strato(Materia::acciaio, dove < -0.1 ? 0.004 : 0.0015, n);
            batti(Botta::Che::metallo, i, p.cg + e0, -dir, 1.5, a), segna(i, a0, b, r.sorte == Sorte::passa ? Segno::foro : Segno::ammacco);
            for (auto& ar : armi) {
                if (ar.parte != i) continue;
                if (r.sorte == Sorte::rimbalza || (r.sorte == Sorte::conficca && r.grado < 0.6)) {
                    ar.storta = std::min(1.0, ar.storta + 0.10), scrivi("un colpo ammacca la " + ar.nome, Evento::Peso::nota);
                } else if (dove < -0.1) {
                    strato(Materia::corazza, 0.010, n);
                    if (!ar.inceppata) scrivi("arma fuori uso: " + ar.nome, Evento::Peso::grave);
                    ar.inceppata = true, ar.storta = 1;
                } else {
                    strato(Materia::corazza, 0.007, n);
                    ar.storta = std::min(1.0, ar.storta + 0.45), scrivi("ammaccata la canna: " + ar.nome);
                    if (ar.storta > 0.85 && !ar.inceppata) ar.inceppata = true, scrivi("arma fuori uso: " + ar.nome, Evento::Peso::grave);
                }
            }
            return true;
        }
        case Tipo::munizioni:
            strato(Materia::ottone, 0.004, n);
            for (auto& ar : armi)
                if (ar.nastro == i) {
                    if (caso.uniforme() < 0.5 && !ar.inceppata) ar.inceppata = ar.rotta = true, scrivi("nastro spezzato: " + ar.nome, Evento::Peso::grave);
                    if (ar.colpi > 0 && caso.uniforme() < 0.25 * (b.arde + (b.tipo == Munizione::esplosiva))) p.fuoco = std::max(p.fuoco, 0.3), scrivi("scoppiano le cartucce nella cassetta", Evento::Peso::grave);
                }
            return true;
        case Tipo::ruota: strato(Materia::gomma, 0.012, n), p.sano = std::max(0.3, p.sano - 0.25), segna(i, a0, b, Segno::foro), scrivi("forata la " + p.nome); return true;
        case Tipo::galleggiante: strato(Materia::frassino, 0.005, n), p.sano = std::max(0.25, p.sano - 0.12), segna(i, a0, b, Segno::foro), batti(Botta::Che::legno, i, p.cg + e0, dir, 0.7, a), scrivi("forato il " + p.nome); return true;      // si riempie, e regge meno
        case Tipo::sedile: strato(Materia::alluminio, 0.0010, n), segna(i, a0, b, Segno::foro); return true;
        case Tipo::corpo: {        // che cosa trova dentro lo dice l'anatomia
            const double J = trafitto(i, b, p.cg + e0, a);
            if (J < 0) return false;                    // fra un braccio e il fianco c'è aria
            segna(i, a0, b, Segno::foro), batti(Botta::Che::stoffa, i, p.cg + e0, dir, 0.6, a), batti(Botta::Che::sangue, i, p.cg + e0, dir, std::clamp(J / 500, 0.3, 2.0), a);
            return true;
        }
    }
    return true;
}

// Dentro il motore i pezzi stanno dove stanno: si guarda che cosa c'è lungo la corsa
void Velivolo::nel_motore(int i, Palla& b, V3 e0, V3 e1, V3 n, Ambiente& a) {
    auto& m = motore;
    auto& p = parti[S(i)];
    Casuale& caso = *a.caso;
    auto scrivi = [&](std::string s, Evento::Peso w_ = Evento::Peso::danno) {
        if (a.cronaca) a.cronaca->scrivi(numero, s + suo(), w_);
    };
    const V3 dir0 = b.dir;
    const int nc = static_cast<int>(m.cilindri.size());
    std::uint32_t presi = 0;
    bool carter = false, albero = false, minuto = false, niente = true;
    batti(Botta::Che::metallo, i, p.cg + e0, -b.dir, 1.6, a);
    auto cilindro = [&](int j) {
        if (presi & (1u << j)) return true;
        presi |= 1u << j, niente = false;
        const Passaggio r = attraversa(b, Materia::acciaio, m.rotativo ? 0.0055 : 0.0060, n, caso);   // canna d'acciaio, con le alette o la camicia [S]
        double& s = m.salute[S(j)];
        const std::string chi = std::to_string(j + 1);
        if (r.sorte == Sorte::passa) {
            if (m.cilindri[S(j)]) scrivi("bucato il cilindro " + chi, Evento::Peso::grave);
            m.cilindri[S(j)] = false, s = 0;
            if (caso.uniforme() < 0.10) m.usura = std::max(m.usura, 0.8), scrivi("piegata la biella del cilindro " + chi, Evento::Peso::grave);
        } else {
            const double prima = s;
            s = std::max(0.0, s - (r.sorte == Sorte::rimbalza ? 0.12 : 0.35 + 0.35 * r.grado));
            scrivi(r.sorte == Sorte::rimbalza ? "un colpo rimbalza sul cilindro " + chi : "ammaccato il cilindro " + chi + ", perde colpi", r.sorte == Sorte::rimbalza ? Evento::Peso::nota : Evento::Peso::danno);
            if (prima > 0.15 && s <= 0.15) m.cilindri[S(j)] = false, s = 0, scrivi("il cilindro " + chi + " tace", Evento::Peso::grave);
        }
        if (!m.rotativo && m.acqua0 > 0 && r.sorte != Sorte::rimbalza) m.perdita_acqua += 0.09, batti(Botta::Che::acqua, i, p.cg + e0, -dir0, 1.2, a), scrivi("perde acqua dalla camicia");
        return b.energia() > 30 && r.sorte != Sorte::rimbalza;
    };
    auto basamento = [&] {
        if (carter) return true;
        carter = true, niente = false;
        const Passaggio r = attraversa(b, m.rotativo ? Materia::acciaio : Materia::alluminio, 0.006, n, caso);
        if (r.sorte != Sorte::passa) {
            scrivi("un colpo rimbalza sul motore", Evento::Peso::nota);
            return b.energia() > 30 && r.sorte == Sorte::passa;
        }
        m.perdita_olio += 0.020 * b.foro_lungo() / 0.008 + (m.rotativo ? 0 : 0.012), batti(Botta::Che::olio, i, p.cg + e0, -dir0, 1.5, a), scrivi("perde olio dal carter", Evento::Peso::grave);
        return b.energia() > 30;
    };
    auto manovelle = [&] {
        if (albero) return true;
        albero = true, niente = false;
        const Passaggio r = attraversa(b, Materia::corazza, 0.022, n, caso);
        if (r.grado > 0.25) m.usura = std::min(1.0, m.usura + 0.30 + 0.5 * r.grado), scrivi("ferita una biella: il motore batte", Evento::Peso::grave);
        return b.energia() > 30;
    };
    auto accessorio = [&] {           // dietro, stretti: carburatore, magneti, pompe
        if (minuto) return true;
        minuto = true, niente = false;
        const double x = caso.uniforme();
        attraversa(b, Materia::alluminio, 0.004, n, caso);
        if (x < 0.36) {
            if (m.carburatore) m.carburatore = false, scrivi("colpito il carburatore: il motore si spegne", Evento::Peso::grave);
            if (caso.uniforme() < innesca(b, true, 1.0, umido_ * 0.4, gradi_)) p.fuoco = std::max(p.fuoco, 0.25), scrivi("prende fuoco il motore", Evento::Peso::grave);
        } else if (x < 0.68) {
            const std::size_t j = caso.uniforme() < 0.5 ? 0 : 1;
            if (m.magneti[j]) m.magneti[j] = false, scrivi("colpito un magnete", Evento::Peso::grave);
        } else if (x < 0.86 || m.acqua0 <= 0) m.perdita_olio += 0.035, m.olio_p0 *= 0.45, batti(Botta::Che::olio, i, p.cg + e0, -dir0, 1.4, a), scrivi("colpita la pompa dell'olio", Evento::Peso::grave);
        else m.perdita_acqua += 0.12, scrivi("colpita la pompa dell'acqua", Evento::Peso::grave);
        return b.energia() > 30;
    };
    constexpr int PASSI = 9;
    for (int k = 0; k < PASSI; ++k) {
        const V3 r = e0 + (e1 - e0) * ((k + 0.5) / PASSI);
        bool va = true;
        if (m.rotativo) {
            const double y = r.y, z = r.z, d = std::hypot(y, z), dietro = r.x / p.semi.x;
            if (dietro < -0.55 && d < 0.24) va = caso.uniforme() < 0.45 ? accessorio() : true;
            else if (d < 0.10) va = basamento() && manovelle();
            else if (d < 0.17) va = basamento();
            else if (d < 0.47 && std::abs(dietro) < 0.45) {
                const double g = (std::atan2(y, z) + fase_) / (2 * PI) * nc, j = std::round(g), scarto = std::abs(g - j) * 2 * PI / nc * d;
                if (scarto < 0.068) va = cilindro(((static_cast<int>(j) % nc) + nc) % nc);
            }
        } else if (scheda_->motore.a_v) {      // due file: in mezzo il carburatore, dietro magneti e pompe
            const double x = r.x / p.semi.x, z = r.z + p.cg.z - scheda_->motore.z_albero;       // dall'asse dell'albero
            if (x < -0.80) va = caso.uniforme() < 0.55 ? accessorio() : true;
            else if (m.riduzione != 1 && x > 0.80 && std::hypot(r.y, z - 0.07) < 0.17) {      // la scatola del riduttore: alluminio, e dietro i denti
                niente = false;
                va = attraversa(b, Materia::alluminio, 0.008, n, caso).sorte == Sorte::passa;
                if (va && !m.scollegato && b.energia() > 300 && caso.uniforme() < 0.6) {
                    if (m.riduttore >= 1) scrivi("un colpo negli ingranaggi del riduttore", Evento::Peso::grave);
                    m.riduttore = std::min(m.riduttore, 0.75) - caso.uniforme(0.0, 0.25), m.perdita_olio += 0.008, va = false;
                }
            } else if (std::hypot(r.y, z) < 0.15) va = basamento() && (std::hypot(r.y, z) < 0.06 && caso.uniforme() < 0.5 ? manovelle() : true);
            else for (int fila : {1, -1}) {
                const double sa = std::sin(scheda_->motore.mezzo_angolo * GRADI), ca = std::cos(scheda_->motore.mezzo_angolo * GRADI), lungo_ = fila * r.y * sa + z * ca, fianco = fila * r.y * ca - z * sa;
                const int meta = nc / 2;
                const double g = (0.86 - x) / 1.66 * meta - 0.5, j = std::round(g), da = m.acqua0 > 0 ? 0.14 : 0.28, a_ = m.acqua0 > 0 ? 0.44 : 0.68;      // quelli ad aria hanno canne lunghe e staccate
                if (lungo_ < da || lungo_ > a_ || std::abs(fianco) > 0.082) continue;
                if (j < 0 || j >= meta || std::abs(g - j) >= 0.42) continue;
                const std::uint32_t prima_ = (1u << meta) - 1, altra = fila > 0 ? prima_ << meta : prima_;
                if ((presi & altra) && !(presi & (((prima_ << meta) | prima_) ^ altra))) {        // per arrivare all'altra fila deve uscire dalla prima: canna, camicia, blocco
                    if (attraversa(b, Materia::acciaio, 0.0060, n, caso).sorte != Sorte::passa || attraversa(b, Materia::alluminio, 0.012, n, caso).sorte != Sorte::passa) { va = false; break; }
                }
                va = cilindro(static_cast<int>(j) + (fila > 0 ? 0 : meta));
            }
            if (va && std::abs(r.y) < 0.09 && z > 0.17 && z < 0.34 && std::abs(x) < 0.35 && caso.uniforme() < 0.35) va = accessorio();
        } else {
            const double x = r.x / p.semi.x, z = r.z / p.semi.z;
            if (x < -0.80) va = caso.uniforme() < 0.55 ? accessorio() : true;
            else if (z > 0.02) {
                const double g = (0.92 - x) / 1.72 * nc - 0.5, j = std::round(g);
                if (j >= 0 && j < nc && std::abs(g - j) < 0.39 && std::abs(r.y) < 0.085) va = cilindro(static_cast<int>(j));
                else if (r.y > 0.10 && z < 0.4 && std::abs(x) < 0.35 && caso.uniforme() < 0.25) va = accessorio();
            } else if (std::abs(r.y) < 0.17) va = basamento() && (std::abs(z + 0.25) < 0.22 && std::abs(r.y) < 0.07 && caso.uniforme() < 0.5 ? manovelle() : true);
        }
        if (!va) break;
    }
    if (niente) scrivi("un colpo passa fra i cilindri", Evento::Peso::nota);
}

void Velivolo::pressione(V3 centro, double kg, Ambiente& a) {
    const double w3 = std::cbrt(kg);
    bool detto = false;
    for (std::size_t k = 0; k < id.toraci.size(); ++k) {       // chi è a bordo lo scoppio lo sente nel petto, come chi sta a terra
        Pilota& u = uomo(static_cast<int>(k));
        if ((k && id.toraci[k] < 0) || !u.presente || !u.vivo || !a.caso) continue;
        const double kpa = sovrapressione(std::max(0.15, norma(in_mondo(parti[S(id.toraci[k])].cg) - centro)), kg);
        const char* fine = kpa > 34 ? scoppio_addosso(u, kpa, kg, *a.caso) : nullptr;
        if (!fine) continue;
        u.vivo = false, u.coscienza = 0, u.causa = fine;
        if (a.cronaca) a.cronaca->scrivi(numero, std::string(nome_uomo(static_cast<int>(k))) + " è morto: " + fine, Evento::Peso::fine);
    }
    for (auto& p : parti) {
        if (!p.attiva || p.interna) continue;
        const V3 r = in_mondo(p.cg) - centro;
        const double Z = std::max(0.4, norma(r)) / w3;               // distanza ridotta, m/kg^⅓
        const double kpa = 100 * (0.84 / Z + 2.7 / (Z * Z) + 7.0 / (Z * Z * Z));   // Sadovskij
        if (kpa < 5) continue;
        const double t = liscio(6, 60, kpa);
        if (p.tela > 0.5 && p.tela - 0.8 * t <= 0.5 && !detto) detto = true, a.cronaca ? a.cronaca->scrivi(numero, "l'onda d'urto strappa la tela: " + p.nome) : void();
        p.tela = std::max(0.0, p.tela - 0.8 * t), p.sano = std::max(0.0, p.sano - 0.7 * liscio(30, 180, kpa));
        if (p.tipo == Tipo::ala) p.giunto.crepa[0] = std::min(1.0, p.giunto.crepa[0] + 0.3 * liscio(20, 90, kpa)), p.giunto.crepa[1] = std::min(1.0, p.giunto.crepa[1] + 0.3 * liscio(20, 90, kpa));
        // impulso: qualche millisecondo di pressione sulla faccia esposta
        vel += unita(r) * std::min(1.5, kpa * 1000 * 4 * p.semi.x * std::max(p.semi.y, p.semi.z) * 0.002 / massa_);
    }
}

// Un pezzo nostro sulla linea di tiro: la coda, i montanti, l'ala. Chi sta dietro lo sa a memoria, e lì non spara
bool Velivolo::copre(V3 da, V3 verso, double gioco, int posto) const {
    const int sta = !scheda_->larga() ? id.abitacolo : posto == 2 ? id.castello : id.prua;      // il tronco in cui è in piedi non gli dà noia
    for (const auto& p : parti) {
        if (!p.attiva || p.interna || p.rada || p.tipo == Tipo::arma || p.tipo == Tipo::munizioni || (p.tipo == Tipo::corpo && p.posto == posto) || p.tipo == Tipo::sedile || static_cast<int>(&p - parti.data()) == sta) continue;
        const V3 r = da - p.cg, o{punto(r, p.ax), punto(r, p.ay), punto(r, p.az)}, d{punto(verso, p.ax), punto(verso, p.ay), punto(verso, p.az)};
        double t0 = 0, t1 = 12;
        const double oo[3]{o.x, o.y, o.z}, dd[3]{d.x, d.y, d.z}, ss[3]{p.semi.x + gioco, p.semi.y + gioco, p.semi.z + gioco};
        bool fuori = false;
        for (int k = 0; k < 3 && !fuori; ++k) {
            if (std::abs(dd[k]) < 1e-6) { fuori = std::abs(oo[k]) > ss[k]; continue; }
            const double a = (-ss[k] - oo[k]) / dd[k], b = (ss[k] - oo[k]) / dd[k];
            t0 = std::max(t0, std::min(a, b)), t1 = std::min(t1, std::max(a, b));
        }
        if (!fuori && t0 < t1) return true;
    }
    return false;
}

void Velivolo::brandeggia(Arma& m, double dt, Ambiente& a) {
    if (!in_se(m.posto) || !parti[S(m.parte)].attiva || imbracciato(m.posto)) return;      // una cosa alla volta
    const Pilota& chi = uomo(m.posto);
    const V3 mira = m.posto == 2 ? comandi.mira_poppa : comandi.mira;
    const double braccia = std::max(0.15, chi.forza_braccia()), svelto = 2.6 * braccia * chi.coscienza / (1 + 0.8 * std::max(0.0, std::abs(carico - 1) - 0.4)) * (1 - 0.35 * liscio(30, 55, velocita));   // rad/s: l'aria e i g pesano sulla canna [S]
    const V3 d = norma(mira) > 1e-6 ? unita(mira) : m.asse();
    const double voluto = std::atan2(d.y, d.x), giro = m.perni.size() == 1 || (m.perni.size() == 2 && !m.sostegno && ritto <= 0.85) ? std::clamp(voluto, -2.05, 2.05) : voluto, alzo = std::clamp(std::asin(std::clamp(d.z, -1.0, 1.0)), -0.62, 1.30);      // con un treppiede solo, o da seduti, all'indietro non si va
    if (m.porta > 0) {                 // due mani e quattordici chili, in piedi nel vento
        if ((m.porta -= dt * braccia) > 0) return;
        m.porta = 0, m.sostegno = 1 - m.sostegno, m.perno = m.perni[S(m.sostegno)], m.giro = m.sostegno ? PI : 0.0, m.alzo = 0.25;
        parti[S(m.parte)].cg = m.perno, parti[S(m.parte)].giunto.pos = m.perno;
    } else if (m.perni.size() == 2 && !m.arriva(giro) && ritto > 0.85) {
        if (m.sostegno ? std::abs(giro) < 1.2 : true) m.porta = 2.6;
        if (m.porta > 0 && a.cronaca) a.cronaca->scrivi(numero, std::string(nome_uomo(m.posto)) + (m.sostegno ? " riporta la mitragliatrice a prua" : " porta la mitragliatrice sul sostegno di dietro"), Evento::Peso::nota);
    }
    m.giro = std::remainder(m.giro + std::clamp(std::remainder(giro - m.giro, 2 * PI), -svelto * dt, svelto * dt), 2 * PI);
    m.alzo += std::clamp(alzo - m.alzo, -0.8 * svelto * dt, 0.8 * svelto * dt);
    m.bocca = m.culla() + m.asse() * 0.72;
    // le mani: caricatore nuovo, o un colpo che non vuole uscire
    if (m.mani > 0) {
        if ((m.mani -= dt * braccia) > 0) return;
        if (m.inceppata) m.inceppata = false, a.cronaca ? a.cronaca->scrivi(numero, std::string(nome_uomo(m.posto)) + " libera la mitragliatrice", Evento::Peso::nota) : void();
        else m.dentro = std::min(m.caricatore, m.colpi);
    } else if (m.inceppata) m.mani = a.caso->uniforme(3.5, 9.0);
    else if (m.caricatore > 0 && m.dentro <= 0 && m.colpi > 0) m.mani = m.caricatore > 150 ? 9.0 : 4.0;
}

bool Velivolo::sgancia(Bomba& b, Ambiente& a) {
    const bool leva = comandi.bombe && !leva_;
    leva_ = comandi.bombe;
    const int r = bombe > 0 ? trova("rastrelliera delle bombe") : -1;
    if (!leva || r < 0 || !parti[S(r)].attiva || !(comandabile() || c_e_osservatore())) return false;
    const auto& s = scheda_->bomba(--bombe);         // parte l'ultima appesa
    const V3 da = parti[S(r)].cg + (scheda_->bombe_sotto_ali ? V3{0, (bombe % 2 ? 1 : -1) * (1.05 + 0.24 * (bombe / 2)), 0} : scheda_->bombe_ai_fianchi ? V3{0, (bombe % 2 ? -1 : 1) * (scheda_->fusoliera.semilarghezza + 0.12), -0.10 * (bombe / 2)} : V3{0, 0, -0.15});      // sotto le ali: una di qua e una di là, da quelle di fuori
    b.p = in_mondo(da), b.v = velocita_punto(da), b.kg = s.kg, b.che = s.che, b.esplosivo = s.esplosivo;
    pesa_bombe();
    if (a.cronaca) a.cronaca->scrivi(numero, s.che == Ordigno::incendiaria ? (bombe > 0 ? "via un'incendiaria" : "via l'ultima incendiaria") : bombe > 0 ? "via una bomba" : "via l'ultima bomba", Evento::Peso::nota);
    return true;
}

void Velivolo::pesa_bombe(bool sposta) {
    const int r = trova("rastrelliera delle bombe");
    if (r < 0 || scheda_->carichi.empty()) return;
    const auto& s = *scheda_;
    const auto& c = s.carichi[S(std::max(0, s.carico))];
    const double regola = s.carichi[0].fronte(s.carichi[0].quante());
    parti[S(r)].massa = c.peso(bombe) + 2.0;
    parti[S(r)].cda.x = s.bombe.resistenza * (0.30 + 0.70 * c.fronte(bombe) / std::max(1e-6, regola));       // le guide restano, le bombe no
    ricalcola_masse(sposta);
}

double Velivolo::bagliore() const {
    if (rottame) return 0;
    double k = 0;
    for (int n = 0; n < quanti_motori(); ++n) {
        const auto& m = motore_n(n);
        if (const double g = m.giri / std::max(1.0, m.giri0); g > 0.25 && comandi.contatto && !comandi.escluso[S(n)]) k = std::max(k, std::min(1.0, g) * (0.12 + 0.88 * comandi.manetta * m.resa()));
    }
    return k * (scheda_->tagliafiamma ? 0.12 : 1.0);
}

bool Velivolo::in_fase() const {
    for (const auto& m : armi) if (!m.mobile && m.serve() && m.in_fase(giri_minuto()) > 0.98) return true;
    return false;
}

std::vector<Colpo> Velivolo::spara(double dt, Ambiente& a) {
    std::vector<Colpo> via;
    if (!rottame) for (auto& f : moschetti) maneggia(f, dt, a, via);
    for (auto& m : armi) {
        m.attesa -= dt, m.calore = std::max(0.0, m.calore - dt * 0.05);
        if (m.mobile) brandeggia(m, dt, a);
        else if (m.si_libera() && comandi.da_se && comandabile() && pilota.forza_braccia() > 0.2) {   // la mano lascia il gas e lavora di maniglia: tre, sei secondi, e a volte non basta
            if (m.mani <= 0) m.mani = a.caso->uniforme(2.4, 6.0) / std::max(0.4, pilota.forza_braccia());
            else if ((m.mani -= dt) <= 0) {
                m.inceppata = a.caso->uniforme() < 0.22;
                if (a.cronaca) a.cronaca->scrivi(numero, m.inceppata ? "la cartuccia non vuole uscire: " + m.nome : "arma libera: " + m.nome, Evento::Peso::nota);
            }
        }
        else if (m.si_cambia() && comandi.da_se && comandabile() && pilota.forza_braccia() > 0.2) {   // la Lewis sull'ala: si tira indietro il castelletto e si cambia il tamburo sopra la testa, con una mano sola
            if (m.mani <= 0) {
                m.mani = m.cambio;
                if (a.cronaca) a.cronaca->scrivi(numero, "tamburo vuoto: ribalta l'arma e lo cambia", Evento::Peso::nota);
            } else if (std::abs(carico - 1) < 1.4 && (m.mani -= dt * std::min(1.0, pilota.forza_braccia() + 0.1) * (1 - 0.40 * liscio(32, 50, velocita))) <= 0) {      // in una virata stretta pesa troppo, e il vento lo strappa di mano [S]
                m.mani = 0, m.dentro = std::min(m.caricatore, m.colpi);
                if (a.cronaca) a.cronaca->scrivi(numero, "tamburo nuovo", Evento::Peso::nota);
            }
        }
        const bool grilletto = m.mobile ? (m.posto == 2 ? comandi.fuoco_poppa : comandi.fuoco_dietro) && (m.posto != 1 || ritto > 0.85) && in_se(m.posto) && m.mani <= 0 && m.porta <= 0 && uomo(m.posto).forza_braccia() > 0.15 && !imbracciato(m.posto) && !(m.caricatore > 0 && m.dentro <= 0) : comandi.fuoco && comandabile() && pilota.forza_braccia() >= 0.15 && !(m.cambio > 0 && (m.dentro <= 0 || m.mani > 0));
        m.coperta = false;
        if (!grilletto || m.inceppata || m.colpi <= 0 || !parti[S(m.parte)].attiva) continue;
        if (m.mobile && (m.coperta = copre(m.bocca, m.asse(), 0.10, m.posto))) continue;   // davanti c'è roba nostra: il dito si ferma
        if (m.attesa > 0) continue;
        const double giri = giri_minuto(), giusto = m.in_fase(giri), gelo = liscio(m.gelo_da, m.gelo_a, gradi_);   // il grasso si rapprende: prima rallenta, poi si ferma [R17]
        // col sincronizzatore il colpo parte solo quando la camma lo lascia: tanti giri d'elica per colpo, e l'arma non va mai più svelta del motore [R17, R19]
        const double cadenza = (m.fuori_disco || m.giri_colpo <= 0 ? m.cadenza : std::min(m.cadenza, std::max(60.0, giri / m.giri_colpo))) * (1 - 0.45 * gelo);
        m.ritmo = cadenza, m.attesa = std::max(0.0, m.attesa + 60.0 / cadenza);
        --m.colpi, --m.dentro, m.calore += 0.006;
        if (nastri_senza_fine && m.colpi <= 0) m.colpi = std::max(100, m.pieni);
        Casuale& c = *a.caso;
        const double dis = (m.mobile ? 0.0060 : 0.0022) + 0.002 * m.calore + 0.016 * m.storta;   // tenuta a mano balla di più
        V3 d = unita(V3{1, (c.uniforme() + c.uniforme() - 1) * dis * 2, (c.uniforme() + c.uniforme() - 1) * dis * 2 + 0.002});
        if (m.incrocio > 0) d = unita(d + V3{0, -m.bocca.y / m.incrocio, 0});      // le due rose si incontrano lì
        if (m.alzo != 0 || m.giro != 0) {
            const V3 x = m.asse(), y{-std::sin(m.giro), std::cos(m.giro), 0}, z = vett(x, y);
            d = x * d.x + y * d.y + z * d.z;
        }
        Colpo k;
        k.tipo = m.cartucce.empty() ? (m.colpi % 5 == 0 ? Munizione::tracciante : m.colpi % 5 == 2 ? Munizione::perforante : Munizione::ordinaria) : m.cartucce[S(m.colpi) % m.cartucce.size()];
        const bool leggera = k.tipo == Munizione::tracciante || k.tipo == Munizione::incendiaria;     // meno piombo, e si svuota per strada: parte un poco più piano e cade prima [R24]
        k.p = in_mondo(m.bocca), k.v = velocita_punto(m.bocca) + q.ruota(d) * (m.v0 * (leggera ? 0.975 : 1.0));
        k.massa = m.massa * (leggera ? 0.93 : 1.0), k.calibro = m.calibro, k.k = m.k * (leggera ? 1.08 : 1.0), k.sbanda = m.sbanda;
        k.arma = static_cast<int>(&m - armi.data());
        via.push_back(k);
        applica(m.parte, (m.mobile || m.alzo != 0 ? m.asse() : V3{1, 0, 0}) * (-m.massa * m.v0 * cadenza / 60.0), m.bocca);
        // fuori dai giri giusti il sincronizzatore sbaglia tempo, e la pallottola trova l'elica [F7]
        if (giusto < 1 && c.uniforme() < 0.03 * (1 - giusto)) {
            auto& pala = parti[S(id.pala[c.uniforme() < 0.5 ? 0 : 1])];
            if (pala.attiva) pala.sano = std::max(0.0, pala.sano - c.uniforme(0.08, 0.25)), pala.giunto.crepa[0] += 0.1, a.cronaca ? a.cronaca->scrivi(numero, "il sincronizzatore sbaglia: forata la propria elica", Evento::Peso::grave) : void();
        }
        if (k.tipo == Munizione::incendiaria && m.calore > 0.5 && c.uniforme() < 0.006 * (m.calore - 0.5)) {   // nella camera rovente la composizione parte da sola: per questo non stava nei nastri normali [R27]
            m.inceppata = m.rotta = true;
            if (a.cronaca) a.cronaca->scrivi(numero, "un'incendiaria scoppia in canna: " + m.nome, Evento::Peso::grave);
            continue;
        }
        if (c.uniforme() < (0.0022 + 0.004 * m.calore) * (1 + 40 * gelo * gelo * gelo) && !mai_inceppa) {
            m.inceppata = true;
            if (a.cronaca) a.cronaca->scrivi(numero, "inceppata: " + m.nome + (m.sepolta ? " (in fusoliera: non si raggiunge)" : ""), Evento::Peso::nota);
        }
    }
    return via;
}

}  // namespace kots
