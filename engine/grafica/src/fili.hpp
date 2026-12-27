#pragma once
// Una squadra di fili sempre pronta: aprire un filo per ogni figura costava più che disegnarla. Chi chiama lavora anche lui e torna a lavoro finito.

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

namespace kots {

class Squadra {
public:
    static Squadra& comune() {
        static Squadra s;
        return s;
    }
    int fili() const { return static_cast<int>(f_.size()) + 1; }

    // per il cronometro: quanto tempo di processore passa chi chiama dentro i lavori divisi
    inline static double (*orologio)() = nullptr;
    inline static double diviso = 0;

    template <class F>
    void fai(int n, const F& f) {
        if (!orologio || dentro()) return fai_(n, f);
        const double t = orologio();
        fai_(n, f), diviso += orologio() - t;
    }

private:
    template <class F>
    void fai_(int n, const F& f) {   // f(0)…f(n−1), in ordine qualunque: ogni pezzo deve scrivere solo le sue righe
        if (n <= 1 || f_.empty() || dentro()) {
            for (int i = 0; i < n; ++i) f(i);
            return;
        }
        const std::lock_guard uno(turno_);   // un lavoro per volta
        {
            const std::lock_guard g(m_);
            cosa_ = &f, come_ = [](const void* c, int i) { (*static_cast<const F*>(c))(i); };
            quanti_ = n, prossimo_ = 0, dentro_quanti_ = 0, ++giro_;
        }
        if (n > 2) sveglia_.notify_all();
        else sveglia_.notify_one();
        dentro() = true;
        for (int i; (i = prossimo_.fetch_add(1)) < n;) f(i);
        dentro() = false;
        std::unique_lock g(m_);
        cosa_ = nullptr;   // chi si sveglia tardi non trova più niente
        finito_.wait(g, [&] { return dentro_quanti_ == 0; });
    }

    Squadra() {
        const int k = std::min(12, static_cast<int>(std::thread::hardware_concurrency()) / 2) - 1;
        for (int i = 0; i < k; ++i) f_.emplace_back([this](std::stop_token via) { lavora(via); });
    }
    ~Squadra() {
        for (auto& f : f_) f.request_stop();
        sveglia_.notify_all();
        f_.clear();
    }
    static bool& dentro() {
        static thread_local bool d = false;
        return d;
    }
    void lavora(std::stop_token via) {
        dentro() = true;
        unsigned visto = 0;
        std::unique_lock g(m_);
        while (sveglia_.wait(g, via, [&] { return cosa_ && giro_ != visto; })) {
            visto = giro_, ++dentro_quanti_;
            const void* const c = cosa_;
            void (*const come)(const void*, int) = come_;
            const int n = quanti_;
            g.unlock();
            for (int i; (i = prossimo_.fetch_add(1)) < n;) come(c, i);
            g.lock();
            if (--dentro_quanti_ == 0) finito_.notify_one();
        }
    }

    std::vector<std::jthread> f_;
    std::mutex turno_, m_;
    std::condition_variable_any sveglia_;
    std::condition_variable finito_;
    const void* cosa_ = nullptr;
    void (*come_)(const void*, int) = nullptr;
    std::atomic<int> prossimo_{0};
    int quanti_ = 0, dentro_quanti_ = 0;
    unsigned giro_ = 0;
};

template <class F>
void a_fette(int n, int almeno, const F& f) {   // f(da, a) su fette di circa `almeno`: tante e piccole, così chi finisce prima ne prende un'altra
    const int k = std::max(1, n / std::max(1, almeno));
    Squadra::comune().fai(k, [&](int i) { f(static_cast<int>(static_cast<long>(n) * i / k), static_cast<int>(static_cast<long>(n) * (i + 1) / k)); });
}

}  // namespace kots
