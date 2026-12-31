// Dalla scheda ai pezzi. Qui nasce tutto ciò che si può colpire, rompere e disegnare.

#include <stdexcept>

#include <functional>

#include "nucleo/velivolo.hpp"

namespace kots {

namespace {
constexpr double BENZINA = 0.72, OLIO = 0.95;   // kg/l (olio di ricino e minerale: vicini)
const char* lato_f(int l) { return l > 0 ? " sinistra" : " destra"; }
const char* lato_m(int l) { return l > 0 ? " sinistro" : " destro"; }
}  // namespace

struct Costruttore {
    const Scheda& s;
    Velivolo v;
    int fus = -1, abit = -1, post = -1, coda = -1, mot = -1;
    int prua = -1, centro_basso = -1;                       // solo sui grandi
    std::array<int, 2> trave_{-1, -1}, codetta_{-1, -1};    // [lato]

    Parte& agg(std::string nome, Tipo tipo, int genitore, V3 giunto, double massa, V3 cg, V3 semi, int lato = 0) {
        Parte p;
        p.nome = std::move(nome), p.tipo = tipo, p.genitore = genitore, p.massa = massa, p.cg = cg, p.semi = semi, p.lato = lato;
        p.giunto.pos = giunto;
        v.parti.push_back(std::move(p));
        return v.parti.back();
    }
    int ultimo() const { return static_cast<int>(v.parti.size()) - 1; }

    void fusoliera() {
        const auto& f = s.fusoliera;
        const double w = f.semilarghezza, h = f.semialtezza, m = s.masse.fusoliera;
        const bool guscio = s.compensato();
        struct { double fus, abit, post, coda; } parte = {0.34, 0.26, 0.24, 0.16};      // come si divide il peso
        if (s.bimotore()) parte = {0.42, 0.30, 0.19, 0.09};      // il traliccio si assottiglia verso la coda, e davanti ha il muso di compensato, le torrette e le rastrelliere [S]
        auto tronco = [&](const char* nome, int gen, double x0, double x1, double largo, double alto, double z, double massa, double cda) {
            auto& p = agg(nome, Tipo::fusoliera, gen, {x0, 0, z}, massa, {(x0 + x1) / 2, 0, z}, {(x0 - x1) / 2, largo, alto});
            p.cda = {cda, (x0 - x1) * 2 * alto * 0.75, (x0 - x1) * 2 * largo * 0.9};
            p.schiaccia = guscio ? 6.0e4 : 4.5e4;
            return ultimo();
        };
        fus = tronco("fusoliera anteriore", -1, f.x_muso, f.x_abitacolo, w, h, 0.0, parte.fus * m + (s.bimotore() ? 0.0 : s.masse.castello) + 0.3 * s.masse.cavi, s.bimotore() ? 0.16 : 0.07);
        abit = tronco("abitacolo", fus, f.x_abitacolo, f.x_posteriore, w, h, 0.0, parte.abit * m + s.masse.comandi + s.masse.equipaggiamento, 0.05);
        struct { double w, h, z; } dietro{w * 0.78, h * 0.80, 0.02}, fondo{w * 0.42, h * 0.50, 0.05};
        if (s.idro() || f.stile == "ufag" || f.stile == "spad" || f.stile == "phonix" || f.stile == "phonix_c" || f.stile == "camel" || f.stile == "nieuport" || f.stile == "pomilio" || f.stile == "re8" || f.stile == "bristol" || f.stile == "sva" || f.stile == "dfw" || f.stile == "sia" || f.stile == "aeg" || f.stile == "gotha")         // il dorso è dritto e il ventre sale: la coda sta tutta sopra l'asse, e a terra non deve toccare
            for (auto* q : {&dietro, &fondo}) {
                const double x = q == &dietro ? 0.5 * (f.x_posteriore + f.x_coda) : 0.5 * (f.x_coda + f.x_fine);
                for (std::size_t i = 1; i < f.sezioni.size(); ++i)
                    if (const auto &a = f.sezioni[i - 1], &b = f.sezioni[i]; x <= a.x && x >= b.x) {
                        const double k = (a.x - x) / (a.x - b.x), su = misto(a.su, b.su, k), giu = misto(a.giu, b.giu, k);
                        *q = {misto(a.w, b.w, k), 0.5 * (su - giu), 0.5 * (su + giu)};
                    }
            }
        post = tronco("fusoliera posteriore", abit, f.x_posteriore, f.x_coda, dietro.w, dietro.h, dietro.z, parte.post * m, 0.01);
        coda = tronco("trave di coda", post, f.x_coda, f.x_fine, fondo.w, fondo.h, fondo.z, parte.coda * m, 0.01);
        v.parti[static_cast<std::size_t>(post)].schiaccia = 2.5e4, v.parti[static_cast<std::size_t>(coda)].schiaccia = 1.4e4;
        if (s.bimotore()) prua = fus;      // davanti ai piloti non c'è un motore, c'è un uomo
    }

    // La navicella e le due travi: la radice è il tratto coi serbatoi, che sta sull'ala bassa e regge tutto il resto
    void navicella() {
        const auto& f = s.fusoliera;
        const auto& t = s.travi;
        const double m = s.masse.fusoliera;
        auto tronco = [&](const std::string& nome, int gen, double giunto_x, double x0, double x1, double y, double z, double largo, double alto, double massa, double cda) {
            auto& p = agg(nome, Tipo::fusoliera, gen, {giunto_x, y, z}, massa, {(x0 + x1) / 2, y, z}, {(x0 - x1) / 2, largo, alto}, y > 0 ? 1 : y < 0 ? -1 : 0);
            p.cda = {cda, (x0 - x1) * 2 * alto * 0.75, (x0 - x1) * 2 * largo * 0.9}, p.schiaccia = 5.5e4;
            return ultimo();
        };
        const double w = f.semilarghezza, h = f.semialtezza, zn = f.z_centro;
        struct { double fus, abit, prua, post, trave, coda; } k = {0.17, 0.12, 0.10, 0.07, 0.17, 0.10};      // come si divide il peso: due travi di legno pieno, o due tralicci che pesano una ventina di chili l'uno [S]
        if (t.traliccio) k = {0.22, 0.22, 0.20, 0.10, 0.08, 0.05};
        const double fili = t.traliccio ? 0.25 : 0.0, regge = t.traliccio ? 0.2 : 0.0;      // sul traliccio non c'è nessun motore da reggere, e quasi tutti i fili stanno fra le ali
        fus = tronco("navicella centrale", -1, f.x_posteriore, f.x_posteriore, t.x_navicella + 1.15, 0, zn, w, h, k.fus * m + (0.3 + 2 * fili) * s.masse.cavi + (0.2 + 2 * regge) * s.masse.castello, 0.03);
        abit = tronco("abitacolo", fus, f.x_posteriore, f.x_abitacolo, f.x_posteriore, 0, zn, w, h, k.abit * m + s.masse.comandi + s.masse.equipaggiamento, 0.05);
        prua = tronco("prua della navicella", abit, f.x_abitacolo, f.x_muso, f.x_abitacolo, 0, zn, w * 0.96, h * 0.94, k.prua * m, 0.17);
        post = tronco("castello del motore centrale", fus, t.x_navicella + 1.15, t.x_navicella + 1.15, t.x_navicella, 0, zn - 0.05, w * 0.80, h * 0.80, k.post * m + 0.4 * s.masse.castello, 0.05);
        for (std::size_t K = 0; K < 2; ++K) {
            const int l = K == 0 ? 1 : -1;
            trave_[K] = tronco(std::string("trave") + lato_f(l), fus, t.traliccio ? t.x_muso : -0.10, t.x_muso, t.x_giunto, l * t.y, t.z, t.semilarghezza, t.semialtezza, k.trave * m + (0.2 - regge) * s.masse.castello + (0.35 - fili) * s.masse.cavi, 0.09);
            if (t.a_punta) { a_punta(l, k.trave * m, k.coda * m); continue; }
            codetta_[K] = tronco(std::string("coda della trave") + lato_f(l), trave_[K], t.x_giunto, t.x_giunto, f.x_fine, l * t.y, t.z_coda, (t.semilarghezza + t.semilarghezza_coda) / 2, (t.semialtezza + t.semialtezza_coda) / 2, k.coda * m, 0.02);
            v.parti[static_cast<std::size_t>(codetta_[K])].schiaccia = 2.0e4;
            if (t.traliccio)            // quattro listelli, qualche ritto e i fili: al vento danno quel che danno loro, non la scatola
                for (int i : {trave_[K], codetta_[K]}) {
                    auto& p = v.parti[static_cast<std::size_t>(i)];
                    p.rada = true, p.cda = {i == trave_[K] ? 0.055 : 0.035, 2 * p.semi.x * 0.16, 2 * p.semi.x * 0.07}, p.schiaccia = 1.6e4;
                }
        }
        coda = codetta_[0];
    }

    // Le travi del Voisin: due pareti di tubo e filo, larghe quanto l'ala dove cominciano, che si chiudono sul timone
    void a_punta(int l, double m_trave, double m_coda) {
        const auto& t = s.travi;
        const std::size_t K = l > 0 ? 0 : 1;
        const double fine = s.fusoliera.x_fine, lunga = t.x_muso - fine;
        auto lato = [&](double x) { return l * t.y * std::max(0.02, (x - fine) / lunga); };
        const V3 verso = unita(V3{lunga, l * t.y, 0});
        auto tratto = [&](Parte& p, double x0, double x1, double z, double mezza) {
            p.giunto.pos = {x0, lato(x0), z}, p.cg = {(x0 + x1) / 2, lato((x0 + x1) / 2), z}, p.semi = {(x0 - x1) / 2 / verso.x, t.semilarghezza, mezza};
            p.ax = verso, p.ay = unita(vett({0, 0, 1}, verso)), p.rada = true, p.schiaccia = 1.6e4;
        };
        auto& a = v.parti[static_cast<std::size_t>(trave_[K])];
        a.massa = m_trave, tratto(a, t.x_muso, t.x_giunto, t.z, t.semialtezza), a.cda = {0.050, 2 * a.semi.x * 0.15, 2 * a.semi.x * 0.07};
        auto& b = agg(std::string("coda della trave") + lato_f(l), Tipo::fusoliera, trave_[K], {}, m_coda, {}, {}, l);
        tratto(b, t.x_giunto, fine, t.z_coda, t.semialtezza_coda), b.cda = {0.030, 2 * b.semi.x * 0.13, 2 * b.semi.x * 0.06};
        codetta_[K] = ultimo();
    }

    // Un motore coi suoi annessi. Tutti uguali: cambiano il posto, il nome, e da che parte sta l'elica
    void gruppi() {
        const auto& m = s.motore;
        for (std::size_t n = 0; n < s.gruppi.size(); ++n) {
            const auto& g = s.gruppi[n];
            const int l = g.y > 0 ? 1 : g.y < 0 ? -1 : 0, regge = s.idro() ? fus : s.bimotore() ? centro_basso : l > 0 ? trave_[0] : l < 0 ? trave_[1] : post, davanti = g.spinge ? -1 : 1, G = static_cast<int>(n);
            const std::string suo = g.nome.empty() ? "" : " " + g.nome, del = g.nome.empty() ? "" : " del motore " + g.nome;
            Gruppo r;
            r.sede.nome = g.nome, r.sede.numero = G, r.sede.spinge = g.spinge, r.sede.dove = {g.x, g.y, g.z};
            auto& p = agg("motore" + suo, Tipo::motore, regge, {g.x - davanti * m.lungo, g.y, g.z}, s.masse.motore + 0.65 * s.masse.acqua_l - 14.0, {g.x, g.y, g.z + 0.02}, {m.lungo, 0.20, 0.36}, l);
            p.schiaccia = 1.1e5, p.cda = {0.05, 0, 0}, p.gruppo = G, r.parte = ultimo();
            auto& c = agg("cofano" + del, Tipo::cofano, regge, {g.x - davanti * m.lungo, g.y, g.z}, s.masse.cofano, {g.x + davanti * 0.05, g.y, g.z - 0.10}, {m.lungo + 0.03, 0.27, 0.24}, l);
            c.cda = {0.03, 0.2, 0.2}, c.schiaccia = 9.0e3, c.gruppo = G;
            if (s.gotha()) c.cg = {0.21, g.y, g.z - 0.42}, c.semi = {0.96, 0.40, 0.46};      // una gondola intera, dal radiatore alla coda, posata sull'ala [M]
            const double xm = g.x + davanti * (m.lungo + 0.16);
            r.sede.elica = {xm, g.y, g.z};
            agg("mozzo dell'elica" + (g.nome.empty() || g.nome.ends_with('e') ? suo : " " + g.nome.substr(0, g.nome.size() - 1) + "a"), Tipo::mozzo, r.parte, {xm - davanti * 0.12, g.y, g.z}, s.masse.elica * 0.25, {xm, g.y, g.z}, {0.10, 0.10, 0.10}, l).cda = {0.01, 0.02, 0.02};
            r.mozzo = ultimo(), v.parti.back().gruppo = G;
            for (int k = 0; k < 2; ++k) {
                const double q = m.diametro_elica / 4.0;
                auto& a = agg(std::string(k ? "pala 2" : "pala 1") + del, Tipo::pala, r.mozzo, {xm, g.y, g.z}, s.masse.elica * 0.375, {xm, g.y, g.z + (k ? -q : q) * 0.85}, {0.05, 0.10, q}, l);
                a.schiaccia = 3.0e3, a.cda = {0.0, 0.03, 0.03}, a.gruppo = G, r.pala[static_cast<std::size_t>(k)] = ultimo();
            }
            const auto& q = g.radiatore;
            if (g.due_radiatori) {
                auto& altro = agg("radiatore destro", Tipo::radiatore, fus, {q[0], -q[1], q[2] - q[5]}, 7.0 + 0.175 * s.masse.acqua_l, {q[0], -q[1], q[2]}, {q[3], q[4], q[5]}, -1);
                altro.cda = {3.2 * q[4] * q[5], 3.0 * q[3] * q[5], 3.0 * q[3] * q[4]}, altro.schiaccia = 6.0e3, altro.gruppo = G;
            }
            auto& ra = agg(g.due_radiatori ? "radiatore sinistro" : "radiatore" + suo, Tipo::radiatore, g.due_radiatori ? fus : regge, {q[0], q[1], q[2] - q[5]}, (g.due_radiatori ? 0.5 : 1.0) * (14.0 + 0.35 * s.masse.acqua_l), {q[0], q[1], q[2]}, {q[3], q[4], q[5]}, l);
            ra.cda = {3.2 * q[4] * q[5], 3.0 * q[3] * q[5], 3.0 * q[3] * q[4]}, ra.schiaccia = 6.0e3, ra.gruppo = G, r.sede.radiatore = ultimo();
            const V3 o{g.olio[0], g.olio[1], g.olio[2]};
            auto& so = agg("serbatoio dell'olio" + suo, Tipo::serbatoio_olio, regge, o, s.masse.serbatoi * 0.05 + s.masse.olio_l * OLIO, o, {0.16, 0.13, 0.14}, l);
            so.interna = true, so.gruppo = G, r.sede.olio = ultimo();
            if (n == 0) {                       // il primo prende il posto che negli altri aerei ha l'unico
                v.sede = r.sede, v.id.motore = mot = r.parte, v.id.mozzo = r.mozzo, v.id.pala = r.pala;
            } else r.contrario = g.contrario, v.altri.push_back(std::move(r));
        }
    }

    void motore() {
        const auto& m = s.motore;
        const double lung = m.rotativo ? 0.20 : m.lungo;
        {
            auto& p = agg("motore", Tipo::motore, fus, {m.x - lung, 0, 0}, s.masse.motore, {m.x, 0, m.a_v ? m.z_albero + (s.masse.acqua_l > 0 ? 0.09 : 0.24) : 0.02}, m.a_v ? V3{lung, 0.36, s.masse.acqua_l > 0 ? 0.30 : 0.34} : V3{lung, m.rotativo ? m.raggio : 0.20, m.rotativo ? m.raggio : 0.36});
            p.interna = !m.rotativo, p.schiaccia = 1.1e5;
            p.cda = m.rotativo ? V3{0.16, 0.2, 0.2} : V3{0.0, 0, 0};
            mot = ultimo();
        }
        const double xm = std::max(s.fusoliera.x_muso, m.x + lung) + (s.fusoliera.stile == "camel" ? 0.05 : s.fusoliera.stile == "nieuport" ? 0.08 : 0.16);      // sul Camel l'elica sfiora il cofano
        {
            auto& p = agg("cofano", Tipo::cofano, m.rotativo ? mot : fus, {m.x - lung, 0, 0}, s.masse.cofano, {m.x + 0.02, 0, 0.02},
                          {lung + 0.06, m.rotativo ? m.raggio + 0.04 : 0.36, m.rotativo ? m.raggio + 0.04 : 0.42});
            p.cda = {m.rotativo ? 0.05 : 0.09, 0.45, 0.35}, p.schiaccia = 9.0e3;
        }
        agg("mozzo dell'elica", Tipo::mozzo, mot, {xm - 0.12, 0, m.z_elica}, s.masse.elica * 0.25, {xm, 0, m.z_elica}, {0.10, 0.10, 0.10}).cda = {0.01, 0.02, 0.02};
        const int mozzo = ultimo();
        for (int k = 0; k < 2; ++k) {
            const double r = m.diametro_elica / 4.0;
            auto& p = agg(k ? "pala 2" : "pala 1", Tipo::pala, mozzo, {xm, 0, m.z_elica}, s.masse.elica * 0.375, {xm, 0, m.z_elica + (k ? -r : r) * 0.85}, {0.05, 0.10, r});
            p.schiaccia = 3.0e3, p.cda = {0.0, 0.03, 0.03};
        }
        if (s.masse.acqua_l > 0) {   // radiatore nel piano centrale, come sugli Albatros, o in una cassetta sua
            const auto& c = s.radiatore;
            auto& p = c.a_parte ? agg("radiatore", Tipo::radiatore, fus, {c.x, c.y, c.z}, 14.0 + 0.35 * s.masse.acqua_l, {c.x, c.y, c.z}, {c.sx, c.sy, c.sz})
                                : agg("radiatore", Tipo::radiatore, fus, {s.superiore.x_attacco - 0.5, 0, s.superiore.z - 0.02}, 14.0 + 0.35 * s.masse.acqua_l,
                                      {s.superiore.x_attacco - 0.45, -0.20, s.superiore.z - 0.02}, {0.28, 0.22, 0.05});
            p.cda = c.a_parte ? V3{3.2 * c.sy * c.sz, 3.0 * c.sx * c.sz, 3.0 * c.sx * c.sy} : V3{0.07, 0.03, 0.05}, p.schiaccia = 6.0e3;
            v.parti[static_cast<std::size_t>(mot)].massa += 0.65 * s.masse.acqua_l - 14.0;
        }
    }

    std::function<void(const char*, V3, V3, double)> tanica_{};
    void in_ala() {                    // i serbatoi che stanno dentro il piano centrale: se quello se ne va, vanno con lui
        for (const auto& c : s.serbatoi)
            if (c.nell_ala) tanica_(c.nome.c_str(), {c.x, c.y, c.z}, {c.sx, c.sy, c.sz}, c.parte), v.parti.back().genitore = v.trova("piano centrale"), v.serbatoi.back().pressione = c.pressione;
    }
    void impianti() {
        const double xf = s.fusoliera.x_muso;
        const double mt = s.masse.serbatoi, tot = s.masse.benzina_l * BENZINA;
        auto tanica = [this, mt, tot](const char* nome, V3 cg, V3 semi, double parte) {
            agg(nome, Tipo::serbatoio, fus, cg, mt * parte * 0.85, cg, semi).interna = true;
            v.parti.back().schiaccia = 1.2e4;
            Serbatoio t;
            t.parte = ultimo(), t.kg = t.capienza = tot * parte, t.pressione = parte > 0.5;   // il principale va a pressione, quello in alto a caduta
            if (s.masse.capienza_l > 0) t.capienza = s.masse.capienza_l * BENZINA * parte;
            if (const V3 l = v.parti[static_cast<std::size_t>(t.parte)].semi; true) t.superficie = 8 * (l.x * l.y + l.y * l.z + l.z * l.x);
            v.serbatoi.push_back(t);
        };
        tanica_ = tanica;
        const double xs = s.motore.rotativo ? xf - 0.42 : s.fusoliera.x_abitacolo + 0.28;
        if (s.serbatoi.empty()) {
            tanica("serbatoio principale", {xs, 0, -0.08}, {0.24, 0.30, 0.27}, 0.84);
            tanica("serbatoio superiore", {xs - 0.02, 0, 0.32}, {0.18, 0.24, 0.09}, 0.16);
        }
        for (const auto& c : s.serbatoi) {
            if (c.nell_ala) continue;  // quando ci sarà l'ala
            tanica(c.nome.c_str(), {c.x, c.y, c.z}, {c.sx, c.sy, c.sz}, c.parte);
            v.serbatoi.back().pressione = c.pressione;
            if (c.fuori) v.parti.back().interna = false, v.parti.back().cda = {(s.doppia() ? 0.45 : 3.0) * c.sy * c.sz, 3.0 * c.sx * c.sz, 3.0 * c.sx * c.sy};      // sulla navicella stanno al riparo dei piloti
        }
        if (s.larga()) return;        // ognuno dei motori ha già il suo
        if (s.gruppi.empty()) {
        const V3 oo = s.olio.c_e ? V3{s.olio.x, s.olio.y, s.olio.z} : V3{xf - 0.10, 0.12, 0.22};
        agg("serbatoio dell'olio", Tipo::serbatoio_olio, fus, s.olio.c_e ? oo : V3{xf - 0.10, 0, 0.2}, mt * 0.15 + s.masse.olio_l * OLIO, oo, {0.09, 0.18, 0.14}).interna = true;
        v.sede.olio = ultimo(), v.sede.radiatore = v.trova("radiatore");
        v.motore.olio_kg = v.motore.olio0 = s.masse.olio_l * OLIO, v.motore.olio_p0 = v.motore.olio_p = s.motore.rotativo ? 0.6 : 1.5, v.motore.acqua_kg = v.motore.acqua0 = s.masse.acqua_l;
        }
        for (const auto& a : s.armi)
            if (!a.mobile && !a.sopra_ala && (!a.facoltativa || s.aggiunta)) arma(a, fus);
    }
    void arma(const SchedaArma& a, int regge) {
        Arma w;
        w.nome = a.nome, w.colpi = a.colpi, w.cadenza = w.ritmo = a.cadenza, w.v0 = a.v0, w.massa = a.massa_g * 1e-3, w.sepolta = a.sepolta, w.cartucce = a.cartucce;
        w.calibro = a.calibro_mm * 1e-3, w.k = a.frena_km * 1e-3, w.sbanda = a.sbanda, w.giri_colpo = a.giri_colpo, w.giri_min = a.giri_min, w.giri_max = a.giri_max, w.gelo_da = a.gelo_da, w.gelo_a = a.gelo_a, w.incrocio = a.incrocio;
        w.alzo = a.alzo * GRADI, w.fuori_disco = a.sopra_ala || a.mobile || s.idro(), w.mobile = a.mobile, w.posto = a.posto, w.caricatore = a.caricatore, w.cambio = a.cambio_s, w.dentro = a.caricatore > 0 ? std::min(a.caricatore, a.colpi) : a.colpi;
        const double kg = a.pesa > 0 ? a.pesa : s.masse.arma, kg_nastro = a.pesa_nastro > 0 ? a.pesa_nastro : s.masse.munizioni;
        auto& p = agg(a.nome, Tipo::arma, regge, {a.x - 0.2, a.y, a.z}, kg, {a.x, a.y, a.z}, {0.52, 0.05, 0.07});
        p.interna = a.sepolta, p.cda = {0.012, 0.03, 0.03};
        w.parte = ultimo(), w.bocca = {a.x + 0.62, a.y, a.z};
        if (a.mobile) {                // sul cerchio: riposa verso poppa, a canna un poco alta
            w.perno = {a.x, a.y, a.z}, w.raggio = a.cerchio, w.giro = a.posto == 1 && s.arma_avanti() ? 0.0 : PI, w.alzo = 0.20;
            if (a.poppa_x != 0) w.perni = {w.perno};
            if (a.poppa_x != 0 && s.aggiunta) p.massa += 4, w.perni.push_back({a.poppa_x, a.y, a.poppa_z});      // il treppiede in più: quattro chili di tubo [S]
            p.semi = {0.30, 0.30, 0.14}, p.giunto.pos = p.cg, p.cda = {0.05, 0.05, 0.02};
            w.bocca = w.culla() + w.asse() * 0.72;
            if (s.arma_avanti()) (a.posto == 2 ? v.comandi.mira_poppa : v.comandi.mira) = w.asse();      // finché nessuno la muove resta dov'è
        }
        const std::string dove = a.mobile ? (a.posto == 2 ? " del mitragliere" : " dell'osservatore") : a.sopra_ala ? " sull'ala" : a.y > 0 ? " sinistre" : a.y < 0 ? " destre" : "";
        if (a.mobile) agg("munizioni" + dove, Tipo::munizioni, s.larga() ? regge : abit, {a.x - 0.35, 0.20, s.grande() ? a.z - 0.95 : -0.25}, kg_nastro, {a.x - 0.38, 0.22, s.grande() ? a.z - 0.92 : -0.22}, {0.14, 0.09, 0.12}).interna = true;
        else if (a.cambio_s > 0) agg("munizioni" + dove, Tipo::munizioni, regge, {a.x - 0.04, a.y, a.z + 0.04}, kg_nastro, {a.x - 0.04, a.y, a.z + 0.09}, {0.10, 0.10, 0.05});      // il tamburo, sopra la culatta
        else if (a.sopra_ala) agg("munizioni" + dove, Tipo::munizioni, regge, {a.x - 0.1, a.y, a.z}, kg_nastro, {a.x - 0.05, a.y + 0.10, a.z}, {0.12, 0.05, 0.09});
        else agg("munizioni" + dove, Tipo::munizioni, regge, {a.x - 0.1, a.y, 0.05}, kg_nastro, {a.x - 0.12, a.y * 0.8, 0.08}, {0.12, 0.10, 0.14}).interna = true;
        w.nastro = ultimo(), w.pieni = a.colpi, w.pesa_piena = kg_nastro;
        v.armi.push_back(std::move(w));
    }

    // --- ali ---
    std::array<std::array<int, 4>, 2> sup_{{{-1, -1, -1, -1}, {-1, -1, -1, -1}}}, inf_ = sup_;   // [lato: 0 sinistra, 1 destra][tratto]

    void striscia(int parte, int piano, const SchedaAla& a, double y0, double y1, int lato, double riduzione, int mobile, double quota) {
        Striscia t;
        const double g = a.diedro * GRADI, i = a.incidenza * GRADI, ym = (y0 + y1) / 2;
        t.parte = parte, t.piano = piano, t.corda = a.corda, t.area = a.corda * (y1 - y0) * riduzione * s.piena;
        t.c = {std::cos(i), 0, std::sin(i)}, t.s = {0, std::cos(g), lato * std::sin(g)}, t.n = unita(vett(t.c, t.s));
        t.pos = {a.x_attacco - a.indietro(ym) - 0.25 * a.corda, lato * ym, a.z + (ym - a.semicentro) * std::tan(g)};
        t.mobile = mobile, t.quota_mobile = quota;
        if (mobile >= 0) t.comando[0] = lato * 0.165 * a.presa_alettone;   // 20° di corsa per l'efficacia di una superficie di un quarto di corda
        v.strisce.push_back(t);
    }

    Parte& pannello(const std::string& nome, int gen, const SchedaAla& a, double y0, double y1, int lato, double massa) {
        const double g = a.diedro * GRADI, i = a.incidenza * GRADI, ym = (y0 + y1) / 2;
        const double z = a.z + (ym - a.semicentro) * std::tan(g), xc = a.x_attacco - a.indietro(ym) - 0.5 * a.corda;
        const double ze = a.z + (y0 - a.semicentro) * std::tan(g);
        auto& p = agg(nome, Tipo::ala, gen, {a.x_attacco - a.indietro(y0) - 0.35 * a.corda, lato * y0, ze}, massa, {xc, lato * ym, z}, {a.corda / 2, (y1 - y0) / 2, 0.035 * a.corda}, lato);
        p.ax = {std::cos(i), 0, std::sin(i)}, p.ay = {0, std::cos(g), lato * std::sin(g)}, p.az = unita(vett(p.ax, p.ay));
        p.giunto.due = a.longheroni.size() == 2;
        p.giunto.vivo = {1.0, p.giunto.due ? 1.0 : 0.0};
        p.schiaccia = 5.0e3;
        return p;
    }

    void ali() {
        const auto& a = s.superiore;
        const auto& b = s.inferiore;
        int centro = -1;
        {
            auto& p = agg("piano centrale", Tipo::ala, fus, {a.x_attacco - 0.4 * a.corda, 0, a.z}, s.masse.ala_superiore * a.semicentro / a.semiapertura,
                          {a.x_attacco - 0.5 * a.corda, 0, a.z}, {a.corda / 2, a.semicentro, 0.035 * a.corda});
            const double i = a.incidenza * GRADI;
            p.ax = {std::cos(i), 0, std::sin(i)}, p.az = unita(vett(p.ax, p.ay));
            p.piano = 1, p.tratto = -1, p.giunto.due = a.longheroni.size() == 2, p.schiaccia = 5.0e3;
            centro = ultimo();
            for (int l : {1, -1}) striscia(centro, 0, a, 0.0, a.semicentro, l, 0.92, -1, 0);
        }
        if (s.larga()) {               // anche l'ala bassa è continua fra le travi, sotto la navicella; o fra i due motori, sotto la fusoliera
            auto& p = agg("piano centrale inferiore", Tipo::ala, fus, {b.x_attacco - 0.4 * b.corda, 0, b.z}, s.masse.ala_inferiore * b.semicentro / b.semiapertura + (s.bimotore() ? s.masse.castello : 0.0),
                          {b.x_attacco - 0.5 * b.corda, 0, b.z}, {b.corda / 2, b.semicentro, 0.035 * b.corda});
            const double i = b.incidenza * GRADI;
            p.ax = {std::cos(i), 0, std::sin(i)}, p.az = unita(vett(p.ax, p.ay));
            p.piano = -1, p.tratto = -1, p.giunto.due = b.longheroni.size() == 2, p.schiaccia = 5.0e3;
            centro_basso = ultimo();
            for (int l : {1, -1}) striscia(centro_basso, 1, b, 0.0, b.semicentro, l, 0.86, -1, 0);
        }
        for (int k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1;
            for (int quale = 0; quale < 2; ++quale) {
                const SchedaAla& w = quale == 0 ? a : b;
                const std::string base = std::string(quale == 0 ? "ala superiore" : "ala inferiore") + lato_f(l);
                const auto y = w.tratti();
                const double m = (quale == 0 ? s.masse.ala_superiore * (1 - a.semicentro / a.semiapertura) : s.masse.ala_inferiore * (s.larga() ? 1 - b.semicentro / b.semiapertura : 1.0)) / 2;
                const int quanti = w.pannelli(), ultima = quanti - 1;
                const char* nomi[4]{" interna", quanti == 4 ? " media" : " esterna", quanti == 4 ? " esterna" : " estremità", " estremità"};
                int gen = quale == 0 ? centro : centro_basso >= 0 ? centro_basso : fus;
                int est = -1;
                for (int J = 0; J < quanti; ++J) {
                    const std::size_t j = static_cast<std::size_t>(J);
                    auto& p = pannello(base + nomi[j], gen, w, y[j], y[j + 1], l, m * (y[j + 1] - y[j]) / (y[static_cast<std::size_t>(quanti)] - y[0]));
                    p.piano = quale == 0 ? 1 : -1, p.tratto = J;
                    if (J == ultima) p.schiaccia = 2.5e3;
                    gen = ultimo();
                    (quale == 0 ? sup_ : inf_)[static_cast<std::size_t>(k)][j] = gen;
                    if (J == ultima - 1) est = gen;
                }
                int al = -1;
                if (w.alettoni) {
                    const double g = w.diedro * GRADI, ym = (w.inizio_alettone + w.semiapertura) / 2, ca = w.corda * w.corda_alettone, xu = w.x_attacco - w.indietro(ym) - w.corda;
                    auto& p = agg(std::string(quale == 1 && a.alettoni ? "alettone inferiore" : "alettone") + lato_m(l), Tipo::alettone, est, {xu + ca, l * ym, w.z + (ym - w.semicentro) * std::tan(g)}, 2.2,
                                  {xu + ca / 2, l * ym, w.z + (ym - w.semicentro) * std::tan(g)}, {ca / 2, (w.semiapertura - w.inizio_alettone) / 2, 0.02}, l);
                    p.ay = {0, std::cos(g), l * std::sin(g)}, p.az = unita(vett(p.ax, p.ay)), p.schiaccia = 1.5e3, p.piano = quale == 0 ? 1 : -1;
                    al = ultimo();
                }
                const auto& id = (quale == 0 ? sup_ : inf_)[static_cast<std::size_t>(k)];
                const std::size_t U = static_cast<std::size_t>(ultima);
                for (std::size_t j = 0; j + 1 < U; ++j) {
                    const double ymez = (y[j] + y[j + 1]) / 2;
                    striscia(id[j], quale, w, y[j], ymez, l, 1.0, -1, 0), striscia(id[j], quale, w, ymez, y[j + 1], l, 1.0, -1, 0);
                }
                const double yest = (y[U - 1] + y[U]) / 2;
                const bool mob = al >= 0;
                const bool qui = mob && yest > w.inizio_alettone + 0.10;   // l'alettone può cominciare a metà della campata esterna
                striscia(id[U - 1], quale, w, y[U - 1], yest, l, 1.0, qui ? al : -1, qui || !mob ? w.corda_alettone : 0.0), striscia(id[U - 1], quale, w, yest, y[U], l, 1.0, mob ? al : -1, w.corda_alettone);
                striscia(id[U], quale, w, y[U], y[U + 1], l, 0.80, mob ? al : -1, w.corda_alettone);
            }
        }
        controventi();
    }

    V3 punto_ala(const SchedaAla& a, double y, int lato, double corda) const {
        return {a.x_attacco - a.indietro(y) - corda * a.corda, lato * y, a.z + (y - a.semicentro) * std::tan(a.diedro * GRADI)};
    }

    std::string quale_campata(int n) const {
        const int q = s.superiore.campate();
        return q == 1 ? "" : n == 0 ? " interno" : n == q - 1 ? " esterno" : " medio";
    }
    void controventi() {
        const auto& a = s.superiore;
        const auto& b = s.inferiore;
        auto asta = [&](const std::string& nome, Tipo t, int gen, V3 p0, V3 p1, double massa, int lato, double cda) {
            const V3 d = p1 - p0;
            auto& p = agg(nome, t, gen, p0, massa, (p0 + p1) * 0.5, {0.045, 0.016, norma(d) / 2}, lato);
            p.az = unita(d), p.ay = unita(vett(p.az, {1, 0, 0})), p.ax = vett(p.ay, p.az);
            p.cda = {cda, 0.04, 0.02}, p.schiaccia = 4.0e3;
        };
        const double xa[2]{a.longheroni.front(), a.longheroni.back()}, xb[2]{b.longheroni.front(), b.longheroni.back()};
        const char* quale[2]{" anteriore", " posteriore"};
        const int campate = a.campate();
        const auto ya = a.tratti(), yb = b.tratti();
        for (int k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1;
            if (a.ausiliario_y > 0)
                for (int t = 0; t < 2; ++t) asta(std::string("montante ausiliario") + quale[t] + lato_m(l), Tipo::montante, inf_[static_cast<std::size_t>(k)][0], punto_ala(b, a.ausiliario_y, l, xb[t]), punto_ala(a, a.ausiliario_y, l, xa[t]), 0.7, l, 0.007);
            if (a.esterno_y > 0)       // la V: tutt'e due le gambe partono dallo stesso piede
                for (int t = 0; t < 2; ++t) {
                    asta(std::string("montante a V") + quale[t] + lato_m(l), Tipo::montante, inf_[static_cast<std::size_t>(k)][static_cast<std::size_t>(campate - 1)], punto_ala(b, yb[static_cast<std::size_t>(campate)], l, xb[t]), punto_ala(a, a.esterno_y, l, xa[t]), s.masse.montanti / 8, l, 0.013);
                    v.parti.back().capo = sup_[static_cast<std::size_t>(k)][a.esterno_y > ya[static_cast<std::size_t>(campate + 1)] ? static_cast<std::size_t>(campate + 1) : static_cast<std::size_t>(campate)], v.id.puntone[static_cast<std::size_t>(k)][static_cast<std::size_t>(t)] = ultimo();
                }
            for (int n = 0; n < campate; ++n) {
                const std::string dove = quale_campata(n);
                const std::size_t N = static_cast<std::size_t>(n);
                for (int t = 0; t < 2; ++t) {
                    asta("montante" + dove + quale[t] + lato_m(l), Tipo::montante, inf_[static_cast<std::size_t>(k)][N], punto_ala(b, yb[N + 1], l, xb[t]), punto_ala(a, ya[N + 1], l, xa[t]),
                         s.masse.montanti / (a.esterno_y > 0 ? 8 : 4) / campate, l, 0.016);
                    v.parti.back().capo = sup_[static_cast<std::size_t>(k)][N];
                    if (n == 0 && s.travi.traliccio) {      // dall'ala bassa a quella alta, filati: quattro dove attaccano le travi, e quattro ai lati della navicella, che ci sta appesa in mezzo
                        const double x = a.x_attacco - xa[t] * a.corda, x1 = b.x_attacco - xb[t] * b.corda;
                        asta(std::string("montante della trave") + quale[t] + lato_m(l), Tipo::cabana, centro_basso, {x1, l * s.travi.y, b.z}, {x, l * s.travi.y, a.z}, s.masse.cabane / 6, l, 0.014);
                        asta(std::string("montante della navicella") + quale[t] + lato_m(l), Tipo::cabana, centro_basso, {x1, l * 1.085 * s.fusoliera.semilarghezza, b.z}, {x, l * 1.085 * s.fusoliera.semilarghezza, a.z}, s.masse.cabane / 12, l, 0.012);
                    } else if (n == 0 && s.gotha()) {      // un ritto davanti e uno dietro a ogni motore, e quattro corti dal dorso al mezzo dell'ala [M]
                        const double x = a.x_attacco - xa[t] * a.corda, x1 = b.x_attacco - xb[t] * b.corda;
                        asta(std::string("montante del motore") + quale[t] + lato_m(l), Tipo::cabana, centro_basso, {x1, l * s.gruppi[0].y, b.z}, {x, l * s.gruppi[0].y, a.z}, s.masse.cabane / 6, l, 0.014);
                        asta(std::string("montante di cabana") + quale[t] + lato_m(l), Tipo::cabana, fus, {x, l * 0.86 * s.fusoliera.semilarghezza, 0.92 * s.fusoliera.semialtezza}, {x, l * 0.86 * s.fusoliera.semilarghezza, a.z}, s.masse.cabane / 12, l, 0.009);
                    } else if (n == 0 && s.bimotore()) {   // dalla spalla della fusoliera salgono di sbieco verso i motori; un'altra coppia, più sottile, si chiude in mezzo all'ala [F: disegno quotato francese]
                        const double x = a.x_attacco - xa[t] * a.corda, y = 0.98 * s.fusoliera.semilarghezza, su = 0.92 * s.fusoliera.semialtezza;
                        asta(std::string("montante di cabana") + quale[t] + lato_m(l), Tipo::cabana, fus, {x, l * y, su}, {x, l * 0.755 * a.semicentro, a.z}, s.masse.cabane / 6, l, 0.012);
                        asta(std::string("montante di mezzo") + quale[t] + lato_m(l), Tipo::cabana, fus, {x, l * y, su}, {x, l * 0.05, a.z}, s.masse.cabane / 12, l, 0.009);
                    } else if (n == 0 && s.grande()) {     // quattro ritti sulle travi, e quattro più sottili ai lati della navicella [misure sul trittico]
                        const double x = a.x_attacco - xa[t] * a.corda, su = s.travi.z + s.travi.semialtezza;
                        asta(std::string("montante della trave") + quale[t] + lato_m(l), Tipo::cabana, trave_[static_cast<std::size_t>(k)], {x, l * s.travi.y, su}, {x, l * s.travi.y, a.z}, s.masse.cabane / 6, l, 0.012);
                        asta(std::string("montante della navicella") + quale[t] + lato_m(l), Tipo::cabana, fus, {x, l * 0.95 * s.fusoliera.semilarghezza, s.fusoliera.semialtezza * 0.9}, {x, l * 1.05 * s.fusoliera.semilarghezza, a.z}, s.masse.cabane / 12, l, 0.008);
                    } else if (n == 0)
                        asta(std::string("montante di cabana") + quale[t] + lato_m(l), Tipo::cabana, fus, s.piedi_cabane.y > 0 ? V3{t ? s.piedi_cabane.x_dietro : s.piedi_cabane.x_davanti, l * s.piedi_cabane.y, t ? s.piedi_cabane.z_dietro : s.piedi_cabane.z_davanti} : V3{a.x_attacco - xa[t] * a.corda, l * (s.motore.rotativo ? 0.32 : 0.37), s.fusoliera.semialtezza * (s.motore.rotativo ? 0.9 : 0.54)},
                             {a.x_attacco - xa[t] * a.corda, (s.fusoliera.stile == "nieuport" && t) || s.fusoliera.stile == "pomilio" || s.fusoliera.stile == "sva" || s.fusoliera.stile == "sia" ? l * 0.02 : l * a.semicentro * (s.motore.rotativo ? 0.9 : 0.98), a.z}, s.masse.cabane / 4, l, 0.009);   // l'Albatros le ha divaricate [F25]
                    const V3 basso = n == 0 ? V3{b.x_attacco - xb[t] * b.corda, l * b.semicentro, b.z} : punto_ala(b, yb[N], l, xb[t]), alto = punto_ala(a, ya[N + 1], l, xa[t]);
                    if (a.rigida) {                 // dal fianco della fusoliera un puntone di tubo sale alla prima testa della W: tira in volo e spinge a terra, da solo
                        Cavo c;
                        c.nome = "puntone" + dove + quale[t] + lato_m(l);
                        c.tipo = Fune::volo, c.lato = l, c.trave = t, c.campata = n, c.diametro = 0.034, c.asta = true;
                        c.punti = {V3{b.x_attacco - xb[t] * b.corda, l * s.fusoliera.semilarghezza, 0.08}, alto};
                        c.passa = {fus, sup_[static_cast<std::size_t>(k)][N]};
                        v.cavi.push_back(std::move(c));
                        continue;
                    }
                    for (int f = 0; f < 2; ++f) {   // i tiranti di volo sono doppi
                        Cavo c;
                        c.nome = "tirante di volo" + dove + quale[t] + lato_m(l) + (f ? " (secondo)" : " (primo)");
                        c.tipo = Fune::volo, c.lato = l, c.trave = t, c.campata = n, c.diametro = 0.005;
                        const V3 o{0.03 * (f ? 1 : -1), 0, 0};
                        c.punti = {basso + o, alto + o};
                        c.passa = {n == 0 ? (centro_basso >= 0 ? centro_basso : fus) : inf_[static_cast<std::size_t>(k)][N - 1], sup_[static_cast<std::size_t>(k)][N]};
                        v.cavi.push_back(std::move(c));
                    }
                    Cavo c;
                    c.nome = "tirante d'atterraggio" + dove + quale[t] + lato_m(l);
                    c.tipo = Fune::atterraggio, c.lato = l, c.trave = t, c.campata = n, c.diametro = 0.005;
                    c.punti = {n == 0 ? V3{a.x_attacco - xa[t] * a.corda, l * a.semicentro, a.z} : punto_ala(a, ya[N], l, xa[t]), punto_ala(b, yb[N + 1], l, xb[t])};
                    c.passa = {n == 0 ? fus : sup_[static_cast<std::size_t>(k)][N - 1], inf_[static_cast<std::size_t>(k)][N]};
                    v.cavi.push_back(std::move(c));
                }
            }
        }
    }

    void impennaggi() {
        const auto& c = s.coda;
        const double m = s.masse.impennaggi;
        const double corda = c.corda_stabilizzatore + c.corda_equilibratore;
        for (int l : {1, -1}) {
            auto& p = agg(std::string("stabilizzatore") + lato_m(l), Tipo::stabilizzatore, coda, {c.x_stabilizzatore, l * 0.12, c.z_stabilizzatore}, m * 0.24,
                          {c.x_stabilizzatore, l * c.semiapertura * 0.52, c.z_stabilizzatore}, {c.corda_stabilizzatore / 2, c.semiapertura * 0.48, 0.025}, l);
            p.schiaccia = 2.5e3;
            const int st = ultimo();
            auto& e = agg(std::string("equilibratore") + lato_m(l), Tipo::equilibratore, st, {c.x_stabilizzatore - c.corda_stabilizzatore / 2, l * c.semiapertura * 0.5, c.z_stabilizzatore},
                          m * 0.13, {c.x_stabilizzatore - corda / 2, l * c.semiapertura * 0.52, c.z_stabilizzatore}, {c.corda_equilibratore / 2, c.semiapertura * 0.48, 0.02}, l);
            e.schiaccia = 1.5e3;
            Striscia t;
            t.parte = st, t.piano = 2, t.coda = true, t.corda = corda, t.area = corda * c.semiapertura * s.piena_coda;
            const double i = c.incidenza * GRADI;
            t.c = {std::cos(i), 0, std::sin(i)}, t.s = {0, 1, 0}, t.n = unita(vett(t.c, t.s));
            t.pos = {c.x_stabilizzatore + c.corda_stabilizzatore / 2 - 0.25 * corda, l * c.semiapertura * 0.48, c.z_stabilizzatore};
            t.mobile = ultimo(), t.quota_mobile = c.corda_equilibratore / corda, t.comando[1] = -0.27;
            v.strisce.push_back(t);
        }
        const double zd = s.z_deriva, zc = zd + c.altezza / 2, cv = c.corda_deriva + c.corda_timone;
        agg("deriva", Tipo::deriva, coda, {c.x_deriva, 0, zd}, m * 0.08, {c.x_deriva, 0, zc - 0.05}, {c.corda_deriva / 2, 0.025, c.altezza * 0.42}).schiaccia = 2.0e3;
        const int d = ultimo();
        agg("timone", Tipo::timone, coda, {c.x_deriva - c.corda_deriva / 2, 0, zd}, m * 0.18, {c.x_deriva - cv / 2, 0, zc}, {c.corda_timone / 2, 0.02, c.altezza * (s.nieuport27() ? 0.42 : s.fusoliera.stile == "scafo_w18" ? 0.49 : 0.55)}).schiaccia = 1.5e3;      // il mezzo cuore del 27 in basso si ritira: un rettangolo intero, a coda giù, toccherebbe l'erba
        const int tm = ultimo();
        Striscia t;
        t.piano = 3, t.coda = true, t.c = {1, 0, 0}, t.s = {0, 0, 1}, t.n = {0, 1, 0}, t.corda = cv;
        t.parte = d, t.area = c.corda_deriva * c.altezza * s.piena_deriva, t.pos = {c.x_deriva, 0, zc}, t.comando[2] = 0.12, t.mobile = tm, t.quota_mobile = 0.0;
        v.strisce.push_back(t);
        t.parte = tm, t.area = c.corda_timone * c.altezza * 1.1, t.pos = {c.x_deriva - cv / 2, 0, zc}, t.comando[2] = 0.40, t.mobile = tm, t.quota_mobile = 1.0;
        v.strisce.push_back(t);
        if (s.idro()) return;              // uno scafo non ha pattino
        const double giu = s.carrello.z_pattino, su = std::max(-0.15, giu + 0.08);      // dove la coda è sottile e alta, come nell'R.E.8, il pattino s'infila nella fusoliera: spesso almeno otto centimetri
        auto& p = agg("pattino di coda", Tipo::pattino, coda, {s.x_pattino + 0.20, 0, su}, s.masse.pattino, {s.x_pattino, 0, (giu + su) / 2}, {0.12, 0.03, (su - giu) / 2});
        p.schiaccia = 9.0e3, p.cda = {0.006, 0.02, 0.01};
    }

    // Il Voisin: un piano di coda tutto mobile in cima alle travi, e un timone solo, alto due metri e settanta, che lo attraversa [M]
    void impennaggi_a_punta() {
        const auto& c = s.coda;
        const double m = s.masse.impennaggi, corda = c.corda_stabilizzatore + c.corda_equilibratore, zp = c.z_stabilizzatore, i = c.incidenza * GRADI;
        for (int k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1;
            agg(std::string("stabilizzatore") + lato_m(l), Tipo::stabilizzatore, codetta_[static_cast<std::size_t>(k)], {c.x_stabilizzatore, l * 0.10, zp}, m * 0.14, {c.x_stabilizzatore, l * c.semiapertura * 0.5, zp}, {c.corda_stabilizzatore / 2, c.semiapertura * 0.49, 0.03}, l).schiaccia = 3.0e3;
            const int st = ultimo();
            agg(std::string("equilibratore") + lato_m(l), Tipo::equilibratore, st, {c.x_stabilizzatore - c.corda_stabilizzatore / 2, l * c.semiapertura * 0.5, zp}, m * 0.18, {c.x_stabilizzatore - corda / 2, l * c.semiapertura * 0.51, zp}, {c.corda_equilibratore / 2, c.semiapertura * 0.48, 0.02}, l).schiaccia = 1.5e3;
            const int eq = ultimo();
            for (int j = 0; j < 2; ++j) {
                Striscia t;
                t.parte = st, t.piano = 2, t.coda = true, t.corda = corda, t.area = corda * c.semiapertura * 0.48;
                t.c = {std::cos(i), 0, std::sin(i)}, t.s = {0, 1, 0}, t.n = unita(vett(t.c, t.s));
                t.pos = {c.x_stabilizzatore + c.corda_stabilizzatore / 2 - 0.25 * corda, l * c.semiapertura * (j ? 0.74 : 0.25), zp};
                t.mobile = eq, t.quota_mobile = c.corda_equilibratore / corda, t.comando[1] = -0.27;
                v.strisce.push_back(t);
            }
        }
        const double giu = s.z_deriva, zc = giu + c.altezza / 2;
        agg("timone", Tipo::timone, codetta_[0], {c.x_deriva, 0, s.travi.z_coda}, m * 0.36, {c.x_deriva - c.corda_timone / 2, 0, zc}, {c.corda_timone / 2, 0.025, c.altezza * 0.5}).schiaccia = 1.8e3;
        Striscia t;
        t.piano = 3, t.coda = true, t.c = {1, 0, 0}, t.s = {0, 0, 1}, t.n = {0, 1, 0}, t.corda = c.corda_timone;
        t.parte = ultimo(), t.area = c.corda_timone * c.altezza * 0.93, t.pos = {c.x_deriva - c.corda_timone * 0.25, 0, zc}, t.comando[2] = 0.36, t.mobile = ultimo(), t.quota_mobile = 1.0;
        v.strisce.push_back(t);
        const double fondo = s.carrello.z_pattino, alto = std::max(fondo + 0.06, giu + 0.02);
        auto& p = agg("pattino di coda", Tipo::pattino, codetta_[0], {s.x_pattino, 0, alto}, s.masse.pattino, {s.x_pattino, 0, (alto + fondo) / 2}, {0.12, 0.03, (alto - fondo) / 2});
        p.schiaccia = 9.0e3, p.cda = {0.006, 0.02, 0.01};
    }

    // Quattro ruote, ognuna con la sua molla: due sotto il muso e due sotto l'ala, un asse per coppia [F, M]
    void carrello_a_quattro() {
        const auto& c = s.carrello;
        const double m = s.masse.carrello;
        for (int k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1;
            const std::size_t K = static_cast<std::size_t>(k);
            const V3 su{c.x - 0.10, l * 0.62 * c.semicarreggiata, s.inferiore.z - 0.04}, giu{c.x, l * c.semicarreggiata * 0.92, c.z_asse};
            auto& p = agg(std::string("gamba") + lato_f(l), Tipo::gamba, centro_basso, su, m * 0.14, (su + giu) * 0.5, {0.10, 0.05, norma(su - giu) / 2}, l);
            p.az = unita(su - giu), p.ay = unita(vett(p.az, {1, 0, 0})), p.ax = vett(p.ay, p.az), p.cda = {0.03, 0.05, 0.02}, p.schiaccia = 2.0e4, v.id.gamba[K] = ultimo();
            agg(std::string("asse") + lato_m(l), Tipo::asse, v.id.gamba[K], giu, m * 0.05, {c.x, l * c.semicarreggiata * 0.5, c.z_asse}, {0.03, c.semicarreggiata * 0.5, 0.03}, l).cda = {0.02, 0.0, 0.03};
            const int as = ultimo();
            if (k == 0) v.id.asse = as;
            auto& r = agg(std::string("ruota") + lato_f(l), Tipo::ruota, as, {c.x, l * c.semicarreggiata, c.z_asse}, m * 0.14, {c.x, l * c.semicarreggiata, c.z_asse}, {c.raggio_ruota, 0.06, c.raggio_ruota}, l);
            r.cda = {0.045, 0.32, 0.05}, r.schiaccia = 3.0e4, r.porta = 0.45, v.id.ruota[K] = ultimo();
        }
        const V3 su{c.x_prua - 0.30, 0, s.fusoliera.sezioni.empty() ? -s.fusoliera.semialtezza : s.fusoliera.sezioni.front().giu}, giu{c.x_prua, 0, c.z_prua};
        auto& p = agg("gamba di prua", Tipo::gamba, prua, su, m * 0.16, (su + giu) * 0.5, {0.08, c.y_prua * 0.7, norma(su - giu) / 2});
        p.az = unita(su - giu), p.ax = unita(vett(p.ay, p.az)), p.cda = {0.05, 0.05, 0.02}, p.schiaccia = 1.6e4;
        const int g = ultimo();
        for (int l : {1, -1}) {
            auto& r = agg(std::string("ruota di prua") + lato_f(l), Tipo::ruota, g, {giu.x, l * c.y_prua, giu.z}, m * 0.09, {giu.x, l * c.y_prua, giu.z}, {c.raggio_prua, 0.05, c.raggio_prua}, l);
            r.cda = {0.03, 0.18, 0.04}, r.schiaccia = 1.8e4, r.porta = 0.30;
        }
    }

    // Un piano solo sopra le due travi, e sopra il piano tre timoni senza deriva. Le due metà del piano stanno ognuna sulla sua trave
    void impennaggi_doppi() {
        const auto& c = s.coda;
        const double m = s.masse.impennaggi, corda = c.corda_stabilizzatore + c.corda_equilibratore, zp = c.z_stabilizzatore;
        int st[2]{};
        for (int k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1;
            const std::size_t K = static_cast<std::size_t>(k);
            auto& p = agg(std::string("stabilizzatore") + lato_m(l), Tipo::stabilizzatore, codetta_[K], {c.x_stabilizzatore, l * s.travi.y, zp - 0.03}, m * 0.24, {c.x_stabilizzatore, l * c.semiapertura * 0.5, zp}, {c.corda_stabilizzatore / 2, c.semiapertura * 0.5, 0.035}, l);
            p.schiaccia = 3.0e3, st[k] = ultimo();
            auto& e = agg(std::string("equilibratore") + lato_m(l), Tipo::equilibratore, st[k], {c.x_stabilizzatore - c.corda_stabilizzatore / 2, l * c.semiapertura * 0.5, zp}, m * 0.12,
                          {c.x_stabilizzatore - corda / 2, l * c.semiapertura * 0.51, zp}, {c.corda_equilibratore / 2, c.semiapertura * 0.49, 0.02}, l);
            e.schiaccia = 1.5e3;
            const int eq = ultimo();
            for (int j = 0; j < 2; ++j) {       // due strisce: una fra le travi, una fuori
                Striscia t;
                t.parte = st[k], t.piano = 2, t.coda = true, t.corda = corda, t.area = corda * c.semiapertura * (j ? 0.46 : 0.50);
                const double i = c.incidenza * GRADI;
                t.c = {std::cos(i), 0, std::sin(i)}, t.s = {0, 1, 0}, t.n = unita(vett(t.c, t.s));
                t.pos = {c.x_stabilizzatore + c.corda_stabilizzatore / 2 - 0.25 * corda, l * c.semiapertura * (j ? 0.74 : 0.25), zp};
                t.mobile = eq, t.quota_mobile = c.corda_equilibratore / corda, t.comando[1] = -0.27;
                v.strisce.push_back(t);
            }
        }
        const double zc = zp + 0.04 + c.altezza / 2;
        const char* quale[3]{"timone sinistro", "timone centrale", "timone destro"};
        for (int j = 0; j < 3; ++j) {
            const double y = (1 - j) * s.travi.y;
            const int regge = j == 0 ? codetta_[0] : j == 2 ? codetta_[1] : st[0];
            agg(quale[j], Tipo::timone, regge, {c.x_deriva, y, zp + 0.04}, m * 0.09, {c.x_deriva - c.corda_timone * 0.36, y, zc}, {c.corda_timone / 2, 0.025, c.altezza * 0.5}, 1 - j).schiaccia = 1.8e3;
            Striscia t;
            t.piano = 3, t.coda = true, t.c = {1, 0, 0}, t.s = {0, 0, 1}, t.n = {0, 1, 0}, t.corda = c.corda_timone;
            t.parte = ultimo(), t.area = c.corda_timone * c.altezza * 0.86, t.pos = {c.x_deriva - c.corda_timone * 0.12, y, zc - 0.05}, t.comando[2] = 0.36, t.mobile = ultimo(), t.quota_mobile = 1.0;
            v.strisce.push_back(t);
        }
        for (int k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1;
            const double x = s.travi.traliccio ? s.x_pattino : s.fusoliera.x_fine + 0.45, su = s.travi.z_coda - s.travi.semialtezza_coda, giu = s.carrello.z_pattino;
            auto& p = agg(std::string("pattino di coda") + lato_m(l), Tipo::pattino, codetta_[static_cast<std::size_t>(k)], {x + 0.30, l * s.travi.y, su}, s.masse.pattino / 2, {x, l * s.travi.y, (su + giu) / 2}, {0.16, 0.035, (su - giu) / 2}, l);
            p.schiaccia = 1.4e4, p.cda = {0.008, 0.02, 0.01};
        }
    }

    // Quattro ruote sotto ogni trave, a coppie, e due davanti che toccano solo se si punta il muso
    void carrelli() {
        const auto& c = s.carrello;
        const auto& t = s.travi;
        const double m = s.masse.carrello;
        for (int k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1;
            const std::size_t K = static_cast<std::size_t>(k);
            const bool leggero = t.traliccio || s.bimotore();      // due ruote e non quattro, appese all'ala bassa
            const double yc = s.y_carrello();
            const V3 su{c.x - 0.10, l * yc, leggero ? s.inferiore.z - 0.04 : t.z - t.semialtezza}, giu{c.x, l * yc, c.z_asse};
            auto& p = agg(std::string("gamba") + lato_f(l), Tipo::gamba, leggero ? centro_basso : trave_[K], su, m * 0.10, (su + giu) * 0.5, {leggero ? 0.45 : 0.55, leggero ? 0.05 : t.semilarghezza, norma(su - giu) / 2}, l);
            p.cda = {0.05, 0.10, 0.05}, p.schiaccia = 2.6e4, v.id.gamba[K] = ultimo();
            agg(std::string("asse") + lato_m(l), Tipo::asse, v.id.gamba[K], giu, m * 0.06, giu, {0.05, c.semicarreggiata, 0.03}, l).cda = {0.02, 0.0, 0.05};
            const int as = ultimo();
            if (k == 0) v.id.asse = as;
            for (int f : {1, -1}) {             // la coppia di fuori e quella di dentro
                const double y = l * (yc + f * c.semicarreggiata);
                auto& r = agg(leggero ? std::string("ruota") + lato_f(l) + (f > 0 ? " esterna" : " interna") : std::string("ruote") + (l > 0 ? " sinistre" : " destre") + (f > 0 ? " esterne" : " interne"), Tipo::ruota, as, {c.x, y, c.z_asse}, m * 0.14, {c.x, y, c.z_asse}, {c.raggio_ruota, leggero ? 0.06 : 0.12, c.raggio_ruota}, l);
                r.cda = leggero ? V3{0.036, 0.30, 0.05} : V3{0.075, 0.34, 0.09}, r.schiaccia = 3.4e4, r.porta = 0.5;
                if (f > 0) v.id.ruota[K] = ultimo();
            }
        }
        if (c.x_prua == 0) return;
        const V3 su{c.x_prua - 0.45, 0, -0.75 * s.fusoliera.semialtezza}, giu{c.x_prua, 0, c.z_prua};
        auto& p = agg("gamba di prua", Tipo::gamba, prua, su, m * 0.05, (su + giu) * 0.5, {0.20, 0.30, norma(su - giu) / 2});
        p.cda = {0.03, 0.06, 0.02}, p.schiaccia = 1.4e4;
        const int g = ultimo();
        for (int l : {1, -1}) {
            auto& r = agg(std::string("ruota di prua") + lato_f(l), Tipo::ruota, g, {giu.x, l * 0.22, giu.z}, m * 0.035, {giu.x, l * 0.24, giu.z}, {c.raggio_prua, 0.06, c.raggio_prua}, l);
            r.cda = {0.03, 0.18, 0.04}, r.schiaccia = 1.6e4, r.porta = 0.35;
        }
    }

    void carrello() {
        const auto& c = s.carrello;
        const double m = s.masse.carrello;
        for (int l : {1, -1}) {
            const V3 su{c.x, l * s.fusoliera.semilarghezza * 0.9, -s.fusoliera.semialtezza * 0.9}, giu{c.x, l * c.semicarreggiata * 0.82, c.z_asse};
            auto& p = agg(std::string("gamba") + lato_f(l), Tipo::gamba, fus, su, m * 0.16, (su + giu) * 0.5, {0.32, 0.03, norma(su - giu) / 2}, l);
            p.az = unita(su - giu), p.ay = unita(vett(p.az, {1, 0, 0})), p.ax = vett(p.ay, p.az);
            p.cda = {0.022, 0.05, 0.02}, p.schiaccia = 1.2e4;
        }
        agg("asse", Tipo::asse, fus, {c.x, 0, c.z_asse}, m * 0.18, {c.x, 0, c.z_asse}, {0.05, c.semicarreggiata * 0.9, 0.03}).cda = {0.02, 0.0, 0.05};
        const int as = ultimo();
        for (int l : {1, -1}) {
            auto& p = agg(std::string("ruota") + lato_f(l), Tipo::ruota, as, {c.x, l * c.semicarreggiata * 0.9, c.z_asse}, m * 0.25, {c.x, l * c.semicarreggiata, c.z_asse},
                          {c.raggio_ruota, 0.05, c.raggio_ruota}, l);
            p.cda = {0.036, 0.30, 0.05}, p.schiaccia = 2.4e4;
        }
    }

    void galleggianti() {              // sotto i montanti: tengono su l'ala quando lo scafo si piega
        const auto& c = s.scafo;
        for (int l : {1, -1}) {
            auto& p = agg(std::string("galleggiante") + lato_m(l), Tipo::galleggiante, inf_[l > 0 ? 0 : 1][0], {c.x, l * c.y, c.z + c.alto}, s.masse.carrello / 2, {c.x, l * c.y, c.z + c.alto / 2}, {c.lungo / 2, c.largo / 2, c.alto / 2}, l);
            p.cda = {0.45 * c.largo * c.alto, 0.9 * c.lungo * c.alto, 0.9 * c.lungo * c.largo}, p.schiaccia = 1.4e4;
        }
    }

    void siede(int posto) {
        double x = posto ? s.fusoliera.x_osservatore : s.fusoliera.x_abitacolo - 0.52, k = (posto ? s.masse.osservatore : s.masse.pilota) / 80.0;
        V3 su{0, posto ? s.fusoliera.y_osservatore : s.fusoliera.y_pilota, posto ? s.fusoliera.z_osservatore : s.fusoliera.z_pilota};
        for (const auto& u : s.uomini) if (posto > 1 && u.posto == posto) x = u.x, su = {0, u.y, u.z}, k = u.kg / 80.0;
        static const char* const DI[]{"", " dell'osservatore", " del mitragliere", " del secondo pilota"};
        const std::string suo = DI[posto];
        agg("seggiolino" + suo, Tipo::sedile, !s.larga() || s.voisin() ? abit : posto == 1 ? prua : posto == 2 ? post : abit, V3{x - 0.1, 0, -0.07} + su - V3{0, 0, s.a_prua() && posto == 1 ? s.alzata() : 0.0}, 3.0, V3{x - 0.06, 0, -0.07} + su - V3{0, 0, s.a_prua() && posto == 1 ? s.alzata() : 0.0}, {0.20, 0.20, 0.04}).interna = true;
        const int sed = ultimo();
        auto membro = [&](const std::string& nome, Membro q, int gen, V3 g, double m, V3 cg, V3 semi, int l = 0, bool dentro = true) {
            auto& p = agg((posto && nome.starts_with("gamba del pilota") ? "gamba" + nome.substr(16) : nome) + suo, Tipo::corpo, gen, g + su, m * k, cg + su, semi, l);
            p.membro = q, p.interna = dentro && posto != 2, p.posto = posto;      // chi sta nella gabbia sopra il motore non ha niente attorno
            return ultimo();
        };
        const int add = membro("addome", Membro::addome, sed, {x, 0, -0.03}, 13.0, {x, 0, 0.09}, {0.11, 0.16, 0.12});
        const int tor = membro("torace", Membro::torace, add, {x, 0, 0.21}, 26.9, {x - 0.02, 0, 0.39}, {0.12, 0.19, 0.18});
        const int col = membro("collo", Membro::collo, tor, {x, 0, 0.57}, 1.2, {x, 0, 0.61}, {0.05, 0.06, 0.04}, 0, false);
        membro("testa", Membro::testa, col, {x, 0, 0.65}, 5.5, {x + 0.01, 0, 0.76}, {0.10, 0.08, 0.12}, 0, false);
        v.parti.back().cda = {0.030, 0.05, 0.05};
        const double gx = posto == 1 && s.a_prua() && (!s.grande() || s.bimotore()) ? 0.55 : 1.0;      // in punta alla navicella dell'SP.3 le gambe non si stendono: il seggiolino è alto
        const bool disteso = s.idro();      // nello scafo si sta seduti quasi sul fondo, con le gambe allungate: sotto i piedi c'è subito la carena
        for (int l : {1, -1}) {
            const int br = membro(std::string("braccio") + lato_m(l), Membro::braccio, tor, {x, l * 0.20, 0.51}, 2.2, {x + 0.04, l * 0.23, 0.39}, {0.06, 0.05, 0.15}, l);
            const int av = membro(std::string("avambraccio") + lato_m(l), Membro::avambraccio, br, {x + 0.08, l * 0.23, 0.25}, 1.3, {x + 0.20, l * 0.16, 0.23}, {0.13, 0.05, 0.05}, l);
            membro(std::string("mano") + lato_f(l), Membro::mano, av, {x + 0.33, l * 0.08, 0.23}, 0.5, {x + 0.37, l * 0.06, 0.23}, {0.05, 0.04, 0.05}, l);
            const int cs = membro(std::string("coscia") + lato_f(l), Membro::coscia, add, {x + 0.05, l * 0.10, 0.01}, 8.0, {x + 0.27 * gx, l * 0.12, 0.05}, {0.22 * gx, 0.08, 0.08}, l);
            const int gb = membro(std::string("gamba del pilota") + lato_f(l), Membro::gamba, cs, {x + 0.50 * gx, l * 0.12, 0.05}, 3.6, disteso ? V3{x + 0.66, l * 0.12, -0.02} : V3{x + 0.60 * gx, l * 0.12, -0.11}, disteso ? V3{0.19, 0.055, 0.09} : V3{0.14 * gx, 0.055, 0.18}, l);
            membro(std::string("piede") + lato_m(l), Membro::piede, gb, disteso ? V3{x + 0.84, l * 0.12, -0.09} : V3{x + 0.72 * gx, l * 0.12, -0.28}, 1.1, disteso ? V3{x + 0.88, l * 0.12, -0.11} : V3{x + 0.78 * gx, l * 0.12, -0.31}, {0.12, 0.045, 0.04}, l);
        }
    }

    void trasmissioni() {
        const double xa = s.fusoliera.x_abitacolo - 0.25, zc = s.coda.z_stabilizzatore;
        auto cavo = [&](std::string nome, Fune t, int verso, std::vector<V3> p, std::vector<int> passa) {
            Cavo c;
            c.nome = std::move(nome), c.tipo = t, c.verso = verso, c.punti = std::move(p), c.passa = std::move(passa), c.diametro = t == Fune::benzina ? 0.010 : t == Fune::olio ? 0.012 : t == Fune::acqua ? 0.032 : 0.004;
            v.cavi.push_back(std::move(c));
        };
        const auto& b = s.inferiore;
        if (s.doppia()) return trasmissioni_doppie();
        for (int l : {1, -1}) {
            const std::size_t k = l > 0 ? 0 : 1;
            const V3 al = punto_ala(s.superiore, (s.superiore.inizio_alettone + s.superiore.semiapertura) / 2, l, 1 - s.superiore.corda_alettone);
            if (s.fusoliera.stile == "nieuport") {      // un tubo che sale dietro la cabana, una squadretta, un tubo di torsione dietro il longherone
                const auto& w = s.superiore;
                const V3 alto = punto_ala(w, 0.135, l, 0.735);
                cavo(std::string("asta dell'alettone") + lato_m(l), Fune::alettone, l, {{xa, 0, -0.36}, {-0.145, l * 0.135, 0.46}, alto, punto_ala(w, w.inizio_alettone, l, 0.735), al}, {fus, abit, sup_[k][0], sup_[k][1]});
                v.cavi.back().asta = true, v.cavi.back().diametro = 0.018;
                continue;
            }
            if (s.superiore.aste) {    // un'asta dentro l'ala bassa, una squadra, un'altra asta che sale
                const double yq = (s.superiore.inizio_alettone + s.superiore.semiapertura) / 2, xq = al.x - 0.02, cq = (b.x_attacco - xq) / b.corda;
                cavo(std::string("asta dell'alettone") + lato_m(l), Fune::alettone, l, {{xa, 0, -0.36}, punto_ala(b, b.semicentro, l, cq), punto_ala(b, yq, l, cq) + V3{0, 0, 0.09}, {xq, l * yq, al.z - 0.07}}, {fus, abit, inf_[k][0], inf_[k][1], sup_[k][1]});
                v.cavi.back().asta = true, v.cavi.back().diametro = 0.018;
                continue;
            }
            cavo(std::string("cavo dell'alettone") + lato_m(l), Fune::alettone, l, {{xa, 0, -0.3}, {b.x_attacco - 0.5 * b.corda, l * b.semicentro, b.z}, punto_ala(b, b.montante_y, l, 0.5), al},
                 {fus, abit, inf_[k][0], sup_[k][1]});
        }
        const double w = s.fusoliera.semilarghezza * 0.7;
        cavo("cavo a cabrare", Fune::equilibratore, 1, {{xa, 0, 0.0}, {s.fusoliera.x_posteriore, w, 0.18}, {s.coda.x_stabilizzatore - s.coda.corda_stabilizzatore / 2 - 0.03, 0.15, zc + 0.12}}, {abit, post, coda});
        cavo("cavo a picchiare", Fune::equilibratore, -1, {{xa, 0, -0.3}, {s.fusoliera.x_posteriore, -w, -0.15}, {s.coda.x_stabilizzatore - s.coda.corda_stabilizzatore / 2 - 0.03, -0.15, zc - 0.12}}, {abit, post, coda});
        cavo("cavo del timone destro", Fune::timone, 1, {{xa + 0.5, -0.2, -0.3}, {s.fusoliera.x_posteriore, -w, 0.0}, {s.coda.x_deriva - s.coda.corda_deriva / 2 - 0.04, -0.1, 0.3}}, {abit, post, coda});
        cavo("cavo del timone sinistro", Fune::timone, -1, {{xa + 0.5, 0.2, -0.3}, {s.fusoliera.x_posteriore, w, 0.0}, {s.coda.x_deriva - s.coda.corda_deriva / 2 - 0.04, 0.1, 0.3}}, {abit, post, coda});
        if (s.fusoliera.stile == "sva")            // corrono dentro la cassa quasi fino alla coda: fuori se ne vede un palmo
            for (auto& c : v.cavi) if (c.tipo == Fune::equilibratore || c.tipo == Fune::timone) c.punti.insert(c.punti.end() - 1, V3{-4.35, 0.08 * c.verso, c.tipo == Fune::timone ? 0.0 : 0.04 * c.verso});
        if (s.bimotore() || s.idro()) return tubi_dei_gruppi();
        const V3 t = v.parti[static_cast<std::size_t>(v.serbatoi[0].parte)].cg;
        const int so = v.trova("serbatoio dell'olio");
        const V3 o = v.parti[static_cast<std::size_t>(so)].cg;
        cavo("tubo dell'olio", Fune::olio, 0, {o + V3{0, 0, -0.12}, {o.x + 0.02, 0.10, -0.12}, s.motore.rotativo ? V3{s.motore.x - 0.12, 0.06, -0.12} : V3{s.motore.x - 0.10, 0.06, -0.14}}, {so, mot});
        if (const int ra = v.trova("radiatore"); ra >= 0) {
            const V3 r = v.parti[static_cast<std::size_t>(ra)].cg;
            cavo("tubo dell'acqua", Fune::acqua, 0, s.motore.a_v ? std::vector<V3>{{s.motore.x + 0.36, 0.16, 0.30}, {r.x - 0.05, 0.10, r.z + 0.26}} : std::vector<V3>{{s.motore.x - 0.35, -0.06, 0.62}, {r.x + 0.22, r.y + 0.05, r.z - 0.10}, r}, {ra, mot});
        }
        cavo("tubo della benzina", Fune::benzina, 0, {t + V3{0, 0.1, s.serbatoi.empty() ? -0.26 : 0.02 - s.serbatoi[0].sz}, {s.fusoliera.x_muso - 0.05, 0.1, -0.30}, {s.motore.x - 0.1, 0.05, -0.13}}, {fus, mot});
    }

    // Sui grandi i cavi corrono dentro l'ala bassa fino alla trave, e nella trave fino in coda: uno per parte, e se ne salta uno l'altro lavora ancora
    void trasmissioni_doppie() {
        const auto& b = s.inferiore;
        const auto& t = s.travi;
        const auto& c = s.coda;
        const double xa = s.fusoliera.x_abitacolo - 0.25, xe = c.x_stabilizzatore - c.corda_stabilizzatore / 2 - 0.03, zp = c.z_stabilizzatore;
        auto cavo = [&](std::string nome, Fune f, int verso, int lato, std::vector<V3> p, std::vector<int> passa) {
            Cavo q;
            q.nome = std::move(nome), q.tipo = f, q.verso = verso, q.lato = lato, q.punti = std::move(p), q.passa = std::move(passa), q.diametro = 0.004;
            v.cavi.push_back(std::move(q));
        };
        for (int l : {1, -1}) {
            const std::size_t k = l > 0 ? 0 : 1;
            const V3 al = punto_ala(s.superiore, (s.superiore.inizio_alettone + s.superiore.semiapertura) / 2, l, 1 - s.superiore.corda_alettone);
            cavo(std::string("cavo degli alettoni") + lato_m(l), Fune::alettone, l, l, {{xa, 0, -0.3}, {b.x_attacco - 0.5 * b.corda, l * b.semicentro, b.z}, punto_ala(b, b.montante_y, l, 0.5), al}, {fus, abit, inf_[k][0], inf_[k][2], sup_[k][2]});
            const double y = l * t.y, d = l * t.semilarghezza * 0.6;
            const std::vector<int> passa{abit, fus, trave_[k], codetta_[k]};
            if (t.a_punta) {               // dal fianco della navicella corrono all'aperto fino alla coda, e lì le travi si toccano
                const double w = l * (s.fusoliera.semilarghezza + 0.03), xm = 0.5 * (t.x_muso + s.fusoliera.x_fine);
                const V3 g{xa + 0.10, w, -0.28}, h{xm, l * 0.30, 0.10};
                cavo(std::string("cavo a cabrare") + lato_m(l), Fune::equilibratore, 1, l, {{xa, 0, -0.2}, g, h, {xe, l * 0.60, zp + 0.22}}, passa);
                cavo(std::string("cavo a picchiare") + lato_m(l), Fune::equilibratore, -1, l, {{xa, 0, -0.3}, g, h + V3{0, 0, -0.15}, {xe, l * 0.60, zp - 0.22}}, passa);
                cavo(std::string("cavo del timone") + lato_m(l), Fune::timone, -l, l, {{xa + 0.4, l * 0.2, -0.3}, g, h + V3{0, 0, -0.25}, {c.x_deriva - 0.10, l * 0.22, 0.0}}, passa);
                continue;
            }
            const V3 gira = t.traliccio ? V3{xa + 0.10, l * (s.fusoliera.semilarghezza + 0.03), -0.28} : V3{-0.6, y, t.z - 0.10}, meta = t.traliccio ? V3{t.x_giunto, y - 0.42 * l, 0.02} : V3{t.x_giunto, y + d, t.z_coda};      // sul traliccio passano all'aperto, dalla squadra sul fianco della navicella alla coda
            cavo(std::string("cavo a cabrare") + lato_m(l), Fune::equilibratore, 1, l, {{xa, 0, -0.2}, gira, meta, {xe, y + 0.10 * l, zp + 0.14}}, passa);
            cavo(std::string("cavo a picchiare") + lato_m(l), Fune::equilibratore, -1, l, {{xa, 0, -0.3}, gira, meta + V3{0, -d, -0.15}, {xe, y + 0.10 * l, zp - 0.14}}, passa);
            cavo(std::string("cavo del timone") + lato_m(l), Fune::timone, -l, l, {{xa + 0.4, l * 0.2, -0.3}, gira, meta + V3{0, 0, 0.08}, t.traliccio ? V3{c.x_deriva - 0.03, y + 0.235 * l, 0.71} : V3{c.x_deriva, y + 0.16 * l, zp + 0.30}}, passa);
        }
        tubi_dei_gruppi();
    }

    // Olio, acqua e benzina di ogni motore, dove sono più d'uno
    void tubi_dei_gruppi() {
        auto cavo = [&](std::string nome, Fune f, std::vector<V3> p, std::vector<int> passa, int gruppo) {
            Cavo q;
            q.nome = std::move(nome), q.tipo = f, q.punti = std::move(p), q.passa = std::move(passa), q.gruppo = gruppo, q.diametro = f == Fune::acqua ? 0.036 : 0.012;
            v.cavi.push_back(std::move(q));
        };
        for (std::size_t n = 0; n < s.gruppi.size(); ++n) {
            const auto& g = s.gruppi[n];
            const int G = static_cast<int>(n), M = G == 0 ? v.id.motore : v.altri[n - 1].parte;
            const Alloggio& sd = v.sede_n(G);
            const V3 o = v.parti[static_cast<std::size_t>(sd.olio)].cg, r = v.parti[static_cast<std::size_t>(sd.radiatore)].cg, mm = sd.dove, da = v.parti[static_cast<std::size_t>(v.serbatoi[g.y < 0 ? 1 : 0].parte)].cg;
            const std::string suo = g.nome.empty() ? "" : " del motore " + g.nome;
            const int tr = v.parti[static_cast<std::size_t>(M)].genitore;
            cavo("tubo dell'olio" + suo, Fune::olio, {o + V3{0, 0, -0.10}, mm + V3{0, 0.06, -0.14}}, {sd.olio, M}, G);
            if (g.due_radiatori) { const int d = v.trova("radiatore destro"); cavo("tubo dell'acqua di destra", Fune::acqua, {mm + V3{0.35, -0.10, 0.40}, v.parti[static_cast<std::size_t>(d)].cg + V3{0, 0, 0.45}}, {d, M}, G); }
            cavo("tubo dell'acqua" + suo, Fune::acqua, {mm + V3{-0.35 * (g.spinge ? -1 : 1), -0.06, 0.40}, r + V3{0, 0, 0.6 * v.parti[static_cast<std::size_t>(sd.radiatore)].semi.z}}, {sd.radiatore, M}, G);
            if (s.idro()) { cavo("tubo della benzina", Fune::benzina, {da + V3{0.10, 0.10, 0.22}, {-0.16, 0.12, 0.90}, mm + V3{-0.10, 0.05, -0.13}}, {fus, M}, G); continue; }      // dallo scafo sale lungo il castello
            cavo("tubo della benzina" + suo, Fune::benzina, {da + V3{-0.3, 0, -0.22}, {-0.35, g.y * 0.6, -0.42}, mm + V3{-0.10, 0.05, -0.13}}, {fus, tr, M}, G);
        }
    }

    void rotore() {
        auto& m = v.motore;
        const auto& d = s.motore;
        m.rotativo = d.rotativo, m.cilindri.assign(static_cast<std::size_t>(d.cilindri), true), m.salute.assign(static_cast<std::size_t>(d.cilindri), 1.0), m.inerzia = d.inerzia;
        m.giri0 = d.giri * 2 * PI / 60.0, m.coppia0 = d.cavalli * 735.5 / m.giri0, m.raggio_elica = d.diametro_elica / 2, m.riduzione = d.riduzione, m.verso = d.sinistrorsa ? -1 : 1;
        m.giri = m.giri0;
        // elica: a velocità massima, giri nominali e potenza piena rende 0,68 [S]; le forme delle curve sono comuni a tutte
        const double n = d.giri * d.riduzione / 60.0, D = d.diametro_elica, jd = s.storia.vmax_kmh / 3.6 / (n * D), x = 0.80, eta = d.rende;
        const double cpd = d.cavalli * 735.5 / (1.225 * n * n * n * std::pow(D, 5));
        m.j0 = jd / x, m.cp0 = cpd / (1 - 0.41 * x * x), m.ct0 = eta * cpd / jd / (1 - x * x), m.stallo = d.stallo;
        if (!s.gruppi.empty()) m.olio_kg = m.olio0 = s.masse.olio_l * OLIO, m.olio_p0 = m.olio_p = 1.5, m.acqua_kg = m.acqua0 = s.masse.acqua_l;
        for (auto& g : v.altri) g.motore = m, g.motore.verso = g.contrario ? -m.verso : m.verso;
    }

    void tutto() {
        if (s.doppia()) navicella(), gruppi(), impianti(), ali(), in_ala(), s.travi.a_punta ? (impennaggi_a_punta(), carrello_a_quattro()) : (impennaggi_doppi(), carrelli()), siede(0);
        else if (s.bimotore()) fusoliera(), impianti(), ali(), in_ala(), gruppi(), impennaggi(), carrelli(), siede(0);
        else if (s.idro()) fusoliera(), impianti(), ali(), in_ala(), gruppi(), impennaggi(), galleggianti(), siede(0);
        else fusoliera(), motore(), impianti(), ali(), in_ala(), impennaggi(), carrello(), siede(0);
        if (s.biposto()) siede(1), v.osservatore.presente = true;
        else v.osservatore.presente = false;
        for (const auto& u : s.uomini) siede(u.posto), v.uomo(u.posto).presente = true;
        for (const auto& a : s.armi)
            if (a.facoltativa && !s.aggiunta) continue;
            else if (a.sopra_ala) arma(a, v.trova("piano centrale"));
            else if (a.mobile) {
                int regge = !s.larga() || s.voisin() ? abit : a.posto == 2 ? post : prua;
                if (s.cerchio_tiene > 0) {          // il cerchio è un pezzo a sé: se si strappa, l'arma va con lui
                    agg("cerchio dell'osservatore", Tipo::cofano, abit, {a.x, 0, a.z - 0.10}, 4.0, {a.x, 0, a.z - 0.10}, {a.cerchio, a.cerchio, 0.03}).schiaccia = 4.0e3;
                    v.id.cerchio = regge = ultimo();
                }
                arma(a, regge);
            }
        if (!s.carichi.empty()) {
            const auto& regola = s.carichi[0];
            const int n = s.bombe.pesata ? regola.quante() : 0;       // si tara con quello che dicono le prestazioni; il carico vero si appende dopo
            agg("rastrelliera delle bombe", Tipo::munizioni, fus, {s.bombe.x, s.bombe.y, s.bombe.z}, regola.peso(n) + 2.0, {s.bombe.x, s.bombe.y, s.bombe.z}, s.grande() ? V3{0.55, 0.42, 0.10} : V3{0.30, 0.12, 0.08}).cda = {s.bombe.resistenza * (n ? 1.0 : 0.30), 0.05, 0.05};
        }
        if (s.faretto.forza > 0 && s.voisin()) v.ala_faretto[0] = prua;      // uno solo, sul muso [F]
        else if (s.faretto.forza > 0)
            for (int l : {1, -1}) {
                double d = 1e9;
                for (std::size_t i = 0; i < v.parti.size(); ++i)
                    if (const auto& p = v.parti[i]; p.tipo == Tipo::ala && p.piano < 0 && p.lato == l && std::abs(p.cg.y - l * s.faretto.y) < d) d = std::abs(p.cg.y - l * s.faretto.y), v.ala_faretto[l > 0 ? 0 : 1] = static_cast<int>(i);
            }
        trasmissioni(), rotore();
        auto& i = v.id;
        i.sup = sup_, i.inf = inf_, i.fus = fus, i.abitacolo = abit, i.motore = mot, i.trave = trave_, i.codetta = codetta_, i.prua = prua, i.castello = s.larga() ? post : -1;
        i.centro = v.trova("piano centrale"), i.torace = v.trova("torace"), i.torace2 = v.trova("torace dell'osservatore");
        i.toraci = {i.torace, i.torace2, v.trova("torace del mitragliere"), v.trova("torace del secondo pilota")};
        if (s.gruppi.empty()) {
            i.mozzo = v.trova("mozzo dell'elica"), i.asse = v.trova("asse"), i.pala = {v.trova("pala 1"), v.trova("pala 2")};
            v.sede.dove = v.parti[static_cast<std::size_t>(mot)].cg, v.sede.elica = v.parti[static_cast<std::size_t>(i.mozzo)].cg;
        }
        for (int k = 0; k < 2; ++k) {
            const std::size_t z = static_cast<std::size_t>(k);
            const int l = k == 0 ? 1 : -1;
            i.galleggiante[z] = v.trova(std::string("galleggiante") + lato_m(l));
            if (!s.larga()) i.gamba[z] = v.trova(std::string("gamba") + lato_f(l)), i.ruota[z] = v.trova(std::string("ruota") + lato_f(l));
            for (std::size_t n = 0; n < 3; ++n) {
                const std::string dove = quale_campata(static_cast<int>(n));
                i.montante[z][n] = {-1, -1};
                if (static_cast<int>(n) < s.superiore.campate()) i.montante[z][n] = {v.trova("montante" + dove + " anteriore" + lato_m(l)), v.trova("montante" + dove + " posteriore" + lato_m(l))};
            }
            const std::string alto = s.doppia() ? "montante della trave" : "montante di cabana";
            i.cabana[z] = {v.trova(alto + " anteriore" + lato_m(l)), v.trova(alto + " posteriore" + lato_m(l))};
        }
        for (auto& a : v.parti) a.massa = std::max(a.massa, 0.05);
    }
};

Velivolo Velivolo::costruisci(const Scheda& s, std::uint64_t seme) {
    auto tieni = std::make_shared<const Scheda>(s);
    Costruttore c{*tieni, {}};
    c.tutto();
    Velivolo v = std::move(c.v);
    v.scheda_ = std::move(tieni);
    if (s.a_prua()) v.alza_prua(0);      // a prua si comincia seduti
    for (const auto& p : v.parti)                          // una misura storta nella scheda (di serie o di una mod) si dice subito: un pezzo a rovescio falsa urti e colpi
        if (!(p.semi.x >= 0 && p.semi.y >= 0 && p.semi.z >= 0 && std::isfinite(p.semi.x + p.semi.y + p.semi.z))) throw std::runtime_error(s.nome + ": «" + p.nome + "» viene con una misura negativa");
    for (const auto& t : v.strisce) v.parti[static_cast<std::size_t>(t.parte)].velo += t.area;
    v.ricalcola_masse(false);
    v.tara();
    if (v.bombe = s.bombe.quante; !s.carichi.empty() && (s.carico != 0 || !s.bombe.pesata)) v.pesa_bombe(false);
    // ogni cellula è diversa dalle sue sorelle: legno, colla, cuciture. Fino al 6 % in più o in meno
    Casuale caso(seme * 0x9e3779b97f4a7c15ull + 17);
    for (auto& p : v.parti) {
        const double k = 1.0 + 0.06 * (caso.uniforme() + caso.uniforme() - 1.0);
        p.giunto.f *= k, p.giunto.m *= k, p.giunto.t *= k;
    }
    if (s.difetti.attacchi_g > 0) {                        // gli attacchi li fece male l'officina: un aereo è diverso dal vicino, e i quattro dello stesso sono fratelli
        Casuale fatto(seme * 0x9e3779b97f4a7c15ull + 71);
        const double k = 1.0 + s.difetti.attacchi_varia * (2 * fatto.uniforme() - 1);
        for (auto& p : v.parti) if (p.tipo == Tipo::ala && p.tratto == 0) p.giunto.m *= k, p.giunto.t *= k;
    }
    v.porta_moschetti();
    return v;
}

int Velivolo::trova(const std::string& nome) const {
    for (std::size_t i = 0; i < parti.size(); ++i)
        if (parti[i].nome == nome) return static_cast<int>(i);
    return -1;
}
bool Velivolo::c_e(const std::string& nome) const {
    const int i = trova(nome);
    return i >= 0 && parti[static_cast<std::size_t>(i)].attiva;
}
int Velivolo::radice() const {
    for (std::size_t i = 0; i < parti.size(); ++i)
        if (parti[i].attiva) return static_cast<int>(i);
    return -1;
}
int Velivolo::pezzi_attivi() const {
    int n = 0;
    for (const auto& p : parti) n += p.attiva;
    return n;
}
double Velivolo::benzina() const {
    double k = 0;
    for (const auto& t : serbatoi)
        if (parti[static_cast<std::size_t>(t.parte)].attiva) k += t.kg;
    return k;
}
double Velivolo::fuoco_massimo() const {
    double f = 0;
    for (const auto& p : parti)
        if (p.attiva) f = std::max(f, p.fuoco);
    return f;
}
bool Velivolo::motore_andato(int n, double almeno) const {
    const Motore& m = motore_n(n);
    const int p = parte_motore(n);
    return m.grippato || m.scollegato || p < 0 || !parti[static_cast<std::size_t>(p)].attiva || m.resa() < almeno || (m.mancanza > 0.95 && m.giri < 0.4 * m.giri0);
}
double Velivolo::malanno(double usa, double cala, double acqua) const {
    double k = 0;
    for (int n = 0; n < quanti_motori(); ++n) {
        const Motore& m = motore_n(n);
        k += usa * std::max(m.usura, m.riduttore < 1 ? 0.65 : 0.0) + cala * (1 - m.resa()) + (m.perdita_acqua > 0.04 ? acqua : 0.0);
    }
    return k / quanti_motori();
}
std::string Velivolo::soggetto() const {
    if (!rottame) return scheda_->sigla;
    const int r = radice();
    return r >= 0 ? parti[static_cast<std::size_t>(r)].nome : "rottame";
}

bool Cronaca::contiene(const std::string& s) const { return conta(s) > 0; }
int Cronaca::conta(const std::string& s) const {
    int n = 0;
    for (const auto& e : eventi) n += e.testo.find(s) != std::string::npos;
    return n;
}
int Motore::vivi() const {
    int n = 0;
    for (bool b : cilindri) n += b;
    return n;
}
double Motore::resa() const {
    double n = 0;
    for (std::size_t i = 0; i < cilindri.size(); ++i) n += cilindri[i] ? salute[i] : 0.0;
    return cilindri.empty() ? 0.0 : n / static_cast<double>(cilindri.size());
}

}  // namespace kots
