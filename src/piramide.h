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

// vertices = 3 por triangulo (as faces da piramide, vertice mais alto = apice). Em cada face:
// as arestas e duas familias de barras paralelas as arestas inclinadas, que se cruzam em losangos
// (como no projeto de I. M. Pei), com "divisoes" barras por familia
std::vector<Barra> barrasPiramide(const std::vector<Vec3> &vertices, int divisoes);
// display list com cada barra como caixa de lado "espessura", encostada por fora no vidro
GLuint listaBarras(const std::vector<Barra> &barras, float espessura);

#endif
