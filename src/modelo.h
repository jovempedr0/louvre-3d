/*
 * modelo.h - Carrega o OBJ do Louvre em partes com listas para desenho, picking e sombras.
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
   GLuint lista;       // display list (0 antes de carregarModelo), com a oclusao de ambiente na cor
                       // de cada vertice (oclusao.cpp)
   Vec3 centro;        // centro da caixa envolvente
   bool vidro;         // material com d < 1 no .mtl
   GLuint textura;     // textura do map_Kd (0 = sem textura)
   int triangulos;
   float alfa;         // d do .mtl: 1 = opaco; o vidro da piramide e 0.55 (Frente 3: blending)
   float base;         // menor y da parte: o chao em que ela se apoia (plano da sombra)
   std::vector<Vec3> vertices;   // so nas partes de vidro: 3 por triangulo (estrutura da piramide)
   GLuint listaForma;  // a mesma geometria sem glColor: para o picking e a sombra pintarem com a cor deles,
                       // e para a tecla o (oclusao desligada)
};

/// Lê os metadados das partes sem contexto OpenGL. Em caso de falha, preenche erro e retorna false.
bool lerPartes(const char *caminhoObj, std::vector<Parte> &partes, std::string &erro);

/// Carrega o OBJ e prepara texturas e listas de desenho no contexto OpenGL ativo.
/// Retorna false e registra o erro se falhar ao ler o OBJ.
bool carregarModelo(const char *caminhoObj, std::vector<Parte> &partes);

/// Desenha a parte com os estados atuais de textura e oclusão. O chamador controla a transparência.
void desenharParte(const Parte &p);

/// Alterna a oclusão de ambiente com a tecla o e retorna true quando a consome.
bool modeloTecla(unsigned char k);

/// Retorna a média dos centros, excluindo o entorno, ou a origem se não houver partes elegíveis.
Vec3 centroModelo(const std::vector<Parte> &partes);

#endif
