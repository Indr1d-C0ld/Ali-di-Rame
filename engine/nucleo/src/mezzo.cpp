#include "nucleo/mezzo.hpp"

#include <filesystem>
#include <stdexcept>

#include <toml.hpp>

#include "dati_toml.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Sede attorno(const Sede& s, V3 perno, const Quat& r) { return {s.q * r, s.mondo(perno - r.ruota(perno))}; }
enum : int { S_TELAIO, S_TORRETTA, S_CULLA, S_CANNA, S_VOLANTE, S_TERRA, S_RUOTE };
}  // namespace

double sovrapressione(double distanza, double kg) {
    const double Z = std::max(0.4, distanza) / std::cbrt(kg);
    return 100 * (0.84 / Z + 2.7 / (Z * Z) + 7.0 / (Z * Z * Z));
}
bool taglia_scatola(V3 o, V3 d, V3 cg, V3 semi, double& t0, double& t1) {
    const double r[3]{o.x - cg.x, o.y - cg.y, o.z - cg.z}, v[3]{d.x, d.y, d.z}, s[3]{semi.x, semi.y, semi.z};
    t0 = -1e18, t1 = 1e18;
    for (int k = 0; k < 3; ++k) {
        if (std::abs(v[k]) < 1e-12) {
            if (std::abs(r[k]) > s[k]) return false;
            continue;
        }
        double a = (-s[k] - r[k]) / v[k], b = (s[k] - r[k]) / v[k];
        if (a > b) std::swap(a, b);
        t0 = std::max(t0, a), t1 = std::min(t1, b);
        if (t0 > t1) return false;
    }
    return true;
}

SchedaMezzo SchedaMezzo::carica(const std::string& percorso) {
    toml::table r;
    try {
        r = dati::tabella(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    auto testo = [&](const char* k) {
        const auto v = r[k].value<std::string>();
        if (!v) throw std::runtime_error(percorso + ": manca il testo «" + k + "»");
        return *v;
    };
    auto num = [&](const char* sez, const char* k) {
        const auto v = r[sez][k].value<double>();
        if (!v) throw std::runtime_error(percorso + " [" + sez + "]: manca il numero «" + k + "»");
        return *v;
    };
    SchedaMezzo s;
    s.archivio = std::filesystem::path(percorso).stem().string();
    s.nome = testo("nome"), s.sigla = testo("sigla"), s.nazione = testo("nazione"), s.stile = testo("stile"), s.fisso = r["fisso"].value_or(false);
    if (r["corazza"].is_table()) {
        auto m = [&](const char* k) { return num("misure", k); };
        auto k = [&](const char* v) { return num("masse", v); };
        auto c = [&](const char* v) { return num("corazza", v); };
        auto a = [&](const char* v) { return num("armi", v); };
        s.misure = {m("lunghezza"), m("larghezza"), m("passo"), m("x_muso"), m("fondo"), 0, m("carreggiata_a"), m("carreggiata_p"), m("raggio_a"), m("raggio_p"), m("largo_a"), m("largo_p"), 0, 0, 0};
        s.masse.telaio = k("telaio"), s.masse.motore = k("motore"), s.masse.cambio = k("cambio"), s.masse.radiatore = k("radiatore"), s.masse.serbatoio = k("serbatoio");
        s.masse.assale_a = k("assale_a"), s.masse.assale_p = k("assale_p"), s.masse.ruota_a = k("ruota_a"), s.masse.ruota_p = k("ruota_p");
        s.corazza = {c("fianchi"), c("torretta"), c("fondo"), c("serbatoio"), c("tetto")};
        s.scafo = {m("fondo"), m("tetto"), m("torretta_diametro"), m("torretta_altezza"), m("torretta_x"), r["misure"]["torrettina_diametro"].value_or(0.0), r["misure"]["torrettina_altezza"].value_or(0.0), k("lamiere"), k("torretta"), k("tagliafili"), k("scorte")};
        s.mitragliatrici = {r["armi"]["nome"].value_or(std::string()), static_cast<int>(a("torretta")), static_cast<int>(a("torrettina")), static_cast<int>(a("coda")), static_cast<int>(a("colpi")), static_cast<int>(a("nastro")),
                            a("calibro") / 1000, a("palla") / 1000, a("v0"), a("cadenza"), a("massa"), a("el_min"), a("el_max"), a("settore"), a("inceppa")};
        if (s.corazza.fianchi <= 0 || s.scafo.torretta_d <= 0 || s.mitragliatrici.nastro <= 0) throw std::runtime_error(percorso + ": corazza, torretta e nastro devono essere più di zero");
    } else if (!s.fisso) {
        auto m = [&](const char* k) { return num("misure", k); };
        s.misure = {m("lunghezza"), m("larghezza"), m("passo"), m("x_muso"), m("altezza_pianale"), m("altezza_sponda"), m("carreggiata_a"), m("carreggiata_p"), m("raggio_a"), m("raggio_p"), m("largo_a"), m("largo_p"), 0, 0, static_cast<int>(m("razze"))};
        auto k = [&](const char* v) { return num("masse", v); };
        s.masse = {k("telaio"), k("motore"), k("cambio"), k("radiatore"), k("cofano"), k("cabina"), k("serbatoio"), k("assale_a"), k("assale_p"), k("ruota_a"), k("ruota_p"), k("cassone"), k("telone"), k("carico")};
    } else s.misure.raggio_piazzola = num("misure", "raggio_piazzola"), s.misure.altezza_parapetto = num("misure", "altezza_parapetto");
    if (!s.fisso) {
        auto d = [&](const char* v) { return num("motore", v); };
        s.motore = {r["motore"]["nome"].value_or(std::string()), static_cast<int>(d("cilindri")), d("cavalli"), d("giri"), d("kmh"), d("benzina_l"), d("acqua_l"), d("consumo_kg_h"), {}};
        if (const auto* v = r["motore"]["marce"].as_array())
            for (const auto& e : *v) s.motore.marce.push_back(e.value_or(1.0));
        if (s.motore.marce.empty()) throw std::runtime_error(percorso + " [motore]: mancano le marce");
    }
    if (r["cannone"].is_table()) {
        auto c = [&](const char* v) { return num("cannone", v); };
        s.cannone = {true, r["cannone"]["bronzo"].value_or(false), r["cannone"]["nome"].value_or(std::string()), c("calibro"), c("canna"), c("granata_kg"), c("v0"), c("cadenza"), c("tangenza"), c("el_min"), c("el_max"), c("massa_canna"), c("massa_affusto"), c("rinculo"), c("orecchioni"), c("x"), static_cast<int>(c("colpi"))};
    }
    s.equipaggio = static_cast<int>(num("uomini", "equipaggio")), s.cassone = r["uomini"]["cassone"].value_or(0);
    return s;
}

// ---------------------------------------------------------------- costruzione

struct CantiereM {
    const SchedaMezzo& s;
    Mezzo m;

    int agg(const std::string& nome, Organo t, Moto mo, int gen, double massa, V3 cg, V3 semi, double regge, int lato = 0, int indice = 0) {
        Componente c;
        c.nome = nome, c.tipo = t, c.moto = mo, c.genitore = gen, c.massa = massa, c.cg = cg, c.semi = semi, c.regge = regge, c.lato = lato, c.indice = indice;
        m.pezzi.push_back(std::move(c));
        return static_cast<int>(m.pezzi.size()) - 1;
    }
    static std::string lato_m(int l) { return l > 0 ? " sinistro" : " destro"; }
    static std::string lato_f(int l) { return l > 0 ? " sinistra" : " destra"; }

    void autotelaio() {
        const auto& d = s.misure;
        const auto& k = s.masse;
        const double xa = d.passo / 2, xp = -xa, xm = d.x_muso, xc = xm - d.lunghezza, xw = xm - 1.12, L = d.larghezza / 2, zt = 0.74, xk = xw - 1.25;
        const bool itala = s.stile == "itala_x";
        const int te = agg("telaio", Organo::telaio, Moto::telaio, -1, k.telaio * 0.5, {(xm + xc) / 2, 0, zt}, {(xm - xc) / 2 - 0.15, 0.36, 0.05}, 12);
        for (int l : {1, -1}) agg(std::string("longherone") + lato_m(l), Organo::longherone, Moto::telaio, te, k.telaio * 0.25, {(xm + xc) / 2, l * 0.40, zt}, {(xm - xc) / 2 - 0.05, 0.035, 0.085}, 14, l);
        agg("motore", Organo::motore, Moto::telaio, te, k.motore, {xm - 0.62, 0, 0.88}, {0.40, 0.17, 0.27}, 10);
        agg("radiatore", Organo::radiatore, Moto::telaio, te, k.radiatore, {xm - 0.06, 0, 1.02}, {0.06, itala ? 0.31 : 0.33, itala ? 0.36 : 0.35}, 1.2);
        for (int l : {1, -1}) agg(std::string("fiancata del cofano") + lato_f(l), Organo::cofano, Moto::telaio, te, k.cofano / 2, {(xm - 0.12 + xw) / 2, l * 0.18, 1.06}, {(xm - 0.12 - xw) / 2, 0.18, 0.30}, 0.5, l);
        const int cr = agg("cruscotto", Organo::cruscotto, Moto::telaio, te, k.cabina * 0.15, {xw - 0.02, 0, 1.18}, {0.03, 0.46, 0.38}, 1.2);
        agg("volante", Organo::volante, Moto::volante, cr, 9, {xw - 0.42, -0.33, 1.58}, {0.12, 0.21, 0.19}, 0.8);
        agg("pedana", Organo::pedana, Moto::telaio, te, k.cabina * 0.15, {(xw + xk) / 2, 0, 0.90}, {(xw - xk) / 2, 0.62, 0.025}, 1.0);
        agg("serbatoio", Organo::serbatoio, Moto::telaio, te, k.serbatoio, {xk + 0.28, 0, 1.08}, {0.21, 0.55, 0.15}, 1.0);
        const int se = agg("panca di guida", Organo::sedile, Moto::telaio, te, k.cabina * 0.25, {xk + 0.28, 0, 1.29}, {0.25, 0.62, 0.06}, 0.7);
        agg("schienale", Organo::sedile, Moto::telaio, se, k.cabina * 0.12, {xk + 0.02, 0, 1.58}, {0.04, 0.62, 0.24}, 0.6, 0, 1);
        for (int l : {1, -1}) {
            agg(std::string("parafango") + lato_m(l), Organo::parafango, Moto::telaio, te, 14, {xa - 0.02, l * d.carreggiata_a / 2, d.raggio_a * 2 + 0.10}, {0.52, 0.12, 0.09}, 0.4, l);
            agg(std::string("predellino") + lato_m(l), Organo::pedana, Moto::telaio, te, 12, {(xw + xk) / 2 + 0.05, l * (L - 0.10), 0.56}, {0.32, 0.13, 0.02}, 0.6, l);
            agg(std::string("faro") + lato_m(l), Organo::faro, Moto::telaio, te, 5, {xm - 0.02, l * 0.52, itala ? 1.12 : 1.16}, {0.11, 0.11, 0.13}, 0.25, l);
        }
        agg("cambio", Organo::cambio, Moto::telaio, te, k.cambio * 0.7, {xw - 0.95, 0, 0.68}, {0.30, 0.18, 0.17}, 9);
        const int al = agg("albero dei pignoni", Organo::albero, Moto::telaio, te, k.cambio * 0.3, {xp + 1.15, 0, 0.66}, {0.06, 0.60, 0.06}, 7);
        agg("marmitta", Organo::marmitta, Moto::telaio, te, 14, {xp + 0.9, 0.22, 0.50}, {0.36, 0.09, 0.09}, 0.5);
        for (int a = 0; a < 2; ++a) {   // assali, balestre, ruote
            const double x = a == 0 ? xa : xp, r = a == 0 ? d.raggio_a : d.raggio_p, car = (a == 0 ? d.carreggiata_a : d.carreggiata_p) / 2, largo = (a == 0 ? d.largo_a : d.largo_p) / 2;
            const std::string dove = a == 0 ? " anteriore" : " posteriore";
            const int as = agg("assale" + dove, Organo::assale, Moto::telaio, te, a == 0 ? k.assale_a : k.assale_p, {x, 0, r}, {0.055, car - largo, 0.055}, 14, 0, a);
            for (int l : {1, -1}) {
                const int ba = agg("balestra" + dove + lato_f(l), Organo::balestra, Moto::telaio, te, 24, {x, l * (a == 0 ? 0.40 : 0.50), zt - 0.17}, {a == 0 ? 0.46 : 0.58, 0.035, 0.06}, 6, l, a);
                RuotaM w;
                w.pezzo = agg("ruota" + dove + lato_f(l), Organo::ruota, Moto::ruota, as, a == 0 ? k.ruota_a : k.ruota_p, {x, l * car, r}, {r, largo, r}, 5, l, a);
                w.balestra = ba, w.attacco = {x, l * car, r}, w.raggio = r, w.motrice = a == 1, w.sterza = a == 0;
                m.ruote.push_back(w);
                if (a == 1) agg(std::string("catena") + lato_f(l), Organo::catena, Moto::telaio, al, 16, {xp + 0.575, l * (car - largo - 0.06), 0.60}, {0.62, 0.02, 0.17}, 2.5, l);
            }
        }
        m.benzina = s.motore.benzina_l * 0.73, m.acqua = m.acqua0 = s.motore.acqua_l;
        m.cilindri.assign(S(s.motore.cilindri), true);
        m.posti.push_back({Ruolo::autista, {xk + 0.30, -0.33, 1.35}, 0, -1, 0});

        const double x0 = xk - 0.08, z = d.altezza_pianale, h = d.altezza_sponda;
        const int pi = agg("pianale", Organo::pianale, Moto::telaio, te, k.cassone * 0.5, {(x0 + xc) / 2, 0, z - 0.03}, {(x0 - xc) / 2, L, 0.035}, 3);
        if (s.sanita()) {       // la cassa chiusa dell'ambulanza: pareti di assi, il tetto, due porte dietro, quattro barelle appese alle cinghie [F]
            m.posti.push_back({Ruolo::passeggero, {xk + 0.30, 0.33, 1.35}, 0, -1, 0});
            for (int l : {1, -1}) agg(std::string("parete") + lato_f(l), Organo::sponda, Moto::telaio, pi, k.cassone * 0.13, {(x0 + xc) / 2, l * (L - 0.02), z + h / 2}, {(x0 - xc) / 2, 0.022, h / 2}, 0.8, l);
            agg("parete anteriore", Organo::sponda, Moto::telaio, pi, k.cassone * 0.07, {x0 - 0.02, 0, z + h / 2}, {0.022, L - 0.04, h / 2}, 0.8, 0, 1);
            agg("porte posteriori", Organo::sponda, Moto::telaio, pi, k.cassone * 0.07, {xc + 0.02, 0, z + h / 2}, {0.022, L - 0.04, h / 2}, 0.6, 0, 2);
            agg("tetto della cassa", Organo::sponda, Moto::telaio, pi, k.cassone * 0.10, {(x0 + xc) / 2, 0, z + h + 0.05}, {(x0 - xc) / 2 + 0.05, L + 0.03, 0.06}, 0.8, 0, 3);
            agg("mantice", Organo::telone, Moto::telaio, se, 16, {xk + 0.42, 0, 2.28}, {0.62, 0.74, 0.12}, 0.35, 0, 10);
            for (int i = 0; i < 4; ++i) agg("barella " + std::to_string(i + 1), Organo::sedile, Moto::telaio, pi, 11, {(x0 + xc) / 2, i % 2 ? 0.42 : -0.42, z + (i / 2 ? 0.98 : 0.36)}, {(x0 - xc) / 2 - 0.05, 0.29, 0.06}, 0.5, 0, 2 + i);
        } else if (!s.cannone.c_e) {   // cassone a sponde e telone a volta su cinque centine
            m.posti.push_back({Ruolo::passeggero, {xk + 0.30, 0.33, 1.35}, 0, -1, 0});
            for (int l : {1, -1}) agg(std::string("sponda") + lato_f(l), Organo::sponda, Moto::telaio, pi, k.cassone * 0.16, {(x0 + xc) / 2, l * (L - 0.02), z + h / 2}, {(x0 - xc) / 2, 0.022, h / 2}, 1.0, l);
            agg("sponda anteriore", Organo::sponda, Moto::telaio, pi, k.cassone * 0.09, {x0 - 0.02, 0, z + h / 2}, {0.022, L - 0.04, h / 2}, 1.0, 0, 1);
            agg("sponda posteriore", Organo::sponda, Moto::telaio, pi, k.cassone * 0.09, {xc + 0.02, 0, z + h / 2}, {0.022, L - 0.04, h / 2}, 0.8, 0, 2);
            constexpr int CENT = 5;
            const double alto = 1.62;
            for (int i = 0; i < CENT; ++i) agg("centina " + std::to_string(i + 1), Organo::centina, Moto::telaio, pi, 5, {misto(x0 - 0.06, xc + 0.06, i / (CENT - 1.0)), 0, z + h + (alto - h) / 2}, {0.02, L - 0.02, (alto - h) / 2}, 0.6, 0, i);
            for (int i = 0; i + 1 < CENT; ++i) {   // quattro campate, ognuna due falde e il colmo
                const double xa1 = misto(x0 - 0.06, xc + 0.06, i / (CENT - 1.0)), xb1 = misto(x0 - 0.06, xc + 0.06, (i + 1) / (CENT - 1.0));
                for (int l : {1, -1}) agg("telone, campata " + std::to_string(i + 1) + lato_f(l), Organo::telone, Moto::telaio, pi, k.telone / 12, {(xa1 + xb1) / 2, l * (L - 0.05), z + 0.95}, {(xa1 - xb1) / 2, 0.07, 0.40}, 0.35, l, i);
                agg("telone, colmo della campata " + std::to_string(i + 1), Organo::telone, Moto::telaio, pi, k.telone / 12, {(xa1 + xb1) / 2, 0, z + 1.50}, {(xa1 - xb1) / 2, L - 0.10, 0.14}, 0.35, 0, i);
            }
            agg("mantice", Organo::telone, Moto::telaio, se, 16, {xk + 0.42, 0, 2.28}, {0.62, 0.74, 0.12}, 0.35, 0, 10);
            if (m.carburante) {
                for (int i = 0; i < 6; ++i) agg("fusto di benzina " + std::to_string(i + 1), Organo::carico, Moto::telaio, pi, 175, {x0 - 0.42 - 0.62 * (i / 2), i % 2 ? 0.36 : -0.36, z + 0.47}, {0.29, 0.29, 0.44}, 2.2, 0, i);
            } else if (m.munizioni) {
                for (int i = 0; i < 6; ++i) agg("casse di granate " + std::to_string(i + 1), Organo::carico, Moto::telaio, pi, k.carico / 6, {x0 - 0.42 - 0.50 * i, i % 2 ? 0.30 : -0.28, z + 0.26}, {0.22, 0.46, 0.24}, 2.2, 0, i);
            } else {
                for (int l : {1, -1}) agg(std::string("panca del cassone") + lato_f(l), Organo::sedile, Moto::telaio, pi, 18, {(x0 + xc) / 2, l * (L - 0.24), z + 0.44}, {(x0 - xc) / 2 - 0.10, 0.16, 0.025}, 0.7, l, 2);
                for (int i = 0; i < s.cassone; ++i) {
                    const int l = i % 2 ? -1 : 1;
                    m.posti.push_back({Ruolo::truppa, {x0 - 0.36 - 0.42 * (i / 2), l * (L - 0.24), z + 0.47}, l > 0 ? -PI / 2 : PI / 2, -1, i});
                }
            }
        } else {
            for (int l : {1, -1}) agg(std::string("sponda ribaltata") + lato_f(l), Organo::sponda, Moto::telaio, pi, k.cassone * 0.16, {(x0 + xc) / 2 - 0.15, l * (L + h / 2), z - 0.03}, {(x0 - xc) / 2 - 0.15, h / 2, 0.025}, 1.2, l);
            for (int a = 0; a < 2; ++a)
                for (int l : {1, -1}) agg("martinetto" + std::string(a ? " posteriore" : " anteriore") + lato_m(l), Organo::martinetto, Moto::telaio, te, 38, {a ? xc + 0.40 : x0 - 0.30, l * (L + 0.02), 0.40}, {0.07, 0.07, 0.38}, 5, l, a);
            agg("riservetta anteriore", Organo::riservetta, Moto::telaio, pi, 330, {x0 - 0.24, 0, z + 0.36}, {0.22, L - 0.10, 0.35}, 2.5, 0, 0);
            agg("riservetta posteriore", Organo::riservetta, Moto::telaio, pi, 330, {xc + 0.24, 0, z + 0.30}, {0.22, L - 0.14, 0.29}, 2.5, 0, 1);
            m.martinetti = true, m.acceso = false;
            cannone(pi, z);
        }
    }

    void cannone(int base, double z) {
        const auto& c = s.cannone;
        auto& a = m.art;
        a.c_e = true, a.dati = {s.cannone.nome.c_str(), c.calibro, c.granata_kg, c.v0, c.tangenza, c.cadenza, 1.35e-4};
        a.perno = {c.x, 0, z + c.orecchioni}, a.canna = c.canna, a.corsa_max = c.rinculo, a.colpi = c.colpi;
        const V3 P = a.perno;
        const bool au = c.bronzo;
        const int su = agg("suola", Organo::suola, Moto::telaio, base, c.massa_affusto * 0.18, {P.x, 0, z + 0.06}, {0.46, 0.46, 0.06}, 14);
        const int pd = agg("piedistallo", Organo::piedistallo, Moto::telaio, su, c.massa_affusto * 0.30, {P.x, 0, z + 0.42}, {0.24, 0.24, 0.32}, 14);
        const int af = agg("affusto", Organo::affusto, Moto::torretta, pd, c.massa_affusto * 0.24, {P.x - 0.02, 0, P.z - 0.22}, {0.32, 0.25, 0.30}, 9);
        const int cu = agg("culla", Organo::culla, Moto::culla, af, c.massa_affusto * 0.18, {P.x + 0.28, 0, P.z - (au ? 0.10 : 0.09)}, {0.85, 0.11, 0.07}, 9);
        agg("freno e ricuperatore", Organo::ricuperatore, Moto::culla, cu, c.massa_affusto * 0.07, {P.x + 0.30, 0, P.z + (au ? -0.19 : 0.17)}, {0.72, 0.09, 0.065}, 4);
        const double dietro = 0.72;
        const int ca = agg("canna", Organo::canna, Moto::canna, cu, c.massa_canna * 0.72, {P.x - dietro + 0.22 + (c.canna - 0.22) / 2, 0, P.z + 0.03}, {(c.canna - 0.22) / 2, 0.075, 0.075}, 18);
        agg("otturatore", Organo::otturatore, Moto::canna, ca, c.massa_canna * 0.28, {P.x - dietro + 0.11, 0, P.z + 0.03}, {0.13, 0.13, 0.12}, 12);
        agg("volantino d'elevazione", Organo::volantino, Moto::torretta, af, 9, {P.x - 0.16, 0.40, P.z - 0.20}, {0.14, 0.04, 0.14}, 1.0, 1, 0);
        agg("volantino di brandeggio", Organo::volantino, Moto::torretta, af, 9, {P.x + 0.10, -0.40, P.z - 0.24}, {0.14, 0.04, 0.14}, 1.0, -1, 1);
        agg("congegno di mira", Organo::mirino, Moto::culla, cu, 7, {P.x + 0.02, 0.27, P.z + 0.22}, {0.13, 0.05, 0.10}, 0.4);
        // il servizio: posti negli assi della torretta (girano col pezzo), piedi sul piano
        m.posti.push_back({Ruolo::puntatore, {P.x - 0.42, 0.52, z}, 0, -1, 0});
        m.posti.push_back({Ruolo::brandeggio, {P.x - 0.22, -0.58, z}, 0, -1, 0});
        m.posti.push_back({Ruolo::caricatore, {P.x - 1.02, 0.50, z}, 0, -1, 0});
        m.posti.push_back({Ruolo::otturatorista, {P.x - 0.80, -0.52, z}, 0, -1, 0});
        m.posti.push_back({Ruolo::graduatore, {P.x - 1.55, 0.62, z}, 0, -1, 0});
        m.posti.push_back({Ruolo::graduatore, {P.x - 1.62, -0.42, z}, 0, -1, 1});
        m.posti.push_back({Ruolo::comandante, {P.x - 0.95, -1.30, z}, 0, -1, 0});
        a.az = a.az_v = au ? 0 : PI;
    }

    void piazzola() {
        const double R = s.misure.raggio_piazzola, h = s.misure.altezza_parapetto;
        const int ba = agg("piattaforma", Organo::pianale, Moto::telaio, -1, 500, {0, 0, 0.05}, {0.95, 0.95, 0.05}, 8);
        constexpr int N = 14;
        for (int i = 0; i < N; ++i) {   // il varco è dietro
            const double g = PI + (i + 1.5) * 2 * PI / (N + 2);
            agg("parapetto " + std::to_string(i + 1), Organo::sacchi, Moto::terra, -1, 700, {R * std::cos(g), R * std::sin(g), h / 2}, {0.42, 0.42, h / 2}, 20, 0, i);
        }
        for (int i = 0; i < 4; ++i) {
            const double g = PI + (i - 1.5) * 0.34 + (i < 2 ? -0.55 : 0.55);
            agg("cassetta di granate " + std::to_string(i + 1), Organo::riservetta, Moto::terra, -1, 95, {(R - 0.95) * std::cos(g), (R - 0.95) * std::sin(g), 0.20}, {0.36, 0.24, 0.19}, 2, 0, i);
        }
        cannone(ba, 0.10);
    }
};

Mezzo Mezzo::costruisci(const SchedaMezzo& s, std::uint64_t seme_, bool mun, bool benz) {
    CantiereM c{s, {}};
    c.m.scheda_ = std::make_shared<const SchedaMezzo>(s), c.m.seme = seme_, c.m.munizioni = mun, c.m.carburante = benz;
    if (s.fisso) c.piazzola();
    else if (s.blindata()) c.m.blinda();
    else c.autotelaio();
    Mezzo m = std::move(c.m);
    m.art.dati.nome = m.scheda_->cannone.nome.c_str(), m.art.dati.giberna = e_italiana(m.scheda_->nazione) ? &ITALIANA : &AUSTRIACA;
    m.ricalcola();
    // le molle sono tarate sul carico che portano da nuove
    if (!s.fisso) {
        double la = 0, lp = 0;
        for (const auto& r : m.ruote) (r.sterza ? la : lp) = r.attacco.x;
        const double quota_a = (m.cg_.x - lp) / (la - lp);
        for (auto& r : m.ruote) r.carico = m.massa_ * G0 * 0.5 * (r.sterza ? quota_a : 1 - quota_a);
    }
    m.metti({0, 0, 0}, 0);
    return m;
}

void Mezzo::ricalcola() {
    massa_ = 0, cg_ = {}, in_ = {};
    for (const auto& p : pezzi)
        if (p.resto < 0 && p.moto != Moto::terra) massa_ += p.massa * (1 - 0.6 * p.bruciato), cg_ += p.cg * (p.massa * (1 - 0.6 * p.bruciato));
    if (massa_ < 1) massa_ = 1;
    cg_ *= 1 / massa_;
    raggio_ = 0.5;
    for (const auto& p : pezzi) {
        if (p.resto >= 0) continue;
        if (p.moto != Moto::terra) in_.scatola(p.massa, p.semi), in_.punto_massa(p.massa, p.cg - cg_);
        raggio_ = std::max(raggio_, norma(p.cg - cg_) + norma(p.semi));
    }
    if (art.c_e) raggio_ = std::max(raggio_, norma(art.perno - cg_) + art.canna);
}

void Mezzo::metti(V3 suolo, double pr, V3 su) {
    q = Quat::assetto(pr, 0, 0);
    if (const V3 asse = vett({0, 0, 1}, su); norma(asse) > 1e-6) q = Quat::asse(unita(asse), std::atan2(norma(asse), su.z)) * q;
    pos = suolo + q.ruota(cg_), vel = w = {};
    aggiorna();
}

void Mezzo::aggiorna() {
    const std::size_t nr = ruote.size(), nt = torri.size(), na = armi.size(), da_torri = static_cast<std::size_t>(S_RUOTE) + nr, da_armi = da_torri + nt, da_resti = da_armi + na;
    sede_.resize(da_resti + resti.size());
    const Sede t{q, pos - q.ruota(cg_)};
    sede_[S_TELAIO] = sede_[S_TERRA] = t;
    if (art.c_e) {
        sede_[S_TORRETTA] = attorno(t, art.perno, Quat::asse({0, 0, 1}, art.az));
        sede_[S_CULLA] = attorno(sede_[S_TORRETTA], art.perno, Quat::asse({0, 1, 0}, -art.el));
        sede_[S_CANNA] = {sede_[S_CULLA].q, sede_[S_CULLA].mondo({-art.rinculo, 0, 0})};
    } else sede_[S_TORRETTA] = sede_[S_CULLA] = sede_[S_CANNA] = t;
    const int vo = trova(Organo::volante);
    sede_[S_VOLANTE] = vo >= 0 ? attorno(t, pezzi[S(vo)].cg, Quat::asse(unita({-0.62, 0, 0.78}), sterzo * 7)) : t;
    for (std::size_t i = 0; i < nr; ++i) {
        const auto& r = ruote[i];
        const Sede a{t.q, t.mondo({0, 0, std::clamp(r.corsa, -0.10, 0.16)})};
        sede_[S_RUOTE + i] = attorno(a, r.attacco, Quat::asse({0, 0, 1}, r.sterzo) * Quat::asse({0, 1, 0}, r.giro));
    }
    for (std::size_t i = 0; i < nt; ++i) sede_[da_torri + i] = attorno(t, torri[i].perno, Quat::asse({0, 0, 1}, torri[i].az));
    for (std::size_t i = 0; i < na; ++i) {              // la canna è disegnata in avanti: la finestra la volta dalla sua parte
        const auto& a = armi[i];
        sede_[da_armi + i] = attorno(a.torre >= 0 ? sede_[da_torri + S(a.torre)] : t, a.perno, Quat::asse({0, 0, 1}, a.prua0 + a.az) * Quat::asse({0, 1, 0}, -a.el));
    }
    for (std::size_t i = 0; i < resti.size(); ++i) sede_[da_resti + i] = {resti[i].q, resti[i].pos - resti[i].q.ruota(resti[i].cg)};
    posa_.resize(pezzi.size());
    for (std::size_t i = 0; i < pezzi.size(); ++i) {
        const auto& p = pezzi[i];
        int k = S_TELAIO;
        if (p.resto >= 0) k = static_cast<int>(da_resti) + p.resto;
        else switch (p.moto) {
            case Moto::telaio: k = S_TELAIO; break;
            case Moto::torretta: k = S_TORRETTA; break;
            case Moto::culla: k = S_CULLA; break;
            case Moto::canna: k = S_CANNA; break;
            case Moto::volante: k = S_VOLANTE; break;
            case Moto::terra: k = S_TERRA; break;
            case Moto::torre: k = static_cast<int>(da_torri) + p.gira; break;
            case Moto::arma: k = static_cast<int>(da_armi) + p.gira; break;
            case Moto::ruota:
                for (std::size_t j = 0; j < nr; ++j)
                    if (ruote[j].pezzo == static_cast<int>(i)) k = S_RUOTE + static_cast<int>(j);
        }
        posa_[i] = k;
    }
}
Sede Mezzo::sede_moto(Moto m) const {
    switch (m) {
        case Moto::torretta: return sede_[S_TORRETTA];
        case Moto::culla: return sede_[S_CULLA];
        case Moto::canna: return sede_[S_CANNA];
        case Moto::volante: return sede_[S_VOLANTE];
        default: return sede_[S_TELAIO];
    }
}

Sede Mezzo::sede_moto_torre(int i) const { return sede_[static_cast<std::size_t>(S_RUOTE) + ruote.size() + S(i)]; }

int Mezzo::trova(const std::string& n) const {
    for (std::size_t i = 0; i < pezzi.size(); ++i)
        if (pezzi[i].nome == n) return static_cast<int>(i);
    return -1;
}
int Mezzo::trova(Organo t, int lato, int indice) const {
    for (std::size_t i = 0; i < pezzi.size(); ++i)
        if (pezzi[i].tipo == t && pezzi[i].lato == lato && pezzi[i].indice == indice) return static_cast<int>(i);
    return -1;
}
double Mezzo::fuoco_massimo() const {
    double f = 0;
    for (const auto& p : pezzi) f = std::max(f, p.fuoco);
    return f;
}
V3 Mezzo::verso_canna() const { return sede_[S_CULLA].q.ruota({1, 0, 0}); }
V3 Mezzo::bocca() const { return sede_[S_CANNA].mondo(art.perno + V3{art.canna - 0.72, 0, 0.03}); }
V3 Mezzo::culatta() const { return sede_[S_CANNA].mondo(art.perno + V3{-0.72, 0, 0.03}); }
void Mezzo::punta(V3 d) {
    const V3 l = q.inversa(unita(d));
    art.az_v = std::atan2(l.y, l.x), art.el_v = std::clamp(std::asin(std::clamp(l.z, -1.0, 1.0)), scheda_->cannone.el_min * GRADI, scheda_->cannone.el_max * GRADI), art.segue = true;
}
bool Mezzo::pronto() const {
    const int c = trova(Organo::canna), o = trova(Organo::otturatore);
    return art.c_e && intero(c) && intero(o) && pezzi[S(c)].sano > 0.25 && pezzi[S(o)].sano > 0.25 && art.ciclo >= 1 && art.colpi > 0 && art.abili > 0.12 && art.rinculo < 0.02 &&
           std::abs(std::remainder(art.az_v - art.az, 2 * PI)) < 0.012 && std::abs(art.el_v - art.el) < 0.012;
}
bool Mezzo::zoppo() const {
    for (const auto& r : ruote)
        if (!intero(r.pezzo)) return true;
    return false;
}
bool Mezzo::puo_andare() const {
    if (scheda_->fisso || !acceso || grippato || benzina <= 0) return false;
    int vivi = 0;
    for (bool c : cilindri) vivi += c;
    if (vivi < 2) return false;
    for (const auto& p : pezzi)
        if ((p.tipo == Organo::catena || p.tipo == Organo::cambio || p.tipo == Organo::albero || p.tipo == Organo::motore) && (p.resto >= 0 || p.sano < 0.12)) return false;
    return true;
}

// ---------------------------------------------------------------- moto

void Mezzo::marcia_(double dt) {
    const auto& m = scheda_->motore;
    int vivi = 0;
    for (bool c : cilindri) vivi += c;
    const double v = punto(vel, q.ruota({1, 0, 0})), vmax = m.kmh / 3.6, avanti = std::abs(v);
    const double salute = m.cilindri > 0 ? static_cast<double>(vivi) / m.cilindri : 0;
    // cambio: si sale quando il motore ha preso i giri, con mezzo secondo di frizione
    marcia_t = std::max(0.0, marcia_t - dt);
    const int nm = static_cast<int>(m.marce.size());
    auto giri_in = [&](int k) { return avanti / vmax * m.marce[S(k - 1)] * m.giri; };
    if (marcia_t <= 0) {
        if (marcia < nm && giri_in(marcia) > 0.98 * m.giri) ++marcia, marcia_t = 0.7;
        else if (marcia > 1 && giri_in(marcia) < 0.40 * m.giri) --marcia, marcia_t = 0.5;
    }
    const double minimo = 420, tende = !acceso || grippato || vivi < 2 || benzina <= 0 ? 0 : marcia_t > 0 ? 0.6 * m.giri : std::max(minimo, giri_in(marcia));
    giri += (tende - giri) * std::min(1.0, dt * (tende > giri ? 5 : 2.5));
    fase_motore = std::fmod(fase_motore + dt * giri / 60, 1.0e4);
    tremito = giri > 60 ? (1 + 2.5 * (1 - salute)) * misto(1.0, 0.35, liscio(minimo, m.giri, giri)) : 0;
    benzina = std::max(0.0, benzina - dt * (perdita_benzina + (giri > 60 ? m.consumo_kg_h / 3600 * (0.15 + 0.85 * gas) : 0)));
    acqua = std::max(0.0, acqua - dt * perdita_acqua);
    perdita_benzina *= benzina > 0 ? 1 : 0;
    const double caldo = giri > 60 ? misto(0.45, 1.35, 1 - acqua / acqua0) : 0.1;
    calore += (caldo - calore) * dt / (caldo > calore ? 90 : 300);
    if (calore > 1.15 && !grippato) grippato = true;
}

void Mezzo::passo(double dt, Ambiente& a, std::vector<Botto>& botti) {
    tempo += dt;
    const auto& mis = scheda_->misure;
    const Suolo& su = *a.suolo;
    if (!scheda_->fisso) {
        const bool era = grippato;
        marcia_(dt);
        if (grippato && !era && a.cronaca) a.cronaca->scrivi(numero, scheda_->sigla + ": senz'acqua il motore grippa", Evento::Peso::grave);
        const bool va = puo_andare(), storpio = zoppo(), vuole = std::abs(velocita_voluta) > 0.05 && va && !storpio;
        sterzo += std::clamp(sterzo_voluto - sterzo, -0.7 * dt, 0.7 * dt);
        if (vuole || art.v_rinculo != 0) fermo = false;
        if (!fermo) {
            V3 F{0, 0, -massa_ * G0}, M;
            auto spingi = [&](V3 f, V3 dove) { F += f, M += vett(dove - pos, f); };
            const V3 av = q.ruota({1, 0, 0});
            const double v = punto(vel, av);
            double totale = 0;
            for (auto& r : ruote) totale += r.carico;
            // spinta: la potenza, non oltre lo sforzo della prima marcia
            double spinta = 0, freno_ = 0;
            int vivi = 0;
            for (bool c : cilindri) vivi += c;
            if (vuole) {
                const PuntoSuolo sotto = su.in(pos.x, pos.y);           // chi guida dà il gas che serve su quel fondo, fin dove la macchina arriva
                const double frena = std::min(0.13, 0.7 * (sotto.strada ? massicciata() : attrito(sotto.tipo)).rotola);
                const double serve = massa_ * std::clamp((velocita_voluta - v) * 0.8, -2.2, 0.7) + frena * totale + massa_ * G0 * av.z, puo = marcia_t > 0 ? 0.0 : std::min(12500.0, scheda_->motore.cavalli * 735.5 * 0.72 / std::max(0.8, std::abs(v))) * vivi / std::max(1, scheda_->motore.cilindri);
                gas = std::clamp(serve / std::max(1.0, puo), 0.0, 1.0), spinta = std::clamp(serve, 0.0, puo), freno_ = std::max(0.0, -serve);
            } else gas = 0, freno_ = std::abs(velocita_voluta) < 0.05 || storpio ? massa_ * 2.0 : 0;   // senza motore si va a ruota libera
            for (std::size_t i = 0; i < ruote.size(); ++i) {
                auto& r = ruote[i];
                const bool c_e = intero(r.pezzo);
                const double sa = c_e ? pezzi[S(r.pezzo)].sano : 0;
                const double rag = !c_e ? 0.10 : sa < 0.35 ? r.raggio * misto(0.55, 1.0, sa / 0.35) : r.raggio;   // cerchio schiacciato, o il mozzo nudo
                r.sterzo = r.sterza ? sterzo : 0;
                const V3 H = in_mondo(r.attacco);
                const PuntoSuolo g = su.in(H.x, H.y);
                const Attrito at = g.strada ? massicciata() : attrito(g.tipo);
                const double ruvido = 0.10 * at.rotola + 0.006;   // le buche non si disegnano, ma le balestre le sentono
                const double x = rag - (H.z - g.quota) + ruvido * (std::sin(H.x * 2.1 + 1.7 * std::sin(H.y * 0.9)) + 0.7 * std::sin(H.y * 2.7 + H.x * 0.63 + 2) + 0.5 * std::sin(H.x * 5.3 + H.y * 4.1)) * std::min(1.0, std::abs(v) * 0.7);
                const double mo = r.balestra >= 0 && intero(r.balestra) ? pezzi[S(r.balestra)].sano : 0.0, k = r.carico / 0.065 * misto(2.5, 1.0, mo), c = 2 * 0.32 * std::sqrt(k * r.carico / G0);
                r.corsa = std::clamp(x + r.raggio - rag, -0.10, 0.16);
                if (!c_e) r.corsa = 0;
                const V3 vh = velocita_punto(H);
                double N = r.carico * misto(0.55, 1.0, mo) + k * x - c * vh.z;
                if (x > 0.13) N += (x - 0.13) * k * 14;
                if (x < -0.09 || N <= 0) {
                    r.corsa = -0.09;
                    continue;
                }
                V3 dir = q.ruota({std::cos(r.sterzo), std::sin(r.sterzo), 0});
                dir = unita(dir - g.normale * punto(dir, g.normale));
                const V3 lat = vett(g.normale, dir);
                const double vl = punto(vh, dir), vt = punto(vh, lat), mu = at.traverso;
                double lungo = r.motrice ? spinta * 0.5 : 0;
                const double rotola = !c_e ? at.striscia * 1.3 : sa < 0.35 ? at.striscia * 0.6 : at.rotola * 0.7;
                lungo -= (rotola * N + freno_ * r.carico / std::max(1.0, totale)) * std::clamp(vl / 0.08, -1.0, 1.0);
                double tra = -mu * N * std::clamp(vt / 0.22, -1.0, 1.0);
                const double f = std::hypot(lungo, tra), lim = mu * N * (c_e ? 1.0 : 1.2);
                if (f > lim) lungo *= lim / f, tra *= lim / f;
                spingi(g.normale * N + dir * lungo + lat * tra, {H.x, H.y, g.quota});
                r.vel = vl / r.raggio, r.giro = std::fmod(r.giro + r.vel * dt, 2 * PI);
            }
            if (martinetti)
                for (const auto& p : pezzi)
                    if (p.tipo == Organo::martinetto && p.resto < 0 && p.sano > 0.2) {
                        const V3 H = in_mondo({p.cg.x, p.cg.y, 0.0});
                        const double x = su.in(H.x, H.y).quota - H.z;
                        const V3 vh = velocita_punto(H);
                        const double N = std::max(0.0, 5000 + 1.1e6 * x - 1.9e4 * vh.z);
                        spingi({-0.9 * N * std::clamp(vh.x / 0.05, -1.0, 1.0), -0.9 * N * std::clamp(vh.y / 0.05, -1.0, 1.0), N}, H);
                    }
            // la carrozzeria tocca terra quando si ribalta
            const double xm = mis.x_muso, xc = xm - mis.lunghezza, L = mis.larghezza / 2, alto = scheda_->cannone.c_e ? 2.2 : 2.3;
            for (double x : {xm, (xm + xc) / 2, xc})
                for (int l : {1, -1})
                    for (double z : {0.55, x == xm ? 1.35 : alto}) {
                        const V3 H = in_mondo({x, l * L, z});
                        const PuntoSuolo g = su.in(H.x, H.y);
                        const double af = g.quota - H.z;
                        if (af <= 0) continue;
                        const V3 vh = velocita_punto(H);
                        const double N = std::max(0.0, massa_ * G0 * (af / 0.03) * 0.5 - massa_ * 5 * vh.z), mu = attrito(g.tipo).striscia;
                        spingi({-mu * N * std::clamp(vh.x / 0.1, -1.0, 1.0), -mu * N * std::clamp(vh.y / 0.1, -1.0, 1.0), N}, H);
                    }
            if (art.c_e && art.v_rinculo > 0.3) spingi(verso_canna() * (-pezzi[S(trova(Organo::canna))].massa / 0.72 * art.v_rinculo * art.v_rinculo / (2 * std::max(0.2, art.corsa_max - art.rinculo + 0.15))), sede_[S_TORRETTA].mondo(art.perno));
            vel += F * (dt / massa_);
            const V3 Mb = q.inversa(M);
            w += in_.risolvi(Mb - vett(w, in_.per(w))) * dt;
            w *= 1 - 0.4 * dt;
            pos += vel * dt;
            const V3 wm = q.ruota(w);
            const double wn = norma(wm);
            if (wn > 1e-9) q = Quat::asse(wm, wn * dt) * q, q.normalizza();
            const V3 su_ = q.ruota({0, 0, 1});
            const double pende = su_.z > 0.9 && std::abs(velocita_voluta) < 0.05 ? std::hypot(su_.x, su_.y) : 0.0;      // col freno tirato su una salita non si scivola piano piano: l'attrito fermo tiene
            if (!vuole && art.v_rinculo == 0 && norma(vel) < 0.02 + 0.45 * pende && norma(w) < 0.01) {
                if ((quieto_ += dt) > 0.6) fermo = true, vel = w = {};
            } else quieto_ = 0;
        }
        if (const double pf = perdita_benzina; pf > 0 && motore_caldo_(dt, a, pf)) incendia(trova(Organo::serbatoio), 0.4);
    }
    if (art.c_e) artiglieria(dt, a);
    fiamme(dt, a, botti);
    rottami(dt, su);
    aggiorna();
}

// La benzina che cola sul motore o sulla marmitta calda
bool Mezzo::motore_caldo_(double dt, Ambiente& a, double pf) const { return giri > 60 && a.caso->uniforme() < dt * 0.010 * std::min(3.0, pf / 0.03); }

void Mezzo::artiglieria(double dt, Ambiente& a) {
    auto& c = art;
    const int vel_ = trova(Organo::volantino, 1, 0), vbr = trova(Organo::volantino, -1, 1);
    const double ke = intero(vel_) ? 0.25 + 0.75 * pezzi[S(vel_)].sano : 0.1, kb = intero(vbr) ? 0.25 + 0.75 * pezzi[S(vbr)].sano : 0.1, uomini = liscio(0.0, 0.7, c.abili);
    auto sente = [&](double ora, double& prima, double& corre) {   // un salto è un bersaglio nuovo, non un moto
        const double s = std::remainder(ora - prima, 2 * PI);
        prima = ora, corre = std::abs(s) > 0.08 ? 0 : corre + (s - corre * dt) / 0.5;
    };
    sente(c.az_v, c.az_p, c.corre_az), sente(c.el_v, c.el_p, c.corre_el);
    auto insegue = [&](double err, double corre, double& w_, double max) {   // chi punta accompagna il moto e corregge lo scarto
        const double voluta = std::clamp(corre + err * 5.0, -max, max);
        w_ += std::clamp(voluta - w_, -1.6 * dt, 1.6 * dt);
        return w_ * dt;
    };
    if (c.segue && uomini > 0.02) {
        c.az = std::remainder(c.az + insegue(std::remainder(c.az_v - c.az, 2 * PI), c.corre_az, c.w_az, 0.38 * kb * uomini), 2 * PI);
        c.el += insegue(c.el_v - c.el, c.corre_el, c.w_el, 0.22 * ke * uomini);
    } else c.w_az *= 1 - 3 * dt, c.w_el *= 1 - 3 * dt;
    c.el = std::clamp(c.el, scheda_->cannone.el_min * GRADI, scheda_->cannone.el_max * GRADI);
    c.giro_az += c.w_az * 22 * dt, c.giro_el += c.w_el * 26 * dt;
    // rinculo e ritorno in batteria
    if (c.v_rinculo > 0) {
        const double L = c.corsa_max * (1 - 0.5 * liscio(0.5, 1.2, c.el)) * misto(1.35, 1.0, c.freno);
        c.v_rinculo -= dt * (c.v_rinculo * c.v_rinculo / (2 * std::max(0.02, L - c.rinculo)) + 4);
        c.rinculo += std::max(0.0, c.v_rinculo) * dt;
        if (c.v_rinculo <= 0.25 || c.rinculo >= L) c.v_rinculo = 0;
    } else if (c.rinculo > 0 && c.freno > 0.22) c.rinculo = std::max(0.0, c.rinculo - dt * misto(0.25, 1.15, c.freno) * std::min(1.0, 0.25 + 4 * c.rinculo));
    // ciclo di caricamento
    const double prima = c.ciclo;
    c.durata = 60.0 / c.dati.cadenza / std::max(0.10, c.abili);
    if (c.ciclo < 1 && c.abili > 0.12 && (c.colpi > 0 || c.ciclo < 0.40)) c.ciclo = std::min(1.0, c.ciclo + dt / c.durata);
    if (c.ciclo < 0.12 && c.rinculo > 0.05) c.ciclo = std::min(c.ciclo, 0.10);   // si apre solo a canna tornata
    c.otturatore = c.ciclo < 0.5 ? liscio(0.11, 0.16, c.ciclo) : 1 - liscio(0.66, 0.71, c.ciclo);
    if (prima < 0.15 && c.ciclo >= 0.15 && c.sparati > 0) {   // il bossolo salta indietro
        const V3 d = verso_canna(), l = sede_[S_TORRETTA].q.ruota({0, 1, 0});
        bossoli.push_back({culatta() - d * 0.10, vel - d * a.caso->uniforme(1.6, 2.6) + l * a.caso->uniforme(-0.5, 0.2) + V3{0, 0, 0.5}, d, a.caso->uniforme(4, 11) * (a.caso->uniforme() < 0.5 ? -1 : 1), 0, false});
        if (bossoli.size() > 40) bossoli.erase(bossoli.begin());
    }
    if (prima < 0.55 && c.ciclo >= 0.55) --c.colpi;
    c.calore = std::max(0.0, c.calore - dt * 0.004), c.fumo = std::max(0.0, c.fumo - dt * 0.35);
    for (auto& b : bossoli) {
        b.eta += dt;
        if (b.fermo) continue;
        b.v.z -= G0 * dt, b.p += b.v * dt;
        const V3 lat = unita(vett(b.asse, {0, 0, 1}));
        b.asse = unita(Quat::asse(lat, b.giro * dt).ruota(b.asse));
        double piano = a.suolo->in(b.p.x, b.p.y).quota;
        const V3 l = q.inversa(b.p - pos) + cg_;
        for (const auto& p : pezzi)
            if ((p.tipo == Organo::pianale || p.tipo == Organo::sponda) && p.resto < 0 && std::abs(l.x - p.cg.x) < p.semi.x && std::abs(l.y - p.cg.y) < p.semi.y && l.z > p.cg.z - 0.1) piano = std::max(piano, sede_[S_TELAIO].mondo({l.x, l.y, p.cg.z + p.semi.z}).z);
        if (b.p.z < piano + 0.042) {
            b.p.z = piano + 0.042;
            if (b.v.z < 0) b.v.z *= -0.32;
            b.v.x *= 0.72, b.v.y *= 0.72, b.giro *= 0.55, b.asse = unita(V3{b.asse.x, b.asse.y, b.asse.z * 0.5});
            if (norma(b.v) < 0.25) b.fermo = true, b.asse.z = 0, b.asse = unita(b.asse);
        }
    }
}

bool Mezzo::spara(Ambiente& a, std::vector<Botto>& botti, V3& b, V3& d) {
    if (!pronto()) return false;
    b = bocca(), d = verso_canna();
    art.ciclo = 0, ++art.sparati, art.calore = std::min(1.0, art.calore + 0.03), art.fumo = 1, fermo = scheda_->fisso;
    const double m = scheda_->cannone.massa_canna;
    art.v_rinculo = (art.dati.peso * art.dati.v0 + 0.55 * 1250) / m;   // proietto più gas
    botti.push_back({a.cronaca ? a.cronaca->t : 0, b, 0.05, a.caso->prossimo(), true, d});
    if (art.freno < 0.25 && a.cronaca) a.cronaca->scrivi(numero, scheda_->sigla + ": la canna resta indietro", Evento::Peso::danno);
    return true;
}

void Mezzo::rottami(double dt, const Suolo& s) {
    for (auto& r : resti) {
        if (r.fermo) continue;
        r.tempo += dt;
        V3 F{0, 0, -r.massa * G0}, M;
        for (int k = 0; k < 8; ++k) {
            const V3 b = r.q.ruota({(k & 1 ? 1 : -1) * r.semi.x, (k & 2 ? 1 : -1) * r.semi.y, (k & 4 ? 1 : -1) * r.semi.z}), P = r.pos + b;
            const PuntoSuolo g = s.in(P.x, P.y);
            const double af = g.quota - P.z;
            if (af <= 0) continue;
            const V3 vh = r.vel + r.q.ruota(vett(r.w, r.q.inversa(b)));
            const double N = std::max(0.0, r.massa * G0 * (af / 0.02) * 0.5 - r.massa * 7 * vh.z), mu = attrito(g.tipo).striscia;
            const V3 f{-mu * N * std::clamp(vh.x / 0.15, -1.0, 1.0), -mu * N * std::clamp(vh.y / 0.15, -1.0, 1.0), N};
            F += f, M += vett(b, f);
        }
        Inerzia in;
        in.scatola(r.massa, {std::max(0.06, r.semi.x), std::max(0.06, r.semi.y), std::max(0.06, r.semi.z)});
        r.vel += F * (dt / r.massa), r.w += in.risolvi(r.q.inversa(M) - vett(r.w, in.per(r.w))) * dt;
        r.w *= 1 - 0.5 * dt;
        if (const double n = norma(r.w); n > 30) r.w *= 30 / n;
        r.pos += r.vel * dt;
        const V3 wm = r.q.ruota(r.w);
        if (const double n = norma(wm); n > 1e-9) r.q = Quat::asse(wm, n * dt) * r.q, r.q.normalizza();
        if (r.tempo > 1 && norma(r.vel) < 0.06 && norma(r.w) < 0.12) r.fermo = true;
        if (r.tempo > 25) r.fermo = true;
    }
}

// ---------------------------------------------------------------- danni

namespace {
// Di che cosa è fatto un pezzo, e quanto è spesso ciò che un colpo deve passare: lamiere e tavole, non la scatola che le contiene. Misure [S]
struct Fatto { Materia m; double s; int volte; };
Fatto fatto(Organo t) {
    switch (t) {
        case Organo::telone: return {Materia::tela, 0.0010, 2};
        case Organo::cofano: case Organo::parafango: return {Materia::acciaio, 0.0010, 1};
        case Organo::cruscotto: case Organo::pedana: return {Materia::frassino, 0.025, 1};
        case Organo::sponda: case Organo::pianale: return {Materia::frassino, 0.030, 1};
        case Organo::sedile: return {Materia::cuoio, 0.04, 1};
        case Organo::centina: return {Materia::frassino, 0.030, 1};
        case Organo::marmitta: return {Materia::acciaio, 0.0012, 2};
        case Organo::radiatore: return {Materia::ottone, 0.0030, 1};
        case Organo::motore: return {Materia::ghisa, 0.0060, 2};
        case Organo::serbatoio: return {Materia::acciaio, 0.0010, 2};
        case Organo::catena: return {Materia::acciaio, 0.0050, 1};
        case Organo::volante: case Organo::volantino: return {Materia::acciaio, 0.0030, 1};
        case Organo::faro: case Organo::mirino: return {Materia::ottone, 0.0010, 2};
        case Organo::ruota: return {Materia::frassino, 0.080, 1};
        case Organo::balestra: return {Materia::acciaio, 0.0080, 1};
        case Organo::martinetto: return {Materia::acciaio, 0.0100, 1};
        case Organo::telaio: case Organo::longherone: case Organo::cambio: case Organo::albero: case Organo::assale: return {Materia::acciaio, 0.0080, 2};
        case Organo::carico: case Organo::riservetta: return {Materia::frassino, 0.045, 2};
        case Organo::sacchi: return {Materia::terra, 0.45, 1};
        case Organo::suola: case Organo::piedistallo: return {Materia::ghisa, 0.030, 1};
        case Organo::affusto: case Organo::culla: return {Materia::acciaio, 0.0070, 2};
        case Organo::ricuperatore: return {Materia::acciaio, 0.0060, 2};
        case Organo::canna: case Organo::otturatore: return {Materia::corazza, 0.045, 1};
        case Organo::piastra: return {Materia::blindatura, 0.006, 1};
        case Organo::mitragliatrice: return {Materia::corazza, 0.012, 1};
        case Organo::tagliafili: return {Materia::acciaio, 0.0080, 1};
    }
    return {Materia::frassino, 0.02, 1};
}
bool bucherella(Organo t) {   // dove il foro si vede
    switch (t) {
        case Organo::cofano: case Organo::radiatore: case Organo::serbatoio: case Organo::cruscotto: case Organo::parafango: case Organo::pedana: case Organo::pianale: case Organo::sponda:
        case Organo::telone: case Organo::carico: case Organo::riservetta: case Organo::sedile: case Organo::marmitta: case Organo::sacchi: case Organo::ruota: case Organo::affusto: case Organo::culla: case Organo::piastra: case Organo::ricuperatore: case Organo::piedistallo: return true;
        default: return false;
    }
}
}  // namespace

void Mezzo::tagli(V3 o, V3 d, std::vector<Taglio>& via) const {
    std::size_t ultima = ~std::size_t{0};
    V3 ol, dl;
    for (std::size_t i = 0; i < pezzi.size(); ++i) {
        const auto k = static_cast<std::size_t>(posa_[i]);
        if (k != ultima) ultima = k, ol = sede_[k].dentro(o), dl = sede_[k].q.inversa(d);
        double t0, t1;
        if (pezzi[i].lamiera >= 0) {
            if (lamiere[S(pezzi[i].lamiera)].taglia(ol, dl, t0) && t0 > 0 && t0 <= 1) via.push_back({t0, t0 + 0.002 / std::max(0.002, norma(dl)), static_cast<int>(i)});
        } else if (taglia_scatola(ol, dl, pezzi[i].cg, pezzi[i].semi, t0, t1) && t0 > 0 && t0 <= 1) via.push_back({t0, t1, static_cast<int>(i)});
    }
}

double Mezzo::trapassa(const Taglio& t, V3 o, V3 d, const Colpo& c, double E, Ambiente& a) {
    auto& p = pezzi[S(t.i)];
    const Sede s = sede(t.i);
    const V3 e0 = s.dentro(o + d * t.t0) - p.cg, e1 = s.dentro(o + d * t.t1) - p.cg, a0{e0.x / p.semi.x, e0.y / p.semi.y, e0.z / p.semi.z}, a1{e1.x / p.semi.x, e1.y / p.semi.y, e1.z / p.semi.z};
    Casuale& caso = *a.caso;
    auto scrivi = [&](std::string x, Evento::Peso w_ = Evento::Peso::danno) {
        if (a.cronaca) a.cronaca->scrivi(numero, scheda_->sigla + ": " + std::move(x), w_);
    };
    const float rf = static_cast<float>(c.calibro * (c.tipo == Munizione::scheggia ? caso.uniforme(0.8, 2.5) : 0.75));
    auto buca = [&](V3 l) {
        if (p.fori.size() < 96) p.fori.push_back({static_cast<float>(l.x), static_cast<float>(l.y), rf, static_cast<float>(l.z), true});
    };
    const double k = std::min(2.5, c.calibro / 0.0077);
    // quanto passa lo dice la materia: strato per strato, con l'angolo vero
    Palla b;
    b.v = std::sqrt(2 * E / c.massa), b.massa = c.massa, b.calibro = c.calibro, b.tipo = c.tipo, b.arde = arde_ancora(c.tipo, c.eta), b.sbanda = c.sbanda;
    b.dir = unita(e1 - e0);
    V3 faccia{1, 0, 0};
    {
        const double fx = std::abs(std::abs(a0.x) - 1), fy = std::abs(std::abs(a0.y) - 1), fz = std::abs(std::abs(a0.z) - 1);
        if (fy <= fx && fy <= fz) faccia = {0, 1, 0};
        else if (fz <= fx) faccia = {0, 0, 1};
    }
    Fatto di = fatto(p.tipo);
    double aperta = 0;
    if (p.lamiera >= 0) {          // lo spessore è il suo, e l'angolo quello vero della lastra
        const Lamiera& l = lamiere[S(p.lamiera)];
        di = {Materia::blindatura, l.spessore, 1}, faccia = l.n, aperta = l.aperta;
    } else if (p.tipo == Organo::serbatoio && scheda_->blindata()) di = {Materia::blindatura, scheda_->corazza.serbatoio / 1000, 2};
    if (aperta > 0 && caso.uniforme() < aperta) {      // ha trovato la feritoia: passa di striscio, spezzata
        buca(a0);
        scrivi("un colpo entra dalle feritoie: " + p.nome, Evento::Peso::grave);
        return E * caso.uniforme(0.45, 0.80);
    }
    Sorte sorte = Sorte::passa;
    double grado = 0;
    for (int g = 0; g < di.volte && sorte == Sorte::passa; ++g) {
        const Passaggio r = attraversa(b, di.m, di.s, faccia, caso);
        sorte = r.sorte, grado += r.grado / di.volte;
    }
    const double costo = E - b.energia(), umido = a.meteo && a.meteo->pioggia > 0.1 ? 1.0 : 0.0, gradi = a.meteo ? a.meteo->t0 : 15.0;
    auto accende = [&](double vapore) { return caso.uniforme() < innesca(b, true, vapore, umido * 0.4, gradi); };
    const double prima = p.sano;
    auto logora = [&](double q_) { p.sano = std::max(0.0, p.sano - q_ * k * std::max(0.25, grado) * (1 + b.ribalta)); };
    auto passa = [&] { if (sorte == Sorte::passa) buca(a1); };
    if (bucherella(p.tipo)) buca(a0);
    p.pelle = std::max(0.0, p.pelle - 0.002 * k);
    switch (p.tipo) {
        case Organo::telone: passa(); p.pelle = std::max(0.0, p.pelle - 0.004 * k); break;
        case Organo::cofano: case Organo::parafango: passa(), logora(0.012); break;
        case Organo::cruscotto: case Organo::pedana: passa(), logora(0.02); break;
        case Organo::sponda: case Organo::pianale: passa(), logora(0.02); break;
        case Organo::sedile: passa(), logora(0.04); break;
        case Organo::centina: logora(0.45); break;
        case Organo::marmitta: passa(); break;
        case Organo::radiatore:
            passa(), logora(0.05), perdita_acqua += 0.045 * k;
            if (p.fori.size() < 4) scrivi("bucato il radiatore, perde acqua", Evento::Peso::grave);
            break;
        case Organo::motore: {
            if (sorte != Sorte::passa && grado < 0.55) { scrivi("un colpo rimbalza sul motore", Evento::Peso::nota); break; }
            const double x = caso.uniforme();
            if (x < 0.40) {
                const auto n = static_cast<int>(cilindri.size());
                const int j = std::clamp(static_cast<int>((1 - (a0.x + 1) / 2) * n), 0, n - 1);
                if (cilindri[S(j)]) cilindri[S(j)] = false, perdita_acqua += 0.05, scrivi("bucato il cilindro " + std::to_string(j + 1), Evento::Peso::grave);
            } else if (x < 0.55) {
                scrivi("colpito il carburatore"), perdita_benzina += 0.01;
                if (accende(1.0)) incendia(t.i, 0.4), scrivi("prende fuoco il motore", Evento::Peso::grave);
            } else if (x < 0.65) acceso = false, scrivi("colpito il magnete: il motore si spegne", Evento::Peso::grave);
            break;
        }
        case Organo::serbatoio: {
            if (sorte == Sorte::rimbalza) { scrivi("un colpo striscia sul serbatoio", Evento::Peso::nota); break; }
            passa();
            const double pieno = scheda_->motore.benzina_l > 0 ? benzina / (scheda_->motore.benzina_l * 0.73) : 0;
            if (benzina <= 0.05) break;
            const double alto = 1 - (std::min(a0.z, a1.z) + 1) / 2;
            perdita_benzina += 0.02 * k * k * std::max(0.1, alto), scrivi("bucato il serbatoio", Evento::Peso::grave);
            if (accende(misto(1.0, 0.66, pieno))) incendia(t.i, 0.45), scrivi("la benzina prende fuoco", Evento::Peso::grave);
            break;
        }
        case Organo::catena:
            if (caso.uniforme() < 0.30 * k && p.sano > 0.12) p.sano = 0, scrivi("spezzata la " + p.nome + ": non c'è più trazione", Evento::Peso::grave);
            break;
        case Organo::volante: logora(0.35); break;
        case Organo::faro:
            if (p.sano > 0.1) p.sano = 0, scrivi("in frantumi il " + p.nome, Evento::Peso::nota);
            break;
        case Organo::ruota:
            if (scheda_->blindata()) {           // pneumatico ad alta pressione: si affloscia, non si spezza
                if (prima > 0.34 && caso.uniforme() < 0.45) p.sano = p.tipo == Organo::ruota && p.indice == 1 && prima > 0.7 ? 0.65 : 0.30, scrivi("forata la " + p.nome, Evento::Peso::danno);      // dietro sono due: la prima non la ferma
            } else logora(0.035);
            break;
        case Organo::balestra: logora(0.12); break;
        case Organo::martinetto: logora(0.06); break;
        case Organo::telaio: case Organo::longherone: case Organo::cambio: case Organo::albero: case Organo::assale: logora(0.03); break;
        case Organo::carico: case Organo::riservetta:
            logora(0.03);
            if (carburante) {              // un fusto bucato versa, e la palla che brucia fa il resto
                if (sorte == Sorte::passa) perdita_carico += 0.05, scrivi("bucato: " + p.nome, Evento::Peso::nota);
                if (accende(1.0)) incendia(t.i, 0.45), scrivi("prende fuoco: " + p.nome, Evento::Peso::grave);
                break;
            }
            if ((munizioni || art.c_e) && sorte == Sorte::passa && caso.uniforme() < 0.35 && accende(1.0)) incendia(t.i, 0.4), scrivi("bruciano le cariche: " + p.nome, Evento::Peso::grave);
            break;
        case Organo::sacchi: logora(0.002); break;
        case Organo::suola: case Organo::piedistallo: logora(0.004); break;
        case Organo::tagliafili: logora(0.02); break;
        case Organo::piastra:
            if (sorte == Sorte::passa) passa(), logora(0.01), scrivi("bucata la corazza: " + p.nome, Evento::Peso::grave);
            else if (sorte == Sorte::rimbalza && p.fori.size() % 12 == 1) scrivi("i colpi rimbalzano sulla corazza", Evento::Peso::nota);
            break;
        case Organo::mitragliatrice:
            if (sorte != Sorte::rimbalza && p.sano > 0.1 && caso.uniforme() < 0.5) p.sano = 0, scrivi("fuori uso la " + p.nome, Evento::Peso::grave);
            break;
        case Organo::affusto: case Organo::culla: logora(0.02); break;
        case Organo::ricuperatore:
            if (sorte == Sorte::passa) art.freno = std::max(0.0, art.freno - 0.30 * k), scrivi("bucato il ricuperatore, perde liquido", Evento::Peso::grave);
            break;
        case Organo::canna: logora(0.015), scrivi("un colpo rimbalza sulla canna", Evento::Peso::nota); break;
        case Organo::otturatore: logora(0.12); break;
        case Organo::volantino:
            logora(0.45);
            if (prima > 0.3 && p.sano <= 0.3) scrivi("rotto il " + p.nome, Evento::Peso::grave);
            break;
        case Organo::mirino:
            if (p.sano > 0.1) p.sano = 0, scrivi("in frantumi il congegno di mira", Evento::Peso::grave);
            break;
    }
    if (prima > 0.05 && p.sano <= 0.05 && (p.tipo == Organo::centina || p.tipo == Organo::ruota || p.tipo == Organo::balestra)) {
        scrivi("cede: " + p.nome, Evento::Peso::grave);
        if (p.tipo == Organo::ruota) stacca(t.i, {}, a);
    }
    fermo = fermo && c.massa < 1;
    return sorte == Sorte::rimbalza ? E : std::min(costo, E);   // chi rimbalza va altrove: qui ha finito
}

void Mezzo::stacca(int i, V3 spinta, Ambiente& a) {
    if (i < 0 || pezzi[S(i)].resto >= 0) return;
    if (pezzi[S(i)].genitore < 0 && pezzi[S(i)].moto != Moto::terra) return;   // la radice resta: è lei il mezzo
    std::vector<int> via{i};
    for (std::size_t k = 0; k < via.size(); ++k)
        for (std::size_t j = 0; j < pezzi.size(); ++j)
            if (pezzi[j].genitore == via[k] && pezzi[j].resto < 0) via.push_back(static_cast<int>(j));
    const Sede s = sede(i);
    Resto r;
    r.massa = 0;
    V3 lo{1e9, 1e9, 1e9}, hi{-1e9, -1e9, -1e9};
    for (int k : via) {
        const auto& p = pezzi[S(k)];
        r.massa += p.massa;
        lo = {std::min(lo.x, p.cg.x - p.semi.x), std::min(lo.y, p.cg.y - p.semi.y), std::min(lo.z, p.cg.z - p.semi.z)}, hi = {std::max(hi.x, p.cg.x + p.semi.x), std::max(hi.y, p.cg.y + p.semi.y), std::max(hi.z, p.cg.z + p.semi.z)};
    }
    r.massa = std::max(1.0, r.massa), r.cg = (lo + hi) * 0.5, r.semi = (hi - lo) * 0.5, r.raggio = norma(r.semi);
    r.q = s.q, r.pos = s.mondo(r.cg), r.vel = velocita_punto(r.pos) + spinta;
    Casuale& c = *a.caso;
    const double g = std::min(9.0, 0.5 + norma(spinta) * 0.9);
    r.w = {c.uniforme(-g, g), c.uniforme(-g, g), c.uniforme(-g, g)};
    for (int k : via) pezzi[S(k)].resto = static_cast<int>(resti.size());
    resti.push_back(r);
    if (a.cronaca && pezzi[S(i)].moto != Moto::terra) a.cronaca->scrivi(numero, scheda_->sigla + ": si stacca " + pezzi[S(i)].nome, Evento::Peso::grave);
    const V3 prima = cg_;
    ricalcola();
    pos += q.ruota(cg_ - prima);
    fermo = false, quieto_ = 0;
    aggiorna();
}

void Mezzo::pressione(V3 centro, double kg, Ambiente& a, std::vector<Botto>& botti) {
    (void)botti;
    std::vector<std::pair<int, V3>> via;
    V3 P, L;
    for (std::size_t i = 0; i < pezzi.size(); ++i) {
        auto& p = pezzi[i];
        const V3 c = sede(static_cast<int>(i)).mondo(p.cg), r = c - centro;
        const double dist = std::max(0.25, norma(r) - 0.6 * std::min({p.semi.x, p.semi.y, p.semi.z}));
        const double kpa = std::min(12000.0, sovrapressione(dist, kg));
        if (kpa < 4) continue;
        const V3 dir = unita(r + V3{0, 0, 0.25 * norma(r)});
        const V3 s = p.semi;
        const double area = 4 * std::max({s.x * s.y, s.y * s.z, s.x * s.z}) * 0.6;
        const double dv = std::min(16.0, kpa * 1000 * 0.0012 * std::cbrt(kg) * area / std::max(1.0, p.massa));
        const double morde = liscio(20, 420, kpa / p.regge * 1.5);
        p.sano = std::max(0.0, p.sano - 0.9 * morde);
        p.pelle = std::max(0.0, p.pelle - (p.tipo == Organo::telone ? 1.1 * liscio(8, 60, kpa) : 0.7 * morde));
        if (p.tipo == Organo::faro || p.tipo == Organo::mirino) p.sano = kpa > 45 ? 0 : p.sano;
        if (p.tipo == Organo::radiatore && kpa > 150) perdita_acqua += 0.08;
        if (p.tipo == Organo::serbatoio && p.sano < 0.5 && benzina > 1) {
            perdita_benzina += 0.10;
            if (a.caso->uniforme() < 0.45) incendia(static_cast<int>(i), 0.6);
        }
        if (p.resto >= 0) {
            auto& re = resti[S(p.resto)];
            re.vel += dir * (0.5 * dv), re.fermo = false, re.tempo = 0;
            continue;
        }
        if (p.genitore >= 0 && p.sano < 0.22 && dv > 0.8 * std::min(3.0, p.regge)) via.push_back({static_cast<int>(i), dir * dv});
        else if (p.moto == Moto::terra && p.sano < 0.3) via.push_back({static_cast<int>(i), dir * dv});
        const V3 J = dir * (dv * p.massa * 0.35);   // il resto lo passa al telaio
        P += J, L += vett(c - pos, J);
    }
    if (!scheda_->fisso) {
        V3 dv = P * (1 / massa_), dw = in_.risolvi(q.inversa(L));
        if (const double n = norma(dv); n > 5) dv *= 5 / n;
        if (const double n = norma(dw); n > 3.5) dw *= 3.5 / n;
        vel += dv, w += dw, fermo = fermo && norma(dv) < 0.02, quieto_ = 0;
    }
    for (const auto& [i, d] : via) stacca(i, d, a);
    if (art.c_e && sovrapressione(norma(sede_[S_CULLA].mondo(art.perno) - centro), kg) > 300) art.freno = std::max(0.0, art.freno - 0.4);
}

void Mezzo::fiamme(double dt, Ambiente& a, std::vector<Botto>& botti) {
    bool brucia = false;
    for (const auto& p : pezzi) brucia |= p.fuoco > 0;
    if (!brucia) return;
    std::vector<double> cresce(pezzi.size(), 0.0);
    std::vector<V3> dove(pezzi.size());
    for (std::size_t i = 0; i < pezzi.size(); ++i) dove[i] = sede(static_cast<int>(i)).mondo(pezzi[i].cg);
    auto esca_di = [&](const Componente& p) {   // quanto c'è da bruciare
        switch (p.tipo) {
            case Organo::telone: return 1.1;
            case Organo::sponda: case Organo::pianale: case Organo::sedile: case Organo::centina: return 0.75;
            case Organo::carico: case Organo::riservetta: return carburante ? 1.5 : 0.85;
            case Organo::serbatoio: return benzina > 0 ? 1.4 : 0.1;
            case Organo::motore: return benzina > 0 && perdita_benzina > 0 ? 0.9 : 0.32;
            case Organo::ruota: return 0.62;
            case Organo::pedana: case Organo::cruscotto: return 0.45;
            default: return 0.0;
        }
    };
    for (std::size_t i = 0; i < pezzi.size(); ++i) {
        auto& p = pezzi[i];
        if (p.fuoco <= 0) continue;
        const double esca = esca_di(p) * (1 - liscio(0.55, 1.0, p.bruciato));
        p.fuoco = std::clamp(p.fuoco + dt * (esca - 0.34) * 0.30, 0.0, 1.0);
        p.bruciato = std::min(1.0, p.bruciato + dt * p.fuoco * (p.tipo == Organo::telone ? 0.16 : p.tipo == Organo::serbatoio ? 0.02 : 0.018));
        if (p.tipo == Organo::telone) p.pelle = std::max(0.0, p.pelle - dt * p.fuoco * 0.20);
        else p.pelle = std::max(0.25, p.pelle - dt * p.fuoco * 0.012);
        if (p.tipo == Organo::serbatoio) benzina = std::max(0.0, benzina - 0.35 * p.fuoco * dt);
        p.sano = std::max(p.tipo == Organo::pianale ? 0.3 : 0.0, std::min(p.sano, 1.1 - p.bruciato));
        for (std::size_t j = 0; j < pezzi.size(); ++j) {
            const auto& r = pezzi[j];
            if (j == i || r.fuoco > 0 || esca_di(r) < 0.35 || r.bruciato > 0.6) continue;
            const V3 s = dove[j] - dove[i];
            const double d = std::max(0.0, norma(s) - 0.7 * norma(p.semi) - 0.7 * norma(r.semi));
            if (d > 0.8) continue;
            cresce[j] = std::max(cresce[j], p.fuoco * (1 - d / 0.8) * (s.z > 0.1 ? 0.22 : 0.07) * esca_di(r));   // la fiamma sale
        }
        if (carburante && p.tipo == Organo::carico && p.fuoco > 0.6 && p.sano > 0.05 && a.caso->uniforme() < dt * 0.10) {      // cede il coperchio: fuoco addosso a tutto
            p.sano = 0, p.bruciato = 1, p.fuoco = 0.3;
            Botto b;
            b.t = a.cronaca ? a.cronaca->t : 0, b.p = dove[i], b.kg = 0.05, b.seme = a.caso->prossimo(), b.ferro = 0.15, b.benzina = 110;
            botti.push_back(b);
            if (a.cronaca) a.cronaca->scrivi(numero, scheda_->sigla + ": scoppia un " + p.nome, Evento::Peso::fine);
        }
        if (p.tipo == Organo::serbatoio && p.fuoco > 0.7 && benzina > 4 && a.caso->uniforme() < dt * 0.006) {      // di solito sfiata e brucia; ogni tanto cede tutto insieme
            Botto b;
            b.t = a.cronaca ? a.cronaca->t : 0, b.p = dove[i], b.kg = 0.05, b.seme = a.caso->prossimo(), b.ferro = 0.15, b.benzina = benzina, benzina = 0, p.sano = 0;
            botti.push_back(b);
            if (a.cronaca) a.cronaca->scrivi(numero, scheda_->sigla + ": scoppia il serbatoio", Evento::Peso::fine);
        }
        if ((p.tipo == Organo::carico && munizioni) || p.tipo == Organo::riservetta)
            if (p.fuoco > 0.45 && p.bruciato > 0.10 && esplode_fra < 0) esplode_fra = a.caso->uniforme(2.0, 9.0);
    }
    for (std::size_t j = 0; j < pezzi.size(); ++j)
        if (cresce[j] > 0 && a.caso->uniforme() < cresce[j] * dt) {
            pezzi[j].fuoco = 0.38;
            if (a.cronaca && pezzi[j].tipo != Organo::telone) a.cronaca->scrivi(numero, scheda_->sigla + ": il fuoco raggiunge " + pezzi[j].nome, Evento::Peso::grave);
        }
    if (esplode_fra > 0 && (esplode_fra -= dt) <= 0) {   // le cariche scoppiano una a una; di rado tutte insieme
        esplode_fra = -1;
        for (std::size_t i = 0; i < pezzi.size(); ++i) {
            auto& p = pezzi[i];
            if (!(((p.tipo == Organo::carico && munizioni) || p.tipo == Organo::riservetta) && p.fuoco > 0.2 && p.sano > 0.05)) continue;
            const bool tutto = a.caso->uniforme() < 0.10;
            botti.push_back({a.cronaca ? a.cronaca->t : 0, dove[i] + V3{0, 0, 0.1}, tutto ? 9.0 : 0.25, a.caso->prossimo(), false, {}});
            if (a.cronaca) a.cronaca->scrivi(numero, scheda_->sigla + (tutto ? ": saltano in aria le munizioni" : ": scoppia una carica"), tutto ? Evento::Peso::fine : Evento::Peso::grave);
            if (tutto) p.sano = 0, p.bruciato = 1, p.fuoco = 0;
            else p.sano = std::max(0.0, p.sano - 0.06), esplode_fra = a.caso->uniforme(0.4, 4.5);
            if (art.c_e) art.colpi = std::max(0, art.colpi - (tutto ? art.colpi : 2));
            break;
        }
    }
}

}  // namespace kots
