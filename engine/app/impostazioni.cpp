#include "impostazioni.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <locale>
#include <sstream>

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
const std::vector<const char*> NO_SI{"no", "sì"};
}  // namespace

const std::vector<Regola>& Impostazioni::tutte() {
    using G = Capitolo_;
    static const std::vector<Regola> r{
        {"schermo.modo", G::video, "l'immagine nella finestra", "In proporzione: la più grande che ci sta, senza deformarla. Stirata: riempie tutto, anche se le forme si allargano. A multipli interi: ogni punto è un quadrato esatto, con un bordo nero attorno.", 0, 0, 2, 1, "", {"in proporzione", "stirata", "a multipli interi"}},
        {"schermo.intero", G::video, "schermo intero", "Vale anche F11, da qualsiasi pagina.", 0, 0, 1, 1, "", NO_SI},
        {"schermo.punti", G::video, "i punti ingranditi", "Quando la misura non è un multiplo di 960 × 540. Pari: tutti larghi uguali, con un filo di sfumatura sull'orlo. Netti: nessuna sfumatura, ma qualche riga è più larga delle altre.", 0, 0, 1, 1, "", {"pari", "netti"}},
        {"schermo.sincrono", G::video, "al passo con lo schermo", "Un quadro nuovo solo quando lo schermo è pronto: l'immagine non si spezza. Spento, i quadri sono di più e il processore lavora di più.", 1, 0, 1, 1, "", NO_SI},
        {"schermo.luce", G::video, "luminosità", "Schiarisce o scurisce i toni di mezzo. Il nero resta nero, il bianco bianco.", 0, -50, 50, 5, " %", {}},
        {"schermo.contrasto", G::video, "contrasto", "Quanto sono lontani i chiari dagli scuri.", 0, -50, 50, 5, " %", {}},
        {"schermo.colore", G::video, "colore", "A zero si vola in una fotografia di allora, in grigio.", 100, 0, 150, 5, " %", {}},
        {"schermo.quadri", G::video, "conta i quadri", "In alto a sinistra, quanti se ne disegnano al secondo.", 0, 0, 1, 1, "", NO_SI},

        {"suono.tutto", G::audio, "volume generale", "In volo si cambia anche con più e meno. Lo zero toglie e rimette tutto.", 80, 0, 100, 5, " %", {}},
        {"suono.motori", G::audio, "motori ed eliche", "Il vostro, quelli degli altri, gli autocarri.", 100, 0, 150, 5, " %", {}},
        {"suono.vento", G::audio, "vento, fili, pioggia", "I tiranti che cantano dicono la velocità anche senza guardare lo strumento.", 100, 0, 150, 5, " %", {}},
        {"suono.armi", G::audio, "armi e pallottole", "Le bocche, gli otturatori, lo schiocco di quelle che passano vicino.", 100, 0, 150, 5, " %", {}},
        {"suono.scoppi", G::audio, "cannoni e scoppi", "Contraerea, bombe, il brontolio del fronte.", 100, 0, 150, 5, " %", {}},
        {"suono.danni", G::audio, "danni e fuoco", "La tela bucata, il legno che cede, il vapore, le fiamme.", 100, 0, 150, 5, " %", {}},
        {"suono.corpo", G::audio, "il corpo", "Passi, colpi addosso, il cuore dopo uno spavento.", 100, 0, 150, 5, " %", {}},
        {"suono.carte", G::audio, "carte, timbri e leve", "Il tavolo del comando, i fogli, la matita, le leve della cabina.", 100, 0, 150, 5, " %", {}},
        {"suono.segno", G::audio, "colpi a segno", "La nostra raffica che entra in un altro aereo. Il motore vero la copriva quasi tutta: a zero è come allora.", 100, 0, 150, 5, " %", {}},
        {"suono.fuori", G::audio, "si sente anche dietro", "Se il gioco continua a suonare quando si lavora in un'altra finestra.", 0, 0, 1, 1, "", NO_SI},

        {"topo.guarda", G::comandi, "il topo gira la testa", "In cabina. Spento, il topo resta libero sullo schermo; dietro l'arma dell'osservatore muove comunque la canna.", 1, 0, 1, 1, "", NO_SI},
        {"topo.sensibilita", G::comandi, "sensibilità del topo", "Quanto gira la testa, o la canna, per ogni spostamento.", 1, 0.3, 3, 0.1, "×", {}},
        {"topo.rovescio", G::comandi, "topo alla rovescia", "In avanti si guarda in giù, come con la barra.", 0, 0, 1, 1, "", NO_SI},
        {"barra.sveltezza", G::comandi, "sveltezza della barra", "Quanto in fretta la barra segue i tasti. Bassa: movimenti lunghi e dolci. Con una leva vera non conta: segue la mano.", 100, 40, 200, 10, " %", {}},
        {"leva.vibra", G::comandi, "vibrazione del gamepad", "Le mitragliatrici, i colpi presi, il prato sotto le ruote. A zero non vibra mai.", 70, 0, 100, 10, " %", {}},

        {"gioco.grado", G::gioco, "grado di difficoltà", "Sceglie in un colpo le sei voci qui sotto. L'aria, il motore, il legno e le pallottole sono gli stessi in ogni grado. Vale dal prossimo volo per chi vi sta di fronte, subito per il resto.", 2, 0, 4, 1, "", {"allievo", "pilota", "guerra vera", "senza sconti", "a modo vostro"}},
        {"gioco.nemici", G::gioco, "bravura dei nemici", "Mira, occhi, mano e nervi di chi vola dall'altra parte, rispetto a quelli che aveva. I vostri compagni non cambiano.", 100, 30, 125, 5, " %", {}},
        {"gioco.cannoni", G::gioco, "mira della contraerea", "Quanto bene stima quota, rotta e velocità, e quanto è svelta a correggersi; vale anche per le mitragliatrici a terra.", 100, 25, 150, 5, " %", {}},
        {"gioco.mano", G::gioco, "una mano sui comandi", "Il piede: a pedaliera ferma tiene l'aereo nel vento. L'istruttore: raddrizza anche le ali a barra ferma, tiene il muso, e non lascia arrivare allo stallo né strappare le ali.", 0, 0, 2, 1, "", {"nessuna", "il piede", "l'istruttore"}},
        {"gioco.segni", G::gioco, "segni nel cielo", "Sopra gli aerei vicini il tipo e la distanza; con l'anticipo, una crocetta dove mandare i colpi. Allora c'erano solo gli occhi.", 0, 0, 2, 1, "", {"nessuno", "i nomi", "i nomi e l'anticipo"}},
        {"gioco.inceppa", G::gioco, "le armi s'inceppano", "Com'era: una cartuccia storta e la mano sulla maniglia. Se no sparano sempre, finché sono intere.", 1, 0, 1, 1, "", NO_SI},
        {"gioco.nastri", G::gioco, "nastri senza fine", "Finita la cassetta ce n'è un'altra. Il peso a bordo resta quello di una.", 0, 0, 1, 1, "", NO_SI},
        {"gioco.velocita", G::gioco, "velocità di gioco", "Cambia il ritmo, e basta: la fisica, le regole e gli avversari sono gli stessi. Un duello vinto sotto il 100 % vale, ma il suo tempo si segna a parte.", 100, 25, 200, 5, " %", {}},
        {"gioco.corsa", G::gioco, "tempo del viaggio, al più", "Fin dove arriva il tempo svelto nei tratti di viaggio.", 3, 0, 3, 1, "", {"mai", "×2", "×4", "×8"}},
        {"gioco.torna_vero", G::gioco, "col pericolo, tempo vero", "Quando c'è un nemico vicino il tempo svelto si ferma da sé. Spento, non si ferma e non lo impedisce: ci pensate voi.", 1, 0, 1, 1, "", NO_SI},
        {"gioco.pausa_fuori", G::gioco, "pausa se si esce", "Il volo si ferma quando si passa a un'altra finestra.", 1, 0, 1, 1, "", NO_SI},
        {"gioco.avversario", G::gioco, "chi c'è nel volo libero", "Con chi comincia. In volo si cambia col suo tasto.", 1, 0, 3, 1, "", {"uno che vola e basta", "un novellino", "un buon pilota", "un asso"}},

        {"vista.aiuto", G::interfaccia, "elenco dei tasti in volo", "In alto a destra, a ogni volo. In volo si accende e si spegne col suo tasto.", 1, 0, 1, 1, "", NO_SI},
        {"vista.numeri", G::interfaccia, "numeri anche in cabina", "Velocità, quota e giri scritti sullo schermo. Allora non c'erano: gli strumenti bastano, finché sono interi.", 0, 0, 1, 1, "", NO_SI},
        {"vista.cronaca", G::interfaccia, "che cosa succede all'aereo", "Le righe in alto a sinistra: che cosa si è rotto, e quando. Spente, bisogna accorgersene.", 1, 0, 1, 1, "", NO_SI},
        {"vista.segni", G::interfaccia, "segni degli altri per iscritto", "Un compagno indica, un nemico alza le mani: una riga dice che cosa vuol dire. Spenta, bisogna guardare fuori e capirlo.", 1, 0, 1, 1, "", NO_SI},
        {"vista.raggi", G::interfaccia, "sezione a raggi X dei vostri colpi", "Quando colpite, in un angolo il bersaglio in trasparenza: la strada del colpo, i pezzi e gli organi che ha preso. Si rivede nel rapporto. In volo si spegne col suo tasto.", 2, 0, 2, 1, "", {"mai", "solo le macchine", "le macchine e i corpi"}},
        {"vista.ferite", G::interfaccia, "quanto si vede delle ferite", "Il sangue sul panno, per terra e in cabina, e gli arti perduti. Cambia solo quello che si vede: ferite, soccorsi e conseguenze restano gli stessi.", 2, 0, 2, 1, "", {"niente sangue", "solo il sangue", "tutto"}},
        {"vista.cartelli", G::interfaccia, "durata dei cartelli", "Quanto restano sullo schermo le frasi brevi e gli annunci della missione.", 100, 50, 300, 25, " %", {}},
        {"vista.obiettivi", G::interfaccia, "avviso degli obiettivi", "Il foglietto che scende quando se ne raggiunge uno. Spento, si contano lo stesso.", 1, 0, 1, 1, "", NO_SI},
    };
    return r;
}

int Impostazioni::trova(const std::string& k) {
    const auto& r = tutte();
    for (std::size_t i = 0; i < r.size(); ++i) if (k == r[i].chiave) return static_cast<int>(i);
    return -1;
}

Impostazioni::Impostazioni() { for (const auto& r : tutte()) v_.push_back(r.serie); }

double Impostazioni::valore(int i) const {
    if (i < 0 || S(i) >= v_.size()) return 0;
    const std::string k = tutte()[S(i)].chiave;
    if (k == "topo.guarda") return topo.guarda;
    if (k == "topo.sensibilita") return topo.svelto;
    if (k == "topo.rovescio") return topo.rovescio;
    if (k == "gioco.grado") return regole().quale();
    return v_[S(i)];
}
void Impostazioni::metti(int i, double v) {
    if (i < 0 || S(i) >= v_.size() || !std::isfinite(v)) return;
    const Regola& r = tutte()[S(i)];
    v = std::clamp(r.minimo + std::round((v - r.minimo) / r.passo) * r.passo, r.minimo, r.massimo);
    const std::string k = r.chiave;
    if (k == "topo.guarda") topo.guarda = v > 0.5;
    else if (k == "topo.sensibilita") topo.svelto = std::round(v * 10) / 10;
    else if (k == "topo.rovescio") topo.rovescio = v > 0.5;
    else if (k == "gioco.grado") {
        if (v > Regole::GRADI - 0.5) return;               // «a modo vostro» è quello che c'è già
        const Regole g = Regole::grado(static_cast<int>(v));
        metti("gioco.nemici", std::round(100 * g.nemici)), metti("gioco.cannoni", std::round(100 * g.cannoni)), metti("gioco.mano", static_cast<int>(g.mano)), metti("gioco.segni", static_cast<int>(g.segni)), metti("gioco.inceppa", g.inceppa), metti("gioco.nastri", g.nastri_senza_fine);
    }
    else v_[S(i)] = v;
}
void Impostazioni::cambia(int i, int d) {
    if (i < 0 || S(i) >= v_.size()) return;
    const Regola& r = tutte()[S(i)];
    if (r.scelte.empty()) return metti(i, valore(i) + d * r.passo);
    int n = static_cast<int>(r.scelte.size());
    if (std::string(r.chiave) == "gioco.grado") {      // si gira fra i quattro già pronti; da un grado a modo proprio si va al più vicino capo
        --n;
        if (valore(i) >= n) return metti(i, d > 0 ? 0 : n - 1);
    }
    metti(i, ((static_cast<int>(valore(i)) + d) % n + n) % n);
}
void Impostazioni::ripristina(Capitolo_ g) { for (std::size_t i = 0; i < v_.size(); ++i) if (tutte()[i].gruppo == g) ripristina(static_cast<int>(i)); }
bool Impostazioni::di_serie(int i) const { return std::abs(valore(i) - tutte()[S(i)].serie) < 1e-6; }
std::string Impostazioni::scritto(int i) const {
    const Regola& r = tutte()[S(i)];
    const double v = valore(i);
    if (!r.scelte.empty()) return r.scelte[std::min(r.scelte.size() - 1, S(static_cast<int>(v)))];
    char b[32];
    std::snprintf(b, sizeof b, r.passo < 1 ? "%.1f" : r.minimo < 0 && v > 0 ? "+%.0f" : "%.0f", v);
    std::string s = b;
    if (const auto p = s.find('.'); p != std::string::npos) s[p] = ',';
    return std::string(r.unita) == "×" ? "×" + s : s + r.unita;
}

Regole Impostazioni::regole() const {
    Regole r;
    r.nemici = (*this)["gioco.nemici"] / 100, r.cannoni = (*this)["gioco.cannoni"] / 100, r.mano = static_cast<Regole::Mano>(static_cast<int>((*this)["gioco.mano"])), r.segni = static_cast<Regole::Segni>(static_cast<int>((*this)["gioco.segni"]));
    r.inceppa = si("gioco.inceppa"), r.nastri_senza_fine = si("gioco.nastri");
    return r;
}

std::array<float, FAMIGLIE> Impostazioni::volumi() const {
    static const char* const K[]{"suono.motori", "suono.vento", "suono.armi", "suono.scoppi", "suono.danni", "suono.corpo", "suono.carte", "suono.segno"};
    static_assert(std::size(K) == FAMIGLIE);
    std::array<float, FAMIGLIE> r{};
    for (std::size_t i = 0; i < FAMIGLIE; ++i) { const double v = (*this)[K[i]] / 100; r[i] = static_cast<float>(v * v); }     // l'orecchio sente a potenze: metà della corsa deve sembrare metà
    return r;
}

Impostazioni Impostazioni::leggi(const std::string& dove, const std::string& del_topo) {
    Impostazioni p;
    p.dove_ = dove, p.dove_topo_ = del_topo;
    if (!del_topo.empty()) p.topo = Topo::leggi(del_topo);
    std::ifstream f(dove);
    int n = 0;
    for (std::string r; std::getline(f, r);) {
        ++n;
        if (const auto c = r.find('#'); c != std::string::npos) r.erase(c);
        const auto u = r.find('=');
        auto pulito = [](std::string s) { const auto a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r"); return a == std::string::npos ? std::string() : s.substr(a, b - a + 1); };
        if (pulito(r).empty()) continue;
        const std::string k = u == std::string::npos ? "" : pulito(r.substr(0, u));
        double v = 0;
        std::istringstream in(u == std::string::npos ? "" : r.substr(u + 1));
        in.imbue(std::locale::classic());
        const bool numero = static_cast<bool>(in >> v) && std::isfinite(v);
        bool capito = false;
        if (numero && k.rfind("tasto.", 0) == 0) {
            for (int i = 0; i < COMANDI; ++i)
                if (const auto c = static_cast<Comando>(i); k.substr(6) == Tastiera::riga(c).chiave) {
                    if (v == 0) p.tastiera.togli(c), capito = true;
                    else capito = v > 0 && v < 512 && p.tastiera.assegna(c, static_cast<int>(v)) != -2;
                }
        } else if (const int i = trova(k); i >= 0 && numero) p.metti(i, v), capito = true;
        if (!capito) p.errori.push_back("impostazioni, riga " + std::to_string(n) + ": non capisco «" + pulito(r) + "»");
    }
    return p;
}
bool Impostazioni::salva() const {
    bool bene = dove_topo_.empty() || topo.salva(dove_topo_);
    if (dove_.empty()) return bene;
    const std::string prova = dove_ + ".nuovo";               // prima accanto, poi al suo posto: un file a metà non resta mai
    {
        std::ofstream f(prova);
        f.imbue(std::locale::classic());
        f << "# Le impostazioni di Ali di Rame. Si cambiano dal gioco con F10, o qui. Una riga che manca vuol dire: come di serie.\n";
        for (std::size_t i = 0; i < v_.size(); ++i) {
            const Regola& r = tutte()[i];
            if (std::string(r.chiave).rfind("topo.", 0) == 0 || std::string(r.chiave) == "gioco.grado" || di_serie(static_cast<int>(i))) continue;
            f << r.chiave << " = " << v_[i] << "      # " << r.nome << ": " << scritto(static_cast<int>(i)) << "\n";
        }
        // prima quelli senza tasto, poi gli altri: così chi rilegge non se li toglie a vicenda
        for (int giro = 0; giro < 2; ++giro)
            for (int i = 0; i < COMANDI; ++i)
                if (const auto c = static_cast<Comando>(i); !tastiera.di_serie(c) && (tastiera.tasto(c) == 0) == (giro == 0))
                    f << "tasto." << Tastiera::riga(c).chiave << " = " << tastiera.tasto(c) << "      # " << Tastiera::riga(c).nome << ": " << tastiera.nome(c) << "\n";
        if (!f.flush()) return false;
    }
    std::error_code e;
    std::filesystem::rename(prova, dove_, e);
    return !e && bene;
}

}  // namespace kots
