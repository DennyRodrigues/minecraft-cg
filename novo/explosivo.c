/*
 * novo/explosivo.c: o explosivo, uma criatura de pedra e musgo, baixa e
 * de quatro patas, com uma fenda em brasa no dorso. Corre até o
 * personagem, acende o "pavio" (a fenda) e explode, abrindo uma cratera.
 *
 * A explosão (explosaoEm) também serve ao bloco de TNT (novo/tnt.c).
 *
 * Usa do mine.c: caixa, blocoNoMundo, colocaBloco, registraAlteracao,
 * inimigos[], velocidadeY; e de novo/: moveInimigo, danoAoJogador,
 * efeitoExplosao (partículas e som), acendeTNT.
 */

#include "../jogo.h"

#define VELOCIDADE_EXPLOSIVO 2.6f   /* mais rápido que o zumbi: chega antes */
#define DISTANCIA_PAVIO      2.2f   /* tão perto assim, acende o pavio */
#define DISTANCIA_CANCELA    4.5f   /* o personagem fugiu: apaga o pavio */
#define TEMPO_PAVIO          1.5f   /* s do pavio aceso até explodir */
#define RAIO_CRATERA         2.6f   /* blocos destruídos até esta distância */
#define ALCANCE_DO_DANO      2.4f   /* o dano vai RAIO_CRATERA + isto além (5,0) */
#define DANO_EXPLOSAO        16     /* no centro; cai com a distância */

#define PERSEGUINDO 0               /* valores de e->estado */
#define PAVIO_ACESO 1

/* ------------------------------------------------------------------ */
/* A EXPLOSÃO                                                         */
/*                                                                    */
/* 1. Cratera: todo bloco cujo CENTRO está a até RAIO_CRATERA do      */
/*    centro da explosão some. Percorre o cubo de lado 2R em volta e  */
/*    testa a distância ao quadrado (dx² + dy² + dz² ≤ R²): só o que  */
/*    cai dentro da esfera. Cada bloco apagado passa por              */
/*    registraAlteracao, como o que o personagem quebra: a cratera    */
/*    continua lá quando o pedaço é descartado e gerado de novo       */
/*    (semana 12). Ficam intactos a água e a lava (líquidos), o altar */
/*    (o objetivo) e o andar 0 (o fundo do mundo). Um bloco de TNT no */
/*    raio não some: é ACESO com pavio curto (novo/tnt.c), e explode  */
/*    logo depois: a reação em cadeia.                                */
/*                                                                    */
/* 2. Dano com QUEDA LINEAR: no centro, DANO_EXPLOSAO; na borda       */
/*    (RAIO_DANO = raio da cratera + ALCANCE_DO_DANO), zero:          */
/*                                                                    */
/*        dano = DANO_EXPLOSAO · (1 - d / RAIO_DANO)                  */
/*                                                                    */
/*    a 1 bloco: 13 (seis corações e meio); a 3 blocos: 7; a 5: 0.    */
/*    Ignora a invulnerabilidade curta: uma explosão é um golpe só.   */
/*    O personagem ainda é jogado para cima (velocidadeY).            */
/*                                                                    */
/* 3. Os outros inimigos perto levam o mesmo dano e um empurrão para  */
/*    longe do centro (o recuo kx, kz da semana 9). Os que morrem     */
/*    ficam com vida 0 e saem do vetor em removeInimigosMortos.       */
/* ------------------------------------------------------------------ */

/* A explosão em si, num ponto qualquer: usada pelo explosivo e pelo
   bloco de TNT (novo/tnt.c). raio é o da cratera; o dano vai até
   raio + ALCANCE_DO_DANO. fonte é o inimigo que explodiu (não leva o
   próprio dano), ou NULL. */
void explosaoEm(float cx, float cy, float cz, float raio, const Inimigo *fonte)
{
    float raioDano = raio + ALCANCE_DO_DANO;
    int r = (int)ceilf(raio), dx, dy, dz, i;
    float pdx, pdy, pdz, d;

    for (dx = -r; dx <= r; dx++)
        for (dy = -r; dy <= r; dy++)
            for (dz = -r; dz <= r; dz++) {
                int x = (int)floorf(cx) + dx, y = (int)floorf(cy) + dy, z = (int)floorf(cz) + dz;
                float ex = x + 0.5f - cx, ey = y + 0.5f - cy, ez = z + 0.5f - cz;
                int tipo;

                if (ex * ex + ey * ey + ez * ez > raio * raio) continue;
                if (y <= 0) continue;
                tipo = blocoNoMundo(x, y, z);
                if (tipo == VAZIO || ehLiquido(tipo) || tipo == ALTAR) continue;
                if (tipo == TNT) {          /* reação em cadeia: acende, */
                    acendeTNT(x, y, z, 1);  /* com pavio curto, em vez de sumir */
                    continue;
                }
                colocaBloco(VAZIO, x, y, z);
                registraAlteracao(x, y, z, VAZIO);
            }

    efeitoExplosao(cx, cy, cz);             /* partículas e som (efeitos.c) */

    /* personagem: distância do centro da explosão ao centro do corpo */
    pdx = jogadorX - cx;  pdy = jogadorY + 0.9f - cy;  pdz = jogadorZ - cz;
    d = sqrtf(pdx * pdx + pdy * pdy + pdz * pdz);
    if (d < raioDano) {
        int dano = (int)ceilf(DANO_EXPLOSAO * (1.0f - d / raioDano));
        if (!danoAoJogador(dano, "Pego por uma explosão", 1))
            velocidadeY = 7.0f;             /* arremessado para cima */
    }

    for (i = 0; i < numInimigos; i++) {
        Inimigo *o = &inimigos[i];
        float ox = o->x - cx, oz = o->z - cz, od;

        if (o == fonte || o->vida <= 0) continue;
        od = sqrtf(ox * ox + (o->y + 0.9f - cy) * (o->y + 0.9f - cy) + oz * oz);
        if (od >= raioDano) continue;
        o->vida -= (int)ceilf(DANO_EXPLOSAO * (1.0f - od / raioDano));
        o->ferido = 0.3f;
        if (od > 0.01f) {
            o->kx = ox / od * 9.0f;
            o->kz = oz / od * 9.0f;
        }
        o->vy = 6.0f;
    }
}

static void explode(Inimigo *e)
{
    e->vida = 0;                            /* sai do vetor depois */
    explosaoEm(e->x, e->y + 0.6f, e->z, RAIO_CRATERA, e);
}

/* ------------------------------------------------------------------ */
/* COMPORTAMENTO: uma máquina de estados de dois estados.             */
/*                                                                    */
/*            perto (< 2,2)                                           */
/*   PERSEGUINDO ──────────────► PAVIO_ACESO ── 1,5 s ──► explode     */
/*        ▲                          │                                */
/*        └──────────────────────────┘                                */
/*            o personagem fugiu (> 4,5)                              */
/*                                                                    */
/* Perseguindo, anda como o zumbi. Com o pavio aceso, para (só a      */
/* gravidade continua) e o temporizador conta o pavio. As duas        */
/* distâncias são diferentes de propósito (histerese): com um limite */
/* só, o personagem parado bem na borda faria o pavio acender e       */
/* apagar a cada quadro.                                              */
/* ------------------------------------------------------------------ */

void atualizaExplosivo(Inimigo *e, float dt)
{
    float dx, dz, d = distanciaAoJogador(e, &dx, &dz);
    float mx = 0.0f, mz = 0.0f;

    if (d > 0.001f) e->yaw = atan2f(dx, -dz) * 180.0f / PI;

    if (e->estado == PERSEGUINDO) {
        if (d > 0.001f) { mx = dx / d; mz = dz / d; }
        if (d < DISTANCIA_PAVIO) {
            e->estado = PAVIO_ACESO;
            e->temporizador = TEMPO_PAVIO;
            somPavio(e->x, e->y + 0.9f, e->z);
        }
    } else {
        if (d > DISTANCIA_CANCELA) e->estado = PERSEGUINDO;
        else {
            e->temporizador -= dt;
            faiscaPavio(e->x, e->y + 1.05f, e->z);   /* sai da fenda */
            if (e->temporizador <= 0.0f) {
                explode(e);
                return;
            }
        }
    }
    moveInimigo(e, mx, mz, VELOCIDADE_EXPLOSIVO, dt);
}

/* ------------------------------------------------------------------ */
/* Desenho inspirado no creeper clássico: tronco alto e estreito,      */
/* cabeça quadrada com a face escura e quatro patas curtas.            */
/*                                                                    */
/* ANDAR DE QUADRÚPEDE: as patas andam em pares DIAGONAIS (dianteira  */
/* esquerda com traseira direita, e vice-versa), como num trote. Um   */
/* par recebe +ângulo e o outro -ângulo, com o mesmo balanço do       */
/* zumbi (e->fase avança com a distância andada, e->amplitude some    */
/* quando ele para).                                                  */
/*                                                                    */
/* Com o pavio aceso, três avisos visuais:                            */
/*   - A FENDA ACENDE e cresce para cima: de um vermelho apagado       */
/*     (COR_FENDA) para a cor de brasa, saltando do dorso conforme o  */
/*     pavio queima (p vai de 0 a 1);                                 */
/*   - PISCA: o corpo alterna entre a cor normal e branco. A          */
/*     frequência cresce com o tempo (8 Hz no início, 20 no fim), com */
/*     a fase calculada pela integral da frequência, para o pisca não */
/*     dar saltos;                                                    */
/*   - INCHA: o corpo é escalado em volta do próprio centro: leva o   */
/*     centro à origem, escala, devolve (a ordem das transformações   */
/*     da semana 3). Cresce até 25% e vibra um pouco.                 */
/* ------------------------------------------------------------------ */

/* Uma pata quadrada que balança a partir do quadril. */
static void pata(float x, float z, float angulo)
{
    glPushMatrix();
    glTranslatef(x, 0.42f, z);
    glRotatef(angulo, 1.0f, 0.0f, 0.0f);
    caixa(COR_PEDRA_VIVA, -0.16f, -0.42f, -0.16f, 0.32f, 0.42f, 0.32f);
    glPopMatrix();
}

void desenhaExplosivo(const Inimigo *e)
{
    int pavio = e->estado == PAVIO_ACESO;
    float p = pavio ? 1.0f - e->temporizador / TEMPO_PAVIO : 0.0f;   /* 0..1 */
    float tempo = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    float fase = 8.0f * (TEMPO_PAVIO * p) + 6.0f * (TEMPO_PAVIO * p) * p;  /* ∫ freq */
    int branco = pavio && fmodf(fase, 1.0f) < 0.5f;
    int corpo = e->ferido > 0.0f ? ZUMBI_DANO : (branco ? COR_PISCA : COR_PEDRA_VIVA);
    float infla = 1.0f + 0.25f * p + (pavio ? 0.03f * sinf(tempo * 40.0f) : 0.0f);
    float angulo = BALANCO_MAXIMO * e->amplitude * sinf(e->fase);
    float alto = 0.78f;
    float cabecaY = 1.20f;

    glPushMatrix();
    glTranslatef(e->x, e->y, e->z);
    glRotatef(-e->yaw, 0.0f, 1.0f, 0.0f);

    /* quatro patas curtas, com o trote diagonal característico */
    pata(-0.20f, -0.20f,  angulo);
    pata( 0.20f,  0.20f,  angulo);
    pata( 0.20f, -0.20f, -angulo);
    pata(-0.20f,  0.20f, -angulo);

    /* Tronco alto e cabeça cúbica incham juntos quando o pavio acende. */
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, 0.0f);
    glScalef(infla, infla, infla);
    glTranslatef(0.0f, -1.0f, 0.0f);
    caixa(corpo, -0.25f, 0.42f, -0.16f, 0.50f, alto, 0.32f); /* tronco */
    caixa(corpo, -0.30f, cabecaY, -0.30f, 0.60f, 0.60f, 0.60f); /* cabeça */

    /* Manchas quadradas em verde escuro dão a textura pixelada. */
    caixa(COR_MUSGO, -0.25f, 0.62f, -0.171f, 0.12f, 0.16f, 0.012f);
    caixa(COR_MUSGO,  0.08f, 0.90f, -0.171f, 0.17f, 0.12f, 0.012f);
    caixa(COR_MUSGO, -0.25f, 1.05f, -0.171f, 0.10f, 0.12f, 0.012f);
    caixa(COR_MUSGO,  0.17f, 0.55f,  0.161f, 0.08f, 0.20f, 0.012f);

    /* O que é brasa tem luz própria: desenhado SEM iluminação, a cor
       sai inteira, de dia ou de noite (como a lava e a tocha). O
       glPushAttrib guarda o estado da iluminação e o glPopAttrib o
       devolve, sem precisar saber se ela estava ligada. */
    glPushAttrib(GL_LIGHTING_BIT | GL_ENABLE_BIT);
    glDisable(GL_LIGHTING);
    /* Face clássica em pixels: olhos e boca em forma de focinho. */
    caixa(COR_PEDRA_ESCURA, -0.22f, 1.58f, -0.311f, 0.14f, 0.10f, 0.02f);
    caixa(COR_PEDRA_ESCURA,  0.08f, 1.58f, -0.311f, 0.14f, 0.10f, 0.02f);
    caixa(COR_PEDRA_ESCURA, -0.08f, 1.44f, -0.311f, 0.16f, 0.10f, 0.02f);
    caixa(COR_PEDRA_ESCURA, -0.16f, 1.35f, -0.311f, 0.10f, 0.10f, 0.02f);
    caixa(COR_PEDRA_ESCURA,  0.06f, 1.35f, -0.311f, 0.10f, 0.10f, 0.02f);
    /* Pavio/brilho no topo preserva a leitura de que vai explodir. */
    caixa(pavio ? COR_OLHO_BRASA : COR_FENDA,
          -0.055f, 1.82f, -0.055f, 0.11f, 0.06f + 0.18f * p, 0.11f);
    glPopAttrib();
    glPopMatrix();

    glPopMatrix();
}
