/*
 * novo/arqueiro.c: o arqueiro, um esqueleto que mantém distância e
 * atira flechas em arco, e as flechas.
 *
 * Usa do mine.c: caixa e membro (o desenho das peças), desenhaBloco,
 * blocoSolido, a posição do personagem; e de novo/: moveInimigo,
 * linhaDeVisao, danoAoJogador.
 */

#include "../jogo.h"

#define VELOCIDADE_ARQUEIRO 2.2f    /* um pouco mais lento que o zumbi */
#define DISTANCIA_MINIMA    6.0f    /* mais perto que isto, recua */
#define DISTANCIA_MAXIMA   11.0f    /* mais longe, se aproxima */
#define ALCANCE_TIRO       16.0f
#define RECARGA            2.2f     /* s entre dois tiros */
#define TEMPO_PUXAR        0.8f     /* s finais da recarga: puxa a corda */
#define VELOCIDADE_FLECHA  16.0f    /* blocos/s ao sair do arco */
#define GRAVIDADE_FLECHA   14.0f    /* menor que a do personagem: a flecha
                                       "plana" um pouco */
#define DANO_FLECHA        3
#define MAX_FLECHAS        32
#define ALTURA_DO_ARCO     1.45f    /* de onde a flecha sai, acima dos pés */

/* ================================================================== */
/* FLECHAS                                                            */
/* ================================================================== */

typedef struct {
    float x, y, z;          /* ponta da flecha */
    float vx, vy, vz;       /* velocidade, blocos/s */
    float vida;             /* s até sumir */
    int   presa;            /* 1: cravada num bloco, parada */
    int   doJogador;        /* 1: atirada pelo personagem (arco), fere inimigos */
    int   dano;
} Flecha;

static Flecha flechas[MAX_FLECHAS];
static int    numFlechas = 0;

void limpaFlechas(void)
{
    numFlechas = 0;
}

static Flecha *novaFlecha(float x, float y, float z, float vx, float vy, float vz)
{
    Flecha *f;

    if (numFlechas >= MAX_FLECHAS) return NULL;
    f = &flechas[numFlechas++];
    f->x = x;  f->y = y;  f->z = z;
    f->vx = vx;  f->vy = vy;  f->vz = vz;
    f->vida = 5.0f;
    f->presa = 0;
    f->doJogador = 0;
    f->dano = DANO_FLECHA;
    somFlechaDisparada(x, y, z);
    return f;
}

static void soltaFlecha(float x, float y, float z, float vx, float vy, float vz)
{
    novaFlecha(x, y, z, vx, vy, vz);
}

/* A flecha do arco do personagem (novo/ferramentas.c): a mesma física,
   mas ela procura inimigos em vez do personagem. */
void soltaFlechaDoJogador(float x, float y, float z,
                          float vx, float vy, float vz, int dano)
{
    Flecha *f = novaFlecha(x, y, z, vx, vy, vz);
    if (f == NULL) return;
    f->doJogador = 1;
    f->dano = dano;
}

/* O inimigo cuja caixa contém o ponto (a caixa de cada tipo, como na
   mira), ou NULL. */
static Inimigo *inimigoNoPonto(float x, float y, float z)
{
    int i;

    for (i = 0; i < numInimigos; i++) {
        Inimigo *e = &inimigos[i];
        float meia = larguraDoInimigo(e) / 2.0f;

        if (e->vida > 0 &&
            x > e->x - meia && x < e->x + meia &&
            z > e->z - meia && z < e->z + meia &&
            y > e->y && y < e->y + alturaDoInimigo(e))
            return e;
    }
    return NULL;
}

/* ------------------------------------------------------------------ */
/* Movimento da flecha: um projétil, com a mesma integração numérica  */
/* do pulo (semana 9): a cada passo, a velocidade recebe a gravidade  */
/* vezes dt, e a posição recebe a velocidade vezes dt. O resultado é  */
/* uma parábola.                                                      */
/*                                                                    */
/* A 16 blocos/s e 60 quadros/s, a flecha anda ~0,27 bloco por        */
/* quadro; num quadro lento (dt = 0,1 s), 1,6 bloco: atravessaria     */
/* uma parede fina sem nunca estar "dentro" dela. Por isso o quadro   */
/* é dividido em subpassos de no máximo 0,2 bloco, e o teste de       */
/* colisão é feito em cada um.                                        */
/*                                                                    */
/* Colisões:                                                          */
/*   - bloco sólido: a flecha crava (fica parada, à vista, por 1,5 s) */
/*   - personagem: a ponta dentro da caixa dele (o mesmo teste de     */
/*     ponto dentro de caixa da semana 5) tira vida, e a flecha some. */
/* ------------------------------------------------------------------ */

static int pontoNoJogador(float x, float y, float z)
{
    float meia = LARGURA_JOGADOR / 2.0f;
    return x > jogadorX - meia && x < jogadorX + meia &&
           z > jogadorZ - meia && z < jogadorZ + meia &&
           y > jogadorY && y < jogadorY + ALTURA_JOGADOR;
}

void atualizaFlechas(float dt)
{
    int i = 0;

    while (i < numFlechas) {
        Flecha *f = &flechas[i];
        int remover = 0;

        f->vida -= dt;
        if (f->vida <= 0.0f) remover = 1;
        else if (!f->presa) {
            float rapidez = sqrtf(f->vx * f->vx + f->vy * f->vy + f->vz * f->vz);
            int passos = 1 + (int)(rapidez * dt / 0.2f), p;
            float h = dt / passos;

            for (p = 0; p < passos; p++) {
                f->vy -= GRAVIDADE_FLECHA * h;
                f->x += f->vx * h;
                f->y += f->vy * h;
                f->z += f->vz * h;

                if (f->doJogador) {
                    /* do personagem: fere o inimigo atingido, com o
                       recuo na direção do voo. Quem morre (vida 0) sai
                       do vetor em removeInimigosMortos, no fim de
                       atualizaInimigos, que também avisa a vitória se
                       for o totem. */
                    Inimigo *e = inimigoNoPonto(f->x, f->y, f->z);
                    if (e != NULL) {
                        float h = sqrtf(f->vx * f->vx + f->vz * f->vz);
                        e->vida -= f->dano;
                        e->ferido = 0.3f;
                        if (h > 0.01f) {
                            e->kx = f->vx / h * 3.0f;
                            e->kz = f->vz / h * 3.0f;
                        }
                        s11_hit(f->x, f->y, f->z);
                        somFlechaAcertou(f->x, f->y, f->z);
                        remover = 1;
                        break;
                    }
                } else if (pontoNoJogador(f->x, f->y, f->z)) {
                    danoAoJogador(f->dano, "Atingido por uma flecha", 0);
                    somFlechaAcertou(f->x, f->y, f->z);
                    remover = 1;
                    break;
                }
                if (blocoSolido((int)floorf(f->x), (int)floorf(f->y), (int)floorf(f->z))) {
                    f->presa = 1;
                    f->vida = 1.5f;
                    somFlechaAcertou(f->x, f->y, f->z);
                    break;
                }
            }
        }

        if (remover) flechas[i] = flechas[--numFlechas];   /* troca pela última */
        else i++;
    }
}

/* ------------------------------------------------------------------ */
/* Desenho: haste e ponta, duas caixas finas ao longo de -z, giradas  */
/* para a direção da velocidade. Duas rotações, como a câmera:        */
/*   yaw    em torno de y: atan2(vx, -vz), a direção no chão          */
/*   pitch  em torno de x: atan2(vy, velocidade horizontal), a        */
/*          inclinação; positivo levanta a ponta                      */
/* Como a velocidade muda ao longo da parábola, a flecha vai          */
/* "apontando para baixo" na descida, sozinha.                        */
/* ------------------------------------------------------------------ */

void desenhaFlechas(void)
{
    int i;

    for (i = 0; i < numFlechas; i++) {
        const Flecha *f = &flechas[i];
        float horizontal = sqrtf(f->vx * f->vx + f->vz * f->vz);
        float yawF = atan2f(f->vx, -f->vz) * 180.0f / PI;
        float pitchF = atan2f(f->vy, horizontal) * 180.0f / PI;

        glPushMatrix();
        glTranslatef(f->x, f->y, f->z);
        glRotatef(-yawF, 0.0f, 1.0f, 0.0f);
        glRotatef(pitchF, 1.0f, 0.0f, 0.0f);
        caixa(COR_PONTA,  -0.035f, -0.035f, -0.02f, 0.07f, 0.07f, 0.12f);
        caixa(COR_FLECHA, -0.02f,  -0.02f,   0.10f, 0.04f, 0.04f, 0.55f);
        glPopMatrix();
    }
}

/* ================================================================== */
/* PONTARIA: O TIRO EM ARCO                                           */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* O arqueiro precisa escolher o ÂNGULO do tiro para a flecha, que    */
/* sai com rapidez fixa v e cai com a gravidade g, passar pelo alvo.  */
/* Num plano vertical que contém o arqueiro e o alvo, chame de d a    */
/* distância horizontal e de h a diferença de altura (alvo - arco).   */
/* Lançada com ângulo θ, a flecha está, no instante t, em             */
/*                                                                    */
/*      x(t) = v cos θ · t          y(t) = v sen θ · t - g t² / 2     */
/*                                                                    */
/* Tirando t da primeira (t = d / (v cos θ)) e pondo na segunda, com  */
/* y = h, sai uma equação do 2º grau em T = tg θ (usando              */
/* 1 / cos² θ = 1 + tg² θ):                                           */
/*                                                                    */
/*      (g d² / 2v²) T²  -  d T  +  (h + g d² / 2v²)  =  0            */
/*                                                                    */
/* e Bhaskara dá                                                      */
/*                                                                    */
/*      T = ( v² ± raiz( v⁴ - g (g d² + 2 h v²) ) ) / (g d)           */
/*                                                                    */
/*  - discriminante negativo: o alvo está longe demais para essa      */
/*    rapidez; não há ângulo que chegue, e o arqueiro não atira;      */
/*  - o sinal "-" dá o tiro BAIXO (mais direto, chega antes);         */
/*    o "+", o tiro alto, de morteiro. Usamos o baixo.                */
/*                                                                    */
/* Com θ, a velocidade inicial é (direção no chão) · v cos θ na       */
/* horizontal e v sen θ na vertical. Um pequeno erro sorteado no      */
/* ângulo deixa o arqueiro imperfeito: andando, dá para desviar.      */
/* ------------------------------------------------------------------ */

static int atira(const Inimigo *e)
{
    float ox = e->x, oy = e->y + ALTURA_DO_ARCO, oz = e->z;
    float ax = jogadorX, ay = jogadorY + 1.0f, az = jogadorZ;  /* o peito */
    float dx = ax - ox, dz = az - oz;
    float d = sqrtf(dx * dx + dz * dz), h = ay - oy;
    float v = VELOCIDADE_FLECHA, g = GRAVIDADE_FLECHA;
    float disc, tangente, theta, erro;

    if (d < 0.5f || !linhaDeVisao(ox, oy, oz, ax, ay, az)) return 0;
    disc = v * v * v * v - g * (g * d * d + 2.0f * h * v * v);
    if (disc < 0.0f) return 0;              /* fora de alcance */

    tangente = (v * v - sqrtf(disc)) / (g * d);
    erro = ((rand() / (float)RAND_MAX) - 0.5f) * 0.06f;    /* ±1,7 grau */
    theta = atanf(tangente) + erro;

    soltaFlecha(ox + dx / d * 0.5f, oy, oz + dz / d * 0.5f,   /* sai à frente */
                dx / d * v * cosf(theta), v * sinf(theta), dz / d * v * cosf(theta));
    return 1;
}

/* ================================================================== */
/* COMPORTAMENTO                                                      */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* O zumbi só persegue. O arqueiro mantém uma faixa de distância:     */
/*   longe (> 11)     aproxima-se                                     */
/*   perto (< 6)      RECUA, andando para trás, de frente para o alvo */
/*   entre os dois    fica parado, mirando                            */
/* Sempre virado para o personagem. O temporizador conta a recarga:   */
/* chegando a zero, com o personagem a até 16 blocos e à vista, ele   */
/* atira; sem tiro possível, espera pronto (a corda fica puxada).     */
/* ------------------------------------------------------------------ */

void atualizaArqueiro(Inimigo *e, float dt)
{
    float dx, dz, d = distanciaAoJogador(e, &dx, &dz);
    float mx = 0.0f, mz = 0.0f;

    if (d > 0.001f) {
        e->yaw = atan2f(dx, -dz) * 180.0f / PI;
        if (d > DISTANCIA_MAXIMA)      { mx =  dx / d; mz =  dz / d; }
        else if (d < DISTANCIA_MINIMA) { mx = -dx / d; mz = -dz / d; }
    }
    moveInimigo(e, mx, mz, VELOCIDADE_ARQUEIRO, dt);

    if (e->temporizador > 0.0f) e->temporizador -= dt;
    if (e->temporizador <= 0.0f && d <= ALCANCE_TIRO) {
        if (atira(e)) e->temporizador = RECARGA;
        else          e->temporizador = 0.0f;
    }
}

/* ------------------------------------------------------------------ */
/* Desenho: um esqueleto, magro e cor de osso, com o mesmo esquema    */
/* hierárquico do zumbi (pés, quadril, ombro, cabeça). A diferença    */
/* está nos braços e no arco:                                         */
/*                                                                    */
/*   tensão   0 logo depois do tiro; sobe a 1 nos últimos             */
/*            TEMPO_PUXAR s da recarga (a corda sendo puxada)         */
/*   braço esquerdo   esticado para a frente, segura o arco           */
/*   braço direito    também à frente, mas recua com a tensão, e a    */
/*                    corda (duas linhas) vai das pontas do arco até  */
/*                    a mão dele                                      */
/* As pernas balançam com a mesma fase/amplitude do zumbi (ele anda   */
/* para a frente e para trás).                                        */
/* ------------------------------------------------------------------ */

void desenhaArqueiro(const Inimigo *e)
{
    int osso = e->ferido > 0.0f ? ZUMBI_DANO : COR_OSSO;
    float quadril = COMPRIMENTO_MEMBRO, ombro = 2.0f * COMPRIMENTO_MEMBRO;
    float angulo = BALANCO_MAXIMO * e->amplitude * sinf(e->fase);
    float tensao = e->temporizador < TEMPO_PUXAR ? 1.0f - e->temporizador / TEMPO_PUXAR : 0.0f;
    float recuo = 0.28f * tensao;           /* quanto a mão direita recua */
    float maoZ = -COMPRIMENTO_MEMBRO;       /* a mão esquerda, à frente */

    if (tensao > 1.0f) tensao = 1.0f;

    glPushMatrix();
    glTranslatef(e->x, e->y, e->z);
    glRotatef(-e->yaw, 0.0f, 1.0f, 0.0f);

    membro(-0.08f, quadril,  angulo, 0.09f, osso, osso, 0.1f);     /* pernas */
    membro( 0.08f, quadril, -angulo, 0.09f, osso, osso, 0.1f);
    caixa(osso, -0.16f, quadril, -0.06f, 0.32f, COMPRIMENTO_MEMBRO, 0.12f);   /* tronco */
    caixa(COR_OSSO_ESCURO, -0.12f, quadril + 0.15f, -0.07f, 0.24f, 0.05f, 0.01f); /* costelas */
    caixa(COR_OSSO_ESCURO, -0.12f, quadril + 0.35f, -0.07f, 0.24f, 0.05f, 0.01f);

    /* braços: esquerdo esticado (90 graus), direito puxando a corda */
    membro(-0.2f, ombro, 90.0f, 0.08f, osso, osso, 0.3f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, recuo);
    membro(0.2f, ombro, 90.0f, 0.08f, osso, osso, 0.3f);
    glPopMatrix();

    /* arco: vertical, na mão esquerda, com as pontas curvadas para trás */
    caixa(COR_ARCO, -0.23f, ombro - 0.3f, maoZ - 0.03f, 0.04f, 0.6f, 0.04f);
    caixa(COR_ARCO, -0.23f, ombro + 0.28f, maoZ, 0.04f, 0.04f, 0.12f);
    caixa(COR_ARCO, -0.23f, ombro - 0.32f, maoZ, 0.04f, 0.04f, 0.12f);

    /* corda: das pontas do arco até a mão direita (linhas, sem luz) */
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.9f, 0.9f, 0.85f);
    glBegin(GL_LINE_STRIP);
        glVertex3f(-0.21f, ombro + 0.3f, maoZ + 0.12f);
        glVertex3f( 0.15f, ombro, maoZ + 0.05f + recuo);
        glVertex3f(-0.21f, ombro - 0.3f, maoZ + 0.12f);
    glEnd();
    glPopAttrib();

    /* cabeça: caveira com olhos fundos */
    caixa(osso, -0.18f, ombro, -0.18f, 0.36f, 0.36f, 0.36f);
    caixa(COR_OSSO_ESCURO, -0.12f, ombro + 0.17f, -0.185f, 0.09f, 0.08f, 0.01f);
    caixa(COR_OSSO_ESCURO,  0.03f, ombro + 0.17f, -0.185f, 0.09f, 0.08f, 0.01f);
    caixa(COR_OSSO_ESCURO, -0.08f, ombro + 0.05f, -0.185f, 0.16f, 0.03f, 0.01f);

    glPopMatrix();
}
