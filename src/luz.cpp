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

void matrizSombra(Vec3 sol, float altura, float m[16])
{
   // o raio de luz que passa por p desce ate o plano: p - sol * (p.y - altura) / sol.y.
   // x' = x - (sx/sy)(y - h), y' = h, z' = z - (sz/sy)(y - h): cada coluna e o peso de x, y, z e 1
   float a = sol.x / sol.y, c = sol.z / sol.y;
   const float r[16] = {1, 0, 0, 0,
                        -a, 0, -c, 0,
                        0, 0, 1, 0,
                        a * altura, altura, c * altura, 1};
   for (int i = 0; i < 16; i++) m[i] = r[i];
}

Vec3 corCeu(float h)
{
   const Vec3 noite = {0.02f, 0.03f, 0.10f}, laranja = {0.95f, 0.55f, 0.30f}, dia = {0.55f, 0.75f, 0.95f};
   float e = direcaoSol(h).y;   // altura do sol: o ceu depende so dela
   if (e >= 0.3f) return dia;
   if (e >= 0.0f) return misturar(laranja, dia, e / 0.3f);            // sol baixo: laranja -> azul
   if (e >= -0.15f) return misturar(noite, laranja, (e + 0.15f) / 0.15f);   // crepusculo
   return noite;
}

Vec3 corCeuTopo(float h)
{
   // o mesmo caminho do horizonte, com cores mais fundas: o degrade da profundidade ao ceu
   const Vec3 noite = {0.005f, 0.01f, 0.04f}, laranja = {0.40f, 0.35f, 0.55f}, dia = {0.25f, 0.47f, 0.85f};
   float e = direcaoSol(h).y;
   if (e >= 0.3f) return dia;
   if (e >= 0.0f) return misturar(laranja, dia, e / 0.3f);
   if (e >= -0.15f) return misturar(noite, laranja, (e + 0.15f) / 0.15f);
   return noite;
}

void intensidadesLuz(float h, float &ambiente, float &difusa)
{
   float e = direcaoSol(h).y;
   // a textura da fotogrametria ja tem o sol e as sombras do dia em que foi fotografada: de dia
   // a nossa luz quase so repete a foto (ambiente 0,7), com um pouco de difusa (0,3) para as faces
   // da piramide terem tons diferentes. Somando no maximo 1, a cor nunca satura (nao "lava")
   ambiente = 0.08f + 0.62f * limitar((e + 0.1f) / 0.4f, 0, 1);   // cai no crepusculo ate 0,08
   difusa = 0.3f * limitar(e / 0.3f, 0, 1);                        // some com o sol no horizonte
}

void distanciasNeblina(float &inicio, float &fim)
{
   // a camera orbital fica a 160 m do centro e as alas a ate ~160 m dele: o museu fica livre.
   // A cidade convertida (ate 300 m) se apaga aos poucos e o chao grande some antes da borda
   inicio = 350;
   fim = 900;
}

void luzDesenharFundo(int largura, int altura)
{
   // ceu em degrade: um retangulo do tamanho da janela com uma cor em cima e outra embaixo;
   // o SMOOTH interpola entre elas (mesmo com a tecla f em FLAT, aqui o degrade e forcado)
   Vec3 topo = corCeuTopo(hora), horiz = corCeu(hora);
   glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glDisable(GL_FOG);
   glDisable(GL_DEPTH_TEST);   // fica atras de tudo: nao testa nem grava profundidade
   glDepthMask(GL_FALSE);
   glShadeModel(GL_SMOOTH);
   glMatrixMode(GL_PROJECTION);
   glPushMatrix();
   glLoadIdentity();
   gluOrtho2D(0, largura, altura, 0);
   glMatrixMode(GL_MODELVIEW);
   glPushMatrix();
   glLoadIdentity();
   glBegin(GL_QUADS);
   glColor3f(topo.x, topo.y, topo.z);
   glVertex2i(0, 0);
   glVertex2i(largura, 0);
   glColor3f(horiz.x, horiz.y, horiz.z);
   glVertex2i(largura, altura);
   glVertex2i(0, altura);
   glEnd();
   glMatrixMode(GL_PROJECTION);
   glPopMatrix();
   glMatrixMode(GL_MODELVIEW);
   glPopMatrix();
   glPopAttrib();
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
   float amb, dif;
   intensidadesLuz(hora, amb, dif);
   // sol baixo e alaranjado, sol alto e branco
   Vec3 cor = misturar(Vec3{1.0f, 0.6f, 0.35f}, Vec3{1, 1, 1}, forca) * forca;
   const GLfloat difusa[] = {cor.x * dif, cor.y * dif, cor.z * dif, 1};
   const GLfloat especular[] = {cor.x, cor.y, cor.z, 1};   // brilho no vidro da piramide
   const GLfloat posicao[] = {d.x, d.y, d.z, 0};            // w = 0: luz direcional (sol no infinito)
   glLightfv(GL_LIGHT0, GL_DIFFUSE, difusa);
   glLightfv(GL_LIGHT0, GL_SPECULAR, especular);
   glLightfv(GL_LIGHT0, GL_POSITION, posicao);

   // ambiente: alto de dia, azulado e fraco a noite (para os holofotes aparecerem)
   Vec3 a = misturar(Vec3{0.08f, 0.08f, 0.14f}, Vec3{0.7f, 0.7f, 0.7f}, (amb - 0.08f) / 0.62f);
   const GLfloat ambiente[] = {a.x, a.y, a.z, 1};
   glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambiente);

   // neblina linear da cor do horizonte: o que esta longe se mistura com o ceu, a cidade
   // derretida da fotogrametria se apaga e a borda do chao grande desaparece
   Vec3 ceu = corCeu(hora);
   const GLfloat corNeblina[] = {ceu.x, ceu.y, ceu.z, 1};
   float ini, fim;
   distanciasNeblina(ini, fim);
   glFogi(GL_FOG_MODE, GL_LINEAR);
   glFogfv(GL_FOG_COLOR, corNeblina);
   glFogf(GL_FOG_START, ini);
   glFogf(GL_FOG_END, fim);
   glEnable(GL_FOG);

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
   glDisable(GL_FOG);   // a 600 m o sol e a lua sumiriam na neblina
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
