/*
 * textos.cpp - leitura do arquivo de textos historicos e preparo do texto para a tela.
 */
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include "textos.h"

std::string utf8ParaLatin1(const std::string &s)
{
   // Latin-1 = os 256 primeiros pontos do Unicode. Em UTF-8 eles ocupam 1 byte (ASCII) ou
   // 2 bytes comecando por 0xC2/0xC3 (110000xx 10xxxxxx). Qualquer outro caractere vira '?'
   // Se o arquivo nao estiver em UTF-8 (ex.: salvo em Windows-1252), um byte solto vira '?' e
   // so ele e pulado: as letras seguintes nao sao engolidas
   std::string r;
   for (size_t i = 0; i < s.size(); i++) {
      unsigned char c = s[i];
      if (c < 0x80) { r += (char)c; continue; }
      // bytes de continuacao (10xxxxxx) que vem de fato depois do primeiro
      size_t cont = 0;
      while (i + 1 + cont < s.size() && ((unsigned char)s[i + 1 + cont] & 0xC0) == 0x80 && cont < 3) cont++;
      if ((c == 0xC2 || c == 0xC3) && cont >= 1) {
         r += (char)(((c & 0x03) << 6) | (s[i + 1] & 0x3F));
         i += 1;
      } else {
         r += '?';
         if (c >= 0xC0) i += cont;   // caractere UTF-8 fora do Latin-1: pula as continuacoes dele
      }
   }
   return r;
}

std::vector<std::string> quebrarLinhas(const std::string &s, int maxColunas)
{
   std::vector<std::string> linhas;
   std::istringstream palavras(s);
   std::string p, atual;
   while (palavras >> p) {
      if (!atual.empty() && (int)(atual.size() + 1 + p.size()) > maxColunas) {
         linhas.push_back(atual);
         atual.clear();
      }
      atual += (atual.empty() ? "" : " ") + p;
   }
   if (!atual.empty()) linhas.push_back(atual);
   return linhas;
}

// tira espacos das pontas: " piramide " no arquivo tem que achar a parte "piramide"
static std::string semEspacos(const std::string &s)
{
   size_t ini = s.find_first_not_of(" \t"), fim = s.find_last_not_of(" \t");
   return ini == std::string::npos ? "" : s.substr(ini, fim - ini + 1);
}

std::map<std::string, InfoParte> carregarTextos(const char *caminho)
{
   std::map<std::string, InfoParte> textos;
   std::ifstream arq(caminho);
   if (!arq) {
      fprintf(stderr, "textos: nao abriu %s (as partes ficam sem painel)\n", caminho);
      return textos;
   }
   std::string linha;
   while (std::getline(arq, linha)) {
      if (!linha.empty() && linha.back() == '\r') linha.pop_back();   // arquivo salvo no Windows
      if (linha.empty() || linha[0] == '#') continue;
      size_t a = linha.find('|'), b = a == std::string::npos ? a : linha.find('|', a + 1);
      if (b == std::string::npos) continue;   // linha sem nome|titulo|texto
      textos[semEspacos(linha.substr(0, a))] = InfoParte{utf8ParaLatin1(linha.substr(a + 1, b - a - 1)),
                                             utf8ParaLatin1(linha.substr(b + 1))};
   }
   return textos;
}

void conferirTextos(const std::vector<std::string> &nomesPartes, const std::map<std::string, InfoParte> &textos,
                    std::vector<std::string> &semTexto, std::vector<std::string> &semParte)
{
   semTexto.clear();
   semParte.clear();
   std::set<std::string> nomes(nomesPartes.begin(), nomesPartes.end());
   for (const std::string &n : nomes)
      if (n != "entorno" && !textos.count(n)) semTexto.push_back(n);
   for (const auto &t : textos)   // o map ja esta em ordem alfabetica
      if (!nomes.count(t.first)) semParte.push_back(t.first);
}
