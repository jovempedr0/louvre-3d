/*
 * textos.h - Frente 3: textos historicos que aparecem no painel quando se clica numa parte.
 * Arquivo assets/textos.txt, em UTF-8, uma parte por linha: nome_no_obj|Titulo|Texto
 * ('#' comeca comentario; linhas vazias sao ignoradas). Parte sem linha nao e clicavel.
 */
#ifndef TEXTOS_H
#define TEXTOS_H

#include <map>
#include <string>
#include <vector>

struct InfoParte { std::string titulo, texto; };   // ja em Latin-1

// vazio (e aviso no terminal) se o arquivo nao abrir
std::map<std::string, InfoParte> carregarTextos(const char *caminho);
// o glutBitmapCharacter desenha Latin-1, nao UTF-8; caractere fora do Latin-1 vira '?'
std::string utf8ParaLatin1(const std::string &s);
// quebra nos espacos para caber em maxColunas; palavra maior que a linha fica sozinha nela
std::vector<std::string> quebrarLinhas(const std::string &s, int maxColunas);
// confere os nomes do modelo com os do arquivo: partes sem texto (menos o "entorno") e
// textos cujo nome nao existe no modelo (erro de digitacao); as duas listas em ordem alfabetica
void conferirTextos(const std::vector<std::string> &nomesPartes, const std::map<std::string, InfoParte> &textos,
                    std::vector<std::string> &semTexto, std::vector<std::string> &semParte);

#endif
