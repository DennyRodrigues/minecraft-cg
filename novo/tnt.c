/*
 * novo/tnt.c: o bloco de TNT aceso, do pavio à explosão.
 *
 * Usa do mine.c: colocaBloco, registraAlteracao, caixa; e de novo/:
 * explosaoEm (explosivo.c), faiscaPavio e somPavio (efeitos.c).
 */

#include "../jogo.h"

#define MAX_TNT 16

/* ------------------------------------------------------------------ */
/* Por que o TNT aceso sai do mundo e vira uma lista à parte?         */
/*                                                                    */
/* Um bloco do mundo é só um número num vetor de pedaços, desenhado   */
/* pela display list do pedaço (aula de otimização): não tem tempo    */
/* próprio, não pisca nem incha. Para animar, o TNT aceso precisa ser */
/* desenhado a cada quadro com a sua própria transformação, como um   */
/* inimigo. Então, ao acender:                                        */
/*   1. o bloco vira VAZIO (colocaBloco + registraAlteracao, como um  */
/*      bloco quebrado), e o pedaço é regravado sem ele;              */
/*   2. a posição e o tempo do pavio entram no vetor acesos[];        */
/*   3. a cada quadro, o tempo diminui; em zero, explosaoEm.          */
/* ------------------------------------------------------------------ */

typedef struct {
    int   x, y, z;              /* o bloco onde estava */
    float pavio;                /* s até explodir */
    float total;                /* o pavio inicial, para a animação */
} TNTAceso;

static TNTAceso acesos[MAX_TNT];
static int      numAcesos = 0;

void acendeTNT(int x, int y, int z, int curto)
{
    TNTAceso *t;

    if (numAcesos >= MAX_TNT) return;
    colocaBloco(VAZIO, x, y, z);
    registraAlteracao(x, y, z, VAZIO);

    t = &acesos[numAcesos++];
    t->x = x;  t->y = y;  t->z = z;
    t->total = t->pavio = curto ? PAVIO_CURTO_TNT : TEMPO_PAVIO_TNT;
    somPavio(x + 0.5f, y + 0.5f, z + 0.5f);
}

/* Explodir pode acender outros TNT (explosaoEm chama acendeTNT), que
   entram no fim do vetor. Por isso o TNT que explode sai do vetor
   ANTES da explosão, e o laço não avança o índice quando remove. */
void atualizaTNT(float dt)
{
    int i = 0;

    while (i < numAcesos) {
        TNTAceso *t = &acesos[i];

        t->pavio -= dt;
        faiscaPavio(t->x + 0.5f, t->y + 1.05f, t->z + 0.5f);   /* do pavio, no topo */
        if (t->pavio <= 0.0f) {
            float cx = t->x + 0.5f, cy = t->y + 0.5f, cz = t->z + 0.5f;

            acesos[i] = acesos[--numAcesos];        /* troca pela última */
            explosaoEm(cx, cy, cz, RAIO_CRATERA_TNT, NULL);
        } else
            i++;
    }
}

/* ------------------------------------------------------------------ */
/* Desenho: o cubo do TNT (caixa com a textura do atlas) no lugar do  */
/* bloco, com os mesmos avisos do explosivo:                          */
/*   - PISCA entre a textura e branco, mais depressa perto do fim:    */
/*     a frequência vai de 3 a 12 Hz conforme o pavio queima;         */
/*   - INCHA até 15%, em volta do centro do bloco: leva o centro à    */
/*     origem, escala e devolve (a ordem das transformações).         */
/* ------------------------------------------------------------------ */

void desenhaTNTAceso(void)
{
    int i;

    for (i = 0; i < numAcesos; i++) {
        const TNTAceso *t = &acesos[i];
        float p = 1.0f - t->pavio / t->total;          /* 0..1: quanto já queimou */
        float hz = 3.0f + 9.0f * p;
        int branco = sinf(t->pavio * hz * 2.0f * PI) > 0.3f;
        float s = 1.0f + 0.15f * p;

        glPushMatrix();
        glTranslatef(t->x + 0.5f, t->y + 0.5f, t->z + 0.5f);   /* centro */
        glScalef(s, s, s);
        caixa(branco ? COR_PISCA : TNT, -0.5f, -0.5f, -0.5f, 1.0f, 1.0f, 1.0f);
        glPopMatrix();
    }
}
