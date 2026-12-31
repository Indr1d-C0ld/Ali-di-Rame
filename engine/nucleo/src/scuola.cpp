#include "nucleo/scuola.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <numeric>
#include <sstream>

#include "nucleo/campagna.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/scrittura.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
using P = Prova::Che;
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double piano(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
std::string f(const char* come, double x) { char b[160]; std::snprintf(b, sizeof b, come, x); return b; }
std::string f(const char* come, double x, double y) { char b[160]; std::snprintf(b, sizeof b, come, x, y); return b; }
constexpr double G2R = PI / 180;

const Base& campo_di(const Scena& z, int base) { return z.basi[S(base)]; }
double terra(const Scena& z, V3 p) { return z.terra(p.x, p.y); }

// Un campo largo e senza viti vicino a un punto, dove stendere la sagoma di tela
V3 prato_vicino(V3 q) {
    V3 meglio = q;
    double voto = -1e9;
    for (int i = 0; i < 400; ++i) {
        const double g = 2.39996 * i, r = 110 * std::sqrt(static_cast<double>(i));
        const V3 p = q + V3{r * std::cos(g), r * std::sin(g), 0};
        const Appezzamento a = Appezzamento::in(p.x, p.y);
        const double uc = p.x * a.cx + p.y * a.sx - a.fu + a.lu / 2, vc = -p.x * a.sx + p.y * a.cx - a.fv + a.lv / 2;
        const V3 c{uc * a.cx - vc * a.sx, uc * a.sx + vc * a.cx, 0};
        const double v = std::min(a.lu, a.lv) + (a.k >= 0.30 ? 40 : -200) - 0.02 * piano(c, q) - (bosco_fitto(c.x, c.y) ? 500 : 0) - (strada_bianca(c.x, c.y) < 40 ? 200 : 0);
        if (v > voto) voto = v, meglio = c;
    }
    return meglio;
}
}  // namespace

const Lezione::Pagina& Lezione::pagina(Tema t) {
    static constexpr Pagina P_[]{
        {"rullaggio", "Rullare sul prato", "Senza freni e con un pattino al posto della ruota di coda, un aereo si governa col piede, col gas e con la pazienza.", "Mettere in moto, passare accanto a tre bandierine, fermarsi all'ultima. Senza correre e senza staccarsi da terra."},
        {"decollo", "Staccarsi da terra", "La corsa dura dieci secondi e il motore tira da una parte: l'errore si fa col piede, prima ancora che con la barra.", "Correre dritti, lasciare che l'aereo si stacchi, salire a 250 metri con velocità in tasca."},
        {"virate", "Le virate", "Barra e piede insieme. Chi usa solo l'uno o solo l'altro scivola, perde quota e sbaglia la mira.", "Un tratto dritto, un giro a sinistra e uno a destra tenendo la quota, poi un giro stretto."},
        {"atterraggio", "Posarsi accanto alla T", "La T di teli bianchi dice da dove viene il vento e dove toccare. Si arriva piano, bassi, e si aspetta che l'aereo non voglia più volare.", "Scendere contro vento, toccare vicino alla T e fermarsi interi."},
        {"spento", "A motore spento", "Un colpo in un cilindro basta. Chi sa planare torna a piedi; chi tira la barra per allungare non torna.", "Sopra il campo l'istruttore toglie il contatto. Un giro in planata, e giù."},
        {"stallo", "Stallo e vite", "Più piano non vuol dire più al sicuro. Dalla vite si esce sempre, se c'è quota e se non si tira.", "Stallare e rimettersi; poi entrare in vite, fare un giro, uscirne."},
        {"acrobazia", "Capriole", "Servono a uscire dal mirino di un altro, e a non avere paura quando la terra è sopra la testa.", "Il giro della morte, poi una rovesciata."},
        {"formazione", "Dietro al capo", "Da soli si dura poco. Si guarda il capo, non il paesaggio, e si lavora di gas a piccoli tocchi.", "Restare un minuto fra 25 e 130 metri dal capo, anche quando vira."},
        {"tiro", "Tiro alla sagoma", "Si mira da vicino e si tira corto. A trecento metri la rosa è già larga come un'aia.", "Una sagoma di tela stesa sul prato: venticinque colpi dentro, e la richiamata in tempo."},
        {"brevetto", "Il brevetto", "La prova d'esame, senza nessuno che parla.", "Decollo, salita a 1200 metri, una spirale, un otto, e atterraggio accanto alla T."},
    };
    static_assert(std::size(P_) == static_cast<std::size_t>(Tema::TEMA));
    return P_[std::min(S(static_cast<int>(t)), std::size(P_) - 1)];
}

bool Lezione::si_fa(Tema t, int a) {
    if (t == Tema::tiro) return !aereo_grande(a) && a != 5;                     // ci vuole un'arma fissa davanti
    if (t == Tema::acrobazia) return !aereo_biposto(a) && !aereo_solitario(a);
    if (t == Tema::stallo) return !aereo_grande(a);
    if (t == Tema::rullaggio) return !aereo_idro(a);                            // le bandierine stanno su un prato
    return true;
}

Ordine Lezione::ordine(Tema t, int aereo) {
    Scenario s;
    s.id = "scuola", s.titolo = pagina(t).nome, s.aereo = aereo, s.campo = casa_di(aereo), s.retrovie = false;
    s.giorno = giorno_di(1918, 5, 15), s.ora = 9.5, s.tempo = 0;
    s.da_terra = t == Tema::rullaggio || t == Tema::decollo || t == Tema::brevetto;
    const auto& te = Teatro::piave();
    V3 c;
    double pr = 0;
    for (const auto& q : te.campi) if (q.nome == s.campo) c = {q.x, q.y, 0}, pr = q.prua;
    const V3 av{std::cos(pr), std::sin(pr), 0}, si{-av.y, av.x, 0};
    const double alto = t == Tema::stallo ? 1900 : t == Tema::acrobazia ? 1500 : t == Tema::atterraggio ? 260 : t == Tema::spento ? 750 : t == Tema::tiro ? 420 : 800;
    s.p = c + V3{0, 0, alto}, s.prua = pr;
    if (t == Tema::atterraggio) s.p = c - av * 2300 + si * 350 + V3{0, 0, alto};      // da che parte tira il vento lo si scopre lì: se è l'altra, un giro
    if (t == Tema::tiro) s.p = s.p - av * 2600;
    if (t == Tema::formazione) {
        Scenario::Volo v;
        v.nome = "il capo", v.aereo = aereo, v.p = s.p + av * 90 + V3{0, 0, 5}, v.prua = pr, v.fa = Scenario::Volo::Fa::rotta, v.bravura = 0.8;
        v.rotta = {c + av * 3200 + V3{0, 0, alto}, c + av * 3600 + si * 3200 + V3{0, 0, alto + 60}, c + si * 3600 - av * 1800 + V3{0, 0, alto}, c - av * 3600 + V3{0, 0, alto}, c + av * 4200 + V3{0, 0, alto}, c + av * 4200 + si * 4200 + V3{0, 0, alto}, c + V3{0, 0, alto}};
        s.voli.push_back(v);
    }
    Scenario::Scopo q;                 // la scuola ha i suoi conti: alla missione basta non finire mai da sola
    q.che = Scenario::Scopo::Che::resisti, q.minuti = 600, q.testo = pagina(t).nome;
    s.scopi.push_back(q);
    Ordine o = s.ordine(static_cast<std::uint64_t>(t) + 11);
    o.reparto = "scuola di volo", o.luogo = pagina(t).nome, o.testo = {pagina(t).come};
    return o;
}

Lezione::Lezione(Tema t, const Ordine& o) : tema(t), o_(o) {
    const auto parte = [&] {
        prove_.push_back({P::contatto, 0, 0, 0, "Mettete in moto: {motore}. Barra al petto e un filo di gas."});
        prove_.push_back({P::tacchi, 0, 0, 0, "Lasciatelo scaldare a mezzo gas, poi via i tacchi: {motore}."});
    };
    const Prova posa{P::posa, 0, 0, 0, "Contro vento, verso la T. Gas via, planate appena sopra la velocità di stacco; a un metro da terra tirate piano, finché si posa."};
    switch (t) {
        case Tema::rullaggio:
            parte();
            for (int i = 0; i < 3; ++i) prove_.push_back({P::bandiera, static_cast<double>(i), 16, 0, i == 0 ? "Alla prima bandierina. Poco gas, barra al petto: è il pattino che tiene dritti." : i == 1 ? "La seconda è dall'altra parte: piede deciso, e un soffio di gas sul timone." : "L'ultima, in mezzo."});
            prove_.push_back({P::ferma, 25, 0, 0, "Gas chiuso, e fermi. Freni non ce ne sono: ci pensa l'erba. Se il motore tira ancora, via il contatto: {taglia}."});
            break;
        case Tema::decollo:
            parte();
            prove_.push_back({P::stacca, 0, 0, 0, "Tutto gas. Tenete dritto col piede; quando il timone sente l'aria, barra al centro e coda su. Si stacca da solo."});
            prove_.push_back({P::sale, 100, 1, 0, "Su dritti fino a cento metri. Prima la velocità, poi la quota."});
            prove_.push_back({P::sale, 250, 0, 0, "Adesso a 250 metri, come volete."});
            break;
        case Tema::virate:
            prove_.push_back({P::dritto, 10, 45, 0, "Dieci secondi dritti e alla stessa quota. Guardate l'orizzonte, non lo strumento."});
            prove_.push_back({P::cerchio, 1, 18, 50, "Un giro completo a sinistra, inclinati sui trenta gradi. Barra e piede insieme, e un filo di barra indietro."});
            prove_.push_back({P::cerchio, -1, 18, 50, "Adesso a destra. Col motore che gira non è la stessa cosa."});
            prove_.push_back({P::cerchio, 0, 48, 85, "Un giro stretto, dalla parte che volete: oltre i cinquanta gradi, e la barra viene indietro davvero."});
            break;
        case Tema::atterraggio: prove_.push_back(posa); break;
        case Tema::spento:
            prove_.push_back({P::spegne, 0, 0, 0, "Fra poco il motore si ferma. Muso giù subito: la velocità non ve la dà più nessuno."});
            prove_.push_back({P::cerchio, 0, 12, 60, "Un giro in planata sopra il campo, senza perdere velocità."});
            prove_.push_back({P::posa, 1, 0, 0, "Adesso il campo. Meglio arrivare alti che corti: la quota si butta scivolando, la distanza non si compra."});
            break;
        case Tema::stallo:
            prove_.push_back({P::stalla, 0, 0, 0, "Gas chiuso, e tenete su il muso finché non cade da solo."});
            prove_.push_back({P::rimette, 200, 0, 0, "Barra avanti, gas, e piano. Non tirate."});
            prove_.push_back({P::avvita, 1, 0, 0, "Adesso la vite: gas chiuso, barra tutta al petto e, quando cede, un piede a fondo. Tenetela per un giro."});
            prove_.push_back({P::esce, 0, 0, 0, "Fuori: piede contrario, barra avanti, e aspettate che smetta. Poi richiamate con dolcezza."});
            break;
        case Tema::acrobazia:
            prove_.push_back({P::picchia, 0.97, 0, 0, "Muso giù, e prendete velocità."});
            prove_.push_back({P::giro, 0, 0, 0, "Tirate, senza strappi, e continuate: passa sopra la testa. In cima mollate un poco, e il gas chiudetelo quando scende."});
            prove_.push_back({P::picchia, 0.85, 0, 0, "Di nuovo velocità."});
            prove_.push_back({P::rovescia, 0, 0, 0, "Rovesciatevi con la barra di lato, poi tirate: uscite in basso, dalla parte da cui venivate."});
            prove_.push_back({P::rimette, 900, 0, 0, "In piano, e respirate."});
            break;
        case Tema::formazione: prove_.push_back({P::capo, 60, 25, 130, "Il capo è davanti a voi. Restategli dietro, fra 25 e 130 metri, per un minuto in tutto."}); break;
        case Tema::tiro: prove_.push_back({P::tiro, 25, 0, 0, "La sagoma è a terra, davanti a voi. Picchiate dolce, da vicino raffiche corte, e richiamate prima degli alberi."}); break;
        case Tema::brevetto:
            parte();
            prove_.push_back({P::stacca, 0, 0, 0, "In volo."});
            prove_.push_back({P::sale, 1200, 0, 0, "Salite a 1200 metri."});
            prove_.push_back({P::cerchio, 0, 25, 70, "Una spirale: un giro, da una parte."});
            prove_.push_back({P::cerchio, 1, 18, 60, "L'otto: un giro a sinistra..."});
            prove_.push_back({P::cerchio, -1, 18, 60, "...e uno a destra."});
            prove_.push_back({P::posa, 0, 0, 0, "Giù, e posatevi accanto alla T."});
            break;
        case Tema::TEMA: break;
    }
    if (aereo_idro(o.aereo))           // sull'acqua le stesse cose si fanno in un altro modo
        for (auto& p : prove_) {
            if (p.che == P::tacchi) p.testo = "Lasciatelo scaldare a mezzo gas, poi fate mollare la cima: {motore}.";
            if (p.che == P::stacca) p.testo = tema == Tema::brevetto ? "In volo." : "Tutto gas, barra al petto finché lo scafo non sale; poi al centro, e corre sul gradino. Oltre i novanta all'ora tirate, o resta attaccato all'acqua.";
            if (p.che == P::picchia && p.a > 0.9) p.a = 1.10;                          // lo scafo frena: per passare in cima ne serve di più [P]
            if (p.che == P::posa && p.a == 0) p.testo = "Contro vento, sull'acqua accanto alla base. Gas via, muso appena alto, e scendete adagio: lo scafo si posa, corre e si siede da solo.";
            if (p.che == P::posa && p.a > 0) p.testo = "Adesso l'acqua davanti alla base. Meglio arrivare alti che corti: la quota si butta scivolando, la distanza non si compra.";
        }
    for (auto& p : prove_) {
        if (p.che == P::bandiera && aereo_biposto(o.aereo)) p.b = 21;                    // più largo l'aereo, più larga la porta
        if (p.che == P::cerchio && p.b > 45 && aereo_grande(o.aereo)) p.b = 24, p.c = 60, p.testo = "Un giro più stretto, dalla parte che volete. Per ventidue metri d'ala trenta gradi sono già tanti.";
    }
}

void Lezione::toglie(double punti, const std::string& perche, double al_piu) { double& q = tolti_[perche]; q = std::min(al_piu, q + punti); }
void Lezione::corregge(const std::string& s) { if (tema != Tema::brevetto && t_ - detto_ > 4 && dice.empty()) dice = s, detto_ = t_; }
void Lezione::fallisce(std::string s) { if (!finita_) finita_ = true, perche_ = std::move(s), dice = perche_; }
int Lezione::voto() const {
    if (!perche_.empty() || !finita_) return 0;
    double v = 30;
    for (const auto& [k, x] : tolti_) v -= x;
    return static_cast<int>(std::lround(std::clamp(v, 1.0, 30.0)));
}
std::vector<Lezione::Nota> Lezione::note() const {
    std::vector<Nota> r;
    for (const auto& [k, x] : tolti_) if (x >= 0.5) r.push_back({k, x});
    std::stable_sort(r.begin(), r.end(), [](const Nota& a, const Nota& b) { return a.punti > b.punti; });
    return r;
}
void Lezione::avanti(const std::string& bravo) {
    if (++n_ >= prove_.size()) finita_ = true, --n_, dice = "Basta così. A terra il registro.";
    else if (!bravo.empty()) dice = bravo, detto_ = t_;
    cominciata_ = false;
}

void Lezione::comincia_prova(const Scena& z) {
    const auto& v = z.corpi[0];
    const Assetto a = assetto_di(v.q);
    cominciata_ = true, da_ = 0, quota0_ = v.pos.z, prua0_ = a.prua, somma_ = tiene_ = storto_ = scivola_ = peggio_ = fuori_ = 0, prima_ = std::atan2(v.vel.y, v.vel.x), quanto_ = 0, fase_ = 0, misura_.clear();
}

bool Lezione::meta(V3& dove, std::string& nome) const {
    if (finita_) return false;
    switch (prova().che) {
        case P::bandiera: case P::ferma: return pali_.empty() ? false : (dove = pali_[S(std::min(static_cast<int>(prova().che == P::ferma ? 2 : prova().a), 2))], nome = "la bandierina", true);
        case P::posa: return base_ >= 0 && !pali_.empty() ? (dove = pali_.back(), nome = "la T", true) : false;
        case P::tiro: return dove = sagoma_, nome = "la sagoma", true;
        default: return false;
    }
}
std::vector<V3> Lezione::bandiere() const {
    std::vector<V3> r;
    if (tema == Tema::rullaggio && pali_.size() >= 3) for (std::size_t i = prova().che == P::bandiera ? S(static_cast<int>(prova().a)) : prova().che == P::ferma ? 2 : 0; i < 3; ++i) r.push_back(pali_[i]);
    return r;
}

void Lezione::passo(Scena& z, const Avieri& av, double dt) {
    auto& v = z.corpi[0];
    if (base_ < 0) {                   // la prima volta: dove siamo, e dove stanno le cose
        for (std::size_t i = 0; i < z.basi.size(); ++i) if (z.basi[i].campo->nome == o_.casa) base_ = static_cast<int>(i);
        const Base& b = campo_di(z, base_);
        const V3 a{std::cos(b.prua()), std::sin(b.prua()), 0}, s{-a.y, a.x, 0}, p = b.partenza();
        if (tema == Tema::rullaggio) pali_ = {p + a * 110 + s * 12, p + a * 220 - s * 14, p + a * 330 + s * 2};
        else pali_ = {b.t()};
        if (tema == Tema::tiro) sagoma_ = prato_vicino({b.campo->x + 900, b.campo->y + 900, 0}), sagoma_.z = terra(z, sagoma_);
        interi_ = v.pezzi_attivi(), impatti_ = z.impatti.size();
        for (const auto& w : v.armi) if (!w.mobile) sparati_ += w.colpi;
    }
    if (finita_) return;
    t_ += dt;
    if (!cominciata_) comincia_prova(z);
    da_ += dt;
    const Base& b = campo_di(z, base_);
    const Prova& q = prova();
    const Assetto a = assetto_di(v.q);
    const double vs = Automatico::stacco(v), h = v.pos.z - terra(z, v.pos), k = v.velocita / vs, rollio = std::abs(a.rollio) / G2R;
    // --- chi si fa male ha finito
    if (!z.pilota_di(v.numero).vivo) return fallisce("L'allievo è morto. La lezione finisce qui.");
    if (v.rottame || !v.parti[S(v.id.fus)].attiva) return fallisce("L'aereo è a pezzi.");
    const int persi = interi_ - v.pezzi_attivi();
    if (persi > 0) {
        toglie(3.0 * persi, "pezzi lasciati per strada", 15), interi_ = v.pezzi_attivi();
        if (q.che != P::posa && v.a_terra) return fallisce("L'aereo è rotto: ci vuole il falegname.");
    }
    const bool volo = q.che != P::contatto && q.che != P::tacchi && q.che != P::bandiera && q.che != P::ferma && q.che != P::stacca && q.che != P::posa;
    if (volo && v.a_terra && da_ > 1 && norma(v.vel) < 2) return fallisce("Siete a terra, e la prova era in volo.");
    if (volo && h < 25 && q.che != P::sale && q.che != P::tiro) toglie(2 * dt, "troppo bassi", 6), corregge("Su! La terra non perdona.");
    // quanto si è girato, dalla direzione vera del volo
    const double dir = std::atan2(v.vel.y, v.vel.x), gira = std::remainder(dir - prima_, 2 * PI);
    prima_ = dir;
    if (!v.a_terra && volo && q.che != P::stalla && q.che != P::rimette && q.che != P::avvita && q.che != P::esce && q.che != P::giro && q.che != P::rovescia && std::abs(v.beta) > 0.14 && v.velocita > vs) {
        scivola_ += dt, toglie(0.35 * dt, "scivolate: barra e piede non vanno insieme", 6);
        if (scivola_ > 1.5) corregge(v.beta > 0 ? "Scivolate: più piede a destra." : "Scivolate: più piede a sinistra."), scivola_ = 0;
    }
    if (std::abs(v.carico) > 0.75 * v.scheda().tirabile()) toglie(3 * dt, "strappi alla barra: il legno si ricorda", 6), corregge("Piano con quella barra!");
    switch (q.che) {
        case P::contatto:
            misura_ = av.fase == Avieri::Fase::pronti ? "gli avieri aspettano il contatto" : "il motorista è all'elica";
            quanto_ = av.fase >= Avieri::Fase::gira ? 1 : av.fase > Avieri::Fase::pronti ? 0.5 : 0;
            if (av.fase >= Avieri::Fase::gira) avanti("Gira. Ascoltatelo.");
            break;
        case P::tacchi: {
            double caldo = 1;
            for (int n = 0; n < v.quanti_motori(); ++n) caldo = std::min(caldo, v.motore_n(n).calore / (v.motore.rotativo ? 0.07 : 0.12));
            quanto_ = std::min(1.0, caldo), misura_ = caldo < 1 ? "il motore è ancora freddo" : "il motore è caldo";
            if (av.fase > Avieri::Fase::gira) {
                if (caldo < 0.95 && fase_ == 0) toglie(4, "via i tacchi col motore freddo"), fase_ = 1;
                if (av.fase >= Avieri::Fase::liberi) avanti();
            }
            break;
        }
        case P::bandiera: case P::ferma: {
            const V3 p = pali_[S(q.che == P::ferma ? 2 : static_cast<int>(q.a))];
            const double d = piano(v.pos, p), vel = norma(V3{v.vel.x, v.vel.y, 0});
            misura_ = f("%.0f m    %.0f km/h", d, vel * 3.6);
            if (vel > 0.55 * vs) toglie(1.5 * dt, "troppo svelti per un prato"), corregge("Più piano! Così si vola, non si rulla.");
            if (!v.a_terra && h > 2.4) toglie(4 * dt, "le ruote si sono staccate", 12), corregge("Giù! Gas chiuso.");
            if (q.che == P::bandiera) {
                quanto_ = std::clamp(1 - d / 110, 0.0, 1.0), peggio_ = peggio_ == 0 ? d : std::min(peggio_, d);
                if (d < q.b) avanti("Bene.");
                else if (peggio_ < 60 && d > peggio_ + 35) {
                    toglie(4, "bandierina mancata", 12), avanti("Troppo larga. Avanti con la prossima.");
                }
                if (norma(v.pos - b.partenza()) > 700) return fallisce("Siete usciti dal campo.");
            } else {
                quanto_ = std::clamp(1 - vel / 6, 0.0, 1.0);
                if (vel < 0.8) { if (d > q.a) toglie(std::min(8.0, (d - q.a) / 5), "fermi lontano dall'ultima bandierina"); avanti(); }
            }
            if (da_ > 240) return fallisce("Il prato non è così grande: la lezione è finita per l'ora.");
            break;
        }
        case P::stacca: {
            const double storto = std::abs(std::remainder(a.prua - b.prua(), 2 * PI));
            misura_ = f("%.0f km/h    fuori rotta di %.0f°", v.velocita * 3.6, storto / G2R), quanto_ = std::clamp(k, 0.0, 1.0);
            if (norma(v.vel) > (v.sull_acqua() ? 12 : 5) && storto > 0.20) toglie(2 * dt, "corsa storta", 8), corregge(std::remainder(a.prua - b.prua(), 2 * PI) > 0 ? "Piede destro!" : "Piede sinistro!");
            if (!v.a_terra && h > 6 + v.sulle_ruote()) {
                if (k < 1.0) toglie(3, "strappato da terra senza velocità");
                avanti("Vola. Non tirate, lasciatelo correre.");
            }
            if (da_ > 150) return fallisce("Il campo è finito prima.");
            break;
        }
        case P::sale:
            misura_ = f("%.0f m su %.0f", h, q.a) + f("    %.0f km/h", v.velocita * 3.6), quanto_ = std::clamp(h / q.a, 0.0, 1.0);
            if (k < 1.10) toglie(1.2 * dt, "troppo piano in salita", 8), corregge("Giù il muso, che qui si cade!");
            if (q.b > 0 && rollio > 22) toglie(1.5 * dt, "ali storte a bassa quota", 6), corregge("Ali pari, finché siete bassi.");
            if (v.a_terra && da_ > 3) return fallisce("Siete tornati giù.");
            if (h >= q.a) avanti("Bene.");
            if (da_ > 120 + q.a * 1.2) return fallisce("Troppo tempo.");
            break;
        case P::dritto: {
            const double dq = v.pos.z - quota0_;
            misura_ = f("quota %+.0f m    prua %+.0f°", dq, std::remainder(a.prua - prua0_, 2 * PI) / -G2R);
            if (std::abs(dq) > q.b || std::abs(std::remainder(a.prua - prua0_, 2 * PI)) > 0.21) toglie(1.5, "dritti e in quota: non ancora", 6), tiene_ = 0, quota0_ = v.pos.z, prua0_ = a.prua, corregge("Si ricomincia: dritti, e alla stessa quota.");
            tiene_ += dt, quanto_ = tiene_ / q.a;
            if (tiene_ >= q.a) avanti("Così.");
            break;
        }
        case P::cerchio: {
            const bool planata = tema == Tema::spento || (tema == Tema::brevetto && q.a == 0);     // in planata e in spirale la quota se ne va, ed è giusto
            if (fase_ == 0) {          // il giro comincia quando si è inclinati dalla parte giusta
                misura_ = f("inclinati di %.0f°", rollio);
                if (rollio > q.b && (q.a == 0 || (a.rollio < 0) == (q.a > 0))) fase_ = a.rollio < 0 ? 1 : -1, quota0_ = v.pos.z;
                else if (rollio > 15 && q.a != 0 && (a.rollio < 0) != (q.a > 0)) corregge(q.a > 0 ? "A sinistra, ho detto." : "A destra, ho detto.");
                break;
            }
            const double dq = v.pos.z - quota0_;
            if (gira * fase_ > 0) somma_ += std::abs(gira);
            quanto_ = std::min(1.0, somma_ / (2 * PI)), misura_ = f("girati %.0f°    inclinati di %.0f°", somma_ / G2R, rollio) + (planata ? "" : f("    quota %+.0f m", dq));
            if (rollio > q.c) toglie(dt, "troppo inclinati", 5), corregge("Troppo stretta.");
            if (rollio < 0.75 * q.b) toglie(0.6 * dt, "virata molle", 5), corregge("Più inclinati.");
            if (!planata && std::abs(dq) > 50) toglie(0.05 * dt * std::min(150.0, std::abs(dq) - 50) / 5, "quota persa o presa in virata", 8), corregge(dq < 0 ? "Perdete quota: un po' di barra indietro." : "Salite: mollate la barra.");
            if (k < 1.10) toglie(dt, "troppo piano in virata", 8), corregge("Velocità!");
            if (somma_ > 2 * PI) avanti("Bene. Raddrizzate.");
            if (da_ > (v.scheda().larga() ? 300 : 150)) return fallisce("Un giro non dura tanto.");
            break;
        }
        case P::spegne:
            misura_ = f("%.0f km/h", v.velocita * 3.6), quanto_ = std::clamp(da_ / 5, 0.0, 1.0);
            if (da_ > 3) v.comandi.contatto = false;
            if (da_ > 5 && !v.gira_qualcosa(45)) tiene_ += dt;
            if (da_ > 9) avanti("Silenzio. Adesso è un aliante.");
            break;
        case P::stalla:
            misura_ = f("%.0f km/h    incidenza %.0f°", v.velocita * 3.6, v.alfa / G2R), quanto_ = std::clamp((1.6 - k) / 0.6, 0.0, 1.0);
            if (v.comandi.manetta > 0.3 && da_ > 5) corregge("Il gas: chiuso.");
            tiene_ = v.alfa > 0.25 && v.comandi.manetta < 0.5 ? tiene_ + dt : std::max(0.0, tiene_ - dt);
            if (tiene_ > 0.25) avanti("Eccolo: avete sentito? Adesso giù il muso.");
            if (da_ > 90) return fallisce("Non ha stallato: ci vuole il gas chiuso e il muso alto.");
            break;
        case P::rimette:
            misura_ = f("%.0f km/h    persi %.0f m", v.velocita * 3.6, std::max(0.0, quota0_ - v.pos.z)), quanto_ = std::clamp((k - 0.9) / 0.4, 0.0, 1.0);
            if (k > 1.22 && rollio < 25 && v.vel.z > -6 && std::abs(v.alfa) < 0.20) tiene_ += dt; else tiene_ = 0;
            if (tiene_ > 1.0) {
                if (quota0_ - v.pos.z > q.a) toglie(std::min(8.0, (quota0_ - v.pos.z - q.a) / 25), "troppa quota per rimettersi");
                avanti("In volo di nuovo.");
            }
            if (da_ > 60) return fallisce("Non vi siete rimessi.");
            break;
        case P::avvita: {
            const double wz = v.q.ruota(v.w).z;
            const bool vite = v.alfa > 0.23 && std::abs(wz) > 0.9;
            misura_ = vite ? f("in vite: %.1f giri", somma_ / (2 * PI)) : f("%.0f km/h", v.velocita * 3.6);
            if (vite) somma_ += std::abs(wz) * dt;
            quanto_ = std::min(1.0, somma_ / (2 * PI * q.a));
            if (somma_ > 2 * PI * q.a) avanti("Fuori, adesso! Piede contrario, barra avanti.");
            else if (da_ > 75 || quota0_ - v.pos.z > 750) toglie(2, "la vite non è venuta"), avanti("Non vuole entrarci. Meglio per voi: raddrizzate.");
            if (h < 500) return fallisce("Troppo bassi per una vite. L'istruttore ha chiuso la lezione.");
            break;
        }
        case P::esce: {
            const double wz = std::abs(v.q.ruota(v.w).z);
            misura_ = f("persi %.0f m    %.0f km/h", std::max(0.0, quota0_ - v.pos.z), v.velocita * 3.6), quanto_ = std::clamp(1 - wz / 2, 0.0, 1.0);
            tiene_ = wz < 0.6 && k > 1.15 && v.vel.z > -8 && rollio < 40 ? tiene_ + dt : 0;
            if (tiene_ > 0.8) {
                if (const double persa = quota0_ - v.pos.z; persa > 450) toglie(std::min(8.0, (persa - 450) / 50), "uscita lenta dalla vite");
                avanti("Ne siete fuori.");
            }
            if (h < 60) return fallisce("Ancora in vite, e la terra è lì.");
            break;
        }
        case P::picchia: {
            const double vuole = q.a * v.scheda().storia.vmax_kmh;
            misura_ = f("%.0f km/h su %.0f", v.velocita * 3.6, vuole), quanto_ = std::clamp(v.velocita * 3.6 / vuole, 0.0, 1.0);
            if (v.velocita * 3.6 >= vuole) avanti("Adesso.");
            if (h < 350) return fallisce("Troppo bassi per le capriole.");
            break;
        }
        case P::giro: {
            const double tira = -v.w.y;            // il beccheggio, visto da chi è seduto dentro: la terra che passa sopra la testa
            somma_ = std::max(0.0, somma_ + tira * dt);
            misura_ = f("girati %.0f°    %.0f km/h", std::min(360.0, somma_ / G2R), v.velocita * 3.6), quanto_ = std::min(1.0, somma_ / (2 * PI));
            const V3 su = v.q.ruota({0, 0, 1});
            if (su.z < -0.6) fase_ = 1;
            if (fase_ == 1 && su.z > 0.75 && somma_ > 4.4) {
                const double storto = std::abs(std::remainder(a.prua - prua0_, 2 * PI));
                if (storto > 0.45) toglie(std::min(6.0, storto * 5), "usciti storti dal giro");
                avanti("Tutto intero. Velocità, di nuovo.");
            }
            if (da_ > 45) return toglie(8, "il giro non si è chiuso"), avanti("Non si è chiuso: ci voleva più velocità.");
            if (h < 200) return fallisce("Troppo bassi per le capriole.");
            break;
        }
        case P::rovescia: {
            const V3 su = v.q.ruota({0, 0, 1});
            if (su.z < -0.55) fase_ = 1;
            const double volti = std::abs(std::remainder(dir - prua0_, 2 * PI));
            misura_ = fase_ ? f("voltati di %.0f°", volti / G2R) : f("inclinati di %.0f°", rollio), quanto_ = fase_ ? 0.4 + 0.6 * volti / PI : 0.4 * rollio / 180;
            if (fase_ == 1 && volti > 2.6 && su.z > 0.6) avanti("Dalla parte da cui venivate. Bene.");
            if (da_ > 45) return toglie(8, "la rovesciata non è venuta"), avanti("Non è venuta. Rimettetevi in piano.");
            if (h < 200) return fallisce("Troppo bassi per le capriole.");
            break;
        }
        case P::capo: {
            if (corpo_ < 0 || z.corpi[S(corpo_)].lontano || z.corpi[S(corpo_)].a_terra) {
                corpo_ = -1;
                for (std::size_t i = 1; i < z.corpi.size(); ++i) if (const auto& c = z.corpi[i]; !c.lontano && !c.rottame && !c.a_terra && c.pilota.presente && norma(c.pos - v.pos) < 4000) corpo_ = static_cast<int>(i);
                if (corpo_ < 0) { if (da_ > 5) return fallisce("Il capo se n'è andato senza di voi."); break; }
            }
            const auto& c = z.corpi[S(corpo_)];
            const double d = norma(c.pos - v.pos);
            const bool dietro = punto(v.pos - c.pos, c.q.ruota({1, 0, 0})) < 5;
            if (d > q.b && d < q.c && dietro) tiene_ += dt, fuori_ = 0;
            else fuori_ += dt;
            if (d < 14) toglie(3 * dt, "addosso al capo", 10), corregge("Troppo vicino! Gas!");
            else if (fuori_ > 6) toglie(0.12 * dt, "fuori posto", 8), corregge(!dietro ? "Dietro, non davanti." : d > q.c ? "Vi lascia indietro: gas." : "Troppo sotto.");
            misura_ = f("%.0f m dal capo    %.0f secondi al posto", d, tiene_), quanto_ = std::min(1.0, tiene_ / q.a);
            if (tiene_ >= q.a) avanti();
            if (d > 2500 || da_ > 300) return fallisce("Avete perso il capo.");
            break;
        }
        case P::tiro: {
            for (; impatti_ < z.impatti.size(); ++impatti_) centri_ += !z.impatti[impatti_].scheggia && std::abs((z.impatti[impatti_].p - sagoma_).x) < 12 && piano(z.impatti[impatti_].p, sagoma_) < 6.5;
            int ora = 0;
            for (const auto& w : v.armi) if (!w.mobile) ora += w.colpi;
            const double d = norma(v.pos - sagoma_);
            misura_ = f("centri %.0f su %.0f", centri_, q.a) + f("    sagoma a %.0f m", d), quanto_ = std::min(1.0, centri_ / q.a);
            if (v.comandi.fuoco && d > 700 && d < 5000) toglie(0.5 * dt, "tiro da troppo lontano", 5), corregge("Da lì è fiato sprecato: più vicino.");
            if (h < 18 && d < 900) toglie(4 * dt, "richiamata troppo bassa", 8), corregge("SU!");
            if (centri_ >= q.a) {
                const double tirati = std::max(1, sparati_ - ora);
                if (!v.nastri_senza_fine && tirati > 200) toglie(std::min(8.0, (tirati - 200) / 35), "troppe cartucce per quei centri");
                avanti();
            } else if (ora <= 0) return fallisce("Finite le cartucce. " + f("Centri: %.0f.", centri_));
            if (da_ > 600) return fallisce("È passata l'ora, e la sagoma è ancora intera.");
            break;
        }
        case P::posa: {
            if (q.a > 0) v.comandi.contatto = false;
            const V3 t = b.t();
            const double d = piano(v.pos, t);
            misura_ = f(v.scheda().idro() ? "%.0f m dal punto    %.0f km/h" : "%.0f m dalla T    %.0f km/h", d, v.velocita * 3.6) + f("    %.0f m", std::max(0.0, h - v.sulle_ruote()));
            if (!v.a_terra) {
                quanto_ = std::clamp(0.7 * (1 - d / 2500), 0.0, 0.7), peggio_ = v.vel.z;
                if (fase_ == 1 && h > v.sulle_ruote() + 0.7) tiene_ += dt;      // un saltello non è un rimbalzo
                if (fase_ == 0 && h < 60 && k < 1.02 && h > 5) toglie(2 * dt, "troppo piano in finale", 6), corregge("Velocità, o si cade.");
                if (fase_ == 1 && tiene_ > 0.5 && somma_ < 4) somma_ += 1, tiene_ = 0, toglie(1.5, "rimbalzi", 6);
            } else {
                if (fase_ == 0) {
                    fase_ = 1;
                    if (d > 90) toglie(std::min(q.a > 0 ? 6.0 : 10.0, (d - 90) / 35), v.scheda().idro() ? "toccato lontano dalla base" : "toccato lontano dalla T");
                    if (peggio_ < -2.2) toglie(std::min(8.0, (-2.2 - peggio_) * 4), "toccato duro");
                    if (const double storto = std::cos(std::remainder(a.prua - b.prua(), 2 * PI)); storto < 0.3) toglie(6, "toccato col vento alle spalle o di fianco");
                }
                quanto_ = 0.7 + 0.3 * std::clamp(1 - norma(v.vel) / 20, 0.0, 1.0);
                fuori_ = norma(v.vel) < (v.sull_acqua() ? 3.0 : 0.8) ? fuori_ + dt : 0;      // sull'acqua fermi non si sta: si va col vento
                if (fuori_ > 1.0) {
                    if (d > 900) return fallisce(v.sull_acqua() ? "Interi, ma lontano dalla base: vi viene a prendere la motobarca." : "Interi, ma in mezzo ai campi: il carro per il recupero lo pagate voi.");
                    if (std::abs(a.beccheggio) > 0.6 || rollio > 35) return fallisce(v.scheda().idro() ? "L'aereo non è a galla come deve." : "L'aereo non è sulle ruote.");
                    avanti();
                }
            }
            if (da_ > 900) return fallisce("È finita la benzina, e anche la pazienza.");
            break;
        }
    }
}

// L'istruttore: niente trucchi, solo mani più vecchie
Comandi Lezione::mostra(Scena& z, Avieri& av) {
    Comandi c = guida(z, av);
    if (tema == Tema::spento && (n_ > 0 || da_ > 3)) c.contatto = false;
    return c;
}
Comandi Lezione::guida(Scena& z, Avieri& av) {
    auto& v = z.corpi[0];
    Comandi c = v.comandi;
    c.fuoco = false;
    if (base_ < 0 || !cominciata_ || finita_) return finita_ && !v.a_terra && base_ >= 0 && z.alto(v.pos) > 60 ? pilota_.comanda(v) : c;
    const Base& b = campo_di(z, base_);
    const Prova& q = prova();
    const Assetto a = assetto_di(v.q);
    const double vs = Automatico::stacco(v), k = v.velocita / vs, vmax = v.scheda().storia.vmax_kmh / 3.6;
    auto vola = [&](double prua, double quota, double vel) { pilota_.prua = prua, pilota_.quota = quota, pilota_.velocita = vel; return pilota_.comanda(v); };
    const double wz = v.q.ruota(v.w).z;
    auto in_vite = [&] { return std::abs(wz) > 0.6 && v.alfa > 0.17; };
    auto piede_contrario = [&] { c.manetta = 0, c.rollio = 0, c.beccheggio = -0.7, c.imbardata = wz > 0 ? 1.0 : -1.0; return c; };      // giri a sinistra: piede destro
    switch (q.che) {
        case P::contatto: case P::tacchi:
            c.rollio = c.imbardata = 0, c.beccheggio = 1, c.manetta = 0.25;
            if (av.fase == Avieri::Fase::pronti && av.da > 1.5) av.contatto();
            if (av.fase == Avieri::Fase::gira) {
                c.manetta = av.da < 4 ? 0.35 : av.da < 7 ? 1.0 : 0.25;
                if (av.da > 8 && quanto_ >= 1) av.via_i_tacchi();
            }
            return c;
        case P::bandiera: case P::ferma: {
            const V3 p = pali_[S(q.che == P::ferma ? 2 : static_cast<int>(q.a))] - v.pos;
            const double vel = norma(v.vel), dp = std::remainder(std::atan2(p.y, p.x) - a.prua, 2 * PI);
            c.beccheggio = 0.9, c.rollio = 0, c.imbardata = std::clamp(-dp * 2.2 + v.w.z * 1.0, -1.0, 1.0);
            c.manetta = q.che == P::ferma ? 0.0 : std::clamp((0.24 * vs - vel) * 0.25 + 0.20, 0.0, 0.7);
            c.contatto = q.che != P::ferma && !(v.motore.rotativo && vel > 0.26 * vs);      // coi rotativi il minimo non c'è: si leva e si rimette il contatto
            return c;
        }
        case P::stacca: return pilota_.decolla(v, b.prua(), terra(z, v.pos));
        case P::sale: return z.alto(v.pos) < 60 ? pilota_.decolla(v, b.prua(), terra(z, v.pos)) : vola(q.b > 0 ? b.prua() : b.prua() + 0.15 * std::floor(da_ / 12), q.a + 60, 1.45 * vs);
        case P::dritto: return vola(prua0_, quota0_, 0.85 * vmax);
        case P::cerchio: {
            const double verso = fase_ ? fase_ : q.a == 0 ? 1 : q.a, incl = (v.scheda().larga() ? 31 : q.b < 15 ? 25 : q.b > 45 ? 54 : 0.5 * (q.b + std::min(q.c, 45.0))) * G2R;
            const bool spento = tema == Tema::spento;
            pilota_.tieni_rollio = true, pilota_.rollio = -verso * incl;
            Comandi r = vola(a.prua, spento ? v.pos.z - 200 : quota0_, 0.9 * vmax);
            pilota_.tieni_rollio = false;
            if (spento) r.beccheggio = std::clamp(((-0.13 - 0.05 * (1.35 - k) * 10) - a.beccheggio) * 2.2 + v.w.y * 0.9, -0.6, 0.6);
            else if (q.b > 45) r.beccheggio = std::clamp(0.45 + (quota0_ - v.pos.z) * 0.012 - v.vel.z * 0.05 + v.w.y * 0.5 - std::max(0.0, v.alfa - 0.17) * 6, -0.4, 0.95), r.manetta = 1;
            return r;
        }
        case P::spegne: { Comandi r = vola(prua0_, v.pos.z - 40, 1.3 * vs); if (da_ > 3) r.beccheggio = std::clamp(((-0.12 - 0.5 * (1.35 - k)) - a.beccheggio) * 2.2 + v.w.y * 0.9, -0.6, 0.6); return r; }
        case P::stalla:
            c = vola(prua0_, v.pos.z, vs), c.manetta = 0, c.beccheggio = std::clamp(0.25 + da_ * 0.08, 0.0, 1.0);
            return c;
        case P::rimette: {
            if (in_vite()) return piede_contrario();
            Comandi r = vola(a.prua, v.pos.z + 20, 0.85 * vmax);
            r.manetta = 1;
            if (k < 1.25) r.beccheggio = std::clamp((-0.22 - a.beccheggio) * 2.0 + v.w.y, -0.6, 0.35);
            return r;
        }
        case P::avvita:
            c.manetta = 0, c.rollio = 0, c.beccheggio = std::clamp(0.20 + da_ * 0.05, 0.0, 0.5), c.imbardata = 0;
            if (fase_ == 0 && k < 1.15 && da_ > 1) fase_ = 1, fuori_ = da_;
            if (fase_ == 1) c.beccheggio = 1, c.imbardata = 1, c.rollio = 0.6;
            if (fase_ == 1 && da_ - fuori_ > 7 && somma_ < 0.5 && k > 1.7) fase_ = 2;          // è venuta una spirale, non una vite: ci si rimette e si riprova
            if (fase_ == 2) { c = vola(a.prua, v.pos.z + 40, 1.3 * vs); if (std::abs(a.rollio) < 0.2 && v.vel.z > -2) fase_ = 0; }
            return c;
        case P::esce: {
            if (in_vite()) return piede_contrario();
            Comandi r = vola(a.prua, v.pos.z + 20, 0.85 * vmax);
            r.beccheggio = k < 1.25 ? std::min(r.beccheggio, 0.0) : std::clamp(0.35 - std::max(0.0, std::abs(v.carico) - std::min(2.5, 0.40 * v.scheda().tirabile())) * 0.6 - std::max(0.0, v.alfa - 0.17) * 6, 0.0, 0.5);
            r.manetta = v.vel.z < -12 ? 0.0 : 0.9;
            return r;
        }
        case P::picchia: { Comandi r = vola(prua0_, v.pos.z - 300, vmax); r.manetta = 1, r.beccheggio = std::clamp((-0.42 - a.beccheggio) * 2.0 + v.w.y, -0.6, 0.6); return r; }
        case P::giro: {
            const V3 su = v.q.ruota({0, 0, 1}), lato = v.q.ruota({0, 1, 0});
            if (fase_ == 1 && su.z > 0.1) return c = vola(prua0_, v.pos.z + 20, vmax), c.manetta = 0.3, c;
            c.manetta = somma_ < 3.4 ? 1.0 : 0.2, c.imbardata = std::clamp(-v.beta * 2 + v.w.z * 0.5, -0.5, 0.5);
            c.rollio = std::clamp((su.z > 0 ? -lato.z : lato.z) * 1.5 - v.w.x * 0.6, -0.5, 0.5);      // ali pari: diritti da una parte, rovesciati dall'altra
            c.beccheggio = std::clamp(0.62 - std::max(0.0, v.alfa - 0.19) * 7 - std::max(0.0, v.carico - 3.6) * 0.5, 0.0, 0.9);
            return c;
        }
        case P::rovescia: {
            const V3 su = v.q.ruota({0, 0, 1});
            c.imbardata = 0, c.manetta = 0.6;
            if (tiene_ == 0) { c = vola(prua0_, v.pos.z + 60, vmax), c.beccheggio = 0.35; if (a.beccheggio > 0.15 || da_ > 5) tiene_ = 1; }      // prima un poco di muso in su, poi si gira
            else if (fase_ == 0) c.rollio = 1, c.beccheggio = su.z > 0.6 ? 0.1 : -0.05;
            else if (su.z > 0.25) c = vola(prua0_ + PI, v.pos.z + 10, vmax), c.manetta = 0.2;
            else c.rollio = std::clamp(su.z < 0.2 ? -v.w.x * 0.6 : v.q.ruota({0, 1, 0}).z * 1.2 - v.w.x * 0.6, -0.6, 0.6), c.manetta = 0, c.beccheggio = std::clamp(0.62 - std::max(0.0, v.alfa - 0.19) * 7 - std::max(0.0, v.carico - 3.4) * 0.5, 0.0, 0.9);
            return c;
        }
        case P::capo: {
            if (corpo_ < 0) return vola(prua0_, v.pos.z, 0.8 * vmax);
            const auto& l = z.corpi[S(corpo_)];
            const V3 av_ = unita(V3{l.vel.x, l.vel.y, 0}), posto = l.pos - av_ * 70, r = posto - v.pos, m = posto + l.vel * 3.0 - v.pos;
            const double avanti_ = punto(r, av_);
            Comandi s = vola(std::hypot(m.x, m.y) > 30 && avanti_ > -20 ? std::atan2(m.y, m.x) : std::atan2(l.vel.y, l.vel.x), l.pos.z - 3, norma(l.vel));
            s.manetta = std::clamp(0.62 + avanti_ * 0.010 + (norma(l.vel) - norma(v.vel)) * 0.09, 0.0, 1.0);
            return s;
        }
        case P::tiro: pilota_.quota = 330; return pilota_.mitraglia(v, sagoma_ + V3{0, 0, 0.3}, v.scheda().biposto() ? 480 : 330);
        case P::posa: return q.a > 0 ? pilota_.plana(v, z, &b) : pilota_.rientra(v, b);
    }
    return c;
}

// ---------------------------------------------------------------- il registro

namespace { std::string chiave(Lezione::Tema t, int aereo) { return std::string(Lezione::pagina(t).id) + " " + file_di(aereo); } }

Pagelle Pagelle::leggi(const std::string& dove) {
    Pagelle p;
    std::ifstream in(dove);
    for (std::string r; std::getline(in, r);) {
        std::istringstream s(r);
        std::string t, a;
        Riga q;
        if (s >> t >> a >> q.voto >> q.volte && t[0] != '#' && q.voto >= 0 && q.voto <= 30 && q.volte > 0) p.righe[t + " " + a] = q;
    }
    return p;
}
bool Pagelle::salva(const std::string& dove) const {
    if (dove.empty()) return true;
    return scrivi_intero(dove, [&](std::ofstream& o) {
        o << "# la scuola di volo: lezione, aereo, voto migliore in trentesimi, volte\n";
        for (const auto& [k, q] : righe) o << k << ' ' << q.voto << ' ' << q.volte << '\n';
    });
}
void Pagelle::segna(Lezione::Tema t, int aereo, int voto) { auto& q = righe[chiave(t, aereo)]; q.voto = std::max(q.voto, voto), ++q.volte; }
Pagelle::Riga Pagelle::di(Lezione::Tema t, int aereo) const { const auto i = righe.find(chiave(t, aereo)); return i == righe.end() ? Riga{} : i->second; }
int Pagelle::migliore(Lezione::Tema t) const {
    int m = 0;
    const std::string id = std::string(Lezione::pagina(t).id) + " ";
    for (const auto& [k, q] : righe) if (k.starts_with(id)) m = std::max(m, q.voto);
    return m;
}
bool Pagelle::aperta(Lezione::Tema t) const {
    if (t != Lezione::Tema::brevetto) return true;
    using T = Lezione::Tema;
    for (const T q : {T::rullaggio, T::decollo, T::virate, T::atterraggio, T::spento}) if (migliore(q) < Lezione::SUFFICIENTE) return false;
    return true;
}

}  // namespace kots
