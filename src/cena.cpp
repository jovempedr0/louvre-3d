/*
 * cena.cpp - chao da praca em volta do museu.
 */
#include "glut_compat.h"
#include "cena.h"

static const float METADE = 30.0f;   // chao de 60 x 60

void cenaInit() {}

void desenharChao()
{
   glColor3f(0.62f, 0.58f, 0.52f);   // tom de pedra clara
   glNormal3f(0, 1, 0);
   glBegin(GL_QUADS);
   glTexCoord2f(0, 0);   glVertex3f(-METADE, 0, METADE);
   glTexCoord2f(20, 0);  glVertex3f(METADE, 0, METADE);
   glTexCoord2f(20, 20); glVertex3f(METADE, 0, -METADE);
   glTexCoord2f(0, 20);  glVertex3f(-METADE, 0, -METADE);
   glEnd();
}
