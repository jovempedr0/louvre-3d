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
