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

int main()
{
   testaVec3();
   testaBezier();
   puts("OK");
   return 0;
}
