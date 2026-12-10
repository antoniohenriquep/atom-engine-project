# Passo 4.1 explicado: game loop, janela e input

_Última atualização: 2026-12-10_

## Resumo

A engine agora abre uma janela, lê o teclado e roda um game loop com passo fixo de 1/60 s; o exemplo `move_square` move um quadrado com as setas. Compila sem avisos no GCC 13 e no Clang 18, os 22 testes passam e o exemplo roda sem travar.

| Arquivo | Camada | O que tem |
| --- | --- | --- |
| `engine/include/atom/math/Vec2.hpp` | núcleo | vetor 2D, `lerp` |
| `engine/include/atom/math/Rect.hpp` | núcleo | retângulo alinhado aos eixos |
| `engine/include/atom/graphics/Color.hpp` | núcleo | cor RGBA de 8 bits |
| `engine/include/atom/graphics/Renderer.hpp` | núcleo (interface) | `clear`, `fillRect`, `drawRect`, `present` |
| `engine/include/atom/input/Keys.hpp`, `Input.hpp` | núcleo | teclas da engine e estado do teclado |
| `engine/include/atom/platform/Resolution.hpp` | núcleo | resolução lógica e os 6 presets |
| `engine/include/atom/platform/Platform.hpp` | núcleo (interface) | `Platform`, `PlatformConfig`, `createPlatform()` |
| `engine/include/atom/core/GameLoop.hpp` + `.cpp` | núcleo | o loop de passo fixo |
| `engine/include/atom/core/Game.hpp` + `src/app/Run.cpp` | aplicação | classe base `Game` e `atom::run()` |
| `platform/sdl3/src/Sdl3Platform.cpp` | backend SDL3 | janela, eventos, relógio |
| `platform/sdl3/src/Sdl3Renderer.hpp` + `.cpp` | backend SDL3 | desenho com `SDL_Renderer` |
| `examples/move_square/main.cpp` | exemplo | o quadrado que anda |
| `tests/...` | testes | game loop, input, resolução, matemática |

No CMake surgiram dois alvos novos: `atom_engine` (o que um jogo linka: `run()` + núcleo + backend) e o exemplo, controlado pela opção `ATOM_BUILD_EXAMPLES`.

## Como as peças se encaixam

O seu jogo só escreve `update` e `render`; o `atom::run()` cuida de janela, relógio, teclado e do ritmo do loop.

```mermaid
flowchart TD
    main["main()<br/>cria o Game e chama atom::run(game, config)"]
    subgraph run["atom::run() · src/app/Run.cpp"]
        plat["Platform<br/>pollEvents() e now(), a cada frame"]
        input["Input<br/>setKey() a cada evento de tecla<br/>endStep() depois de cada update"]
        loop["GameLoop<br/>advance(tempo do frame)"]
        upd["Game::update(dt, input)<br/>60 vezes por segundo"]
        rnd["Game::render(renderer, alpha)<br/>uma vez por frame"]
        ren["Renderer<br/>clear, fillRect, drawRect, present"]
    end
    main --> run
    plat -- teclas --> input
    plat -- tempo do frame --> loop
    input -- lê as teclas --> upd
    loop -- dt = 1/60 s --> upd
    loop -- alpha --> rnd
    rnd -- desenha --> ren
```

A cada frame, a plataforma entrega as teclas ao `Input` e o tempo ao `GameLoop`. O loop chama `update` quantas vezes o tempo pedir (sempre com o mesmo `dt`) e depois `render` uma vez, que desenha pelo `Renderer`. Só `Platform` e `Renderer` dependem da SDL: são as interfaces que o backend SDL3 implementa.

## Game loop com timestep fixo

O `GameLoop` separa o tempo da simulação do tempo da tela: o jogo sempre avança em passos de exatamente 1/60 s, e desenha uma vez por frame, seja o monitor de 60 Hz ou de 240 Hz.

Sem isso, um jogo que move o personagem "um pouco a cada frame" anda mais rápido em monitores mais rápidos, e a física (pulo, colisão) muda de comportamento conforme o FPS. Com passo fixo, a mesma entrada produz sempre o mesmo resultado.

O coração é `GameLoop::advance(frameTime)`, chamado uma vez por frame com o tempo real que passou:

```cpp
m_accumulator += std::clamp(frameTime, 0.0, maxFrameTime);

while (m_accumulator >= m_fixedDelta && steps < m_maxStepsPerFrame) {
    m_update(m_fixedDelta);        // sempre 1/60 s
    m_accumulator -= m_fixedDelta;
    ++steps;
}

m_render(m_accumulator / m_fixedDelta); // alpha entre 0 e 1
```

1. **Acumulador.** O tempo real entra num "cofre". Cada atualização gasta 1/60 s dele. Um frame de 1/120 s (monitor de 120 Hz) às vezes roda zero atualizações; um frame de 1/30 s roda duas.
2. **Alpha.** O que sobra no cofre, dividido pelo passo, diz quanto já andamos rumo à próxima atualização. Se sobrou meio passo, `alpha` = 0,5. O desenho usa isso para interpolar entre a posição anterior e a atual, e o movimento fica liso mesmo quando atualizações e frames não batem.
3. **Espiral da morte.** Se um frame demora muito (um breakpoint, arrastar a janela), o loop tentaria rodar centenas de atualizações para "alcançar" o tempo, deixando o frame seguinte ainda mais lento. Por isso o tempo de um frame é limitado a 5 passos (`maxStepsPerFrame`); nesse momento o jogo só fica em câmera lenta.
4. **Sem relógio próprio.** O `GameLoop` não lê o relógio: quem chama passa o tempo. Assim ele não depende de plataforma e dá para testar com tempos inventados.

O `atom::run()` em `src/app/Run.cpp` monta tudo isso: cria a plataforma, liga `update` ao `Game::update` (seguido de `input.endStep()`) e `render` ao `Game::render` (seguido de `renderer.present()`), e repete enquanto a janela estiver aberta:

```cpp
double previous = platform->now();
while (!game.quitRequested() && platform->pollEvents(input)) {
    const double current = platform->now();
    loop.advance(current - previous);
    previous = current;
}
```

## Input

A classe `Input` guarda quais teclas estão apertadas agora e quais estavam no passo anterior; comparar os dois estados dá o "acabou de apertar" e o "acabou de soltar".

| Função | Verdadeira quando | Uso típico |
| --- | --- | --- |
| `isDown(k)` | a tecla está segurada agora | andar enquanto segura a seta |
| `wasPressed(k)` | apertou desde o passo anterior | pular, abrir menu, atirar uma vez |
| `wasReleased(k)` | soltou desde o passo anterior | pulo variável (soltou cedo, pula menos) |
| `axis(neg, pos)` | devolve -1, 0 ou +1 | `axis(Key::Left, Key::Right)` vira a direção horizontal |

Três detalhes importam:

- **`endStep()` no fim de cada atualização.** É ele que copia o estado atual para o "anterior". O `run()` chama depois de cada `update`, não a cada frame. Por isso um aperto vale por exatamente uma atualização, mesmo que vários frames sejam desenhados antes dela, e nunca se perde.
- **Teclas da engine, não da SDL.** O jogo usa `atom::Key` (em `Keys.hpp`). O backend traduz o código nativo para essa lista, então o mesmo jogo funciona com um backend de console.
- **`releaseAll()` ao perder o foco.** Se você segura uma tecla e dá Alt+Tab, o sistema não avisa quando ela é solta. Sem isso a tecla ficaria "presa" ao voltar.

Limitação conhecida: um toque muito rápido (apertar e soltar dentro do mesmo frame, menos de 1/60 s) não é visto. Na prática isso quase não acontece com teclado; se virar problema, dá para guardar os eventos numa fila.

## Resolução lógica e escala inteira

O jogo desenha sempre numa tela imaginária de tamanho fixo, a resolução lógica, e o backend amplia essa imagem para a janela usando só múltiplos inteiros (2x, 3x, 4x). Assim cada pixel do jogo vira um quadrado perfeito de pixels reais e a pixel art não borra.

A resolução é escolhida por jogo, em `PlatformConfig::logicalResolution`, com os seis presets combinados (em `atom::resolutions`) ou qualquer valor livre:

| Preset | Tamanho | Proporção | Escala em 1080p | Escala em 1440p |
| --- | --- | --- | --- | --- |
| `Wide320` | 320 × 180 | 16:9 | 6x, tela cheia | 8x, tela cheia |
| `Wide480` | 480 × 270 | 16:9 | 4x, tela cheia | 5x, sobra borda |
| `Wide640` (padrão) | 640 × 360 | 16:9 | 3x, tela cheia | 4x, tela cheia |
| `Classic320` | 320 × 240 | 4:3 | 4x, borda em volta | 6x, altura cheia |
| `Classic480` | 480 × 360 | 4:3 | 3x, altura cheia | 4x, altura cheia |
| `Classic640` | 640 × 480 | 4:3 | 2x, borda em volta | 3x, altura cheia |

Outras peças da `Resolution`:

- `windowScale` (em `PlatformConfig`, padrão 2) define o tamanho inicial da janela: 640 × 360 vezes 2 abre uma janela de 1280 × 720. A janela pode ser redimensionada; a imagem é reescalada por inteiro e centralizada, com faixas pretas no que sobrar.
- `isWidescreen()` e `isClassic()` dizem se é 16:9 ou 4:3.
- `integerScaleFor(largura, altura)` calcula a maior escala inteira que cabe numa área. A SDL já faz essa conta sozinha na janela; a função existe para o jogo e para backends que não têm esse recurso, e é testada.

## Backend SDL3

O backend em `platform/sdl3/` é o único código que inclui `<SDL3/SDL.h>`; ele implementa `Platform` e `Renderer` e entrega tudo pela função `createPlatform()`.

**`Sdl3Platform` (em `Sdl3Platform.cpp`)**

- **Construtor:** chama `SDL_Init(SDL_INIT_VIDEO)`, cria janela e renderer com `SDL_CreateWindowAndRenderer` (tamanho = resolução lógica × `windowScale`, redimensionável), liga o VSync e ativa `SDL_SetRenderLogicalPresentation(..., SDL_LOGICAL_PRESENTATION_INTEGER_SCALE)`. Essa última chamada é o que faz a escala inteira com faixas pretas. Se algo falha, lança `std::runtime_error` com a mensagem da SDL, e o `run()` imprime o erro e devolve 1.
- **`pollEvents`:** esvazia a fila de eventos do sistema. Fechar a janela devolve `false`; tecla apertada ou solta vira `input.setKey(...)`, ignorando a repetição automática do sistema; perder o foco chama `input.releaseAll()`.
- **Scancodes:** as teclas são lidas pela posição física (`SDL_SCANCODE_W`), não pela letra impressa. WASD fica no mesmo lugar em teclado ABNT2, QWERTY americano ou AZERTY francês.
- **`now`:** `SDL_GetPerformanceCounter() / SDL_GetPerformanceFrequency()`, o relógio de alta precisão do sistema, em segundos.
- **Destrutor:** destrói renderer, janela e chama `SDL_Quit()`, na ordem inversa da criação. Como `Sdl3Platform` vive num `std::unique_ptr`, isso acontece sozinho quando o `run()` termina.

**`Sdl3Renderer` (em `Sdl3Renderer.cpp`)** é uma camada fina sobre o `SDL_Renderer`: `clear` vira `SDL_RenderClear`, `fillRect` vira `SDL_RenderFillRect`, `drawRect` vira `SDL_RenderRect` e `present` vira `SDL_RenderPresent`. As coordenadas já chegam em pixels lógicos, então não há conta nenhuma aqui. Texturas e sprites entram no próximo passo.

Um backend de console implementaria exatamente essas mesmas duas classes com o SDK dele, e o resto da engine e dos jogos não mudaria.

## O exemplo move\_square

Um jogo é uma classe que herda de `atom::Game` e implementa `update` e `render`; o `main` só escolhe a configuração e chama `atom::run()`.

```cpp
int main() {
    atom::PlatformConfig config;
    config.title = "Atom Engine - move the square";
    config.logicalResolution = atom::resolutions::Wide640; // troque por Classic480 etc.
    config.windowScale = 2;

    MoveSquare game(config.logicalResolution);
    return atom::run(game, config);
}
```

O `update` roda 60 vezes por segundo:

```cpp
void update(double dt, const atom::Input& input) override {
    if (input.wasPressed(Key::Escape)) quit();

    m_previous = m_position;                        // guarda para interpolar

    atom::Vec2 direction{input.axis(Key::Left, Key::Right) + input.axis(Key::A, Key::D),
                         input.axis(Key::Up, Key::Down) + input.axis(Key::W, Key::S)};
    direction = direction.normalized();             // diagonal não fica mais rápida

    m_position += direction * (kSpeed * static_cast<float>(dt));  // 120 px/s
    // ...e limita a posição para o quadrado não sair da tela
}
```

- **Velocidade × dt.** A velocidade está em pixels por segundo (120) e é multiplicada pelo passo (1/60 s): 2 pixels por atualização. Mudar o passo do loop não muda a velocidade do jogo.
- **Normalização.** Segurando direita e baixo, a direção seria (1, 1), de comprimento 1,41. Normalizar deixa o comprimento 1, senão andar na diagonal seria 41% mais rápido.
- **`m_previous`.** Antes de mover, a posição atual vira a anterior. É o que o `render` usa para interpolar.

O `render` roda uma vez por frame:

```cpp
void render(atom::Renderer& renderer, double alpha) override {
    renderer.clear({24, 26, 33, 255});                      // fundo
    renderer.drawRect({0, 0, largura, altura}, {70, 76, 92, 255}); // contorno da tela lógica
    const atom::Vec2 drawn = atom::lerp(m_previous, m_position, static_cast<float>(alpha));
    renderer.fillRect({drawn.x, drawn.y, kSize, kSize}, {255, 196, 0, 255});
}
```

O quadrado é desenhado entre a posição anterior e a atual, na proporção `alpha`. Num monitor de 144 Hz isso gera posições intermediárias entre as atualizações, e o movimento não "engasga". O `present()` não aparece aqui porque o `run()` já chama depois do `render`.

## Testes e como rodar no Windows

São 22 casos de teste (65 verificações), todos passando no GCC 13 e no Clang 18 com avisos tratados como erro. O CI valida também Windows (MSVC) e macOS a cada PR.

| Arquivo | Casos | O que garante |
| --- | --- | --- |
| `tests/core/GameLoopTests.cpp` | 7 | espera um passo inteiro antes de atualizar, passa sempre o mesmo `dt`, desenha uma vez por frame com o `alpha` certo, limita frames longos, ignora tempo negativo, conta os passos, corrige argumentos inválidos |
| `tests/input/InputTests.cpp` | 5 | aperto e soltura valem por um passo, aperto não se perde entre frames, `axis`, `releaseAll` |
| `tests/platform/ResolutionTests.cpp` | 5 | presets 16:9 e 4:3, padrão 640 × 360, escala inteira, resoluções inválidas |
| `tests/math/VectorTests.cpp` | 4 | contas de `Vec2`, normalização, `lerp`, bordas e centro de `Rect` |
| `tests/core/VersionTests.cpp` | 1 | versão (já existia) |

O exemplo não tem teste automático porque precisa de janela, mas foi executado com o driver de vídeo "offscreen" da SDL por 2 segundos e abriu e rodou sem travar.

Para rodar no Windows com o VS Code (extensões *C/C++* e *CMake Tools*):

1. Abra a pasta do projeto no VS Code e escolha o kit do Visual Studio (amd64).
2. No VS Code, CMake Tools: *Configure* e depois *Build* (F7).
3. Escolha o alvo `atom_example_move_square` em *Launch* (ícone de play na barra de status) e rode. Setas ou WASD movem o quadrado, Esc fecha.
4. Para trocar a resolução, mude `config.logicalResolution` no `main.cpp` e compile de novo.

Os testes aparecem no painel *Testing* do VS Code, ou rodam com `ctest --test-dir build -C Debug` no terminal.
