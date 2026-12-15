/*
 * novo/chefe.h: o chefe invocado, o TOTEM DE BASALTO.
 *
 * Um segundo caminho para vencer o jogo, além do ouro no altar:
 *   1. montar um T de BASALTO (4 blocos: um pé, e em cima dele uma
 *      barra de 3, deitada no eixo x ou no eixo z);
 *   2. colocar uma CABECA de pedra em cima de cada bloco da barra;
 *   3. ao pôr a última cabeça, as 7 peças somem e o totem acorda;
 *   4. derrotar o totem abre a tela de vitória.
 *
 * O totem é um inimigo do vetor inimigos[] (tipo TIPO_CHEFE), maior que
 * os outros: tem caixa própria (larguraDoInimigo, alturaDoInimigo, em
 * novo/inimigos.c). Anda aos saltos e, ao cair, faz um tremor que fere
 * quem está perto; de longe, cospe bolas de fogo em linha reta.
 */

#ifndef NOVO_CHEFE_H
#define NOVO_CHEFE_H

#define VIDA_CHEFE     60       /* 15 golpes de espada, 30 de mão */
#define LARGURA_CHEFE  1.0f
#define ALTURA_CHEFE   3.4f     /* base (1) + 3 cabeças de 0,8 */

/* Chamada por colocaBlocoMirado (mine.c) depois de pôr um bloco:
   se ele é uma cabeça que completa o T, faz a invocação. */
void verificaInvocacao(int x, int y, int z, int tipo);

/* O totem (despachados por novo/inimigos.c) */
void atualizaChefe(Inimigo *e, float dt);
void desenhaChefe(const Inimigo *e);
void chefeDerrotado(const Inimigo *e);  /* vida chegou a 0: vitória */
const Inimigo *chefeAtivo(void);        /* o totem acordado, ou NULL */
int  totemDerrotado(void);              /* 1 depois de vencê-lo */

/* Bolas de fogo (como as flechas: atualizadas e desenhadas à parte) */
void atualizaBolasDeFogo(float dt);
void desenhaBolasDeFogo(void);
void limpaBolasDeFogo(void);

/* HUD: nome e barra de vida do totem, no alto da tela */
void desenhaVidaDoChefe(void);

#endif /* NOVO_CHEFE_H */
