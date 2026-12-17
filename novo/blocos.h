/*
 * novo/blocos.h: os tipos de bloco e as células do atlas do seminário.
 *
 * Requisitos atendidos aqui (a parte de "cadastro"; o comportamento de
 * cada bloco fica no módulo do assunto dele):
 *   - 6 blocos novos com textura no atlas, 1 transparente:
 *     ARENITO, CACTO, LAVA, MINERIO_OURO, ALTAR e GELO (o transparente)
 *   - o bloco que emite luz: TOCHA (a luz em si fica em novo/tochas.c)
 *   - 3 plantas novas em planos cruzados: ARBUSTO_SECO, FLOR_VERMELHA e
 *     COGUMELO
 *   - (extra) BASALTO e CABECA, as peças da invocação do chefe
 *     (novo/chefe.c), e TNT, o bloco que explode (novo/tnt.c)
 *
 * Este arquivo é incluído pelo jogo.h, logo depois dos tipos das aulas
 * (VAZIO a MACA, de 0 a 23), por isso a numeração continua do 24. O
 * NUM_TIPOS, que dá o tamanho dos vetores indexados pelo tipo, passou a
 * ser definido aqui, depois do último tipo.
 */

#ifndef NOVO_BLOCOS_H
#define NOVO_BLOCOS_H

/* ------------------------------------------------------------------ */
/* Tipos novos                                                        */
/* ------------------------------------------------------------------ */
#define ARENITO        24   /* camada sob a areia do deserto */
#define CACTO          25   /* fere quem encosta (novo/vida.c) */
#define LAVA           26   /* líquida, com shader (novo/lava.c); fere */
#define MINERIO_OURO   27   /* o objetivo (novo/objetivo.c) */
#define ALTAR          28   /* onde o ouro é entregue */
#define GELO           29   /* semitransparente, sobre os lagos frios */
#define TOCHA          30   /* emite luz pontual (novo/tochas.c) */
#define ARBUSTO_SECO   31   /* plantas em planos cruzados */
#define FLOR_VERMELHA  32
#define COGUMELO       33
#define PICARETA       34   /* ferramentas: só na mão, nunca no mundo */
#define ESPADA         35   /* (novo/ferramentas.c) */
#define BASALTO        36   /* pedra escura: o T da invocação (novo/chefe.c) */
#define CABECA         37   /* cabeça de pedra: 3 em cima do T acordam o chefe */
#define ARCO           38   /* arma de longe: puxar e soltar (novo/ferramentas.c) */
#define TNT            39   /* explode: o clique acende o pavio (novo/tnt.c) */

#define NUM_TIPOS      40   /* tamanho dos vetores indexados pelo tipo */

/* ------------------------------------------------------------------ */
/* Células novas do atlas (o atlas passou de 4 x 4 para 8 x 8; as 11  */
/* células das aulas, de 0 a 10, ficaram com o mesmo número). O       */
/* desenho de cada uma está em ferramentas/gera_atlas.py.             */
/* ------------------------------------------------------------------ */
#define CEL_ARENITO_LADO 11
#define CEL_ARENITO_TOPO 12
#define CEL_CACTO_LADO   13
#define CEL_CACTO_TOPO   14
#define CEL_LAVA         15
#define CEL_OURO         16
#define CEL_ALTAR_TOPO   17
#define CEL_ALTAR_LADO   18
#define CEL_GELO         19
#define CEL_TOCHA        20
#define CEL_ARBUSTO      21
#define CEL_FLOR_VERMELHA 22
#define CEL_COGUMELO     23
#define CEL_FLOR         24  /* a flor das aulas (PLANTA), agora amarela */
#define CEL_PICARETA     25  /* ferramentas (novo/ferramentas.c) */
#define CEL_ESPADA       26
#define CEL_RACHADURA_1  27  /* três estágios da quebra */
#define CEL_ALTAR_LADO_1 30  /* lado do altar com 1 a 5 ouros: 30 a 34 */
#define CEL_ALTAR_TOPO_OURO     35  /* topo com ouro (1 a 4 entregues) */
#define CEL_ALTAR_TOPO_COMPLETO 36  /* topo do altar completo (5)     */
#define CEL_BASALTO_LADO 37
#define CEL_BASALTO_TOPO 38
#define CEL_CABECA_FRENTE 39 /* o rosto nos 4 lados: um totem olha para */
#define CEL_CABECA_TOPO  40  /* todas as direções                      */
#define CEL_ARCO         41
#define CEL_TNT_LADO     42
#define CEL_TNT_TOPO     43

#define ALFA_GELO 170        /* 0,67: mais opaco que o vidro (0,4) */

/* ------------------------------------------------------------------ */
/* Consultas por tipo. Cada função de mine.c que decide algo pelo     */
/* tipo (célula da face, passada, nome, som, cor das partículas...)   */
/* trata os tipos das aulas e, no caso "default", pergunta a estas.   */
/* ------------------------------------------------------------------ */
int  celulaDaFaceNova(int tipo, int face);  /* SEM_TEXTURA se não é tipo novo */
int  passadaDoBlocoNovo(int tipo);          /* -1 se não é tipo novo */
int  ehPlanoCruzado(int tipo);              /* plantas e tocha (inclui PLANTA) */
int  celulaDoPlano(int tipo);               /* célula de um tipo em plano cruzado */
int  blocoAtravessavel(int tipo);           /* ar, líquidos, plantas, tocha */
int  ehLiquido(int tipo);                   /* água e lava: a mira atravessa */
int  ehFerramenta(int tipo);                /* picareta e espada */
const char *nomeDoTipoNovo(int tipo);       /* NULL se não é tipo novo */
const char *materialSomNovo(int tipo);      /* idem: "pedra", "areia"... */
int  corBlocoNova(int tipo, float *r, float *g, float *b);  /* 1 se tratou */
int  materialNovo(int tipo, float especular[3], float *brilho);  /* idem */

/* Ícone de um tipo em plano cruzado na barra de itens: um quadrado com
   a imagem, de frente, em vez do cubo girado dos outros blocos. */
void desenhaIconePlano(int tipo, float x, float y, float lado);

/* ------------------------------------------------------------------ */
/* Barra de itens com três páginas (tecla B, em ciclo). Página 1: os  */
/* blocos das aulas e a flor; página 2: ferramentas e blocos novos;   */
/* página 3: plantas novas, basalto, cabeça de pedra e TNT.          */
/* ------------------------------------------------------------------ */
#define NUM_PAGINAS 3
extern int paginaBarra;                     /* 0, 1 ou 2 */
void alternaPaginaBarra(void);

/* O jogo começa com ITENS_INICIAIS de cada bloco novo, ouro incluído; ferramentas com 1 */
#define ITENS_INICIAIS 5
void itensIniciaisNovos(void);

#endif /* NOVO_BLOCOS_H */
