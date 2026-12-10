# Atom Engine

Engine 2D open source escrita em **C++20** com **SDL3**, feita para jogos de **plataforma** e **top down**.

É um projeto de estudo: o objetivo é aprender como uma engine funciona por dentro, mantendo o código simples, legível e aberto para quem quiser acompanhar ou contribuir.

> **Status:** em fase inicial. Ainda não há código; a estrutura está sendo planejada.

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

Instruções serão adicionadas quando o primeiro código entrar no repositório.

## Contribuindo

Sugestões, issues e pull requests são bem-vindos. Como o foco é aprendizado, PRs pequenos e bem explicados são os mais fáceis de revisar.

## Licença

Distribuído sob a licença MIT. Veja [LICENSE](LICENSE).
