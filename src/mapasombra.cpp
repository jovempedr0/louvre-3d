/*
 * mapasombra.cpp - textura de profundidade, FBO e as duas passadas da sombra por mapa.
 */
#include "glut_compat.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include "mapasombra.h"

static const int LADO = 4096;   // ~440 m / 4096 = 11 cm por texel
static GLuint textura = 0, fbo = 0;
static float matriz[16];        // a da ultima mapaComecar, usada no texgen

// c = a * b (por coluna, como o OpenGL)
static void multiplicar(const float a[16], const float b[16], float c[16])
{
   for (int col = 0; col < 4; col++)
      for (int lin = 0; lin < 4; lin++) {
         float s = 0;
         for (int k = 0; k < 4; k++) s += a[k * 4 + lin] * b[col * 4 + k];
         c[col * 4 + lin] = s;
      }
}

static Vec3 vetorial(Vec3 a, Vec3 b)
{
   return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
static Vec3 unit(Vec3 v) { return v * (1.0f / comprimento(v)); }
static float escalar(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

void matrizMapa(Vec3 sol, Vec3 centro, float raio, float m[16])
{
   // vista: o mesmo calculo do gluLookAt, com o olho longe do centro na direcao do sol
   Vec3 d = unit(sol), olho = centro + d * (2 * raio);
   Vec3 f = d * -1.0f;   // para onde o sol olha
   Vec3 up = std::fabs(d.y) > 0.99f ? Vec3{0, 0, -1} : Vec3{0, 1, 0};
   Vec3 s = unit(vetorial(f, up)), u = vetorial(s, f);
   const float vista[16] = {s.x, u.x, -f.x, 0,
                            s.y, u.y, -f.y, 0,
                            s.z, u.z, -f.z, 0,
                            -escalar(s, olho), -escalar(u, olho), escalar(f, olho), 1};
   // projecao: glOrtho(-raio, raio, -raio, raio, perto, longe), com o modelo inteiro entre os planos
   float perto = raio * 0.5f, longe = raio * 4;
   const float orto[16] = {1 / raio, 0, 0, 0,
                           0, 1 / raio, 0, 0,
                           0, 0, -2 / (longe - perto), 0,
                           0, 0, -(longe + perto) / (longe - perto), 1};
   // de [-1, 1] (coordenada normalizada) para [0, 1] (coordenada de textura e de profundidade)
   const float vies[16] = {0.5f, 0, 0, 0, 0, 0.5f, 0, 0, 0, 0, 0.5f, 0, 0.5f, 0.5f, 0.5f, 1};
   float pv[16];
   multiplicar(orto, vista, pv);
   multiplicar(vies, pv, m);
}

bool mapaIniciar()
{
   const char *ext = (const char *)glGetString(GL_EXTENSIONS);
   if (!ext || !strstr(ext, "GL_EXT_framebuffer_object") || !strstr(ext, "GL_ARB_depth_texture") ||
       !strstr(ext, "GL_ARB_shadow")) {
      printf("sombra: sem FBO/ARB_shadow nesta placa, usando a sombra planar\n");
      return false;
   }
   glGenTextures(1, &textura);
   glBindTexture(GL_TEXTURE_2D, textura);
   glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, LADO, LADO, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, 0);
   // LINEAR na comparacao: a placa mistura 4 resultados vizinhos e a borda da sombra fica suave
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
   // fora do mapa: borda com profundidade 1 (o mais longe possivel) = sol, nunca sombra
   const GLfloat borda[] = {1, 1, 1, 1};
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
   glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borda);
   // ARB_shadow: a textura devolve 1 se r <= profundidade guardada (o sol chega) e 0 se nao
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
   glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_LUMINANCE);   // o resultado vai para o RGB

   glGenFramebuffersEXT(1, &fbo);
   glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo);
   glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, textura, 0);
   glDrawBuffer(GL_NONE);   // so profundidade, sem cor
   glReadBuffer(GL_NONE);
   GLenum estado = glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT);
   glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
   glBindTexture(GL_TEXTURE_2D, 0);
   if (estado != GL_FRAMEBUFFER_COMPLETE_EXT) {
      printf("sombra: FBO incompleto (0x%x), usando a sombra planar\n", estado);
      return false;
   }
   printf("sombra: mapa de profundidade %d x %d\n", LADO, LADO);
   return true;
}

void mapaComecar(Vec3 sol, Vec3 centro, float raio)
{
   matrizMapa(sol, centro, raio, matriz);
   glPushAttrib(GL_ALL_ATTRIB_BITS);
   glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo);
   glViewport(0, 0, LADO, LADO);
   glClear(GL_DEPTH_BUFFER_BIT);
   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glDisable(GL_FOG);
   glDisable(GL_BLEND);
   glEnable(GL_DEPTH_TEST);
   glDepthMask(GL_TRUE);
   // empurra a profundidade gravada para longe do sol: sem isso a superficie faz sombra nela
   // mesma em listras ("shadow acne"), porque o mapa tem resolucao menor que a tela
   glEnable(GL_POLYGON_OFFSET_FILL);
   glPolygonOffset(2.0f, 4.0f);
   // a mesma camera da matrizMapa, sem o vies: o OpenGL faz o [-1, 1] -> [0, 1] sozinho
   Vec3 d = unit(sol), olho = centro + d * (2 * raio);
   Vec3 up = std::fabs(d.y) > 0.99f ? Vec3{0, 0, -1} : Vec3{0, 1, 0};
   glMatrixMode(GL_PROJECTION);
   glPushMatrix();
   glLoadIdentity();
   glOrtho(-raio, raio, -raio, raio, raio * 0.5f, raio * 4);
   glMatrixMode(GL_MODELVIEW);
   glPushMatrix();
   glLoadIdentity();
   gluLookAt(olho.x, olho.y, olho.z, centro.x, centro.y, centro.z, up.x, up.y, up.z);
}

void mapaTerminar()
{
   glMatrixMode(GL_PROJECTION);
   glPopMatrix();
   glMatrixMode(GL_MODELVIEW);
   glPopMatrix();
   glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
   glPopAttrib();   // viewport, offset, cor
}

void mapaAplicarComecar(float escuro)
{
   glPushAttrib(GL_ALL_ATTRIB_BITS);
   // a luz do OpenGL vira um "degrau": a cor do vertice fica 1 onde a face olha para o sol e
   // "escuro" onde ela esta de costas. Sem isso, a parede de costas para o sol ficava com listras
   // (o mapa mal separa a frente e o verso dela: "shadow acne"). So a luz do sol (LIGHT0, ja no
   // lugar certo pelo luzAplicar), com difusa 8: satura em 1 assim que N.L passa de ~0,05
   const GLfloat amb[4] = {escuro, escuro, escuro, 1}, forte[4] = {8, 8, 8, 1}, nada[4] = {0, 0, 0, 1};
   glEnable(GL_LIGHTING);
   for (int i = 1; i < 8; i++) glDisable(GL_LIGHT0 + i);   // holofotes de fora
   glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
   glLightfv(GL_LIGHT0, GL_AMBIENT, nada);
   glLightfv(GL_LIGHT0, GL_DIFFUSE, forte);
   glLightfv(GL_LIGHT0, GL_SPECULAR, nada);
   glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, nada);
   glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, nada);
   glColor3f(1, 1, 1);   // GL_COLOR_MATERIAL: material ambiente e difuso = 1
   glDisable(GL_FOG);         // a neblina trocaria o multiplicador pela cor do ceu
   glDepthFunc(GL_LEQUAL);    // a mesma geometria de novo: passa so onde ela ja esta na frente
   glDepthMask(GL_FALSE);
   // cada pixel escurece uma vez so: o chao da Cour Napoleon tem camadas no mesmo plano, e cada
   // uma multiplicaria de novo (listras). O stencil (zerado no glClear) marca o pixel ja feito
   glEnable(GL_STENCIL_TEST);
   glStencilFunc(GL_EQUAL, 0, 0xFF);
   glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
   glEnable(GL_TEXTURE_2D);
   glBindTexture(GL_TEXTURE_2D, textura);
   // texgen com plano no olho: os planos sao as linhas da matriz do mapa e o OpenGL os guarda
   // multiplicados pela inversa da modelview de agora (a da camera) -> funcionam em coordenadas do
   // mundo, mesmo nas partes deslocadas pela vista explodida
   const GLenum coords[4] = {GL_S, GL_T, GL_R, GL_Q};
   const GLenum ligar[4] = {GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_TEXTURE_GEN_R, GL_TEXTURE_GEN_Q};
   for (int i = 0; i < 4; i++) {
      const GLfloat plano[4] = {matriz[i], matriz[4 + i], matriz[8 + i], matriz[12 + i]};
      glTexGeni(coords[i], GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
      glTexGenfv(coords[i], GL_EYE_PLANE, plano);
      glEnable(ligar[i]);
   }
   glMatrixMode(GL_TEXTURE);
   glPushMatrix();
   glLoadIdentity();
   glMatrixMode(GL_MODELVIEW);
   // cor = s * degrau + (1 - s) * escuro (s = resultado da comparacao, 1 = o sol chega):
   // GL_INTERPOLATE entre a cor do vertice e a cor constante, pesando pela textura
   const GLfloat cte[4] = {escuro, escuro, escuro, 1};
   glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
   glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_INTERPOLATE);
   glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_PRIMARY_COLOR);
   glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB, GL_CONSTANT);
   glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_RGB, GL_TEXTURE);
   glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
   glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_COLOR);
   glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND2_RGB, GL_SRC_COLOR);
   glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, cte);
   // tela = tela * cor: no sol multiplica por 1 (nada muda), na sombra escurece
   glEnable(GL_BLEND);
   glBlendFunc(GL_ZERO, GL_SRC_COLOR);
}

void mapaAplicarTerminar()
{
   glMatrixMode(GL_TEXTURE);
   glPopMatrix();
   glMatrixMode(GL_MODELVIEW);
   glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);   // o resto do programa usa MODULATE
   glBindTexture(GL_TEXTURE_2D, 0);
   glPopAttrib();
}
