/*
 * testes.cpp - testes das funcoes que nao dependem de janela OpenGL.
 * Rodar com `make testes` de dentro de projetoFinal/ (os caminhos de assets sao relativos).
 */
#include <cassert>
#include <cmath>
#include <cstdio>
#include "vec3.h"

static void testaVec3()
{
   Vec3 a{1, 2, 3}, b{1, 0, 0};
   assert((a - b).x == 0 && (a + b).x == 2 && (a * 2).z == 6);
   assert(std::fabs(comprimento(Vec3{3, 4, 0}) - 5) < 1e-6);
}

int main()
{
   testaVec3();
   puts("OK");
   return 0;
}
