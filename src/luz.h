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

/// Retorna a direção unitária para o sol. A altura em y atinge o máximo ao meio-dia.
/// @param hora Hora simulada no intervalo [0, 24).
Vec3 direcaoSol(float hora);

/// Retorna a cor RGB do horizonte, usada também pela neblina.
Vec3 corCeu(float hora);

/// Retorna a cor RGB do topo do degradê para a hora simulada.
Vec3 corCeuTopo(float hora);

/// Calcula as intensidades ambiente e difusa a partir da altura do sol.
/// A soma chega a 1 com o sol alto para preservar as cores da fotogrametria.
void intensidadesLuz(float hora, float &ambiente, float &difusa);

/// Informa as profundidades em metros, no espaço da câmera, em que a neblina começa e satura.
void distanciasNeblina(float &inicio, float &fim);

/// Retorna true para horários antes das 6h ou a partir das 18h, quando os holofotes automáticos acendem.
bool ehNoite(float hora);

/// Grava em m a matriz 4×4, por coluna, que projeta a geometria no plano y = altura.
/// @param sol Direção para o sol, com componente y positiva.
void matrizSombra(Vec3 sol, float altura, float m[16]);

/// Configura a iluminação fixa e os dois holofotes com o contexto OpenGL ativo.
void luzInit();

/// Desenha o degradê do céu após a limpeza dos buffers, sem gravar profundidade.
void luzDesenharFundo(int largura, int altura);

/// Atualiza luzes, neblina e sombreamento após cameraAplicar(), com as luzes fixas no mundo.
void luzAplicar();

/// Desenha o sol ou a lua com poucas faces para evidenciar a diferença entre FLAT e SMOOTH.
void luzDesenharCeu();

/// Processa os atalhos da iluminação e retorna true quando consome a tecla.
bool luzTecla(unsigned char k);

/// Com o ciclo automático ativo, avança 24 horas simuladas a cada 60 segundos. dt está em segundos.
void luzAtualizar(float dt);

/// Retorna a hora simulada no intervalo [0, 24).
float luzHora();

#endif
