/*
 * explodida.h - Frente 3: vista explodida (pratica 03: transformacoes).
 * Cada parte se afasta do centro do modelo na direcao em que ja esta; no desenho isso vira
 * glPushMatrix(); glTranslatef(deslocamento); desenhar; glPopMatrix(). O picking usa o mesmo
 * deslocamento, senao o clique numa parte afastada escolheria o lugar antigo dela.
 */
#ifndef EXPLODIDA_H
#define EXPLODIDA_H

#include "vec3.h"

// quanto da distancia ao centro a parte anda. As alas ficam a 60-140 m do centro: com 0,6 elas
// se afastam 35-85 m, o suficiente para separar e sem sair do circulo de 300 m do modelo
const float FATOR_EXPLODIDA = 0.6f;
const float DURACAO_EXPLODIDA = 0.8f;   // segundos para abrir ou fechar

// k em [0,1] (0 = montado, 1 = aberto). So no plano do chao (y = 0): a parte nao afunda nem voa
inline Vec3 deslocamentoExplodida(Vec3 centroParte, Vec3 centroModelo, float k)
{
   Vec3 d = centroParte - centroModelo;
   d.y = 0;
   return d * (FATOR_EXPLODIDA * k);
}

// anda k na direcao de 1 (abrindo) ou de 0 (fechando); dt limitado a 0,1 s como na visita
inline float avancarExplodida(float k, bool abrindo, float dt)
{
   if (dt > 0.1f) dt = 0.1f;
   float passo = dt / DURACAO_EXPLODIDA;
   k += abrindo ? passo : -passo;
   return k < 0 ? 0 : (k > 1 ? 1 : k);
}

#endif
