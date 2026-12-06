/*
 * luz.h - Frente 2: iluminacao e sombreamento (pratica 04).
 *   sol direcional que gira com a hora (dia -> noite), cor do ceu acompanhando,
 *   dois holofotes (spot) apontados para a piramide a noite, FLAT x SMOOTH,
 *   ceu em degrade e neblina (glFog) que esconde a cidade ao longe e o horizonte.
 * Teclas: n ciclo automatico, [ ] hora -1/+1, f FLAT/SMOOTH, l holofotes (auto/ligados/desligados)
 */
#ifndef LUZ_H
#define LUZ_H

#include "vec3.h"

// partes sem OpenGL (testadas em tests/testes.cpp); hora em [0,24)
Vec3 direcaoSol(float hora);   // unitaria, aponta para o sol; y > 0 entre 6h e 18h, maximo ao meio-dia
Vec3 corCeu(float hora);       // cor do horizonte: azul claro de dia, laranja no nascer/por do sol, azul-escuro a noite
Vec3 corCeuTopo(float hora);   // cor do alto do ceu: sempre mais escura que a do horizonte
// ambiente e difusa do sol (0 a 1). De dia ambiente + difusa = 1: a foto do modelo ja tem luz
void intensidadesLuz(float hora, float &ambiente, float &difusa);
void distanciasNeblina(float &inicio, float &fim);   // em metros da camera (GL_LINEAR)
bool ehNoite(float hora);      // hora < 6 || hora >= 18
// sombra planar (pratica 04): matriz 4x4 na ordem do glMultMatrixf (por coluna) que leva cada
// ponto ao plano y = altura, andando na direcao da luz. sol = direcao para o sol, com y > 0
void matrizSombra(Vec3 sol, float altura, float m[16]);

void luzInit();
void luzDesenharFundo(int largura, int altura);   // degrade do ceu; chamar logo depois do glClear
void luzAplicar();               // chamar logo depois de cameraAplicar(): a luz fica presa ao mundo
void luzDesenharCeu();           // sol (de dia) ou lua (a noite) como esfera no ceu: mostra FLAT x SMOOTH
bool luzTecla(unsigned char k);  // true se a tecla era da luz
void luzAtualizar(float dt);     // dt em segundos; no ciclo automatico 24 h passam em 60 s
float luzHora();

#endif
