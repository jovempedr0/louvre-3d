/*
 * main.cpp - Louvre 3D
 * Inicializa a janela GLUT e coordena a entrada, a animação e as passadas de renderização.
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
#include "piramide.h"
#include "mapasombra.h"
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
static int idPiramide = -1;              // a piramide grande em partes (-1 = modelo sem ela)
static GLuint barras = 0;                // display list da estrutura de aco dela (piramide.cpp)
static bool sombras = true;              // tecla g
static bool mapaOk = false;              // a placa tem FBO e ARB_shadow: sombra por mapa; senao planar
static const float RAIO_SOMBRA = 220;    // o mapa cobre um quadrado de 440 m em volta do museu
static const float ESCURO_SOMBRA = 0.6f; // na sombra a cor cai para 60% (so a luz ambiente)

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

// Desenha o aço com o mesmo deslocamento do vidro e limpa o brilho especular após a passada.
static void desenharEstrutura()
{
   if (!barras) return;
   Vec3 d = deslocamento(partes[idPiramide]);
   const GLfloat brilho[] = {0.5f, 0.5f, 0.5f, 1}, nada[] = {0, 0, 0, 1};
   glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, brilho);
   glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 40.0f);
   glColor3f(0.32f, 0.34f, 0.37f);
   glPushMatrix();
   glTranslatef(d.x, d.y, d.z);
   glCallList(barras);
   glPopMatrix();
   glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, nada);
}

// tudo o que e opaco, cada parte no seu lugar da vista explodida, sem cor (listaForma): usado
// nas duas passadas da sombra por mapa
static void desenharFormasOpacas()
{
   for (const Parte &p : partes) {
      if (p.vidro) continue;   // o vidro deixa o sol passar; a sombra da piramide vem das barras
      Vec3 d = deslocamento(p);
      glPushMatrix();
      glTranslatef(d.x, d.y, d.z);
      glCallList(p.listaForma);
      glPopMatrix();
   }
   if (barras) {
      Vec3 d = deslocamento(partes[idPiramide]);
      glPushMatrix();
      glTranslatef(d.x, d.y, d.z);
      glCallList(barras);
      glPopMatrix();
   }
}

// Entrega a direção do sol e indica se a técnica de sombra ativa pode ser aplicada neste quadro.
static bool solParaSombra(Vec3 &sol)
{
   sol = direcaoSol(luzHora());
   // a noite nao tem sombra; a planar precisa do sol mais alto (no chao ela ficaria comprida demais)
   return sombras && !partes.empty() && sol.y >= (mapaOk ? 0.05f : 0.15f);
}

// passada 1 da sombra por mapa: a cena vista do sol, so profundidade
static void desenharMapaSombra()
{
   Vec3 sol;
   if (!mapaOk || !solParaSombra(sol)) return;
   mapaComecar(sol, centro, RAIO_SOMBRA);
   desenharFormasOpacas();
   mapaTerminar();
}

// uma parte achatada no chao pela matriz m, no lugar dela na vista explodida
static void sombraDe(const Parte &p, const float m[16])
{
   Vec3 d = deslocamento(p);
   glPushMatrix();
   glMultMatrixf(m);              // achata no chao...
   glTranslatef(d.x, d.y, d.z);   // ...a parte ja no lugar dela
   glCallList(p.listaForma);      // sem a cor da oclusao: a sombra e preta
   glPopMatrix();
}

// Escurece a cena opaca com o mapa ou projeta sombras no piso quando o mapa está indisponível.
// Na projeção planar, o stencil impede escurecimento repetido. O piso e o entorno só recebem sombra.
static void desenharSombras()
{
   Vec3 sol;
   if (!solParaSombra(sol)) return;
   if (mapaOk) {   // passada 2 da sombra por mapa: escurece o que o sol nao alcanca
      mapaAplicarComecar(ESCURO_SOMBRA);
      desenharFormasOpacas();
      mapaAplicarTerminar();
      return;
   }
   if (idPiramide < 0) return;
   float m[16];
   matrizSombra(sol, partes[idPiramide].base + 0.05f, m);   // 5 cm acima do chao: nao briga no z-buffer
   glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glEnable(GL_BLEND);
   glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
   glDepthMask(GL_FALSE);
   glEnable(GL_STENCIL_TEST);
   glStencilFunc(GL_EQUAL, 0, 0xFF);         // so onde ainda nao tem sombra
   glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);   // e marca o pixel
   // da mais escura para a mais clara (o stencil deixa a primeira): barras, predios, vidro
   if (barras) {
      Vec3 d = deslocamento(partes[idPiramide]);
      glColor4f(0, 0, 0, 0.5f);
      glPushMatrix();
      glMultMatrixf(m);
      glTranslatef(d.x, d.y, d.z);
      glCallList(barras);
      glPopMatrix();
   }
   glColor4f(0, 0, 0, 0.42f);   // a foto ja tem sombra propria: mais forte que isso fica preto demais
   for (const Parte &p : partes)
      if (p.nome.compare(0, 4, "ala_") == 0 || p.nome.compare(0, 9, "pavillon_") == 0) sombraDe(p, m);
   glColor4f(0, 0, 0, 0.3f);
   for (const Parte &p : partes)
      if (p.nome.compare(0, 8, "piramide") == 0) sombraDe(p, m);
   glPopAttrib();
}

static void desenharPartes()
{
   // primeiro tudo o que e opaco, depois o vidro: a mistura (blending) usa a cor que ja esta
   // no buffer, entao o que fica atras do vidro precisa ter sido desenhado antes
   for (size_t i = 0; i < partes.size(); i++)
      if (!partes[i].vidro) desenharParteNoLugar(i);
   desenharEstrutura();
   desenharSombras();   // depois do chao (que ela escurece) e antes do vidro (que fica por cima)
   glEnable(GL_BLEND);
   glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);   // cor = alfa*vidro + (1-alfa)*o que tem atras
   glDepthMask(GL_FALSE);   // O vidro preserva a profundidade já gravada pelos objetos opacos.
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
   // Desliga os efeitos que alteram a cor do ID gravado no pixel antes da leitura.
   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glDisable(GL_DITHER);
   glDisable(GL_BLEND);
   glDisable(GL_FOG);
   glDisable(GL_MULTISAMPLE);   // sem isso a borda da parte vira a media de duas cores (outro id)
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
      glCallList(partes[i].listaForma);   // a lista sem cor: desenharParte liga textura, brilho e oclusao
      glPopMatrix();
   }
   int id = pickNoPixel(x, y);
   glPopAttrib();
   selecionada = (id >= 0 && id < (int)partes.size()) ? id : -1;
   printf("selecionada: %s\n", selecionada >= 0 ? partes[selecionada].nome.c_str() : "nenhuma");
   glutPostRedisplay();
}

// Desenha a cena e o HUD no back buffer antes de apresentar o quadro completo.
static void display()
{
   Vec3 ceu = corCeu(luzHora());   // o fundo e o ceu: muda com a hora
   glClearColor(ceu.x, ceu.y, ceu.z, 1.0f);
   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
   desenharMapaSombra();   // antes de tudo: desenha num FBO proprio, a tela nao muda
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

// Recalcula o viewport e a projeção quando a janela muda de tamanho.
static void reshape(int w, int h)
{
   largura = w; altura = h > 0 ? h : 1;
   glViewport(0, 0, largura, altura);
   cameraProjecao(largura, altura);
}

// Delega a tecla aos módulos antes de tratar os atalhos globais.
static void teclado(unsigned char k, int, int)
{
   if (k == 27) exit(0);
   if (cameraTecla(k)) return;
   if (luzTecla(k)) return;
   if (texturaTecla(k)) return;
   if (modeloTecla(k)) return;
   if (k == 'h') ajudaVisivel = !ajudaVisivel;
   if (k == 'g') {
      sombras = !sombras;
      printf("sombras: %s\n", sombras ? "ligadas" : "desligadas");
   }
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

// Compara as posições ao pressionar e soltar o botão esquerdo para distinguir clique de arrasto.
static void mouse(int botao, int estado, int x, int y)
{
   if (botao != GLUT_LEFT_BUTTON) return;
   arrastando = estado == GLUT_DOWN;
   mouseX = x; mouseY = y;
   if (estado == GLUT_DOWN) { apertouX = x; apertouY = y; }
   else if (ehClique(apertouX, apertouY, x, y)) selecionar(x, y);   // andou pouco: foi clique
}

// Encaminha à câmera apenas o deslocamento desde o último evento de arrasto.
static void movimento(int x, int y)
{
   if (!arrastando) return;
   cameraArrastar(x - mouseX, y - mouseY);
   mouseX = x; mouseY = y;
}

// Avança as animações pelo tempo decorrido e solicita outro quadro ao GLUT.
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
   // stencil: sombra sem dobrar; multisample: bordas sem serrilhado (as barras da piramide tem 15 cm)
   glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_STENCIL | GLUT_MULTISAMPLE);
   glutInitWindowSize(largura, altura);
   glutCreateWindow("Louvre 3D");

   glEnable(GL_DEPTH_TEST);
   glEnable(GL_NORMALIZE);   // o glScalef das alas estica as normais
   glEnable(GL_MULTISAMPLE);
   cenaInit();
   mapaOk = mapaIniciar();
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
   for (size_t i = 0; i < partes.size(); i++)
      if (partes[i].nome == "piramide" && !partes[i].vertices.empty()) {
         idPiramide = (int)i;
         std::vector<Barra> b = barrasPiramide(partes[i].vertices, 18);   // 18 fileiras de losangos
         barras = listaBarras(b, 0.15f);
         printf("piramide: estrutura com %zu barras\n", b.size());
      }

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
