/*
 * textura.h - carregar imagem em textura OpenGL (pratica 05).
 * A Frente 2 completa este modulo (chao xadrez, tecla t).
 */
#ifndef TEXTURA_H
#define TEXTURA_H

#include "glut_compat.h"

// 0 se a imagem nao abrir (imprime o caminho); com mipmap e GL_REPEAT
GLuint carregarTextura(const char *caminho);

#endif
