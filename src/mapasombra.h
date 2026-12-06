/*
 * mapasombra.h - sombra por mapa de profundidade (shadow mapping), no pipeline fixo do OpenGL 2.1
 * com as extensoes EXT_framebuffer_object e ARB_shadow (pratica 04: iluminacao; pratica 02: a
 * camera do sol e uma visualizacao ortografica, como a vista de cima).
 *
 * 1. a cena e desenhada do ponto de vista do sol so com profundidade, numa textura de 4096 x 4096
 *    (o "mapa"): cada texel guarda a distancia ate a primeira superficie que o sol enxerga;
 * 2. na passada normal, o texgen (GL_EYE_LINEAR) da a cada pixel a posicao dele no mapa e o
 *    ARB_shadow compara: se ele esta mais longe do sol que o texel, algo o tapa -> sombra;
 * 3. a cena e desenhada de novo por cima, multiplicando a cor do que ja esta na tela (blending)
 *    por 1 onde ha sol e por "escuro" onde ha sombra.
 * Diferente da sombra planar, ela cai em qualquer superficie: fachadas, telhados e o chao.
 */
#ifndef MAPASOMBRA_H
#define MAPASOMBRA_H

#include "vec3.h"

/// Grava em m a matriz por colunas que leva o volume da câmera do sol ao intervalo [0, 1].
/// A câmera ortográfica cobre um quadrado de lado 2 * raio em torno de centro.
void matrizMapa(Vec3 sol, Vec3 centro, float raio, float m[16]);

/// Cria a textura de profundidade e o FBO. Retorna false se o mapa estiver indisponível.
bool mapaIniciar();

/// Prepara a câmera do sol e o FBO para o chamador desenhar os objetos que projetam sombra.
void mapaComecar(Vec3 sol, Vec3 centro, float raio);

/// Encerra a passada de profundidade e restaura as matrizes e o viewport da janela.
void mapaTerminar();

/// Com a GL_MODELVIEW da câmera, prepara o redesenho da geometria que recebe sombra.
/// @param escuro Fator pelo qual a cor existente é multiplicada na sombra plena.
void mapaAplicarComecar(float escuro);

/// Encerra a aplicação do mapa e restaura o estado do OpenGL salvo no início da passada.
void mapaAplicarTerminar();

#endif
