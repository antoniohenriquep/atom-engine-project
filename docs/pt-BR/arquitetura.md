# Atom Engine: plano de arquitetura

_Última atualização: 2026-12-10_

## Visão geral

A Atom Engine se divide em duas partes: um **núcleo** em C++20 puro, que não conhece nenhum sistema operacional, e um **backend de plataforma** que traduz janela, desenho, input e tempo para o sistema real. O jogo só fala com o núcleo e com as interfaces da plataforma, nunca com a SDL diretamente.

Princípios que guiam as escolhas:

- **Simples antes de genérico.** Cada módulo resolve o caso de plataforma e top down, sem ECS nem scripting no começo.
- **O núcleo é testável sem janela.** Game loop, tilemap e colisão rodam em testes unitários, sem SDL e sem GPU.
- **A plataforma é trocável no build.** O CMake escolhe o backend; um backend de console pode morar num repositório privado sem mudar uma linha do núcleo.
- **Código para ler.** Comentários explicam o porquê das técnicas (timestep fixo, resolução de colisão por eixo), já que o foco é aprender.

## Estrutura de pastas

Cada pasta de primeiro nível tem um papel só, e apenas `platform/` pode incluir cabeçalhos da SDL.

```
atom-engine-project/
├── engine/                  núcleo, C++20 puro (sem SDL)
│   ├── include/atom/        API pública, incluída pelos jogos
│   │   ├── core/            GameLoop, tipos básicos
│   │   ├── math/            Vec2, Rect, Color
│   │   ├── graphics/        Renderer (interface), Sprite, Camera2D
│   │   ├── input/           Input, Key
│   │   ├── world/           Tilemap
│   │   ├── physics/         colisão AABB
│   │   └── platform/        Platform (interface)
│   └── src/                 implementação do núcleo
├── platform/
│   └── sdl3/                backend público (único lugar com SDL)
├── examples/
│   └── platformer/          jogo de exemplo jogável
├── tests/                   testes unitários do núcleo
├── cmake/                   funções auxiliares do CMake
├── docs/                    esta arquitetura e guias
└── .github/workflows/       CI
```

Os cabeçalhos ficam em `include/atom/...`, então um jogo escreve `#include <atom/world/Tilemap.hpp>` e tudo vive no namespace `atom`.

## Camada de plataforma

Tudo que depende do sistema fica atrás de duas interfaces abstratas, `Platform` e `Renderer`. Cada backend implementa as duas e fornece uma única função de fábrica, `createPlatform()`.

```mermaid
flowchart TD
    game["Seu jogo (examples/)<br/>usa só a API pública &lt;atom/...&gt;"]
    subgraph core["Núcleo atom (engine/) · C++20 puro, sem SDL"]
        mods["core · math · graphics · input · world · physics"]
        ifs["Interfaces Platform e Renderer<br/>createPlatform()"]
    end
    sdl["platform/sdl3/<br/>público, neste repositório"]
    sdllib["Biblioteca SDL3 (baixada pelo CMake)"]
    subgraph priv["Fora do repositório público"]
        console["Backend de console<br/>ligado por ATOM_PLATFORM_DIR"]
        sdk["SDK do console (sob NDA)"]
    end
    game --> core
    sdl -- implementa --> ifs
    console -- implementa --> ifs
    sdl --> sdllib
    console --> sdk
```

As setas de "implementa" apontam para as interfaces: o núcleo nunca chama um backend pelo nome, e trocar de backend é só trocar o que o CMake compila.

| Interface | Responsabilidade | O que o backend SDL3 usa |
| --- | --- | --- |
| `Platform` | criar a janela, ler eventos do sistema, relógio monotônico | `SDL_CreateWindow`, `SDL_PollEvent`, `SDL_GetPerformanceCounter` |
| `Renderer` | limpar e apresentar a tela, criar texturas, desenhar sprites e retângulos, aplicar a câmera | `SDL_Renderer`, `SDL_RenderTexture` |
| `Input` (classe concreta do núcleo) | guardar teclas pressionadas e detectar "apertou" e "soltou" no frame | o backend só traduz `SDL_Scancode` para `atom::Key` |

O jogo renderiza numa **resolução lógica fixa** (escolhida por jogo, em 16:9, 4:3 ou outro valor; em 4:3 numa tela widescreen sobram faixas pretas nas laterais) e o backend escala para a janela com escala inteira, o que mantém a pixel art nítida.

### Backends privados de console

O CMake escolhe o backend pela opção `ATOM_PLATFORM`:

- `SDL3` (padrão): usa `platform/sdl3/` deste repositório.
- `EXTERNAL`: usa a pasta indicada em `ATOM_PLATFORM_DIR`, que pode estar num repositório privado. Essa pasta só precisa de um `CMakeLists.txt` que defina o alvo `atom_platform` implementando as mesmas interfaces.

```
cmake -B build -DATOM_PLATFORM=EXTERNAL -DATOM_PLATFORM_DIR=../atom-platform-console
```

Assim nenhum código ou cabeçalho de SDK sob NDA entra no repositório público, e o núcleo não precisa de `#ifdef` por plataforma.

## Módulos do núcleo

O núcleo tem seis módulos pequenos, cada um com uma responsabilidade e nenhum dependendo da SDL.

| Módulo | Tipos principais | O que faz |
| --- | --- | --- |
| `core` | `GameLoop` | avança a simulação em passos fixos e chama a renderização uma vez por frame |
| `math` | `Vec2`, `Rect`, `Color` | vetores 2D, retângulos alinhados aos eixos (x, y no canto superior esquerdo, y cresce para baixo) |
| `graphics` | `Renderer`, `TextureHandle`, `Sprite`, `SpriteSheet`, `Camera2D` | descreve o que desenhar; o backend executa |
| `input` | `Input`, `Key` | estado do teclado com `isDown`, `wasPressed`, `wasReleased` e `axis(esquerda, direita)` |
| `world` | `Tilemap` | grade de tiles carregada de texto (`.` vazio, `1` a `9` tiles, letras como marcadores, ex. `P` para o spawn do jogador) |
| `physics` | `intersects`, `moveAndCollide` | colisão AABB entre retângulos e contra o tilemap, resolvendo X e depois Y para o corpo deslizar em paredes e chão |

As imagens são carregadas em PNG com `SDL_LoadPNG`, que faz parte da SDL desde a 3.4, sem nenhuma biblioteca extra. (A primeira versão deste plano dizia só BMP; o passo 4.2 mudou isso.)

Fica de fora desta primeira versão: áudio, animação de sprites, entidades (ECS), UI e controle. Cada um entra depois como passo próprio.

## Fluxo de um frame

A simulação avança sempre em passos de exatamente 1/60 s, não importa o FPS, o que deixa a física previsível; o desenho acontece uma vez por frame.

```mermaid
flowchart LR
    ev["Ler eventos<br/>pollEvents → Input"] --> t["Somar o tempo<br/>acumulador += dt"]
    t --> q{"acumulador<br/>≥ 1/60 s?"}
    q -- sim --> up["Atualizar 1/60 s<br/>input, física, colisão<br/>acumulador -= 1/60"]
    up -- testa de novo --> q
    q -- não --> r["Desenhar<br/>render(alpha)"]
    r --> p["Apresentar a tela"]
    p -- próximo frame --> ev
```

O tempo real de cada frame entra num acumulador. Enquanto ele guardar pelo menos 1/60 s, o jogo roda um passo de atualização e desconta esse tempo. O que sobra vira `alpha` (entre 0 e 1), usado para interpolar posições no desenho e evitar tremidas. Um frame muito longo (um breakpoint, a janela arrastada) roda no máximo 5 passos, para o jogo não tentar compensar para sempre.

## Build, testes e CI

O build usa CMake 3.24+ e baixa as dependências sozinho, então basta `cmake -B build && cmake --build build` em qualquer sistema.

| Item | Escolha | Por quê |
| --- | --- | --- |
| SDL3 | `FetchContent`, versão fixa (`release-3.4.x`), linkada estática | ninguém precisa instalar SDL; a opção `ATOM_USE_SYSTEM_SDL3` usa a do sistema |
| Testes | doctest via `FetchContent`, rodando com `ctest` | um cabeçalho só, sintaxe simples para quem está aprendendo |
| Avisos | `-Wall -Wextra -Wpedantic` (GCC/Clang) e `/W4` (MSVC), erro no CI | pega bugs cedo sem travar quem compila localmente |
| CI | GitHub Actions, matriz `ubuntu-latest`, `windows-latest`, `macos-latest` | compila tudo e roda os testes em cada PR |

Os testes cobrem só o núcleo (game loop, tilemap, colisão), que não abre janela. Por isso o CI roda sem tela, e o exemplo jogável só é compilado, não executado.

## Decisões

Decisões aprovadas em 2026-12-10.

- [x] **C++20** em vez de C++17: permite `operator==` gerado, `std::span` e conceitos simples sem custo para quem compila.
- [x] **Namespace e prefixo `atom`**: `atom::Tilemap`, `<atom/...>`, opções `ATOM_*` no CMake.
- [x] **Idioma do código**: nomes e comentários em inglês (padrão em projetos abertos), documentação em português e em inglês (README e docs/ mantidos nos dois idiomas).
- [x] **Estilo de nomes**: tipos em `PascalCase`, funções e variáveis em `camelCase`, membros com prefixo `m_`.
- [x] **Resolução lógica configurável por jogo**, com presets em 16:9 (320 × 180, 480 × 270 e 640 × 360, o padrão) e em 4:3 (320 × 240, 480 × 360 e 640 × 480) ou um valor livre, sempre escalada por inteiro até a janela.
- [x] **Timestep fixo de 1/60 s**, no máximo 5 passos por frame para evitar a "espiral da morte" quando o jogo trava.
- [x] **Sem ECS na primeira versão**: o exemplo usa structs simples; um sistema de entidades entra depois, se fizer falta.
