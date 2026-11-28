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

void cameraInit(Vec3 centro);                 // centro = ponto para onde as cameras olham
void cameraModo(ModoCamera m);
ModoCamera cameraModoAtual();
void cameraProjecao(int largura, int altura); // perspectiva, ou glOrtho em DE_CIMA
void cameraAplicar();                         // gluLookAt; chamar logo apos glLoadIdentity
bool cameraTecla(unsigned char k);            // true se a tecla era da camera
void cameraArrastar(int dx, int dy);          // mouse arrastado com o botao esquerdo
void cameraAtualizar(float dt);               // dt em segundos; anda a visita
void cameraDesenharExtras();                  // em DE_CIMA: caminho da visita e onde a camera esta

// partes sem OpenGL (testadas em tests/testes.cpp)
std::vector<Vec3> caminhoVisita(Vec3 centro);                    // 7 pontos de controle em volta do centro
float avancarVisita(float t, float voltasPorSegundo, float dt);  // novo t em [0,1); dt limitado a 0.1 s

#endif
