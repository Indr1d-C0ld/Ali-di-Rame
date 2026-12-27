#include "grafica/caratteri.hpp"

#include "nucleo/dati.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "grafica/tela.hpp"

namespace kots {

std::vector<char32_t> decodifica_utf8(std::string_view s) {
    std::vector<char32_t> out;
    for (std::size_t i = 0; i < s.size();) {
        const auto b = static_cast<unsigned char>(s[i]);
        int n = b < 0x80 ? 0 : (b >> 5) == 0x6 ? 1 : (b >> 4) == 0xe ? 2 : (b >> 3) == 0x1e ? 3 : -1;
        if (n < 0 || i + static_cast<std::size_t>(n) >= s.size() + (n == 0 ? 1 : 0)) {   // byte non valido: «?»
            out.push_back(U'?');
            ++i;
            continue;
        }
        char32_t c = n == 0 ? b : static_cast<char32_t>(b & (0x3f >> n));
        for (int k = 1; k <= n; ++k) c = (c << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3f);
        if (c == 0x2026) out.insert(out.end(), 3, U'.');              // i puntini: non tutti i caratteri li hanno in un segno solo
        else out.push_back(c);
        i += static_cast<std::size_t>(n) + 1;
    }
    return out;
}

Carattere Carattere::carica(const std::string& percorso) {
    std::ifstream f(dati::strada(percorso), std::ios::binary);
    if (!f) throw std::runtime_error("impossibile aprire " + percorso);
    const std::vector<std::uint8_t> b{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    std::size_t p = 0;
    auto serve = [&](std::size_t n) {
        if (p + n > b.size()) throw std::runtime_error(percorso + ": file troncato");
    };
    serve(11);
    if (b[0] != 'F' || b[1] != 'N' || b[2] != 'T' || b[3] != '2') throw std::runtime_error(percorso + ": non è FNT2");
    Carattere c;
    c.altezza_ = b[4];
    c.interlinea_ = b[5];
    c.spazio_ = b[6];
    c.spaziatura_ = b[7];
    c.monospazio_ = b[8];
    const int n = b[9] | (b[10] << 8);
    p = 11;
    for (int i = 0; i < n; ++i) {
        serve(7);
        const char32_t cp = static_cast<char32_t>(b[p] | (b[p + 1] << 8) | (b[p + 2] << 16) | (b[p + 3] << 24));
        Glifo g;
        g.w = b[p + 4];
        g.h = b[p + 5];
        g.riga = static_cast<std::int8_t>(b[p + 6]);
        p += 7;
        const std::size_t byte = static_cast<std::size_t>((g.w + 7) / 8) * static_cast<std::size_t>(g.h);
        serve(byte);
        g.bit.assign(b.begin() + static_cast<std::ptrdiff_t>(p), b.begin() + static_cast<std::ptrdiff_t>(p + byte));
        p += byte;
        c.glifi_.emplace(cp, std::move(g));
    }
    // il circonflesso di «Rhône» non è nei file: si compone dalla lettera grave, cambiando l'accento
    static const std::pair<char32_t, std::pair<char32_t, char32_t>> TETTO[]{{U'â', {U'a', U'à'}}, {U'ê', {U'e', U'è'}}, {U'î', {U'i', U'ì'}}, {U'ô', {U'o', U'ò'}}, {U'û', {U'u', U'ù'}}};
    for (const auto& [nuovo, da] : TETTO) {
        const auto base = c.glifi_.find(da.first), grave = c.glifi_.find(da.second);
        if (c.glifi_.contains(nuovo) || base == c.glifi_.end() || grave == c.glifi_.end()) continue;
        Glifo g = grave->second;
        const int sopra = base->second.riga - g.riga;            // le righe dell'accento
        if (sopra < 2 || g.w < 3) continue;
        const std::size_t riga = static_cast<std::size_t>((g.w + 7) / 8);
        std::fill(g.bit.begin(), g.bit.begin() + static_cast<std::ptrdiff_t>(riga * static_cast<std::size_t>(sopra)), std::uint8_t{0});
        auto punto = [&](int x, int y) { if (x >= 0 && x < g.w && y >= 0 && y < sopra) g.bit[static_cast<std::size_t>(y) * riga + static_cast<std::size_t>(x / 8)] |= static_cast<std::uint8_t>(0x80 >> (x % 8)); };
        const int alto = std::max(0, sopra - 3), m = (g.w - 1) / 2;
        punto(m, alto), punto(g.w / 2, alto), punto(m - 1, alto + 1), punto(g.w / 2 + 1, alto + 1);
        c.glifi_.emplace(nuovo, std::move(g));
    }
    // i nomi dell'impero: ungheresi, cechi, polacchi, croati. Gli accenti che mancano si disegnano sopra la lettera nuda, alti quanto quelli che ci sono
    struct Segnata { char32_t nuovo, nuda; char segno; };
    static constexpr Segnata SEGNATE[]{{U'á', U'a', '/'}, {U'í', U'i', '/'}, {U'ó', U'o', '/'}, {U'ú', U'u', '/'}, {U'ý', U'y', '/'}, {U'ć', U'c', '/'}, {U'ń', U'n', '/'}, {U'ś', U's', '/'}, {U'ź', U'z', '/'}, {U'ő', U'o', '"'}, {U'ű', U'u', '"'},
                                       {U'č', U'c', 'v'}, {U'š', U's', 'v'}, {U'ž', U'z', 'v'}, {U'ě', U'e', 'v'}, {U'ř', U'r', 'v'}, {U'ň', U'n', 'v'}, {U'ů', U'u', 'o'}, {U'ë', U'e', ':'}, {U'ł', U'l', 'x'}, {U'ç', U'c', ','},
                                       {U'Á', U'A', '/'}, {U'Í', U'I', '/'}, {U'Ó', U'O', '/'}, {U'Ú', U'U', '/'}, {U'Ś', U'S', '/'}, {U'Ő', U'O', '"'}, {U'Č', U'C', 'v'}, {U'Š', U'S', 'v'}, {U'Ž', U'Z', 'v'}, {U'Ř', U'R', 'v'}, {U'Ł', U'L', 'x'}};
    for (const auto& [nuovo, nuda, segno] : SEGNATE) {
        const auto base = c.glifi_.find(nuda), alta = c.glifi_.find(nuda >= U'a' ? U'è' : U'È');
        if (c.glifi_.contains(nuovo) || base == c.glifi_.end()) continue;
        const Glifo& nudo = base->second;
        const int su = segno == 'x' || segno == ',' || alta == c.glifi_.end() ? 0 : std::clamp(nudo.riga - alta->second.riga, 2, 4), giu = segno == ',' ? 2 : 0;
        Glifo g;
        g.w = static_cast<std::uint8_t>(std::max<int>(nudo.w, segno == 'x' ? nudo.w + 1 : segno == '/' ? 2 : 3)), g.h = static_cast<std::uint8_t>(nudo.h + su + giu), g.riga = static_cast<std::int8_t>(nudo.riga - su);
        const int riga = (g.w + 7) / 8, prima = (nudo.w + 7) / 8, dx = (g.w - nudo.w) / 2;
        g.bit.assign(static_cast<std::size_t>(riga * g.h), std::uint8_t{0});
        auto punto = [&](int x, int y) { if (x >= 0 && x < g.w && y >= 0 && y < g.h) g.bit[static_cast<std::size_t>(y * riga + x / 8)] |= static_cast<std::uint8_t>(0x80 >> (x % 8)); };
        for (int y = 0; y < nudo.h; ++y)
            for (int x = 0; x < nudo.w; ++x)
                if (nudo.bit[static_cast<std::size_t>(y * prima + x / 8)] & (0x80 >> (x % 8)))
                    if (!(nuda == U'i' && y < 2 && nudo.h > 6)) punto(x + dx, y + su);       // la i accentata perde il puntino
        const int m = (g.w - 1) / 2, y0 = std::max(0, su - 3);
        switch (segno) {
            case '/': punto(m + 1, y0), punto(m, y0 + 1); break;
            case '"': punto(m, y0), punto(m - 1, y0 + 1), punto(m + 2, y0), punto(m + 1, y0 + 1); break;
            case 'v': punto(m - 1, y0), punto(m + 1, y0), punto(m, y0 + 1); break;
            case 'o': punto(m, y0), punto(m - 1, y0 + (su > 2)), punto(m + 1, y0 + (su > 2)), punto(m, y0 + 2 * (su > 2)); break;
            case ':': punto(m - 1, y0), punto(m + 1, y0); break;
            case 'x': punto(0, g.h / 2 + 1), punto(1, g.h / 2), punto(2, g.h / 2 - 1); break;
            default: punto(m, g.h - 2), punto(m - 1, g.h - 1); break;
        }
        c.glifi_.emplace(nuovo, std::move(g));
    }
    // lo stampino non ha maiuscole accentate: si compongono qui, coi segni grossi come le aste
    if (percorso.find("stampino") != std::string::npos) {
        static constexpr Segnata GROSSE[]{{U'Ö', U'O', ':'}, {U'Ü', U'U', ':'}, {U'Ä', U'A', ':'}, {U'Ô', U'O', '^'}, {U'À', U'A', '`'}, {U'È', U'E', '`'}, {U'Ì', U'I', '`'}, {U'Ò', U'O', '`'}, {U'Ù', U'U', '`'}, {U'É', U'E', '/'}};
        for (const auto& [nuovo, nuda, segno] : GROSSE) {
            const auto base = c.glifi_.find(nuda);
            if (c.glifi_.contains(nuovo) || base == c.glifi_.end()) continue;
            const Glifo& nudo = base->second;
            const int s = c.altezza_ >= 22 ? 3 : 2, su = s * 2, w = std::max<int>(nudo.w, 3 * s), riga = (w + 7) / 8, prima = (nudo.w + 7) / 8, dx = (w - nudo.w) / 2;
            Glifo g;
            g.w = static_cast<std::uint8_t>(w), g.h = static_cast<std::uint8_t>(nudo.h + su), g.riga = static_cast<std::int8_t>(nudo.riga - su);
            g.bit.assign(static_cast<std::size_t>(riga * g.h), std::uint8_t{0});
            auto punto = [&](int x, int y) { if (x >= 0 && x < w && y >= 0 && y < g.h) g.bit[static_cast<std::size_t>(y * riga + x / 8)] |= static_cast<std::uint8_t>(0x80 >> (x % 8)); };
            auto quadro = [&](int x, int y, int l, int h) { for (int j = 0; j < h; ++j) for (int i = 0; i < l; ++i) punto(x + i, y + j); };
            for (int y = 0; y < nudo.h; ++y)
                for (int x = 0; x < nudo.w; ++x)
                    if (nudo.bit[static_cast<std::size_t>(y * prima + x / 8)] & (0x80 >> (x % 8))) punto(x + dx, y + su);
            const int m = w / 2;
            if (segno == ':') quadro(m - s - s / 2, 0, s, s), quadro(m + s / 2, 0, s, s);
            else if (segno == '^') quadro(m - s / 2, 0, s, 1), quadro(m - s / 2 - 1, 1, s + 2, 1), quadro(m - s / 2 - 2, 2, s, 1), quadro(m - s / 2 + 2, 2, s, 1);
            else for (int y = 0; y < s + 1; ++y) quadro(m - s / 2 + (segno == '/' ? s / 2 - y : y - s / 2), y, s, 1);
            c.glifi_.emplace(nuovo, std::move(g));
        }
    }
    // nei GOST l'ordinale femminile è un trattino illeggibile e il cubo manca: si disegnano qui
    if (percorso.find("gost") != std::string::npos) {
        auto disegno = [&](char32_t cp, std::initializer_list<const char*> righe) {
            Glifo g;
            g.w = static_cast<std::uint8_t>(std::char_traits<char>::length(*righe.begin())), g.h = static_cast<std::uint8_t>(righe.size()), g.riga = 0;
            for (const char* r : righe) {
                std::uint8_t b8 = 0;
                for (int x = 0; x < g.w; ++x) if (r[x] == '#') b8 |= static_cast<std::uint8_t>(0x80 >> x);
                g.bit.push_back(b8);
            }
            c.glifi_[cp] = std::move(g);
        };
        if (c.altezza_ <= 7) disegno(U'ª', {".##", "#.#", ".##", "...", "###"}), disegno(U'³', {"##.", "..#", ".#.", "..#", "##."});
        else if (c.altezza_ <= 10) disegno(U'ª', {".###", "#..#", "#..#", ".###", "....", "####"}), disegno(U'³', {"##.", "..#", ".#.", "..#", "##."});
        else disegno(U'ª', {".####", "#...#", "#...#", ".####", ".....", "#####"}), disegno(U'³', {"###.", "...#", ".##.", "...#", "...#", "###."});
    }
    return c;
}

// le lettere cirilliche che hanno una sorella latina uguale: dove il carattere non le ha si scrivono con quella (0.76, le sigle russe della cabina)
static char32_t latina_uguale(char32_t c) {
    switch (c) {
        case U'А': return U'A'; case U'В': return U'B'; case U'Е': return U'E'; case U'К': return U'K'; case U'М': return U'M';
        case U'Н': return U'H'; case U'О': return U'O'; case U'Р': return U'P'; case U'С': return U'C'; case U'Т': return U'T';
        case U'У': return U'Y'; case U'Х': return U'X';
        default: return 0;
    }
}

const Carattere::Glifo* Carattere::glifo(char32_t c) const {
    if (const auto it = glifi_.find(c); it != glifi_.end()) return &it->second;
    if (const char32_t l = latina_uguale(c))
        if (const auto it = glifi_.find(l); it != glifi_.end()) return &it->second;
    if (const auto it = glifi_.find(U'?'); it != glifi_.end()) return &it->second;
    return nullptr;
}

int Carattere::avanzamento(char32_t c) const {
    if (c == U' ') return monospazio_ ? monospazio_ : spazio_;
    if (monospazio_) return monospazio_;
    const Glifo* g = glifo(c);
    return g ? g->w + spaziatura_ : spazio_;
}

int Carattere::misura(std::string_view testo) const {
    int w = 0;
    for (const char32_t c : decodifica_utf8(testo)) w += avanzamento(c);
    return testo.empty() || monospazio_ ? w : w - spaziatura_;
}

Carattere::Ingombro Carattere::ingombro(std::string_view testo) const {
    int x = 0, x0 = 0, x1 = -1, y0 = 0, y1 = -1;
    for (const char32_t c : decodifica_utf8(testo)) {
        if (c != U' ')
            if (const Glifo* g = glifo(c)) {
                const int dx = monospazio_ ? (monospazio_ - g->w) / 2 : 0;
                for (int yy = 0; yy < g->h; ++yy)
                    for (int xx = 0; xx < g->w; ++xx)
                        if (g->acceso(xx, yy)) {
                            const int px = x + dx + xx, py = g->riga + yy;
                            if (x1 < x0) x0 = x1 = px, y0 = y1 = py;
                            x0 = std::min(x0, px), x1 = std::max(x1, px), y0 = std::min(y0, py), y1 = std::max(y1, py);
                        }
            }
        x += avanzamento(c);
    }
    if (x1 < x0) return {};
    return {x0, y0, x1 - x0 + 1, y1 - y0 + 1};
}

int Carattere::disegna(Tela& t, int x, int y, std::string_view testo, std::uint8_t colore, Allinea a,
                       std::optional<std::uint8_t> ombra) const {
    if (a == Allinea::destra) x -= misura(testo);
    else if (a == Allinea::centro) x -= misura(testo) / 2;
    for (const char32_t c : decodifica_utf8(testo)) {
        if (c != U' ') {
            if (const Glifo* g = glifo(c)) {
                const int dx = monospazio_ ? (monospazio_ - g->w) / 2 : 0;
                for (int pass = ombra ? 0 : 1; pass < 2; ++pass) {
                    const int o = pass == 0 ? 1 : 0;
                    const std::uint8_t col = pass == 0 ? *ombra : colore;
                    for (int yy = 0; yy < g->h; ++yy)
                        for (int xx = 0; xx < g->w; ++xx)
                            if (g->acceso(xx, yy)) t.pixel(x + dx + xx + o, y + g->riga + yy + o, col);
                }
            }
        }
        x += avanzamento(c);
    }
    return x;
}

}  // namespace kots
