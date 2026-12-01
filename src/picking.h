/*
 * picking.h - Frente 3: descobrir qual parte do Louvre esta embaixo do mouse.
 * Picking por cor: no clique a cena e desenhada no back buffer (sem mostrar) com cada parte
 * numa cor unica, sem luz nem textura; a cor do pixel embaixo do mouse diz o id da parte.
 */
#ifndef PICKING_H
#define PICKING_H

// 3 bits por canal guardam id+1 (o preto fica livre para o fundo): ids de 0 a 510.
// O canal vale bits*32 + 16, o meio da faixa: tolera buffer de cor com menos de 8 bits
void corDoId(int id, unsigned char rgb[3]);
int idDaCor(const unsigned char rgb[3]);   // preto (fundo) -> -1

// coordenada do mouse (pontos da janela, y para baixo) -> pixel do framebuffer (y para cima).
// No Retina o framebuffer tem 2 pixels por ponto: escala = 2
void paraFramebuffer(int mx, int my, float escala, int alturaFb, int &fx, int &fy);
float escalaFramebuffer();      // largura do viewport / largura da janela
int pickNoPixel(int mx, int my);   // le o pixel do back buffer embaixo do mouse; -1 = nada

// se o mouse andou no maximo 3 px entre apertar e soltar foi clique (picking); senao, arrasto
bool ehClique(int x0, int y0, int x1, int y1);

#endif
