/*
 * oclusao.cpp - grade de voxels e raios da oclusao de ambiente.
 */
#include <algorithm>
#include <cfloat>
#include "oclusao.h"

static Vec3 vetorial(Vec3 a, Vec3 b)
{
   return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

bool Grade::ocupado(Vec3 p) const
{
   int i = (int)std::floor((p.x - min.x) / lado), j = (int)std::floor((p.y - min.y) / lado),
       k = (int)std::floor((p.z - min.z) / lado);
   if (i < 0 || j < 0 || k < 0 || i >= nx || j >= ny || k >= nz) return false;   // fora: ceu aberto
   return cheio[((size_t)k * ny + j) * nx + i];
}

Grade montarGrade(const std::vector<float> &v, const std::vector<int> &ind, float lado, float areaMax)
{
   auto ponto = [&](int i) { return Vec3{v[3 * i], v[3 * i + 1], v[3 * i + 2]}; };
   auto area = [&](size_t t) {
      Vec3 a = ponto(ind[t]), b = ponto(ind[t + 1]), c = ponto(ind[t + 2]);
      return comprimento(vetorial(b - a, c - a)) * 0.5f;
   };
   Grade g;
   g.lado = lado;
   Vec3 mn{FLT_MAX, FLT_MAX, FLT_MAX}, mx{-FLT_MAX, -FLT_MAX, -FLT_MAX};
   for (size_t t = 0; t + 2 < ind.size(); t += 3) {
      if (area(t) > areaMax) continue;
      for (int k = 0; k < 3; k++) {
         Vec3 p = ponto(ind[t + k]);
         mn = Vec3{std::min(mn.x, p.x), std::min(mn.y, p.y), std::min(mn.z, p.z)};
         mx = Vec3{std::max(mx.x, p.x), std::max(mx.y, p.y), std::max(mx.z, p.z)};
      }
   }
   if (mn.x > mx.x) { g.min = Vec3{0, 0, 0}; g.nx = g.ny = g.nz = 0; return g; }   // nada marcado
   g.min = mn;
   g.nx = (int)((mx.x - mn.x) / lado) + 1;
   g.ny = (int)((mx.y - mn.y) / lado) + 1;
   g.nz = (int)((mx.z - mn.z) / lado) + 1;
   g.cheio.assign((size_t)g.nx * g.ny * g.nz, false);
   // cada triangulo e amostrado numa malha de pontos com passo de meio voxel: nenhum voxel que
   // ele atravessa fica sem marca
   for (size_t t = 0; t + 2 < ind.size(); t += 3) {
      if (area(t) > areaMax) continue;
      Vec3 a = ponto(ind[t]), b = ponto(ind[t + 1]), c = ponto(ind[t + 2]);
      float maior = std::max(comprimento(b - a), std::max(comprimento(c - a), comprimento(c - b)));
      int n = (int)(maior / (lado * 0.5f)) + 1;
      for (int i = 0; i <= n; i++)
         for (int j = 0; i + j <= n; j++) {
            Vec3 p = a + (b - a) * ((float)i / n) + (c - a) * ((float)j / n);
            int x = (int)((p.x - mn.x) / lado), y = (int)((p.y - mn.y) / lado), z = (int)((p.z - mn.z) / lado);
            g.cheio[((size_t)z * g.ny + y) * g.nx + x] = true;
         }
   }
   return g;
}

// 16 direcoes fixas no hemisferio z > 0, mais densas perto do polo (pesadas pelo cosseno, como
// a luz que chega numa superficie): espiral de Fibonacci com r = sqrt(u)
static const int RAIOS = 16;
static const std::vector<Vec3> &direcoes()
{
   static std::vector<Vec3> d;
   if (d.empty())
      for (int i = 0; i < RAIOS; i++) {
         float u = (i + 0.5f) / RAIOS, r = std::sqrt(u), fi = i * 2.39996323f;   // angulo de ouro
         d.push_back(Vec3{r * std::cos(fi), r * std::sin(fi), std::sqrt(1 - u)});
      }
   return d;
}

float oclusao(const Grade &g, Vec3 p, Vec3 n, float alcance)
{
   float tam = comprimento(n);
   if (g.nx == 0 || tam == 0) return 1;
   n = n * (1 / tam);
   // base (t1, t2, n) em volta da normal
   Vec3 aux = std::fabs(n.y) < 0.9f ? Vec3{0, 1, 0} : Vec3{1, 0, 0};
   Vec3 t1 = vetorial(aux, n);
   t1 = t1 * (1 / comprimento(t1));
   Vec3 t2 = vetorial(n, t1);
   // os raios saem de um pouco acima da superficie, na direcao da normal: saindo do proprio
   // ponto, um raio quase rente a um chao plano andaria dentro dos voxels do chao e "bateria"
   const float passo = g.lado * 0.5f;
   Vec3 origem = p + n * (g.lado * 1.2f);
   int livres = 0;
   for (const Vec3 &d : direcoes()) {
      Vec3 dir = t1 * d.x + t2 * d.y + n * d.z;
      bool bateu = false;
      for (float t = 0; t <= alcance && !bateu; t += passo) bateu = g.ocupado(origem + dir * t);
      if (!bateu) livres++;
   }
   return (float)livres / RAIOS;
}
