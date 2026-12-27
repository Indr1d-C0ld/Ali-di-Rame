#!/usr/bin/env python3
"""Dalle fotografie d'archivio alle stampe del libro.

    python3 -I foto.py <cartella degli originali> <cartella del gioco>

Gli originali (01.jpg … 24.jpg) si prendono da Wikimedia Commons agli indirizzi di foto.json e non stanno nel progetto.
Qui si tolgono i bordi della scansione, si riduce, si porta in bianco e nero e si tira il contrasto: nient'altro, nessun ritocco
a quello che si vede. Il viraggio in seppia lo fa il gioco, con la sua tavolozza. Scrive anche CREDITI.md.
"""
import hashlib, json, os, sys
from PIL import Image, ImageFilter, ImageOps

Image.MAX_IMAGE_PIXELS = 60_000_000
LATO = 1120                      # il lato lungo: ingrandita si guarda anche da vicino
QUI = os.path.dirname(os.path.abspath(__file__))
# numero: (nome nel gioco, taglio in parti della larghezza e dell'altezza)
FOTO = {
    1: ('hanriot_caporetto', (0, 0, 1, 1)), 2: ('albatros_brumowski', (0, 0, 1, 1)), 3: ('saml_1534', (0, 0.02, 1, 1)), 4: ('brandenburg_phoenix', (0.008, 0.01, 0.985, 0.98)),
    5: ('fiat_a12bis', (0.0, 0.0, 1, 1)), 6: ('rotativo_sezionato', (0.115, 0, 0.83, 1)), 7: ('schwarzlose_tiro', (0, 0, 1, 1)), 8: ('schwarzlose_contraerea', (0, 0, 1, 1)),
    9: ('mitraglieri_piave', (0.005, 0.005, 0.995, 0.995)), 10: ('pezzo_contraereo', (0.006, 0.01, 1, 1)), 11: ('contraerea_riva', (0.005, 0.005, 0.99, 1)), 12: ('colonna_18bl', (0, 0, 1, 1)),
    13: ('drachen_cormons', (0, 0, 1, 1)), 14: ('ponte_piave', (0, 0, 1, 1)), 15: ('passerella_schermata', (0.02, 0.17, 1, 1)), 16: ('piave_posizioni', (0.008, 0.30, 0.60, 0.95)),
    17: ('susegana', (0.005, 0.005, 0.99, 1)), 18: ('susegana_chiesa', (0.012, 0.005, 0.975, 0.972)), 19: ('squadriglia_91', (0.012, 0.018, 0.988, 0.982)), 20: ('baracca_ruffo', (0, 0, 1, 1)),
    21: ('brumowski', (0, 0, 1, 1)), 22: ('pergine', (0.42, 0.30, 0.99, 0.69)), 23: ('avvistatori_gradiscutta', (0.005, 0.005, 0.985, 1)), 24: ('fotografare_kolomea', (0, 0, 1, 1)),
}
CHIARA = {15: 0.72, 22: 0.62}    # la passerella e Pergine sono quasi nere: si aprono un poco, come sotto l'ingranditore
LICENZE = {'Public domain': 'pubblico dominio', 'CC BY 2.5': '[CC BY 2.5](https://creativecommons.org/licenses/by/2.5/)', 'CC BY 4.0': '[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)', 'CC BY-SA 4.0': '[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)'}


def main(da, a):
    voci = {v['n']: v for v in json.load(open(os.path.join(QUI, 'foto.json'), encoding='utf-8'))}
    os.makedirs(a, exist_ok=True)
    righe = []
    for n, (nome, (x0, y0, x1, y1)) in FOTO.items():
        v, p = voci[n], os.path.join(da, f'{n:02d}.jpg')
        if not os.path.exists(p):
            print('manca', p)
            continue
        if hashlib.sha1(open(p, 'rb').read()).hexdigest() != v['sha1']:
            sys.exit(f'{p}: non è il file di foto.json')
        f = Image.open(p).convert('L')
        f = f.crop((round(x0 * f.width), round(y0 * f.height), round(x1 * f.width), round(y1 * f.height)))
        k = LATO / max(f.size)
        f = f.resize((round(f.width * k), round(f.height * k)), Image.LANCZOS)
        f = ImageOps.autocontrast(f, cutoff=(0.6, 0.6))
        if n in CHIARA:
            f = f.point([round(255 * (i / 255) ** CHIARA[n]) for i in range(256)])
        if k < 1:
            f = f.filter(ImageFilter.UnsharpMask(1.1, 70, 2))
        f.save(os.path.join(a, nome + '.bmp'))
        pagina = 'https://commons.wikimedia.org/wiki/File:' + v['file'].replace(' ', '_').replace('(', '%28').replace(')', '%29')
        righe.append(f"| `{nome}.bmp` | {v['titolo']} | {v['chi']} | {v['quando']} | {LICENZE[v['lic']]} | [pagina]({pagina}) |")
    with open(os.path.join(a, 'CREDITI.md'), 'w', encoding='utf-8') as c:
        c.write("# Le fotografie d'archivio\n\nVengono tutte da Wikimedia Commons, scaricate il 24/12/2026. Di ognuna si sono tolti i bordi della scansione, si è ridotta la misura, si è passati al bianco e nero e si è tirato il contrasto; le stampe di Pergine e della passerella schermata, quasi nere, sono state schiarite; "
                "il viraggio in seppia lo fa il gioco. Quello che si vede non è stato ritoccato. Le versioni ridotte seguono la licenza dell'originale, che non è la GPL del programma.\n\n"
                "| File | Che cosa si vede | Autore o archivio | Data | Licenza | Originale |\n|---|---|---|---|---|---|\n" + '\n'.join(righe) + '\n')
    print(len(righe), 'fotografie,', sum(os.path.getsize(os.path.join(a, x)) for x in os.listdir(a)) // 1024, 'KB')


main(sys.argv[1], sys.argv[2])
