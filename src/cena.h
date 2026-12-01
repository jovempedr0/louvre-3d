/*
 * cena.h - elementos fixos da cena: o chao (pratica 01: primitivas basicas;
 * pratica 05: textura xadrez procedural com GL_REPEAT e mipmap).
 */
#ifndef CENA_H
#define CENA_H

void cenaInit();         // cria a textura do chao (precisa da janela aberta)
void desenharChao();     // quadrado 60x60 em y = 0, centrado na origem (cena provisoria)
void desenharChaoGrande();   // 2 km x 2 km abaixo do modelo real: preenche o horizonte

#endif
