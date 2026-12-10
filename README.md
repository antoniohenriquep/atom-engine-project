# Atom Engine

Engine 2D open source escrita em **C++20** com **SDL3**, feita para jogos de **plataforma** e **top down**.

É um projeto de estudo: o objetivo é aprender como uma engine funciona por dentro, mantendo o código simples, legível e aberto para quem quiser acompanhar ou contribuir.

> **Status:** em fase inicial. O esqueleto do build e o CI já existem; as funcionalidades estão chegando.

## Objetivos

- **Game loop com timestep fixo**, para física determinística independente do FPS.
- **Renderização de sprites** com câmera 2D e foco em pixel art.
- **Input** abstraído (teclado primeiro, controle depois).
- **Tilemap** para montar fases.
- **Colisão AABB** contra o tilemap e entre entidades.
- **CI no GitHub Actions** compilando em Windows, Linux e macOS.

## Arquitetura (planejada)

O núcleo da engine não conhece nenhuma plataforma. Tudo que depende do sistema (janela, renderização, input, tempo) fica atrás de uma **camada de abstração de plataforma**:

```
engine/          núcleo em C++ puro, sem SDL
platform/sdl3/   backend público baseado em SDL3
examples/        jogos de exemplo
tests/           testes unitários do núcleo
```

Assim, outros backends (por exemplo, consoles cujo SDK é protegido por NDA) podem viver em repositórios privados e ser plugados no build sem que nenhum código fechado entre neste repositório.

## Tecnologias

| Item       | Escolha            |
|------------|--------------------|
| Linguagem  | C++20              |
| Plataforma | SDL3               |
| Build      | CMake              |
| CI         | GitHub Actions     |
| Licença    | MIT                |

## Como compilar

Requisitos: CMake 3.24 ou mais novo e um compilador com C++20 (GCC 11+, Clang 14+, MSVC 2022 ou Xcode 15+). A SDL3 e o doctest são baixados automaticamente pelo CMake.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure
```

No Linux, a SDL3 precisa dos cabeçalhos de X11/Wayland e áudio. No Ubuntu:

```sh
sudo apt-get install libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev \
  libxss-dev libxtst-dev libwayland-dev libxkbcommon-dev wayland-protocols \
  libegl1-mesa-dev libgl1-mesa-dev libasound2-dev libpulse-dev libudev-dev libdbus-1-dev
```

### Opções do CMake

| Opção | Padrão | O que faz |
|-------|--------|-----------|
| `ATOM_PLATFORM` | `SDL3` | Backend de plataforma: `SDL3` ou `EXTERNAL` |
| `ATOM_PLATFORM_DIR` | vazio | Pasta do backend externo (quando `ATOM_PLATFORM=EXTERNAL`) |
| `ATOM_USE_SYSTEM_SDL3` | `OFF` | Usa a SDL3 instalada no sistema em vez de baixá-la |
| `ATOM_BUILD_TESTS` | `ON` | Compila os testes unitários |
| `ATOM_WARNINGS_AS_ERRORS` | `OFF` | Trata avisos do compilador como erro (ligado no CI) |

## Contribuindo

Sugestões, issues e pull requests são bem-vindos. Como o foco é aprendizado, PRs pequenos e bem explicados são os mais fáceis de revisar.

## Licença

Distribuído sob a licença MIT. Veja [LICENSE](LICENSE).
