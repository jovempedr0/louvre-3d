/*
 * bezier.h - caminho fechado feito de N curvas de Bezier cubicas (pratica 06).
 * pontos.size() == 3N+1; a curva k usa os pontos 3k..3k+3 e o ultimo ponto repete o primeiro.
 */
#ifndef BEZIER_H
#define BEZIER_H

#include <vector>
#include "vec3.h"

// ponto do caminho em t; t em [0,1) percorre a volta inteira (valores fora disso dao a volta)
Vec3 pontoCaminho(const std::vector<Vec3>& pontos, float t);

// desenha o caminho com o evaluator glMap1f, os pontos de controle e o poligono de controle
void desenharCaminho(const std::vector<Vec3>& pontos);

#endif
