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
#include "luz.h"
#include "textura.h"
#include "textos.h"
#include "hud.h"
#include "picking.h"
#include <vector>

static int largura = 1280, altura = 720;
static int quadros = 0, ultimoFps = 0;   // contador de fps impresso no terminal
static int tempoAnterior = 0;            // para o dt das animacoes
static int mouseX = 0, mouseY = 0;       // ultima posicao do mouse durante o arrasto
static bool arrastando = false;
static std::vector<Parte> partes;        // o Louvre, uma parte por objeto do .obj
static const char *CAMINHO_MODELO = "assets/louvre/louvre.obj";
static std::map<std::string, InfoParte> textos;   // historia de cada parte clicavel (Frente 3)
static bool ajudaVisivel = false;
static int selecionada = -1;             // indice em partes da parte clicada; -1 = nenhuma
static int apertouX = 0, apertouY = 0;   // onde o botao desceu: separa clique de arrasto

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

// so as partes com texto no assets/textos.txt sao clicaveis (o "entorno" nao tem)
static bool clicavel(const Parte &p) { return textos.count(p.nome) > 0; }

// o Louvre de verdade: a parte selecionada ganha um brilho amarelado (emissao do material)
static void desenharPartes()
{
   for (size_t i = 0; i < partes.size(); i++) {
      bool destaque = (int)i == selecionada;
      if (destaque) {
         const GLfloat amarelo[] = {0.3f, 0.25f, 0.0f, 1};
         glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, amarelo);
      }
      desenharParte(partes[i]);
      if (destaque) {
         const GLfloat nada[] = {0, 0, 0, 1};
         glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, nada);
      }
   }
}

// picking por cor: desenha cada parte numa cor unica no back buffer e le o pixel do mouse.
// Nao chama glutSwapBuffers: essa imagem nunca aparece, o proximo display() desenha por cima
static void selecionar(int x, int y)
{
   if (partes.empty()) return;
   glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
   glClearColor(0, 0, 0, 1);   // preto = fundo (idDaCor devolve -1)
   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
   // a cor precisa chegar ao pixel exatamente como foi pedida: luz e textura mudariam a cor,
   // o dither mistura pixels vizinhos e o blend mistura com o fundo
   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glDisable(GL_DITHER);
   glDisable(GL_BLEND);
   glEnable(GL_DEPTH_TEST);   // mesmo com a tecla z: so a parte da frente pode ser escolhida
   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();
   cameraAplicar();
   for (size_t i = 0; i < partes.size(); i++) {
      unsigned char cor[3] = {0, 0, 0};   // o entorno vai em preto: tapa o que fica atras dele
      if (clicavel(partes[i])) corDoId((int)i, cor);
      glColor3ubv(cor);
      glCallList(partes[i].lista);   // direto a lista: desenharParte liga textura e brilho
   }
   int id = pickNoPixel(x, y);
   glPopAttrib();
   selecionada = (id >= 0 && id < (int)partes.size()) ? id : -1;
   printf("selecionada: %s\n", selecionada >= 0 ? partes[selecionada].nome.c_str() : "nenhuma");
   glutPostRedisplay();
}

static void display()
{
   Vec3 ceu = corCeu(luzHora());   // o fundo e o ceu: muda com a hora
   glClearColor(ceu.x, ceu.y, ceu.z, 1.0f);
   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();
   cameraAplicar();
   luzAplicar();      // depois da camera: a luz fica presa ao mundo, nao a camera
   luzDesenharCeu();

   if (partes.empty()) {
      desenharChao();
      desenharProvisorio();
   } else {
      desenharChaoGrande();
      desenharPartes();
   }
   cameraDesenharExtras();
   if (selecionada >= 0) hudPainel(textos[partes[selecionada].nome], largura, altura);
   hudAjuda(ajudaVisivel, largura, altura);   // por ultimo: o HUD fica por cima de tudo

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
   if (luzTecla(k)) return;
   if (texturaTecla(k)) return;
   if (k == 'h') ajudaVisivel = !ajudaVisivel;
}

static void mouse(int botao, int estado, int x, int y)
{
   if (botao != GLUT_LEFT_BUTTON) return;
   arrastando = estado == GLUT_DOWN;
   mouseX = x; mouseY = y;
   if (estado == GLUT_DOWN) { apertouX = x; apertouY = y; }
   else if (ehClique(apertouX, apertouY, x, y)) selecionar(x, y);   // andou pouco: foi clique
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
   luzAtualizar((agora - tempoAnterior) / 1000.0f);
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
   luzInit();
   if (!carregarModelo(CAMINHO_MODELO, partes))
      printf("Sem o modelo do Louvre: mostrando a cena provisoria.\n"
             "Para gerar: python3 tools/gltf_para_obj.py ~/Downloads/the_louvre assets/louvre\n");
   // o conversor ja poe a origem no meio da piramide, entao as cameras olham para (0,0,0)
   cameraInit(Vec3{0, 0, 0});
   textos = carregarTextos("assets/textos.txt");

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
