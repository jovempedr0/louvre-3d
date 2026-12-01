/*
 * luz.h - Frente 2: iluminacao e sombreamento (pratica 04).
 *   sol direcional que gira com a hora (dia -> noite), cor do ceu acompanhando,
 *   dois holofotes (spot) apontados para a piramide a noite, FLAT x SMOOTH.
 * Teclas: n ciclo automatico, [ ] hora -1/+1, f FLAT/SMOOTH, l holofotes (auto/ligados/desligados)
 */
#ifndef LUZ_H
#define LUZ_H

#include "vec3.h"

// partes sem OpenGL (testadas em tests/testes.cpp); hora em [0,24)
Vec3 direcaoSol(float hora);   // unitaria, aponta para o sol; y > 0 entre 6h e 18h, maximo ao meio-dia
Vec3 corCeu(float hora);       // azul claro de dia, laranja no nascer/por do sol, azul-escuro a noite
bool ehNoite(float hora);      // hora < 6 || hora >= 18

void luzInit();
void luzAplicar();               // chamar logo depois de cameraAplicar(): a luz fica presa ao mundo
void luzDesenharCeu();           // sol (de dia) ou lua (a noite) como esfera no ceu: mostra FLAT x SMOOTH
bool luzTecla(unsigned char k);  // true se a tecla era da luz
void luzAtualizar(float dt);     // dt em segundos; no ciclo automatico 24 h passam em 60 s
float luzHora();

#endif
