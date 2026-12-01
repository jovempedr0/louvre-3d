/*
 * modelo.h - Frente 3: carrega o .obj do Louvre separado em partes (uma display list por parte).
 * O .obj vem de tools/gltf_para_obj.py; cada "o nome" do arquivo vira uma Parte.
 */
#ifndef MODELO_H
#define MODELO_H

#include <string>
#include <vector>
#include "glut_compat.h"
#include "vec3.h"

struct Parte {
   std::string nome;   // nome do objeto no .obj (ex.: "piramide"); "entorno" nao e clicavel
   GLuint lista;       // display list (0 antes de carregarModelo)
   Vec3 centro;        // centro da caixa envolvente
   bool vidro;         // material com d < 1 no .mtl
   GLuint textura;     // textura do map_Kd (0 = sem textura)
   int triangulos;
   float alfa;         // d do .mtl: 1 = opaco; o vidro da piramide e 0.55 (Frente 3: blending)
};

// so le o arquivo (sem OpenGL): nome, centro, vidro e triangulos de cada parte
bool lerPartes(const char *caminhoObj, std::vector<Parte> &partes, std::string &erro);
// le e monta as display lists e texturas; imprime o erro e devolve false se nao abrir
bool carregarModelo(const char *caminhoObj, std::vector<Parte> &partes);
void desenharParte(const Parte &p);
// media dos centros das partes, sem o "entorno"
Vec3 centroModelo(const std::vector<Parte> &partes);

#endif
