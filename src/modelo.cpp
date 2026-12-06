/*
 * modelo.cpp - leitura do .obj com o tinyobjloader e montagem das display lists
 * (como o list.c do redbook: o modelo tem ~600 mil triangulos e nao muda, entao
 * compila uma vez e o glCallList so manda a lista pronta para a placa).
 */
#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <map>
#include <chrono>
#include "modelo.h"
#include "oclusao.h"
#include "textura.h"

static bool comOclusao = true;
// quanto a oclusao escurece: cor = 1 - FORCA * (parte do ceu escondida). Com 1 os cantos ficariam
// pretos; a foto ja tem um pouco de sombra propria
static const float FORCA_OCLUSAO = 0.6f;

struct ObjLido {
   tinyobj::attrib_t attrib;
   std::vector<tinyobj::shape_t> shapes;
   std::vector<tinyobj::material_t> materiais;
};

// pasta do arquivo, para achar o .mtl e as texturas ao lado dele
static std::string pastaDe(const std::string &caminho)
{
   size_t barra = caminho.find_last_of('/');
   return barra == std::string::npos ? "" : caminho.substr(0, barra + 1);
}

static bool ler(const char *caminhoObj, ObjLido &obj, std::vector<Parte> &partes, std::string &erro)
{
   erro.clear();
   std::string pasta = pastaDe(caminhoObj);
   if (!tinyobj::LoadObj(&obj.attrib, &obj.shapes, &obj.materiais, &erro, caminhoObj, pasta.c_str())) {
      if (erro.empty()) erro = std::string("nao abriu ") + caminhoObj;
      return false;
   }
   erro.clear();   // o tinyobj tambem poe avisos aqui mesmo quando da certo
   partes.clear();
   for (const auto &s : obj.shapes) {
      Vec3 mn{FLT_MAX, FLT_MAX, FLT_MAX}, mx{-FLT_MAX, -FLT_MAX, -FLT_MAX};
      for (const auto &ix : s.mesh.indices) {
         const float *v = &obj.attrib.vertices[3 * ix.vertex_index];
         mn = Vec3{std::min(mn.x, v[0]), std::min(mn.y, v[1]), std::min(mn.z, v[2])};
         mx = Vec3{std::max(mx.x, v[0]), std::max(mx.y, v[1]), std::max(mx.z, v[2])};
      }
      int mat = s.mesh.material_ids.empty() ? -1 : s.mesh.material_ids[0];
      bool vidro = mat >= 0 && obj.materiais[mat].dissolve < 1.0f;
      float alfa = mat >= 0 ? obj.materiais[mat].dissolve : 1.0f;
      partes.push_back(Parte{s.name, 0, (mn + mx) * 0.5f, vidro, 0, (int)s.mesh.indices.size() / 3, alfa, mn.y, {}});
      if (vidro)
         for (const auto &ix : s.mesh.indices) {
            const float *v = &obj.attrib.vertices[3 * ix.vertex_index];
            partes.back().vertices.push_back(Vec3{v[0], v[1], v[2]});
         }
   }
   return true;
}

bool lerPartes(const char *caminhoObj, std::vector<Parte> &partes, std::string &erro)
{
   ObjLido obj;
   return ler(caminhoObj, obj, partes, erro);
}

bool carregarModelo(const char *caminhoObj, std::vector<Parte> &partes)
{
   ObjLido obj;
   std::string erro;
   if (!ler(caminhoObj, obj, partes, erro)) {
      fprintf(stderr, "modelo: %s\n", erro.c_str());
      return false;
   }
   std::string pasta = pastaDe(caminhoObj);
   std::map<std::string, GLuint> texturas;   // a mesma imagem e usada por varios materiais
   const tinyobj::attrib_t &a = obj.attrib;

   // oclusao de ambiente: grade de voxels de 0,5 m com o modelo todo, depois 16 raios de ate 5 m
   // por canto de triangulo. Faces com mais de 2000 m2 (o chao de 2 km) nao entram na grade
   auto inicio = std::chrono::steady_clock::now();
   std::vector<int> todos;
   for (const auto &s : obj.shapes)
      for (const auto &ix : s.mesh.indices) todos.push_back(ix.vertex_index);
   Grade grade = montarGrade(a.vertices, todos, 0.5f, 2000.0f);
   std::vector<std::vector<float>> claridade(obj.shapes.size());
   for (size_t k = 0; k < obj.shapes.size(); k++) {
      const tinyobj::mesh_t &m = obj.shapes[k].mesh;
      for (size_t i = 0; i < m.indices.size(); i++) {
         const tinyobj::index_t &ix = m.indices[i];
         const float *v = &a.vertices[3 * ix.vertex_index];
         Vec3 n{0, 1, 0};
         if (ix.normal_index >= 0) {
            const float *q = &a.normals[3 * ix.normal_index];
            n = Vec3{q[0], q[1], q[2]};
         }
         // o piso nivelado pelo conversor (Cour Napoleon) tem 2 a 4 camadas de triangulos no mesmo
         // plano. Com a mesma textura nao se via; com claridades diferentes (cada camada tem outros
         // vertices) elas brigam no z-buffer e aparecem listras. Triangulo exatamente horizontal
         // e remendo do conversor: fica sem oclusao
         const tinyobj::index_t *tri = &m.indices[i - i % 3];
         float y0 = a.vertices[3 * tri[0].vertex_index + 1], y1 = a.vertices[3 * tri[1].vertex_index + 1],
               y2 = a.vertices[3 * tri[2].vertex_index + 1];
         bool remendo = std::fabs(y0 - y1) < 1e-3f && std::fabs(y0 - y2) < 1e-3f;
         float ao = remendo ? 1.0f : oclusao(grade, Vec3{v[0], v[1], v[2]}, n, 5.0f);
         claridade[k].push_back(1 - FORCA_OCLUSAO * (1 - ao));
      }
   }
   double segundos = std::chrono::duration<double>(std::chrono::steady_clock::now() - inicio).count();
   printf("oclusao: grade %d x %d x %d, calculada em %.1f s\n", grade.nx, grade.ny, grade.nz, segundos);

   for (size_t k = 0; k < obj.shapes.size(); k++) {
      const tinyobj::mesh_t &m = obj.shapes[k].mesh;
      int mat = m.material_ids.empty() ? -1 : m.material_ids[0];
      if (mat >= 0 && !obj.materiais[mat].diffuse_texname.empty()) {
         const std::string &nome = obj.materiais[mat].diffuse_texname;
         if (!texturas.count(nome)) texturas[nome] = carregarTextura((pasta + nome).c_str());
         partes[k].textura = texturas[nome];
      }
      // duas listas: a de desenho com a oclusao como cor de cada vertice (o vidro fica sem, para
      // manter o alfa do glColor4f) e a "forma", sem cor nenhuma
      for (int forma = 0; forma < 2; forma++) {
         GLuint lista = glGenLists(1);
         glNewList(lista, GL_COMPILE);
         glBegin(GL_TRIANGLES);
         for (size_t i = 0; i < m.indices.size(); i++) {
            const tinyobj::index_t &ix = m.indices[i];
            if (!forma && !partes[k].vidro) glColor3f(claridade[k][i], claridade[k][i], claridade[k][i]);
            if (ix.normal_index >= 0) glNormal3fv(&a.normals[3 * ix.normal_index]);
            if (ix.texcoord_index >= 0) glTexCoord2fv(&a.texcoords[2 * ix.texcoord_index]);
            glVertex3fv(&a.vertices[3 * ix.vertex_index]);
         }
         glEnd();
         glEndList();
         (forma ? partes[k].listaForma : partes[k].lista) = lista;
      }
   }
   int total = 0;
   for (const Parte &p : partes) total += p.triangulos;
   printf("modelo: %zu partes, %d triangulos (%s)\n", partes.size(), total, caminhoObj);
   return true;
}

void desenharParte(const Parte &p)
{
   bool comTextura = p.textura && texturasLigadas();   // tecla t (Frente 2)
   if (comTextura) {
      glEnable(GL_TEXTURE_2D);
      glBindTexture(GL_TEXTURE_2D, p.textura);
   }
   // a cor vem da textura; GL_MODULATE mantem a luz. O alfa so faz efeito com o blending
   // ligado (o main liga para as partes de vidro, desenhadas por ultimo)
   glColor4f(1, 1, 1, p.alfa);
   if (p.vidro) {
      // vidro brilha: reflexo especular diferente em cada face (com textura, o brilho so aparece
      // somado depois dela por causa do GL_SEPARATE_SPECULAR_COLOR)
      const GLfloat brilho[] = {0.9f, 0.9f, 0.9f, 1.0f};
      glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, brilho);
      glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 30.0f);
      glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR);
   }
   glCallList(comOclusao ? p.lista : p.listaForma);
   if (p.vidro) {
      const GLfloat nada[] = {0, 0, 0, 1};
      glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, nada);
      glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SINGLE_COLOR);
   }
   if (comTextura) glDisable(GL_TEXTURE_2D);
}

bool modeloTecla(unsigned char k)
{
   if (k != 'o') return false;
   comOclusao = !comOclusao;
   printf("oclusao de ambiente: %s\n", comOclusao ? "ligada" : "desligada");
   return true;
}

Vec3 centroModelo(const std::vector<Parte> &partes)
{
   Vec3 soma{0, 0, 0};
   int n = 0;
   for (const Parte &p : partes)
      if (p.nome != "entorno") { soma = soma + p.centro; n++; }
   return n ? soma * (1.0f / n) : soma;
}
