/*
 * piramide.h - estrutura de aco da piramide em geometria 3D de verdade (pratica 01: primitivas;
 * pratica 03: transformacoes). A foto do modelo so pinta os losangos no vidro; aqui cada barra
 * vira uma caixa fina, com volume, luz e sombra propria.
 */
#ifndef PIRAMIDE_H
#define PIRAMIDE_H

#include <vector>
#include "glut_compat.h"
#include "vec3.h"

struct Barra {
   Vec3 a, b;   // pontas
   Vec3 n;      // normal da face da piramide (para fora): orienta a caixa
};

/// Gera as arestas e duas famílias de barras internas por face triangular.
/// @param vertices Três vértices por face. O mais alto de cada trio é o ápice.
/// @param divisoes Número de segmentos de cada aresta inclinada, com divisoes - 1 barras por família.
std::vector<Barra> barrasPiramide(const std::vector<Vec3> &vertices, int divisoes);

/// Compila as barras em uma display list no contexto OpenGL ativo.
/// Cada barra tem seção quadrada de lado espessura e fica encostada na face externa do vidro.
GLuint listaBarras(const std::vector<Barra> &barras, float espessura);

#endif
