"""Testes do conversor (rodar de dentro de projetoFinal/: python3 -I tests/test_gltf_para_obj.py)."""
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools'))
import gltf_para_obj as g

partes = [{'nome': 'piramide', 'ret': (-10, 10, -10, 10), 'ymin': 0.3, 'vidro': True},
          {'nome': 'praca', 'ret': (-50, 50, -50, 50)}]

# o chao embaixo da piramide nao e piramide (ymin); o que fica fora de tudo e entorno
assert g.parte_do((0, 5, 0), partes) == 'piramide'
assert g.parte_do((0, 0, 0), partes) == 'praca'
assert g.parte_do((80, 5, 0), partes) == 'entorno'

# girar: o centro vai para a origem e a direcao do angulo vira o eixo x
V, N = g.girar([(10, 3, 5), (10 + math.cos(math.radians(30)), 3, 5 + math.sin(math.radians(30)))],
               [(0, 1, 0), (0, 1, 0)], (10, 3, 5), 30)
assert all(abs(a) < 1e-9 for a in V[0])
assert abs(V[1][0] - 1) < 1e-9 and abs(V[1][2]) < 1e-9 and N[0] == (0, 1, 0)

# separar: triangulo alem do raio e descartado
V = [(0, 5, 0), (1, 5, 0), (0, 5, 1), (500, 0, 0), (501, 0, 0), (500, 0, 1)]
grupos = g.separar(V, [(0, 1, 2), (3, 4, 5)], partes, 300)
assert grupos == {'piramide': [(0, 1, 2)]}
print('OK')

# costurar: a borda do pedaco 1 encosta na borda do pedaco 0 (fresta de 0.5 m some);
# o pedaco 0 nao se mexe e vertices longe da costura ficam onde estavam
V = [(0, 0, 0), (10, 0, 0), (0, 0, 10),            # pedaco 0: borda x = 0..10 em z = 0
     (0, 0, -0.5), (10, 0, -0.5), (5, 0, -10)]    # pedaco 1: fresta de 0.5 m
F = [(0, 1, 2), (3, 4, 5)]
movidos = g.costurar(V, F, [0, 1], raio=2.5)
assert movidos == 2
assert V[3] == (0, 0, 0) and V[4] == (10, 0, 0) and V[5] == (5, 0, -10)
assert V[0] == (0, 0, 0) and V[2] == (0, 0, 10)
print('OK costura')

# fenda em "T": o pedaco 0 tem um vertice no meio da borda (5, 0, 0.3) que o pedaco 1 nao tem.
# Depois da costura nao pode sobrar fenda: o vertice do meio vai para a aresta do pedaco 1.
V = [(0, 0, 0), (5, 0, 0.3), (10, 0, 0), (5, 0, 10),   # pedaco 0: dois triangulos, borda dobrada
     (0, 0, -0.5), (10, 0, -0.5), (5, 0, -10)]        # pedaco 1: borda reta
F = [(0, 1, 3), (1, 2, 3), (4, 5, 6)]
g.costurar(V, F, [0, 0, 1], raio=2.5)
assert V[4] == (0, 0, 0) and V[5] == (10, 0, 0)       # o pedaco 1 encostou
assert max(abs(a - b) for a, b in zip(V[1], (5, 0, 0))) < 1e-9   # e a dobra foi achatada sobre a aresta dele
assert V[3] == (5, 0, 10)                             # longe da costura nao mexe

# vertice que cai no meio de uma aresta do vizinho (nao perto de vertice nenhum) tambem encosta
V = [(0, 0, 0), (10, 0, 0), (5, 0, 10), (5, 0, -0.8), (6, 0, -10), (4, 0, -10)]
F = [(0, 1, 2), (3, 4, 5)]
g.costurar(V, F, [0, 1], raio=2.5)
assert max(abs(a - b) for a, b in zip(V[3], (5, 0, 0))) < 1e-9
print('OK costura em T')

# fundo: plano embaixo de tudo o que esta no retangulo, virado para cima, com a cor (uv) do piso
V = [(0, 0, 0), (10, -4, 0), (0, 2, 10), (500, -50, 0)]   # o ultimo esta fora do retangulo
N = [(0, 1, 0)] * 4
T = [(0, 0)] * 4
faces = g.fundo(V, N, T, (-20, 20, -20, 20), (0.25, 0.75))
assert len(faces) == 2 and len(V) == 8
assert all(V[i][1] == -4.5 for f in faces for i in f)            # meio metro abaixo do ponto mais baixo
assert all(N[i] == (0, 1, 0) and T[i] == (0.25, 0.75) for f in faces for i in f)
a, b, c = (V[i] for i in faces[0])                                 # sentido anti-horario visto de cima
assert (b[0] - a[0]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[0] - a[0]) < 0
print('OK fundo')

# fenda dentro de um mesmo pedaco: dois blocos soltos (sem aresta em comum) do pedaco 0.
# Cada bloco grande conta como um pedaco separado; o maior fica parado e o menor encosta nele.
V = [(0, 0, 0), (10, 0, 0), (0, 0, 10), (10, 0, 10),            # bloco A: 2 triangulos
     (0, 0, -0.5), (10, 0, -0.5), (5, 0, -10)]                  # bloco B: 1 triangulo
F = [(0, 1, 2), (1, 3, 2), (4, 5, 6)]
assert g.costurar(V, F, [0, 0, 0], raio=2.5, minimo_bloco=1) == 2
assert V[4] == (0, 0, 0) and V[5] == (10, 0, 0) and V[0] == (0, 0, 0)

# blocos pequenos (abaixo do minimo) nao viram pedaco proprio: continuam como antes
V = [(0, 0, 0), (10, 0, 0), (0, 0, 10), (0, 0, -0.5), (10, 0, -0.5), (5, 0, -10)]
assert g.costurar(V, [(0, 1, 2), (3, 4, 5)], [0, 0], raio=2.5, minimo_bloco=300) == 0
print('OK blocos')

# piramide_limpa: troca os triangulos tortos da fotogrametria por 4 faces retas com a mesma base e altura
V = [(-10, 0, -8), (12, 0, -8), (12, 0, 14), (-10, 0, 14), (1, 20, 3), (0, 9, 0)]
N = [(0, 1, 0)] * 6
T = [(0.3, 0.6)] * 6
faces = g.piramide_limpa(V, N, T, [(0, 1, 4), (1, 2, 4), (2, 3, 5), (3, 0, 4)])
assert len(faces) == 4
topo = [V[i] for f in faces for i in f if V[i][1] > 0]
assert topo and all(p == (1, 20, 3) for p in topo)                 # apice no meio da base, na altura maxima
base = {V[i] for f in faces for i in f if V[i][1] == 0}
assert base == {(-10, 0, -8), (12, 0, -8), (12, 0, 14), (-10, 0, 14)}
for f in faces:                                                    # normais para fora e para cima
    n = N[f[0]]
    meio = [sum(V[i][k] for i in f) / 3 - (1, 10, 3)[k] for k in range(3)]
    assert n[1] > 0 and sum(n[k] * meio[k] for k in range(3)) > 0
# cada face usa a textura da malha de vidro inteira: base nos cantos de baixo, apice no meio do topo
# (T no padrao do glTF, v para baixo: o .obj grava 1 - v)
for f in faces:
    assert sorted(T[i] for i in f) == [(0, 1), (0.5, 0), (1, 1)]
    assert T[[i for i in f if V[i][1] > 0][0]] == (0.5, 0)
print('OK piramide')

# remover_cacos: bloco solto pequeno dentro da praca some; bloco grande, bloco fora da praca e
# bloco dentro de uma regiao preservada (piramides menores, estatua) ficam
V = [(0, 0, 0), (1, 0, 0), (0, 0, 1), (1, 0, 1),        # bloco grande: 2 triangulos
     (5, 0, 5), (6, 0, 5), (5, 0, 6),                   # caco na praca: some
     (50, 0, 50), (51, 0, 50), (50, 0, 51),             # caco fora da praca: fica
     (8, 0, -8), (9, 0, -8), (8, 0, -7)]                # caco preservado: fica
F = [(0, 1, 2), (1, 3, 2), (4, 5, 6), (7, 8, 9), (10, 11, 12)]
P = [0, 0, 0, 0, 0]
F2, P2 = g.remover_cacos(V, F, P, praca=(-10, 10, -10, 10), maximo=1, preservar=[(7, 10, -9, -6)])
assert F2 == [(0, 1, 2), (1, 3, 2), (7, 8, 9), (10, 11, 12)] and len(P2) == 4
print('OK cacos')

# achatar_piso: numa celula com muitos triangulos pequenos rentes ao chao (cacos), eles descem
# todos para a altura mediana da celula (somem os espetos e o desenho da foto continua, sem remendo);
# celula com poucos triangulos e regiao preservada ficam como estavam
V, F = [], []
def tri(x, z, y=0.2, s=0.3):
    b = len(V)
    V.extend([(x, y, z), (x + s, y + 0.8, z), (x, y, z + s)])   # cada caco com uma ponta para cima
    F.append((b, b + 2, b + 1))
for i in range(40):
    tri(0.1 + (i % 6) * 0.6, 0.1 + (i // 6) * 0.5)      # celula (0,0) da grade de 4 m: densa
for i in range(5):
    tri(4.1 + i * 0.6, 0.1)                              # celula (1,0): poucos
for i in range(40):
    tri(8.1 + (i % 6) * 0.6, 0.1 + (i // 6) * 0.5)      # celula (2,0): densa, mas preservada
antes = list(V)
N = [(0.6, 0.6, 0.53)] * len(V)                             # normais tortas, de cacos
n = g.achatar_piso(V, N, F, praca=(-20, 20, -20, 20), preservar=[(8, 12, 0, 4)], celula=4, densidade=15)
assert all(N[i] == (0, 1, 0) for f in F[:40] for i in f)   # achatado e virado para cima: luz igual
assert all(N[i] == (0.6, 0.6, 0.53) for f in F[40:] for i in f)
assert n == 1 and len(V) == len(antes)                     # nada novo, nada apagado
mediana = sorted((sum(antes[i][1] for i in f) / 3) for f in F[:40])[20]
assert all(abs(V[i][1] - mediana) < 1e-9 for f in F[:40] for i in f)   # tudo na mesma altura
assert all((V[i][0], V[i][2]) == (antes[i][0], antes[i][2]) for f in F[:40] for i in f)   # x, z iguais
assert V[120:] == antes[120:] and V[40 * 3:45 * 3] == antes[120:135]    # os outros nao mexem
print('OK piso')

# uv_por_cima: o uv do triangulo antigo mais alto que cobre (x, z), interpolado no ponto
V = [(0, 0, 0), (10, 0, 0), (0, 0, 10),        # triangulo de baixo, uv (0,0) (1,0) (0,1)
     (0, 5, 0), (10, 5, 0), (0, 5, 10)]        # o mesmo, 5 m acima, com uv deslocado
T = [(0, 0), (1, 0), (0, 1), (0.5, 0.5), (1, 0.5), (0.5, 1)]
faces = [(0, 1, 2), (3, 4, 5)]
grade = g.grade_por_cima(V, faces, celula=2)
u, v = g.uv_por_cima(2, 3, grade, V, T, faces)
assert abs(u - 0.6) < 1e-9 and abs(v - 0.65) < 1e-9          # o de cima, interpolado
assert g.uv_por_cima(50, 50, grade, V, T, faces) is None      # fora de tudo
print('OK uv por cima')

# remover_subsolo: dentro da praca, triangulo com o centro abaixo de -1.2 m (saguao embaixo da
# piramide, fundo dos espelhos d'agua) sai; piso e espelho (perto de 0) e o que esta fora ficam
V = [(0, 0, 0), (1, 0, 0), (0, 0, 1),            # piso
     (2, -0.4, 2), (3, -0.4, 2), (2, -0.4, 3),   # espelho d'agua
     (4, -6, 4), (5, -6, 4), (4, -3, 5),         # saguao: sai
     (90, -6, 0), (91, -6, 0), (90, -6, 1)]      # fora da praca: fica
F = [(0, 1, 2), (3, 4, 5), (6, 7, 8), (9, 10, 11)]
F2, P2 = g.remover_subsolo(V, F, [0, 1, 2, 3], praca=(-10, 10, -10, 10), ymin=-1.2)
assert F2 == [(0, 1, 2), (3, 4, 5), (9, 10, 11)] and P2 == [0, 1, 3]
print('OK subsolo')

# nivelar_praca: todo triangulo rente ao chao da praca (-1.2 < y < 0.6) vai para a mesma altura
# (mediana) com normal para cima; o que e alto, esta fora da praca ou esta preservado fica
V = [(0, -0.4, 0), (1, -0.2, 0), (0, 0.3, 1),       # piso torto
     (2, -0.3, 2), (3, -0.5, 2), (2, -0.3, 3),      # espelho d'agua
     (4, 5, 4), (5, 5, 4), (4, 6, 5),               # parede (alta): fica
     (90, 0, 0), (91, 0.2, 0), (90, 0, 1),          # fora da praca: fica
     (7, 0.2, -8), (8, 0.4, -8), (7, 0.2, -7)]      # preservado: fica
N = [(0.5, 0.7, 0.5)] * len(V)
F = [(0, 1, 2), (3, 4, 5), (6, 7, 8), (9, 10, 11), (12, 13, 14)]
antes = list(V)
y = g.nivelar_praca(V, N, F, praca=(-10, 10, -10, 10), preservar=[(6, 9, -9, -6)])
assert abs(y - (-0.4 - 0.2 + 0.3) / 3) < 1e-9    # mediana dos centros (com 2, o de indice 1)
assert all(abs(V[i][1] - y) < 1e-9 and N[i] == (0, 1, 0) for f in F[:2] for i in f)
assert V[6:] == antes[6:] and all(N[i] == (0.5, 0.7, 0.5) for i in range(6, 15))
print('OK nivelar')

# realce da textura: a fotogrametria sai acinzentada; mais contraste e cor, mesmo tamanho
from PIL import Image, ImageStat
img = Image.new('RGB', (64, 64))
img.putdata([(100 + (x % 64) // 2, 110, 90 + (x // 64) // 2) for x in range(64 * 64)])
real = g.realcar(img)
assert real.size == img.size and real.mode == 'RGB'
assert ImageStat.Stat(real.convert('L')).stddev[0] > ImageStat.Stat(img.convert('L')).stddev[0]   # contraste
sat = lambda im: ImageStat.Stat(im.convert('HSV')).mean[1]
assert sat(real) > sat(img)                                                                         # cor
print('OK realce')
