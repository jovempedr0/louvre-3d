/*
 * vec3.h - vetor 3D simples usado por todos os modulos (posicoes, direcoes, cores).
 */
#ifndef VEC3_H
#define VEC3_H

#include <cmath>

struct Vec3 { float x, y, z; };

inline Vec3 operator+(Vec3 a, Vec3 b) { return Vec3{a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return Vec3{a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, float s) { return Vec3{a.x * s, a.y * s, a.z * s}; }

/// Retorna a norma euclidiana do vetor, nas mesmas unidades dos componentes.
inline float comprimento(Vec3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }

#endif
