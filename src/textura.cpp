/*
 * textura.cpp - loadTexture() da pratica 05, devolvendo o id da textura.
 */
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <cstdio>
#include "textura.h"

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
   glPixelStorei(GL_UNPACK_ALIGNMENT, 1);   // linhas RGB nao sao multiplas de 4 bytes
   gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB, GL_UNSIGNED_BYTE, dados);
   stbi_image_free(dados);
   return id;
}
