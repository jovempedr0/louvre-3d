# Louvre 3D

Projeto final de Computação Gráfica (UFPB 2026.2, prof. Davi Santos).

![Câmera orbital sobre a Cour Napoléon às 17h: as alas fazem sombra na praça](docs/imagens/orbital.png)

## O que o programa faz

Mostra o **Museu do Louvre** em 3D, em OpenGL 2.1 (pipeline fixo) com C++ e GLUT, para:

- **passear**: quatro câmeras (orbital, vista de cima ortográfica, livre em primeira pessoa e uma
  visita guiada que percorre a Cour Napoléon por curvas de Bézier); ciclo de dia e noite com
  holofotes;
- **explorar**: clicar numa parte do museu (pirâmide, alas, pavilhão…) e ler a história dela num
  painel na tela; separar as partes numa vista explodida.

O modelo é uma fotogrametria do Louvre real (583 mil triângulos, com textura), convertido por um
script nosso que separa as partes clicáveis. Por cima dele, a estrutura de aço da pirâmide é
geometria nossa (148 barras com volume), o sol projeta sombras de verdade (*shadow mapping*: prédios sobre prédios, sobre o chão e a grade da pirâmide) conforme a hora e
uma oclusão de ambiente calculada na carga escurece arcadas, cantos e pés de parede.

![Sombra do sol no fim da tarde: a grade de aço da pirâmide desenhada no chão](docs/imagens/sombras.png)

![À noite: céu escuro e os holofotes acesos na pirâmide e na Ala Richelieu](docs/imagens/noite.png)

![Clique na Ala Denon: ela brilha em amarelo e o painel mostra a história dela](docs/imagens/painel.png)

**Vídeo (50 s):** a visita guiada (tecla `4`) percorrendo a Cour Napoléon enquanto clicamos na
pirâmide, na Ala Richelieu, na Ala Denon e na própria Cour Napoléon. Clique na imagem para assistir.

[![Visita guiada com cliques nos monumentos: a pirâmide selecionada e o painel com a história dela](docs/imagens/visita.jpg)](docs/imagens/visita.mp4)

**Como o clique acha a parte (picking por cor).** No clique, o programa redesenha a cena no *back
buffer* sem luz, textura nem neblina, cada parte numa cor única que guarda o número dela (3 bits por
canal; o entorno em preto). Depois lê com `glReadPixels` o pixel embaixo do mouse e converte a cor
de volta em número. Essa imagem nunca vai para a tela, porque não há `glutSwapBuffers`. À direita está
ela, capturada da mesma câmera da esquerda. Com só 10 partes, os números mudam quase só o azul.

![À esquerda, a vista normal; à direita, o desenho do picking, com cada parte numa cor (tons de azul) e o entorno em preto](docs/imagens/picking.png)

## Como compilar e executar

Dependências:

- **macOS**: Xcode Command Line Tools (`xcode-select --install`); OpenGL e GLUT já vêm no sistema.
- **Linux**: `sudo apt install build-essential freeglut3-dev`.
- **Python 3 + Pillow** (`pip install pillow`), só para converter o modelo.

### 1. Gerar o modelo (uma vez)

O modelo **"THE LOUVRE"**, de [PeeJaa](https://sketchfab.com/PeeJaa) no Sketchfab
([link](https://sketchfab.com/3d-models/the-louvre-ba3832a7b1d64c94bffd0692ca63b5a2), licença
Sketchfab Standard), não está no repositório: o `.obj` tem 155 MB e o GitHub aceita até 100 MB por arquivo.

1. Baixar o modelo no formato **glTF** (precisa de conta no Sketchfab) e descompactar em `~/Downloads/the_louvre`.
2. De dentro desta pasta:

```bash
python3 tools/gltf_para_obj.py ~/Downloads/the_louvre assets/louvre --textura 4096
```

Leva ~2 min. `--textura 4096` usa a foto inteira (o padrão, 2048, reduz a 1/4 dos pixels); o script
também dá um realce leve de contraste, cor e nitidez na textura (`--sem-realce` desliga). `--piramide losangos` ou `--piramide original` trocam a versão da pirâmide (ver
"Principais problemas encontrados").

Sem esse passo o programa abre mesmo assim, com uma cena provisória (blocos), e avisa no terminal.

### 2. Compilar e rodar

Sempre de dentro desta pasta (os arquivos do modelo são lidos por caminho relativo):

```bash
make run
```

Outros alvos: `make` (só compila), `make testes` (testes das partes que não precisam de janela),
`make clean`. Os testes do conversor rodam com `python3 tests/test_gltf_para_obj.py`.

### Teclas

| Tecla | Ação |
|---|---|
| `1` | câmera orbital: arrastar com o mouse gira, `+`/`-` aproxima/afasta |
| `2` | vista de cima (ortográfica): mostra o caminho da visita guiada; `+`/`-` zoom |
| `3` | câmera livre: `w a s d` anda, `q`/`e` sobe/desce, arrastar olha em volta |
| `4` | visita guiada: espaço pausa, `+`/`-` muda a velocidade |
| `n`, `[`, `]` | ciclo dia/noite automático (24 h em 60 s), voltar/avançar a hora |
| `f` | FLAT/SMOOTH (aparece no sol e na lua) |
| `l` | holofotes: automáticos (acendem à noite) → sempre ligados → sempre desligados |
| `t` | liga/desliga as texturas do modelo e do chão |
| `g` | liga/desliga as sombras do sol (no fim da tarde, ~17h, a das alas atravessa a praça e a grade da pirâmide aparece no chão) |
| `o` | liga/desliga a oclusão de ambiente |
| `x` | vista explodida: as partes se afastam do centro (e voltam) em 0,8 s |
| `z` | liga/desliga o z-buffer (mostra a oclusão errada) |
| clique | seleciona uma parte e mostra a história dela; clique no vazio fecha o painel |
| `h` | mostra/esconde o menu de ajuda no canto superior esquerdo (abre visível) |
| `Esc` | sai |

## Elementos de cada atividade prática

| Prática | Elemento no projeto | Onde | Estado |
|---|---|---|---|
| 01 Introdução ao OpenGL | janela GLUT com double buffer e z-buffer, laço de `display`/`idle`, primitivas (chão e cena provisória) | `main.cpp`, `cena.cpp` | ✅ |
| 02 Visualização 3D | `gluLookAt` em quatro câmeras; `gluPerspective` × `glOrtho` (vista de cima); vetor *up* (0,0,−1) olhando para baixo | `camera.cpp` | ✅ |
| 03 Transformações e visibilidade | vista explodida com `glPushMatrix`/`glTranslatef`/`glPopMatrix` por parte; liga/desliga `GL_DEPTH_TEST`; vidro da pirâmide com *blending*, desenhado por último e sem gravar no z-buffer (`glDepthMask`) | `main.cpp`, `explodida.h`, `modelo.cpp` | ✅ |
| 04 Iluminação e sombreamento | sol direcional (`w = 0`) que gira com a hora e muda de cor perto do horizonte; cor do céu acompanhando; dois holofotes *spot* (`w = 1`, corte de 35°) apontados para a pirâmide à noite; ambiente azulado à noite; FLAT × SMOOTH no sol/lua; neblina (`glFog`, `GL_LINEAR`) da cor do horizonte; céu em degradê (interpolação SMOOTH entre duas cores); sombras por *shadow mapping* no pipeline fixo: a cena vista do sol (câmera ortográfica) vira uma textura de profundidade 4096² num FBO, e na passada normal o `glTexGen` (`GL_EYE_LINEAR`) e o `ARB_shadow` comparam cada pixel com ela; nas placas sem essas extensões, sombra planar (matriz de projeção no plano do chão, com *stencil*); estrutura de aço com brilho especular; oclusão de ambiente por vértice (16 raios numa grade de voxels de 0,5 m, gravada como cor do vértice) | `luz.cpp`, `main.cpp`, `piramide.cpp`, `oclusao.cpp`, `mapasombra.cpp` | ✅ |
| 05 Texturas | textura da fotogrametria com `stb_image`, mipmaps e filtro anisotrópico (`GL_MODULATE`, a luz continua valendo); chão xadrez procedural (como o `checker.c`) com `GL_REPEAT` repetido 200 vezes; tecla `t` | `textura.cpp`, `cena.cpp`, `modelo.cpp` | ✅ |
| 06 Curvas paramétricas | visita guiada por 2 Bézier cúbicas com continuidade C1, avaliada por Bernstein; caminho desenhado com `glMap1f` | `bezier.cpp`, `camera.cpp` | ✅ |

Também usamos *display lists* (exemplo `list.c` do redbook) para desenhar os 583 mil triângulos a ~105 fps.

## Como o código está organizado

```
src/main.cpp        janela, teclado/mouse e ordem de desenho
src/camera.*        as quatro câmeras e a visita guiada            (Frente 1)
src/bezier.*        avaliação e desenho do caminho de Bézier       (Frente 1)
src/modelo.*        leitura do .obj por partes, display lists      (Frente 3)
src/picking.*       picking por cor: id ↔ cor, Retina, leitura do pixel (Frente 3)
src/textos.*        arquivo de textos, UTF-8 → Latin-1, quebra de linha (Frente 3)
src/hud.*           painel da parte clicada e ajuda, em 2D por cima da cena (Frente 3)
src/explodida.h     deslocamento e animação da vista explodida     (Frente 3)
src/piramide.*      estrutura de aço da pirâmide em barras 3D (display list)
src/oclusao.*       oclusão de ambiente: grade de voxels e raios, calculada na carga
src/mapasombra.*    sombra por mapa de profundidade (FBO + ARB_shadow + texgen)
assets/textos.txt   história de cada parte clicável (com as fontes)
src/luz.*           sol, céu, holofotes, FLAT/SMOOTH, dia/noite    (Frente 2)
src/textura.*       imagem → textura OpenGL, xadrez, tecla t       (Frente 2)
src/cena.*          chão: o da cena provisória e o grande, em volta do modelo real (Frente 2)
tools/gltf_para_obj.py   converte o glTF do Sketchfab no .obj com as partes
tests/              testes (C++ com assert, e Python para o conversor)
third_party/        tinyobjloader v1.0.6 e stb_image (cabeçalho único)
```

## Principais problemas encontrados

- **O modelo não vinha dividido nas partes do museu.** O glTF do Sketchfab tem 49 pedaços cortados
  por região pela ferramenta de otimização (Simplygon), e a pirâmide fica misturada com o chão da praça.
  Solução: o script `gltf_para_obj.py` gira o modelo para alinhar as alas com os eixos, põe a origem
  na pirâmide e manda cada triângulo para a parte cujo retângulo (no chão) e faixa de altura contêm o
  centro dele. As regiões foram medidas num mapa de alturas gerado pelo próprio script (`--mapa`).
- **Frestas no chão (o céu aparecia por elas).** Os 49 pedaços do modelo não se encostam: entre
  pedaços vizinhos sobram frestas de 0,5 a 5 m. O script agora "costura" o modelo em duas passadas:
  cada vértice de borda de um pedaço vai para o ponto mais próximo (até 2,5 m) de uma **aresta** de
  borda de um pedaço de índice menor; depois o lado que ficou parado é achatado sobre as arestas do
  outro, o que fecha a fenda em "T" (um lado tem um vértice no meio da borda e o outro não). Só um
  lado se mexe por passada — se os dois andassem um para o outro, só trocariam de lugar.
  Também havia fendas **dentro** de um mesmo pedaço: ele é formado por vários blocos soltos (o
  pedaço 3 tem 416). Os blocos com 300 triângulos ou mais passam a contar como pedaços separados na
  costura. Para o que ainda sobra, o script põe um plano com a cor do piso logo abaixo do ponto mais
  baixo do palácio: ele não esconde nada e só aparece pelas fendas.
- **Cacos no chão.** Os espelhos d'água mal capturados viraram estilhaços em volta da pirâmide. O
  script apaga os blocos soltos pequenos da Cour Napoléon (preservando as pirâmides menores e a
  estátua) e, onde o piso tem triângulos pequenos demais (≥ 15 numa célula de 4 m), **achata** esses
  triângulos na altura mediana da célula e vira as normais deles para cima (com as normais tortas
  cada caco recebia uma luz diferente e o trecho continuava parecendo estilhaçado): as pontas somem
  e a textura da foto continua. Também apaga o que está abaixo de −1,2 m na praça — pedaços do
  saguão embaixo da pirâmide e do fundo dos espelhos d'água que atravessavam o piso. Por fim,
  **nivela** o chão da praça: como piso (−0,36 m) e espelhos d'água (−0,3 m) estão praticamente na
  mesma altura, todo triângulo rente ao chão vai para a mesma altura com a normal para cima, e a
  base da pirâmide desce junto. O chão vira uma superfície só, com a textura da foto. A primeira
  tentativa trocava esses trechos por um remendo liso de cor única, mas de cima apareciam quadrados
  chapados — ficou pior que os cacos.
- **A pirâmide da fotogrametria estava torta.** Tinha só 282 triângulos e uma dobra onde dois blocos
  se encontram. O script troca por uma pirâmide geométrica de 4 faces, com a base e a altura medidas
  no próprio modelo (21 m), e "assa" nela a cor da fotogrametria: para cada pixel de cada face, olha
  de cima, acha o triângulo da pirâmide antiga logo acima e copia a cor dele na textura original
  (`piramide.png`, um quadro por face). A forma fica reta e a cor combina com o resto da cena.
  Testamos também uma versão com a malha de losangos desenhada (`--piramide losangos`) e a original
  com a dobra (`--piramide original`); o grupo escolheu a "assada" (`--piramide foto`, o padrão).
  Ela parecia "chapada" porque a luz provisória somava ambiente 0,55 com a difusa padrão (1,0) e
  saturava no branco; baixamos a difusa e o sol veio para o lado.
- **Arquivo grande demais para o GitHub.** O `.obj` ficou com 155 MB. Ele fica fora do Git e cada
  integrante gera o seu com o script; a cidade a mais de 300 m é descartada para aliviar.
- **Escala.** As câmeras foram feitas primeiro para uma cena provisória de ~60 m; com o modelo real
  (em metros, ~600 m de diâmetro) a visita passava por dentro das alas. Ajustamos o caminho para
  caber na Cour Napoléon, a 20–40 m de altura, e criamos testes que garantem isso.
- **Visita "dando salto".** Se a janela travar (arrastar, minimizar), o intervalo entre quadros fica
  enorme e a câmera pulava para a frente. Agora o passo de tempo é limitado a 0,1 s.
- **Testar sem clicar.** Para conferir as câmeras renderizamos imagens fora da tela com `glReadPixels`.
- **FLAT e SMOOTH ficavam iguais no Louvre.** As normais da fotogrametria são por face (os três
  vértices de cada triângulo têm a mesma normal), então interpolar ou não dá o mesmo resultado. Para
  a diferença aparecer, o sol (de dia) e a lua (à noite) são esferas de poucas faces no céu: no FLAT
  cada face fica de uma cor só.
- **Esfera do sol sumindo à noite (Mac).** Com os holofotes ligados, desligar um *spot* com
  `glDisable(GL_LIGHT1)` no mesmo quadro fazia a esfera desenhada em seguida virar um ponto, e
  iluminada pelo pipeline ela saía quase preta. Descobrimos lendo o z-buffer com `glReadPixels`
  (só um pixel tinha profundidade). Solução: a cor do sol e da lua é calculada por vértice no
  nosso código (difusa de Lambert, `N·L`) com a iluminação do OpenGL desligada; o `glShadeModel`
  continua valendo, porque o SMOOTH interpola as cores dos vértices.
- **Luz que satura e textura "paia".** A textura da fotogrametria já tem sol e sombra "pintados":
  com ambiente 0,5 + difusa 0,6 a soma passava de 1, a cor saturava e o modelo ficava acinzentado e
  lavado. Agora, de dia, o ambiente é 0,7 e a difusa do sol 0,3 (somando no máximo 1, testado):
  a foto aparece quase como foi capturada e ainda sobra difusa para as faces da pirâmide terem tons
  diferentes. Junto com isso: textura em 4096 px em vez de 2048 e um realce leve de contraste e cor.
- **Cidade "derretida" e horizonte vazio.** A fotogrametria em volta do museu é de baixa qualidade e,
  além do chão grande, o céu de uma cor só deixava a cena com cara de inacabada. Uma neblina linear
  (`glFog`) da cor do horizonte, de 350 a 900 m da câmera, apaga a cidade ao longe e a borda do chão
  sem encostar no museu; o céu virou um degradê do horizonte (claro) para o alto (mais fundo).
- **Acentos no painel.** O `glutBitmapCharacter` desenha Latin-1, não UTF-8: "Pirâmide" saía
  com dois caracteres estranhos no lugar do "â". O arquivo de textos continua em UTF-8 e é
  convertido para Latin-1 ao ser lido (`utf8ParaLatin1`); caractere sem equivalente vira `?`.
- **Clique ou arrasto?** O mesmo botão gira a câmera orbital e seleciona. Guardamos onde o botão
  desceu: se ao soltar o mouse andou até 3 px, é clique; senão, foi arrasto.
- **Picking com a vista explodida.** O desenho de cores do picking precisa usar exatamente o mesmo
  `glTranslatef` do desenho na tela, senão o clique numa parte afastada achava o lugar antigo dela.
  As duas funções usam o mesmo `deslocamento()`.
- **Cor exata no picking.** Luz, textura, *dither*, *blend* e neblina mudam a cor que chega ao
  pixel (com a neblina ligada, a câmera longe fazia o clique não achar nada); no
  desenho do picking tudo isso é desligado, e cada canal usa só 3 bits (com folga de ±16) para
  tolerar arredondamento. O `entorno` é desenhado em preto, para tapar o que fica atrás dele.
- **Vidro.** O *blending* mistura com o que já está no buffer, então o vidro é desenhado depois de
  tudo o que é opaco, e com `glDepthMask(GL_FALSE)` para não esconder o que vem atrás.
- **Listras na sombra ("shadow acne").** O mapa do sol tem resolução menor que a tela, então cada
  superfície "fazia sombra em si mesma" em listras. Resolvemos com `glPolygonOffset` na passada do
  sol (empurra a profundidade gravada para longe) e, nas paredes de costas para o sol, usando a
  própria iluminação como degrau: uma luz difusa 8× mais forte satura em 1 onde a face olha para o
  sol e cai para o valor de sombra onde não olha, e o `GL_COMBINE` (`GL_INTERPOLATE`) mistura isso
  com o resultado da comparação.
- **Listras no chão com a oclusão de ambiente.** O piso da Cour Napoléon, nivelado pelo conversor,
  tem 2 a 4 camadas de triângulos no mesmo plano. Com a mesma textura a briga no z-buffer não se via;
  quando cada camada ganhou a sua claridade, apareceram listras. Triângulos exatamente horizontais
  (os remendos do conversor) ficam sem oclusão. O picking e a sombra usam uma segunda display list,
  sem a cor da oclusão, porque o `glColor` gravado na lista apagaria a cor deles. As mesmas camadas
  listravam a sombra do sol (cada camada multiplicava o pixel de novo): o *stencil* deixa cada
  pixel escurecer uma vez só.

## O que pode ser melhorado

- **Recorte das partes**: hoje é por retângulos, então as bordas das partes encostadas no chão ficam
  "quadradas". Dá para recortar à mão no Blender, ou usar polígonos em vez de retângulos no script.
- **Qualidade de perto**: a fotogrametria fica borrada a menos de ~20 m (os espelhos d'água em
  volta da pirâmide, mal capturados, foram achatados pelo conversor, mas não refeitos). A foto inteira do modelo (museu e
  cidade) é uma imagem só de 4096 px, então esse é o teto de nitidez; passar disso exige outro
  modelo. Dá também para refazer as pirâmides menores do mesmo jeito que a grande.
- **Relevo raso da fotogrametria**: a malha tem os arcos, pilastras e janelas, mas com poucos centímetros
  de relevo, e a foto já traz o sol e as sombras do dia em que foi tirada (que podem apontar para
  outro lado que a nossa sombra). A oclusão de ambiente ajuda, mas é por vértice: em triângulos
  grandes o escuro de um canto se espalha por metros, e nichos menores que a grade de 0,5 m não
  aparecem. As sombras do *shadow mapping* têm resolução de ~11 cm (4096 texels para 440 m): de
  muito perto a borda fica serrilhada, e fora desse quadrado (a cidade ao longe) não há sombra.
- **Céu**: o degradê é desenhado na tela (em cima escuro, embaixo claro), não no mundo; olhando
  para cima ou para baixo o horizonte do céu não acompanha o horizonte de verdade. Uma cúpula em
  volta da câmera, com a cor pela altura, resolveria.
- **Desempenho**: *display lists* são do OpenGL antigo; com mais tempo, *vertex buffer objects* e
  descarte de partes fora da visão (*frustum culling*).
- **Colisão** na câmera livre (hoje ela atravessa paredes).
- **Holofotes**: a luz do OpenGL 2.1 é calculada por vértice, então um *spot* só aparece bem em
  malhas com muitos vértices (as fachadas); na pirâmide, de 4 triângulos, ele marca pouco.
  Com shaders daria para calcular por pixel; sem eles, dá para subdividir as faces da pirâmide.
- **Picking por raio** (*ray-casting*): sem o segundo desenho no clique, e dá para dizer o ponto
  exato clicado, não só a parte.
- **Vidro**: as faces da pirâmide não são ordenadas da mais longe para a mais perto; com mais faces
  transparentes seria preciso ordenar para a mistura sair certa.
- **Textos**: mais partes clicáveis (o Arc du Carrousel não ficou separado no modelo) e imagens no
  painel.

## O que cada integrante fez

| Integrante | Frente | O que fez |
|---|---|---|
| Pedro Lucas | 1 — Câmeras e visita (práticas 02 e 06) | base do projeto (janela, Makefile, testes); câmeras orbital, de cima, livre e visita guiada em Bézier; script de conversão do modelo; carregamento do modelo por partes; sombras do sol por *shadow mapping* (`mapasombra.*`), oclusão de ambiente (`oclusao.*`) e estrutura de aço da pirâmide (`piramide.*`) |
| Erick | 2 — Luz e texturas (práticas 04 e 05) | sol que gira com a hora, cor do céu, holofotes *spot* à noite, FLAT/SMOOTH com sol e lua no céu (`luz.*`); chão xadrez procedural com mipmap e `GL_REPEAT`, chão grande em volta do modelo e tecla de texturas (`textura.*`, `cena.*`) |
| Cauet Nunes | 3 — Modelo, picking e explodida (prática 03) | picking por cor com destaque da parte e painel com a história (`picking.*`, `hud.*`, `textos.*`); textos históricos de cada parte; vista explodida, liga/desliga z-buffer e vidro transparente (`explodida.h`, `main.cpp`); ajuda na tela |

## Créditos

- Modelo 3D: "THE LOUVRE", por PeeJaa — Sketchfab, licença Sketchfab Standard.
- [tinyobjloader](https://github.com/tinyobjloader/tinyobjloader) v1.0.6 (MIT) e
  [stb_image](https://github.com/nothings/stb) (domínio público).
- Exemplos do *OpenGL Programming Guide* (redbook) usados nas aulas práticas.

![Câmera livre no chão da Cour Napoléon: a pirâmide com a estrutura de aço](docs/imagens/livre.png)
