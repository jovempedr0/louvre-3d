/*
 * main.cpp - Louvre 3D
 * Abre a janela, despacha teclado/mouse para os modulos e desenha a cena na ordem certa.
 * O mapa de teclas completo esta no README e no plano.
 */
#include "glut_compat.h"
#include <cstdio>
#include <cstdlib>
#include "cena.h"
#include "camera.h"
#include "modelo.h"
#include <vector>

static int largura = 1280, altura = 720;
static int quadros = 0, ultimoFps = 0;   // contador de fps impresso no terminal
static int tempoAnterior = 0;            // para o dt das animacoes
static int mouseX = 0, mouseY = 0;       // ultima posicao do mouse durante o arrasto
static bool arrastando = false;
static std::vector<Parte> partes;        // o Louvre, uma parte por objeto do .obj
static const char *CAMINHO_MODELO = "assets/louvre/louvre.obj";

// reserva para quem ainda nao gerou o modelo (ver README): piramide + tres alas
static void desenharProvisorio()
{
   glColor3f(0.75f, 0.85f, 0.95f);
   glPushMatrix();
   glRotatef(-90, 1, 0, 0);
   glRotatef(45, 0, 0, 1);
   glutSolidCone(7.0, 7.0, 4, 1);   // cone de 4 lados = piramide
   glPopMatrix();
   glColor3f(0.85f, 0.78f, 0.62f);
   const float alas[3][4] = {{0, -18, 40, 6}, {-18, 0, 6, 40}, {18, 0, 6, 40}};   // x, z, largura, profundidade
   for (const auto& a : alas) {
      glPushMatrix();
      glTranslatef(a[0], 4, a[1]);
      glScalef(a[2], 8, a[3]);
      glutSolidCube(1.0);
      glPopMatrix();
   }
}

// provisorio ate a Frente 2: uma luz fixa para os volumes aparecerem
static void luzProvisoria()
{
   // sol de fim de tarde, bem de lado: cada face da piramide recebe uma intensidade diferente
   const GLfloat pos[] = {0.8f, 0.7f, 0.2f, 0.0f};
   const GLfloat ambiente[] = {0.5f, 0.5f, 0.5f, 1.0f};   // a textura da fotogrametria ja tem sombra
   // difusa baixa: com a padrao (1,1,1) + ambiente a cor satura no branco e as faces da piramide
   // viradas para a luz ficam todas iguais (a piramide parece "chapada")
   const GLfloat difusa[] = {0.6f, 0.6f, 0.6f, 1.0f};
   glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambiente);
   glLightfv(GL_LIGHT0, GL_DIFFUSE, difusa);
   glEnable(GL_LIGHTING);
   glEnable(GL_LIGHT0);
   glEnable(GL_COLOR_MATERIAL);
   glLightfv(GL_LIGHT0, GL_POSITION, pos);
}

static void display()
{
   glClearColor(0.55f, 0.75f, 0.95f, 1.0f);
   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();
   cameraAplicar();
   luzProvisoria();   // depois da camera: a luz fica presa ao mundo, nao a camera

   if (partes.empty()) {
      desenharChao();
      desenharProvisorio();
   } else {
      for (const Parte &p : partes) desenharParte(p);
   }
   cameraDesenharExtras();

   glutSwapBuffers();
   quadros++;
}

static void reshape(int w, int h)
{
   largura = w; altura = h > 0 ? h : 1;
   glViewport(0, 0, largura, altura);
   cameraProjecao(largura, altura);
}

static void teclado(unsigned char k, int, int)
{
   if (k == 27) exit(0);
   if (cameraTecla(k)) return;
}

static void mouse(int botao, int estado, int x, int y)
{
   if (botao != GLUT_LEFT_BUTTON) return;
   arrastando = estado == GLUT_DOWN;
   mouseX = x; mouseY = y;
}

static void movimento(int x, int y)
{
   if (!arrastando) return;
   cameraArrastar(x - mouseX, y - mouseY);
   mouseX = x; mouseY = y;
}

static void idle()
{
   int agora = glutGet(GLUT_ELAPSED_TIME);
   cameraAtualizar((agora - tempoAnterior) / 1000.0f);
   tempoAnterior = agora;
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
   glEnable(GL_NORMALIZE);   // o glScalef das alas estica as normais
   cenaInit();
   if (!carregarModelo(CAMINHO_MODELO, partes))
      printf("Sem o modelo do Louvre: mostrando a cena provisoria.\n"
             "Para gerar: python3 tools/gltf_para_obj.py ~/Downloads/the_louvre assets/louvre\n");
   // o conversor ja poe a origem no meio da piramide, entao as cameras olham para (0,0,0)
   cameraInit(Vec3{0, 0, 0});

   glutDisplayFunc(display);
   glutReshapeFunc(reshape);
   glutKeyboardFunc(teclado);
   glutMouseFunc(mouse);
   glutMotionFunc(movimento);
   glutIdleFunc(idle);
   tempoAnterior = glutGet(GLUT_ELAPSED_TIME);
   glutMainLoop();
   return 0;
}
