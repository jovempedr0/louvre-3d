/*
 * textura.h - Frente 2: texturas (pratica 05).
 *   imagem do .mtl (stb_image), chao xadrez procedural e tecla t (liga/desliga texturas).
 */
#ifndef TEXTURA_H
#define TEXTURA_H

#include "glut_compat.h"

// 0 se a imagem nao abrir (imprime o caminho); com mipmap e GL_REPEAT
GLuint carregarTextura(const char *caminho);
// xadrez em dois tons de pedra, como o makeCheckImage do checker.c: a cor troca a cada "bit" pixels
GLuint texturaXadrez(int tamanho, int bit);
void imagemXadrez(int tamanho, int bit, unsigned char *rgb);   // so a imagem (sem OpenGL), RGB

bool texturaTecla(unsigned char k);   // t: liga/desliga as texturas; true se a tecla era dela
bool texturasLigadas();

#endif
