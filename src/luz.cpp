/*
 * luz.cpp - sol, ceu, holofotes e FLAT/SMOOTH (pratica 04).
 *
 * Eixos do modelo (ver README): +x aponta para o leste (Pavillon de l'Horloge),
 * +z para o sul (Ala Denon, lado do Sena). O sol nasce no leste, passa pelo sul e se poe no oeste.
 */
#include "glut_compat.h"
#include <cmath>
#include <cstdio>
#include "luz.h"

static const float PI = 3.14159265f;

static float hora = 10.0f;     // comeca de manha, com o sol de lado (faces da piramide com tons diferentes)
static bool ciclo = false;     // ciclo automatico desligado: na demo a hora muda quando a gente quer
static bool flat = false;
// holofotes: 0 = automatico (acendem a noite), 1 = sempre ligados, 2 = sempre desligados
static int modoHolofotes = 0;

// dois holofotes no chao da Cour Napoleon, na frente da piramide, apontando para o meio dela
static const Vec3 HOLOFOTES[2] = {{-40, 0.5f, 40}, {40, 0.5f, 40}};
static const Vec3 ALVO = {0, 10, 0};   // a piramide vai de y = 0 a ~21 m

static Vec3 misturar(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }
static float limitar(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static Vec3 normalizar(Vec3 v) { return v * (1.0f / comprimento(v)); }

Vec3 direcaoSol(float h)
{
   // o sol da meia volta em 12 h: angulo 0 as 6h (horizonte leste), 90 graus ao meio-dia,
   // 180 as 18h (horizonte oeste) e abaixo do chao a noite. O z fixo inclina o caminho
   // para o sul, como em Paris: ao meio-dia o sol fica alto mas nao exatamente a pino
   float a = (h - 6.0f) / 12.0f * PI;
   return normalizar(Vec3{std::cos(a), std::sin(a), 0.35f});
}

bool ehNoite(float h) { return h < 6.0f || h >= 18.0f; }

Vec3 corCeu(float h)
{
   const Vec3 noite = {0.02f, 0.03f, 0.10f}, laranja = {0.95f, 0.55f, 0.30f}, dia = {0.55f, 0.75f, 0.95f};
   float e = direcaoSol(h).y;   // altura do sol: o ceu depende so dela
   if (e >= 0.3f) return dia;
   if (e >= 0.0f) return misturar(laranja, dia, e / 0.3f);            // sol baixo: laranja -> azul
   if (e >= -0.15f) return misturar(noite, laranja, (e + 0.15f) / 0.15f);   // crepusculo
   return noite;
}

float luzHora() { return hora; }

static bool holofotesAcesos()
{
   return modoHolofotes == 1 || (modoHolofotes == 0 && ehNoite(hora));
}

void luzInit()
{
   glEnable(GL_LIGHTING);
   glEnable(GL_LIGHT0);
   glEnable(GL_COLOR_MATERIAL);   // glColor vira a cor ambiente+difusa do material
   glShadeModel(GL_SMOOTH);
   // holofotes: luz posicional (w = 1) com cone. Corte = meio angulo do cone; o expoente
   // concentra a luz no meio do cone. Cor quente, como lampada de vapor de sodio
   const GLfloat quente[] = {1.0f, 0.85f, 0.6f, 1.0f};
   const GLenum holofotes[2] = {GL_LIGHT1, GL_LIGHT2};
   for (GLenum luz : holofotes) {
      glLightfv(luz, GL_DIFFUSE, quente);
      glLightfv(luz, GL_SPECULAR, quente);
      glLightf(luz, GL_SPOT_CUTOFF, 35.0f);
      glLightf(luz, GL_SPOT_EXPONENT, 8.0f);
   }
}

void luzAplicar()
{
   Vec3 d = direcaoSol(hora);
   // forca do sol: 0 abaixo do horizonte, sobe ate 1 quando ele passa de ~17 graus de altura
   float forca = limitar(d.y / 0.3f, 0, 1);
   // sol baixo e alaranjado, sol alto e branco
   Vec3 cor = misturar(Vec3{1.0f, 0.6f, 0.35f}, Vec3{1, 1, 1}, forca) * forca;
   // difusa baixa: a textura da fotogrametria ja tem sol e sombra "pintados"; com difusa 1 + ambiente
   // a cor satura no branco e as faces da piramide viradas para o sol ficam todas iguais
   const GLfloat difusa[] = {cor.x * 0.6f, cor.y * 0.6f, cor.z * 0.6f, 1};
   const GLfloat especular[] = {cor.x, cor.y, cor.z, 1};   // brilho no vidro da piramide
   const GLfloat posicao[] = {d.x, d.y, d.z, 0};            // w = 0: luz direcional (sol no infinito)
   glLightfv(GL_LIGHT0, GL_DIFFUSE, difusa);
   glLightfv(GL_LIGHT0, GL_SPECULAR, especular);
   glLightfv(GL_LIGHT0, GL_POSITION, posicao);

   // ambiente: 0,5 de dia, azulado e fraco a noite (para os holofotes aparecerem); passa
   // de um para o outro no crepusculo, enquanto o sol esta perto do horizonte
   Vec3 amb = misturar(Vec3{0.08f, 0.08f, 0.14f}, Vec3{0.5f, 0.5f, 0.5f}, limitar((d.y + 0.1f) / 0.4f, 0, 1));
   const GLfloat ambiente[] = {amb.x, amb.y, amb.z, 1};
   glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambiente);

   GLenum luzes[2] = {GL_LIGHT1, GL_LIGHT2};
   for (int i = 0; i < 2; i++) {
      if (!holofotesAcesos()) { glDisable(luzes[i]); continue; }
      Vec3 p = HOLOFOTES[i], dir = normalizar(ALVO - p);
      const GLfloat pos[] = {p.x, p.y, p.z, 1};   // w = 1: luz posicional, num ponto do mundo
      const GLfloat direcao[] = {dir.x, dir.y, dir.z};
      glLightfv(luzes[i], GL_POSITION, pos);
      glLightfv(luzes[i], GL_SPOT_DIRECTION, direcao);
      glEnable(luzes[i]);
   }
   glShadeModel(flat ? GL_FLAT : GL_SMOOTH);
}

// esfera com a cor de cada vertice calculada aqui (difusa de Lambert: ambiente + max(0, N.L)),
// com a iluminacao do OpenGL desligada. O glShadeModel vale do mesmo jeito: no SMOOTH (Gouraud)
// a cor e interpolada entre os vertices; no FLAT a face inteira fica com a cor de um vertice so
static void esferaIluminada(float raio, int fatias, int pilhas, Vec3 cor, Vec3 luz, float ambiente)
{
   for (int i = 0; i < pilhas; i++) {
      glBegin(GL_QUAD_STRIP);
      for (int j = 0; j <= fatias; j++) {
         for (int k = 1; k >= 0; k--) {   // dois aneis vizinhos: i+1 e i
            float lat = PI * (i + k) / pilhas - PI / 2, lon = 2 * PI * j / fatias;
            Vec3 n = {std::cos(lat) * std::cos(lon), std::sin(lat), std::cos(lat) * std::sin(lon)};
            float difusa = n.x * luz.x + n.y * luz.y + n.z * luz.z;
            Vec3 c = cor * (ambiente + (1 - ambiente) * (difusa > 0 ? difusa : 0));
            glColor3f(c.x, c.y, c.z);
            glVertex3f(n.x * raio, n.y * raio, n.z * raio);
         }
      }
      glEnd();
   }
}

void luzDesenharCeu()
{
   // de dia o sol, a noite a lua do lado oposto do ceu. As normais do Louvre sao por face, entao
   // FLAT e SMOOTH ficam iguais nele; numa esfera de poucas faces a diferenca aparece na hora
   Vec3 d = direcaoSol(hora);
   bool dia = d.y > -0.05f;
   Vec3 c = dia ? d : d * -1.0f;
   // a luz que pinta a esfera vem do lado de quem olha (do centro da cena), um pouco de cima:
   // a luz do proprio sol bateria nas costas dela
   Vec3 luz = normalizar(c * -1.0f + Vec3{0.3f, 0.6f, 0.2f});

   // sem iluminacao do OpenGL aqui: no Mac, com os holofotes (spots) ligados, a esfera iluminada
   // pelo pipeline sumia ou saia preta; com a cor calculada por vertice nao depende disso
   glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glPushMatrix();
   glTranslatef(c.x * 600, c.y * 600, c.z * 600);   // alem do modelo (raio 300 m), antes do far (1500)
   if (dia) esferaIluminada(30, 14, 10, Vec3{1.0f, 0.85f, 0.3f}, luz, 0.55f);   // o sol parece aceso
   else esferaIluminada(30, 14, 10, Vec3{0.85f, 0.87f, 0.95f}, luz, 0.2f);
   glPopMatrix();
   glPopAttrib();
}

bool luzTecla(unsigned char k)
{
   static const char *nomesHolofotes[] = {"automaticos (acendem a noite)", "ligados", "desligados"};
   switch (k) {
   case 'n':
      ciclo = !ciclo;
      printf("ciclo dia/noite: %s\n", ciclo ? "automatico" : "parado");
      return true;
   case '[': case ']':
      hora = std::fmod(hora + (k == ']' ? 1.0f : 23.0f), 24.0f);   // +23 = -1 sem ficar negativo
      printf("hora: %02d:%02d\n", (int)hora, (int)((hora - (int)hora) * 60));
      return true;
   case 'f':
      flat = !flat;
      printf("sombreamento: %s\n", flat ? "FLAT" : "SMOOTH");
      return true;
   case 'l':
      modoHolofotes = (modoHolofotes + 1) % 3;
      printf("holofotes: %s\n", nomesHolofotes[modoHolofotes]);
      return true;
   }
   return false;
}

void luzAtualizar(float dt)
{
   if (!ciclo) return;
   if (dt > 0.1f) dt = 0.1f;   // janela travada (arrastar, minimizar) nao pula horas
   hora = std::fmod(hora + dt * 24.0f / 60.0f, 24.0f);   // 24 h em 60 s
}
