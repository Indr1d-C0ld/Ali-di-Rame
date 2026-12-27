#include "voci.hpp"

#include <map>

namespace kots {

namespace {
constexpr double CICLO = 4 * std::numbers::pi;   // quattro tempi: due giri
// In che ordine scoppiano [F]: il rotativo uno sì e uno no; sei in linea 1-5-3-6-2-4 [S]; quattro 1-3-4-2
std::size_t tocca_a(int n, std::size_t k) {
    static constexpr std::array<std::size_t, 6> SEI{0, 4, 2, 5, 1, 3};
    static constexpr std::array<std::size_t, 4> QUATTRO{0, 2, 3, 1};
    if (n == 6) return SEI[k];
    if (n == 4) return QUATTRO[k];
    return (2 * k) % static_cast<std::size_t>(n);
}
}  // namespace

// --- il motore ---

MotoreVivo::MotoreVivo(const VoceMotore& v) : ora_(v), meta_(v), caso_{0x2545f491u + 65537u * static_cast<std::uint32_t>(v.chi + 1)} {
    ora_.scarico = ora_.scia = 0, ora_.elica.fill(0);
    const bool rot = v.specie == VoceMotore::Specie::rotativo;
    for (std::size_t i = 0; i < 12; ++i) scarto_[i] = (rot ? 0.030f : 0.018f) * caso_(), tempra_[i] = 1 + (rot ? 0.10f : 0.06f) * caso_();
    // Il rotativo scoppia nella capotta aperta sotto: poca risonanza, larga. Il sei cilindri in un tronchetto; il camion ha la marmitta [S]
    if (rot) risuona_[0].metti(175, 1.6f), risuona_[1].metti(410, 2.0f), risuona_[2].metti(980, 1.8f), peso_ = {0.9f, 0.7f, 0.35f};
    else if (v.specie == VoceMotore::Specie::linea) risuona_[0].metti(215, 2.6f), risuona_[1].metti(620, 3.0f), risuona_[2].metti(1350, 2.4f), peso_ = {1.0f, 0.75f, 0.3f};
    else risuona_[0].metti(95, 2.0f), risuona_[1].metti(240, 2.0f), risuona_[2].metti(520, 2.0f), peso_ = {1.0f, 0.5f, 0.2f};
    valvole_.metti(rot ? 3100 : 2500, 1.1f), pale_.metti(720, 0.9f), stride_.metti(2350, 9);
    static constexpr std::array<float, 5> F{760, 1830, 3240, 5200, 6900}, D{0.013f, 0.009f, 0.006f, 0.004f, 0.003f};
    for (std::size_t i = 0; i < 5; ++i) ferro_[i].metti(F[i], D[i]);
    canale_.mira(v.via);
}

float MotoreVivo::taratura(VoceMotore::Specie s, int cilindri) {   // quanto vale il suo scarico, efficace, ai giri nominali: si misura una volta
    static std::mutex porta;
    static std::map<std::pair<int, int>, float> gia;
    const std::lock_guard blocco(porta);
    const auto k = std::pair{static_cast<int>(s), cilindri};
    if (const auto i = gia.find(k); i != gia.end()) return i->second;
    VoceMotore v;
    v.specie = s, v.cilindri = cilindri, v.nominali = v.giri = s == VoceMotore::Specie::linea ? 146.6f : 126.0f, v.forza = 1, v.scarico = 1, v.canna.fill(1);
    MotoreVivo m(v);
    m.ora_.scarico = 1;
    std::array<float, BLOCCO> x{};
    double e = 0;
    int n = 0;
    for (int b = 0; b < 1200; ++b) {
        m.mono(x.data(), BLOCCO);
        if (b > 200)
            for (float q : x) e += static_cast<double>(q * q), ++n;
    }
    return gia[k] = static_cast<float>(1 / std::sqrt(e / n));
}

void MotoreVivo::scoppia(std::size_t k) {
    const std::size_t c = tocca_a(ora_.cilindri, k);
    const float vigore = ora_.canna[c] * tempra_[c], giro = ora_.giri / ora_.nominali;
    clic_ += 0.6f + 0.5f * caso_.zero_uno();
    float a = 0;
    if (ora_.forza > 0.02f && vigore > 0.1f) {
        const float salta = 0.95f * ora_.mancanza + (ora_.forza < 0.35f ? 0.10f * (1 - ora_.forza / 0.35f) : 0.0f) + 0.25f * std::max(0.0f, 0.75f - vigore);
        if (caso_.zero_uno() < salta) incombusto_ = std::min(1.5f, incombusto_ + 0.5f);   // colpo mancato: la miscela resta nello scarico
        else a = std::pow(ora_.forza, 0.75f) * vigore * (1 + (ora_.specie == VoceMotore::Specie::rotativo ? 0.13f : 0.06f) * caso_());
        if (a > 0 && incombusto_ > 0.4f && caso_.zero_uno() < 0.4f) a *= 1 + 1.6f * incombusto_, incombusto_ = 0;   // e il colpo dopo la accende: lo sparo in marmitta
        if (ora_.detona > 0.05f && caso_.zero_uno() < 0.5f * ora_.detona) ferro_[3].re += 1.1f * ora_.detona, ferro_[4].re += 0.8f * ora_.detona;
    } else incombusto_ = 0;
    if (a <= 0) a = 0.06f * giro * giro;     // pompa soltanto aria
    su_ += a, giu_ += a;
}

void MotoreVivo::mono(float* x, int n) {
    const float dt = static_cast<float>(n), kp = 1 - std::exp(-dt / (SR * 0.02f));
    auto verso = [kp](float& a, float b) { a += kp * (b - a); };
    const float w0 = ora_.giri, s0 = ora_.scarico;
    verso(ora_.giri, meta_.giri), verso(ora_.forza, meta_.forza), verso(ora_.scarico, meta_.scarico), verso(ora_.scia, meta_.scia);
    verso(ora_.batte, meta_.batte), verso(ora_.stride, meta_.stride), verso(ora_.denti, meta_.denti);
    ora_.mancanza = meta_.mancanza, ora_.detona = meta_.detona, ora_.biella = meta_.biella, ora_.riduzione = meta_.riduzione, ora_.canna = meta_.canna;
    for (std::size_t h = 0; h < 16; ++h) verso(ora_.elica[h], meta_.elica[h]);
    const bool rot = ora_.specie == VoceMotore::Specie::rotativo, camion = ora_.specie == VoceMotore::Specie::camion;
    const double passo = CICLO / ora_.cilindri;
    const float lena = std::sqrt(ora_.nominali / std::max(20.0f, ora_.giri));   // lo scarico dura un angolo, non un tempo
    k_su_ = std::exp(-1 / (0.00045f * SR)), k_giu_ = std::exp(-1 / (0.0026f * lena * SR));
    const float k_basso = polo(22), k_marmitta = polo(420), k_scia = polo(330), pari_scia = Passa2::pari(k_scia), kc = std::exp(-1 / (0.0011f * SR));
    float w = w0, sc = s0;
    const float dw = (ora_.giri - w0) / dt, ds = (ora_.scarico - s0) / dt;
    for (int i = 0; i < n; ++i) {
        w += dw, sc += ds, fase_ += static_cast<double>(w) / CAMPIONI;
        while (fase_ >= passo * static_cast<double>(prossimo_) + static_cast<double>(scarto_[prossimo_]) + 0.05) {
            scoppia(prossimo_);
            if (++prossimo_ == static_cast<std::size_t>(ora_.cilindri)) prossimo_ = 0, fase_ -= CICLO;
        }
        su_ *= k_su_, giu_ *= k_giu_, clic_ *= kc;
        const float r = caso_(), getto = giu_ - su_ + 0.42f * r * giu_;
        float scarica = 0.45f * getto;
        for (std::size_t q = 0; q < 3; ++q) scarica += peso_[q] * risuona_[q](getto);
        scarica -= filo_basso_(scarica, k_basso);
        if (camion) scarica = marmitta_(scarica, k_marmitta);
        // l'albero: il coseno e le sue armoniche, una dall'altra
        const float al = static_cast<float>(fase_), c1 = std::cos(al);
        fase_elica_ = ora_.riduzione == 1 ? fase_ : std::fmod(fase_elica_ + static_cast<double>(w * ora_.riduzione) / CAMPIONI, CICLO);
        const float be = static_cast<float>(fase_elica_), e1 = std::cos(be), due = 2 * e1;
        float a = 1, b = e1, elica = ora_.elica[0] * b;
        for (std::size_t h = 1; h < 16; ++h) {
            const float q = due * b - a;
            a = b, b = q, elica += ora_.elica[h] * q;
        }
        const bool dispari = fase_ < 0.5 * CICLO;
        if (dispari != giro_dispari_) {       // un giro: la bronzina larga batte
            giro_dispari_ = dispari;
            const float t = ora_.batte * (0.35f + 0.9f * caso_.zero_uno()) * (dispari ? 1.0f : 0.55f);
            ferro_[0].re += 1.7f * t, ferro_[1].re += 1.2f * t * caso_.zero_uno() * 1.6f, ferro_[2].re += 0.9f * t * caso_.zero_uno();
            if (ora_.biella) ferro_[0].re += 2.4f, ferro_[1].re += 3.0f * caso_.zero_uno(), ferro_[2].re += 2.0f;   // il moncone di biella che mulina nel carter
        }
        float ferro = 0;
        for (auto& f : ferro_) ferro += f.passo();
        const float mec = valvole_(r) * valvole_.pari * clic_ * (rot ? 0.10f : camion ? 0.05f : 0.07f) + (rot ? 0.045f * pale_(r) * pale_.pari * (1 + 0.6f * std::cos(9 * al)) : 0.0f) * std::min(1.5f, w / ora_.nominali);
        const float grida = ora_.stride > 0.01f ? stride_(r) * stride_.pari * ora_.stride * (1 + 0.7f * c1) * 1.4f : 0.0f;
        // il riduttore: ventuno denti sull'albero, un canto che sale coi giri e trema col passare del dente rovinato
        float denti = 0;
        if (ora_.denti > 0.005f) {
            fase_denti_ = std::fmod(fase_denti_ + static_cast<double>(w) * 21 / CAMPIONI, CICLO);
            const float d = static_cast<float>(fase_denti_), guasto = std::max(0.0f, ora_.denti - 0.55f);
            denti = ora_.denti * (std::sin(d) + 0.5f * std::sin(2 * d + 0.6f) + 0.25f * std::sin(3 * d)) * (0.55f + 0.15f * c1 + guasto * std::max(0.0f, e1)) * 0.30f + guasto * 0.6f * r * std::max(0.0f, c1);
        }
        const float batte2 = 0.5f + 0.5f * std::cos(static_cast<float>(ora_.pale) * be), pala = batte2 * batte2 * batte2;
        x[i] = sc * (scarica * tara_ + mec + ferro + grida + denti) + 1.4142f * elica + ora_.scia * scia_(caso_(), k_scia) * pari_scia * (0.35f + 1.35f * pala);
    }
}

void MotoreVivo::suona(float* s, float* d, int n) {
    if (tara_ == 1) tara_ = taratura(ora_.specie, ora_.cilindri);
    std::array<float, BLOCCO> x{};
    mono(x.data(), n), canale_.mira(meta_.via), canale_.passa(x.data(), s, d, n);
}

// --- il filo ---

void FiloVivo::suona(float* s, float* d, int n) {
    const float kp = 1 - std::exp(-static_cast<float>(n) / (SR * 0.03f)), s0 = ora_.p[0], d0 = ora_.p[1];
    ora_.f += kp * (meta_.f - ora_.f), ora_.banda += kp * (meta_.banda - ora_.banda);
    for (std::size_t o = 0; o < 2; ++o) ora_.p[o] += kp * (meta_.p[o] - ora_.p[o]);
    const float f = ora_.f * (1 + 0.006f * trema_.muovi(caso_, 2.5f));
    if (f > 0.45f * SR || f < 20) return;
    const float r = std::exp(-0.5f * DUEPI * ora_.banda / SR), w = DUEPI * f / SR, c = 2 * r * std::cos(w), r2 = r * r;
    const float g = std::sqrt(3 * (1 - r2) * (1 - 2 * r2 * std::cos(2 * w) + r2 * r2) / (1 + r2));   // rende il valore efficace 1
    float gs = s0, gd = d0;
    const float ds = (ora_.p[0] - s0) / static_cast<float>(n), dd = (ora_.p[1] - d0) / static_cast<float>(n);
    for (int i = 0; i < n; ++i) {
        const float y = g * caso_() + c * y1_ - r2 * y2_;
        y2_ = y1_, y1_ = y, s[i] += (gs += ds) * y, d[i] += (gd += dd) * y;
    }
}

// --- i soffi ---

void SoffioVivo::suona(float* s, float* d, int n) {
    const float kp = 1 - std::exp(-static_cast<float>(n) / (SR * 0.04f)), p0 = ora_.p;
    ora_.p += kp * (meta_.p - ora_.p), ora_.f += kp * (meta_.f - ora_.f), ora_.ritmo += kp * (meta_.ritmo - ora_.ritmo);
    const float dp = (ora_.p - p0) / static_cast<float>(n), f = std::max(15.0f, ora_.f), kb = polo(f), pari = Passa2::pari(kb), ritmo = ora_.ritmo;
    float p = p0;
    std::array<float, BLOCCO> x{};
    if (meta_.timbro == Timbro::vento) {     // due orecchie, due venti diversi
        banda_[0].metti(5.5f * f, 0.9f), banda_[1].metti(5.5f * f, 0.9f);
        const float onda = std::max(0.25f, 1 + 0.30f * l1_.muovi(caso_, 1.3f) + 0.18f * l2_.muovi(caso_, 9)), gs = meta_.via.passa[0], gd = meta_.via.passa[1];
        for (std::size_t o = 0; o < 2; ++o) ora_.via.passa[o] += kp * ((o ? gd : gs) - ora_.via.passa[o]);
        for (int i = 0; i < n; ++i) {
            p += dp;
            const float a = caso_(), b = caso_();
            s[i] += p * onda * ora_.via.passa[0] * (0.95f * pari * basso_[0](a, kb) + 0.22f * banda_[0].pari * banda_[0](a));
            d[i] += p * onda * ora_.via.passa[1] * (0.95f * pari * basso_[1](b, kb) + 0.22f * banda_[1].pari * banda_[1](b));
        }
        return;
    }
    static const float k1200 = polo(1200), k1500 = polo(1500), k1900 = polo(1900), k2200 = polo(2200), k2500 = polo(2500);
    switch (meta_.timbro) {
        case Timbro::fuoco: {
            const float onda = std::max(0.2f, 1 + 0.45f * l1_.muovi(caso_, 6)), k = std::exp(-1 / (0.0016f * SR));
            for (int i = 0; i < n; ++i) {
                if (caso_.zero_uno() < ritmo / SR) botta_ += std::min(7.0f, 0.7f / std::sqrt(0.01f + caso_.zero_uno()));   // qualche schiocco grosso, tanti piccoli
                const float r = caso_();
                botta_ *= k, x[static_cast<std::size_t>(i)] = 0.85f * pari * onda * basso_[0](r, kb) + 0.8f * botta_ * (r - alto_(r, k1500));
            }
            break;
        }
        case Timbro::fischio:
            banda_[0].metti(f, 11), banda_[1].metti(1.83f * f, 7), l1_.muovi(caso_, 5);
            for (int i = 0; i < n; ++i) {
                const float r = caso_();
                x[static_cast<std::size_t>(i)] = (0.8f + 0.12f * l1_.x) * banda_[0].pari * banda_[0](r) + 0.35f * banda_[1].pari * banda_[1](r) + 0.35f * (r - alto_(r, k2500));
            }
            break;
        case Timbro::vapore: {
            const float onda = std::max(0.3f, 1 + 0.35f * l1_.muovi(caso_, 14));
            for (int i = 0; i < n; ++i) {
                const float r = caso_();
                x[static_cast<std::size_t>(i)] = 1.9f * onda * (r - alto_(r, k1900));
            }
            break;
        }
        case Timbro::sbatte: {               // il lembo di tela: schiocca a ogni frustata, mai due uguali
            const float k = std::exp(-ritmo * 4.5f / SR);
            for (int i = 0; i < n; ++i) {
                if ((fase_ += ritmo * passo_ / SR) >= 1) fase_ -= 1, passo_ = 1 + 0.45f * caso_(), botta_ += 0.7f + 0.9f * caso_.zero_uno();
                const float r = caso_();
                botta_ *= k, x[static_cast<std::size_t>(i)] = 1.6f * botta_ * (pari * basso_[0](r, kb) + 0.5f * (r - alto_(r, k2200)));
            }
            break;
        }
        case Timbro::tremito:                // l'ala che sbatte sul longherone: un tonfo a ogni mezza corsa, e il legno che risponde
            banda_[0].metti(f, 3);
            for (int i = 0; i < n; ++i) {
                fase_ = std::fmod(fase_ + DUEPI * ritmo / SR, DUEPI);
                const float q = std::sin(fase_), t = q * q * q, r = caso_();
                x[static_cast<std::size_t>(i)] = 1.5f * t + 0.8f * t * t * banda_[0].pari * banda_[0](r);
            }
            break;
        case Timbro::rotola: {
            const float onda = std::max(0.15f, 1 + 0.6f * l1_.muovi(caso_, ritmo));
            for (int i = 0; i < n; ++i) x[static_cast<std::size_t>(i)] = onda * pari * basso_[0](caso_(), kb);
            break;
        }
        case Timbro::striscia: {
            const float onda = 0.45f + 0.7f * std::abs(l1_.muovi(caso_, ritmo));
            banda_[0].metti(f, 0.8f), banda_[1].metti(3.1f * f, 1.2f);
            for (int i = 0; i < n; ++i) {
                const float r = caso_();
                x[static_cast<std::size_t>(i)] = onda * (0.8f * banda_[0].pari * banda_[0](r) + 0.5f * banda_[1].pari * banda_[1](r));
            }
            break;
        }
        case Timbro::pioggia: {
            const float k = std::exp(-1 / (0.0009f * SR));
            for (int i = 0; i < n; ++i) {
                if (caso_.zero_uno() < ritmo / SR) botta_ += 0.6f + 2.0f * caso_.zero_uno() * caso_.zero_uno();
                const float r = caso_();
                botta_ *= k, x[static_cast<std::size_t>(i)] = 0.8f * (r - alto_(r, k1200)) + 1.2f * botta_ * pari * basso_[0](r, kb);
            }
            break;
        }
        case Timbro::fronte: {
            const float onda = std::max(0.1f, 1 + 0.5f * l1_.muovi(caso_, 0.35f));
            for (int i = 0; i < n; ++i) x[static_cast<std::size_t>(i)] = onda * pari * basso_[0](caso_(), kb);
            break;
        }
        case Timbro::matita: {
            banda_[0].metti(f, 1.3f);
            for (int i = 0; i < n; ++i) {
                fase_ = std::fmod(fase_ + 0.5f * DUEPI * ritmo / SR, 0.5f * DUEPI);
                x[static_cast<std::size_t>(i)] = std::sin(fase_) * banda_[0].pari * banda_[0](caso_());
            }
            break;
        }
        case Timbro::vento: break;
    }
    for (int i = 0; i < n; ++i) x[static_cast<std::size_t>(i)] *= p += dp;
    canale_.mira(meta_.via), canale_.passa(x.data(), s, d, n);
}

}  // namespace kots
