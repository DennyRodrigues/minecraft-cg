/*
 * novo/tnt.h: o bloco de TNT.
 *
 * Um bloco que explode. O botão esquerdo nele não quebra: ACENDE o
 * pavio. Aceso, ele sai do mundo e vira um "TNT aceso" (uma lista à
 * parte, como as flechas), que pisca, incha e solta faíscas por
 * TEMPO_PAVIO_TNT segundos e então explode com explosaoEm (a mesma
 * explosão do explosivo, novo/explosivo.c), com uma cratera maior.
 *
 * Outra explosão que alcança um TNT o acende com pavio curto: a reação
 * em cadeia. Uma bola de fogo do totem que acerta um TNT também o acende.
 */

#ifndef NOVO_TNT_H
#define NOVO_TNT_H

#define TEMPO_PAVIO_TNT   3.0f  /* s do pavio aceso até explodir */
#define PAVIO_CURTO_TNT   0.5f  /* aceso por outra explosão: quase na hora */
#define RAIO_CRATERA_TNT  3.2f  /* maior que a do explosivo (2,6) */

/* Acende o TNT do bloco (x, y, z): tira o bloco e começa o pavio.
   curto = 1 quando quem acende é outra explosão. */
void acendeTNT(int x, int y, int z, int curto);

void atualizaTNT(float dt);     /* a cada quadro, em atualizaJogo */
void desenhaTNTAceso(void);     /* com os inimigos, na cena */

/* A explosão (novo/explosivo.c), também usada pelo TNT */
void explosaoEm(float cx, float cy, float cz, float raio, const Inimigo *fonte);

#endif /* NOVO_TNT_H */
