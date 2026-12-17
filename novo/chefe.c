/*
 * novo/chefe.c: a invocação e o chefe, o TOTEM DE BASALTO.
 *
 * Usa do mine.c: blocoNoMundo, colocaBloco, registraAlteracao,
 * criaInimigo, inimigos[], caixa, emitir, danoAoJogador, velocidadeY,
 * liberaCursor; e de novo/: moveInimigo, linhaDeVisao, efeitoExplosao,
 * os sons do totem e somVitoria (efeitos.c), mostraAviso.
 */

#include "../jogo.h"

#define ESPERA_SALTO     1.3f   /* s parado entre dois saltos */
#define PREPARO_SALTO    0.35f  /* s finais da espera: o corpo se agacha */
#define IMPULSO_SALTO    9.0f   /* blocos/s para cima: sobe ~2 blocos */
#define ALCANCE_SALTO    6.0f   /* até onde vai num salto */
#define RAIO_TREMOR      5.0f   /* o pouso fere até esta distância */
#define DANO_TREMOR      6      /* no centro; cai com a distância */
#define FOLGA_SALTO      1.5f   /* cai a esta distância do personagem */
#define RECARGA_FOGO     3.0f   /* s entre duas bolas de fogo */
#define ALCANCE_FOGO     22.0f
#define VELOCIDADE_FOGO  9.0f   /* blocos/s, em linha reta */
#define DANO_FOGO        4
#define MAX_BOLAS        8

#define NO_CHAO 0               /* valores de e->estado */
#define NO_AR   1

/* Só existe um totem por vez; o que é dele e não cabe na estrutura
   Inimigo (comum a todos) fica aqui. */
static float recargaFogo = RECARGA_FOGO;
static float impacto = 0.0f;    /* s restantes do achatamento do pouso */
static float saltoX, saltoZ;    /* velocidade horizontal do salto atual */
static float relogio = 0.0f;    /* tempo de vida, para a animação */
static int   derrotado = 0;     /* 1 depois da vitória sobre o totem */

int totemDerrotado(void)
{
    return derrotado;
}

const Inimigo *chefeAtivo(void)
{
    int i;
    for (i = 0; i < numInimigos; i++)
        if (inimigos[i].tipo == TIPO_CHEFE && inimigos[i].vida > 0)
            return &inimigos[i];
    return NULL;
}

/* ================================================================== */
/* A INVOCAÇÃO                                                        */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* O padrão, visto de frente (eixo x; no eixo z é o mesmo, girado):   */
/*                                                                    */
/*     y+2    C  C  C        C = CABECA                               */
/*     y+1    B  B  B        B = BASALTO                              */
/*     y      .  B  .        (os cantos de baixo podem ter qualquer   */
/*            -1 0 +1         coisa)                                  */
/*                                                                    */
/* Quem chama passa a cabeça que acabou de ser posta, (x, y, z). Ela  */
/* pode ser qualquer uma das 3: a da esquerda, a do meio ou a da      */
/* direita. Então testamos as 6 hipóteses (2 eixos x 3 posições):     */
/* para cada uma, o centro da barra está em (x, y-1, z) deslocado de  */
/* 0 ou ±1 ao longo do eixo, e conferimos os 7 blocos. A primeira     */
/* hipótese que bate é a invocação.                                   */
/*                                                                    */
/* Cada um dos 7 blocos sai do mundo com registraAlteracao, como um   */
/* bloco quebrado: a escultura não volta quando o pedaço é gerado de  */
/* novo (semana 12).                                                  */
/* ------------------------------------------------------------------ */

static int padraoT(int cx, int cy, int cz, int ex, int ez)
{
    int k;

    if (blocoNoMundo(cx, cy - 1, cz) != BASALTO) return 0;     /* o pé */
    for (k = -1; k <= 1; k++) {
        if (blocoNoMundo(cx + k * ex, cy, cz + k * ez) != BASALTO) return 0;
        if (blocoNoMundo(cx + k * ex, cy + 1, cz + k * ez) != CABECA) return 0;
    }
    return 1;
}

static void removeBloco(int x, int y, int z)
{
    colocaBloco(VAZIO, x, y, z);
    registraAlteracao(x, y, z, VAZIO);
}

static void acordaTotem(float x, float y, float z)
{
    Inimigo *e;
    int i;

    /* Vetor cheio: o totem toma o lugar do último inimigo comum */
    if (numInimigos >= MAX_INIMIGOS) numInimigos--;
    if (!criaInimigo(x, y, z)) return;

    e = &inimigos[numInimigos - 1];
    e->tipo = TIPO_CHEFE;
    e->vida = VIDA_CHEFE;
    e->estado = NO_CHAO;
    e->temporizador = 1.5f;                 /* um respiro antes do 1º salto */
    recargaFogo = RECARGA_FOGO;
    impacto = 0.0f;
    relogio = 0.0f;

    efeitoExplosao(x, y + 1.5f, z);         /* fogo, fumaça e o estrondo */
    somTotemDesperta(x, y, z);              /* e o gemido de pedra */
    for (i = 0; i < 3; i++)
        emitir(S11_POEIRA, x, y + i, z, 12, 0.25f, 0.24f, 0.28f);
    mostraAviso("O totem de basalto despertou!");
}

void verificaInvocacao(int x, int y, int z, int tipo)
{
    static const int eixos[2][2] = { { 1, 0 }, { 0, 1 } };
    int a, k;

    if (tipo != CABECA) return;
    for (a = 0; a < 2; a++) {
        int ex = eixos[a][0], ez = eixos[a][1];

        for (k = -1; k <= 1; k++) {
            int cx = x - k * ex, cy = y - 1, cz = z - k * ez;   /* centro da barra */

            if (!padraoT(cx, cy, cz, ex, ez)) continue;
            if (chefeAtivo() != NULL) {
                mostraAviso("O totem de basalto ja esta acordado");
                return;
            }
            removeBloco(cx, cy - 1, cz);
            for (k = -1; k <= 1; k++) {
                removeBloco(cx + k * ex, cy, cz + k * ez);
                removeBloco(cx + k * ex, cy + 1, cz + k * ez);
            }
            acordaTotem(cx + 0.5f, (float)(cy - 1), cz + 0.5f);
            return;
        }
    }
}

/* ================================================================== */
/* BOLAS DE FOGO                                                      */
/* ================================================================== */

typedef struct {
    float x, y, z;
    float vx, vy, vz;
    float vida;
} Bola;

static Bola bolas[MAX_BOLAS];
static int  numBolas = 0;

void limpaBolasDeFogo(void)
{
    numBolas = 0;
}

/* Mira direta: a bola sai da cabeça de cima e anda em linha reta, sem
   gravidade, até o peito do personagem. Ao contrário da flecha
   (balística, novo/arqueiro.c), ela é lenta: dá para desviar andando
   de lado. A direção é o vetor até o alvo dividido pelo comprimento. */
static void cospeFogo(const Inimigo *e)
{
    float ox = e->x, oy = e->y + 3.0f, oz = e->z;
    float dx = jogadorX - ox, dy = jogadorY + 1.2f - oy, dz = jogadorZ - oz;
    float d = sqrtf(dx * dx + dy * dy + dz * dz);
    Bola *b;

    if (numBolas >= MAX_BOLAS || d < 0.01f) return;
    b = &bolas[numBolas++];
    b->x = ox;  b->y = oy;  b->z = oz;
    b->vx = dx / d * VELOCIDADE_FOGO;
    b->vy = dy / d * VELOCIDADE_FOGO;
    b->vz = dz / d * VELOCIDADE_FOGO;
    b->vida = ALCANCE_FOGO / VELOCIDADE_FOGO + 0.5f;
    faiscaPavio(ox, oy, oz);
    somBolaDeFogo(ox, oy, oz);              /* o sopro do fogo */
}

static int dentroDoJogador(float x, float y, float z)
{
    float meia = LARGURA_JOGADOR / 2.0f + 0.15f;    /* a bola tem tamanho */
    return x > jogadorX - meia && x < jogadorX + meia &&
           z > jogadorZ - meia && z < jogadorZ + meia &&
           y > jogadorY - 0.15f && y < jogadorY + ALTURA_JOGADOR + 0.15f;
}

/* Mesmo esquema das flechas: subpassos de no máximo 0,2 bloco, para a
   bola não atravessar uma parede num quadro lento. */
void atualizaBolasDeFogo(float dt)
{
    int i = 0;

    while (i < numBolas) {
        Bola *b = &bolas[i];
        int some = 0, passos = 1 + (int)(VELOCIDADE_FOGO * dt / 0.2f), p;
        float h = dt / passos;

        b->vida -= dt;
        if (b->vida <= 0.0f) some = 1;
        for (p = 0; p < passos && !some; p++) {
            b->x += b->vx * h;  b->y += b->vy * h;  b->z += b->vz * h;
            if (dentroDoJogador(b->x, b->y, b->z)) {
                danoAoJogador(DANO_FOGO, "Queimado pelo totem de basalto", 0);
                some = 1;
            } else if (blocoSolido((int)floorf(b->x), (int)floorf(b->y),
                                   (int)floorf(b->z))) {
                int bx = (int)floorf(b->x), by = (int)floorf(b->y), bz = (int)floorf(b->z);
                if (blocoNoMundo(bx, by, bz) == TNT)    /* o fogo acende o TNT */
                    acendeTNT(bx, by, bz, 0);
                some = 1;
            }
        }
        if (some) {
            emitir(S11_EXPLOSAO, b->x, b->y, b->z, 10, 1.0f, 0.6f, 0.2f);
            somFlechaAcertou(b->x, b->y, b->z);
            bolas[i] = bolas[--numBolas];
        } else {
            if (rand() % 3 == 0)            /* rastro de brasas */
                emitir(S11_BRASA, b->x, b->y, b->z, 1, 1.0f, 0.5f, 0.1f);
            i++;
        }
    }
}

/* Um cubo pequeno, alaranjado e sem luz (brilha por conta própria,
   como a lava), girando em dois eixos para parecer uma chama viva. */
void desenhaBolasDeFogo(void)
{
    int i;

    if (numBolas == 0) return;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    for (i = 0; i < numBolas; i++) {
        const Bola *b = &bolas[i];
        float giro = b->vida * 400.0f;

        glPushMatrix();
        glTranslatef(b->x, b->y, b->z);
        glRotatef(giro, 0.0f, 1.0f, 0.0f);
        glRotatef(giro * 0.7f, 1.0f, 0.0f, 0.0f);
        glColor3f(1.0f, 0.55f, 0.10f);
        glutSolidCube(0.35f);
        glPopMatrix();
    }
    glPopAttrib();
}

/* ================================================================== */
/* COMPORTAMENTO                                                      */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* O totem anda aos SALTOS: uma máquina de dois estados.              */
/*                                                                    */
/*             espera acaba                                           */
/*   NO_CHAO ───────────────────► NO_AR                               */
/*      ▲   (impulso para cima       │                                */
/*      │    e para o personagem)    │ toca o chão                    */
/*      └────────────────────────────┘ (tremor)                       */
/*                                                                    */
/* O salto é um lançamento de projétil, como a flecha: velocidade     */
/* vertical IMPULSO_SALTO e a gravidade do jogo. O tempo de voo até   */
/* voltar à mesma altura é                                            */
/*                                                                    */
/*      t = 2 · v / g = 2 · 9 / 20 = 0,9 s                            */
/*                                                                    */
/* então, para cair a uma distância d, a velocidade horizontal é      */
/* d / t. Ele mira um pouco antes (FOLGA_SALTO) de onde o personagem  */
/* ESTÁ ao saltar, até ALCANCE_SALTO por salto: quem se move durante  */
/* o voo escapa, e quem fica parado leva o tremor quase no centro.    */
/*                                                                    */
/* O pouso é o TREMOR: dano com queda linear, como a explosão         */
/* (novo/explosivo.c), mas sem cratera: dano = DANO_TREMOR ·          */
/* (1 - d / RAIO_TREMOR), só se o personagem estiver no chão perto da */
/* mesma altura (pular na hora certa evita o tremor).                 */
/*                                                                    */
/* Ele é pesado: o recuo dos golpes (kx, kz, vy) fica bem menor que o */
/* dos outros inimigos, e o golpe não o tira do chão.                 */
/* ------------------------------------------------------------------ */

static void tremor(const Inimigo *e)
{
    float dx = jogadorX - e->x, dz = jogadorZ - e->z;
    float d = sqrtf(dx * dx + dz * dz);

    impacto = 0.25f;
    emitir(S11_POEIRA, e->x, e->y + 0.1f, e->z, 30, 0.35f, 0.33f, 0.36f);
    emitir(S11_FRAGMENTO, e->x, e->y + 0.1f, e->z, 12, 0.22f, 0.21f, 0.25f);
    somTotemPouso(e->x, e->y, e->z);        /* o baque */

    if (d < RAIO_TREMOR && jogadorNoChao && fabsf(jogadorY - e->y) < 1.5f) {
        int dano = (int)ceilf(DANO_TREMOR * (1.0f - d / RAIO_TREMOR));
        if (!danoAoJogador(dano, "Esmagado pelo totem de basalto", 0))
            velocidadeY = 6.0f;             /* o chão joga o personagem */
    }
}

void atualizaChefe(Inimigo *e, float dt)
{
    float dx, dz, d = distanciaAoJogador(e, &dx, &dz);

    relogio += dt;
    if (impacto > 0.0f) impacto -= dt;

    /* pesado: o recuo do golpe vale um quarto, e não o levanta */
    e->kx *= 0.25f;  e->kz *= 0.25f;
    if (e->estado == NO_CHAO && e->vy > 0.0f) e->vy = 0.0f;

    if (d > 0.01f) e->yaw = atan2f(dx, -dz) * 180.0f / PI;   /* olha para ele */

    if (e->estado == NO_CHAO) {
        moveInimigo(e, 0.0f, 0.0f, 0.0f, dt);
        e->temporizador -= dt;
        if (e->temporizador <= 0.0f && d < 40.0f) {
            float alcance = fminf(fmaxf(d - FOLGA_SALTO, 0.0f), ALCANCE_SALTO);
            float voo = 2.0f * IMPULSO_SALTO / GRAVIDADE;

            e->estado = NO_AR;
            e->vy = IMPULSO_SALTO;
            saltoX = d > 0.01f ? dx / d * alcance / voo : 0.0f;
            saltoZ = d > 0.01f ? dz / d * alcance / voo : 0.0f;
        }
    } else {
        /* no ar: moveInimigo recebe a velocidade do salto como direção
           de módulo 1 vezes a rapidez, como os outros inimigos */
        float rapidez = sqrtf(saltoX * saltoX + saltoZ * saltoZ);
        float mx = rapidez > 0.0f ? saltoX / rapidez : 0.0f;
        float mz = rapidez > 0.0f ? saltoZ / rapidez : 0.0f;

        /* pousou: o chão barrou a descida. (Não basta olhar vy == 0: se
           ele cai encostado numa parede, moveInimigo já o faz pular o
           degrau no mesmo passo, e vy nunca chega a zero.) */
        if ((moveInimigo(e, mx, mz, rapidez, dt) & BLOQ_BAIXO) && e->vy <= VELOCIDADE_PULO) {
            e->vy = 0.0f;
            e->estado = NO_CHAO;
            e->temporizador = ESPERA_SALTO;
            tremor(e);
        }
    }

    /* fogo: de longe e com o personagem à vista */
    recargaFogo -= dt;
    if (recargaFogo <= 0.0f && d > 3.0f && d < ALCANCE_FOGO &&
        linhaDeVisao(e->x, e->y + 3.0f, e->z, jogadorX, jogadorY + 1.2f, jogadorZ)) {
        cospeFogo(e);
        recargaFogo = RECARGA_FOGO;
    }
}

/* A vitória pelo totem: o mesmo estado ESTADO_VITORIA do altar, com
   outro texto na tela (textoVitoria, novo/telas.c). */
void chefeDerrotado(const Inimigo *e)
{
    efeitoExplosao(e->x, e->y + 1.7f, e->z);
    emitir(S11_FAISCA, e->x, e->y + 2.5f, e->z, 40, 1.0f, 0.57f, 0.12f);
    emitir(S11_FRAGMENTO, e->x, e->y + 1.5f, e->z, 40, 0.22f, 0.21f, 0.25f);
    somTotemDesmorona(e->x, e->y, e->z);    /* as pedras caindo */
    limpaBolasDeFogo();
    derrotado = 1;
    somVitoria();
    textoVitoria = "O totem de basalto caiu. O mundo continua aberto.";
    estadoJogo = ESTADO_VITORIA;
    botaoSelecionado = 0;
    liberaCursor();
}

/* ================================================================== */
/* DESENHO                                                            */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* O totem é feito dos próprios blocos que o invocaram: caixa() com o */
/* tipo BASALTO ou CABECA desenha um cubo com a textura do atlas,     */
/* escalado. Modelagem hierárquica, de baixo para cima:               */
/*                                                                    */
/*   y 1,0 a 3,4   três cabeças de 0,8, empilhadas; cada uma gira um  */
/*                 pouco em torno de y, com fases diferentes (o       */
/*                 totem "olha em volta"), e a de cima mira o         */
/*                 personagem                                         */
/*   y 0,5 a 1,0   dois braços curtos de basalto nos lados, que se    */
/*                 erguem durante o salto (rotação em torno do ombro) */
/*   y 0 a 1,0     a base de basalto                                  */
/*                                                                    */
/* ACHATAR E ESTICAR (squash and stretch, um princípio clássico de    */
/* animação): antes do salto o corpo se agacha (escala y < 1 e x, z   */
/* > 1, mantendo o volume mais ou menos igual); no ar ele se estica;  */
/* no pouso, achata de novo por um instante. É só um glScalef em      */
/* volta de tudo, a partir dos pés.                                   */
/* ------------------------------------------------------------------ */

void desenhaChefe(const Inimigo *e)
{
    int pedra  = e->ferido > 0.0f ? ZUMBI_DANO : BASALTO;
    int cabeca = e->ferido > 0.0f ? ZUMBI_DANO : CABECA;
    float sy = 1.0f, braco = 0.0f;
    int k;

    if (e->estado == NO_CHAO && e->temporizador < PREPARO_SALTO)
        sy = 1.0f - 0.18f * (1.0f - e->temporizador / PREPARO_SALTO);
    else if (e->estado == NO_AR) {
        sy = 1.08f;
        braco = 70.0f;
    }
    if (impacto > 0.0f) sy = 1.0f - 0.6f * impacto;     /* 0,85 no pouso */

    glPushMatrix();
    glTranslatef(e->x, e->y, e->z);
    glRotatef(-e->yaw, 0.0f, 1.0f, 0.0f);
    glScalef(1.0f / sqrtf(sy), sy, 1.0f / sqrtf(sy));

    caixa(pedra, -0.5f, 0.0f, -0.5f, 1.0f, 1.0f, 1.0f);              /* base */

    for (k = -1; k <= 1; k += 2) {                                   /* braços */
        glPushMatrix();
        glTranslatef(k * 0.5f, 0.95f, 0.0f);            /* o ombro */
        glRotatef(k * braco, 0.0f, 0.0f, 1.0f);         /* erguer para fora */
        caixa(pedra, k > 0 ? 0.0f : -0.4f, -0.45f, -0.2f, 0.4f, 0.5f, 0.4f);
        glPopMatrix();
    }

    for (k = 0; k < 3; k++) {                                        /* cabeças */
        float giro = k == 2 ? 0.0f : 18.0f * sinf(relogio * 1.3f + k * 2.1f);

        glPushMatrix();
        glTranslatef(0.0f, 1.0f + 0.8f * k, 0.0f);
        glRotatef(giro, 0.0f, 1.0f, 0.0f);
        caixa(cabeca, -0.4f, 0.0f, -0.4f, 0.8f, 0.8f, 0.8f);
        glPopMatrix();
    }

    glPopMatrix();
}

/* ------------------------------------------------------------------ */
/* Barra de vida no alto da tela, centralizada: fundo escuro e a      */
/* parte cheia proporcional a vida / VIDA_CHEFE.                      */
/* ------------------------------------------------------------------ */

void desenhaVidaDoChefe(void)
{
    const Inimigo *e = chefeAtivo();
    float cx = larguraJanela / 2.0f, meia = 200.0f, y = alturaJanela - 110.0f;
    float fracao;

    if (e == NULL) return;
    fracao = (float)e->vida / VIDA_CHEFE;

    glDisable(GL_TEXTURE_2D);
    glColor3f(0.10f, 0.08f, 0.08f);
    retangulo(cx - meia - 3.0f, y - 3.0f, cx + meia + 3.0f, y + 15.0f);
    glColor3f(0.75f, 0.12f, 0.08f);
    retangulo(cx - meia, y, cx - meia + 2.0f * meia * fracao, y + 12.0f);
    glColor3f(1.0f, 0.85f, 0.75f);
    desenhaTextoCentralizado(GLUT_BITMAP_HELVETICA_18, cx, y + 22.0f, "Totem de basalto");
}
