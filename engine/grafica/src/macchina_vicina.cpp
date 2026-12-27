#include "grafica/macchina_vicina.hpp"

#include <algorithm>

#include "grafica/arma_vicina.hpp"
#include "nucleo/rumore.hpp"
#include "officina.hpp"

namespace kots {

namespace {
using namespace rampa;
using namespace officina;
enum Mobile : std::int16_t { fermo = 0, macchina, leva, magazzino, telaio, filo_mira };
constexpr double ALTO = 0.55, FILI = 0.06;                     // m sul pavimento: l'occhio, i fili
constexpr double BUCO_X = 0.185, BUCO_Y = 0.245;               // mezze misure del foro
constexpr V3 CULLA{0.0, 0.420, 0.0};                           // dove sta in piedi la macchina
constexpr V3 MANO_DESTRA{-0.215, -0.225, 0.100};               // lo scatto sta nel pugno destro

std::uint8_t tono(Rampa r, double l, int x, int y) { return r.in(static_cast<int>(std::floor(l * r.gradini + (retino(x, y) - 0.5) * 0.95))); }
}  // namespace

PostoMacchina::PostoMacchina(const Scheda& s) : nostra_(e_italiana(s.nazione)), x_(s.fusoliera.x_osservatore + 0.30), z_(-0.44), corpo_(!e_italiana(s.nazione)) { costruisci(); }

void PostoMacchina::costruisci() {
    const V3 Z{0, 0, 1};
    for (Modello* m : {&foto_, &bombe_}) {
        const bool foto = m == &foto_;
        const double bx = foto ? BUCO_X : 0.235;               // per mirare si guarda più avanti: il foro è più lungo
        Officina o{*m};
        // --- il pavimento, in quattro pezzi attorno al foro, e l'orlo di ferro
        const double LX = 0.95, LY = 0.62;
        o.blocco(Ferro::assi, {0, (LY + BUCO_Y) / 2, -0.010}, {LX, (LY - BUCO_Y) / 2, 0.010}, 0.002, Ferro::assi);
        o.blocco(Ferro::assi, {0, -(LY + BUCO_Y) / 2, -0.010}, {LX, (LY - BUCO_Y) / 2, 0.010}, 0.002, Ferro::assi);
        for (int l : {1, -1}) o.blocco(Ferro::assi, {l * (LX + bx) / 2, 0, -0.010}, {(LX - bx) / 2, BUCO_Y, 0.010}, 0.002, Ferro::assi);
        for (int l : {1, -1}) {
            o.blocco(Ferro::nero, {0, l * (BUCO_Y + 0.004), 0.002}, {bx + 0.012, 0.012, 0.0025}, 0.001);
            o.blocco(Ferro::nero, {l * (bx + 0.004), 0, 0.002}, {0.012, BUCO_Y + 0.012, 0.0025}, 0.001);
            o.blocco(Ferro::vernice, {0, l * (BUCO_Y - 0.004), -0.028}, {bx, 0.0015, 0.028}, 0.0005), o.blocco(Ferro::vernice, {l * (bx - 0.004), 0, -0.028}, {0.0015, BUCO_Y, 0.028}, 0.0005);     // il pozzetto, spesso quanto la fusoliera
        }
        // due longheroni che attraversano il fondo, davanti e dietro
        for (int l : {1, -1}) o.blocco(Ferro::legno, {l * 0.43, 0, 0.014}, {0.022, LY, 0.014}, 0.003, Ferro::legno);
        // i fianchi: tela sui montanti, i correnti, i tiranti in croce. Per far posto alla macchina il foro sta spostato a destra
        const double fianchi[2]{foto ? 0.625 : 0.455, foto ? -0.365 : -0.455};
        for (int l = 0; l < 2; ++l) {
            const double y = fianchi[l], dentro = l ? 1 : -1;
            o.blocco(Ferro::lino, {0, y - dentro * 0.030, 0.40}, {LX, 0.0015, 0.42}, 0.0005);
            for (double z : {0.026, 0.62}) o.blocco(Ferro::legno, {0, y - dentro * 0.014, z}, {LX, 0.014, 0.016}, 0.003, Ferro::legno);
            for (double x : {-0.62, -0.02, 0.56}) o.blocco(Ferro::legno, {x, y - dentro * 0.014, 0.32}, {0.013, 0.013, 0.30}, 0.003, Ferro::legno);
            for (int k = 0; k < 2; ++k) {
                const double a = k ? -0.02 : -0.62, b = k ? 0.56 : -0.02;
                o.cilindro(Ferro::filo, {a, y - dentro * 0.012, 0.05}, {b, y - dentro * 0.012, 0.60}, 0.0013, 5), o.cilindro(Ferro::filo, {a, y - dentro * 0.015, 0.60}, {b, y - dentro * 0.015, 0.05}, 0.0013, 5);
            }
        }
        // davanti e dietro, dove il posto finisce: chi alza gli occhi dal foro vede lo schienale del pilota da una parte, l'ordinata che chiude la coda dall'altra
        const double ys = fianchi[0] + 0.030, yd = fianchi[1] - 0.030, ym = (ys + yd) / 2, yl = (ys - yd) / 2;
        for (int l : {1, -1}) {
            const double x = l * (LX - 0.004), dentro = -l;
            o.blocco(Ferro::lino, {x, ym, 0.41}, {0.0015, yl, 0.42}, 0.0005);
            for (double z : {0.030, 0.62, 0.815}) o.blocco(Ferro::legno, {x + dentro * 0.016, ym, z}, {0.014, yl, 0.016}, 0.003, Ferro::legno);
            for (double y : {ys - 0.020, yd + 0.020}) o.blocco(Ferro::legno, {x + dentro * 0.018, y, 0.41}, {0.015, 0.015, 0.41}, 0.003, Ferro::legno);
            for (int k = 0; k < 2; ++k) o.cilindro(Ferro::filo, {x + dentro * (0.012 + 0.003 * k), k ? ys - 0.03 : yd + 0.03, 0.05}, {x + dentro * (0.012 + 0.003 * k), k ? yd + 0.03 : ys - 0.03, 0.60}, 0.0013, 5);
            if (l > 0) {               // il seggiolino di chi guida: il compensato dello schienale, le due stecche, le viti
                o.blocco(Ferro::legno, {x - 0.050, 0, 0.44}, {0.007, 0.200, 0.250}, 0.004, Ferro::legno);
                for (double y : {-0.120, 0.120}) o.blocco(Ferro::legno, {x - 0.063, y, 0.44}, {0.007, 0.017, 0.245}, 0.003, Ferro::legno);
                for (double y : {-0.120, 0.120}) for (double z : {0.24, 0.44, 0.64}) o.tornito(Ferro::ottone, {x - 0.069, y, z}, {-1, 0, 0}, {{0, 0.006}, {0.002, 0.005}}, 10);
            }
        }
        if (!foto) {
            // --- il traguardo: due guide graduate ai fianchi del foro, il filo teso in mezzo, il filo della deriva
            for (int l : {1, -1}) {
                o.blocco(Ferro::ottone, {0, l * (BUCO_Y - 0.020), FILI - 0.006}, {bx + 0.030, 0.007, 0.004}, 0.0012);
                for (double x : {-bx - 0.020, bx + 0.020}) o.cilindro(Ferro::acciaio, {x, l * (BUCO_Y - 0.020), 0}, {x, l * (BUCO_Y - 0.020), FILI - 0.004}, 0.006, 10);
                o.chi = filo_mira, o.cilindro(Ferro::ottone, {0, l * (BUCO_Y - 0.020), FILI - 0.004}, {0, l * (BUCO_Y - 0.020), FILI + 0.014}, 0.010, 14), o.chi = fermo;
            }
            o.chi = filo_mira, o.cilindro(Ferro::acciaio, {0, -BUCO_Y + 0.020, FILI + 0.006}, {0, BUCO_Y - 0.020, FILI + 0.006}, 0.0011, 6), o.chi = fermo;
            for (double y : {-0.05, 0.0, 0.05}) o.cilindro(Ferro::acciaio, {-bx - 0.02, y, FILI}, {bx + 0.02, y, FILI}, y == 0.0 ? 0.0009 : 0.0006, 5);
            // la maniglia dello sgancio: tre leve sul pavimento, a sinistra
            for (int i = 0; i < 3; ++i) {
                const double y = 0.290 + 0.040 * i;
                o.blocco(Ferro::vernice, {-0.02, y, 0.010}, {0.050, 0.012, 0.010}, 0.002);
                o.cilindro(Ferro::acciaio, {-0.02, y, 0.018}, {0.030, y, 0.085}, 0.0045, 10), o.tornito(Ferro::cuoio, {0.030, y, 0.085}, {0.6, 0, 0.8}, {{-0.012, 0.006}, {-0.004, 0.0115}, {0.008, 0.0120}, {0.016, 0.004}}, 14);
                o.cilindro(Ferro::filo, {-0.07, y, 0.010}, {-0.60, y + 0.03, 0.006}, 0.0022, 6);
            }
            continue;
        }
        // --- il telaio coi fili: gira con la macchina. Il rettangolo è la lastra, vista da chi sta chinato qui
        const double f = nostra_ ? 0.25 : 0.50, k = (ALTO - FILI) / f, a = k * 0.13 / 2, b = k * 0.18 / 2;
        const double A = BUCO_X - 0.012, B = BUCO_Y - 0.012;   // la cornice di ottone, larga quanto il foro
        o.chi = telaio;
        for (int l : {1, -1}) {
            o.cilindro(Ferro::ottone, {-A, l * B, FILI}, {A, l * B, FILI}, 0.0042, 10), o.cilindro(Ferro::ottone, {l * A, -B, FILI}, {l * A, B, FILI}, 0.0042, 10);
            for (int g : {1, -1}) o.tornito(Ferro::ottone, {l * A, g * B, FILI - 0.008}, Z, {{0, 0.008}, {0.012, 0.008}, {0.016, 0.005}}, 12);
            o.cilindro(Ferro::acciaio, {l * a, -B, FILI}, {l * a, B, FILI}, 0.0009, 5), o.cilindro(Ferro::acciaio, {-A, l * b, FILI}, {A, l * b, FILI}, 0.0009, 5);     // i lati della lastra
        }
        for (double y : {-0.5, 0.0, 0.5}) o.cilindro(Ferro::filo, {-A, y * b, FILI}, {A, y * b, FILI}, y == 0.0 ? 0.0008 : 0.0005, 5);      // i fili della deriva: il terreno deve scorrere lungo questi
        o.cilindro(Ferro::filo, {0, -0.020, FILI}, {0, 0.020, FILI}, 0.0007, 5);
        o.blocco(Ferro::ottone, {A + 0.026, 0, FILI - 0.010}, {0.026, 0.0035, 0.0015}, 0.0008), o.blocco(Ferro::nero, {A + 0.056, 0, FILI - 0.012}, {0.012, 0.0014, 0.0015}, 0.0004);       // l'indice sulla fascia dei gradi
        o.chi = fermo;
        for (int l : {1, -1}) o.cilindro(Ferro::acciaio, {l * (BUCO_X + 0.004), 0, 0}, {l * (BUCO_X + 0.004), 0, FILI}, 0.005, 10);          // i perni del telaio
        o.blocco(Ferro::foglia, {BUCO_X + 0.052, 0, 0.004}, {0.013, 0.150, 0.0025}, 0.001);                                                       // la fascia dei gradi
        // --- la culla: due traversi col feltro
        for (int l : {1, -1}) o.blocco(Ferro::legno, {l * 0.150, CULLA.y, 0.030}, {0.016, 0.170, 0.030}, 0.004, Ferro::legno), o.blocco(Ferro::feltro, {l * 0.128, CULLA.y, 0.052}, {0.010, 0.140, 0.010}, 0.003, Ferro::feltro);
        // --- la macchina
        o.chi = macchina;
        const V3 c = CULLA;
        if (nostra_) {                 // la Lamperti: cassa di mogano, cantonali d'ottone, il magazzino doppio sopra, la leva col cavo
            o.blocco(Ferro::legno, c + V3{0, 0, 0.045}, {0.088, 0.112, 0.045}, 0.004, Ferro::legno);
            for (int gx : {1, -1}) for (int gy : {1, -1}) for (double z : {0.012, 0.080}) o.blocco(Ferro::ottone, c + V3{gx * 0.079, gy * 0.103, z}, {0.0115, 0.0115, 0.008}, 0.002);
            o.blocco(Ferro::cuoio, c + V3{0, 0, 0.118}, {0.082, 0.106, 0.026}, 0.005, Ferro::cuoio);           // il magazzino, foderato di pelle
            for (int g : {1, -1}) o.blocco(Ferro::ottone, c + V3{0, g * 0.075, 0.1455}, {0.084, 0.006, 0.0022}, 0.0008), o.blocco(Ferro::ottone, c + V3{g * 0.058, 0, 0.1450}, {0.005, 0.108, 0.0018}, 0.0008);
            o.tornito(Ferro::ottone, c + V3{0.018, -0.032, 0.143}, Z, {{0, 0.026}, {0.006, 0.026}, {0.008, 0.023}}, 28);       // il contalastre
            o.tornito(Ferro::nero, c + V3{0.018, -0.032, 0.1512}, Z, {{0, 0.0205}, {0.0006, 0.0205}}, 28);
            for (int g : {1, -1}) o.cilindro(Ferro::ottone, c + V3{g * 0.050, 0.020, 0.146}, c + V3{g * 0.050, 0.020, 0.156}, 0.006, 12);
            o.tornito(Ferro::cuoio, c + V3{-0.050, 0.020, 0.158}, {1, 0, 0}, {{0, 0.007}, {0.025, 0.010}, {0.075, 0.010}, {0.100, 0.007}}, 14);     // la maniglia
        } else {                       // il cono di lamiera, il telaio porta-magazzino, il magazzino da sei con la linguetta
            o.tornito(Ferro::vernice, c + V3{0, 0, 0}, Z, {{0, 0.080}, {0.060, 0.108}, {0.072, 0.116}, {0.082, 0.116}}, 36);
            o.blocco(Ferro::vernice, c + V3{0, 0, 0.094}, {0.098, 0.122, 0.012}, 0.003);
            for (int g : {1, -1}) o.blocco(Ferro::acciaio, c + V3{g * 0.090, 0, 0.114}, {0.006, 0.122, 0.010}, 0.0015);                  // le guide
            o.tornito(Ferro::ottone, c + V3{0.068, -0.098, 0.104}, Z, {{0, 0.013}, {0.010, 0.013}, {0.012, 0.010}}, 18);
            o.chi = magazzino;
            o.blocco(Ferro::nero, c + V3{0, 0, 0.126}, {0.080, 0.112, 0.020}, 0.004, Ferro::filo);
            o.blocco(Ferro::cuoio, c + V3{0, -0.128, 0.128}, {0.022, 0.022, 0.0025}, 0.001, Ferro::cuoio);     // la linguetta da tirare
            for (int g : {1, -1}) o.blocco(Ferro::filo, c + V3{g * 0.050, 0, 0.1465}, {0.004, 0.106, 0.0012}, 0.0005);
            o.tornito(Ferro::ottone, c + V3{0, -0.045, 0.144}, Z, {{0, 0.017}, {0.005, 0.017}, {0.006, 0.015}}, 24), o.tornito(Ferro::nero, c + V3{0, -0.045, 0.1502}, Z, {{0, 0.0135}, {0.0005, 0.0135}}, 24);
            o.chi = macchina;
        }
        // --- la leva, sul fianco verso chi la usa
        o.tornito(Ferro::ottone, c + V3{-0.012, -0.112, 0.075}, {0, -1, 0}, {{0, 0.018}, {0.008, 0.018}, {0.012, 0.012}}, 20);
        o.chi = leva;
        o.blocco(Ferro::acciaio, c + V3{-0.012, -0.128, 0.110}, {0.006, 0.004, 0.040}, 0.0015);
        o.tornito(Ferro::legno, c + V3{-0.012, -0.133, 0.152}, {0, -1, 0}, {{-0.012, 0.007}, {-0.004, 0.0135}, {0.012, 0.0135}, {0.020, 0.007}}, 16);
        o.chi = fermo;
        // --- il cavo Bowden dello scatto: dalla cassa alla mano destra
        const V3 q0 = c + V3{-0.070, -0.112, 0.050}, q1{-0.200, 0.200, 0.030}, q2{-0.300, 0.020, 0.010}, q3 = MANO_DESTRA - unita(V3{-0.4, -0.6, 0.7}) * 0.012;
        V3 prima = q0;
        for (int i = 1; i <= 26; ++i) {       // passa dietro il foro, dove non dà noia a chi guarda
            const double u = i / 26.0, w = 1 - u;
            const V3 q = q0 * (w * w * w) + q1 * (3 * u * w * w) + q2 * (3 * u * u * w) + q3 * (u * u * u);
            o.cilindro(i % 5 == 0 ? Ferro::acciaio : Ferro::nero, prima, q, 0.0036, 8), prima = q;
        }
        o.tornito(Ferro::ottone, prima, {-0.4, -0.6, 0.7}, {{0, 0.006}, {0.018, 0.006}, {0.020, 0.0105}, {0.026, 0.0105}, {0.028, 0.004}, {0.040, 0.004}, {0.042, 0.0075}, {0.046, 0.0075}}, 14);
    }
}

Occhio PostoMacchina::occhio(const Velivolo& v, double traguardo, double tx, double ty) const {
    const double trema = 0.3 + 3 * v.batte();
    const V3 scossa{0.0012 * std::sin(v.tempo * 71) * trema, 0.0015 * std::sin(v.tempo * 83) * trema, -0.004 * std::clamp(v.carico - 1, -2.0, 4.0)};
    Occhio h;
    // chi mira con le bombe porta indietro la testa finché il filo non copre l'angolo giusto; il filo resta dov'è
    h.pos = v.in_mondo(V3{x_ - (ALTO - FILI) * std::tan(traguardo), 0, z_ + ALTO} + scossa);
    h.f = 520, h.cx = traguardo > 0 ? 580 : 640, h.cy = 258;
    h.q = v.q * Quat::asse({0, 0, 1}, tx) * Quat::asse({0, 1, 0}, PI / 2 - traguardo - ty);
    return h;
}

void PostoMacchina::disegna(Pittore& p, const Velivolo& v, const MacchinaAerea* m, double traguardo, bool sgancia) {
    const Modello& mo = m ? foto_ : bombe_;
    const auto& u = v.osservatore;
    const double dt = visto_ < 0 || v.tempo < visto_ || v.tempo > visto_ + 0.5 ? 1e3 : v.tempo - visto_;
    visto_ = v.tempo;
    const bool sveglio = u.presente && u.vivo && u.coscienza > 0.25;
    // --- la leva: giù in fretta, su piano. Il magazzino: esce di lato, ne entra uno nuovo
    double giu = 0, fuori = 0, k = 0;
    if (m && m->manca > 0) {
        k = 1 - m->manca / (m->nuovo_magazzino ? m->scambio : m->cambio);
        if (m->nuovo_magazzino) fuori = k < 0.5 ? passo(k, 0.12, 0.42) : 1 - passo(k, 0.58, 0.86);
        else giu = passo(k, 0.10, 0.45) * (1 - passo(k, 0.62, 0.95));
    }
    const Quat qd = Quat::asse({0, 0, 1}, m ? m->deriva : 0.0), ql = Quat::asse({0, 1, 0}, 0.95 * giu);
    const V3 perno_leva = CULLA + V3{-0.012, 0, 0.075};
    std::vector<Vertice> pos = mo.v;
    std::vector<char> fatti(pos.size(), 0);
    for (const auto& t : mo.t)
        for (int i : t.v) {
            if (fatti[S(i)]++) continue;
            Vertice& a = pos[S(i)];
            if (t.chi == leva) a.p = perno_leva + ql.ruota(a.p - perno_leva), a.n = ql.ruota(a.n);
            if (t.chi == magazzino) a.p += V3{0, 0.42, 0.05} * fuori;
            if (t.chi == telaio) a.p = qd.ruota(a.p), a.n = qd.ruota(a.n);
            else if (t.chi == macchina || t.chi == leva || t.chi == magazzino) a.p = CULLA + qd.ruota(a.p - CULLA), a.n = qd.ruota(a.n);
        }
    const Telaio te{v.q, v.in_mondo({x_, 0, z_}), {}};
    p.ferro_vicino(te, 1.3, mo.v, pos, mo.t, {nostra_, 0, 0});
    // --- le mani
    if (!u.presente) return;
    std::array<Presa, 2> dove;
    auto gira_c = [&](V3 q) { return CULLA + qd.ruota(q - CULLA); };
    if (m) {
        const V3 pomo = gira_c(perno_leva + ql.ruota(V3{0, -0.146, 0.077}));
        dove[0] = {pomo, {0.05, -1, 0}, {0.75, 0.35, -0.55}, 0.0135, 0.95, 0, 0};
        if (m->nuovo_magazzino) dove[0] = {gira_c(CULLA + V3{0, -0.128 + 0.42 * fuori, 0.135 + 0.05 * fuori}), {1, 0, 0}, {0.2, 0.9, -0.2}, 0.010, 0.9, 0, 2};
        dove[1] = {MANO_DESTRA, {-0.4, -0.6, 0.7}, {0.8, 0.45, 0.1}, 0.0105, 1, 1, 0};
    } else {
        dove[0] = {{0.028, 0.290, 0.090}, {0, -1, 0.1}, {0.9, 0, -0.45}, 0.0125, 1, 0, 0};
        if (sgancia) dove[0].p.x -= 0.050, dove[0].p.z -= 0.012;
        dove[1] = {{-0.10, -BUCO_Y - 0.085, 0.004}, {-0.2, 1, 0}, {1, 0.2, -0.1}, 0.012, 0.22, 0, 1};
    }
    for (int l = 0; l < 2; ++l)
        if (!sveglio || u.braccio[S(l)] * u.mano[S(l)] < 0.3) dove[S(l)] = {{-0.42, l ? -0.20 : 0.20, 0.10}, {0.25, l ? 1.0 : -1.0, 0.1}, {1, 0, -0.2}, 0.020, 0.30, 0, 1};
    const double svelto = std::min(1.0, dt * 9);
    const Occhio& h = p.occhio();
    std::array<Presa, 2> viste;
    for (std::size_t l = 0; l < 2; ++l) {
        auto& o = ora_[l];
        const V3 q = o.p + (dove[l].p - o.p) * svelto, a = unita(o.asse + (unita(dove[l].asse) - o.asse) * svelto), g = unita(o.avanti + (unita(dove[l].avanti) - o.avanti) * svelto);
        o = dove[l], o.p = q, o.asse = a, o.avanti = g;
        viste[l] = o, viste[l].p = h.q.inversa(te.mondo(o.p) - h.pos), viste[l].asse = h.q.inversa(te.q.ruota(o.asse)), viste[l].avanti = h.q.inversa(te.q.ruota(o.avanti));
    }
    corpo_.disegna(p, v, u, 1, viste, m && m->da_scatto < 0.18 ? 1.0 : 0.0);
    (void)traguardo;
}

// ---------------------------------------------------------------- l'orologio e il cartoncino

void PostoMacchina::cronometro(Tela& t, const Carattere& c, int cx, int cy, int r, double s) {
    for (int j = -r - 12; j <= r; ++j)
        for (int i = -r; i <= r; ++i) {
            const double d = std::hypot(i, j), n = (-0.6 * i - 0.8 * j) / std::max(1.0, d);
            const int x = cx + i, y = cy + j;
            if (std::abs(i) < 5 && j < -r + 2 && j > -r - 9) { t.pixel(x, y, tono(METALLO, 0.62 - 0.07 * i, x, y)); continue; }          // la corona
            if (const double a = std::abs(std::hypot(i, j + r + 6) - 8); a < 1.6 && j < -r - 2) { t.pixel(x, y, tono(METALLO, 0.55 - 0.05 * i, x, y)); continue; }
            if (d > r) continue;
            if (d > r - 5) t.pixel(x, y, tono(METALLO, 0.52 + 0.40 * n * (d > r - 2.5 ? 1 : -1), x, y));
            else {
                double l = 0.93 - (d > r - 8 && n > 0 ? 0.16 : 0.0) + 0.03 * (trama(i * 0.1, j * 0.1, 641) - 0.5);
                const double g = std::atan2(i, -j) / (2 * PI) * 60, e = std::abs(std::remainder(g, 1.0)) * 2 * PI * d / 60, e5 = std::abs(std::remainder(g, 5.0)) * 2 * PI * d / 60;
                if ((d > r - 11 && e < 0.55) || (d > r - 14 && e5 < 0.9)) l = 0.12;
                t.pixel(x, y, l < 0.5 ? NERO.in(1) : tono(TELA, l, x, y));
            }
        }
    const int q = r - 21;
    for (const auto& [n, dx, dy] : {std::tuple{"60", 0, -q}, {"15", q, 0}, {"30", 0, q}, {"45", -q, 0}}) c.disegna(t, cx + dx, cy + dy - c.altezza() / 2, n, NERO.in(1), Allinea::centro);
    const double g = std::floor(std::min(s, 3599.0) * 5) / 5 * 2 * PI / 60, x = std::sin(g), y = -std::cos(g);           // scatta di un quinto di secondo
    const int R = r - 9;
    for (int k = -9; k <= R; ++k) {
        const int a = cx + static_cast<int>(std::lround(x * k)), b = cy + static_cast<int>(std::lround(y * k));
        t.pixel(a, b, CIELO.in(0));
        if (k < R - 12) t.pixel(a + (std::abs(y) > std::abs(x)), b + (std::abs(x) >= std::abs(y)), CIELO.in(1));
    }
    t.rettangolo_pieno(cx - 2, cy - 2, 5, 5, OCRA.in(5)), t.pixel(cx, cy, NERO.in(1));
    for (int k = -r / 2; k < r / 3; ++k) if (retino(cx + k, cy) > 0.45) t.pixel(cx - r / 3 + k / 2, cy - r / 2 - k / 3, TELA.in(12));      // il riflesso del vetro
}

void PostoMacchina::cartoncino(Tela& t, const Carattere& c, Rettangolo r, const std::string& titolo, const std::vector<Riga>& righe) {
    for (int y = r.y; y < r.y + r.h; ++y)
        for (int x = r.x; x < r.x + r.w; ++x) {
            const int o = std::min({x - r.x, y - r.y, r.x + r.w - 1 - x, r.y + r.h - 1 - y});
            if (o == 0 && trama(x * 0.4, y * 0.4, 651) > 0.62) continue;                   // l'orlo mangiato
            const double unto = trama(x / 26.0, y / 26.0, 653);
            t.pixel(x, y, tono(TELA, 0.86 + 0.10 * (trama(x / 70.0, y / 50.0, 652) - 0.5) - (o < 2 ? 0.10 : 0.0) - 0.35 * std::max(0.0, unto - 0.68), x, y));
        }
    for (int x = r.x + 3; x < r.x + r.w + 3; ++x) for (int k = 0; k < 3; ++k) if (retino(x, r.y + r.h + k) > 0.35 + 0.2 * k && x < t.larghezza() && r.y + r.h + k < t.altezza()) t.pixel(x, r.y + r.h + k, NERO.in(0));
    // la puntina che lo tiene al traverso
    for (int j = -4; j <= 4; ++j) for (int i = -4; i <= 4; ++i) if (std::hypot(i, j) < 4.4) t.pixel(r.x + r.w / 2 + i, r.y + 5 + j, tono(OCRA, 0.62 - 0.06 * (i + j), r.x + i, r.y + j));
    c.disegna(t, r.x + 8, r.y + 10, titolo, ROSSO.in(2));
    t.linea_orizzontale(r.x + 7, r.x + r.w - 8, r.y + 11 + c.altezza(), CUOIO.in(2));
    int y = r.y + 15 + c.altezza();
    for (const auto& q : righe) {
        c.disegna(t, r.x + 8, y, q.testo, q.qui ? CIELO.in(0) : NERO.in(2));
        if (q.qui)                     // il cerchio a matita attorno alla riga che serve adesso
            for (int k = 0; k < 820; ++k) {
                const double g = 2 * PI * k / 800.0, a = (r.w - 5) / 2.0 + 0.8 * std::sin(3 * g), b = c.altezza() / 2.0 + 2.6 + 0.6 * std::sin(2 * g + 1);
                t.pixel(static_cast<int>(r.x + r.w / 2.0 + a * std::copysign(std::sqrt(std::abs(std::cos(g))), std::cos(g))), static_cast<int>(y + c.altezza() / 2.0 + b * std::sin(g) - 0.012 * a * std::cos(g)), CIELO.in(1));
            }
        y += c.altezza() + 4;
    }
}

}  // namespace kots
