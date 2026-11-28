/*
 * main.cpp - Louvre 3D
 * Abre a janela, despacha teclado/mouse para os modulos e desenha a cena na ordem certa.
 * O mapa de teclas completo esta no README e no plano.
 */
#include "glut_compat.h"
#include <cstdio>
#include <cstdlib>
#include "cena.h"

static int largura = 1280, altura = 720;
static int quadros = 0, ultimoFps = 0;   // contador de fps impresso no terminal

static void display()
{
   glClearColor(0.55f, 0.75f, 0.95f, 1.0f);
   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();
   gluLookAt(30, 20, 30, 0, 0, 0, 0, 1, 0);   // camera provisoria

   desenharChao();

   glutSwapBuffers();
   quadros++;
}

static void reshape(int w, int h)
{
   largura = w; altura = h > 0 ? h : 1;
   glViewport(0, 0, largura, altura);
   glMatrixMode(GL_PROJECTION);
   glLoadIdentity();
   gluPerspective(50.0, (double)largura / altura, 0.5, 500.0);
}

static void teclado(unsigned char k, int, int)
{
   if (k == 27) exit(0);
}

static void idle()
{
   int agora = glutGet(GLUT_ELAPSED_TIME);
   if (agora - ultimoFps >= 2000) {
      printf("fps: %.1f\n", quadros * 1000.0 / (agora - ultimoFps));
      fflush(stdout);
      quadros = 0; ultimoFps = agora;
   }
   glutPostRedisplay();
}

int main(int argc, char **argv)
{
   glutInit(&argc, argv);
   glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
   glutInitWindowSize(largura, altura);
   glutCreateWindow("Louvre 3D");

   glEnable(GL_DEPTH_TEST);
   cenaInit();

   glutDisplayFunc(display);
   glutReshapeFunc(reshape);
   glutKeyboardFunc(teclado);
   glutIdleFunc(idle);
   glutMainLoop();
   return 0;
}
