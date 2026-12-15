/*
 * novo/bioma.h: o bioma deserto, os lagos congelados, o minério de ouro
 * e as plantas novas na geração procedural.
 *
 * Requisitos: "1 novo bioma gerado proceduralmente, com blocos e
 * vegetação próprios" e as "3 novas plantas em planos cruzados" (a
 * posição delas no mundo; o desenho está em novo/blocos.c).
 */

#ifndef NOVO_BIOMA_H
#define NOVO_BIOMA_H

/* Canais do espalhamento (ver espalha, no mine.c). As aulas usam o 0
   (relevo) e o 1 (vegetação). Cada sorteio novo tem o seu canal, para
   não mexer nos sorteios que já existiam: as árvores das aulas
   continuam exatamente nos mesmos lugares. */
#define CANAL_TEMPERATURA  2u
#define CANAL_DUNAS        3u
#define CANAL_POCAS        4u
#define CANAL_PEPITA       5u
#define CANAL_FLOR         6u
#define CANAL_VEG_DESERTO  7u
#define CANAL_MINERIO      8u   /* + y: um canal por andar (8 a 39) */

/* Parâmetros do clima */
#define FREQ_TEMPERATURA   0.008f  /* uma célula da grade a cada ~125 blocos */
#define LIMIAR_DESERTO     0.60f   /* acima disto, deserto (~30% do mundo) */
#define LIMIAR_FRIO        0.35f   /* abaixo disto, a água congela */
#define FAIXA_CLIMA        0.04f   /* largura da transição, em temperatura */
#define RAIO_SEM_BIOMA     32.0f   /* perto do início, o mundo das aulas */
#define RAIO_BIOMA_PLENO   56.0f

/* Relevo do deserto */
#define ALTURA_DESERTO     (NIVEL_AGUA + 3)   /* planície pouco acima do mar */
#define AMPLITUDE_DUNAS    4.0f
#define FREQ_DUNAS         0.07f

/* Raridades */
#define PROB_MINERIO        0.006f  /* ouro na pedra, em qualquer lugar */
#define PROB_MINERIO_DESERTO 0.03f  /* ouro no arenito do deserto */
#define PROB_PEPITA         0.004f  /* ouro aflorando na areia */
#define PROB_CACTO          0.008f
#define PROB_ARBUSTO        0.02f

/* Peso do deserto e do frio na coluna (x, z), de 0 a 1 */
float pesoDeserto(int x, int z);
float pesoFrio(int x, int z);

/* Ganchos da geração (chamados no mine.c) */
int  alturaComBioma(int x, int z, int h);   /* em alturaDoTerreno */
int  colunaDoBioma(int x, int z, int h);    /* em colunaEm: 1 se gerou */
int  rochaEm(int x, int y, int z);          /* PEDRA ou MINERIO_OURO */
int  liquidoEm(int x, int y, int z);        /* AGUA ou GELO */
int  vegetacaoDoBioma(int x, int z);        /* -1: fora do deserto */
int  plantaDaGrama(int x, int z);           /* PLANTA, FLOR_VERMELHA ou COGUMELO */
void vegetacaoNovaEm(int tipo, int x, int z);

/* Tecla J: leva o personagem ao deserto mais próximo */
void vaiParaDeserto(void);

#endif /* NOVO_BIOMA_H */
