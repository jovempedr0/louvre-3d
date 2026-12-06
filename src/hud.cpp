/*
 * hud.cpp - texto e caixas 2D sobre a cena 3D (pratica 02: projecao ortografica para o HUD).
 */
#include "glut_compat.h"
#include "hud.h"

static const int LARGURA_PAINEL = 360, MARGEM = 16, LINHA = 16;

// troca para uma projecao 2D em pixels da janela, sem luz, textura nem z-buffer:
// o HUD fica sempre por cima e nao recebe a iluminacao da cena
static void comecar2D(int largura, int altura)
{
   glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
   glDisable(GL_LIGHTING);
   glDisable(GL_TEXTURE_2D);
   glDisable(GL_DEPTH_TEST);
   glDisable(GL_FOG);   // o painel nao pode sumir na neblina
   glMatrixMode(GL_PROJECTION);
   glPushMatrix();
   glLoadIdentity();
   gluOrtho2D(0, largura, altura, 0);   // y para baixo, como nas coordenadas do mouse
   glMatrixMode(GL_MODELVIEW);
   glPushMatrix();
   glLoadIdentity();
}

// Restaura as matrizes e os estados que comecar2D salvou.
static void terminar2D()
{
   glMatrixMode(GL_PROJECTION);
   glPopMatrix();
   glMatrixMode(GL_MODELVIEW);
   glPopMatrix();
   glPopAttrib();
}

static void textoFonte(int x, int y, const std::string &s, void *fonte)
{
   glRasterPos2i(x, y);   // y = linha de base do texto
   for (char c : s) glutBitmapCharacter(fonte, (unsigned char)c);
}

void hudTexto(int x, int y, const std::string &s) { textoFonte(x, y, s, GLUT_BITMAP_HELVETICA_12); }

// retangulo preto semitransparente: a cena continua aparecendo por tras (blending, pratica 03)
static void caixa(int x, int y, int w, int h)
{
   glEnable(GL_BLEND);
   glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
   glColor4f(0, 0, 0, 0.6f);
   glRecti(x, y, x + w, y + h);
   glDisable(GL_BLEND);
}

void hudPainel(const InfoParte &info, int largura, int altura)
{
   // ~50 caracteres da Helvetica 12 cabem nos 360 px do painel tirando as margens
   std::vector<std::string> linhas = quebrarLinhas(info.texto, 50);
   int h = MARGEM + 22 + (int)linhas.size() * LINHA + MARGEM;
   int x = largura - LARGURA_PAINEL - MARGEM, y = MARGEM;
   comecar2D(largura, altura);
   caixa(x, y, LARGURA_PAINEL, h);
   glColor3f(1.0f, 0.85f, 0.35f);   // titulo no mesmo amarelo do destaque da parte
   textoFonte(x + MARGEM, y + MARGEM + 14, info.titulo, GLUT_BITMAP_HELVETICA_18);
   glColor3f(1, 1, 1);
   for (size_t i = 0; i < linhas.size(); i++)
      hudTexto(x + MARGEM, y + MARGEM + 22 + 12 + (int)i * LINHA, linhas[i]);
   terminar2D();
}

void hudAjuda(bool visivel, int largura, int altura)
{
   // escrito em UTF-8 (como o resto do codigo) e convertido para Latin-1 na hora de desenhar
   static const char *teclas[][2] = {
      {"1 2 3 4", "câmera orbital / de cima / livre / visita guiada"},
      {"arrastar", "gira a câmera (orbital) ou olha em volta (livre)"},
      {"w a s d", "anda na câmera livre (q e sobem/descem)"},
      {"+ -", "zoom (câmeras 1 e 2) ou velocidade da visita (4)"},
      {"espaço", "pausa a visita (câmeras 2 e 4)"},
      {"n", "ciclo dia/noite automático"},
      {"[ ]", "hora -1 / +1"},
      {"f", "FLAT / SMOOTH"},
      {"l", "holofotes: automáticos / ligados / desligados"},
      {"t", "texturas"},
      {"g", "sombras do sol"},
      {"o", "oclusão de ambiente (cantos e arcadas mais escuros)"},
      {"x", "vista explodida"},
      {"z", "z-buffer ligado / desligado"},
      {"clique", "mostra a história da parte (no vazio, fecha)"},
      {"h", "esconde esta ajuda"},
      {"Esc", "sai"},
   };
   const int n = sizeof(teclas) / sizeof(teclas[0]);
   comecar2D(largura, altura);
   if (!visivel) {
      glColor3f(1, 1, 1);
      hudTexto(MARGEM, MARGEM + 12, "h: ajuda");
   } else {
      const int TITULO = 24;
      caixa(MARGEM, MARGEM, 400, MARGEM * 2 + TITULO + n * LINHA);
      glColor3f(1, 1, 1);
      textoFonte(MARGEM * 2, MARGEM + 22, utf8ParaLatin1("Como usar"), GLUT_BITMAP_HELVETICA_18);
      for (int i = 0; i < n; i++) {
         int y = MARGEM + TITULO + 12 + MARGEM / 2 + i * LINHA;
         glColor3f(1.0f, 0.85f, 0.35f);   // a fonte e proporcional: tecla e descricao em colunas fixas
         hudTexto(MARGEM * 2, y, utf8ParaLatin1(teclas[i][0]));
         glColor3f(1, 1, 1);
         hudTexto(MARGEM * 2 + 80, y, utf8ParaLatin1(teclas[i][1]));
      }
   }
   terminar2D();
}
