/*
 * bezier.cpp - avaliacao do caminho da visita guiada.
 * Mesma conta do avalia() da pratica 06 (polinomios de Bernstein): o evaluator do OpenGL
 * so gera vertices, e a camera precisa do valor do ponto para o gluLookAt.
 */
#include "glut_compat.h"
#include <cmath>
#include "bezier.h"

Vec3 pontoCaminho(const std::vector<Vec3>& p, float t)
{
   int nseg = ((int)p.size() - 1) / 3;
   t -= std::floor(t);                  // da a volta: 1.0 vira 0.0
   float tt = t * nseg;                 // parte inteira = qual curva
   int k = (int)tt;
   if (k >= nseg) k = nseg - 1;
   float u = tt - k;
   float b0 = (1 - u) * (1 - u) * (1 - u), b1 = 3 * u * (1 - u) * (1 - u);
   float b2 = 3 * u * u * (1 - u), b3 = u * u * u;
   return p[3 * k] * b0 + p[3 * k + 1] * b1 + p[3 * k + 2] * b2 + p[3 * k + 3] * b3;
}

void desenharCaminho(const std::vector<Vec3>& p)
{
   int nseg = ((int)p.size() - 1) / 3;
   glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POINT_BIT | GL_LINE_BIT);
   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glEnable(GL_MAP1_VERTEX_3);
   glLineWidth(2.0f);

   // a curva, uma cubica por vez (o glMap1f le 4 pontos seguidos do vetor)
   glColor3f(0.0f, 0.9f, 0.9f);
   for (int k = 0; k < nseg; k++) {
      glMap1f(GL_MAP1_VERTEX_3, 0.0f, 1.0f, 3, 4, &p[3 * k].x);
      glBegin(GL_LINE_STRIP);
      for (int i = 0; i <= 50; i++) glEvalCoord1f(i / 50.0f);
      glEnd();
   }

   // poligono de controle (amarelo escuro) e pontos de controle (magenta)
   glLineWidth(1.0f);
   glColor3f(0.6f, 0.6f, 0.1f);
   glBegin(GL_LINE_STRIP);
   for (const Vec3& v : p) glVertex3f(v.x, v.y, v.z);
   glEnd();
   glPointSize(7.0f);
   glColor3f(1.0f, 0.0f, 1.0f);
   glBegin(GL_POINTS);
   for (const Vec3& v : p) glVertex3f(v.x, v.y, v.z);
   glEnd();

   glPopAttrib();
}
