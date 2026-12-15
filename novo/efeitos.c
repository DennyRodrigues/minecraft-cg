/*
 * novo/efeitos.c: partículas de explosão e brasas; sons novos.
 *
 * Usa do mine.c: emitir e tocar (semana 11), blocoNoMundo e a posição
 * do personagem.
 */

#include "../jogo.h"

static float sorteia(float a, float b)
{
    return a + (b - a) * (rand() / (float)RAND_MAX);
}

/* ================================================================== */
/* PARTÍCULAS                                                         */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* Uma partícula da semana 11 é um quadradinho que sempre olha para a */
/* câmera (billboard), com posição, velocidade, cor, transparência e  */
/* tempo de vida. emitir() cria n delas com valores sorteados; a cada */
/* quadro, s11_update move cada uma (posição += velocidade · dt) e a  */
/* faz envelhecer. Um TIPO de partícula é só uma receita: como nasce  */
/* (iniciaParticulaNova) e como muda com a idade                      */
/* (atualizaParticulaNova).                                           */
/*                                                                    */
/* EXPLOSÃO, a bola de fogo:                                          */
/*   - nasce no centro, com velocidade numa direção sorteada da       */
/*     ESFERA (não do cubo): sorteia-se um ponto no cubo [-1, 1]³ até */
/*     cair dentro da esfera de raio 1 e normaliza-se. Sem isso, os   */
/*     cantos do cubo, mais longe do centro, puxariam mais partículas */
/*     e a explosão sairia quadrada;                                  */
/*   - ARRASTO: a cada quadro a velocidade perde uma fração           */
/*     (v -= v · 3,5 · dt): sai rápida e para logo, como o ar segura  */
/*     a bola de fogo;                                                */
/*   - cresce com a idade, e a cor percorre o resfriamento:           */
/*        branco-amarelo → laranja → vermelho → cinza escuro          */
/*     com a transparência caindo até sumir. O começo é misturado     */
/*     de forma ADITIVA (soma a cor ao que está atrás, como as        */
/*     faíscas da fogueira): o centro fica brilhante.                 */
/*                                                                    */
/* BRASA, a fagulha da lava e da tocha:                               */
/*   - pequena, sobe devagar (ar quente) e balança de um lado para o  */
/*     outro: a velocidade horizontal recebe um seno do tempo, com    */
/*     fase própria de cada brasa;                                    */
/*   - esfria de amarelo para vermelho e apaga. Também aditiva.       */
/* ------------------------------------------------------------------ */

void iniciaParticulaNova(S11Particula *q)
{
    if (q->tipo == S11_EXPLOSAO) {
        float dx, dy, dz, n, v;

        do {                                /* direção uniforme na esfera */
            dx = sorteia(-1, 1);  dy = sorteia(-1, 1);  dz = sorteia(-1, 1);
            n = dx * dx + dy * dy + dz * dz;
        } while (n > 1.0f || n < 0.01f);
        n = sqrtf(n);
        v = sorteia(3.0f, 8.0f);
        q->vx = dx / n * v;
        q->vy = dy / n * v * 0.7f + 1.0f;   /* um pouco para cima */
        q->vz = dz / n * v;
        q->total = q->vida = sorteia(0.6f, 1.2f);
        q->tamanho = sorteia(0.18f, 0.35f);
        q->alpha = 1.0f;
    } else if (q->tipo == S11_BRASA) {
        q->vx = sorteia(-0.2f, 0.2f);
        q->vz = sorteia(-0.2f, 0.2f);
        q->vy = sorteia(0.6f, 1.5f);
        q->total = q->vida = sorteia(0.8f, 1.8f);
        q->tamanho = sorteia(0.025f, 0.05f);
        q->r = 1.0f;  q->g = 0.85f;  q->b = 0.3f;
        q->alpha = 1.0f;
    }
}

int atualizaParticulaNova(S11Particula *q, float dt)
{
    float idade;                            /* 0 ao nascer, 1 ao morrer */

    if (q->tipo != S11_EXPLOSAO && q->tipo != S11_BRASA) return 0;
    idade = 1.0f - q->vida / q->total;

    if (q->tipo == S11_EXPLOSAO) {
        float arrasto = fminf(1.0f, 3.5f * dt);
        q->vx -= q->vx * arrasto;
        q->vy -= q->vy * arrasto;
        q->vz -= q->vz * arrasto;
        q->vy += 0.8f * dt;                 /* o ar quente sobe */
        q->tamanho += 0.6f * dt;
        if (idade < 0.15f)      { q->r = 1.0f; q->g = 0.95f; q->b = 0.7f; }
        else if (idade < 0.45f) { float t = (idade - 0.15f) / 0.3f;
                                  q->r = 1.0f; q->g = 0.95f - 0.6f * t; q->b = 0.7f - 0.65f * t; }
        else                    { float t = (idade - 0.45f) / 0.55f;
                                  q->r = 1.0f - 0.75f * t; q->g = 0.35f - 0.12f * t; q->b = 0.05f + 0.15f * t; }
        q->alpha = 1.0f - idade;
    } else {
        float fase = (q->total * 7.3f);     /* cada brasa balança diferente */
        q->vx = 0.35f * sinf(q->vida * 6.0f + fase);
        q->vz = 0.35f * cosf(q->vida * 5.0f + fase);
        q->g = 0.85f - 0.7f * idade;
        q->b = 0.3f * (1.0f - idade);
        q->alpha = 1.0f - idade * idade;
    }

    q->x += q->vx * dt;
    q->y += q->vy * dt;
    q->z += q->vz * dt;
    return 1;
}

int particulaAditiva(int tipo)
{
    return tipo == S11_BRASA || tipo == S11_EXPLOSAO;
}

/* ------------------------------------------------------------------ */
/* Brasas da lava e das tochas perto do personagem. A cada 0,25 s,    */
/* procura (num cubo de 10 blocos para cada lado e 6 para cima e para */
/* baixo) as superfícies de lava e as tochas, e guarda até 64 lugares */
/* de onde sair brasa. A cada quadro, sorteia alguns desses lugares   */
/* e solta uma brasa: a taxa é de ~6 brasas por segundo por lugar.    */
/* O mesmo levantamento dá a lava mais próxima, a fonte do som.       */
/* ------------------------------------------------------------------ */

#define MAX_FONTES 64
static float fontes[MAX_FONTES][3];
static int   numFontes = 0;
static float lavaProxima[3];
static int   haLava = 0;
static float tempoBusca = 0.0f;

static void buscaFontes(void)
{
    int cx = (int)floorf(jogadorX), cy = (int)floorf(jogadorY), cz = (int)floorf(jogadorZ);
    int x, y, z;
    float melhor = 1e9f;

    numFontes = 0;
    haLava = 0;
    for (x = cx - 10; x <= cx + 10; x++)
        for (z = cz - 10; z <= cz + 10; z++)
            for (y = cy - 6; y <= cy + 6; y++) {
                int tipo = blocoNoMundo(x, y, z);
                float fy;

                if (tipo == LAVA && blocoNoMundo(x, y + 1, z) == VAZIO) fy = y + 1.0f;
                else if (tipo == TOCHA) fy = y + 0.8f;
                else continue;

                if (tipo == LAVA) {
                    float dx = x + 0.5f - jogadorX, dy = fy - jogadorY, dz = z + 0.5f - jogadorZ;
                    float d2 = dx * dx + dy * dy + dz * dz;
                    if (d2 < melhor) {
                        melhor = d2;
                        lavaProxima[0] = x + 0.5f; lavaProxima[1] = fy; lavaProxima[2] = z + 0.5f;
                        haLava = 1;
                    }
                }
                if (numFontes < MAX_FONTES) {
                    fontes[numFontes][0] = x + 0.5f;
                    fontes[numFontes][1] = fy;
                    fontes[numFontes][2] = z + 0.5f;
                    numFontes++;
                }
            }
}

void atualizaEfeitos(float dt)
{
    float esperado;

    tempoBusca -= dt;
    if (tempoBusca <= 0.0f) {
        buscaFontes();
        tempoBusca = 0.25f;
    }
    if (numFontes == 0) return;

    /* número esperado de brasas neste quadro; a parte fracionária vira
       uma chance (0,3 brasa = 30% de soltar uma) */
    esperado = numFontes * 6.0f * dt;
    while (esperado > 0.0f) {
        if (esperado >= 1.0f || sorteia(0, 1) < esperado) {
            int i = rand() % numFontes;
            emitir(S11_BRASA, fontes[i][0] + sorteia(-0.3f, 0.3f), fontes[i][1],
                   fontes[i][2] + sorteia(-0.3f, 0.3f), 1, 1.0f, 0.85f, 0.3f);
        }
        esperado -= 1.0f;
    }
}

void fonteDeLava(float *x, float *y, float *z)
{
    if (!haLava) { *x = *y = *z = NAN; return; }
    *x = lavaProxima[0];  *y = lavaProxima[1];  *z = lavaProxima[2];
}

/* ================================================================== */
/* SONS                                                               */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* Os sons de evento da semana 11 (tocar) não são posicionais: tocam  */
/* com o mesmo volume em qualquer lugar. Para os sons de inimigos,    */
/* que podem estar longe, um corte simples: só tocam se a fonte está  */
/* a até "alcance" blocos do personagem. Os contínuos (fogo, água e   */
/* agora a lava) é que usam a atenuação com a distância da miniaudio. */
/* ------------------------------------------------------------------ */

static void tocarPerto(const char *arquivo, float x, float y, float z, float alcance)
{
    float dx = x - jogadorX, dy = y - jogadorY, dz = z - jogadorZ;
    if (dx * dx + dy * dy + dz * dz <= alcance * alcance) tocar(arquivo);
}

void somFlechaDisparada(float x, float y, float z) { tocarPerto("sons/arco.wav", x, y, z, 20.0f); }
void somFlechaAcertou(float x, float y, float z)   { tocarPerto("sons/flecha_acerto.wav", x, y, z, 16.0f); }
void somPavio(float x, float y, float z)           { tocarPerto("sons/pavio.wav", x, y, z, 16.0f); }
void somVitoria(void)                              { tocar("sons/vitoria.wav"); }
void somPuxarArco(void)                            { tocar("sons/puxar_arco.wav"); }
void somOuroEntregue(void)                         { tocar("sons/ouro_entregue.wav"); }
void somTotemDesperta(float x, float y, float z)   { tocarPerto("sons/totem_desperta.wav", x, y, z, 48.0f); }
void somTotemPouso(float x, float y, float z)      { tocarPerto("sons/totem_pouso.wav", x, y, z, 32.0f); }
void somBolaDeFogo(float x, float y, float z)      { tocarPerto("sons/bola_fogo.wav", x, y, z, 32.0f); }
void somTotemDesmorona(float x, float y, float z)  { tocarPerto("sons/totem_desmorona.wav", x, y, z, 48.0f); }

/* Faíscas do pavio aceso: as mesmas da fogueira (S11_FAISCA). */
void faiscaPavio(float x, float y, float z)
{
    if (sorteia(0, 1) < 0.35f) emitir(S11_FAISCA, x, y, z, 1, 1.0f, 0.7f, 0.2f);
}

/* Explosão: a bola de fogo (60 partículas), fumaça e fragmentos de
   terra, e o estrondo, que se ouve de longe. */
void efeitoExplosao(float x, float y, float z)
{
    emitir(S11_EXPLOSAO, x, y, z, 60, 1.0f, 0.9f, 0.6f);
    emitir(S11_FUMACA, x, y + 0.5f, z, 20, 0.30f, 0.30f, 0.32f);
    emitir(S11_FRAGMENTO, x, y, z, 25, 0.45f, 0.33f, 0.22f);
    tocarPerto("sons/explosao.wav", x, y, z, 48.0f);
}
