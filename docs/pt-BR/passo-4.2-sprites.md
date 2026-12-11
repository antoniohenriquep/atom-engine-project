# Passo 4.2 explicado: sprites

_Última atualização: 2026-12-10_

## Resumo

A engine agora carrega imagens PNG e desenha pedaços delas na tela. O quadrado do exemplo `move_square` virou um personagem de pixel art de 16 × 16 que olha para a direção em que anda. Compila sem avisos no GCC 13 e no Clang 18 e os 35 testes passam (13 novos).

| Arquivo | Camada | O que tem |
| --- | --- | --- |
| `engine/include/atom/graphics/Texture.hpp` | núcleo | `TextureHandle` e `Flip` |
| `engine/include/atom/graphics/Renderer.hpp` | núcleo (interface) | ganhou `loadTexture`, `textureSize`, `destroyTexture`, `drawTexture` |
| `engine/include/atom/graphics/SpriteSheet.hpp` + `src/graphics/SpriteSheet.cpp` | núcleo | divide uma imagem em quadros iguais |
| `engine/include/atom/graphics/Sprite.hpp` + `src/graphics/Sprite.cpp` | núcleo | `Sprite` e `drawSprite()` |
| `engine/include/atom/core/Game.hpp` + `src/app/Run.cpp` | aplicação | `start()` agora recebe o `Renderer` |
| `platform/sdl3/src/Sdl3Renderer.hpp` + `.cpp` | backend SDL3 | carrega PNG e desenha texturas |
| `cmake/AtomAssets.cmake` | build | `atom_copy_assets()`: copia a pasta de assets para junto do executável |
| `examples/move_square/assets/hero.png` | exemplo | o personagem: 3 quadros de 16 × 16 |
| `examples/move_square/main.cpp` | exemplo | o personagem que anda |
| `tests/graphics/...` | testes | `SpriteSheet`, `drawSprite` e um `Renderer` falso |

A branch tem um commit por parte, na ordem em que foram construídas, e cada commit compila e passa nos testes sozinho.

## Conceitos novos

- **Superfície (surface):** a imagem decodificada, com os pixels na memória do processador (RAM).
- **Textura:** a imagem já enviada para a placa de vídeo, pronta para ser desenhada rápido. Quem cria e guarda as texturas é o `Renderer`.
- **Handle:** um número que identifica uma textura. O jogo guarda só esse número.
- **Sprite sheet:** uma imagem com vários quadros do mesmo tamanho lado a lado. Um arquivo só em vez de um por pose.
- **Sprite:** "desenhe este pedaço desta textura, espelhado ou não".

O caminho de uma imagem, do disco até a tela:

```mermaid
flowchart LR
    png["hero.png<br/>no disco"] -- "SDL_LoadPNG" --> surf["SDL_Surface<br/>pixels na RAM"]
    surf -- "SDL_CreateTextureFromSurface" --> tex["SDL_Texture<br/>na placa de vídeo"]
    tex -- "guardada no mapa do Sdl3Renderer" --> handle["TextureHandle{1}<br/>o que o jogo recebe"]
    handle -- "drawSprite → drawTexture" --> tela["tela"]
```

## TextureHandle: um número em vez de um ponteiro

```cpp
struct TextureHandle {
    std::uint32_t id = 0;
    constexpr bool isValid() const { return id != 0; }
};
```

O núcleo não pode conhecer `SDL_Texture`, senão deixaria de compilar sem a SDL (e um backend de console usaria outro tipo). Então o `Renderer` devolve só um número, e o backend guarda um mapa `número → SDL_Texture*`. O número 0 significa "nenhuma textura": é o valor de um handle vazio e o que `loadTexture()` devolve quando falha.

Uma vantagem extra: um handle de uma textura já destruída não aponta para memória liberada. O backend simplesmente não encontra o número e não desenha nada.

`Flip` diz se a imagem é espelhada na horizontal, na vertical ou nos dois. Desenhar o personagem virado para a direita e espelhar para a esquerda economiza metade da arte.

## SpriteSheet: qual retângulo é o quadro N

Os quadros são numerados da esquerda para a direita e de cima para baixo, começando em 0:

```
+---+---+---+
| 0 | 1 | 2 |
+---+---+---+
| 3 | 4 | 5 |
+---+---+---+
```

O quadro N fica na coluna `N % colunas` e na linha `N / colunas`, e o retângulo dele começa em `(coluna × largura, linha × altura)`. É só isso: `SpriteSheet` não sabe nada de texturas, então dá para testar sem janela.

Há dois jeitos de criar:

- `SpriteSheet(16, 16, 3, 1)`: quadros de 16 × 16, 3 colunas, 1 linha. É o que o exemplo usa.
- `SpriteSheet::fromImageSize(48, 16, 16, 16)`: calcula colunas e linhas a partir do tamanho da imagem, ignorando sobras que não formam um quadro inteiro.

O primeiro jeito é o recomendado, porque não depende da imagem ter carregado. Se o PNG faltar, os quadros continuam com 16 × 16 e o quadrado magenta (abaixo) aparece no tamanho certo. Com o segundo, a imagem faltando teria tamanho 0 e nada apareceria.

Pedir um quadro fora do intervalo (−1, 99) devolve o quadro válido mais próximo, em vez de ler lixo.

## Sprite e drawSprite

```cpp
struct Sprite {
    TextureHandle texture;
    Rect source; // pedaço da imagem, em pixels da imagem
    Flip flip;
};

void drawSprite(Renderer& renderer, const Sprite& sprite, Vec2 position);
```

`Sprite` é só dados, barato de copiar; o exemplo monta um novo a cada frame. `drawSprite` desenha o sprite no tamanho original com o canto superior esquerdo em `position`, e faz duas coisas a mais:

1. **Arredonda a posição para o pixel lógico inteiro.** Com a interpolação, a posição quase sempre é fracionária (por exemplo, 100,37). Pixel art desenhada "entre pixels" treme ou fica borrada; arredondando, cada pixel da arte cai exatamente num pixel da tela lógica.
2. **Mostra um quadrado magenta se a textura não carregou.** O jogo continua rodando e o erro fica óbvio na tela, além da mensagem no console. Magenta é a convenção de "textura faltando" em muitas engines porque quase nunca aparece em arte de verdade.

Essa lógica fica no núcleo, e não no backend, para valer igual para qualquer backend e poder ser testada.

## Texturas no backend SDL3

Esta é a única parte que usa a SDL. `Sdl3Renderer::loadTexture` faz:

1. **Resolve o caminho.** Caminhos relativos começam na pasta do executável (`SDL_GetBasePath()`), e não na "pasta atual", que muda conforme o jogo é aberto (duplo clique, terminal, VS Code). Assim `"assets/hero.png"` sempre funciona.
2. **`SDL_LoadPNG`** lê e decodifica o arquivo numa superfície. Esse suporte a PNG chegou na SDL 3.4, então não precisamos da biblioteca SDL_image.
3. **`SDL_CreateTextureFromSurface`** envia os pixels para a placa de vídeo. A superfície é liberada logo depois.
4. **Filtro nearest** (`SDL_SCALEMODE_NEAREST`): ao ampliar, cada pixel vira um bloco sólido em vez de ser misturado com os vizinhos. É o que mantém a pixel art nítida.
5. **Transparência** (`SDL_BLENDMODE_BLEND`): usa o canal alfa do PNG, então o fundo do personagem não aparece.
6. Guarda a textura no mapa com o próximo número livre e devolve o handle.

`drawTexture` procura o número no mapa e chama `SDL_RenderTextureRotated` com ângulo 0. O nome engana: é a função da SDL que aceita espelhamento, e com ângulo 0 nada gira.

**Quem libera as texturas:** o destrutor do `Sdl3Renderer` destrói todas. A ordem importa, porque uma textura precisa ser destruída antes do `SDL_Renderer` que a criou, e o `Sdl3Platform` já destrói o `Sdl3Renderer` primeiro. `destroyTexture()` existe para liberar antes disso, se um jogo quiser trocar de fase, por exemplo.

Quem usa `ATOM_USE_SYSTEM_SDL3` agora precisa da SDL 3.4 ou mais nova; o CMake confere isso.

## Game::start recebe o Renderer

```cpp
virtual void start(Renderer& renderer) {}
```

Para carregar uma textura é preciso um `Renderer`, e ele só existe depois que a janela abre. O `start()` já era chamado nesse momento, então passou a receber o `Renderer`. É o lugar certo para carregar os assets do jogo.

## Assets no build

O executável procura `assets/hero.png` na própria pasta, então a pasta `assets` precisa estar ao lado dele. A função `atom_copy_assets()` em `cmake/AtomAssets.cmake` faz essa cópia a cada build:

```cmake
atom_copy_assets(atom_example_move_square ${CMAKE_CURRENT_SOURCE_DIR}/move_square/assets)
```

Ela cria um alvo auxiliar que roda `cmake -E copy_directory`, e o exemplo depende dele. Por isso, editar o PNG e apertar F7 já atualiza a cópia, mesmo sem mudar código. Um jogo seu usa a mesma linha com o nome do alvo dele.

## O exemplo

`hero.png` tem 48 × 16 pixels com 3 quadros: de frente (0), de costas (1) e de lado, olhando para a direita (2). A arte foi feita para este repositório e segue a mesma licença MIT.

Depois de calcular a direção do movimento, `updateFacing` escolhe o quadro:

- andando para os lados: quadro 2, espelhado se for para a esquerda;
- só para cima: quadro 1; só para baixo: quadro 0;
- parado: mantém o último.

No `render`, o exemplo monta o `Sprite` com o quadro atual e chama `drawSprite` com a posição interpolada.

## Testes e como rodar

São 35 casos de teste (108 verificações). Os 13 novos:

| Arquivo | Casos | O que garante |
| --- | --- | --- |
| `tests/graphics/SpriteSheetTests.cpp` | 7 | grade de quadros, numeração, coluna e linha, quadros não quadrados, limites, `fromImageSize`, tamanhos inválidos |
| `tests/graphics/SpriteTests.cpp` | 6 | handle 0 é inválido, retângulo de origem e destino, arredondamento da posição, espelhamento, quadrado magenta, sprite a partir de um `SpriteSheet` |

Os testes de `drawSprite` usam o `FakeRenderer` (`tests/graphics/FakeRenderer.hpp`): um `Renderer` que não desenha nada, só anota as chamadas. Assim o teste confere "pediu para desenhar este pedaço, neste lugar, espelhado" sem abrir janela. É a vantagem de o núcleo falar com uma interface.

O carregamento do PNG em si não tem teste automático, porque precisa de placa de vídeo. Ele foi conferido rodando o exemplo numa tela virtual: o personagem aparece, e sem o `hero.png` aparece o quadrado magenta com a mensagem `atom: could not load texture 'assets/hero.png'` no console.

Para rodar no Windows, é o mesmo do passo 4.1: F7 para compilar, `atom_example_move_square` como alvo e Shift+F5. Para testar o quadrado magenta, renomeie `build/.../assets/hero.png` e rode de novo.

## Decisões deste passo

- [x] **PNG direto pela SDL 3.4** (`SDL_LoadPNG`), sem SDL_image. O plano original dizia "só BMP"; a SDL 3.4 tornou isso desnecessário.
- [x] **Filtro nearest** como padrão para todas as texturas.
- [x] **Posição arredondada** para o pixel lógico inteiro em `drawSprite`.
- [x] **Textura faltando** vira um quadrado magenta e uma mensagem no console, sem derrubar o jogo.
- [x] **Texturas pertencem ao `Renderer`**; `destroyTexture()` é opcional.
- [x] **Sem animação ainda**: o exemplo troca o quadro pela direção. Animação por tempo vem num passo próprio.

## O que vem depois

O passo 4.3 é o tilemap: uma grade de blocos lida de um arquivo de texto e desenhada com o mesmo `SpriteSheet`, junto com uma câmera para mapas maiores que a tela.
