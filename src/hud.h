/*
 * hud.h - Frente 3: texto 2D por cima da cena (painel da parte selecionada e ajuda das teclas).
 * Desenhado numa projecao ortografica do tamanho da janela, com origem no canto superior esquerdo.
 */
#ifndef HUD_H
#define HUD_H

#include <string>
#include "textos.h"

void hudTexto(int x, int y, const std::string &s);                // Helvetica 12; s em Latin-1
void hudPainel(const InfoParte &info, int largura, int altura);    // caixa semitransparente a direita, 360 px
void hudAjuda(bool visivel, int largura, int altura);              // mapa de teclas (ou so a dica "h")

#endif
