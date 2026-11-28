/*
 * testes.cpp - testes das funcoes que nao dependem de janela OpenGL.
 * Rodar com `make testes` de dentro de projetoFinal/ (os caminhos de assets sao relativos).
 */
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
#include "vec3.h"
#include "bezier.h"
#include "camera.h"

static void testaVec3()
{
   Vec3 a{1, 2, 3}, b{1, 0, 0};
   assert((a - b).x == 0 && (a + b).x == 2 && (a * 2).z == 6);
   assert(std::fabs(comprimento(Vec3{3, 4, 0}) - 5) < 1e-6);
}

static void testaBezier()
{
   std::vector<Vec3> c = {{8, 3, 0}, {8, 6, 11}, {-8, 0.5f, 11}, {-8, 3, 0},
                          {-8, 5.5f, -11}, {8, 0, -11}, {8, 3, 0}};
   Vec3 a = pontoCaminho(c, 0), b = pontoCaminho(c, 0.5f), z = pontoCaminho(c, 0.9999f);
   assert(comprimento(a - c[0]) < 1e-4 && comprimento(b - c[3]) < 1e-4);
   assert(comprimento(z - c[0]) < 0.01f);                 // o caminho fecha
   Vec3 antes = pontoCaminho(c, 0.49999f), depois = pontoCaminho(c, 0.50001f);
   assert(comprimento(antes - depois) < 0.01f);           // sem tranco na emenda
   assert(comprimento(pontoCaminho(c, 1.0f) - c[0]) < 1e-4);   // t = 1 da a volta
}

static void testaVisita()
{
   // a altura do caminho sobe e desce entre 20 e 40 m: acima do chao da fotogrametria,
   // abaixo do telhado das alas (escala do modelo real; o plano pedia 6-15 para o provisorio)
   std::vector<Vec3> c = caminhoVisita(Vec3{0, 0, 0});
   float ymin = 1e9f, ymax = -1e9f;
   for (int i = 0; i < 1000; i++) {
      float y = pontoCaminho(c, i / 1000.0f).y;
      if (y < ymin) ymin = y;
      if (y > ymax) ymax = y;
   }
   float xmin = 1e9f, xmax = -1e9f;
   for (int i = 0; i < 1000; i++) {
      float x = pontoCaminho(c, i / 1000.0f).x;
      if (x < xmin) xmin = x;
      if (x > xmax) xmax = x;
   }
   assert(xmin <= -60 && xmax >= 90);   // percorre a praca quase toda no comprimento
   assert(ymin >= 19.0f && ymin <= 21.0f && ymax >= 39.0f && ymax <= 41.0f);
   // e fica dentro da Cour Napoleon do modelo real (alas Richelieu e Denon comecam em |z| ~ 58)
   for (int i = 0; i < 1000; i++) {
      Vec3 p = pontoCaminho(c, i / 1000.0f);
      assert(std::fabs(p.z) <= 50 && p.x >= -80 && p.x <= 110);
      assert(std::hypot(p.x, p.z) >= 25);   // nao atravessa a piramide (meia base ~18 m)
   }
   // depois de a janela travar (dt de varios segundos) a camera nao pula
   float t = avancarVisita(0.2f, 1.0f / 40, 5.0f);
   assert(t - 0.2f <= 0.1f / 40 + 1e-6f);
   assert(std::fabs(avancarVisita(0.99f, 0.5f, 0.05f) - 0.015f) < 1e-5f);   // da a volta
}

int main()
{
   testaVec3();
   testaBezier();
   testaVisita();
   puts("OK");
   return 0;
}
