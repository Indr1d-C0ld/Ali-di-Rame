#pragma once
// Le voci che durano: motore con l'elica, filo nel vento, soffio.

#include "attrezzi.hpp"

namespace kots {

class MotoreVivo {
public:
    explicit MotoreVivo(const VoceMotore& v);
    void mira(const VoceMotore& v) { meta_ = v, vivo_ = true; }
    void tace() { meta_.scarico = meta_.scia = 0, meta_.elica.fill(0), vivo_ = false; }
    bool finito() const { return !vivo_ && ora_.scarico < 1e-4f && ora_.scia < 1e-4f; }
    int chi() const { return meta_.chi; }
    void suona(float* s, float* d, int n);
    static float taratura(VoceMotore::Specie s, int cilindri);

private:
    void mono(float* x, int n);
    void scoppia(std::size_t k);
    VoceMotore ora_, meta_;
    bool vivo_ = true;
    Rumore caso_;
    double fase_ = 0;              // angolo dell'albero, 0–4π
    double fase_elica_ = 0, fase_denti_ = 0;
    std::size_t prossimo_ = 0;
    std::array<float, 12> scarto_{}, tempra_{};   // ogni cilindro scoppia un po' prima o dopo, un po' più forte o più piano
    float su_ = 0, giu_ = 0, clic_ = 0, incombusto_ = 0, tara_ = 1, k_su_ = 0, k_giu_ = 0;
    std::array<Banda, 3> risuona_{};
    std::array<float, 3> peso_{};
    Banda valvole_, pale_, stride_;
    Passa filo_basso_, marmitta_;
    Passa2 scia_;
    struct Battito { float re = 0, im = 0, c = 1, s = 0; void metti(float f, float dura) { const float g = std::exp(-1 / (dura * SR)); c = g * std::cos(DUEPI * f / SR), s = g * std::sin(DUEPI * f / SR); } float passo() { const float r = re * c - im * s; im = re * s + im * c; return re = r, im; } };
    std::array<Battito, 5> ferro_{};         // tre modi per i colpi di bronzina, due per il battito in testa
    bool giro_dispari_ = false;
    Canale canale_;
};

class FiloVivo {
public:
    explicit FiloVivo(const VoceFilo& v) : ora_(v), meta_(v), caso_{0x1234567u + 7919u * static_cast<std::uint32_t>(v.chi)} { ora_.p = {0, 0}; }
    void mira(const VoceFilo& v) { meta_ = v, vivo_ = true; }
    void tace() { meta_.p = {0, 0}, vivo_ = false; }
    bool finito() const { return !vivo_ && ora_.p[0] + ora_.p[1] < 1e-5f; }
    int chi() const { return meta_.chi; }
    void suona(float* s, float* d, int n);

private:
    VoceFilo ora_, meta_;
    bool vivo_ = true;
    Rumore caso_;
    Lento trema_;
    float y1_ = 0, y2_ = 0;
};

class SoffioVivo {
public:
    explicit SoffioVivo(const VoceSoffio& v) : ora_(v), meta_(v), caso_{0x7654321u + 104729u * static_cast<std::uint32_t>(v.chi) + static_cast<std::uint32_t>(v.timbro)} { ora_.p = 0, ora_.via.passa = v.via.passa; }
    void mira(const VoceSoffio& v) { meta_ = v, vivo_ = true; }
    void tace() { meta_.p = 0, vivo_ = false; }
    bool finito() const { return !vivo_ && ora_.p < 1e-5f; }
    Famiglia di() const { return famiglia(meta_.timbro); }
    bool e(const VoceSoffio& v) const { return meta_.chi == v.chi && meta_.timbro == v.timbro; }
    void suona(float* s, float* d, int n);

private:
    VoceSoffio ora_, meta_;
    bool vivo_ = true;
    Rumore caso_;
    Lento l1_, l2_;
    std::array<Passa2, 2> basso_{};
    std::array<Banda, 3> banda_{};
    Passa alto_;
    float botta_ = 0, fase_ = 0, passo_ = 1;
    Canale canale_;
};

}  // namespace kots
