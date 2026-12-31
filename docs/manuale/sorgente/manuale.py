#!/usr/bin/env python3
# Il manuale in PDF: python3 docs/manuale/sorgente/manuale.py
# Testi in manuale.md e guida_en.md; schede degli aerei, obiettivi e tasti vengono dai dati e dal codice del gioco. Impagina Chromium, senza rete.
import html, pathlib, re, subprocess, sys, tempfile, tomllib
QUI = pathlib.Path(__file__).resolve().parent; RADICE = QUI.parents[2]; IMG = RADICE / "docs/immagini"
VERSIONE = re.search(r"project\(ali-di-rame VERSION ([\d.]+)", (RADICE / "engine/CMakeLists.txt").read_text()).group(1)
e = html.escape

def riga(t):                                        # grassetto, tasti, collegamenti
    t = e(t, quote=False)
    t = re.sub(r"`([^`]+)`", r"<kbd>\1</kbd>", t)
    t = re.sub(r"\*\*([^*]+)\*\*", r"<b>\1</b>", t)
    t = re.sub(r"(?<!\w)\*([^*]+)\*(?!\w)", r"<i>\1</i>", t)
    return re.sub(r"\[([^\]]+)\]\((http[^)]+)\)", r'<a href="\2">\1</a>', t)

def figura(nomi, dida):
    im = "".join(f'<img src="{(IMG / n.strip()).as_uri()}">' for n in nomi.split(","))
    for n in nomi.split(","): assert (IMG / n.strip()).exists(), n
    return f'<figure class="n{len(nomi.split(","))}">{im}<figcaption>{riga(dida)}</figcaption></figure>'

SCHEDE = [   # file, immagine, abitacolo, chi lo volava
 ("nieuport11","nieuport11","cabina_nieuport"),("nieuport27","nieuport27","cabina_nieuport27"),("hanriot_hd1","hanriot_hd1","cabina_hanriot"),("spad7","spad7","cabina_spad"),("spad13","spad13","cabina_spad13"),("sopwith_camel","sopwith_camel","cabina_camel"),
 ("albatros_d3_oef153","albatros_d3","cabina_albatros"),("albatros_d5","albatros_d5","cabina_albatros_d5"),("aviatik_d1","aviatik_d1","cabina_aviatik"),("phonix_d1","phonix_d1","cabina_phonix"),("phonix_d2","phonix_d2","cabina_phonix_d2"),
 ("saml_s2","saml_s2","cabina_saml"),("pomilio_pe","pomilio_pe","cabina_pomilio"),("sia7b","sia7b","cabina_sia"),("sp3","sp3","cabina_sp3"),("re8","re8","cabina_re8"),("bristol_f2b","bristol","cabina_bristol"),("sva5","sva5","cabina_sva5"),("brandenburg_c1","brandenburg_c1","cabina_brandenburg"),("ufag_c1","ufag_c1","cabina_ufag"),("phonix_c1","phonix_c1","cabina_phonix_c"),("dfw_c5","dfw_c5","cabina_dfw"),("caproni_ca3","caproni_ca3","cabina_caproni"),("brandenburg_c1_notte","brandenburg_notte","fari_atterraggio"),("aeg_g4","aeg","cabina_aeg"),("gotha_g4","gotha","cabina_gotha"),("voisin_sit","voisin","cabina_voisin"),("macchi_m5","macchi_m5","cabina_macchi_m5"),("brandenburg_w18","brandenburg_w18","cabina_brandenburg_w18"),("lohner_l","lohner_l","cabina_lohner_l")]

def num(x): return f"{x:.0f}"
def aereo(nome, testo):
    f, im, cab = next(s for s in SCHEDE if s[0] == nome)
    d = tomllib.loads((RADICE / f"data/aerei/{f}.toml").read_text()); st, lim, mot = d["storia"], d["limiti"], d["motore"]
    quanti = len(d.get("gruppi", [])) or 1; quanti = {"caproni_ca3": 3, "aeg_g4": 2, "gotha_g4": 2}.get(f, 1)
    armi = ", ".join(f"{a['nome']} ({a['colpi']}{', a richiesta' if a.get('facoltativa') else ''})" for a in d["armi"])
    s = [("Motore", (f"{quanti} × " if quanti > 1 else "") + re.sub(r" \d+ CV$", "", mot["nome"]) + f", {num(mot['cavalli'])} CV"), ("Velocità", f"{num(st['vmax_kmh'])} km/h"), ("Tangenza", f"{num(st['tangenza'])} m"),
         ("A " + num(st["salita"][-1 if len(st['salita']) < 3 else 1][0]) + " m in", "{:.0f} min {:02.0f} s".format(*divmod(st["salita"][-1 if len(st['salita']) < 3 else 1][1], 60))),
         ("Carico di rottura", f"{lim['rottura_g']:.1f} g".replace(".", ",")), ("Picchiata, rottura", f"{num(lim['picchiata_rottura_kmh'])} km/h"), ("Benzina", f"{num(d['masse']['benzina_l'])} litri"), ("Armi (colpi)", armi)]
    t = "".join(f"<tr><th>{e(a)}</th><td>{e(b)}</td></tr>" for a, b in s)
    return f'<section class="aereo"><h3>{e(d["nome"])}</h3><div class="due"><img src="{(IMG/(im+".png")).as_uri()}"><img src="{(IMG/(cab+".png")).as_uri()}"></div><div class="sch"><table>{t}</table><div>{"".join(f"<p>{riga(p)}</p>" for p in testo)}</div></div></section>'

def obiettivi():
    cpp = (RADICE / "engine/nucleo/src/obiettivi.cpp").read_text()
    gr = re.findall(r'"([^"]+)"', re.search(r"G\{([^}]*)\}", cpp).group(1)); r = {i: [] for i in range(len(gr))}
    for n, t, g, met in re.findall(r'^\s+\{"\w+", "([^"]+)", "([^"]+)", (\d), .*, (\d)(?:, \w+)?\},', cpp, re.M): r[int(g)].append((n, t))
    tot = sum(map(len, r.values()))
    return tot, "".join(f'<h3>{e(gr[i])}</h3><div class="obi">' + "".join(f"<p><b>{e(n)}</b> {e(t)}</p>" for n, t in v) + "</div>" for i, v in r.items())

def corpo(md):
    righe = md.split("\n"); out, i, indice = [], 0, []
    def chiudi(tag, xs): out.append(f"<{tag}>" + "".join(f"<li>{riga(x)}</li>" for x in xs) + f"</{tag}>")
    while i < len(righe):
        r = righe[i]
        if r.startswith("# "): indice.append(r[2:]); out.append(f'<h1 id="c{len(indice)}"><span>{len(indice)}</span>{riga(r[2:])}</h1>')
        elif r.startswith("## "): out.append(f"<h2>{riga(r[3:])}</h2>")
        elif r.startswith("### "): out.append(f"<h3>{riga(r[4:])}</h3>")
        elif r.startswith("!["): m = re.match(r"!\[(.*)\]\((.*)\)", r); out.append(figura(m[2], m[1]))
        elif r.startswith("@aereo "):
            t = []; n = r[7:].strip()
            while i + 1 < len(righe) and righe[i+1].strip(): i += 1; t.append(righe[i])
            out.append(aereo(n, t))
        elif r.strip() == "@obiettivi":
            n, h = obiettivi(); assert n == 136, n; out.append(h)
        elif r.startswith("> "): out.append(f'<aside>{riga(r[2:])}</aside>')
        elif r.startswith("|"):
            t = []
            while i < len(righe) and righe[i].startswith("|"): t.append([c.strip() for c in righe[i].strip("|").split("|")]); i += 1
            i -= 1; out.append("<table><thead><tr>" + "".join(f"<th>{riga(c)}</th>" for c in t[0]) + "</tr></thead><tbody>" + "".join("<tr>" + "".join(f"<td>{riga(c)}</td>" for c in x) + "</tr>" for x in t[2:]) + "</tbody></table>")
        elif re.match(r"- |\d+\. ", r):
            tag = "ul" if r[0] == "-" else "ol"; xs = []
            while i < len(righe) and re.match(r"- |\d+\. ", righe[i]): xs.append(re.sub(r"^(- |\d+\. )", "", righe[i])); i += 1
            i -= 1; chiudi(tag, xs)
        elif r.strip(): out.append(f"<p>{riga(r)}</p>")
        i += 1
    return "\n".join(out), indice

CSS = """
@page{size:A4;margin:17mm 17mm 18mm;@bottom-center{content:counter(page);font:9pt 'Liberation Sans Narrow','Nimbus Sans Narrow',sans-serif;color:#7a5a3a}}
@page:first{margin:0;@bottom-center{content:none}}
*{box-sizing:border-box}html{-webkit-print-color-adjust:exact}body{margin:0;font:10.2pt/1.46 'P052','Liberation Serif',serif;color:#231c14;hyphens:auto}
h1,h2,h3,th,.cop,figcaption,nav,kbd{font-family:'Liberation Sans Narrow','Nimbus Sans Narrow',sans-serif}
h1{break-after:avoid;font-size:25pt;line-height:1.1;margin:13mm 0 5mm;padding-bottom:2.5mm;border-bottom:1.2mm double #a35a2c;color:#3a2413}h1 span{display:inline-block;min-width:13mm;color:#a35a2c}
h2{font-size:14.5pt;margin:6mm 0 1.5mm;color:#7c3a18;break-after:avoid}h3{font-size:12pt;margin:4mm 0 1mm;color:#3a2413;break-after:avoid}
p{margin:0 0 2.2mm;orphans:3;widows:3}ul,ol{margin:0 0 3mm;padding-left:5.5mm}li{margin-bottom:.9mm}
table{border-collapse:collapse;width:100%;margin:1mm 0 4mm;font-size:9.4pt;line-height:1.32}th{text-align:left;color:#7c3a18}td,th{padding:1mm 2mm 1mm 0;border-bottom:.2mm solid #cdb694;vertical-align:top}tr{break-inside:avoid}thead th{border-bottom:.5mm solid #a35a2c}
kbd{font-size:.92em;background:#efe3cb;border:.2mm solid #b99c72;border-radius:.8mm;padding:0 1.1mm;white-space:nowrap}
figure{margin:2mm 0 4mm;break-inside:avoid;text-align:center}figure img{width:58%;border:.3mm solid #3a2413}figure.n2{display:flex;flex-wrap:wrap;gap:2%}figure.n2 img{width:49%}figure.n2 figcaption{width:100%}img{image-rendering:auto}figcaption{font-size:9pt;color:#6b5237;margin-top:1mm}
aside{background:#f4ead4;border-left:1.2mm solid #a35a2c;padding:2mm 3mm;margin:2mm 0 4mm;break-inside:avoid}
.aereo{break-inside:avoid;margin:0 0 5mm;padding-top:1mm}.aereo h3{font-size:15pt;margin:0 0 1.5mm;color:#7c3a18}.due{display:flex;gap:2%}.due img{width:49%;border:.3mm solid #3a2413}.sch{display:grid;grid-template-columns:76mm 1fr;gap:6mm;margin-top:2mm}.sch table{font-size:8.8pt;margin:0}.sch th{white-space:nowrap}
.obi{columns:2;column-gap:8mm;column-fill:balance;font-size:9pt;line-height:1.3}.obi p{break-inside:avoid;margin:0 0 1.2mm}
.cop{height:297mm;background:#2b1a10;color:#f1e2c4;text-align:center;padding:24mm 14mm 0;position:relative}.cop img.e{width:46mm}.cop b{display:block;font-size:50pt;line-height:1;margin:7mm 0 3mm;color:#e6a868;letter-spacing:.5mm}.cop i{display:block;font-style:normal;font-size:16pt;margin-bottom:9mm}.cop img.f{width:100%;border:.8mm solid #a35a2c}.cop small{display:block;font-size:11pt;margin-top:8mm;color:#cdb694}
nav{break-before:page;break-after:page;padding-top:4mm}h1:has(+p+.aereo),nav+h1{break-before:page;margin-top:0}nav h2{font-size:22pt;margin:0 0 6mm}nav a{display:flex;gap:4mm;color:#231c14;text-decoration:none;font-size:12.5pt;padding:1.5mm 0;border-bottom:.2mm solid #cdb694}nav a span{color:#a35a2c;min-width:8mm}
a{color:#7c3a18}
"""
def pagina(md, lingua, sotto, tipo, titolo_indice):
    c, ind = corpo(md); nav = "".join(f'<a href="#c{i+1}"><span>{i+1}</span>{e(t)}</a>' for i, t in enumerate(ind))
    cop = f'<div class="cop"><img class="e" src="{(RADICE/"engine/piattaforma/emblema/ali-di-rame-256.png").as_uri()}"><b>ALI DI RAME</b><i>{sotto}</i><img class="f" src="{(IMG/"hanriot_hd1.png").as_uri()}"><small>{tipo}<br>{VERSIONE}</small></div>'
    return f'<!DOCTYPE html><html lang="{lingua}"><meta charset="utf-8"><title>Ali di Rame, {tipo}</title><style>{CSS}</style>{cop}<nav><h2>{titolo_indice}</h2>{nav}</nav>{c}</html>'

def stampa(h, nome):
    with tempfile.TemporaryDirectory() as d:
        f = pathlib.Path(d, "m.html"); f.write_text(h)
        subprocess.run(["chromium", "--headless=new", "--disable-gpu", "--no-first-run", f"--user-data-dir={d}/p", "--no-pdf-header-footer", "--generate-pdf-document-outline", f"--print-to-pdf={QUI.parent/nome}", f.as_uri()], check=True, stderr=subprocess.DEVNULL)
    print(nome)
stampa(pagina((QUI / "manuale.md").read_text(), "it", "Simulatore di volo della Grande Guerra<br>Fronte italiano, 1917–1918", "Manuale", "Che cosa c'è dentro"), "Ali di Rame - Manuale (italiano).pdf")
stampa(pagina((QUI / "guida_en.md").read_text(), "en", "A Great War flight simulator<br>Italian front, 1917–1918", "Quick guide", "Contents"), "Ali di Rame - Quick guide (English).pdf")
