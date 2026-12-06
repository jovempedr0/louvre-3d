/*
 * piramide.cpp - barras da estrutura da piramide e a display list delas.
 */
#include "piramide.h"

static Vec3 vetorial(Vec3 a, Vec3 b)
{
   return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

static Vec3 unitario(Vec3 v) { return v * (1.0f / comprimento(v)); }

std::vector<Barra> barrasPiramide(const std::vector<Vec3> &v, int divisoes)
{
   std::vector<Barra> barras;
   for (size_t i = 0; i + 2 < v.size(); i += 3) {
      // A = apice (o mais alto), B e C = base
      int k = v[i].y >= v[i + 1].y ? (v[i].y >= v[i + 2].y ? 0 : 2) : (v[i + 1].y >= v[i + 2].y ? 1 : 2);
      Vec3 A = v[i + k], B = v[i + (k + 1) % 3], C = v[i + (k + 2) % 3];
      Vec3 n = unitario(vetorial(B - A, C - A));
      if (n.y < 0) n = n * -1.0f;   // a face e inclinada: a normal para fora sempre aponta para cima
      barras.push_back(Barra{A, B, n});
      barras.push_back(Barra{A, C, n});
      barras.push_back(Barra{B, C, n});
      // P anda na base e Q no lado oposto com o mesmo t: Q - P = (1 - t)(A - B), paralelo a AB
      for (int j = 1; j < divisoes; j++) {
         float t = (float)j / divisoes;
         barras.push_back(Barra{B + (C - B) * t, A + (C - A) * t, n});   // paralelas a AB
         barras.push_back(Barra{C + (B - C) * t, A + (B - A) * t, n});   // paralelas a AC
      }
   }
   return barras;
}

// caixa ao longo de a->b: u na direcao da barra, n para fora do vidro, w de lado
static void caixa(const Barra &br, float e)
{
   Vec3 u = unitario(br.b - br.a), n = br.n, w = unitario(vetorial(u, n));
   Vec3 a = br.a + n * (e * 0.5f), b = br.b + n * (e * 0.5f);   // encostada por fora no vidro
   Vec3 dn = n * (e * 0.5f), dw = w * (e * 0.5f);
   // 4 lados (+n, +w, -n, -w); as pontas ficam dentro das barras vizinhas e nao aparecem
   const Vec3 lados[4][3] = {{n, dn, dw}, {w, dw, dn * -1.0f}, {n * -1.0f, dn * -1.0f, dw * -1.0f}, {w * -1.0f, dw * -1.0f, dn}};
   glBegin(GL_QUADS);
   for (const auto &l : lados) {
      Vec3 c = l[1], s = l[2];   // centro do lado e meia largura dele
      glNormal3f(l[0].x, l[0].y, l[0].z);
      Vec3 p[4] = {a + c - s, b + c - s, b + c + s, a + c + s};
      for (const Vec3 &q : p) glVertex3f(q.x, q.y, q.z);
   }
   glEnd();
}

GLuint listaBarras(const std::vector<Barra> &barras, float espessura)
{
   GLuint lista = glGenLists(1);
   glNewList(lista, GL_COMPILE);
   for (const Barra &b : barras) caixa(b, espessura);
   glEndList();
   return lista;
}
