/*
 * camera.cpp - Frente 1: cameras e visita guiada.
 * Cada modo guarda o proprio estado, entao trocar de camera e voltar nao perde a posicao.
 */
#include "glut_compat.h"
#include <cmath>
#include <cstdio>
#include <vector>
#include "camera.h"
#include "bezier.h"

static const float GRAUS = 3.14159265f / 180.0f;

static ModoCamera modo = ORBITAL;
static Vec3 centro = {0, 0, 0};
static int larg = 1280, alt = 720;

// orbital: angulos em graus em volta do centro
static float azimute = 45, elevacao = 25, distancia = 60;
// de cima: metade da altura visivel no glOrtho
static float meiaAltura = 70;   // cabe o caminho da visita inteiro (raio ~62 em z)
// livre: posicao do olho e para onde ele olha (yaw em volta de y, pitch para cima/baixo)
static Vec3 olho = {0, 1.7f, 25};
static float yaw = 180, pitch = 0;
// visita guiada
static std::vector<Vec3> caminho;
static float tVisita = 0, voltasPorSegundo = 1.0f / 40.0f;   // uma volta em 40 s
static bool pausado = false;

static void logEstado()
{
   static const char *nomes[] = {"", "orbital", "de cima (ortografica)", "livre", "visita guiada"};
   printf("camera: %s", nomes[modo]);
   if (modo == VISITA)
      printf(" | %s | uma volta em %.0f s", pausado ? "pausada" : "andando", 1.0f / voltasPorSegundo);
   printf("\n");
   fflush(stdout);
}

void cameraInit(Vec3 c)
{
   centro = c;
   olho = centro + Vec3{0, 1.7f, 25};   // na praca, de frente para a piramide
   caminho = caminhoVisita(centro);
   logEstado();
}

std::vector<Vec3> caminhoVisita(Vec3 c)
{
   // caminho da pratica 06 em escala maior: 2 cubicas, raio ~45.
   // Nas emendas o ponto de antes e o de depois sao opostos (P2-P3 = -(P4-P3)),
   // entao a camera passa sem tranco (continuidade C1). Os pontos de controle
   // internos vao bem alto/baixo porque a curva so chega a ~30% deles:
   // assim a altura da camera fica entre ~6 e ~15.
   const float s = 45.0f / 8.0f;
   const float xz[7][2] = {{8, 0}, {8, 11}, {-8, 11}, {-8, 0}, {-8, -11}, {8, -11}, {8, 0}};
   const float y[7] = {10.5f, 25.5f, -4.5f, 10.5f, 25.5f, -4.5f, 10.5f};
   std::vector<Vec3> p;
   for (int i = 0; i < 7; i++)
      p.push_back(c + Vec3{xz[i][0] * s, y[i], xz[i][1] * s});
   return p;
}

float avancarVisita(float t, float voltasPorSegundo, float dt)
{
   // se a janela travou (arrastada, minimizada) o dt vem enorme e a camera pularia
   if (dt > 0.1f) dt = 0.1f;
   t += voltasPorSegundo * dt;
   return t - std::floor(t);
}

void cameraModo(ModoCamera m)
{
   modo = m;
   cameraProjecao(larg, alt);
   logEstado();
}

ModoCamera cameraModoAtual() { return modo; }

void cameraProjecao(int largura, int altura)
{
   larg = largura; alt = altura > 0 ? altura : 1;
   float aspecto = (float)larg / alt;
   glMatrixMode(GL_PROJECTION);
   glLoadIdentity();
   if (modo == DE_CIMA)   // sem perspectiva: vira uma planta do museu
      glOrtho(-meiaAltura * aspecto, meiaAltura * aspecto, -meiaAltura, meiaAltura, 1, 400);
   else
      gluPerspective(50.0, aspecto, 0.5, 500.0);
   glMatrixMode(GL_MODELVIEW);
}

// direcao para onde a camera livre olha
static Vec3 frenteLivre()
{
   return Vec3{std::sin(yaw * GRAUS) * std::cos(pitch * GRAUS), std::sin(pitch * GRAUS),
               std::cos(yaw * GRAUS) * std::cos(pitch * GRAUS)};
}

void cameraAplicar()
{
   Vec3 e, a;   // olho e alvo
   switch (modo) {
   case ORBITAL:
      e = centro + Vec3{std::cos(elevacao * GRAUS) * std::sin(azimute * GRAUS),
                        std::sin(elevacao * GRAUS),
                        std::cos(elevacao * GRAUS) * std::cos(azimute * GRAUS)} * distancia;
      gluLookAt(e.x, e.y, e.z, centro.x, centro.y, centro.z, 0, 1, 0);
      break;
   case DE_CIMA:
      // olhando reto para baixo o vup (0,1,0) fica paralelo a direcao de visao,
      // entao usa (0,0,-1), como na pratica 02
      gluLookAt(centro.x, centro.y + 150, centro.z, centro.x, centro.y, centro.z, 0, 0, -1);
      break;
   case LIVRE:
      a = olho + frenteLivre();
      gluLookAt(olho.x, olho.y, olho.z, a.x, a.y, a.z, 0, 1, 0);
      break;
   case VISITA:
      e = pontoCaminho(caminho, tVisita);
      a = centro + Vec3{0, 3, 0};   // olha sempre para o meio do museu
      gluLookAt(e.x, e.y, e.z, a.x, a.y, a.z, 0, 1, 0);
      break;
   }
}

bool cameraTecla(unsigned char k)
{
   if (k >= '1' && k <= '4') { cameraModo((ModoCamera)(k - '0')); return true; }

   if (k == '+' || k == '=' || k == '-') {
      bool mais = k != '-';
      if (modo == ORBITAL) {
         distancia *= mais ? 0.9f : 1.1f;
         if (distancia < 10) distancia = 10;
         if (distancia > 200) distancia = 200;
      } else if (modo == DE_CIMA) {
         meiaAltura *= mais ? 0.9f : 1.1f;
         if (meiaAltura < 5) meiaAltura = 5;
         if (meiaAltura > 150) meiaAltura = 150;
         cameraProjecao(larg, alt);
      } else if (modo == VISITA) {
         voltasPorSegundo *= mais ? 1.25f : 0.8f;
         logEstado();
      }
      return true;
   }

   if (k == ' ' && (modo == VISITA || modo == DE_CIMA)) { pausado = !pausado; logEstado(); return true; }

   if (modo == LIVRE) {
      const float passo = 1.0f;
      Vec3 f = frenteLivre(); f.y = 0;   // anda no plano, como uma pessoa
      float n = comprimento(f); if (n > 0) f = f * (1 / n);
      Vec3 lado = {-f.z, 0, f.x};
      switch (k) {
      case 'w': olho = olho + f * passo; return true;
      case 's': olho = olho - f * passo; return true;
      case 'a': olho = olho - lado * passo; return true;
      case 'd': olho = olho + lado * passo; return true;
      case 'q': olho.y += passo; return true;
      case 'e': if (olho.y - passo > 0.5f) olho.y -= passo; return true;   // nao entra no chao
      }
   }
   return false;
}

void cameraArrastar(int dx, int dy)
{
   if (modo == ORBITAL) {
      azimute -= dx * 0.4f;
      elevacao += dy * 0.4f;
      if (elevacao < 3) elevacao = 3;      // nao passa para baixo do chao
      if (elevacao > 89) elevacao = 89;    // nem vira de cabeca para baixo
   } else if (modo == LIVRE) {
      yaw -= dx * 0.3f;
      pitch -= dy * 0.3f;
      if (pitch > 80) pitch = 80;
      if (pitch < -80) pitch = -80;
   }
}

void cameraAtualizar(float dt)
{
   // a visita continua andando em todos os modos (na vista de cima da para ver a
   // camera percorrendo o caminho); espaco pausa na visita e na vista de cima
   if (!pausado) tVisita = avancarVisita(tVisita, voltasPorSegundo, dt);
}

void cameraDesenharExtras()
{
   if (modo != DE_CIMA) return;
   desenharCaminho(caminho);
   // onde a camera da visita esta agora (esfera amarela)
   Vec3 p = pontoCaminho(caminho, tVisita);
   glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glColor3f(1, 1, 0);
   glPushMatrix();
   glTranslatef(p.x, p.y, p.z);
   glutSolidSphere(1.2, 16, 12);
   glPopMatrix();
   glPopAttrib();
}
