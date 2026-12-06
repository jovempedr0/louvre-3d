/*
 * textura.h - Frente 2: texturas (pratica 05).
 *   imagem do .mtl (stb_image), chao xadrez procedural e tecla t (liga/desliga texturas).
 */
#ifndef TEXTURA_H
#define TEXTURA_H

#include "glut_compat.h"

/// Carrega uma imagem em uma textura com mipmaps e GL_REPEAT no contexto OpenGL ativo.
/// Retorna 0 e informa o caminho no terminal se a imagem não abrir.
GLuint carregarTextura(const char *caminho);

/// Cria uma textura xadrez de tamanho × tamanho pixels, com casas de bit pixels.
GLuint texturaXadrez(int tamanho, int bit);

/// Preenche o xadrez em RGB sem usar OpenGL.
/// @param bit Lado da casa em pixels, uma potência de dois.
/// @param[out] rgb Buffer com espaço para 3 * tamanho * tamanho bytes.
void imagemXadrez(int tamanho, int bit, unsigned char *rgb);

/// Alterna as texturas com a tecla t e retorna true quando a consome.
bool texturaTecla(unsigned char k);

/// Indica se as texturas do chão e do modelo estão habilitadas.
bool texturasLigadas();

#endif
