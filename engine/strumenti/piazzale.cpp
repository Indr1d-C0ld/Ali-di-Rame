// Piazzale: prova al banco i mezzi di terra, i pezzi e gli uomini. Stampa numeri, non disegna
#include <cstdio>
#include <string>

#include "nucleo/scena.hpp"

using namespace kots;

static Mezzo leggi(const char* n, bool mun = false, std::uint64_t s = 3) { return Mezzo::costruisci(SchedaMezzo::carica(std::string(KOTS_DATI "/mezzi/") + n + ".toml"), s, mun); }

int main() {
    for (const char* n : {"fiat_18bl", "autocannone_75_27_ck", "cannone_8cm_m5_8"}) {
        const Mezzo m = leggi(n);
        std::printf("%s: %zu componenti, %.0f kg, raggio %.2f m, baricentro %.2f %.2f %.2f, %zu posti\n", m.scheda().nome.c_str(), m.pezzi.size(), m.massa(), m.raggio(), m.baricentro().x, m.baricentro().y, m.baricentro().z, m.posti.size());
    }
    {
        Scena z(4);
        const int k = z.metti_mezzo(leggi("fiat_18bl"), {0, 0, 0}, 0);
        z.equipaggia(k);
        auto& m = z.mezzi[0];
        m.velocita_voluta = 25 / 3.6, m.meta = {4000, 0, 0}, m.ha_meta = true;
        for (int s = 0; s <= 60; s += 6) {
            const auto a = assetto_di(m.q);
            std::printf("t %3d s: %5.1f km/h, marcia %d, %4.0f giri, gas %.2f, z %.3f, beccheggio %.2f°, rollio %.2f°, corsa %.3f %.3f\n", s, norma(m.vel) * 3.6, m.marcia, m.giri, m.gas, m.pos.z, a.beccheggio / GRADI, a.rollio / GRADI, m.ruote[0].corsa, m.ruote[2].corsa);
            z.avanza(6);
        }
        m.velocita_voluta = 0, m.ha_meta = false;
        const double x = m.pos.x;
        z.avanza(8);
        std::printf("fermata in %.1f m, fermo %d\n", m.pos.x - x, m.fermo);
        m.stacca(m.trova(Organo::ruota, 1, 0), {}, z.amb);
        z.avanza(3);
        const auto a = assetto_di(m.q);
        std::printf("senza la ruota anteriore sinistra: beccheggio %.1f°, rollio %.1f°\n", a.beccheggio / GRADI, a.rollio / GRADI);
    }
    for (const char* n : {"autocannone_75_27_ck", "cannone_8cm_m5_8"})
        for (int persi : {0, 2, 4}) {
            Scena z(4);
            const int k = z.metti_mezzo(leggi(n), {0, 0, 0}, 0);
            z.equipaggia(k);
            z.avanza(2);
            auto& m = z.mezzi[0];
            for (int i = 0; i < persi; ++i) z.uomini[static_cast<std::size_t>(z.uomini.size() - 1 - static_cast<std::size_t>(i))].cadi({});
            m.punta(unita(V3{-0.6, 0.6, 0.9}));
            double primo = -1, rmax = 0, tilt = 0;
            for (int i = 0; i < 60 * 480; ++i) {
                z.passo();
                V3 b, d;
                if (m.spara(z.amb, z.botti, b, d) && primo < 0) primo = z.t;
                rmax = std::max(rmax, m.art.rinculo), tilt = std::max(tilt, std::abs(assetto_di(m.q).rollio) + std::abs(assetto_di(m.q).beccheggio));
            }
            std::printf("%s, %d uomini in meno: %d colpi in un minuto (il primo a %.1f s), rinculo %.2f m, oscilla %.2f°, abili %.2f\n", m.scheda().sigla.c_str(), persi, m.art.sparati, primo, rmax, tilt / GRADI, m.art.abili);
        }
    {   // una raffica di mitragliatrice sul camion carico di uomini
        Scena z(9);
        const int k = z.metti_mezzo(leggi("fiat_18bl"), {0, 0, 0}, 0);
        z.equipaggia(k);
        Casuale c(5);
        for (int i = 0; i < 60; ++i) {
            const V3 a{c.uniforme(-3.2, 2.2), c.uniforme(-0.9, 0.9), c.uniforme(0.4, 2.4)}, da = a + V3{-60, 25, 45};
            Traccia t;
            t.c.p = da, t.c.v = unita(a - da) * 640, t.vita = 1, t.c.tipo = i % 5 ? Munizione::ordinaria : Munizione::tracciante;
            z.colpi.push_back(t);
            z.avanza(0.05);
        }
        z.avanza(20);
        int morti = 0, feriti = 0;
        for (const auto& u : z.uomini) morti += !u.corpo.vivo, feriti += u.corpo.vivo && !u.macchie.empty();
        std::printf("60 pallottole sul 18 BL: %zu uomini, %d morti, %d feriti, benzina %.0f kg, perdita %.3f kg/s, acqua %.1f l\n", z.uomini.size(), morti, feriti, z.mezzi[0].benzina, z.mezzi[0].perdita_benzina, z.mezzi[0].acqua);
        for (const auto& e : z.cronaca.eventi) std::printf("  %6.2f  %s\n", e.t, e.testo.c_str());
    }
    {   // una granata accanto e una sotto
        for (double d : {8.0, 3.0, 0.5}) {
            Scena z(9);
            z.metti_mezzo(leggi("fiat_18bl"), {0, 0, 0}, 0);
            z.avanza(1);
            z.granata({-1, 0.9 + d, 0.2}, 5.0);
            z.avanza(6);
            const auto& m = z.mezzi[0];
            int via = 0;
            for (const auto& p : m.pezzi) via += p.resto >= 0;
            const auto a = assetto_di(m.q);
            std::printf("granata da 149 a %.1f m: %d componenti staccati su %zu, %zu rottami, rollio %.0f°, fuoco %.2f, andare %d\n", d, via, m.pezzi.size(), m.resti.size(), a.rollio / GRADI, m.fuoco_massimo(), m.puo_andare());
        }
    }
}
