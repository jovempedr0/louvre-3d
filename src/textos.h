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

/// Carrega os textos por nome de objeto e converte título e descrição para Latin-1.
/// Se o arquivo estiver inacessível, avisa no terminal e retorna um mapa vazio.
std::map<std::string, InfoParte> carregarTextos(const char *caminho);

/// Converte para Latin-1, substituindo caracteres incompatíveis e sequências inválidas por '?'.
std::string utf8ParaLatin1(const std::string &s);

/// Agrupa palavras em linhas de até maxColunas bytes. Uma palavra longa ocupa a linha inteira.
std::vector<std::string> quebrarLinhas(const std::string &s, int maxColunas);

/// Substitui as listas de saída por nomes sem correspondência, em ordem alfabética.
/// @param[out] semTexto Partes do modelo sem texto, excluindo o entorno.
/// @param[out] semParte Nomes do arquivo de textos sem parte correspondente no modelo.
void conferirTextos(const std::vector<std::string> &nomesPartes, const std::map<std::string, InfoParte> &textos,
                    std::vector<std::string> &semTexto, std::vector<std::string> &semParte);

#endif
