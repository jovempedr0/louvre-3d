#!/usr/bin/env python3
"""
gltf_para_obj.py - converte o modelo do Louvre (glTF do Sketchfab) no .obj que o programa le.

O modelo vem em 49 pedacos espaciais (Object_0..48) que nao correspondem as partes do museu.
Aqui cada triangulo vai para a parte cuja regiao (retangulo no chao + faixa de altura)
contem o centro dele; o que nao cai em nenhuma regiao vira "entorno".

Uso (de dentro de projetoFinal/):
  python3 tools/gltf_para_obj.py ~/Downloads/the_louvre assets/louvre            # gera o .obj
  python3 tools/gltf_para_obj.py ~/Downloads/the_louvre /tmp/mapa.png --mapa     # vista de cima com as regioes

Saida: louvre.obj, louvre.mtl e a textura (reduzida para --textura px).
Modelo: "THE LOUVRE" por PeeJaa, https://sketchfab.com/3d-models/the-louvre-ba3832a7b1d64c94bffd0692ca63b5a2
(licenca Sketchfab Standard).
"""
import argparse
import json
import math
import os
import struct
import sys

# Coordenadas ja recentradas (ver CENTRO): x para a direita, z para baixo no mapa, y para cima.
# Cada parte: nome no .obj, retangulo (xmin, xmax, zmin, zmax), altura minima do centro do
# triangulo (para separar o predio do chao da praca) e se e vidro.
# A ordem importa: a primeira regiao que contem o triangulo fica com ele.
# Medido no mapa de alturas (--mapa --area): o chao da praca fica em y = 0.
PARTES = [
    {'nome': 'piramide',          'ret': (-15, 21, -18, 18),   'ymin': 0.3, 'vidro': True},
    {'nome': 'piramide_menor_1',  'ret': (-5, 9, -52, -38),    'ymin': 0.3},   # norte
    {'nome': 'piramide_menor_2',  'ret': (41, 55, -7, 7),      'ymin': 0.3},   # leste
    {'nome': 'piramide_menor_3',  'ret': (-4, 10, 38, 52),     'ymin': 0.3},   # sul
    {'nome': 'pavillon_horloge',  'ret': (126, 155, -12, 12),  'ymin': 1.0},
    {'nome': 'ala_sully',         'ret': (120, 165, -75, 75),  'ymin': 1.0},
    {'nome': 'ala_richelieu',     'ret': (-88, 122, -142, -58), 'ymin': 1.0},
    {'nome': 'ala_denon',         'ret': (-88, 124, 60, 140),  'ymin': 1.0},
    {'nome': 'cour_napoleon',     'ret': (-88, 120, -58, 60)},   # o chao da praca
]

CENTRO = (-135.0, 33.5, -51.0)   # ponto do modelo original que vira a origem: meio da piramide, no chao
ANGULO = 20.5                    # graus em volta de y para deixar as alas paralelas ao eixo x (1 unidade = 1 m)
RETANGULO_FUNDO = (-75, 200, -160, 150)    # o palacio (a oeste de x = -75 ja comeca a margem do Sena, 36 m abaixo)
PISO_AMOSTRA = (-60, -30, 20, 40)          # trecho de piso liso da Cour Napoleon, para a cor do fundo
PRACA = (-88, 120, -58, 60)                 # Cour Napoleon: onde os cacos do chao sao apagados
ESTATUA = (-68, -50, 8, 28)                 # estatua equestre de Luis XIV, preservada
RAIO_MAX = 300.0           # triangulos alem disso (no plano xz) sao descartados: a cidade em volta pesa e nao aparece

TIPOS = {5126: ('f', 4), 5125: ('I', 4), 5123: ('H', 2), 5121: ('B', 1)}
NCOMP = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}


def ler_accessor(g, binario, i):
    """Le um accessor do glTF como lista de tuplas (ou de numeros, se escalar)."""
    a = g['accessors'][i]
    bv = g['bufferViews'][a['bufferView']]
    fmt, tam = TIPOS[a['componentType']]
    n = NCOMP[a['type']]
    passo = bv.get('byteStride', tam * n)
    base = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
    s = struct.Struct('<' + fmt * n)
    out = [s.unpack_from(binario, base + k * passo) for k in range(a['count'])]
    return [v[0] for v in out] if n == 1 else out


def mat_mult(a, b):
    """Produto de matrizes 4x4 em ordem coluna (como o glTF guarda)."""
    return [sum(a[r + 4 * k] * b[k + 4 * c] for k in range(4)) for c in range(4) for r in range(4)]


def mat_no(n):
    if 'matrix' in n:
        return list(n['matrix'])
    # shortcut: o modelo do Sketchfab so usa 'matrix'; TRS nao e suportado
    if any(k in n for k in ('translation', 'rotation', 'scale')):
        sys.exit('erro: no com translation/rotation/scale nao suportado')
    return [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]


def aplicar(m, p, w):
    x, y, z = p
    return (m[0] * x + m[4] * y + m[8] * z + m[12] * w,
            m[1] * x + m[5] * y + m[9] * z + m[13] * w,
            m[2] * x + m[6] * y + m[10] * z + m[14] * w)


def carregar(pasta):
    """Devolve (vertices, normais, uvs, triangulos, pedaco_de_cada_triangulo, caminho_da_textura)
    em coordenadas do mundo. "Pedaco" e o indice do mesh do glTF (Object_N)."""
    g = json.load(open(os.path.join(pasta, 'scene.gltf')))
    binario = open(os.path.join(pasta, g['buffers'][0]['uri']), 'rb').read()
    V, N, T, F, P = [], [], [], [], []

    def visitar(i, pai):
        no = g['nodes'][i]
        m = mat_mult(pai, mat_no(no))
        if 'mesh' in no:
            for p in g['meshes'][no['mesh']]['primitives']:
                at = p['attributes']
                base = len(V)
                V.extend(aplicar(m, v, 1) for v in ler_accessor(g, binario, at['POSITION']))
                N.extend(aplicar(m, v, 0) for v in ler_accessor(g, binario, at['NORMAL']))
                T.extend(ler_accessor(g, binario, at['TEXCOORD_0']))
                idx = ler_accessor(g, binario, p['indices'])
                F.extend((base + idx[k], base + idx[k + 1], base + idx[k + 2]) for k in range(0, len(idx), 3))
                P.extend([no['mesh']] * (len(idx) // 3))
        for c in no.get('children', []):
            visitar(c, m)

    for r in g['scenes'][g.get('scene', 0)]['nodes']:
        visitar(r, [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1])
    textura = os.path.join(pasta, g['images'][0]['uri'])
    return V, N, T, F, P, textura


def _mais_perto_no_segmento(p, a, b):
    """Ponto do segmento ab mais perto de p."""
    ab = [b[k] - a[k] for k in range(3)]
    n = sum(x * x for x in ab)
    t = 0.0 if n == 0 else max(0.0, min(1.0, sum((p[k] - a[k]) * ab[k] for k in range(3)) / n))
    return tuple(a[k] + t * ab[k] for k in range(3))


def blocos(V, F, pedaco, minimo):
    """Divide cada pedaco nos blocos soltos dele (triangulos ligados por aresta). Devolve um id
    (pedaco, ordem) por triangulo: blocos com pelo menos `minimo` triangulos ganham ordem 0, 1, 2...
    do maior para o menor; os menores (cacos soltos) ficam juntos com a ultima ordem.
    Assim a costura tambem fecha fendas DENTRO de um pedaco, entre blocos grandes dele."""
    from collections import Counter
    chave = lambda p: (round(p[0], 3), round(p[1], 3), round(p[2], 3))
    pai = list(range(len(F)))

    def raiz(x):
        while pai[x] != x:
            pai[x] = pai[pai[x]]
            x = pai[x]
        return x

    dono = {}
    for k, f in enumerate(F):
        for a, b in ((f[0], f[1]), (f[1], f[2]), (f[2], f[0])):
            e = (pedaco[k], frozenset((chave(V[a]), chave(V[b]))))
            if e in dono:
                pai[raiz(k)] = raiz(dono[e])
            else:
                dono[e] = k
    tam = Counter(raiz(k) for k in range(len(F)))
    ordem, proximo = {}, Counter()
    for r, n in sorted(tam.items(), key=lambda rn: -rn[1]):
        if n >= minimo:
            c = pedaco[r]
            ordem[r] = proximo[c]
            proximo[c] += 1
    return [(pedaco[k], ordem.get(raiz(k), proximo[pedaco[k]])) for k in range(len(F))]


def costurar(V, F, pedaco, raio=2.5, minimo_bloco=300):
    """Fecha as frestas entre pedacos: o modelo vem em pedacos cortados pelo Simplygon e as
    bordas de pedacos vizinhos nao se encontram (0,5 a 5 m de fresta; o ceu aparece por elas).
    1a passada: cada vertice de borda vai para o ponto mais proximo (ate `raio`) de uma ARESTA de
       borda de um pedaco de indice menor. So um lado se mexe: se os dois andassem um para o
       outro, so trocariam de lugar e a fresta continuaria.
    2a passada: os vertices de borda do lado que ficou parado vao para as arestas (ja movidas)
       do outro lado. Isso fecha a fenda em "T" que sobra quando um lado tem um vertice no meio
       da borda e o outro nao.
    Antes, cada pedaco e dividido nos seus blocos soltos grandes (ver blocos()), porque ha fendas
    dentro de um mesmo pedaco, entre dois blocos dele.
    Altera V; devolve quantos vertices moveu."""
    from collections import Counter, defaultdict
    chave = lambda p: (round(p[0], 3), round(p[1], 3), round(p[2], 3))
    pedaco = blocos(V, F, pedaco, minimo_bloco)
    uso = Counter()
    for k, f in enumerate(F):
        for a, b in ((f[0], f[1]), (f[1], f[2]), (f[2], f[0])):
            uso[(pedaco[k], frozenset((chave(V[a]), chave(V[b]))))] += 1
    arestas = defaultdict(list)   # pedaco -> arestas usadas por um triangulo so (a borda)
    pos = defaultdict(dict)       # pedaco -> chave original -> posicao atual
    for (c, e), n in uso.items():
        if n == 1 and len(e) == 2:
            a, b = tuple(e)
            arestas[c].append((a, b))
            pos[c][a] = a
            pos[c][b] = b
    cel = lambda x: int(math.floor(x / raio))

    def passada(aceita):
        grade = defaultdict(list)
        for c, lista in arestas.items():
            for a, b in lista:
                pa, pb = pos[c][a], pos[c][b]
                for i in range(cel(min(pa[0], pb[0])), cel(max(pa[0], pb[0])) + 1):
                    for j in range(cel(min(pa[2], pb[2])), cel(max(pa[2], pb[2])) + 1):
                        grade[(i, j)].append((c, a, b))
        novos = {}
        for c, pontos in pos.items():
            for k, p in pontos.items():
                melhor, dmin = None, raio
                for i in (cel(p[0]) - 1, cel(p[0]), cel(p[0]) + 1):
                    for j in (cel(p[2]) - 1, cel(p[2]), cel(p[2]) + 1):
                        for c2, a, b in grade.get((i, j), ()):
                            if not aceita(c, c2):
                                continue
                            q = _mais_perto_no_segmento(p, pos[c2][a], pos[c2][b])
                            d = math.dist(p, q)
                            if d < dmin:
                                melhor, dmin = q, d
                if melhor and dmin > 1e-9:
                    novos[(c, k)] = melhor
        for (c, k), q in novos.items():
            pos[c][k] = q

    passada(lambda c, c2: c2 < c)
    passada(lambda c, c2: c2 > c)

    pedaco_do_vertice = {}
    for k, f in enumerate(F):
        for i in f:
            pedaco_do_vertice[i] = pedaco[k]
    movidos = 0
    for i, c in pedaco_do_vertice.items():
        q = pos[c].get(chave(V[i]))
        if q is not None and q != chave(V[i]):
            V[i] = q
            movidos += 1
    return movidos


def remover_cacos(V, F, pedaco, praca, maximo=50, preservar=()):
    """Apaga os cacos: blocos soltos (triangulos ligados por aresta) com ate `maximo` triangulos que
    ficam inteiros dentro da `praca` (x0, x1, z0, z1). Sao os espelhos d'agua mal capturados, que
    viram estilhacos no chao. Blocos com o centro dentro de um retangulo de `preservar` ficam
    (as piramides menores e a estatua tambem sao blocos pequenos). Onde o caco some aparece o
    chao ou o fundo com a cor do piso. Devolve (F, pedaco) sem os cacos."""
    chave = lambda p: (round(p[0], 3), round(p[1], 3), round(p[2], 3))
    pai = list(range(len(F)))

    def raiz(x):
        while pai[x] != x:
            pai[x] = pai[pai[x]]
            x = pai[x]
        return x

    dono = {}
    for k, f in enumerate(F):
        for a, b in ((f[0], f[1]), (f[1], f[2]), (f[2], f[0])):
            e = frozenset((chave(V[a]), chave(V[b])))
            if e in dono:
                pai[raiz(k)] = raiz(dono[e])
            else:
                dono[e] = k
    grupos = {}
    for k in range(len(F)):
        grupos.setdefault(raiz(k), []).append(k)
    dentro = lambda x, z, r: r[0] <= x <= r[1] and r[2] <= z <= r[3]
    apagar = set()
    for ks in grupos.values():
        if len(ks) > maximo:
            continue
        pts = [V[i] for k in ks for i in F[k]]
        if not all(dentro(p[0], p[2], praca) for p in pts):
            continue
        cx = sum(p[0] for p in pts) / len(pts)
        cz = sum(p[2] for p in pts) / len(pts)
        if any(dentro(cx, cz, r) for r in preservar):
            continue
        apagar.update(ks)
    manter = [k for k in range(len(F)) if k not in apagar]
    return [F[k] for k in manter], [pedaco[k] for k in manter]


def remover_subsolo(V, F, pedaco, praca, ymin=-1.2):
    """Dentro da praca, apaga os triangulos com o centro abaixo de `ymin`: pedacos do saguao
    embaixo da piramide e do fundo dos espelhos d'agua que a fotogrametria pegou mal e que
    atravessam o piso como estilhacos. O piso fica em ~-0,4 m e os espelhos em ~-0,3 m.
    Devolve (F, pedaco) sem eles."""
    x0, x1, z0, z1 = praca
    manter = []
    for k, f in enumerate(F):
        cx, cy, cz = (sum(V[i][j] for i in f) / 3 for j in range(3))
        if not (x0 <= cx <= x1 and z0 <= cz <= z1 and cy < ymin):
            manter.append(k)
    return [F[k] for k in manter], [pedaco[k] for k in manter]


def nivelar_praca(V, N, F, praca, preservar, ymin=-1.2, ymax=0.6):
    """O chao da praca e plano (piso em ~-0,36 m, espelhos d'agua em ~-0,3 m), mas a fotogrametria
    deixa os triangulos dele tortos: cada um pega uma luz e aparecem quinas. Todo triangulo com o
    centro entre `ymin` e `ymax` dentro da praca (e fora de `preservar`) vai para a mesma altura
    (a mediana dos centros) com a normal para cima. A textura da foto continua igual.
    Altera V e N; devolve a altura usada."""
    x0, x1, z0, z1 = praca
    dentro = lambda x, z, r: r[0] <= x <= r[1] and r[2] <= z <= r[3]
    rentes = []
    for k, f in enumerate(F):
        cx, cy, cz = (sum(V[i][j] for i in f) / 3 for j in range(3))
        if dentro(cx, cz, praca) and ymin < cy < ymax and not any(dentro(cx, cz, r) for r in preservar):
            rentes.append((k, cy))
    if not rentes:
        return 0.0
    y = sorted(cy for _, cy in rentes)[len(rentes) // 2]
    for k, _ in rentes:
        for v in F[k]:
            V[v] = (V[v][0], y, V[v][2])
            N[v] = (0, 1, 0)
    return y


def achatar_piso(V, N, F, praca, preservar, celula=4, densidade=15):
    """Os espelhos d'agua mal capturados viram trechos de piso com triangulos pequenos demais
    (~1200 em 18 x 18 m, contra ~70 num piso limpo), cheios de pontas. A praca e dividida em
    celulas de `celula` m; numa celula com `densidade` ou mais triangulos pequenos (< 1,5 m2)
    rentes ao chao, os vertices deles descem para a altura mediana desses triangulos e as normais
    viram para cima (senao cada caco recebe uma luz e o trecho continua parecendo estilhacado):
    as pontas somem e a textura da foto continua igual (trocar por um remendo liso deixava quadrados de cor
    chapada aparecendo de cima). Celulas que encostam num retangulo de `preservar` ficam.
    Altera V; devolve quantas celulas achatou."""
    from collections import defaultdict
    x0, x1, z0, z1 = praca
    cacos = defaultdict(list)
    for k, f in enumerate(F):
        a, b, c = (V[i] for i in f)
        cx, cy, cz = ((a[j] + b[j] + c[j]) / 3 for j in range(3))
        if not (x0 <= cx <= x1 and z0 <= cz <= z1 and -2 < cy < 3):
            continue
        u = [b[j] - a[j] for j in range(3)]
        w = [c[j] - a[j] for j in range(3)]
        area = math.sqrt((u[1] * w[2] - u[2] * w[1]) ** 2 + (u[2] * w[0] - u[0] * w[2]) ** 2
                         + (u[0] * w[1] - u[1] * w[0]) ** 2) / 2
        if area < 1.5:
            cacos[(math.floor(cx / celula), math.floor(cz / celula))].append((k, cy))
    n = 0
    for (i, j), lista in cacos.items():
        r = (i * celula, (i + 1) * celula, j * celula, (j + 1) * celula)
        if len(lista) < densidade:
            continue
        if any(r[0] < p[1] and p[0] < r[1] and r[2] < p[3] and p[2] < r[3] for p in preservar):
            continue
        ys = sorted(y for _, y in lista)
        y = ys[len(ys) // 2]
        for k, _ in lista:
            for v in F[k]:
                V[v] = (V[v][0], y, V[v][2])
                N[v] = (0, 1, 0)
        n += 1
    return n


def fundo(V, N, T, ret, uv):
    """Plano horizontal meio metro abaixo do ponto mais baixo dentro do retangulo (x0, x1, z0, z1),
    com a cor do piso (todos os vertices no mesmo uv). Nao esconde nada do modelo, so aparece pelas
    fendas que a costura nao fecha (fendas dentro de um mesmo pedaco). Acrescenta 4 vertices em
    V/N/T e devolve os 2 triangulos (virados para cima)."""
    x0, x1, z0, z1 = ret
    y = min(v[1] for v in V if x0 <= v[0] <= x1 and z0 <= v[2] <= z1) - 0.5
    base = len(V)
    V.extend([(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)])
    N.extend([(0, 1, 0)] * 4)
    T.extend([uv] * 4)
    return [(base, base + 3, base + 2), (base, base + 2, base + 1)]


def piramide_limpa(V, N, T, faces):
    """A piramide da fotogrametria tem poucos triangulos e uma dobra onde dois blocos se encontram.
    Troca por 4 faces retas: base = caixa envolvente dos triangulos antigos no chao (y = 0), apice
    no meio dela na altura maxima, normal de cada face para fora. Cada face usa a textura da malha
    de vidro (desenhar_vidro) inteira: base nos cantos de baixo, apice no meio do topo.
    Acrescenta os vertices em V/N/T e devolve as 4 faces novas."""
    idx = {i for f in faces for i in f}
    x0, x1 = min(V[i][0] for i in idx), max(V[i][0] for i in idx)
    z0, z1 = min(V[i][2] for i in idx), max(V[i][2] for i in idx)
    apice = ((x0 + x1) / 2, max(V[i][1] for i in idx), (z0 + z1) / 2)
    meio = (apice[0], apice[1] / 2, apice[2])
    cantos = [(x0, 0, z0), (x1, 0, z0), (x1, 0, z1), (x0, 0, z1)]
    novas = []
    for k in range(4):
        a, b, c = cantos[k], cantos[(k + 1) % 4], apice
        ua, ub = (0, 1), (1, 1)   # padrao do glTF (v para baixo): a base fica embaixo da imagem
        u = [b[j] - a[j] for j in range(3)]
        w = [c[j] - a[j] for j in range(3)]
        n = (u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0])
        centro = [(a[j] + b[j] + c[j]) / 3 - meio[j] for j in range(3)]
        if sum(n[j] * centro[j] for j in range(3)) < 0:   # apontando para dentro: inverte a ordem
            a, b = b, a
            ua, ub = ub, ua
            n = tuple(-x for x in n)
        tam = math.sqrt(sum(x * x for x in n))
        n = tuple(x / tam for x in n)
        base = len(V)
        V.extend([a, b, c])
        N.extend([n] * 3)
        T.extend([ua, ub, (0.5, 0)])
        novas.append((base, base + 1, base + 2))
    return novas


def grade_por_cima(V, faces, celula=2):
    """Indice dos triangulos por celula do chao (x, z), para achar rapido quem cobre um ponto."""
    from collections import defaultdict
    grade = defaultdict(list)
    for k, f in enumerate(faces):
        xs = [V[i][0] for i in f]
        zs = [V[i][2] for i in f]
        for i in range(math.floor(min(xs) / celula), math.floor(max(xs) / celula) + 1):
            for j in range(math.floor(min(zs) / celula), math.floor(max(zs) / celula) + 1):
                grade[(i, j, celula)].append(k)
    return grade


def uv_por_cima(x, z, grade, V, T, faces):
    """Olhando de cima no ponto (x, z): o uv, interpolado, do triangulo mais alto que cobre o
    ponto. None se nenhum cobre."""
    celula = next(iter(grade))[2] if grade else 1
    melhor, ymax = None, -1e18
    for k in grade.get((math.floor(x / celula), math.floor(z / celula), celula), ()):
        a, b, c = (V[i] for i in faces[k])
        det = (b[0] - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (b[2] - a[2])
        if abs(det) < 1e-12:
            continue   # triangulo em pe (visto de cima e uma linha)
        w1 = ((x - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (z - a[2])) / det
        w2 = ((b[0] - a[0]) * (z - a[2]) - (x - a[0]) * (b[2] - a[2])) / det
        w0 = 1 - w1 - w2
        if min(w0, w1, w2) < -1e-9:
            continue
        y = w0 * a[1] + w1 * b[1] + w2 * c[1]
        if y > ymax:
            ia, ib, ic = faces[k]
            melhor, ymax = tuple(w0 * T[ia][j] + w1 * T[ib][j] + w2 * T[ic][j] for j in range(2)), y
    return melhor


def assar_foto(V, T, antigas, novas, atlas, saida, lado=512):
    """Meio-termo da piramide: a forma reta de piramide_limpa com a COR da fotogrametria. Cada face
    nova ganha um quadro de uma textura 2 x 2; cada pixel do quadro vira um ponto da face, e a cor
    vem do triangulo da piramide antiga logo acima dele (uv_por_cima) na textura original.
    Reescreve o T das faces novas para apontar para o quadro de cada uma."""
    from PIL import Image
    img_atlas = Image.open(atlas).convert('RGB')
    W, H = img_atlas.size
    px_atlas = img_atlas.load()
    grade = grade_por_cima(V, antigas)
    q = lado // 2
    img = Image.new('RGB', (lado, lado))
    px = img.load()
    for k, f in enumerate(novas):
        qx, qy = k % 2, k // 2
        a, b, c = (V[i] for i in f)          # a e b na base, c no apice (como em piramide_limpa)
        ua = T[f[0]]                         # (0,1) ou (1,1): diz se a e o canto esquerdo
        if ua[0] == 1:
            a, b = b, a
        cores = []
        for py in range(q):
            for pxl in range(q):
                s, t = (pxl + 0.5) / q, (py + 0.5) / q
                beta = 1 - t
                alfa = s - 0.5 * beta
                p = [a[j] + alfa * (b[j] - a[j]) + beta * (c[j] - a[j]) for j in range(3)]
                uv = uv_por_cima(p[0], p[2], grade, V, T, antigas)
                cor = None
                if uv:
                    cor = px_atlas[min(W - 1, int(uv[0] % 1 * W)), min(H - 1, int(uv[1] % 1 * H))]
                    cores.append(cor)
                px[qx * q + pxl, qy * q + py] = cor or (0, 0, 0)
        media = tuple(sum(c_[j] for c_ in cores) // max(1, len(cores)) for j in range(3))
        for py in range(q):                  # pixel sem triangulo antigo em cima: cor media da face
            for pxl in range(q):
                if px[qx * q + pxl, qy * q + py] == (0, 0, 0):
                    px[qx * q + pxl, qy * q + py] = media
        for i in f:
            T[i] = ((qx + T[i][0]) / 2, (qy + T[i][1]) / 2)
    img.save(saida)


def desenhar_vidro(caminho, lado=1024, fileiras=18):
    """Textura de uma face da piramide: vidro azulado com a malha dos caixilhos (a piramide real
    tem 18 fileiras de losangos). Na imagem o apice fica no meio do topo e a base embaixo; as
    linhas seguem as duas arestas inclinadas e a base, formando losangos e triangulos. O que sai
    do triangulo da face nunca e amostrado (os uv so cobrem o triangulo)."""
    from PIL import Image, ImageDraw
    img = Image.new('RGB', (lado, lado))
    d = ImageDraw.Draw(img)
    for y in range(lado):   # o vidro reflete o ceu: mais claro perto do apice, mais escuro na base
        t = y / (lado - 1)
        d.line([(0, y), (lado, y)], fill=(int(185 - 70 * t), int(205 - 65 * t), int(220 - 55 * t)))
    cor, w = (70, 78, 88), max(2, lado // 256)
    for i in range(fileiras + 1):
        x = i / fileiras * lado
        d.line([(x, lado), (x + lado / 2, 0)], fill=cor, width=w)   # paralela a aresta esquerda
        d.line([(x, lado), (x - lado / 2, 0)], fill=cor, width=w)   # paralela a aresta direita
        d.line([(0, x), (lado, x)], fill=cor, width=w)              # horizontal
    img.save(caminho)


def uv_do_piso(V, T, F, ret):
    """Mediana do uv dos triangulos rentes ao chao (|y| < 0.5) num trecho de piso da praca."""
    x0, x1, z0, z1 = ret
    us = sorted((sum(T[i][0] for i in f) / 3, sum(T[i][1] for i in f) / 3) for f in F
                if all(x0 <= V[i][0] <= x1 and z0 <= V[i][2] <= z1 and abs(V[i][1]) < 0.5 for i in f))
    return us[len(us) // 2] if us else (0.5, 0.5)


def parte_do(c, partes):
    """Nome da parte cujo retangulo/altura contem o ponto c (x, y, z); senao 'entorno'."""
    x, y, z = c
    for p in partes:
        x0, x1, z0, z1 = p['ret']
        if x0 <= x <= x1 and z0 <= z <= z1 and y >= p.get('ymin', -1e9):
            return p['nome']
    return 'entorno'


def separar(V, F, partes, raio):
    """Agrupa os triangulos por parte; descarta os que passam do raio (no plano xz)."""
    grupos = {}
    for f in F:
        c = tuple(sum(V[i][k] for i in f) / 3 for k in range(3))
        if raio is not None and math.hypot(c[0], c[2]) > raio:
            continue
        grupos.setdefault(parte_do(c, partes), []).append(f)
    return grupos


def realcar(img, contraste=1.15, cor=1.2, nitidez=60):
    """A fotogrametria sai acinzentada e sem contraste (a luz difusa do dia da captura). Um pouco
    mais de contraste e de saturacao, e uma mascara de nitidez leve, deixam as fachadas mais vivas.
    Valores baixos de proposito: alem disso as costuras do mosaico de fotos comecam a aparecer."""
    from PIL import ImageEnhance, ImageFilter
    img = ImageEnhance.Contrast(img).enhance(contraste)
    img = ImageEnhance.Color(img).enhance(cor)
    return img.filter(ImageFilter.UnsharpMask(radius=2, percent=nitidez, threshold=3))


def escrever_obj(saida, V, N, T, grupos, partes, nome_textura, textura_vidro='vidro.png'):
    os.makedirs(saida, exist_ok=True)
    vidro = {p['nome'] for p in partes if p.get('vidro')}
    with open(os.path.join(saida, 'louvre.mtl'), 'w') as m:
        m.write('# gerado por tools/gltf_para_obj.py\n')
        for nome, d, tex in (('pedra', 1.0, nome_textura), ('vidro', 0.55, textura_vidro)):
            m.write(f'newmtl {nome}\nKa 1 1 1\nKd 1 1 1\nKs 0 0 0\nd {d}\nmap_Kd {tex}\n\n')
    usados = {}   # indice original -> indice no .obj (1-based); so os vertices que sobraram
    for fs in grupos.values():
        for f in fs:
            for i in f:
                if i not in usados:
                    usados[i] = len(usados) + 1
    with open(os.path.join(saida, 'louvre.obj'), 'w') as o:
        o.write('# Louvre - "THE LOUVRE" por PeeJaa (Sketchfab), convertido por tools/gltf_para_obj.py\n')
        o.write('mtllib louvre.mtl\n')
        ordem = sorted(usados, key=usados.get)
        o.writelines('v %.3f %.3f %.3f\n' % V[i] for i in ordem)
        o.writelines('vt %.5f %.5f\n' % (T[i][0], 1 - T[i][1]) for i in ordem)   # glTF tem v para baixo
        o.writelines('vn %.3f %.3f %.3f\n' % N[i] for i in ordem)
        for nome in sorted(grupos):
            o.write(f'o {nome}\nusemtl {"vidro" if nome in vidro else "pedra"}\n')
            for a, b, c in grupos[nome]:
                a, b, c = usados[a], usados[b], usados[c]
                o.write(f'f {a}/{a}/{a} {b}/{b}/{b} {c}/{c}/{c}\n')
    return len(usados)


def girar(V, N, centro, angulo):
    """Leva o centro para a origem e gira em volta de y (as normais so giram)."""
    c, s = math.cos(math.radians(angulo)), math.sin(math.radians(angulo))
    V = [((x - centro[0]) * c + (z - centro[2]) * s, y - centro[1], -(x - centro[0]) * s + (z - centro[2]) * c)
         for x, y, z in V]
    N = [(x * c + z * s, y, -x * s + z * c) for x, y, z in N]
    return V, N


def desenhar_mapa(saida, V, T, F, textura, partes, area=None, lado=1600):
    """Vista de cima: cada triangulo pintado com a cor da textura, do mais baixo ao mais alto."""
    from PIL import Image, ImageDraw
    tex = Image.open(textura).convert('RGB').resize((512, 512))
    px = tex.load()
    if area:
        x0, x1, z0, z1 = area
        F = [f for f in F if x0 <= V[f[0]][0] <= x1 and z0 <= V[f[0]][2] <= z1]
    else:
        xs = [v[0] for v in V]; zs = [v[2] for v in V]
        x0, x1, z0, z1 = min(xs), max(xs), min(zs), max(zs)
    esc = lado / max(x1 - x0, z1 - z0)
    img = Image.new('RGB', (int((x1 - x0) * esc) + 1, int((z1 - z0) * esc) + 1), (30, 30, 30))
    d = ImageDraw.Draw(img)
    para_px = lambda x, z: ((x - x0) * esc, (z - z0) * esc)
    for f in sorted(F, key=lambda f: max(V[i][1] for i in f)):
        u = sum(T[i][0] for i in f) / 3 % 1; v = sum(T[i][1] for i in f) / 3 % 1
        d.polygon([para_px(V[i][0], V[i][2]) for i in f], fill=px[int(u * 511), int(v * 511)])
    # grade com o valor, para achar as coordenadas
    passo = 50 if (x1 - x0) > 400 else 10
    for gx in range(int(x0 // passo) * passo, int(x1) + 1, passo):
        d.line([para_px(gx, z0), para_px(gx, z1)], fill=(255, 255, 0) if gx == 0 else (90, 90, 90))
        d.text(para_px(gx + 1, z0 + 1), str(gx), fill=(255, 255, 0))
    for gz in range(int(z0 // passo) * passo, int(z1) + 1, passo):
        d.line([para_px(x0, gz), para_px(x1, gz)], fill=(255, 255, 0) if gz == 0 else (90, 90, 90))
        d.text(para_px(x0 + 1, gz + 1), str(gz), fill=(255, 255, 0))
    for p in partes:
        a, b, c, e = p['ret']
        d.rectangle([para_px(a, c), para_px(b, e)], outline=(255, 0, 255), width=2)
        d.text(para_px(a + 2, c + 2), p['nome'], fill=(255, 0, 255))
    img.save(saida)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('pasta_gltf')
    ap.add_argument('saida', help='pasta de saida (ou arquivo .png com --mapa)')
    ap.add_argument('--mapa', action='store_true', help='so desenha a vista de cima com as regioes')
    ap.add_argument('--area', type=float, nargs=4, metavar=('X0', 'X1', 'Z0', 'Z1'), help='recorte do mapa')
    ap.add_argument('--textura', type=int, default=2048, help='lado da textura de saida em px')
    ap.add_argument('--sem-realce', action='store_true',
                    help='nao aumenta contraste/cor/nitidez da textura (ver realcar)')
    ap.add_argument('--piramide', choices=('foto', 'losangos', 'original'), default='foto',
                    help='foto: forma reta com a cor da fotogrametria (padrao); losangos: forma reta '
                         'com a malha de vidro desenhada; original: a da fotogrametria, com a dobra')
    args = ap.parse_args()

    V, N, T, F, P, textura = carregar(os.path.expanduser(args.pasta_gltf))
    V, N = girar(V, N, CENTRO, ANGULO)
    print(f'{len(V)} vertices, {len(F)} triangulos')
    print(f'{costurar(V, F, P)} vertices costurados entre pedacos')
    # a piramide nova e medida nos triangulos da antiga, entao ela e feita ANTES da limpeza do
    # piso (que apagaria a parte de baixo da antiga e encolheria a nova); a antiga sai de F
    nova_piramide, antigas = None, []
    if args.piramide != 'original':
        centro = lambda f: tuple(sum(V[i][k] for i in f) / 3 for k in range(3))
        eh_piramide = [parte_do(centro(f), PARTES) == 'piramide' for f in F]
        antigas = [f for f, e in zip(F, eh_piramide) if e]
        nova_piramide = piramide_limpa(V, N, T, antigas)
        F = [f for f, e in zip(F, eh_piramide) if not e]
        P = [p for p, e in zip(P, eh_piramide) if not e]
        a = V[nova_piramide[0][2]]
        print(f'piramide refeita ({args.piramide}): apice em ({a[0]:.1f}, {a[1]:.1f}, {a[2]:.1f})')
    antes = len(F)
    preservar = [p['ret'] for p in PARTES if p['nome'].startswith('piramide_menor')] + [ESTATUA]
    F, P = remover_cacos(V, F, P, PRACA, preservar=preservar)
    print(f'{antes - len(F)} triangulos de cacos apagados na Cour Napoleon')
    if args.piramide == 'original':   # a antiga continua: a limpeza nao pode comer a base dela
        preservar += [p['ret'] for p in PARTES if p['nome'] == 'piramide']
    antes = len(F)
    F, P = remover_subsolo(V, F, P, PRACA)
    print(f'{antes - len(F)} triangulos abaixo do piso apagados na Cour Napoleon')
    n = achatar_piso(V, N, F, PRACA, preservar)
    print(f'{n} trechos de piso com cacos achatados')
    y = nivelar_praca(V, N, F, PRACA, preservar)
    print(f'chao da Cour Napoleon nivelado em y = {y:.2f} m')
    if nova_piramide:   # a base da piramide nova estava em y = 0: desce para o chao nivelado
        for i in {i for f in nova_piramide for i in f}:
            if V[i][1] == 0:
                V[i] = (V[i][0], y, V[i][2])
    if args.mapa:
        desenhar_mapa(args.saida, V, T, F + (nova_piramide or []), textura, PARTES, args.area)
        print('mapa em', args.saida)
        return
    grupos = separar(V, F, PARTES, RAIO_MAX)
    if nova_piramide:
        grupos['piramide'] = nova_piramide
    grupos.setdefault('entorno', []).extend(fundo(V, N, T, RETANGULO_FUNDO, uv_do_piso(V, T, F, PISO_AMOSTRA)))
    from PIL import Image
    nome_tex = 'louvre.jpg'
    os.makedirs(args.saida, exist_ok=True)
    tex = Image.open(textura).convert('RGB').resize((args.textura, args.textura), Image.LANCZOS)
    if not args.sem_realce:
        tex = realcar(tex)
    tex.save(os.path.join(args.saida, nome_tex), quality=92)
    textura_vidro = nome_tex   # original: a piramide usa a textura da fotogrametria
    if args.piramide == 'losangos':
        textura_vidro = 'vidro.png'
        desenhar_vidro(os.path.join(args.saida, textura_vidro))
    elif args.piramide == 'foto':
        textura_vidro = 'piramide.png'
        assar_foto(V, T, antigas, nova_piramide, textura, os.path.join(args.saida, textura_vidro))
    nv = escrever_obj(args.saida, V, N, T, grupos, PARTES, nome_tex, textura_vidro)
    for nome in sorted(grupos):
        print(f'  {nome:20s} {len(grupos[nome]):8d} triangulos')
    print(f'{nv} vertices escritos em', os.path.join(args.saida, 'louvre.obj'))


if __name__ == '__main__':
    main()
