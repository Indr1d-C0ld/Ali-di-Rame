#include "tastiera.hpp"

#include <algorithm>

namespace kots {

namespace {
constexpr std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr int lettera(char c) { return c - 'a' + 4; }
constexpr Tastiera::Riga RIGHE[]{
    {"destra", "barra a destra", "l'ala destra scende", 0, 79, 0},
    {"sinistra", "barra a sinistra", "l'ala sinistra scende", 0, 80, 0},
    {"tira", "barra indietro", "il muso sale", 0, 81, 0},
    {"spingi", "barra avanti", "il muso scende", 0, 82, 0},
    {"piede_sinistro", "piede sinistro", "il timone a sinistra. Dal posto dietro, un colpo sulla spalla del pilota", 0, lettera('a'), 0},
    {"piede_destro", "piede destro", "il timone a destra. Dal posto dietro, un colpo sulla spalla del pilota", 0, lettera('d'), 0},
    {"piu_gas", "avanti la manetta", "più gas; sul rotativo aria e benzina insieme", 0, lettera('w'), 0},
    {"meno_gas", "indietro la manetta", "meno gas", 0, lettera('s'), 0},
    {"fuoco", "mitragliatrici", "si spara finché si tiene; dal foro nel pavimento si scatta la lastra", 1, 44, 0},
    {"bomba", "bombe o razzi", "la leva accanto al sedile, o il contatto elettrico dei Le Prieur", 1, lettera('o'), 0},
    {"taglia", "togli contatto", "il pulsante sulla barra che spegne l'accensione finché lo si tiene", 1, lettera('k'), 0},
    {"guarda_sinistra", "guarda a sinistra", "un'occhiata oltre il bordo della cabina", 2, lettera('q'), 0},
    {"guarda_destra", "guarda a destra", "un'occhiata oltre il bordo della cabina", 2, lettera('e'), 0},
    {"dietro", "guarda dietro", "chi vi segue sta sempre lì", 2, lettera('x'), 0},
    {"sopra", "guarda in alto", "nel sole, o nell'apertura dell'ala", 2, lettera('z'), 0},
    {"strumenti", "guarda gli strumenti", "giù, dentro la cabina", 2, 225, 0},
    {"raddrizza", "lo sguardo davanti", "come il tasto destro del topo", 2, 74, 0},
    {"vista", "cambia vista", "da fuori, di fianco, dalla cabina, verso il bersaglio", 2, lettera('v'), 'v'},
    {"posto", "cambia posto", "dalla barra alle armi degli altri, e ritorno", 2, lettera('t'), 't'},
    {"china", "chinati al foro", "l'osservatore guarda dal pavimento. Nel volo libero accende la contraerea", 2, lettera('c'), 'c'},
    {"un_motore", "una manetta alla volta", "sui plurimotori. Dall'osservatore: il moschetto", 3, lettera('y'), 'y'},
    {"motore", "contatto, poi via i tacchi", "si chiamano gli avieri", 3, lettera('i'), 'i'},
    {"persiane_chiudi", "chiudi le persiane", "su SPAD, Bristol, AEG e Gotha, con l'acqua fredda. Sul Camel miscela più povera, sul Voisin silenziatore", 3, 63, '('},
    {"persiane_apri", "apri le persiane", "con l'acqua calda. Sul Camel miscela più ricca, sul Voisin scarico libero", 3, 64, ')'},
    {"serbatoio", "via il serbatoio", "due volte di fila. Sullo SPAD la pancia si butta, se brucia", 3, 65, '&'},
    {"lampada", "lampada sugli strumenti", "di notte: accesa si leggono, spenta si vede meglio fuori", 3, lettera('u'), 'u'},
    {"fari", "luci d'atterraggio", "due fari sotto l'ala, per vedere il prato; si vedono anche da sotto", 3, 62, '\\'},
    {"paracadute", "ci si lancia", "due volte di fila. Solo dove c'è il Tubus", 3, 42, '\b'},
    {"ginocchio", "carta sul ginocchio", "la rotta a matita", 4, lettera('j'), 'j'},
    {"gesti", "segnali alla pattuglia", "aperta la lavagna, un numero sceglie. Nel volo libero: truppe a terra", 4, lettera('g'), 'g'},
    {"automatico", "pilota automatico", "quello che allora non c'era", 4, lettera('p'), 'p'},
    {"rientro", "si torna a casa", "l'automatico riporta al campo e atterra", 4, lettera('l'), 'l'},
    {"svelto", "tempo più svelto", "per i tratti di viaggio", 4, 55, '.'},
    {"lento", "tempo più lento", "fino al tempo vero", 4, 54, ','},
    {"numeri", "numeri sullo schermo", "velocità, quota, giri", 4, lettera('n'), 'n'},
    {"aiuto", "elenco dei tasti", "si accende e si spegne", 4, lettera('h'), 'h'},
    {"da_capo", "si ricomincia", "la stessa sortita dall'inizio, dove si può", 4, lettera('r'), 'r'},
    {"pausa", "pausa", "ferma il volo; lo fa anche Esc", 4, 72, 0},
    {"raggi", "sezione a raggi X", "che cosa hanno attraversato i vostri colpi: si accende e si spegne", 4, 66, '^'},
    {"tempo", "cambia il tempo", "sereno, nuvole, pioggia, neve", 5, lettera('m'), 'm'},
    {"avversario", "cambia avversario", "da nessuno all'asso", 5, lettera('b'), 'b'},
    {"dal_campo", "si parte dal campo", "davanti alle tende, a motore spento", 5, lettera('f'), 'f'},
    {"altro_aereo", "un altro aereo", "il prossimo dell'elenco", 5, 43, '\t'},
};
static_assert(std::size(RIGHE) == S(COMANDI));
}  // namespace

std::function<std::string(int)> Tastiera::come_si_chiama;

const Tastiera::Riga& Tastiera::riga(Comando c) { return RIGHE[S(static_cast<int>(c))]; }
const std::vector<const char*>& Tastiera::gruppi() {
    static const std::vector<const char*> g{"La barra e il gas", "Le armi", "Guardarsi attorno", "Il motore e la cabina", "Il volo", "Solo nel volo libero"};
    return g;
}
bool Tastiera::di_servizio(int t) {        // Esc, Invio, cifre, F1 F2 F4 F10 F11, più e meno del tastierino, lo zero
    return t < 4 || t >= 512 || t == 40 || t == 41 || t == 88 || (t >= 30 && t <= 39) || t == 58 || t == 59 || t == 61 || t == 67 || t == 68 || t == 86 || t == 87 || t == 98 || t == 227 || t == 231;
}
std::string Tastiera::nome_di(int t) {
    static const std::pair<int, const char*> NOMI[]{{44, "spazio"}, {43, "Tab"}, {42, "Backspace"}, {57, "Bloc Maiusc"}, {225, "Maiusc"}, {229, "Maiusc destro"}, {224, "Ctrl"}, {228, "Ctrl destro"}, {226, "Alt"}, {230, "Alt Gr"},
        {79, "destra"}, {80, "sinistra"}, {81, "giù"}, {82, "su"}, {70, "Stamp"}, {71, "Bloc Scorr"}, {72, "Pausa"}, {73, "Ins"}, {74, "Inizio"}, {75, "PagSu"}, {76, "Canc"}, {77, "Fine"}, {78, "PagGiù"},
        {54, "virgola"}, {55, "punto"}, {84, "/ tast."}, {85, "* tast."}, {99, ". tast."}, {101, "Menu"}};
    if (!t) return "nessuno";
    for (const auto& [k, n] : NOMI) if (k == t) return n;
    if (t >= 58 && t <= 69) return "F" + std::to_string(t - 57);
    if (t >= 89 && t <= 97) return std::to_string(t - 88) + " tast.";
    if (come_si_chiama) if (const std::string s = come_si_chiama(t); !s.empty()) return s;
    if (t >= 4 && t < 30) return std::string(1, static_cast<char>('A' + t - 4));
    static const std::pair<int, const char*> SEGNI[]{{45, "'"}, {46, "ì"}, {47, "è"}, {48, "+"}, {49, "ù"}, {51, "ò"}, {52, "à"}, {53, "\\"}, {56, "-"}, {100, "<"}};
    for (const auto& [k, n] : SEGNI) if (k == t) return n;
    return "tasto " + std::to_string(t);
}

int Tastiera::di(int t) const {
    if (!t) return -1;
    for (int i = 0; i < COMANDI; ++i) if (t_[S(i)] == t) return i;
    return -1;
}
int Tastiera::assegna(Comando c, int t) {
    if (di_servizio(t)) return -2;
    const int prima = di(t);
    if (prima >= 0) t_[S(prima)] = 0;
    t_[S(static_cast<int>(c))] = t;
    return prima == static_cast<int>(c) ? -1 : prima;
}
void Tastiera::ripristina() { for (int i = 0; i < COMANDI; ++i) t_[S(i)] = RIGHE[i].serie; }
Tastiera& Tastiera::in_uso() {
    static Tastiera t;
    return t;
}
std::string Tastiera::scrivi(std::string s) {
    for (std::size_t a = s.find('{'); a != std::string::npos; a = s.find('{', a)) {
        const std::size_t b = s.find('}', a);
        if (b == std::string::npos) break;
        const std::string k = s.substr(a + 1, b - a - 1);
        std::string n = "?";
        const auto& q = in_uso();
        using C = Comando;
        const bool lati = q.di_serie(C::destra) && q.di_serie(C::sinistra), su_giu = q.di_serie(C::tira) && q.di_serie(C::spingi);      // le quattro frecce si dicono in una parola
        const std::string a_lato = q.nome(C::sinistra) + " " + q.nome(C::destra), in_su = q.nome(C::spingi) + " " + q.nome(C::tira);
        if (k == "barra") n = lati && su_giu ? "frecce" : a_lato + " " + in_su;
        if (k == "lati") n = lati ? "frecce a lato" : a_lato;
        if (k == "su_giu") n = su_giu ? "frecce su e giù" : in_su;
        for (int i = 0; i < COMANDI; ++i) if (k == RIGHE[i].chiave) n = q.nome(static_cast<Comando>(i));
        s.replace(a, b - a + 1, n), a += n.size();
    }
    return s;
}

}  // namespace kots
