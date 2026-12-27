// Il moschetto di bordo: finite le cartucce, o rotta la mitragliatrice, l'osservatore continua con quello [F: fascicolo 30, 3 giugno e 22 agosto 1916]
#include <algorithm>
#include <cmath>

#include "nucleo/scena.hpp"
#include "nucleo/velivolo.hpp"

namespace kots {

namespace { std::size_t S(int i) { return static_cast<std::size_t>(i); } }

Moschetto* Velivolo::moschetto(int posto) {
    for (auto& f : moschetti) if (f.posto == posto) return &f;
    return nullptr;
}
const Moschetto* Velivolo::imbracciato(int posto) const {
    for (const auto& f : moschetti) if (f.posto == posto && f.presa > 0.02) return &f;
    return nullptr;
}

// La cartuccia è quella della mitragliatrice del reparto; la canna è più corta, e la palla parte un poco più piano
void Velivolo::porta_moschetti() {
    moschetti.clear();
    const bool noi = e_italiana(scheda_->nazione);
    for (const auto& m : armi) {
        if (!m.mobile) continue;
        Moschetto f;
        f.posto = m.posto, f.nostro = noi, f.caricatore = f.dentro = noi ? 6 : 5, f.colpi = noi ? 24 : 25;
        f.v0 = m.v0 * 0.95, f.massa = m.massa, f.calibro = m.calibro, f.k = m.k, f.sbanda = m.sbanda;      // [S]
        f.perno = m.perno, f.giro = m.giro, f.alzo = m.alzo;
        moschetti.push_back(f);
    }
}

void Velivolo::maneggia(Moschetto& f, double dt, Ambiente& a, std::vector<Colpo>& via) {
    Arma* m = nullptr;
    for (auto& r : armi) if (r.mobile && r.posto == f.posto) m = &r;
    const Pilota& chi = uomo(f.posto);
    const bool in_se_ = in_se(f.posto) && (f.posto != 1 || ritto > 0.85), braccia_ = std::min(chi.braccio[0] * chi.mano[0], chi.braccio[1] * chi.mano[1]) > 0.35;     // ci vogliono due mani
    const bool muta = !m || m->colpi <= 0 || m->rotta || (m->inceppata && m->storta > 0.85) || !parti[S(m->parte)].attiva;
    const bool vuole = in_se_ && braccia_ && f.colpi > 0 && (muta || f.voluto);
    if (vuole && f.presa <= 0) {
        f.presa = 1e-3, f.giro = m ? m->giro : f.giro, f.alzo = m ? m->alzo : f.alzo;
        if (a.cronaca) a.cronaca->scrivi(numero, std::string(nome_uomo(f.posto)) + (muta ? " non ha più la mitragliatrice: imbraccia il moschetto" : " lascia la mitragliatrice e imbraccia il moschetto"), Evento::Peso::nota);
    }
    f.presa = std::clamp(f.presa + (vuole ? dt / 1.5 : -dt / 0.8), 0.0, 1.0);
    if (f.presa <= 0) return;
    if (!in_se_) return;
    const double forza = std::max(0.15, chi.forza_braccia()), svelto = 3.0 * forza * chi.coscienza / (1 + 0.8 * std::max(0.0, std::abs(carico - 1) - 0.4)) * (1 - 0.25 * liscio(30, 55, velocita));      // pesa tre chili, non quattordici
    const V3 vuole_ = f.posto == 2 ? comandi.mira_poppa : comandi.mira, d = norma(vuole_) > 1e-6 ? unita(vuole_) : f.asse();
    const double giro = std::atan2(d.y, d.x), alzo = std::clamp(std::asin(std::clamp(d.z, -1.0, 1.0)), -0.62, 1.30);
    f.giro = std::remainder(f.giro + std::clamp(std::remainder(giro - f.giro, 2 * PI), -svelto * dt, svelto * dt), 2 * PI);
    f.alzo += std::clamp(alzo - f.alzo, -svelto * dt, svelto * dt);
    if (m && parti[S(m->parte)].attiva) {          // la mitragliatrice si spinge da una parte col gomito, e resta lì
        const double da = std::remainder(m->giro - f.giro, 2 * PI);
        if (std::abs(da) > 0.15) f.scansa = da > 0 ? 1 : -1;
        const double dove = std::remainder(f.giro + 1.55 * f.scansa - m->giro, 2 * PI);
        m->giro = std::remainder(m->giro + std::clamp(dove, -2.4 * dt, 2.4 * dt), 2 * PI), m->alzo += std::clamp(-0.10 - m->alzo, -0.9 * dt, 0.9 * dt), m->bocca = m->culla() + m->asse() * 0.72;
    }
    f.attesa = std::max(0.0, f.attesa - dt * std::min(1.0, forza + 0.1));
    if (f.mani > 0 && (f.mani -= dt * std::min(1.0, forza + 0.1)) <= 0) f.mani = 0, f.dentro = std::min(f.caricatore, f.colpi);
    if (f.mani <= 0 && f.dentro <= 0 && f.colpi > 0 && f.attesa <= 0) f.mani = Moschetto::RICARICA;
    f.coperta = false;
    if (!(f.posto == 2 ? comandi.fuoco_poppa : comandi.fuoco_dietro) || !f.pronto()) return;
    if ((f.coperta = copre(f.bocca(), f.asse(), 0.10, f.posto))) return;
    --f.colpi, --f.dentro, f.attesa = Moschetto::CICLO;
    Casuale& c = *a.caso;
    const double dis = 0.011 + 0.006 * std::min(2.0, std::abs(carico - 1)) + 0.004 * chi.dolore + 0.03 * std::max(0.0, 0.7 - forza);      // in piedi nel vento, senza appoggio [S]
    const V3 x = f.asse(), y{-std::sin(f.giro), std::cos(f.giro), 0}, z = vett(x, y);
    const V3 tiro = unita(x + y * ((c.uniforme() + c.uniforme() - 1) * dis * 2) + z * ((c.uniforme() + c.uniforme() - 1) * dis * 2));
    Colpo k;
    k.tipo = Munizione::ordinaria, k.p = in_mondo(f.bocca()), k.v = velocita_punto(f.bocca()) + q.ruota(tiro * f.v0);
    k.massa = f.massa, k.calibro = f.calibro, k.k = f.k, k.sbanda = f.sbanda, k.arma = Colpo::MOSCHETTO;
    via.push_back(k);
    ++tirati_col_moschetto;
    if (f.colpi <= 0 && a.cronaca) a.cronaca->scrivi(numero, std::string(nome_uomo(f.posto)) + " ha sparato l'ultima cartuccia del moschetto", Evento::Peso::nota);
}

}  // namespace kots
