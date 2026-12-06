/*
 * picking.h - Frente 3: descobrir qual parte do Louvre esta embaixo do mouse.
 * Picking por cor: no clique a cena e desenhada no back buffer (sem mostrar) com cada parte
 * numa cor unica, sem luz nem textura; a cor do pixel embaixo do mouse diz o id da parte.
 */
#ifndef PICKING_H
#define PICKING_H

/// Codifica IDs de 0 a 510 em RGB com três bits por canal e reserva o preto para o fundo.
/// O valor de cada canal fica no centro da faixa para tolerar arredondamento.
void corDoId(int id, unsigned char rgb[3]);

/// Decodifica a cor como ID da parte e retorna -1 para o fundo preto.
int idDaCor(const unsigned char rgb[3]);

/// Converte pontos da janela em pixels do framebuffer e inverte o eixo y.
/// @param escala Número de pixels do framebuffer por ponto da janela.
void paraFramebuffer(int mx, int my, float escala, int alturaFb, int &fx, int &fy);

/// Retorna a razão entre as larguras do viewport e da janela, ou 1 se a janela estiver sem largura.
float escalaFramebuffer();

/// Decodifica o pixel sob o mouse na passada de picking do back buffer. -1 indica fundo.
int pickNoPixel(int mx, int my);

/// Considera clique um deslocamento de até três pontos da janela em cada eixo.
bool ehClique(int x0, int y0, int x1, int y1);

#endif
