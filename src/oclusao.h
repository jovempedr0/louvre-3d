/*
 * oclusao.h - oclusao de ambiente (ambient occlusion) calculada uma vez, na carga do modelo.
 * Quanto do ceu cada vertice enxerga: num canto, embaixo de uma arcada ou no pe de uma parede,
 * boa parte dos raios bate em alguma coisa e o vertice fica mais escuro. O resultado vira a cor
 * do vertice (glColor) na display list e multiplica a textura (GL_MODULATE): o relevo da malha
 * aparece mesmo com a foto, que sozinha deixa tudo com cara de chapado.
 *
 * Os raios andam numa grade de voxels (cubos de "lado" metros) marcada com a superficie do
 * modelo: testar contra 577 mil triangulos para cada raio seria lento demais.
 */
#ifndef OCLUSAO_H
#define OCLUSAO_H

#include <vector>
#include "vec3.h"

struct Grade {
   Vec3 min;
   float lado;
   int nx, ny, nz;
   std::vector<bool> cheio;   // nx * ny * nz, 1 bit por voxel
   /// Retorna a ocupação do voxel que contém p. Pontos fora da grade são livres.
   bool ocupado(Vec3 p) const;
};

/// Amostra a superfície em voxels de lado metros, ignorando triângulos com área acima de areaMax.
/// @param vertices Coordenadas em trios x, y, z.
/// @param indices Índices de vértices, três por triângulo.
Grade montarGrade(const std::vector<float> &vertices, const std::vector<int> &indices, float lado, float areaMax);

/// Estima a fração de raios livres ao redor da normal n, com alcance em metros.
/// Retorna 1 para céu aberto, grade vazia ou normal nula.
float oclusao(const Grade &g, Vec3 p, Vec3 n, float alcance);

#endif
