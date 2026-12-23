#!/usr/bin/env python3
"""Gera index.html e en.html a partir de modelo.html e dos textos em JSON.
Uso: python3 pagina/gerar.py"""
import html, json, re
from pathlib import Path
AQUI = Path(__file__).resolve().parent
SITE = 'https://pedrocandeias.github.io/lant/'
PAGINAS = (('pt-PT', 'index.html', 'PT', 'Português', 'ligacoes.svg'), ('en-GB', 'en.html', 'EN', 'English', 'wiring.svg'))

def txt(s):
    s = html.escape(s)
    s = re.sub(r'\b(alongamento\.stl|base-toque\.stl|lant\.ino)\b', r'<code>\1</code>', s)
    return s.replace('ESP32Lamp', '<strong>ESP32Lamp</strong>')
par = lambda ps: '\n'.join(f'<p>{txt(p)}</p>' for p in ps)

for lingua, ficheiro, _, _, diagrama in PAGINAS:
    d = json.loads((AQUI / f'textos.{lingua}.json').read_text())
    js = lambda v: json.dumps(v, ensure_ascii=False)
    v = {
        'canonico': SITE + ('' if ficheiro == 'index.html' else ficheiro), 'diagrama': diagrama,
        'idiomas': ''.join(f'<a href="{f}" lang="{l}" hreflang="{l}" aria-label="{n}"{" aria-current=\"page\"" if l == lingua else ""}>{s}</a>' for l, f, s, n, _ in PAGINAS),
        'modos': ''.join(f'<div><h3>{txt(m["titulo"])}</h3><p>{txt(m["descricao"])}</p></div>' for m in d['luz']['modos']),
        'gestos': ''.join(f'<dt>{txt(a)}</dt><dd>{txt(b)}</dd>' for a, b in d['toque']['gestos']),
        'resultados': ''.join('<div><dt>{}</dt><dd>{}</dd></div>'.format(*(txt(x) for x in i.rstrip('.').split(' — '))) for i in d['testes']['resultados']['itens']),
        'passos': '\n'.join(f'<li><h3>{txt(p["titulo"])}</h3><p>{txt(p["texto"])}</p></li>' for p in d['montagem']['passos']),
        'app_passos': '\n'.join(f'<li><h3>{txt(a)}</h3><p>{txt(b)}</p></li>' for a, b in d['app']['passos']),
        'ficheiros': ''.join(f'<li><a href="{f["url"]}">{txt(f["texto"])}</a></li>' for f in d['montagem']['ficheiros']),
        'ficheiros_titulo': txt(d['navegacao']['ficheiros']),
        'cores_js': js(d['luz']['cores']), 'branco_js': js(d['abertura']['botao_branco']), 'cores_btn_js': js(d['abertura']['botao_cores']),
    }
    def valor(m):
        k = m[1]
        if k in v: return v[k]
        if k.endswith('.p'): return par(d[k[:-2]]['paragrafos'])
        o = d
        for x in k.split('.'): o = o[x]
        return html.escape(o) if re.search(r'alt|descricao|url|pagina', k) else txt(o)
    (AQUI.parent / ficheiro).write_text(re.sub(r'\{\{([\w.]+)\}\}', valor, (AQUI / 'modelo.html').read_text()))
    print('gerado', ficheiro)
