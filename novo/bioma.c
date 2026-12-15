/*
 * novo/bioma.c: deserto, lagos congelados, ouro e plantas novas.
 *
 * O mundo das aulas (semana 12) é gerado coluna a coluna por funções
 * determinísticas da posição e da semente: alturaDoTerreno dá o relevo,
 * colunaEm empilha os blocos, vegetacaoEm decide se nasce árvore ou flor.
 * Este arquivo acrescenta um CLIMA a esse esquema, sem trocar nenhuma
 * dessas funções: cada uma ganhou um gancho que pergunta para cá.
 *
 * Usa do mine.c: espalha, alturaDoTerreno, colocaBloco, atualizaPedacos,
 * topoDaColuna e a posição do personagem.
 */

#include "../jogo.h"

/* ================================================================== */
/* CLIMA: UM SEGUNDO RUÍDO                                            */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* O relevo das aulas vem de um ruído de valor (ruidoValor) lido no   */
/* canal CANAL_TERRENO. O bioma vem de um SEGUNDO ruído, independente */
/* do primeiro, que chamamos de temperatura. "Independente" quer      */
/* dizer: lido em outro canal do espalhamento. espalha(x, z, canal)   */
/* mistura o canal na conta do hash, então o mesmo (x, z) dá valores  */
/* sem relação nenhuma em canais diferentes. Resultado: há desertos   */
/* em terreno alto e baixo, sem que o relevo "saiba" do clima.        */
/*                                                                    */
/* O ruidoValor do mine.c tem o canal fixo no código (CANAL_TERRENO), */
/* então aqui está uma cópia dele com o canal como parâmetro. A conta */
/* é a mesma da aula: os 4 vértices inteiros em volta do ponto,       */
/* interpolação bilinear, com o parâmetro passado antes pela curva    */
/* 3t^2 - 2t^3 para não haver quinas nos vértices.                    */
/*                                                                    */
/* Frequência baixa: FREQ_TEMPERATURA = 0,008 faz uma célula da grade */
/* do ruído medir ~125 blocos, quatro vezes a do relevo (~33). Por    */
/* isso o clima muda devagar: um deserto ocupa vários pedaços,        */
/* enquanto as colinas sobem e descem dentro dele.                    */
/* ------------------------------------------------------------------ */

static float curva(float t) { return t * t * (3.0f - 2.0f * t); }

static float ruidoNoCanal(float x, float z, unsigned int canal)
{
    float fx = floorf(x), fz = floorf(z);
    int   x0 = (int)fx, z0 = (int)fz;
    float tx = curva(x - fx), tz = curva(z - fz);

    float v00 = espalha(x0,     z0,     canal);
    float v10 = espalha(x0 + 1, z0,     canal);
    float v01 = espalha(x0,     z0 + 1, canal);
    float v11 = espalha(x0 + 1, z0 + 1, canal);

    float baixo = v00 + tx * (v10 - v00);
    float cima  = v01 + tx * (v11 - v01);
    return baixo + tz * (cima - baixo);
}

/* Temperatura em [0, 1]: duas oitavas, como em ruidoOitavas (a segunda
   com o dobro da frequência e metade da amplitude). A segunda oitava
   deixa a borda do deserto recortada em vez de um contorno liso. */
static float temperatura(int x, int z)
{
    float f = FREQ_TEMPERATURA;
    float t = ruidoNoCanal(x * f, z * f, CANAL_TEMPERATURA)
            + 0.5f * ruidoNoCanal(x * f * 2.0f + 31.7f, z * f * 2.0f + 47.3f,
                                  CANAL_TEMPERATURA);
    return t / 1.5f;
}

/* smoothstep, a função de transição suave: 0 abaixo de a, 1 acima de b,
   e entre os dois a mesma curva 3t^2 - 2t^3. */
static float transicao(float a, float b, float v)
{
    float t = (v - a) / (b - a);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return curva(t);
}

/* ------------------------------------------------------------------ */
/* Máscara do início: o mundo das aulas fica como era perto do ponto  */
/* inicial (casinha de vidro, fogueira, lago). Até RAIO_SEM_BIOMA     */
/* blocos do início, peso 0: nada de deserto nem gelo. De lá até      */
/* RAIO_BIOMA_PLENO, o peso cresce suave até 1. Na semente padrão     */
/* (35), o início cai numa região quente; com a máscara, o deserto    */
/* começa a uns 40 blocos dali, à vista do personagem.                */
/* ------------------------------------------------------------------ */

static float mascaraDoInicio(int x, int z)
{
    float dx = x - INICIO_X, dz = z - INICIO_Z;
    return transicao(RAIO_SEM_BIOMA, RAIO_BIOMA_PLENO, sqrtf(dx * dx + dz * dz));
}

/* ------------------------------------------------------------------ */
/* Peso do deserto: 0 fora, 1 dentro, e uma faixa de transição de     */
/* largura FAIXA_CLIMA em volta do limiar. Esse peso é usado de dois  */
/* jeitos:                                                            */
/*   - no RELEVO, como fator de mistura (alturaComBioma): na faixa,   */
/*     a altura passa aos poucos das colinas para a planície do       */
/*     deserto, sem degrau;                                           */
/*   - na ESCOLHA DOS BLOCOS, como decisão (peso >= 0,5 é deserto):   */
/*     um bloco é areia ou grama, não "meio a meio".                  */
/* ------------------------------------------------------------------ */

float pesoDeserto(int x, int z)
{
    float t = temperatura(x, z);
    return transicao(LIMIAR_DESERTO - FAIXA_CLIMA / 2, LIMIAR_DESERTO + FAIXA_CLIMA / 2, t)
         * mascaraDoInicio(x, z);
}

/* O frio é a outra ponta da mesma temperatura: 1 - transição. */
float pesoFrio(int x, int z)
{
    float t = temperatura(x, z);
    return (1.0f - transicao(LIMIAR_FRIO - FAIXA_CLIMA / 2, LIMIAR_FRIO + FAIXA_CLIMA / 2, t))
         * mascaraDoInicio(x, z);
}


/* ================================================================== */
/* RELEVO                                                             */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* O deserto é mais plano: uma planície pouco acima do mar, com dunas */
/* baixas de um terceiro ruído (CANAL_DUNAS, frequência maior: dunas  */
/* curtas). A altura final é a MISTURA LINEAR das duas alturas:       */
/*                                                                    */
/*   h = h_colinas * (1 - p) + h_deserto * p      (p = pesoDeserto)   */
/*                                                                    */
/* É a interpolação linear de sempre (a mesma do lerp das cores do    */
/* céu). Com p = 0 fica o relevo das aulas; com p = 1, o deserto; na  */
/* faixa de transição, uma rampa entre os dois.                       */
/*                                                                    */
/* Por que aqui, dentro de alturaDoTerreno, e não só em colunaEm?     */
/* Porque o jogo inteiro pergunta a altura a alturaDoTerreno: a       */
/* vegetação (a árvore nasce em cima do chão), a fogueira, o          */
/* surgimento. Se só colunaEm soubesse do deserto, as árvores das     */
/* bordas flutuariam ou ficariam enterradas.                          */
/* ------------------------------------------------------------------ */

int alturaComBioma(int x, int z, int h)
{
    float p = pesoDeserto(x, z);
    float dunas, hd;

    if (p <= 0.0f) return h;                /* fora: as colinas das aulas */

    dunas = ruidoNoCanal(x * FREQ_DUNAS, z * FREQ_DUNAS, CANAL_DUNAS);   /* 0..1 */
    hd = ALTURA_DESERTO + AMPLITUDE_DUNAS * dunas;
    return (int)floorf(h * (1.0f - p) + hd * p + 0.5f);
}


/* ================================================================== */
/* BLOCOS                                                             */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* Sorteios por posição. Tudo o que é "aleatório" no bioma é um       */
/* espalha(x, z, canal) comparado com uma probabilidade, como as      */
/* árvores das aulas. Nada de rand(): um pedaço descartado e gerado   */
/* de novo tem que sair IGUAL (ver DEMO_PCG_RAND no README). O        */
/* espalhamento só depende de (x, z, canal, semente), então a mesma   */
/* posição sempre sorteia o mesmo número.                             */
/*                                                                    */
/* O minério precisa de um sorteio por BLOCO, não por coluna, e o     */
/* espalhamento é 2D. O truque: usar o andar y no canal               */
/* (CANAL_MINERIO + y). Cada andar vira um sorteio independente.      */
/* ------------------------------------------------------------------ */

/* Poças de lava: onde um ruído de frequência alta passa de 0,84, só no
   miolo do deserto (peso alto) e acima do mar. Com ruído, e não um
   sorteio por coluna, as poças saem como manchas de vários blocos. */
static int pocaDeLava(int x, int z, int h)
{
    return h > NIVEL_AGUA + 1 && pesoDeserto(x, z) > 0.85f &&
           ruidoNoCanal(x * 0.15f, z * 0.15f, CANAL_POCAS) > 0.84f;
}

/* Pepita: um bloco de minério aflorando sobre a areia, à vista. Dá ao
   jogador um jeito de achar ouro sem cavar às cegas (o objetivo pede
   5). Não nasce na beira de uma poça de lava. */
static int pepitaEm(int x, int z, int h)
{
    return !pocaDeLava(x, z, h) && espalha(x, z, CANAL_PEPITA) < PROB_PEPITA;
}

int rochaEm(int x, int y, int z)
{
    return espalha(x, z, CANAL_MINERIO + (unsigned int)y) < PROB_MINERIO
           ? MINERIO_OURO : PEDRA;
}

/* Lagos congelados: na região fria, o andar de cima da água (o nível
   do mar) vira gelo. A água continua embaixo, à vista pelo gelo
   semitransparente. */
int liquidoEm(int x, int y, int z)
{
    return (y == NIVEL_AGUA && pesoFrio(x, z) >= 0.5f) ? GELO : AGUA;
}

/* ------------------------------------------------------------------ */
/* Uma coluna do deserto. Chamada no começo de colunaEm: se a coluna  */
/* é de deserto (peso >= 0,5), empilha os blocos e devolve 1, e       */
/* colunaEm não faz mais nada; senão devolve 0, e a coluna das aulas  */
/* segue normal. As camadas, de cima para baixo, com h o topo:        */
/*                                                                    */
/*   y > h (até o nível do mar)   AGUA          oásis, raros          */
/*   poça e y >= h - 1            LAVA          poça de 2 de fundo    */
/*   y >= h - 1                   AREIA         2 camadas             */
/*   y >= h - 5                   ARENITO       4 camadas, com ouro   */
/*   o resto                      PEDRA         com ouro (rochaEm)    */
/*                                                                    */
/* A lava fica no lugar da areia, com a superfície rente ao chão: o   */
/* personagem distraído cai dentro.                                   */
/* ------------------------------------------------------------------ */

int colunaDoBioma(int x, int z, int h)
{
    int y, poca;

    if (pesoDeserto(x, z) < 0.5f) return 0;

    poca = pocaDeLava(x, z, h);
    for (y = 0; y <= h || y <= NIVEL_AGUA; y++) {
        int tipo;

        if (y > h)                       tipo = AGUA;
        else if (poca && y >= h - 1)     tipo = LAVA;
        else if (y >= h - 1)             tipo = AREIA;
        else if (y >= h - 5)
            tipo = espalha(x, z, CANAL_MINERIO + (unsigned int)y) < PROB_MINERIO_DESERTO
                   ? MINERIO_OURO : ARENITO;
        else                             tipo = rochaEm(x, y, z);
        colocaBloco(tipo, x, y, z);
    }

    if (h > NIVEL_AGUA && pepitaEm(x, z, h))
        colocaBloco(MINERIO_OURO, x, h + 1, z);
    return 1;
}


/* ================================================================== */
/* VEGETAÇÃO                                                          */
/* ================================================================== */

/* No deserto: cacto ou arbusto seco, nunca na água, na lava ou sobre
   uma pepita. Fora do deserto devolve -1, e vegetacaoEm decide como
   nas aulas (árvore ou flor). */
int vegetacaoDoBioma(int x, int z)
{
    int h;
    float r;

    if (pesoDeserto(x, z) < 0.5f) return -1;

    h = alturaDoTerreno(x, z);
    if (h <= NIVEL_AGUA || pocaDeLava(x, z, h) || pepitaEm(x, z, h)) return VAZIO;

    r = espalha(x, z, CANAL_VEG_DESERTO);
    if (r < PROB_CACTO)                return CACTO;
    if (r < PROB_CACTO + PROB_ARBUSTO) return ARBUSTO_SECO;
    return VAZIO;
}

/* Onde as aulas punham uma flor (PLANTA), um segundo sorteio, noutro
   canal, escolhe qual: metade continua a flor das aulas (agora
   amarela), o resto vira flor vermelha ou cogumelo. As posições são as
   mesmas de antes; só o tipo muda. */
int plantaDaGrama(int x, int z)
{
    float r = espalha(x, z, CANAL_FLOR);

    if (r < 0.5f) return PLANTA;
    if (r < 0.8f) return FLOR_VERMELHA;
    return COGUMELO;
}

/* Planta o que vegetacaoEm escolheu (menos a árvore, que é arvoreEm).
   O cacto é uma coluna de 1 a 3 blocos; o resto é 1 bloco em cima do
   chão. */
void vegetacaoNovaEm(int tipo, int x, int z)
{
    int chao = alturaDoTerreno(x, z), altura = 1, i;

    if (tipo == CACTO)
        altura = 1 + (int)(espalha(x, z, CANAL_DUNAS) * 3.0f);   /* 1..3 */
    for (i = 1; i <= altura; i++)
        colocaBloco(tipo, x, chao + i, z);
}


/* ================================================================== */
/* ATALHO DE DEMONSTRAÇÃO (tecla J)                                   */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* Procura o deserto mais próximo do personagem, em anéis quadrados   */
/* cada vez maiores (de 8 em 8 blocos, até 800), e o leva para lá, em */
/* pé sobre o chão, como a tecla K (saltoDemonstracao). Não precisa   */
/* gerar nada para procurar: pesoDeserto é só uma conta sobre (x, z), */
/* então dá para "olhar" o clima de qualquer lugar do mundo sem que   */
/* aquele pedaço exista na memória.                                   */
/* ------------------------------------------------------------------ */

void vaiParaDeserto(void)
{
    int cx = (int)floorf(jogadorX), cz = (int)floorf(jogadorZ);
    int r, dx, dz, y;

    for (r = 0; r <= 800; r += 8)
        for (dx = -r; dx <= r; dx += 8)
            for (dz = -r; dz <= r; dz += 8) {
                int x = cx + dx, z = cz + dz;

                if (abs(dx) != r && abs(dz) != r) continue;   /* só o anel */
                if (pesoDeserto(x, z) < 0.95f) continue;
                if (pocaDeLava(x, z, alturaDoTerreno(x, z))) continue;
                if (vegetacaoDoBioma(x, z) != VAZIO) continue;   /* nada de cacto */

                jogadorX = x + 0.5f;
                jogadorZ = z + 0.5f;
                atualizaPedacos();          /* gera o chão de destino */
                y = topoDaColuna(x, z);
                jogadorY = y < 0 ? ALTURA_MUNDO - 2.0f : (float)(y + 1);
                velocidadeY = 0.0f;
                return;
            }
    printf("Nenhum deserto a menos de 800 blocos.\n");
}
