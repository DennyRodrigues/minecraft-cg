/*
 * novo/inimigos.c: o que os inimigos novos têm em comum: sorteio do
 * tipo, a escolha da função de cada tipo, física, visão e cores.
 *
 * Usa do mine.c: inimigos[], numInimigos, moveCaixa, blocoSolido e a
 * posição do personagem.
 */

#include "../jogo.h"

/* Ao surgir, criaInimigo (mine.c) faz um zumbi; aqui, um sorteio pode
   trocá-lo por um arqueiro ou um explosivo. O rand() serve: o tipo de
   um inimigo não precisa se repetir (como o lugar em que ele surge). */
void sorteiaTipoInimigo(Inimigo *e)
{
    float r = rand() / (float)RAND_MAX;

    e->estado = 0;
    e->temporizador = 0.0f;
    if (r < CHANCE_ARQUEIRO) {
        e->tipo = TIPO_ARQUEIRO;
        e->vida = 6;
        e->temporizador = 1.5f;             /* demora um pouco no 1º tiro */
    } else if (r < CHANCE_ARQUEIRO + CHANCE_EXPLOSIVO) {
        e->tipo = TIPO_EXPLOSIVO;
        e->vida = 4;
    }
}

/* ------------------------------------------------------------------ */
/* Despacho por tipo. atualizaInimigo e desenhaInimigo, do mine.c,    */
/* chamam estas funções primeiro: se o inimigo é de um tipo novo, a   */
/* função do tipo faz o trabalho e devolve 1, e o código do zumbi nem */
/* roda. Para um zumbi devolvem 0, e tudo segue como nas aulas.       */
/* ------------------------------------------------------------------ */

int atualizaInimigoNovo(Inimigo *e, float dt)
{
    if (e->vida <= 0) return 1;             /* morto, esperando a remoção */
    switch (e->tipo) {
        case TIPO_ARQUEIRO:  atualizaArqueiro(e, dt);  return 1;
        case TIPO_EXPLOSIVO: atualizaExplosivo(e, dt); return 1;
        case TIPO_CHEFE:     atualizaChefe(e, dt);     return 1;
        default:             return 0;
    }
}

int desenhaInimigoNovo(const Inimigo *e)
{
    if (e->vida <= 0) return 1;
    switch (e->tipo) {
        case TIPO_ARQUEIRO:  desenhaArqueiro(e);  return 1;
        case TIPO_EXPLOSIVO: desenhaExplosivo(e); return 1;
        case TIPO_CHEFE:     desenhaChefe(e);     return 1;
        default:             return 0;
    }
}

/* O explosivo não fere encostando: o perigo dele é a explosão. */
int inimigoFereNoContato(const Inimigo *e)
{
    return e->vida > 0 && e->tipo != TIPO_EXPLOSIVO;
}

const char *causaDoContato(const Inimigo *e)
{
    switch (e->tipo) {
        case TIPO_ARQUEIRO: return "Derrotado por um arqueiro";
        case TIPO_CHEFE:    return "Esmagado pelo totem de basalto";
        default:            return "Derrotado por um zumbi";
    }
}

/* ------------------------------------------------------------------ */
/* A caixa de cada inimigo. Nas aulas era uma constante só            */
/* (LARGURA_INIMIGO x ALTURA_INIMIGO, igual à do personagem); o totem */
/* tem 1 x 3,4. Os lugares do mine.c que usam a caixa (mira, contato, */
/* bloco que prenderia um inimigo) e a física (moveInimigo) perguntam */
/* aqui.                                                              */
/* ------------------------------------------------------------------ */

float larguraDoInimigo(const Inimigo *e)
{
    return e->tipo == TIPO_CHEFE ? LARGURA_CHEFE : LARGURA_INIMIGO;
}

float alturaDoInimigo(const Inimigo *e)
{
    return e->tipo == TIPO_CHEFE ? ALTURA_CHEFE : ALTURA_INIMIGO;
}

/* De dia, os inimigos somem um por segundo (mine.c). O totem não: ele
   só sai derrotado, ou quando o personagem morre. -1: nenhum some. */
int inimigoQueSome(void)
{
    int i;
    for (i = 0; i < numInimigos; i++)
        if (inimigos[i].tipo != TIPO_CHEFE) return i;
    return -1;
}

/* Um inimigo acabou de chegar a vida 0, por golpe ou por explosão. Por
   enquanto só o totem tem algo a fazer: a vitória (novo/chefe.c). */
void inimigoDerrotado(const Inimigo *e)
{
    if (e->tipo == TIPO_CHEFE) chefeDerrotado(e);
}

/* Tira do vetor os inimigos com vida 0 (a explosão pode matar vários de
   uma vez). Compactação: percorre o vetor copiando só os vivos para a
   frente; a ordem dos vivos se mantém. */
void removeInimigosMortos(void)
{
    int i, n = 0;

    for (i = 0; i < numInimigos; i++) {
        if (inimigos[i].vida > 0) inimigos[n++] = inimigos[i];
        else inimigoDerrotado(&inimigos[i]);
    }
    numInimigos = n;
}

float distanciaAoJogador(const Inimigo *e, float *dx, float *dz)
{
    *dx = jogadorX - e->x;
    *dz = jogadorZ - e->z;
    return sqrtf(*dx * *dx + *dz * *dz);
}

/* ------------------------------------------------------------------ */
/* Física comum: a mesma do zumbi das aulas (atualizaInimigo), só com */
/* a direção e a velocidade como parâmetros. (mx, mz) é a direção     */
/* desejada no chão, unitária, ou (0, 0) para ficar parado.           */
/*   - velocidade horizontal = direção x velocidade + recuo, e o      */
/*     recuo (kx, kz) de um golpe se esgota depressa;                 */
/*   - gravidade e colisão eixo a eixo (moveCaixa, semana 9);         */
/*   - barrado na horizontal e apoiado: pula (sobe um degrau);        */
/*   - animação das pernas: a fase avança com o que ele realmente     */
/*     andou, e a amplitude vai a zero quando ele para.               */
/* Devolve os bits de moveCaixa (BLOQ_BAIXO etc.): o totem usa o      */
/* BLOQ_BAIXO para saber que pousou.                                  */
/* ------------------------------------------------------------------ */

int moveInimigo(Inimigo *e, float mx, float mz, float velocidade, float dt)
{
    float antesX = e->x, antesZ = e->z, andou;
    float vx = mx * velocidade + e->kx;
    float vz = mz * velocidade + e->kz;
    int b;

    e->kx -= e->kx * fminf(1.0f, 8.0f * dt);
    e->kz -= e->kz * fminf(1.0f, 8.0f * dt);

    e->vy -= GRAVIDADE * dt;
    if (e->vy < -VELOCIDADE_QUEDA_MAXIMA) e->vy = -VELOCIDADE_QUEDA_MAXIMA;

    b = moveCaixa(&e->x, &e->y, &e->z, larguraDoInimigo(e), alturaDoInimigo(e),
                  vx * dt, e->vy * dt, vz * dt);
    if (b & (BLOQ_BAIXO | BLOQ_CIMA)) e->vy = 0.0f;
    if ((b & BLOQ_BAIXO) && (b & (BLOQ_X | BLOQ_Z)) && (mx != 0.0f || mz != 0.0f))
        e->vy = VELOCIDADE_PULO;

    andou = sqrtf((e->x - antesX) * (e->x - antesX) + (e->z - antesZ) * (e->z - antesZ));
    e->fase += andou * FASE_POR_BLOCO;
    e->amplitude += (andou > 0.0f ? 1.0f : -1.0f) * VELOCIDADE_AMPLITUDE * dt;
    if (e->amplitude > 1.0f) e->amplitude = 1.0f;
    if (e->amplitude < 0.0f) e->amplitude = 0.0f;

    if (e->ferido > 0.0f) e->ferido -= dt;
    return b;                               /* o que barrou (o totem usa) */
}

/* ------------------------------------------------------------------ */
/* Linha de visão: o segmento de A a B passa só por células livres?   */
/* Anda pelo segmento em passos de 0,25 bloco e testa a célula de     */
/* cada ponto. É mais simples que o percurso em grade da mira         */
/* (Amanatides e Woo, semana 9) e basta aqui: um passo de 1/4 de      */
/* bloco não pula paredes, só pode "raspar" uma quina.                */
/* ------------------------------------------------------------------ */

int linhaDeVisao(float ax, float ay, float az, float bx, float by, float bz)
{
    float dx = bx - ax, dy = by - ay, dz = bz - az;
    float comprimento = sqrtf(dx * dx + dy * dy + dz * dz);
    int passos = (int)(comprimento / 0.25f), i;

    for (i = 1; i < passos; i++) {
        float t = (float)i / passos;
        if (blocoSolido((int)floorf(ax + dx * t), (int)floorf(ay + dy * t),
                        (int)floorf(az + dz * t)))
            return 0;
    }
    return 1;
}

/* Cores sólidas das peças dos inimigos novos (ver inimigos.h) */
int corDaFaceNova(int tipo, float *r, float *g, float *b)
{
    switch (tipo) {
        case COR_OSSO:        *r = 0.86f; *g = 0.84f; *b = 0.78f; return 1;
        case COR_OSSO_ESCURO: *r = 0.30f; *g = 0.28f; *b = 0.26f; return 1;
        case COR_ARCO:        *r = 0.45f; *g = 0.28f; *b = 0.12f; return 1;
        case COR_FLECHA:      *r = 0.60f; *g = 0.45f; *b = 0.25f; return 1;
        case COR_PONTA:       *r = 0.55f; *g = 0.57f; *b = 0.62f; return 1;
        case COR_PEDRA_VIVA:  *r = 0.38f; *g = 0.58f; *b = 0.22f; return 1;
        case COR_PEDRA_ESCURA:*r = 0.10f; *g = 0.22f; *b = 0.08f; return 1;
        case COR_OLHO_BRASA:  *r = 1.00f; *g = 0.75f; *b = 0.10f; return 1;
        case COR_MUSGO:       *r = 0.24f; *g = 0.42f; *b = 0.13f; return 1;
        case COR_PISCA:       *r = 1.00f; *g = 1.00f; *b = 1.00f; return 1;
        case COR_FENDA:       *r = 0.50f; *g = 0.16f; *b = 0.05f; return 1;
        default:              return 0;
    }
}
