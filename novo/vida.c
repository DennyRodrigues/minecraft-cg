/*
 * novo/vida.c: dano por queda, cacto e lava; morte.
 *
 * Usa do mine.c: vidaJogador, invulnerabilidade, a posição do
 * personagem, blocoNoMundo, s11_dano_jogador (som), estadoJogo,
 * liberaCursor, retangulo e as medidas da janela.
 */

#include "../jogo.h"

const char *causaDaMorte = "";
static float tempoDesdeDano = 10.0f;    /* para o vermelho na tela */
static float tempoLava = 0.0f;          /* s até a próxima queimadura */

/* ------------------------------------------------------------------ */
/* Dano. Antes, o único dano era o contato com o zumbi, escrito dentro */
/* de atualizaInimigos. Agora há seis fontes, e todas fazem a mesma   */
/* coisa: tirar vida, ligar a invulnerabilidade curta (para um contato */
/* que dura vários quadros não tirar vida em todos eles), tocar o som */
/* e, se a vida acabou, abrir a tela de morte. Por isso a conta ficou */
/* numa função só, e atualizaInimigos passou a chamá-la também.       */
/*                                                                    */
/* A morte não chama mais reapareceJogador direto: muda o estado do   */
/* jogo para ESTADO_MORTO (a tela de morte, semana 10: menus como     */
/* estados). Com o jogo fora de ESTADO_JOGANDO, atualizaJogo não      */
/* simula nada: o mundo fica parado atrás da tela até o botão         */
/* RENASCER, que aí sim chama reapareceJogador.                       */
/* ------------------------------------------------------------------ */

int danoAoJogador(int quantidade, const char *causa, int ignoraInvulneravel)
{
    if (estadoJogo != ESTADO_JOGANDO || quantidade <= 0) return 0;
    if (!ignoraInvulneravel && invulnerabilidade > 0.0f) return 0;

    vidaJogador -= quantidade;
    if (vidaJogador < 0) vidaJogador = 0;
    invulnerabilidade = INVULNERAVEL_TEMPO;
    tempoDesdeDano = 0.0f;
    tituloSujo = 1;
    s11_dano_jogador(vidaJogador <= 0);     /* som de dano ou de morte */

    if (vidaJogador > 0) return 0;
    causaDaMorte = causa;
    estadoJogo = ESTADO_MORTO;
    botaoSelecionado = 0;
    liberaCursor();                         /* para clicar no botão */
    return 1;
}

/* ------------------------------------------------------------------ */
/* Contato com um tipo de bloco: alguma célula ocupada pela caixa do  */
/* personagem (a mesma da colisão, semana 5), alargada de folga para  */
/* os lados, é desse tipo? A folga serve para o cacto: ele é sólido,  */
/* então a caixa nunca entra nele; só encosta. Alargada de 0,05, a    */
/* caixa encostada passa a "tocar" a célula do cacto. A lava não é    */
/* sólida: a caixa entra nela, e a folga pode ser 0.                  */
/* As células cobertas vão de floor(mínimo) a floor(máximo - ε): o ε  */
/* evita contar a célula vizinha quando a caixa só a toca na borda.   */
/* ------------------------------------------------------------------ */

static int tocaBloco(int tipo, float folga)
{
    float meia = LARGURA_JOGADOR / 2.0f + folga;
    int x0 = (int)floorf(jogadorX - meia), x1 = (int)floorf(jogadorX + meia - 0.001f);
    int z0 = (int)floorf(jogadorZ - meia), z1 = (int)floorf(jogadorZ + meia - 0.001f);
    int y0 = (int)floorf(jogadorY - folga);
    int y1 = (int)floorf(jogadorY + ALTURA_JOGADOR - 0.001f);
    int x, y, z;

    for (x = x0; x <= x1; x++)
        for (y = y0; y <= y1; y++)
            for (z = z0; z <= z1; z++)
                if (blocoNoMundo(x, y, z) == tipo) return 1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* DANO POR QUEDA                                                     */
/*                                                                    */
/* A física da semana 9 não guarda de que altura o personagem caiu,   */
/* mas guarda a velocidade, e as duas se relacionam pela conservação  */
/* de energia (a mesma conta da altura do pulo, em VELOCIDADE_PULO):  */
/*                                                                    */
/*      v^2 = 2 * g * h     =>     h = v^2 / (2 * g)                  */
/*                                                                    */
/* Então, no quadro em que ele toca o chão (não estava apoiado e      */
/* agora está), a velocidade de impacto dá a altura da queda. Até     */
/* QUEDA_SEGURA (3 blocos) não dói; acima disso, 1 de vida (meio      */
/* coração) por bloco a mais. Um pulo normal cai de 1,22 bloco: nada. */
/*                                                                    */
/*   queda de   4 blocos  v = 12,6 blocos/s   dano 1                  */
/*             10 blocos  v = 20,0            dano 6 ou 7 (a          */
/*                        integração quadro a quadro perde um pouco)  */
/*                                                                    */
/* A queda máxima (VELOCIDADE_QUEDA_MAXIMA = 30) equivale a 22,5      */
/* blocos: dano 19, quase a vida toda. Cair na água amortece: se o    */
/* corpo está dentro da água ao tocar o fundo, não há dano.           */
/* ------------------------------------------------------------------ */

static void danoDeQueda(int estavaNoChao, float velocidadeImpacto)
{
    float altura;
    int dano;

    if (estavaNoChao || !jogadorNoChao || velocidadeImpacto >= 0.0f) return;
    if (tocaBloco(AGUA, 0.0f)) return;      /* caiu na água */

    altura = velocidadeImpacto * velocidadeImpacto / (2.0f * GRAVIDADE);
    dano = (int)floorf(altura - QUEDA_SEGURA);
    if (dano > 0) danoAoJogador(dano, "Caiu de muito alto", 1);
}

void atualizaVida(float dt, int estavaNoChao, float velocidadeImpacto)
{
    tempoDesdeDano += dt;

    danoDeQueda(estavaNoChao, velocidadeImpacto);
    if (estadoJogo != ESTADO_JOGANDO) return;

    /* cacto: encostar fere, mas a invulnerabilidade de 1 s faz o dano
       vir em pulsos, não a cada quadro */
    if (tocaBloco(CACTO, 0.05f))
        danoAoJogador(DANO_CACTO, "Espetado por um cacto", 0);

    /* lava: queima a cada INTERVALO_LAVA enquanto o corpo estiver
       dentro, mesmo durante a invulnerabilidade (senão bastaria ficar
       parado na lava levando dano só uma vez por segundo) */
    if (tempoLava > 0.0f) tempoLava -= dt;
    if (tocaBloco(LAVA, 0.0f) && tempoLava <= 0.0f) {
        tempoLava = INTERVALO_LAVA;
        danoAoJogador(DANO_LAVA, "Queimado na lava", 1);
    }
}

/* ------------------------------------------------------------------ */
/* Retorno visual do dano: um véu vermelho por cima da cena, que some */
/* em 0,4 s. Desenhado na interface 2D (semana 10), com mistura: a    */
/* cor final é alfa x vermelho + (1 - alfa) x cena.                   */
/* ------------------------------------------------------------------ */

void desenhaEfeitoDano(void)
{
    float alfa;

    if (tempoDesdeDano >= 0.4f) return;
    alfa = 0.35f * (1.0f - tempoDesdeDano / 0.4f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.8f, 0.0f, 0.0f, alfa);
    retangulo(0, 0, (float)larguraJanela, (float)alturaJanela);
    glDisable(GL_BLEND);
}
