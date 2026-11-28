# Louvre 3D

Projeto final de Computação Gráfica (UFPB 2026.2): o Museu do Louvre em 3D com OpenGL 2.1,
para passear (câmeras, visita guiada, dia/noite) e explorar (clicar numa parte e ler a história dela).

Em construção. O design está em `docs/superpowers/specs/`.

![Câmera orbital sobre a Cour Napoléon](docs/imagens/orbital.png)

## Modelo 3D

O modelo é **"THE LOUVRE"**, de [PeeJaa](https://sketchfab.com/PeeJaa) no Sketchfab
([link](https://sketchfab.com/3d-models/the-louvre-ba3832a7b1d64c94bffd0692ca63b5a2)),
licença Sketchfab Standard. Ele não está no repositório porque o `.obj` passa de 100 MB.
Para gerar:

1. Baixar o modelo no Sketchfab no formato **glTF** (precisa de conta) e descompactar em `~/Downloads/the_louvre`.
2. De dentro desta pasta:

```bash
python3 tools/gltf_para_obj.py ~/Downloads/the_louvre assets/louvre
```

O script (só precisa do Pillow) gira o modelo para as alas ficarem paralelas ao eixo x, põe a
origem no meio da pirâmide (1 unidade = 1 m), descarta a cidade a mais de 300 m e separa as
partes clicáveis por região: `piramide` (vidro), `piramide_menor_1..3`, `pavillon_horloge`,
`ala_sully`, `ala_richelieu`, `ala_denon`, `cour_napoleon` e `entorno`. Com `--mapa` ele desenha
a vista de cima com as regiões, para conferir ou ajustar.

## Compilar e rodar

```bash
make          # compila
make run      # compila e roda
make testes   # testes das partes sem janela
python3 tests/test_gltf_para_obj.py   # testes do conversor
```

macOS: usa os frameworks OpenGL e GLUT do sistema. Linux: `sudo apt install freeglut3-dev`.

## Câmeras (Frente 1)

| Tecla | Câmera |
|---|---|
| `1` | orbital: arrastar gira, `+`/`-` zoom |
| `2` | de cima, ortográfica: mostra o caminho da visita |
| `3` | livre: `w a s d` anda, `q`/`e` sobe/desce, arrastar olha |
| `4` | visita guiada em curvas de Bézier: espaço pausa, `+`/`-` velocidade |

![Câmera livre, vista do oeste](docs/imagens/livre.png)
