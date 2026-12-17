# Seminário: o que foi feito e como funciona

Este documento explica tudo o que a versão do grupo acrescentou ao jogo das aulas: o que é cada coisa, em que arquivo está e qual é a ideia de Computação Gráfica por trás. A ideia é que qualquer integrante consiga apresentar e responder perguntas sobre qualquer parte.

Para os detalhes, cada arquivo de `novo/` tem comentários longos no próprio código. Este documento é o mapa; os comentários são o aprofundamento.

---

## 1. Como o código está organizado

O jogo das aulas continua em `mine.c`. Todo o código novo está em arquivos próprios, na pasta `novo/`:

| Arquivo | Assunto |
|---|---|
| `jogo.h` | Constantes, tipos (`Pedaco`, `Inimigo`, `EstadoJogo`...) e protótipos que todos os arquivos compartilham |
| `novo/blocos.c` | Tabela dos tipos de bloco novos e as páginas da barra |
| `novo/bioma.c` | Deserto, lagos congelados, lava, ouro, plantas novas e a tecla J |
| `novo/lava.c` | Shader GLSL da lava |
| `novo/tochas.c` | Luzes pontuais das tochas |
| `novo/vida.c` | Dano, queda, cacto, lava e o véu vermelho |
| `novo/telas.c` | Telas de morte e de vitória, e os avisos curtos |
| `novo/ferramentas.c` | Quebra com tempo, rachaduras, picareta, espada, arco e a mão |
| `novo/inimigos.c` | Sorteio do tipo de inimigo e o que os inimigos novos têm em comum |
| `novo/arqueiro.c` | Arqueiro e flechas |
| `novo/explosivo.c` | Explosivo e explosão (a explosão serve também ao TNT) |
| `novo/tnt.c` | TNT aceso: pavio, pisca, explosão e reação em cadeia |
| `novo/objetivo.c` | Altar, entrega do ouro e a linha do objetivo no HUD |
| `novo/chefe.c` | Invocação pelo T de basalto, o totem de basalto (o chefe) e as bolas de fogo |
| `novo/efeitos.c` | Partículas e sons novos |
| `ferramentas/gera_atlas.py` | Desenha as texturas novas no `atlas.ppm` |
| `ferramentas/gera_sons.py` | Sintetiza os 12 sons novos |
| `Makefile` | Compila `mine.c` e `novo/*.c` juntos |

### Como o código novo se liga ao das aulas

- **`jogo.h`**: antes, o topo do `mine.c` tinha todas as constantes e declarações. Esse bloco foi movido para o `jogo.h`, que o `mine.c` e todos os arquivos de `novo/` incluem. Assim, todos conhecem os mesmos tipos e funções.
- **Ganchos**: no `mine.c` entraram só chamadas curtas para as funções novas, cada uma marcada com o comentário `seminário`. Para ver todas: `grep -n "seminário" mine.c`. Exemplo: em `atualizaInimigo`, a primeira linha é `if (atualizaInimigoNovo(e, dt)) return;`. Se o inimigo é arqueiro ou explosivo, o código novo cuida dele; se é zumbi, segue o código das aulas sem mudança.
- **`static` removido**: algumas funções do `mine.c` (`caixa`, `membro`, `emitir`, `tocar`, `escreve`, `criaPrograma`...) eram `static`, isto é, visíveis só dentro do `mine.c`. Elas perderam o `static` para os arquivos novos poderem chamá-las.
- **Padrão "default chama o novo"**: as funções do `mine.c` que respondem algo por tipo de bloco (`celulaDaFace`, `nomeDoTipo`, `corBloco`, `aplicaMaterial`...) têm um `switch` com os tipos das aulas. No `default`, elas agora perguntam ao `novo/blocos.c`. Os tipos novos ficam todos numa tabela só, em vez de espalhados pelo `mine.c`.

### Onde o `mine.c` foi tocado, por assunto

São cerca de 110 linhas marcadas `seminário`. Agrupadas:

| Assunto | Ganchos no `mine.c` |
|---|---|
| Blocos novos | `celulaDaFace`, `passadaDoBloco`, `nomeDoTipo`, `corBloco`, `aplicaMaterial`, som por material e `converteRGBA` (alfa do gelo) perguntam ao `novo/blocos.c` no `default`; `blocoSolido` e a mira usam `blocoAtravessavel` e `ehLiquido` |
| Plantas e tocha | os testes `tipo == PLANTA` viraram `ehPlanoCruzado(tipo)`; a tocha é desenhada sem iluminação |
| Mundo | `alturaDoTerreno`, a coluna, os líquidos e a vegetação chamam `novo/bioma.c`; `altarEm` no cenário fixo |
| Desenho | 4ª display list por pedaço (lava), `desenhaLava`, `desenhaRachadura`, `desenhaFlechas`, `desenhaBolasDeFogo`, `desenhaTNTAceso`, a mão em primeira pessoa, as luzes das tochas |
| Inimigos | `sorteiaTipoInimigo` ao surgir; despacho em `atualizaInimigo` e `desenhaInimigo`; caixa por inimigo (`larguraDoInimigo`, `alturaDoInimigo`) na mira, no contato e ao colocar bloco; `inimigoQueSome` de dia; `inimigoDerrotado` ao morrer |
| Barra e edição | `tiposItens` virou ponteiro; teclas 0 e B; espaço vazio; ferramentas não são colocadas; `usaAltar` e `verificaInvocacao` em `colocaBlocoMirado`; quebrar com tempo (`comecaQuebra`, `atualizaQuebra`); `atualizaTNT` a cada quadro |
| Vida e telas | `danoAoJogador` no contato; dano de queda, cacto e lava; estados `ESTADO_MORTO` e `ESTADO_VITORIA` nos menus; véu vermelho, avisos e HUD do objetivo |
| Efeitos | tipos de partícula novos em `emitir` e na atualização; mistura aditiva; o loop do som da lava |
| Teclas e instruções | J, B e 0 no teclado e na tela de instruções |
| Visibilidade | `static` removido de `caixa`, `membro`, `emitir`, `tocar`, `criaPrograma`... |

**Pergunta provável:** *Por que não dividir o `mine.c` inteiro em arquivos?*
Para deixar claro o que é do grupo e o que veio das aulas, e para não arriscar quebrar o que já funcionava. Tudo o que é novo está em `novo/`, e cada ponto em que o jogo antigo foi tocado está marcado.

---

## 2. Blocos novos (9, com 1 transparente)

**Arquivos:** `novo/blocos.c`, `ferramentas/gera_atlas.py`

> **Como ver no jogo:** aperte **B** para a página 2 da barra e coloque com o botão direito o arenito (tecla 4), o cacto (5), a lava (6), o ouro (7), o altar (8) e o gelo (9). Na página 3 (**B** de novo), o basalto (tecla 4), a cabeça de pedra (5) e o TNT (6). Para ver a transparência, coloque o gelo sobre a água do lago perto do início e olhe através dele. No mundo, o arenito, o cacto, a lava e o ouro aparecem no deserto (tecla **J**), e o altar fica a poucos passos do início (tecla **H**).

O requisito pede 6; o grupo fez 9. Os 6 primeiros aparecem no mundo e no objetivo do ouro; o basalto e a cabeça são as peças da invocação do totem (seção 9); o TNT explode (seção 4). Fora esses, a **tocha** (seção 3) e as **3 plantas** (seção 6) também são tipos novos.

| Bloco | Detalhe |
|---|---|
| Arenito | Camada do deserto, abaixo da areia |
| Cacto | Fere quem encosta |
| Lava | Desenhada com shader próprio; fere quem entra |
| Minério de ouro | Só quebra com a picareta; é o item do objetivo |
| Altar | Recebe o ouro; não pode ser quebrado; a textura mostra quantos ouros já foram entregues |
| **Gelo** | **Semitransparente**: deixa ver a água por baixo |
| Basalto | Pedra escura em colunas; 4 formam o T da invocação |
| Cabeça de pedra | Rosto de totem com olhos em brasa, nos 4 lados; 3 em cima do T acordam o totem |
| TNT | Clique com o botão esquerdo acende o pavio; explode em 3 s e acende os TNT vizinhos |

Todos os tipos novos, com o número de cada um (`novo/blocos.h`):

| Número | Tipo | Como é desenhado |
|---|---|---|
| 24 a 29 | Arenito, cacto, lava, minério de ouro, altar, gelo | Cubo (a lava com shader, o gelo translúcido) |
| 30 | Tocha | Planos cruzados, sem iluminação |
| 31 a 33 | Arbusto seco, flor vermelha, cogumelo | Planos cruzados |
| 34, 35 | Picareta, espada | Só na mão e na barra, nunca no mundo |
| 38 | Arco | Só na mão e na barra |
| 36, 37 | Basalto, cabeça de pedra | Cubo |
| 39 | TNT | Cubo; aceso, vira um objeto à parte que pisca e incha |

Os tipos das aulas vão de 0 a 23, então os novos continuam do 24. `NUM_TIPOS` (o tamanho dos vetores indexados pelo tipo, como `contagem[]`) passou a 40.

### Atlas de texturas
O atlas das aulas tinha 4 × 4 células de 16 px (64 × 64). Não cabia mais nada, então ele passou a 8 × 8 (128 × 128). A constante `CELULAS_POR_LADO` foi de 4 para 8. O script `gera_atlas.py` copia as 11 células antigas sem mudar nenhum pixel e desenha as novas: arenito, cacto, lava, ouro, altar (com 7 variações que mostram o ouro entregue), gelo, tocha, as plantas, a picareta, a espada, 3 estágios de rachadura, o arco, para o totem o basalto e a cabeça de pedra, e o TNT (lado e topo). São 44 das 64 células.

### Transparência do gelo
O canal alfa vem da conversão do atlas (`converteRGBA` no `mine.c`). A célula do gelo recebe alfa `ALFA_GELO = 170`, cerca de 67% opaco. O gelo é desenhado na **passada translúcida**: os blocos semitransparentes são desenhados depois dos opacos, ordenados do mais distante ao mais próximo, com mistura `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` (cor final = α · cor do gelo + (1 − α) · o que está atrás).

**Pergunta provável:** *Por que os transparentes são desenhados por último e ordenados?*
A mistura usa a cor que já está no buffer. Se o gelo fosse desenhado antes da água atrás dele, não haveria nada para misturar, e o teste de profundidade ainda impediria a água de aparecer depois.

### Tabela dos tipos novos
Em `novo/blocos.c`, cada tipo novo tem uma linha da tabela com: célula do topo, do lado e da base no atlas, passada de desenho, se é plano cruzado, se o personagem atravessa, nome, som e cor das partículas. Funções como `celulaDaFaceNova`, `blocoAtravessavel` e `nomeDoTipoNovo` só leem essa tabela.

### Barra de itens
A barra tem 10 espaços (teclas 1 a 9 e 0) e 3 páginas, trocadas em ciclo pela tecla **B**:

| Página | Conteúdo |
|---|---|
| 1 | Os blocos das aulas e a flor amarela |
| 2 | Picareta, espada, arco, arenito, cacto, lava, minério de ouro, altar, gelo e tocha |
| 3 | Arbusto seco, flor vermelha, cogumelo, basalto, cabeça de pedra e TNT |

O jogo começa com 5 de cada bloco novo (`ITENS_INICIAIS` em `novo/blocos.h`), inclusive o minério de ouro: os 5 iniciais já bastam para o objetivo (um por clique no altar), e o ouro do deserto serve para mostrar a mineração. A picareta, a espada e o arco começam com 1 (as flechas não acabam).

Como funciona: `tiposItens`, no `mine.c`, deixou de ser um vetor e virou um **ponteiro** para o vetor da página atual. Todo código que lê `tiposItens[i]` continua igual (em C, `ponteiro[i]` e `vetor[i]` são a mesma conta); trocar de página é só apontar para outro vetor. Um espaço com `VAZIO` não desenha ícone e não coloca nada.

**Colocar um bloco gasta 1 da contagem** (`CONSOME_ITENS 1` no `jogo.h`; nas aulas era 0, blocos ilimitados). As ferramentas não se gastam.

---

## 3. Bloco que emite luz: a tocha

**Arquivo:** `novo/tochas.c`

> **Como ver no jogo:** aperte **N** para a noite, escolha a tocha (página 2, tecla 0) e coloque algumas no chão e numa parede. Os blocos em volta ficam alaranjados, a luz tremula, e brasas sobem da chama. Coloque 5 ou mais tochas: só as 4 mais próximas iluminam; andando, a luz "passa" de uma para outra.

A tocha é desenhada como planta (planos cruzados) e **sem iluminação**, para aparecer acesa mesmo no escuro. A luz que ela joga nos blocos em volta usa as luzes do OpenGL.

### Por que só 4 tochas acendem
O pipeline fixo tem um número fixo de luzes: `GL_LIGHT0` a `GL_LIGHT7`, e cada uma é calculada para todo vértice desenhado. O jogo já usa `GL_LIGHT0` (sol ou lâmpada). Usamos `GL_LIGHT1` a `GL_LIGHT4` para as **4 tochas mais próximas** do personagem.

A cada 200 ms, o código percorre os blocos dos pedaços próximos e guarda as 4 tochas mais próximas num vetor ordenado pela distância (ordenação por inserção: cada tocha achada entra no lugar certo e empurra as mais distantes).

### Luz pontual e atenuação
- Posição com **w = 1**: luz num ponto (com w = 0 seria uma direção, como o sol).
- A posição é passada **depois do `gluLookAt`**, porque `glLightfv(GL_POSITION)` passa pela matriz MODELVIEW; assim a luz fica presa ao mundo.
- **Atenuação**: a intensidade a uma distância d é multiplicada por

  ```
  1 / (c + l·d + q·d²)      com c = 1, l = 0,22, q = 0,20
  ```

  A 1 bloco, 0,70; a 3 blocos, 0,29; a 6 blocos, 0,10. O termo quadrático faz a luz cair como 1/d², como uma luz real.
- Cor laranja, sem componente ambiente (senão clarearia o mundo todo).
- **Tremulação**: a intensidade oscila com a soma de dois senos de frequências não múltiplas (13 e 7,3), com fase diferente por tocha.

**Pergunta provável:** *Por que a luz no chão sai "quadriculada"?*
A iluminação do pipeline fixo é calculada nos **vértices** (Gouraud) e interpolada no meio da face. Cada face tem 1 bloco de lado, então o brilho de cada quadrado vem só dos seus 4 cantos. Iluminação por pixel exigiria um shader para todos os blocos.

---

## 4. Inimigos novos: arqueiro e explosivo (e o TNT)

**Arquivos:** `novo/inimigos.c`, `novo/arqueiro.c`, `novo/explosivo.c`

> **Como ver no jogo:** aperte **N** para a noite e espere: os inimigos surgem em volta do personagem, sorteados entre zumbi, arqueiro e explosivo. O **arqueiro** fica a distância e atira flechas que fazem uma curva no ar (ande de lado para vê-las passar). O **explosivo** corre até você; perto, para, pisca em branco cada vez mais rápido, incha e explode, abrindo uma cratera. Afaste-se durante o pavio para ver o pavio apagar.

São os 2 do requisito; surgem à noite, sorteados no lugar do zumbi. Há ainda um terceiro inimigo novo, o **totem de basalto**, que não surge sozinho: é invocado pelo jogador (seção 9).

### O que mudou na estrutura
`Inimigo` ganhou `tipo`, `estado` e `temporizador`. Ao surgir à noite, `sorteiaTipoInimigo` decide o tipo (30% arqueiro, 25% explosivo, o resto zumbi). `atualizaInimigoNovo` e `desenhaInimigoNovo` despacham pelo tipo (`TIPO_ARQUEIRO`, `TIPO_EXPLOSIVO` e `TIPO_CHEFE`); o zumbi continua com o código das aulas. Os inimigos novos usam a mesma física do zumbi (`moveInimigo`: gravidade, colisão e recuo).

### Arqueiro
- **Comportamento:** mantém distância. Longe (mais de 11 blocos), aproxima-se; perto (menos de 6), recua de frente para o personagem; entre os dois, para e mira. Atira a cada 2,2 s, se o personagem estiver a até 16 blocos e à vista (`linhaDeVisao` anda pela reta em passos de 0,25 bloco procurando bloco sólido).
- **Mira balística** (a parte para saber explicar): a flecha sai com velocidade v e cai com gravidade g. Para acertar um alvo a uma distância horizontal d e uma altura h, o ângulo de tiro θ sai da equação do movimento:

  ```
  tan θ = ( v² − √( v⁴ − g·(g·d² + 2·h·v²) ) ) / (g·d)
  ```

  Se o que está dentro da raiz é negativo, o alvo está fora de alcance. Há duas soluções (o sinal de ±); usamos a do "−", o tiro baixo e direto. Um pequeno erro sorteado no ângulo (±1,7°) deixa desviar andando.
- **Flechas:** a cada quadro, `vy -= g·dt` e a posição avança. O movimento é dividido em **subpassos** de no máximo 0,2 bloco: uma flecha rápida poderia atravessar um bloco ou o personagem entre dois quadros (tunelamento). Ao bater num bloco, ela fica presa por 1,5 s; ao acertar o personagem, tira 3 de vida.
- **Desenho da flecha:** duas rotações calculadas da velocidade: yaw = atan2(vx, −vz) e pitch = atan2(vy, velocidade horizontal). Na descida da parábola, ela aponta para baixo sozinha.
- **Animação:** o braço puxa a corda nos últimos 0,8 s da recarga.

### Explosivo
- **Máquina de estados** com dois estados:

  ```
              perto (< 2,2)
  PERSEGUINDO ──────────────► PAVIO_ACESO ── 1,5 s ──► explode
       ▲                          │
       └──────────────────────────┘
           o personagem fugiu (> 4,5)
  ```

  As duas distâncias são diferentes de propósito (**histerese**). Com um limite só, o personagem parado bem na borda faria o pavio acender e apagar a cada quadro.
- **Explosão:**
  1. **Cratera**: some todo bloco cujo centro está a até 2,6 blocos do centro da explosão (teste `dx² + dy² + dz² ≤ R²`). Cada bloco apagado passa por `registraAlteracao`, como o que o jogador quebra, então a cratera continua lá quando o pedaço é descartado e gerado de novo. Água, lava, o altar e o fundo do mundo ficam intactos.
  2. **Dano com queda linear**: `dano = 16 · (1 − d / 5)`. A 1 bloco, 13; a 3, 7; a 5, 0. O personagem é jogado para cima.
  3. Outros inimigos perto também levam dano e são empurrados.
- **Desenho e avisos visuais:** o corpo é montado com caixas em hierarquia (patas que giram no quadril, em pares diagonais com fases opostas, como num trote). Com o pavio aceso:
  - **pisca** entre a cor normal e branco, com frequência que sobe de 8 para 20 Hz. A fase é a **integral** da frequência, para o pisca não dar saltos;
  - **incha** até 25%: o corpo é escalado em volta do próprio centro (translada o centro para a origem, escala, devolve: a ordem das transformações da semana 3);
  - solta faíscas, e o brilho em cima fica mais forte.

### TNT

**Arquivos:** `novo/tnt.c` (o pavio e o desenho), `novo/explosivo.c` (a explosão, a mesma do explosivo)

> **Como ver no jogo:** **B** duas vezes (página 3), tecla **6**, coloque um TNT com o botão direito. Clique nele com o botão **esquerdo**: o bloco começa a piscar e inchar, solta faíscas e o chiado do pavio, e em 3 s explode. Para a **reação em cadeia**, coloque uma fileira de TNT, um ao lado do outro, e acenda só o da ponta. O TNT também acende se uma explosão (do explosivo ou de outro TNT) ou uma bola de fogo do totem o atingir.

- **Aceso, o TNT deixa de ser bloco.** Ao acender, `acendeTNT` tira o bloco do mundo (com `registraAlteracao`) e o põe numa lista de até 16 TNT acesos, com posição e tempo de pavio. Motivo: o bloco fica gravado na display list do pedaço, e regravar o pedaço a cada quadro só para piscar seria caro. Como objeto à parte, ele é desenhado sozinho com `caixa(TNT, ...)`, e o pedaço só é regravado uma vez.
- **Pisca e incha**, como o explosivo: a frequência do pisca sobe de 3 para 12 Hz à medida que o pavio acaba, e o cubo cresce até 15% em volta do próprio centro (translada, escala, devolve).
- **A explosão é a mesma do explosivo.** O código da explosão virou a função pública `explosaoEm(x, y, z, raio, fonte)`; o explosivo chama com raio 2,6, o TNT com 3,2. A cratera, o dano com queda linear e as partículas são os mesmos.
- **Reação em cadeia.** Quando a cratera encontra um TNT, em vez de apagá-lo, chama `acendeTNT` com **pavio curto** (0,5 s em vez de 3 s). Então os TNT vizinhos explodem um depois do outro, em onda, e não todos no mesmo quadro. O TNT que explode sai da lista **antes** de chamar `explosaoEm`, para a lista poder receber os que essa explosão acendeu.

---

## 5. Bioma procedural: o deserto

**Arquivo:** `novo/bioma.c`

> **Como ver no jogo:** aperte **J**: o personagem vai ao deserto mais próximo. Olhe a borda do deserto: o terreno desce em rampa das colinas para as dunas, sem degrau. Os lagos congelados aparecem nas regiões frias, longe do deserto. Para mostrar que a geração é determinística, rode `./mine 35` duas vezes: o mesmo deserto no mesmo lugar.

### Um segundo ruído: a temperatura
O relevo das aulas vem de um ruído de valor lido no canal do terreno. O bioma vem de um **segundo ruído, independente**, lido em outro canal da função de espalhamento `espalha(x, z, canal)`. Como o canal entra na conta do hash, o mesmo (x, z) dá valores sem relação em canais diferentes: o clima não depende do relevo.

- **Frequência baixa** (0,008): uma célula do ruído mede ~125 blocos, quatro vezes a do relevo. O clima muda devagar, e um deserto ocupa vários pedaços.
- **Duas oitavas**: a segunda (dobro da frequência, metade da amplitude) recorta a borda do deserto.
- Temperatura acima de 0,60 é deserto; abaixo de 0,35 é frio (os lagos congelam).

### Transição suave
`pesoDeserto` vai de 0 a 1 numa faixa em volta do limiar, com `smoothstep` (curva 3t² − 2t³). Ele é usado de dois jeitos:
- **No relevo**, como mistura: `h = h_colinas · (1 − p) + h_deserto · p`. Na borda, o terreno desce em rampa das colinas para a planície de dunas, sem degrau.
- **Na escolha dos blocos**, como decisão: com p ≥ 0,5 é deserto. Um bloco é areia ou grama, não "meio a meio".

A mistura fica em `alturaDoTerreno` porque o jogo inteiro pergunta a altura a ela (árvores, fogueira, surgimento de inimigos). Se só a coluna soubesse do deserto, as árvores da borda flutuariam.

### Máscara do início
Até 32 blocos do ponto inicial, o peso do bioma é 0: o mundo é exatamente o das aulas (casinha, fogueira, lago). De 32 a 56 blocos, o peso cresce até 1.

### O que tem no deserto
Areia na superfície, arenito embaixo, dunas baixas (um terceiro ruído), cactos de 1 a 3 blocos, arbustos secos, poças de lava e mais ouro (blocos no arenito e pepitas na superfície). O minério também aparece dentro da pedra em todo o mundo.

### Por que a geração continua determinística
Todo sorteio é `espalha(x, z, canal) < probabilidade`, nunca `rand()`. A mesma posição sempre sorteia o mesmo número, então um pedaço descartado volta idêntico. Para o minério, que precisa de um sorteio por **bloco** e não por coluna, o andar y entra no canal (`CANAL_MINERIO + y`).

A tecla **J** leva ao deserto mais próximo (busca em anéis crescentes, evitando lava e vegetação).

---

## 6. Plantas em planos cruzados (3)

**Arquivos:** `novo/blocos.c`, `novo/bioma.c`

> **Como ver no jogo:** o arbusto seco aparece no deserto (**J**); a flor vermelha e o cogumelo, na grama, perto do início. Ou coloque-os pela página 3 da barra (teclas 1 a 3) e ande através deles: são dois planos cruzados em X, e não bloqueiam a passagem.

Arbusto seco (deserto), flor vermelha e cogumelo (grama). São desenhados como a flor das aulas: dois quadrados cruzados em X, com a textura recortada pelo magenta do atlas (teste de alfa). A flor amarela das aulas, que usava a textura da folha, ganhou célula própria. A função `ehPlanoCruzado` substituiu os testes `tipo == PLANTA` no `mine.c`, então qualquer tipo marcado como plano na tabela é desenhado assim.

---

## 7. Vida, dano, queda e morte

**Arquivos:** `novo/vida.c`, `novo/telas.c`

> **Como ver no jogo:** suba num morro e caia de mais de 3 blocos: perde corações, e a tela fica vermelha por um instante. Encoste num cacto ou entre na lava (no deserto, ou coloque pela barra) até a vida acabar: aparece a tela **VOCÊ MORREU** com a causa, e **Renascer** volta ao início com a vida cheia.

- A barra de vida são os 10 corações das aulas (20 de vida).
- `danoAoJogador(quantidade, causa, ignoraInvulneravel)` reúne todo dano: zumbi, flecha, explosão, queda, cacto, lava e o totem (tremor, contato e bolas de fogo). Ela guarda a causa, que aparece na tela de morte.
- **Dano por queda:** a física das aulas guarda a velocidade, não a altura. As duas se relacionam pela conservação de energia:

  ```
  v² = 2·g·h    =>    h = v² / (2·g)
  ```

  No quadro em que o personagem toca o chão, a velocidade de impacto dá a altura da queda. Até 3 blocos não dói; acima disso, 1 de vida por bloco a mais. Cair na água não fere.
- **Cacto:** fere quem encosta (a caixa do personagem, um pouco aumentada, toca o bloco). **Lava:** 4 de vida a cada 0,5 s dentro dela.
- **Véu vermelho:** ao levar dano, um retângulo vermelho semitransparente cobre a tela e some em 0,4 s.
- **Tela de morte:** o estado `ESTADO_MORTO` foi acrescentado ao `EstadoJogo`, no mesmo esquema dos menus da semana 10. Ela mostra "VOCÊ MORREU", a causa e os botões **Renascer** e **Sair**.

---

## 8. Ferramentas e armas: picareta, espada e arco

O requisito pede 2; fizemos 3.

**Arquivo:** `novo/ferramentas.c`

> **Como ver no jogo:** com a mão vazia (página 3, tecla 7), segure o botão esquerdo numa pedra: as rachaduras crescem e ela quebra em 2,5 s. Repita com a picareta (página 2, tecla 1): 0,5 s. À noite, bata num zumbi à mão (3 golpes) e com a espada (tecla 2, 2 golpes). Com o arco (tecla 3), segure o botão direito, veja a barrinha encher abaixo da mira, e solte. Aperte **V** para ver tudo também em terceira pessoa, na mão do boneco.

### Quebrar leva tempo
Nas aulas, um clique quebrava o bloco na hora. Agora:
- o clique só **começa** a quebra;
- enquanto o botão segue pressionado e a mira fica no mesmo bloco, o progresso cresce `dt / tempoDeQuebra` por quadro;
- em 1, o bloco quebra com a mesma função das aulas;
- soltar o botão ou mirar outro bloco zera o progresso.

| Bloco | À mão | Com picareta |
|---|---|---|
| Plantas, tocha | 0,05 s | 0,05 s |
| Terra, areia, cacto | 0,5 s | 0,5 s |
| Tronco | 1,5 s | 1,5 s |
| Arenito | 1,8 s | 0,36 s |
| Pedra, basalto | 2,5 s | 0,5 s |
| Cabeça de pedra | 1,5 s | 0,3 s |
| Ouro | não quebra | 0,8 s |
| Altar | não quebra | não quebra |

As **rachaduras** são 3 texturas do atlas desenhadas sobre as faces do bloco, escolhidas pelo progresso.

**Espada:** dobra o dano do ataque (`danoDoAtaque`).

### Arco
Com o arco na mão (página 2, tecla 3), o botão direito não coloca bloco:

- **segurar puxa a corda.** O botão preso é um estado, como o esquerdo na quebra, e a tensão cresce com o tempo: `tensão = min(1, tempo segurando / 1 s)`. Uma barrinha abaixo da mira mostra a tensão e fica dourada quando cheia;
- **soltar atira.** O GLUT avisa a subida do botão (`GLUT_UP`), e `soltaBotaoDireito` lança a flecha. Abaixo de 0,15 de tensão, não atira: foi só um clique;
- **a tensão decide a flecha**: rapidez `10 + 22 · tensão` blocos/s (de 10 a 32) e dano `1 + 5 · tensão`, arredondado (de 1 a 6; a espada dá 4). A flecha mais forte mata um zumbi de uma vez;
- **a flecha sai dos olhos, na direção do olhar** (`direcaoDoOlhar`, a mesma da câmera e da mira), e daí é um projétil como as do arqueiro: a gravidade a puxa em parábola. Puxada até o fim cai pouco; fraca, cai logo. Para acertar longe, mira-se um pouco acima do alvo;
- **as flechas usam o vetor e a física das do arqueiro** (`novo/arqueiro.c`, com subpassos). A estrutura `Flecha` ganhou `doJogador` e `dano`: a do arqueiro procura o personagem; a do jogador procura a caixa de cada inimigo (a do totem é maior) e o empurra na direção do voo. Quem fica sem vida sai do vetor em `removeInimigosMortos`, que também dá a vitória se for o totem;
- **na mão:** em primeira pessoa, com a corda puxada, o braço vem para o centro da tela, o arco fica de pé e aparece a flecha encaixada; com a tensão, a mão recua. Em terceira pessoa, o braço direito do boneco se ergue à frente, mirando. A textura do arco é segurada pela empunhadura, no meio da madeira, e não pela ponta, como o cabo da picareta.

As flechas não acabam: o arco não gasta item.

### A ferramenta na mão
- **Terceira pessoa:** o item é desenhado como **filho do braço direito** na hierarquia do boneco: ele herda a transformação do braço e acompanha o golpe sem conta extra.
- **Primeira pessoa:** depois da cena, o código **limpa o buffer de profundidade** e desenha o braço e o item com uma projeção própria (70°, plano próximo 0,05). Sem limpar a profundidade, o braço entraria nas paredes quando o personagem encosta nelas. O braço balança com a caminhada e gira no golpe (`70 · sen`, durante 0,25 s).

---

## 9. Objetivo com vitória (dois caminhos)

**Arquivos:** `novo/objetivo.c` (o altar), `novo/chefe.c` (o totem), `novo/telas.c` (a tela)

Há dois jeitos de vencer, e qualquer um abre a mesma tela **Vitória!**, com uma frase diferente para cada (`textoVitoria`):

1. entregar 5 minérios de ouro no altar;
2. invocar o totem de basalto e derrotá-lo.

### Caminho 1: o ouro no altar

> **Como ver no jogo:** aperte **H** e ache o altar, a poucos passos do início (um bloco escuro com 5 encaixes vazios). Selecione o ouro (página 2, tecla 7) e clique com o botão direito no altar 5 vezes: a cada clique, o sino toca, um encaixe se enche de ouro e o HUD sobe (1/5, 2/5...). No 5º, a tela **Vitória!**.

- O **altar** fica sempre na coluna (13, 13), perto do início, em qualquer semente. Ele faz parte do "cenário fixo", como a casinha e a fogueira.
- O ouro é recolhido como qualquer bloco: quebrado com a picareta, cai como item e entra na contagem.
- Com o **ouro na mão** (página 2, tecla 7) e o **botão direito no altar**, o jogador entrega **um ouro por clique**: o sino toca, um encaixe do altar se enche, e a vitória vem no 5º. (Na primeira versão, um clique entregava todo o ouro carregado; como o jogo começa com 5, o primeiro clique já dava a vitória.) Com outro item na mão, o clique no altar é um clique comum (coloca o bloco encostado nele, puxa o arco): `usaAltar` só age se `itemNaMao() == MINERIO_OURO`.
- O HUD mostra `Objetivo: ouro no altar n/5 (carregando: k)` e, logo abaixo, a dica do outro caminho (o T de basalto). A dica some quando o totem acorda ou quando um dos objetivos é cumprido.
- **A textura do altar mostra o progresso.** Cada lado tem 5 encaixes, e com k ouros entregues k deles ficam cheios de ouro. O losango do topo fica vazio sem ouro, dourado com 1 a 4 ouros e ganha moldura e raios dourados quando o objetivo é cumprido. São 7 células novas no atlas (30 a 36). A escolha fica em `celulaDoAltar` (`novo/blocos.c`), que consulta `ouroNoAltar()`. Detalhe importante: o desenho dos pedaços é gravado em display lists, com as coordenadas de textura já calculadas. Por isso `usaAltar` chama `sujaTodosOsPedacos()` depois de cada entrega; na regravação, cada face pergunta de novo a sua célula e pega a textura nova.
- No 5º ouro: faíscas, som de vitória e o estado `ESTADO_VITORIA`, com a tela **Vitória!** e os botões **Continuar** (o jogo segue) e **Menu principal**.

### Caminho 2: o totem de basalto

**Arquivo:** `novo/chefe.c`

> **Como ver no jogo** (num jogo novo, ou depois de usar o **Continuar**): num lugar aberto, pegue o basalto (página 3, tecla 4) e monte o T: 1 basalto no chão e 3 em fila em cima dele, o do meio sobre o primeiro. Pegue a cabeça de pedra (tecla 5) e ponha uma em cima de cada basalto da fila. Na 3ª, o totem acorda com fogo e um estrondo, e a barra de vida aparece no alto da tela. Afaste-se para ver as bolas de fogo; fique perto para ver o salto e o tremor. Derrote-o com a espada ou com o arco.

Os blocos da invocação são o **basalto** (pedra escura em colunas) e a **cabeça de pedra** (um rosto de totem, com olhos em brasa, nos 4 lados). Os dois estão na página 3 da barra (teclas 4 e 5), 5 de cada: o T gasta 4 basaltos e 3 cabeças.

**A invocação.** O jogador monta um T: um basalto no chão e, em cima dele, uma barra de 3 basaltos, deitada no eixo x ou no z. Depois põe uma cabeça em cima de cada basalto da barra. Ao pôr a última, as 7 peças somem e o totem acorda.

```
y+2    C  C  C        C = cabeça de pedra
y+1    B  B  B        B = basalto
y      .  B  .
```

Como funciona: `colocaBlocoMirado` (mine.c) chama `verificaInvocacao` depois de pôr qualquer bloco. Se o bloco é uma cabeça, ela pode ser a da esquerda, a do meio ou a da direita do T, e o T pode estar no eixo x ou no z. São 6 hipóteses; para cada uma, `padraoT` confere os 7 blocos. A primeira que bate faz a invocação. As peças saem com `registraAlteracao`, como um bloco quebrado, para não voltarem quando o pedaço é gerado de novo. Só existe um totem por vez: com ele acordado, um segundo T não faz nada (aparece um aviso).

**O totem.** É um inimigo do mesmo vetor `inimigos[]`, com o tipo `TIPO_CHEFE`, 60 de vida e uma caixa maior (1 × 3,4, em vez de 0,6 × 1,8). Os pontos do `mine.c` que usavam a caixa fixa (mira, contato, bloco que prenderia um inimigo) passaram a perguntar `larguraDoInimigo(e)` e `alturaDoInimigo(e)`. Ele:

- **anda aos saltos.** É uma máquina de dois estados, no chão e no ar. Espera 1,3 s no chão e salta. O salto é um lançamento de projétil: sobe a 9 blocos/s, e o tempo de voo é t = 2v/g = 2 · 9 / 20 = 0,9 s. Para cair a uma distância d, a velocidade horizontal é d/t. Ele mira 1,5 bloco antes de onde o personagem está, até 6 blocos por salto;
- **sabe que pousou pela colisão**: `moveInimigo` devolve os bits de `moveCaixa`, e o pouso é o `BLOQ_BAIXO` (o chão barrou a descida). Olhar só `vy == 0` falhava: caindo encostado numa parede, o pulo automático dos inimigos já o jogava para cima no mesmo passo, e ele ficava preso "no ar";
- **no pouso, faz um tremor**: dano com queda linear, `6 · (1 − d / 5)`, como a explosão, só se o personagem estiver no chão. Pular na hora certa evita;
- **de longe, cospe bolas de fogo**: a cada 3 s, se o personagem está a mais de 3 e menos de 22 blocos e à vista. Andam em linha reta a 9 blocos/s (a flecha sai a 16, em parábola), com subpassos como a flecha, e tiram 4 de vida. Dá para desviar andando de lado;
- **é pesado**: o recuo dos golpes vale um quarto do dos outros inimigos, e o golpe não o tira do chão;
- **é desenhado com os próprios blocos que o invocaram**: `caixa(BASALTO, ...)` e `caixa(CABECA, ...)` desenham cubos com a textura do atlas. São a base, dois braços que se erguem no salto e 3 cabeças empilhadas que giram um pouco, cada uma num ritmo;
- **achata e estica** (squash and stretch, princípio clássico de animação): agacha antes do salto, estica no ar e achata no pouso. É um `glScalef` a partir dos pés;
- **não some de dia** como os outros inimigos (`inimigoQueSome`). Se o personagem morre, ele vai embora junto com os outros.

Uma barra de vida aparece no alto da tela enquanto ele está acordado. Ao morrer, `chefeDerrotado` abre a mesma tela de vitória do altar, com outra frase (`textoVitoria`).

---

## 10. Efeito com shader: lava animada

**Arquivo:** `novo/lava.c`

> **Como ver no jogo:** aperte **J** e ache uma poça de lava no deserto, ou coloque a lava da barra (página 2, tecla 6). Fique parado olhando: as manchas se esticam e se fundem devagar. Numa poça grande, o desenho é contínuo de um bloco para o outro. Aperte **N**: a lava continua brilhando à noite.

A lava tem uma passada de desenho própria e uma 4ª display list por pedaço (as aulas tinham 3: opacos, recorte e translúcidos).

### O que o shader faz
- **Vértice:** repassa a posição no mundo e a normal, e calcula a distância ao olho para a neblina.
- **Fragmento**, em 4 passos:
  1. **Coordenada da superfície a partir da posição no mundo**, não da textura: (x, z) no topo, (x + z, y) nas laterais. Assim a lava é contínua entre blocos, e uma poça grande parece uma superfície só.
  2. **Ruído de valor** dentro do shader, a mesma ideia do relevo da semana 12. O "sorteio" é `fract(sin(...) · 43758,5)`: o seno de um número grande varia tão depressa que a parte fracionária parece aleatória, mas é sempre o mesmo valor no mesmo ponto.
  3. **Distorção do domínio** (*domain warping*): um primeiro ruído, que muda com o tempo, entorta a coordenada onde se lê o segundo. As manchas se esticam e se fundem como um líquido grosso, em vez de deslizar como uma imagem arrastada.
  4. **Cor por faixas** do valor do ruído, como um mapa de calor: crosta vermelho-escura, laranja e amarelo, com `smoothstep` entre elas.
- **Luz própria:** a cor não é multiplicada pela iluminação, então a lava brilha à noite (escurece só um pouco, pelo `uLuz`).
- **Neblina:** a mesma conta da neblina linear do pipeline fixo, lida de `gl_Fog`, para a lava sumir na distância junto com o resto do mundo.

Se a placa não suportar shaders, a lava é desenhada com a textura parada.

**Pergunta provável:** *Qual a diferença entre o shader de vértice e o de fragmento?*
O de vértice roda uma vez por vértice; o de fragmento, uma vez por pixel coberto. O que o de vértice escreve numa variável `varying` chega ao de fragmento interpolado entre os vértices.

---

## 11. Partículas e sons

**Arquivos:** `novo/efeitos.c`, `ferramentas/gera_sons.py`

### Partículas (usam o sistema da semana 11)
- **Explosão:** 60 partículas de fogo, 20 de fumaça e 25 fragmentos.
  - Direção **uniforme na esfera**: sorteia pontos no cubo e descarta os que caem fora da esfera (senão as diagonais do cubo teriam mais partículas).
  - **Arrasto**: a velocidade perde uma fração a cada quadro, então a bola abre rápido e para; o ar quente sobe.
  - Cor: branco-amarelado, depois laranja, depois vermelho-escuro, apagando.
- **Brasas:** sobem da lava e das tochas próximas (cerca de 6 por segundo por fonte). Pequenas, sobem devagar e balançam de lado com um seno; esfriam de amarelo para vermelho.
- As duas usam **mistura aditiva** (`GL_SRC_ALPHA, GL_ONE`): a cor é somada ao que está atrás, e o centro fica brilhante, como luz.
- O **totem** reaproveita os efeitos, sem tipo novo: explosão e poeira ao acordar, poeira no pouso, rastro de brasas atrás das bolas de fogo, uma explosão pequena quando elas acertam, e explosão com faíscas ao morrer.

**Como ver cada partícula no jogo:**

| Partícula | Onde e quando aparece | Como provocar |
|---|---|---|
| Explosão (grande) | Quando o **explosivo** explode | **N** para a noite, espere um explosivo e deixe-o chegar perto: ele acende o pavio e explode |
| Explosão (grande) | Quando o **totem** acorda e quando morre | Monte o T de basalto com 3 cabeças (seção 9) e derrote o totem |
| Explosão (grande) | Quando um **TNT** explode | Página 3, tecla 6: coloque o TNT e clique nele com o botão esquerdo; espere 3 s |
| Faíscas | No pavio do **TNT** aceso e do explosivo | Acenda um TNT e olhe para ele |
| Explosão (pequena) | Quando uma **bola de fogo** do totem acerta você ou um bloco | Com o totem acordado, afaste-se mais de 3 blocos |
| Brasas | Saindo das **tochas** próximas | **N** para a noite, coloque uma tocha (página 2, tecla 0) e olhe para ela |
| Brasas | Saindo da **lava** próxima | **J** para o deserto, ache uma poça de lava; ou coloque a lava da barra (página 2, tecla 6) |
| Brasas | No **altar**, a cada ouro entregue | Ouro na mão, botão direito no altar |
| Brasas | Rastro atrás das **bolas de fogo** do totem | Totem acordado, você longe dele |

### Sons (12, sintetizados do zero)
O requisito pede 5; fizemos 12. O script `ferramentas/gera_sons.py` gera os arquivos com Python puro (sem bibliotecas):

| Som | Quando toca | Como provocar | Como é feito |
|---|---|---|---|
| `arco.wav` | Arqueiro ou personagem dispara | À noite, perto de um arqueiro; ou solte uma flecha com o arco (página 2, tecla 3) | Nota grave com harmônicos (corda) que cai de tom, e um sopro de ruído |
| `flecha_acerto.wav` | Flecha acerta um bloco, o personagem ou um inimigo | Atire com o arco numa parede | "Toc" grave curtíssimo e um estalo |
| `pavio.wav` | Explosivo ou TNT acende o pavio | Clique com o botão esquerdo num TNT; ou, à noite, deixe um explosivo chegar perto | Chiado que cresce, com crepitações sorteadas |
| `explosao.wav` | Explosão do explosivo ou do TNT; o totem acordando e morrendo | Espere o pavio do TNT acabar | Ruído muito filtrado, seno grave que cai de tom e um estalo |
| `vitoria.wav` | Vitória | 5º ouro no altar, ou o totem derrotado | Arpejo subindo (dó, mi, sol, dó) e o acorde |
| `lava.wav` | Contínuo e posicional, da lava mais próxima | Chegue perto de uma poça de lava e depois se afaste: o volume cai | Rumor grave e bolhas que sobem de tom, em laço |
| `puxar_arco.wav` | Personagem começa a puxar o arco | Arco na mão, segure o botão direito | Estalinhos cada vez mais rápidos e agudos (a madeira cedendo) |
| `ouro_entregue.wav` | Cada ouro entregue no altar (do 1º ao 4º) | Ouro na mão, botão direito no altar | Sino: parciais **inarmônicas** (2,76f, 5,40f, 8,93f) |
| `totem_desperta.wav` | O totem acorda | Ponha a 3ª cabeça no T de basalto | Rumor que **cresce** devagar e um gemido que desce de tom, com vibrato |
| `totem_pouso.wav` | O totem pousa (tremor) | Fique perto do totem | Seno grave que cai depressa de 80 para 30 Hz e ruído grave |
| `bola_fogo.wav` | O totem cospe fogo | Afaste-se mais de 3 blocos do totem | Ruído com um filtro que **abre e fecha** |
| `totem_desmorona.wav` | O totem morre | Zere a barra de vida dele | Rumor e dezenas de "tocs" de pedra, mais densos no começo |

Técnicas usadas:
- **Envelope**: a amplitude ao longo do tempo; um impacto decai como `exp(−t/τ)`.
- **Seno de frequência variável**: a fase é a integral da frequência, o que deixa mudar o tom no meio do som sem estalos.
- **Ruído branco filtrado**: um passa-baixas de um polo (`y += k·(x − y)`) transforma chiado em rumor grave (explosão, lava).
- **Harmônicos** (2f, 3f...) dão o timbre da corda do arco e das notas da vitória.
- **Parciais inarmônicas** (frequências que não são múltiplas inteiras da fundamental) soam metálicas, como um sino: é o ouro no altar.
- **Filtro que se move**: mudar o `k` do passa-baixas ao longo do tempo abre e fecha o som, como um sopro (a bola de fogo).
- **Vibrato**: a frequência oscila alguns hertz em volta do tom (o gemido do totem).
- O som da lava é um loop: o fim se funde com o começo (*cross-fade*) para não haver emenda audível.

Os sons posicionais diminuem com a distância. O da lava segue a lava mais próxima, como a água das aulas.

O totem tem 4 sons próprios (acordar, pousar, cuspir fogo e desmoronar) e reaproveita `explosao.wav` ao acordar e ao morrer, `flecha_acerto.wav` quando a bola de fogo acerta e `vitoria.wav` na vitória.

---

## 12. Como compilar

```bash
make                                       # ou mingw32-make no Windows
./mine
```

Ou diretamente:

```bash
gcc mine.c novo/*.c -o mine -lGLEW -lGL -lGLU -lglut -lm -lpthread -ldl
```

Os comandos para Windows e macOS estão no `README.md`. O jogo deve ser rodado de dentro da pasta do projeto.

Variações úteis:

| Comando | Para quê |
|---|---|
| `gcc -DCONSOME_ITENS=0 mine.c novo/*.c ...` | Blocos ilimitados, para testar à vontade |
| `gcc -DS11_SEM_AUDIO mine.c novo/*.c ...` | Sem áudio (máquina sem som) |
| `python3 ferramentas/gera_atlas.py --png` | Refaz o `atlas.ppm` e grava um `atlas.png` para conferir as texturas |
| `python3 ferramentas/gera_sons.py` | Refaz os 12 sons em `sons/` |

### Teclas novas

| Tecla | O que faz |
|---|---|
| 0 | 10º espaço da barra |
| B | Troca a página da barra (1 → 2 → 3 → 1) |
| J | Vai ao deserto mais próximo |
| Botão esquerdo (segurar) | Quebra o bloco, com rachaduras |
| Botão direito no altar, com o ouro na mão | Entrega o ouro |
| Botão direito com o arco | Segurar puxa a corda; soltar atira |

As teclas das aulas continuam iguais; as mais úteis na demonstração são **N** (dia e noite), **H** (volta ao início) e **V** (câmera).

---

## 13. Roteiro de demonstração

1. Apertar **B**: a página 2 da barra, com as ferramentas e os blocos novos; **B** de novo mostra as plantas novas, o basalto, a cabeça de pedra e o TNT.
2. Segurar o botão esquerdo numa pedra com a mão vazia e depois com a picareta: as rachaduras e a diferença de tempo.
3. **N** para a noite e colocar tochas: a luz alaranjada em volta e as brasas.
4. **J** para ir ao deserto: dunas, cactos, arbustos secos, poças de lava com o shader e o som da lava.
5. Encostar num cacto, cair de um morro alto ou entrar na lava até morrer: a tela de morte e o **Renascer**.
6. À noite, enfrentar o arqueiro (flechas em arco) e o explosivo (pavio e cratera), com a espada e, de longe, com o arco (página 2, tecla 3).
   Depois, de dia, uma fileira de TNT (página 3, tecla 6): acender o da ponta com o botão esquerdo e se afastar para ver a reação em cadeia.
7. Quebrar ouro com a picareta, voltar ao início com **H** e, com o ouro na mão (página 2, tecla 7), clicar com o botão direito no altar: cada clique entrega um ouro, toca o sino e enche um encaixe do altar; no 5º, a vitória.
8. (Outro caminho, num jogo novo) Na página 3, montar um T de basalto e pôr as 3 cabeças de pedra em cima: o totem acorda. Derrotá-lo com a espada dá a vitória.

---

## 14. Perguntas que a banca pode fazer

| Pergunta | Resposta curta | Onde ver |
|---|---|---|
| Onde o jogo das aulas foi alterado? | Só nos ganchos marcados `seminário` | `grep -n "seminário" mine.c` |
| Por que só 4 tochas acendem? | O pipeline fixo tem 8 luzes, e a `GL_LIGHT0` já é o sol | `novo/tochas.c` |
| Como a luz da tocha cai com a distância? | `1 / (c + l·d + q·d²)` | `novo/tochas.c` |
| Como o arqueiro sabe o ângulo do tiro? | Equação do lançamento oblíquo resolvida para θ | `novo/arqueiro.c`, função `atira` |
| Por que a flecha anda em subpassos? | Para não atravessar blocos entre dois quadros | `atualizaFlechas` |
| Por que dois limites no pavio? | Histerese: evita acender e apagar a cada quadro | `atualizaExplosivo` |
| Como a cratera continua depois de sair e voltar? | `registraAlteracao`, como os blocos quebrados | `explosaoEm` |
| Como funciona a reação em cadeia do TNT? | A cratera não apaga o TNT: acende com pavio curto (0,5 s), e a onda passa de um para o outro | `explosaoEm`, `acendeTNT` |
| Por que o TNT aceso não é mais um bloco? | Piscar dentro da display list obrigaria a regravar o pedaço a cada quadro | `novo/tnt.c` |
| Como o bioma é escolhido? | Segundo ruído, em outro canal, de frequência baixa | `novo/bioma.c` |
| Por que o mundo continua igual com a mesma semente? | Todo sorteio é `espalha(x, z, canal)`, nunca `rand()` | `novo/bioma.c` |
| Como a borda do deserto não fica em degrau? | Mistura linear das alturas com peso suave | `alturaComBioma` |
| Como o dano de queda é calculado? | `h = v² / 2g` no impacto | `novo/vida.c` |
| Por que limpar a profundidade antes da mão? | Senão o braço entra nas paredes | `desenhaMaoPrimeiraPessoa` |
| Por que o gelo é desenhado depois dos opacos? | A mistura precisa do que está atrás já no buffer | `passadaDoBloco` |
| Como a lava se move? | Ruído com distorção do domínio, no tempo | `novo/lava.c` |
| Por que a lava brilha à noite? | A cor não é multiplicada pela iluminação | `novo/lava.c` |
| Por que as partículas de fogo são aditivas? | A cor soma à de trás, e o centro brilha como luz | `particulaAditiva` |
| Como os sons foram feitos? | Sintetizados com envelopes, senos e ruído filtrado | `ferramentas/gera_sons.py` |
| Como o arco sabe a força do tiro? | O tempo segurando o botão vira a tensão (0 a 1), que dá a rapidez e o dano | `soltaBotaoDireito` |
| Como a flecha do jogador acerta um inimigo? | A cada subpasso, testa se a ponta está dentro da caixa de algum inimigo | `atualizaFlechas`, `inimigoNoPonto` |
| Como o jogo reconhece o T de basalto? | Testa as 6 posições possíveis do T em volta da cabeça recém-colocada (2 eixos × 3 posições) | `verificaInvocacao`, `padraoT` |
| Como o totem calcula o salto? | Tempo de voo t = 2v/g; velocidade horizontal = distância / t | `atualizaChefe` |
| Como o totem sabe que pousou? | Pelo bit `BLOQ_BAIXO` da colisão, e não por `vy == 0` | `atualizaChefe`, `moveInimigo` |
| Como o totem é desenhado? | Com `caixa()` e os tipos dos blocos: cubos com a textura do atlas, em hierarquia, e um `glScalef` para achatar e esticar | `desenhaChefe` |
| Como o altar muda de textura? | A célula da face depende do ouro entregue, e os pedaços são regravados após cada entrega, porque a display list guarda a textura antiga | `celulaDoAltar`, `usaAltar` |
