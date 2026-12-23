# Gera o modelo do candeeiro LANT (FCStd, STEP). Recriado a partir dos STL originais.
# Uso: freecad gerar_modelo.py      Altera os valores de P e volta a correr.
import os, math, FreeCAD as App, Part
from FreeCAD import Vector as V
AQUI = os.path.dirname(os.path.abspath(__file__))
P = {
 'nervuras': (24, 'número de nervuras do abajur'),
 'r_pico': (80.0, 'raio exterior do abajur'),
 'r_ponta': (2.5, 'raio da ponta das nervuras'),
 'r_vale_ext': (65.05, 'raio dos vales em baixo e em cima'),
 'r_vale_meio': (67.50, 'raio dos vales a meia altura'),
 'parede_abajur': (2.0, 'espessura do abajur'),
 'z_abajur': (60.0, 'altura a que o abajur começa'),
 'altura_abajur': (140.0, 'altura do abajur'),
 'r_colar': (58.6, 'raio exterior do colar roscado'),
 'passo': (3.0, 'passo da rosca M100'),
 'r_corpo': (49.88, 'raio exterior da base e do alongamento'),
 'r_interior': (44.65, 'raio interior'),
 'z_junta': (22.91, 'altura da junta entre base e alongamento'),
 'fundo': (3.0, 'espessura do fundo'),
 'z_postes': (186.82, 'topo dos postes da fita LED'),
 'r_poste': (5.0, 'raio dos postes'),
 'd_toque': (3.2, 'furo do parafuso M3 de toque (0 = sem furo)'),
 'ang_toque': (66.0, 'posição do furo de toque, em graus'),
 'z_toque': (13.0, 'altura do furo de toque'),
}
p = {k: v[0] for k, v in P.items()}
Z = V(0, 0, 1)
def cx(x0, x1, y0, y1, z0, z1): return Part.makeBox(x1-x0, y1-y0, z1-z0, V(x0, y0, z0))
def cil(r, z0, z1, x=0, y=0): return Part.makeCylinder(r, z1-z0, V(x, y, z0))
def pol(r, a, z=0): return V(r*math.cos(math.radians(a)), r*math.sin(math.radians(a)), z)
def rev(pts, a0, a1):
    """Perfil (r, z) rodado de a0 a a1 graus."""
    w = Part.makePolygon([V(r, 0, z) for r, z in pts+pts[:1]])
    s = Part.Face(w).revolve(V(), Z, a1-a0); s.rotate(V(), Z, a0); return s

# ---- abajur: uma nervura descrita por ponta circular e vale curvo
VALE = [(0, 67.25), (.95, 67.42), (1.87, 67.94), (2.72, 68.79), (3.62, 70.19), (4.36, 72.02), (4.95, 74.15), (5.39, 76.96)]
def nervura(rv, desvio, z):
    """Pontos de uma nervura, de vale a vale, com 'desvio' para dentro; rv é o raio do vale."""
    n = p['nervuras']; meio = 180.0/n; rc = p['r_pico']-p['r_ponta']; k = (rc-rv)/(80-2.5-67.25)
    lado = [pol(rv+(r-67.25)*k, a*24/n) for a, r in VALE]
    c = Part.BSplineCurve(); c.interpolate([V(q.x, -q.y, 0) for q in lado[:0:-1]]+lado)
    u0 = c.parameter(lado[0]); pts = []
    for i in range(11):
        u = u0+(c.LastParameter-u0)*i/10.0
        t = c.tangent(u)[0]; pts.append(c.value(u)+V(-t.y, t.x, 0)*desvio)
    rp = p['r_ponta']-desvio; o = pol(rc, meio); m = App.Rotation(Z, meio)
    ponta = [o+m.multVec(V(rp*math.cos(math.radians(a)), rp*math.sin(math.radians(a)), 0)) for a in (-70, -35, 0, 35, 70)]
    # a segunda metade é o espelho da primeira em relação ao eixo da ponta
    eixo = pol(1, meio); esp = lambda q: eixo*(2*q.dot(eixo))-q
    return [q+V(0, 0, z) for q in pts+ponta+[esp(q) for q in pts[::-1]]]
def corpo(d, z0, z1, rf):
    """Sólido nervurado de z0 a z1, desviado d para dentro, com arestas de raio rf."""
    za, h = p['z_abajur'], p['altura_abajur']
    rv = lambda z: p['r_vale_ext']+(p['r_vale_meio']-p['r_vale_ext'])*math.sin(math.pi*min(max((z-za)/h, 0), 1))**1.35
    canto = [(z0+rf*(1-math.sin(math.radians(a))), .96*rf*(1-math.cos(math.radians(a)))) for a in (90, 72, 54, 36, 18, 0)]
    trocos = [canto, [(z0+rf+(z1-z0-2*rf)*i/10.0, 0) for i in range(11)], [(z0+z1-z, i) for z, i in canto[::-1]]]
    ref = nervura(p['r_vale_meio'], d, 0); par = [0.0]
    for a, b in zip(ref, ref[1:]): par.append(par[-1]+(b-a).Length)
    def curva(z, i):
        c = Part.BSplineCurve(); c.interpolate(Points=nervura(rv(z), d+i, z), Parameters=par); return Part.Wire(c.toShape())
    faces, n = [], p['nervuras']
    def repetir(f): 
        r = []
        for j in range(n): g = f.copy(); g.rotate(V(), Z, j*360.0/n); r.append(g)
        return r
    for t, secs in enumerate(trocos):
        for f in Part.makeLoft([curva(z, i) for z, i in secs], False, t != 1).Faces: faces += repetir(f)
    for z, i in (trocos[0][0], trocos[2][-1]):
        faces.append(Part.Face(Part.Wire(Part.__sortEdges__([e for w in repetir(curva(z, i)) for e in w.Edges]))))
    c = Part.makeShell(faces); c.sewShape(.02); s = Part.Solid(c if c.ShapeType == 'Shell' else c.Shells[0])
    if s.Volume < 0: s.reverse()
    return s
def rosca(r0, r1, z0, voltas, larg_r0, larg_r1, fase):
    """Filete helicoidal trapezoidal entre r0 (enterrado) e r1."""
    h = Part.makeLongHelix(p['passo'], p['passo']*voltas, max(r0, r1)); h.translate(V(0, 0, z0))
    w = Part.makePolygon([V(r0, 0, z0-larg_r0/2), V(r1, 0, z0-larg_r1/2), V(r1, 0, z0+larg_r1/2), V(r0, 0, z0+larg_r0/2), V(r0, 0, z0-larg_r0/2)])
    s = Part.Wire(h).makePipeShell([w], True, True); s.rotate(V(), Z, fase); return s
def abajur():
    za, zt, e = p['z_abajur'], p['z_abajur']+p['altura_abajur'], p['parede_abajur']
    fora = corpo(0, za, zt, 2.5); dentro = corpo(e, za+e, zt-e, .5)
    # o colar é feito à parte e junta-se ao abajur já com a rosca aberta
    colar = cil(p['r_colar'], za, za+21.26).cut(cil(46.15, za-1, za+22)).cut(cil(48.73, za-1, za+20.2))
    corte = rosca(48.68, 50.41, za-1.75, 8, 2.52, .52, 0)
    colar = colar.cut(corte.cut(cil(60, za+20.2, za+40)))
    dentro = dentro.cut(cil(p['r_colar'], za, za+21.26))
    return fora.cut(dentro).cut(cil(p['r_colar']-.5, za-1, za+21.26)).fuse(colar)

# ---- base
CLIPES = (30, 127, -150, -53)          # ângulo onde começa cada clipe da baioneta
def base():
    R, Ri, zj, f = p['r_corpo'], p['r_interior'], p['z_junta'], p['fundo']
    s = cil(R, 0, zj).cut(cil(Ri, f, zj+1))
    for a in CLIPES:
        s = s.fuse(rev([(39.88, f-.5), (Ri+.2, f-.5), (Ri+.2, zj), (44.25, zj), (44.25, 27.91), (39.88, 27.91)], a, a+30.1))
        s = s.fuse(rev([(44, 23.95), (44.25, 24.2), (46.75, 26.7), (46.75, 27.91), (44, 27.91)], a+.5, a+12))
    # janela USB e baía do módulo de carga
    s = s.cut(cx(-60, -46.3, -7.03, 6.97, f, 10.6)).cut(cx(-46.3, -41, -15.03, 14.47, f, 12.22))
    for y0, y1 in ((8.47, 10.47), (-10.53, -9.03)): s = s.fuse(cx(-46.3, -15, y0, y1, f-.5, 6))
    for y0, y1 in ((5.47, 8.5), (-9.1, -5.53)): s = s.fuse(cx(-46.3, -44.3, y0, y1, f-.5, 6))
    for x0, x1, z in ((-36.3, -34.3, 4.5), (-26.3, -24.3, 4.5), (-16.3, -15, 4)): s = s.fuse(cx(x0, x1, -9.05, 8.5, f-.5, z))
    # interruptor
    s = s.cut(cx(46.28, 60, -12, 12, f, 18)).fuse(cx(38, 46.3, -9.05, 9.05, f-.5, 19.15))
    s = s.cut(cx(30, 60, -7, 7, 6, 14.5)).cut(cx(30, 44.65, -7, 7, 14, 16.15))
    # canal da bateria 18650
    s = s.fuse([cx(-12, -10, -40, 40, f-.5, 25), cx(-10, -2, 38, 40, f-.5, 25), cx(-10, -2, -40, -38, f-.5, 25), cx(11, 13, -40, 40, f-.5, 25)])
    # pontes do suporte do ESP32
    for x0 in (-20, 16): s = s.fuse(cx(x0, x0+4, -28, 23, f-.5, 43.35).cut(cx(x0-1, x0+5, -23.15, 18.72, 0, 33.35)))
    for x, y in ((-29, 24), (30, -23)): s = s.fuse(cil(p['r_poste'], f-.5, p['z_postes'], x, y))
    if p['d_toque']:                    # ponto de toque: parafuso metálico ligado ao ESP32
        a = p['ang_toque']
        s = s.cut(Part.makeCylinder(p['d_toque']/2, 12, pol(42, a, p['z_toque']), pol(1, a)))
    return s.removeSplitter()

def alongamento():
    R, Ri, zj, za = p['r_corpo'], p['r_interior'], p['z_junta'], p['z_abajur']
    s = cil(R, zj, za).fuse(cil(48.155, za-1, za+20))
    s = s.fuse(rosca(48.1, R, za-1.42, 8, 2.46, .43, 0).cut(cil(60, za-10, za)).cut(cil(60, za+20, za+40)))
    s = s.cut(cil(Ri, zj-1, za+21))
    for a in CLIPES:                    # entrada e rampa de cada clipe
        s = s.cut(rev([(44, zj-1), (47.15, zj-1), (47.15, 27.91), (44, 27.91)], a+.3, a+13))
        s = s.cut(rev([(44, 23.65), (Ri, 24.2), (47.15, 26.7), (47.15, 27.91), (44, 27.91)], a+12.9, a+25.5))
    return s

def suporte():
    s = cx(-23.5, 23.5, -28.93, 24.07, 26, 46.35).cut(cx(-21, 21, -40, 40, 20, 43.35))
    for m in (1, -1):
        f = Part.Face(Part.makePolygon([V(m*21.2, -20.85, 26), V(m*21, -20.85, 26), V(m*18, -20.85, 30), V(m*18, -20.85, 32.9), V(m*21.2, -20.85, 32.9), V(m*21.2, -20.85, 26)]))
        s = s.fuse(f.extrude(V(0, 36.63, 0))).cut(cx(min(m*11.5, m*14.2), max(m*11.5, m*14.2), -28, 23, 40, 50))
    return s.removeSplitter()

if __name__ in ('__main__', 'gerar_modelo'):
    doc = App.newDocument('LANT'); t = doc.addObject('Spreadsheet::Sheet', 'Parametros')
    for i, (k, (v, d)) in enumerate(P.items(), 1): t.set('A%d' % i, k); t.set('B%d' % i, str(v)); t.set('C%d' % i, d)
    for n, f in (('base', base), ('alongamento', alongamento), ('abajur', abajur), ('suporte-esp32', suporte)):
        s = f(); o = doc.addObject('Part::Feature', n.replace('-', '_')); o.Shape = s; o.Label = n
        s.exportStep(os.path.join(AQUI, n+'.step'))
        print('PECA', n, s.isValid(), len(s.Solids), 'vol %.1f' % (s.Volume/1000), s.BoundBox)
    doc.recompute(); doc.saveAs(os.path.join(AQUI, 'lant.FCStd'))
