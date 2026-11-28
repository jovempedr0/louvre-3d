# Monumento Histórico 3D — design

Projeto final de Computação Gráfica (UFPB 2026.2, prof. Davi Santos). Grupo de 3.
Apresentação: 07/12/2026 ou 09/12/2026 (15 min + 5 min de perguntas, todos falam).

## Intenção

Mostrar um monumento histórico em 3D que a turma pode **passear** (câmeras, visita
guiada, dia/noite) e **explorar** (clicar numa parte e ler a história dela). O modelo
3D vem pronto; o trabalho do grupo é tudo em volta dele: câmeras, iluminação,
texturas, interação e picking. A apresentação vale 60% da nota, então o que manda é
uma demo bonita, estável e que cada integrante consiga explicar.

## Regras do professor (fixas)

- OpenGL 2.1 (pipeline fixo), preferencialmente C++, 3D de verdade.
- Pelo menos um elemento de cada atividade prática (01 a 06).
- Código comentado. README com: o que faz, imagem, como compilar/rodar, problemas
  encontrados, melhorias possíveis, elementos de cada prática, o que cada um fez.
- Repositório no GitHub.

## Objetivos

1. Carregar um `.obj` (com `.mtl` e texturas) dividido em partes nomeadas.
2. Passear: câmera orbital, vista de cima ortográfica, câmera livre, visita guiada
   por curva de Bézier.
3. Iluminação: sol que gira (dia → noite, cor do céu acompanha), holofotes (spot) à
   noite, alternar FLAT/SMOOTH.
4. Explorar: clicar numa parte → ela fica destacada e aparece um painel com título e
   texto histórico.
5. Cobrir cada prática com um elemento visível na demo (tabela abaixo).

## Não-objetivos

Shaders, sombras projetadas, som, física, modelar o monumento do zero, editor de
conteúdo, suporte a outros formatos além de `.obj`.

## Anti-objetivos (falha mesmo funcionando)

- Travar ou ficar lento na demo (alvo: ≥ 30 fps no notebook da apresentação).
- Código que algum integrante não consegue explicar (a nota é individual).
- Elemento de prática "escondido" que não aparece na tela durante a apresentação.

## Abordagens consideradas para o picking

| | Como | Troca |
|---|---|---|
| **A. Picking por cor (escolhida)** | No clique, desenha a cena no back buffer com cada parte numa cor única (sem luz/textura/dither), lê o pixel com `glReadPixels`, não faz swap | ~30 linhas, exato, funciona com qualquer malha. Não é de nenhuma prática |
| B. `GL_SELECT` | Modo seleção do OpenGL, como `select.c`/`picksquare.c` do redbook | "Do livro", mas API legada, lenta com malha grande e instável no macOS |
| C. Ray-casting | Raio da câmera pelo pixel × caixas envolventes das partes | Bom tema de apresentação, mais código, erra nas bordas |

O grupo escolheu **A**. C fica como extra opcional se sobrar tempo.

## Elementos de cada prática

| Prática | Elemento no projeto | Como aparece na demo |
|---|---|---|
| 01 Intro OpenGL | janela GLUT, double buffer, chão e céu com primitivas | tela inicial |
| 02 Visualização 3D | `gluLookAt`, `gluPerspective` × `glOrtho`, várias câmeras; HUD em projeção 2D | teclas de câmera, vista de cima ortográfica |
| 03 Transformações e visibilidade | **vista explodida**: cada parte se afasta do centro (translate animado); tecla liga/desliga z-buffer | tecla `e` separa as partes; tecla `z` mostra a oclusão errada |
| 04 Iluminação e sombreamento | sol direcional girando, holofotes spot, ambiente noturno, FLAT/SMOOTH | ciclo dia/noite, teclas de luz |
| 05 Texturas | texturas do modelo via `.mtl` + `stb_image`, chão texturizado | tecla liga/desliga textura |
| 06 Curvas paramétricas | visita guiada: câmera percorre caminho fechado de Bézier cúbicas em volta do monumento | modo visita, caminho visível na vista de cima |

## Como é feito (decidido)

- **Linguagem e base:** C++ com GLUT, reaproveitando o padrão das práticas
  (`Makefile` com detecção macOS/Linux e `glut_compat.h`). Compila com `make`.
- **Modelo:** `.obj` lido com **tinyobjloader** (um header, versionado no repo).
  Cada parte clicável é um objeto/grupo (`o`/`g`) com nome no `.obj`.
- **Texturas:** `stb_image.h` (o mesmo da prática 05).
- **Picking:** por cor (abordagem A). A parte selecionada é destacada (ex.: emissão ou
  contorno) e o painel mostra o texto.
- **Textos históricos:** num arquivo de dados separado do código, mapeando nome do
  grupo no `.obj` → título e texto. Grupos que não estão no arquivo não são clicáveis.
  Assim quem escreve o conteúdo histórico não precisa mexer no C++.
- **Texto na tela:** `glutBitmapCharacter` numa projeção ortográfica sobreposta.
- **Desempenho:** cada parte compilada numa display list (como `list.c` do redbook).
- **Retina/HiDPI (decisão do builder):** o picking converte a coordenada do mouse
  para pixels do framebuffer antes do `glReadPixels`; IDs usam poucos bits por canal
  para tolerar buffers de cor com menos de 8 bits.
- **Acentos (decisão do builder):** o arquivo de textos é UTF-8 e é convertido para
  Latin-1 ao carregar, porque `glutBitmapCharacter` não desenha UTF-8.

## Decidido com o grupo (28/11)

- **Monumento: Museu do Louvre (Paris).** Partes clicáveis candidatas: Pirâmide de
  vidro, pirâmides menores, Pavillon de l'Horloge (Sully), Ala Richelieu, Ala Denon,
  Cour Napoléon, Arc de Triomphe du Carrousel (se o modelo tiver). O programa continua
  genérico para qualquer `.obj` com partes nomeadas; até o modelo real estar pronto,
  usa-se um provisório. Prazo para o modelo dividido em partes: **01/12**; se não
  sair, apresenta-se com o provisório.
- **Vidro da pirâmide:** transparência com `glBlend` (desenhada por último, sem
  escrever no z-buffer) — reforça a prática 03 (visibilidade). Decisão do builder.
- **Máquina da demo: Mac** (o mesmo sistema do desenvolvimento). Testar também no
  Linux só se sobrar tempo.
- **Divisão em três frentes**, com poucos arquivos em comum:
  1. câmeras + visita guiada em Bézier (práticas 02 e 06);
  2. iluminação, dia/noite e texturas (práticas 04 e 05);
  3. carregamento do modelo, picking, painel de texto e vista explodida (prática 03).
  Os nomes de quem faz cada frente e quem escreve os textos históricos ficam no
  Trello e no README.

## Deixado para quem implementa

Organização dos arquivos, teclas exatas, pontos de controle da curva da visita,
formato exato do arquivo de textos, cores do céu, forma do destaque da parte
selecionada, valores das luzes.
