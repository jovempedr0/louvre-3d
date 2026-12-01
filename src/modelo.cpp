/*
 * modelo.cpp - leitura do .obj com o tinyobjloader e montagem das display lists
 * (como o list.c do redbook: o modelo tem ~600 mil triangulos e nao muda, entao
 * compila uma vez e o glCallList so manda a lista pronta para a placa).
 */
#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"
#include <cfloat>
#include <cstdio>
#include <map>
#include "modelo.h"
#include "textura.h"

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
      partes.push_back(Parte{s.name, 0, (mn + mx) * 0.5f, vidro, 0, (int)s.mesh.indices.size() / 3, alfa});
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
   for (size_t k = 0; k < obj.shapes.size(); k++) {
      const tinyobj::mesh_t &m = obj.shapes[k].mesh;
      int mat = m.material_ids.empty() ? -1 : m.material_ids[0];
      if (mat >= 0 && !obj.materiais[mat].diffuse_texname.empty()) {
         const std::string &nome = obj.materiais[mat].diffuse_texname;
         if (!texturas.count(nome)) texturas[nome] = carregarTextura((pasta + nome).c_str());
         partes[k].textura = texturas[nome];
      }
      partes[k].lista = glGenLists(1);
      glNewList(partes[k].lista, GL_COMPILE);
      glBegin(GL_TRIANGLES);
      for (const auto &ix : m.indices) {
         if (ix.normal_index >= 0) glNormal3fv(&a.normals[3 * ix.normal_index]);
         if (ix.texcoord_index >= 0) glTexCoord2fv(&a.texcoords[2 * ix.texcoord_index]);
         glVertex3fv(&a.vertices[3 * ix.vertex_index]);
      }
      glEnd();
      glEndList();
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
   glCallList(p.lista);
   if (p.vidro) {
      const GLfloat nada[] = {0, 0, 0, 1};
      glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, nada);
      glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SINGLE_COLOR);
   }
   if (comTextura) glDisable(GL_TEXTURE_2D);
}

Vec3 centroModelo(const std::vector<Parte> &partes)
{
   Vec3 soma{0, 0, 0};
   int n = 0;
   for (const Parte &p : partes)
      if (p.nome != "entorno") { soma = soma + p.centro; n++; }
   return n ? soma * (1.0f / n) : soma;
}
