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
#include "modelo.h"
#include "luz.h"
#include "textura.h"
#include <string>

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

static void testaModelo()
{
   std::vector<Parte> p;
   std::string erro;
   assert(lerPartes("tests/dados/mini.obj", p, erro));
   assert(p.size() == 2 && p[0].nome == "piramide" && p[1].nome == "ala_teste");
   assert(p[0].vidro && !p[1].vidro);
   assert(std::fabs(p[0].centro.y - 3.5f) < 0.01f && std::fabs(p[1].centro.x - 25) < 0.01f);
   assert(p[0].triangulos == 4 && p[1].triangulos == 1);
   // o centro do modelo ignora o "entorno" e e a media dos centros das partes
   p.push_back(Parte{"entorno", 0, Vec3{1000, 0, 0}, false, 0, 1});
   assert(std::fabs(centroModelo(p).x - 12.5f) < 0.01f);
   assert(!lerPartes("tests/dados/nao_existe.obj", p, erro) && !erro.empty());
}

// Frente 2: o sol nasce as 6h, fica no alto ao meio-dia e some as 18h; o ceu acompanha
static void testaLuz()
{
   assert(direcaoSol(12).y > 0.9f && direcaoSol(0).y < 0);
   assert(direcaoSol(8).y > 0 && direcaoSol(20).y < 0);
   assert(ehNoite(22) && !ehNoite(12) && ehNoite(5.9f) && !ehNoite(6));
   assert(corCeu(12).z > corCeu(0).z);              // ceu de dia mais claro que a noite
   assert(corCeu(18).x > corCeu(12).x);             // por do sol puxado para o laranja
   assert(std::fabs(comprimento(direcaoSol(9)) - 1) < 1e-4f);   // direcao unitaria
   // de dia a foto aparece quase pura: ambiente alto e a soma nao passa de 1 (nao "lava" a cor)
   float amb, dif;
   for (float h = 0; h < 24; h += 0.5f) { intensidadesLuz(h, amb, dif); assert(amb + dif <= 1.0f + 1e-5f); }
   intensidadesLuz(12, amb, dif);
   assert(amb >= 0.65f && dif > 0.1f);   // ainda sobra difusa para as faces terem tons diferentes
   intensidadesLuz(23, amb, dif);
   assert(amb < 0.15f && dif == 0);      // a noite so o ambiente fraco (e os holofotes)
   // ceu em degrade: em cima mais escuro que no horizonte, a qualquer hora
   for (float h : {0.0f, 7.0f, 12.0f, 18.0f}) {
      Vec3 topo = corCeuTopo(h), horiz = corCeu(h);
      assert(topo.x + topo.y + topo.z < horiz.x + horiz.y + horiz.z);
   }
   // neblina: nao encobre o museu visto da camera orbital (alas a ate ~320 m dela)
   // e cobre tudo antes da borda do chao grande (1 km do centro)
   float ini, fim;
   distanciasNeblina(ini, fim);
   assert(ini >= 320 && fim <= 950 && ini < fim);
}

// Frente 2: o xadrez do chao alterna de cor a cada "bit" pixels (como o makeCheckImage do checker.c)
static void testaTextura()
{
   std::vector<unsigned char> img(64 * 64 * 3);
   imagemXadrez(64, 8, img.data());
   const unsigned char *p00 = &img[0], *p80 = &img[8 * 3], *p88 = &img[(8 * 64 + 8) * 3];
   assert(p00[0] != p80[0]);                                      // casa vizinha: outra cor
   assert(p00[0] == p88[0] && p00[1] == p88[1] && p00[2] == p88[2]);   // na diagonal: a mesma
   assert(img[(7 * 64 + 7) * 3] == p00[0]);                       // a casa tem 8 pixels de lado
   // tecla t liga/desliga as texturas; outras teclas nao sao dela
   assert(texturasLigadas());
   assert(texturaTecla('t') && !texturasLigadas());
   assert(texturaTecla('t') && texturasLigadas());
   assert(!texturaTecla('x'));
}

int main()
{
   testaVec3();
   testaBezier();
   testaVisita();
   testaModelo();
   testaLuz();
   testaTextura();
   puts("OK");
   return 0;
}
