#include "suono/sintesi.hpp"

#include <list>

#include "nucleo/casuale.hpp"
#include "voci.hpp"

namespace kots {

namespace {

// Un colpo che suona: la ricetta, campione per campione
class ColpoVivo {
public:
    Famiglia di = Famiglia::danni;
    ColpoVivo(const Impulso& i, float p, long da, const Banca* banca) : da_(da), r_(ricetta(i)), im(impasto(i, banca)), p_(p), caso_{static_cast<std::uint32_t>(i.seme * 2654435761u >> 7) | 1u} {
        fine_ = im.vecchia > 0 ? static_cast<long>(r_.totale() * SR) + 64 : 0;
        for (std::size_t k = 0; k < im.strati.size(); ++k)
            if (auto& s = im.strati[k]; s.presa) s.passo *= s.presa->passo, kq_[k] = polo(std::min(20000.0f, s.cupo)), dove_[k] = -static_cast<double>(s.tardi * SR * s.passo), fine_ = std::max(fine_, static_cast<long>(s.tardi * SR + static_cast<float>(s.presa->x.size()) / s.passo) + 2);
        Casuale c(i.seme ^ 0x5eedu);
        float t = 0, a = 1;
        for (int k = 0; k < r_.grani && k < 32; ++k) t += r_.ogni * static_cast<float>(-std::log(std::max(0.03, c.uniforme()))), a *= r_.calano, grani_.push_back({static_cast<long>(t * SR), a * static_cast<float>(c.uniforme(0.45, 1.0)), static_cast<float>(c.uniforme(0.85, 1.25))});
        for (std::size_t m = 0; m < 6; ++m)
            if (r_.modi[m].a != 0 && r_.modi[m].f < 0.4f * SR) accorda(m, 1), im_[m] = 0, re_[m] = 0;
        batti(1);
        kb_ = polo(r_.basso), ka_ = polo(r_.alto), kc_ = polo(r_.coda_alto), pari_ = 0.5f * Passa2::pari(ka_), pari_coda_ = 0.5f * Passa2::pari(kc_);
        const float larga = 1 - r_.basso / (r_.basso + r_.alto);
        pari_ /= std::sqrt(std::max(0.1f, larga));
        ks_ = std::exp(-1 / (r_.scende * SR)), kd_ = std::exp(-1 / (r_.coda_dura * SR));
        canale_.mira(i.via);
    }
    long da() const { return da_; }
    bool finito() const { return n_ >= fine_; }
    float peso() const { return p_; }
    void suona(float* s, float* d, long adesso, int n) {
        std::array<float, BLOCCO> x{};
        const float vicino = 1 / (r_.durata * SR), sale = 1 / std::max(1.0f, r_.sale * SR);
        for (int i = static_cast<int>(std::max(0L, da_ - adesso)); i < n; ++i, ++n_) {
            while (prossimo_ < grani_.size() && n_ >= grani_[prossimo_].n) {
                for (std::size_t m = 0; m < 6; ++m)
                    if (attivo_[m]) accorda(m, grani_[prossimo_].f);
                batti(grani_[prossimo_].a), ++prossimo_;
            }
            float ripresa = 0, y = 0;
            for (std::size_t k = 0; k < im.strati.size() && im.strati[k].presa; ++k) {
                const auto& q = im.strati[k];
                ripresa += q.forte * filtro_[k](leggi(q.presa->x, dove_[k]), kq_[k]), dove_[k] += static_cast<double>(q.passo);
            }
            if (im.vecchia <= 0) { x[static_cast<std::size_t>(i)] = p_ * ripresa; continue; }
            const float t = static_cast<float>(n_) * vicino;
            if (r_.onda != 0) {
                if (r_.a_n) y += t < 1 ? r_.onda * (1 - 2 * t) : 0.0f;
                else if (t < 7) y += r_.onda * (1 - t) * std::exp(-1.15f * t);          // Friedlander
            }
            for (std::size_t m = 0; m < 6; ++m) {
                if (!attivo_[m]) continue;
                const float a = re_[m] * c_[m] - im_[m] * s_[m];
                im_[m] = re_[m] * s_[m] + im_[m] * c_[m], re_[m] = a, y += im_[m];
            }
            const float q = caso_();
            if (r_.soffio != 0) {
                sale_ = std::min(1.0f, sale_ + sale), scende_ *= sale_ >= 1 ? ks_ : 1.0f;
                const float alto = q - basso_(q, kb_);
                y += r_.soffio * sale_ * scende_ * pari_ * alto_(alto, ka_);
            }
            if (r_.coda != 0) coda_su_ = std::min(1.0f, coda_su_ + 1 / (0.02f * SR)), coda_giu_ *= kd_, y += r_.coda * coda_su_ * coda_giu_ * pari_coda_ * coda_(caso_(), kc_);
            x[static_cast<std::size_t>(i)] = p_ * (im.vecchia * y + ripresa);
        }
        canale_.passa(x.data(), s, d, n);
    }

private:
    static float leggi(const std::vector<float>& x, double q) {      // fra un campione e l'altro, la cubica di Hermite
        if (q < 0) return 0;
        const std::size_t i = static_cast<std::size_t>(q);
        if (i + 2 >= x.size()) return 0;
        const float t = static_cast<float>(q - static_cast<double>(i)), a = i ? x[i - 1] : 0.0f, b = x[i], c = x[i + 1], d = x[i + 2];
        return b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
    }
    void accorda(std::size_t m, float k) {
        const float g = std::exp(-1 / (r_.modi[m].dura * SR)), w = DUEPI * std::min(0.45f * SR, r_.modi[m].f * k) / SR;
        c_[m] = g * std::cos(w), s_[m] = g * std::sin(w), attivo_[m] = true;
    }
    void batti(float a) {
        for (std::size_t m = 0; m < 6; ++m) re_[m] += r_.modi[m].a * a;
        if (r_.soffio != 0) scende_ = std::min(1.3f, scende_ * 0.4f + a);
    }
    struct Grano { long n; float a, f; };
    long da_, n_ = 0, fine_ = 0;
    Ricetta r_;
    Impasto im;
    std::array<double, STRATI> dove_{};
    std::array<float, STRATI> kq_{};
    std::array<Passa, STRATI> filtro_{};
    float p_;
    Rumore caso_;
    std::vector<Grano> grani_;
    std::size_t prossimo_ = 0;
    std::array<float, 6> re_{}, im_{}, c_{}, s_{};
    std::array<bool, 6> attivo_{};
    float sale_ = 0, scende_ = 0, coda_su_ = 0, coda_giu_ = 1, kb_ = 0, ka_ = 0, kc_ = 0, pari_ = 1, pari_coda_ = 1, ks_ = 0, kd_ = 0;
    Passa basso_;
    Passa2 alto_, coda_;
    Canale canale_;
};

// L'ultimo guardiano: vede avanti di due millesimi e abbassa in tempo, così niente si taglia
class Limite {
public:
    void passa(float& s, float& d) {
        linea_[w_] = {s, d};
        const float serve = std::min(1.0f, 0.89f / std::max(1e-6f, std::max(std::abs(s), std::abs(d))));
        if (serve < meta_) meta_ = serve, passo_ = std::max(passo_, (ora_ - serve) / static_cast<float>(AVANTI)), tieni_ = AVANTI + 8;
        if (tieni_ > 0) --tieni_;
        else meta_ = std::min(1.0f, meta_ + (1 - meta_) / (0.09f * SR)), passo_ = 0;
        ora_ = ora_ > meta_ ? std::max(meta_, ora_ - passo_) : std::min(meta_, ora_ + (1.0001f - ora_) / (0.09f * SR));
        w_ = (w_ + 1) % AVANTI;
        s = linea_[w_][0] * ora_, d = linea_[w_][1] * ora_;
        for (float* x : {&s, &d}) *x = std::clamp(*x, -0.98f, 0.98f);
    }

private:
    static constexpr std::size_t AVANTI = 96;
    std::array<std::array<float, 2>, AVANTI> linea_{};
    std::size_t w_ = 0;
    float ora_ = 1, meta_ = 1, passo_ = 0;
    int tieni_ = 0;
};

constexpr double MARGINE = 0.025;            // s: quanto la scheda audio sta dietro al gioco
constexpr float DI_CASA = 11.0f;             // Pa: il rumore in cabina a tutto motore, attorno a cui è tarato l'orecchio [S]
constexpr std::size_t INSIEME = 72;          // colpi che suonano nello stesso momento

}  // namespace

struct Sintesi::Dentro {
    long ora = 0;                  // campioni resi finora
    double sfasa = 0;              // tempo della scheda meno tempo del gioco
    bool avviato = false;
    std::list<MotoreVivo> motori;
    std::list<FiloVivo> fili;
    std::list<SoffioVivo> soffi;
    std::vector<Impulso> attesi;
    std::vector<double> quando;
    std::list<ColpoVivo> colpi;
    float sordo = 0, fischia = 0, sordo_v = 0, fischia_v = 0, energia = DI_CASA * DI_CASA, volume = 1, fase = 0;
    std::array<Passa2, 2> timpano{};
    std::array<float, 2 * BLOCCO> resto{};
    int avanza = 0;                // campioni già pronti del blocco
    Limite limite;
    std::atomic<std::size_t> voci{0};

    double ultimo = 0;             // il tempo dell'ultimo quadro
    void prendi(const QuadroSonoro& q, double ritmo) {
        // al rallentatore un sessantesimo di gioco dura di più: lo scarto è previsto, e nessuno lo rincorre
        if (const double passo = q.t - ultimo; avviato && passo > 0 && passo < 0.1 && ritmo > 0) sfasa += passo * (1 / ritmo - 1);
        ultimo = q.t;
        const double t = static_cast<double>(ora) / CAMPIONI, scarto = t - q.t - sfasa;
        if (!avviato || std::abs(scarto) > 0.12) {      // si è ricominciato, o si è passati al rapporto: ciò che era in coda resta dov'era
            for (auto& w : quando) w -= t - q.t - sfasa;
            sfasa = t - q.t, avviato = true;
        }
        else sfasa += 0.1 * scarto;
        auto aggiorna = [](auto& vivi, const auto& voci_, auto uguale) {
            for (auto& v : vivi) v.tace();
            for (const auto& n : voci_) {
                auto i = std::find_if(vivi.begin(), vivi.end(), [&](const auto& v) { return uguale(v, n); });
                if (i == vivi.end()) vivi.emplace_back(n);
                else i->mira(n);
            }
            vivi.remove_if([](const auto& v) { return v.finito(); });
        };
        aggiorna(motori, q.motori, [](const MotoreVivo& v, const VoceMotore& n) { return v.chi() == n.chi; });
        aggiorna(fili, q.fili, [](const FiloVivo& v, const VoceFilo& n) { return v.chi() == n.chi; });
        aggiorna(soffi, q.soffi, [](const SoffioVivo& v, const VoceSoffio& n) { return v.e(n); });
        for (const auto& i : q.impulsi) attesi.push_back(i), quando.push_back(i.t);
        sordo = q.sordo, fischia = q.fischia;
    }

    std::array<std::array<std::array<float, BLOCCO>, 2>, FAMIGLIE> parti_{};
    std::array<float, FAMIGLIE> di_{1, 1, 1, 1, 1, 1, 1, 1};
    const Banca* banca = nullptr;
    void blocco(bool nudo, float vol, const std::array<float, FAMIGLIE>& vol_di) {
        std::array<float, BLOCCO> s{}, d{};
        for (std::size_t i = 0; i < attesi.size();) {
            const long da = std::lround((quando[i] + sfasa + (nudo ? 0.0 : MARGINE)) * CAMPIONI);
            if (da >= ora + BLOCCO) {
                ++i;
                continue;
            }
            // L'orecchio comprime le botte: quanto, dipende dal rumore in cui arrivano
            const float casa = std::clamp(2 * std::sqrt(energia), 0.5f, 20.0f), p = attesi[i].p;
            const float sente = nudo || p <= casa ? p : casa * std::pow(p / casa, 0.45f);
            if (colpi.size() >= INSIEME) {
                auto poco = std::min_element(colpi.begin(), colpi.end(), [](const ColpoVivo& a, const ColpoVivo& b) { return a.peso() < b.peso(); });
                if (poco->peso() < sente) colpi.erase(poco);
            }
            if (colpi.size() < INSIEME) colpi.emplace_back(attesi[i], sente, std::max(da, ora), banca).di = famiglia(attesi[i].specie);
            attesi[i] = attesi.back(), attesi.pop_back(), quando[i] = quando.back(), quando.pop_back();
        }
        for (auto& f : parti_) f[0].fill(0), f[1].fill(0);
        auto parte = [&](Famiglia f, int o) { return parti_[static_cast<std::size_t>(f)][static_cast<std::size_t>(o)].data(); };
        for (auto& v : motori) v.suona(parte(Famiglia::motori, 0), parte(Famiglia::motori, 1), BLOCCO);
        for (auto& v : fili) v.suona(parte(Famiglia::vento, 0), parte(Famiglia::vento, 1), BLOCCO);
        for (auto& v : soffi) v.suona(parte(v.di(), 0), parte(v.di(), 1), BLOCCO);
        for (auto& v : colpi) v.suona(parte(v.di, 0), parte(v.di, 1), ora, BLOCCO);
        for (const auto& f : parti_) for (std::size_t i = 0; i < BLOCCO; ++i) s[i] += f[0][i], d[i] += f[1][i];      // il rumore vero: a questo l'orecchio si abitua
        colpi.remove_if([](const ColpoVivo& v) { return v.finito(); });
        voci = motori.size() + fili.size() + soffi.size() + colpi.size();
        ora += BLOCCO;
        if (nudo) {
            for (std::size_t i = 0; i < BLOCCO; ++i) resto[2 * i] = s[i], resto[2 * i + 1] = d[i];
            return;
        }
        float e = 0;
        for (std::size_t i = 0; i < BLOCCO; ++i) e += 0.5f * (s[i] * s[i] + d[i] * d[i]);
        e /= BLOCCO;
        energia += (e - energia) * (1 - std::exp(-BLOCCO / (SR * (e > energia ? 0.35f : 0.65f))));   // si abitua in fretta al forte, piano al silenzio
        const float casa = std::sqrt(energia + 0.05f * 0.05f), g = 0.105f / DI_CASA * std::pow(DI_CASA / casa, 0.6f);
        sordo_v += 0.01f * (sordo - sordo_v), fischia_v += 0.01f * (fischia - fischia_v);
        const float k = sordo_v < 0.01f ? 1.0f : polo(17000 * std::pow(0.022f, sordo_v)), vol0 = volume;
        volume += 0.05f * (vol - volume);
        s.fill(0), d.fill(0);
        for (std::size_t f = 0; f < FAMIGLIE; ++f) {      // quello che esce: ogni famiglia col suo volume, senza scatti
            const float da_ = di_[f], passo = 0.05f * (vol_di[f] - da_) / BLOCCO;
            for (std::size_t i = 0; i < BLOCCO; ++i) { const float q = da_ + passo * static_cast<float>(i); s[i] += q * parti_[f][0][i], d[i] += q * parti_[f][1][i]; }
            di_[f] += 0.05f * (vol_di[f] - da_);
        }
        for (std::size_t i = 0; i < BLOCCO; ++i) {
            fase = std::fmod(fase + DUEPI * 3950 / SR, DUEPI);
            const float zu = 0.018f * fischia_v * std::sin(fase), v = vol0 + (volume - vol0) * static_cast<float>(i) / BLOCCO, gi = g * (1 - 0.55f * sordo_v);
            float a = gi * timpano[0](s[i], k) + zu, b = gi * timpano[1](d[i], k) + zu;
            limite.passa(a, b);
            resto[2 * i] = v * a, resto[2 * i + 1] = v * b;
        }
    }
};

Sintesi::Sintesi() : d_(std::make_unique<Dentro>()) {
    d_->banca = banca_.get();
    MotoreVivo::taratura(VoceMotore::Specie::rotativo, 9), MotoreVivo::taratura(VoceMotore::Specie::linea, 6), MotoreVivo::taratura(VoceMotore::Specie::linea, 8), MotoreVivo::taratura(VoceMotore::Specie::camion, 4);
}
Sintesi::~Sintesi() = default;

void Sintesi::ricevi(QuadroSonoro q) {
    const std::lock_guard blocco(porta_);
    if (arrivati_.size() < 240) arrivati_.push_back(std::move(q));   // nessuno ascolta: non si accumula
}

void Sintesi::suona(float* sd, int n) {
    std::vector<QuadroSonoro> nuovi;
    {
        const std::lock_guard blocco(porta_);
        nuovi.swap(arrivati_);
    }
    for (const auto& q : nuovi) d_->prendi(q, ritmo_);
    std::array<float, FAMIGLIE> di{};
    for (std::size_t i = 0; i < FAMIGLIE; ++i) di[i] = famiglie_[i];
    for (int i = 0; i < n; ++i) {
        if (d_->avanza == 0) d_->blocco(nudo_, volume_, di), d_->avanza = BLOCCO;
        const std::size_t k = static_cast<std::size_t>(BLOCCO - d_->avanza--);
        sd[2 * i] = d_->resto[2 * k], sd[2 * i + 1] = d_->resto[2 * k + 1];
    }
}

std::size_t Sintesi::voci() const { return d_->voci; }

}  // namespace kots
