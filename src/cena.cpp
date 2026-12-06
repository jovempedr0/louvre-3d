/*
 * cena.cpp - chao da praca em volta do museu.
 */
#include "glut_compat.h"
#include "cena.h"
#include "textura.h"

static const float METADE = 30.0f;   // chao de 60 x 60 (cena provisoria)
// chao grande do modelo real: o Louvre convertido e um circulo de 300 m de raio e fora dele
// ficava o vazio. Fica abaixo do Sena (o ponto mais baixo do modelo) para nunca aparecer
// por cima de nenhuma parte dele
static const float METADE_GRANDE = 1000.0f, Y_GRANDE = -37.0f;
static const float REPETICOES = 200.0f;   // a textura se repete 200 vezes: uma casa a cada ~1,25 m
static GLuint texturaChao = 0;

void cenaInit()
{
   texturaChao = texturaXadrez(64, 0x8);   // 64 x 64 pixels, casas de 8 pixels
}

// Repete o xadrez n vezes por eixo e usa a cor da pedra quando as texturas estão desligadas.
static void quadradoTexturizado(float metade, float y, float n)
{
   bool comTextura = texturaChao && texturasLigadas();
   if (comTextura) {
      glEnable(GL_TEXTURE_2D);
      glBindTexture(GL_TEXTURE_2D, texturaChao);
      glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);   // textura x luz: dia/noite continua valendo
      glColor3f(1, 1, 1);
   } else {
      glColor3f(0.62f, 0.58f, 0.52f);   // sem textura: tom de pedra clara
   }
   glNormal3f(0, 1, 0);
   glBegin(GL_QUADS);
   glTexCoord2f(0, 0); glVertex3f(-metade, y, metade);
   glTexCoord2f(n, 0); glVertex3f(metade, y, metade);
   glTexCoord2f(n, n); glVertex3f(metade, y, -metade);
   glTexCoord2f(0, n); glVertex3f(-metade, y, -metade);
   glEnd();
   if (comTextura) glDisable(GL_TEXTURE_2D);
}

void desenharChao() { quadradoTexturizado(METADE, 0, 20); }

void desenharChaoGrande() { quadradoTexturizado(METADE_GRANDE, Y_GRANDE, REPETICOES); }
