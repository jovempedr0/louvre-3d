/*
 * cena.h - elementos fixos da cena: o chao (pratica 01: primitivas basicas;
 * pratica 05: textura xadrez procedural com GL_REPEAT e mipmap).
 */
#ifndef CENA_H
#define CENA_H

/// Cria a textura do chão com o contexto OpenGL já ativo.
void cenaInit();

/// Desenha o piso de 60 m de lado, centrado na origem, da cena provisória.
void desenharChao();

/// Desenha o plano de 2 km de lado abaixo do Sena para preencher o entorno do modelo real.
void desenharChaoGrande();

#endif
