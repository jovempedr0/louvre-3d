/*
 * picking.cpp - conversao id <-> cor, coordenadas do mouse e leitura do pixel.
 */
#include "glut_compat.h"
#include <cstdlib>
#include "picking.h"

void corDoId(int id, unsigned char rgb[3])
{
   int v = id + 1;   // 0 (preto) e o fundo
   rgb[0] = (unsigned char)(((v >> 6) & 7) * 32 + 16);
   rgb[1] = (unsigned char)(((v >> 3) & 7) * 32 + 16);
   rgb[2] = (unsigned char)((v & 7) * 32 + 16);
}

int idDaCor(const unsigned char rgb[3])
{
   // dividir por 32 pega a faixa do canal: o +16 da cor deixa folga de 16 para cada lado
   int v = (rgb[0] / 32) << 6 | (rgb[1] / 32) << 3 | (rgb[2] / 32);
   return v - 1;
}

void paraFramebuffer(int mx, int my, float escala, int alturaFb, int &fx, int &fy)
{
   fx = (int)(mx * escala);
   fy = alturaFb - 1 - (int)(my * escala);   // o mouse conta de cima, o glReadPixels de baixo
}

float escalaFramebuffer()
{
   GLint vp[4];
   glGetIntegerv(GL_VIEWPORT, vp);
   int w = glutGet(GLUT_WINDOW_WIDTH);
   return w > 0 ? (float)vp[2] / w : 1.0f;
}

int pickNoPixel(int mx, int my)
{
   GLint vp[4];
   glGetIntegerv(GL_VIEWPORT, vp);
   int fx, fy;
   paraFramebuffer(mx, my, escalaFramebuffer(), vp[3], fx, fy);
   unsigned char rgb[3];
   glReadBuffer(GL_BACK);   // a cena de cores foi desenhada no back buffer e nunca vai para a tela
   glPixelStorei(GL_PACK_ALIGNMENT, 1);
   glReadPixels(fx, fy, 1, 1, GL_RGB, GL_UNSIGNED_BYTE, rgb);
   return idDaCor(rgb);
}

bool ehClique(int x0, int y0, int x1, int y1)
{
   return std::abs(x1 - x0) <= 3 && std::abs(y1 - y0) <= 3;
}
