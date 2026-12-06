/*
 * textura.cpp - loadTexture() da pratica 05, devolvendo o id da textura, o xadrez
 * procedural do chao e a tecla que liga/desliga as texturas.
 */
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include "textura.h"

// Alguns cabeçalhos do OpenGL 2.1 omitem as constantes da extensão anisotrópica.
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

// filtro anisotropico na textura ligada: o mipmap sozinho borra o chao e as fachadas vistas
// de lado (ele encolhe a imagem igual nas duas direcoes); sem a extensao, nao faz nada
static void anisotropico()
{
   const char *ext = (const char *)glGetString(GL_EXTENSIONS);
   if (!ext || !strstr(ext, "GL_EXT_texture_filter_anisotropic")) return;
   GLfloat maximo = 1;
   glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maximo);
   glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maximo < 16 ? maximo : 16);
}

GLuint carregarTextura(const char *caminho)
{
   int w, h, canais;
   stbi_set_flip_vertically_on_load(1);   // a imagem comeca no topo, o OpenGL embaixo
   unsigned char *dados = stbi_load(caminho, &w, &h, &canais, 3);
   if (!dados) {
      fprintf(stderr, "textura: nao abriu %s\n", caminho);
      return 0;
   }
   GLuint id;
   glGenTextures(1, &id);
   glBindTexture(GL_TEXTURE_2D, id);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
   anisotropico();
   glPixelStorei(GL_UNPACK_ALIGNMENT, 1);   // linhas RGB nao sao multiplas de 4 bytes
   gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB, GL_UNSIGNED_BYTE, dados);
   stbi_image_free(dados);
   return id;
}

static bool ligadas = true;

bool texturasLigadas() { return ligadas; }

bool texturaTecla(unsigned char k)
{
   if (k != 't') return false;
   ligadas = !ligadas;
   printf("texturas: %s\n", ligadas ? "ligadas" : "desligadas");
   return true;
}

void imagemXadrez(int tamanho, int bit, unsigned char *rgb)
{
   // mesmo teste de bits do checker.c: (i & bit) troca de 0 para nao-zero a cada "bit" linhas,
   // e o ou-exclusivo com a coluna faz as casas alternarem
   const unsigned char claro[3] = {196, 186, 166}, escuro[3] = {150, 142, 128};   // pedra bege e cinza
   for (int i = 0; i < tamanho; i++)
      for (int j = 0; j < tamanho; j++) {
         bool casa = ((i & bit) == 0) ^ ((j & bit) == 0);
         const unsigned char *c = casa ? claro : escuro;
         unsigned char *p = &rgb[(i * tamanho + j) * 3];
         p[0] = c[0]; p[1] = c[1]; p[2] = c[2];
      }
}

GLuint texturaXadrez(int tamanho, int bit)
{
   std::vector<unsigned char> img(tamanho * tamanho * 3);
   imagemXadrez(tamanho, bit, img.data());
   GLuint id;
   glGenTextures(1, &id);
   glBindTexture(GL_TEXTURE_2D, id);
   // GL_REPEAT repete o padrão quando as coordenadas do chão passam de 1 em qualquer eixo.
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
   // mipmap: ao longe varias casas caem no mesmo pixel; sem ele o chao vira um chuvisco (moire)
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
   anisotropico();
   glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
   gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, tamanho, tamanho, GL_RGB, GL_UNSIGNED_BYTE, img.data());
   return id;
}
