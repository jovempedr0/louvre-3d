/*
 * hud.h - Frente 3: texto 2D por cima da cena (painel da parte selecionada e ajuda das teclas).
 * Desenhado numa projecao ortografica do tamanho da janela, com origem no canto superior esquerdo.
 */
#ifndef HUD_H
#define HUD_H

#include <string>
#include "textos.h"

/// Desenha texto em Latin-1 com Helvetica 12. y é a linha de base do texto.
void hudTexto(int x, int y, const std::string &s);

/// Desenha o título e a descrição selecionados no painel translúcido à direita.
void hudPainel(const InfoParte &info, int largura, int altura);

/// Exibe o mapa de teclas ou apenas o atalho para reabrir a ajuda.
void hudAjuda(bool visivel, int largura, int altura);

#endif
