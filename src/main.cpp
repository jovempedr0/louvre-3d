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
#include "explodida.h"
#include <vector>

static int largura = 1280, altura = 720;
static int quadros = 0, ultimoFps = 0;   // contador de fps impresso no terminal
static int tempoAnterior = 0;            // para o dt das animacoes
static int mouseX = 0, mouseY = 0;       // ultima posicao do mouse durante o arrasto
static bool arrastando = false;
static std::vector<Parte> partes;        // o Louvre, uma parte por objeto do .obj
static const char *CAMINHO_MODELO = "assets/louvre/louvre.obj";
static std::map<std::string, InfoParte> textos;   // historia de cada parte clicavel (Frente 3)
static bool ajudaVisivel = true;    // abre mostrando os controles; h esconde
static int selecionada = -1;             // indice em partes da parte clicada; -1 = nenhuma
static int apertouX = 0, apertouY = 0;   // onde o botao desceu: separa clique de arrasto
static Vec3 centro = {0, 0, 0};          // centro das partes (sem o entorno): de onde elas se afastam
static float kExplodida = 0;             // 0 = montado, 1 = aberto
static bool explodindo = false;          // para onde o k esta indo (tecla x)
static bool zBuffer = true;              // tecla z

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

// vista explodida: o entorno (a cidade em volta) fica parado, as partes do museu se afastam
static Vec3 deslocamento(const Parte &p)
{
   if (p.nome == "entorno") return Vec3{0, 0, 0};
   return deslocamentoExplodida(p.centro, centro, kExplodida);
}

// uma parte na posicao da vista explodida; a selecionada ganha um brilho amarelado (emissao)
static void desenharParteNoLugar(size_t i)
{
   bool destaque = (int)i == selecionada;
   if (destaque) {
      const GLfloat amarelo[] = {0.3f, 0.25f, 0.0f, 1};
      glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, amarelo);
   }
   Vec3 d = deslocamento(partes[i]);
   glPushMatrix();   // o translate vale so para esta parte
   glTranslatef(d.x, d.y, d.z);
   desenharParte(partes[i]);
   glPopMatrix();
   if (destaque) {
      const GLfloat nada[] = {0, 0, 0, 1};
      glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, nada);
   }
}

static void desenharPartes()
{
   // primeiro tudo o que e opaco, depois o vidro: a mistura (blending) usa a cor que ja esta
   // no buffer, entao o que fica atras do vidro precisa ter sido desenhado antes
   for (size_t i = 0; i < partes.size(); i++)
      if (!partes[i].vidro) desenharParteNoLugar(i);
   glEnable(GL_BLEND);
   glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);   // cor = alfa*vidro + (1-alfa)*o que tem atras
   glDepthMask(GL_FALSE);   // o vidro e testado no z-buffer mas nao grava: nao esconde o que vem depois
   for (size_t i = 0; i < partes.size(); i++)
      if (partes[i].vidro) desenharParteNoLugar(i);
   glDepthMask(GL_TRUE);
   glDisable(GL_BLEND);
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
   // o dither mistura pixels vizinhos, o blend mistura com o fundo e a neblina mistura com a
   // cor do ceu (com a camera longe, o clique nao achava nada)
   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glDisable(GL_DITHER);
   glDisable(GL_BLEND);
   glDisable(GL_FOG);
   glEnable(GL_DEPTH_TEST);   // mesmo com a tecla z: so a parte da frente pode ser escolhida
   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();
   cameraAplicar();
   for (size_t i = 0; i < partes.size(); i++) {
      unsigned char cor[3] = {0, 0, 0};   // o entorno vai em preto: tapa o que fica atras dele
      if (clicavel(partes[i])) corDoId((int)i, cor);
      glColor3ubv(cor);
      Vec3 d = deslocamento(partes[i]);   // o mesmo lugar em que a parte aparece na tela
      glPushMatrix();
      glTranslatef(d.x, d.y, d.z);
      glCallList(partes[i].lista);   // direto a lista: desenharParte liga textura e brilho
      glPopMatrix();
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
   luzDesenharFundo(largura, altura);   // ceu em degrade atras de tudo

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
   if (k == 'x') {
      explodindo = !explodindo;
      printf("vista explodida: %s\n", explodindo ? "abrindo" : "fechando");
   }
   if (k == 'z') {
      // sem o teste de profundidade vale a ordem de desenho: o que e desenhado por ultimo fica
      // por cima, mesmo estando atras (as alas do fundo aparecem na frente da piramide)
      zBuffer = !zBuffer;
      if (zBuffer) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
      printf("z-buffer: %s\n", zBuffer ? "ligado" : "desligado");
   }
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
   kExplodida = avancarExplodida(kExplodida, explodindo, (agora - tempoAnterior) / 1000.0f);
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
   if (!partes.empty()) {
      // avisa logo na abertura se um nome do modelo e do arquivo de textos nao baterem
      std::vector<std::string> nomes, semTexto, semParte;
      for (const Parte &p : partes) nomes.push_back(p.nome);
      conferirTextos(nomes, textos, semTexto, semParte);
      for (const std::string &n : semTexto) printf("textos: parte \"%s\" sem texto (nao clicavel)\n", n.c_str());
      for (const std::string &n : semParte) printf("textos: \"%s\" nao existe no modelo (nome errado?)\n", n.c_str());
   }
   centro = centroModelo(partes);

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
