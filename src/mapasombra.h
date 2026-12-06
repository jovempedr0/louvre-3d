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

// parte sem OpenGL (testada): matriz (por coluna) que leva um ponto do mundo a (s, t, r) do mapa,
// todos em [0, 1]: s e t = onde ele cai na textura, r = distancia ate o sol. Camera ortografica
// olhando para "centro" na direcao -sol, cobrindo um quadrado de lado 2 * raio
void matrizMapa(Vec3 sol, Vec3 centro, float raio, float m[16]);

bool mapaIniciar();   // cria a textura e o FBO; false se a placa nao tiver as extensoes
// passada 1: liga o FBO e a camera do sol; quem chama desenha a geometria que faz sombra
void mapaComecar(Vec3 sol, Vec3 centro, float raio);
void mapaTerminar();   // volta para a janela (viewport e matrizes como estavam)
// passada 2: chamar com a modelview da camera (o texgen guarda o plano em coordenadas do mundo);
// quem chama desenha de novo o que recebe sombra
void mapaAplicarComecar(float escuro);
void mapaAplicarTerminar();

#endif
