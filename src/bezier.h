/*
 * bezier.h - caminho fechado feito de N curvas de Bezier cubicas (pratica 06).
 * pontos.size() == 3N+1; a curva k usa os pontos 3k..3k+3 e o ultimo ponto repete o primeiro.
 */
#ifndef BEZIER_H
#define BEZIER_H

#include <vector>
#include "vec3.h"

/// Avalia a posição em um caminho com pelo menos uma cúbica (3N + 1 pontos).
/// A parte fracionária de t determina a posição ao longo da volta.
Vec3 pontoCaminho(const std::vector<Vec3>& pontos, float t);

/// Desenha as cúbicas com glMap1f e exibe os pontos e o polígono de controle.
void desenharCaminho(const std::vector<Vec3>& pontos);

#endif
