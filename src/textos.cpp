/*
 * textos.cpp - leitura do arquivo de textos historicos e preparo do texto para a tela.
 */
#include <cstdio>
#include <fstream>
#include <sstream>
#include "textos.h"

std::string utf8ParaLatin1(const std::string &s)
{
   // Latin-1 = os 256 primeiros pontos do Unicode. Em UTF-8 eles ocupam 1 byte (ASCII) ou
   // 2 bytes comecando por 0xC2/0xC3 (110000xx 10xxxxxx). Qualquer outro caractere vira '?'
   std::string r;
   for (size_t i = 0; i < s.size(); i++) {
      unsigned char c = s[i];
      if (c < 0x80) { r += (char)c; continue; }
      int extras = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;   // quantos bytes de continuacao vem depois
      if (extras == 1 && (c == 0xC2 || c == 0xC3) && i + 1 < s.size())
         r += (char)(((c & 0x03) << 6) | (s[i + 1] & 0x3F));
      else
         r += '?';
      i += extras;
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
      textos[linha.substr(0, a)] = InfoParte{utf8ParaLatin1(linha.substr(a + 1, b - a - 1)),
                                             utf8ParaLatin1(linha.substr(b + 1))};
   }
   return textos;
}
