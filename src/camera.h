/*
 * camera.h - Frente 1: as quatro cameras (pratica 02) e a visita guiada em Bezier (pratica 06).
 *   1 orbital (arrastar gira, +/- zoom)    2 de cima, ortografica (+/- zoom)
 *   3 livre (w a s d anda, q e sobe/desce, arrastar olha)
 *   4 visita guiada (espaco pausa, +/- velocidade)
 */
#ifndef CAMERA_H
#define CAMERA_H

#include <vector>
#include "vec3.h"

enum ModoCamera { ORBITAL = 1, DE_CIMA = 2, LIVRE = 3, VISITA = 4 };

/// Define a referência da câmera orbital e posiciona a câmera livre e o trajeto da visita.
void cameraInit(Vec3 centro);

/// Seleciona o modo e recalcula a projeção com as últimas dimensões da janela.
void cameraModo(ModoCamera m);

/// Retorna o modo ativo.
ModoCamera cameraModoAtual();

/// Configura a projeção ortográfica em DE_CIMA e a perspectiva nos demais modos.
void cameraProjecao(int largura, int altura);

/// Aplica a vista à matriz GL_MODELVIEW, que deve estar na identidade.
void cameraAplicar();

/// Processa os atalhos da câmera e retorna true quando consome a tecla.
bool cameraTecla(unsigned char k);

/// Usa o deslocamento do mouse para girar a câmera orbital ou orientar a câmera livre.
void cameraArrastar(int dx, int dy);

/// Avança a visita se estiver em andamento, em qualquer modo. dt é dado em segundos.
void cameraAtualizar(float dt);

/// Na vista de cima, desenha o trajeto e marca a posição atual da visita.
void cameraDesenharExtras();

/// Retorna os sete pontos de controle das duas cúbicas que contornam a praça.
std::vector<Vec3> caminhoVisita(Vec3 centro);

/// Avança a posição em [0, 1) e limita dt a 0,1 s para evitar saltos após uma pausa na janela.
float avancarVisita(float t, float voltasPorSegundo, float dt);

#endif
