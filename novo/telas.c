/*
 * novo/telas.c: tela de morte (RENASCER / SAIR) e tela de vitória
 * (CONTINUAR / MENU PRINCIPAL).
 *
 * Usa do mine.c: estadoJogo, botaoSelecionado, desenhaBotao,
 * desenhaTextoCentralizado, retangulo, fechaMenu e reapareceJogador.
 */

#include "../jogo.h"

#define FONTE_GRANDE GLUT_BITMAP_TIMES_ROMAN_24
#define FONTE_TEXTO  GLUT_BITMAP_HELVETICA_18

/* ------------------------------------------------------------------ */
/* Aviso: o texto fica guardado com a hora em que apareceu; o desenho */
/* compara com a hora atual e some depois de 2 s, nos últimos 0,5 s   */
/* clareando até sumir (alfa decrescente, com mistura).               */
/* ------------------------------------------------------------------ */

static char textoAviso[96] = "";
static int  inicioAviso = -100000;

void mostraAviso(const char *texto)
{
    snprintf(textoAviso, sizeof textoAviso, "%s", texto);
    inicioAviso = glutGet(GLUT_ELAPSED_TIME);
}

void desenhaAviso(void)
{
    float idade = (glutGet(GLUT_ELAPSED_TIME) - inicioAviso) / 1000.0f;
    float alfa = idade < 1.5f ? 1.0f : 1.0f - (idade - 1.5f) / 0.5f;
    float cx = larguraJanela / 2.0f, y = alturaJanela * 0.30f;
    float meia;

    if (idade > 2.0f || textoAviso[0] == 0) return;
    meia = glutBitmapLength(FONTE_TEXTO, (const unsigned char *)textoAviso) / 2.0f + 16.0f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, 0.55f * alfa);
    retangulo(cx - meia, y - 10.0f, cx + meia, y + 26.0f);
    glColor4f(1.0f, 0.92f, 0.55f, alfa);
    desenhaTextoCentralizado(FONTE_TEXTO, cx, y, textoAviso);
    glDisable(GL_BLEND);
}

const char *textoVitoria = "O altar recebeu o ouro. O mundo continua aberto.";

int ehTelaNova(void)
{
    return estadoJogo == ESTADO_MORTO || estadoJogo == ESTADO_VITORIA;
}

int numeroBotoesTelaNova(void)
{
    return 2;
}

/* Botão 0: renascer (morte) ou continuar jogando (vitória).
   Botão 1: sair do jogo (morte) ou voltar ao menu principal (vitória). */
void acionaBotaoNovo(int indice)
{
    if (estadoJogo == ESTADO_MORTO) {
        if (indice == 0) {
            reapareceJogador();             /* início, vida cheia, sem inimigos */
            fechaMenu();                    /* volta a jogar e captura o cursor */
        } else
            exit(0);
    } else if (estadoJogo == ESTADO_VITORIA) {
        if (indice == 0) fechaMenu();
        else {
            estadoJogo = ESTADO_MENU_PRINCIPAL;
            botaoSelecionado = 0;
        }
    }
}

/* Teclado nas duas telas, como nos menus das aulas: Tab troca o botão,
   Enter ou espaço aciona. Q sai do jogo. */
void teclaTelaNova(unsigned char tecla)
{
    if (tecla == 9)
        botaoSelecionado = (botaoSelecionado + 1) % numeroBotoesTelaNova();
    else if (tecla == 13 || tecla == ' ')
        acionaBotaoNovo(botaoSelecionado);
    else if (tecla == 'q' || tecla == 'Q')
        exit(0);
}

/* O fundo escurecido já foi desenhado por desenhaInterface. Na morte,
   um véu vermelho por cima; na vitória, dourado. */
void desenhaTelaNova(void)
{
    int morte = estadoJogo == ESTADO_MORTO;
    float cx = larguraJanela / 2.0f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (morte) glColor4f(0.55f, 0.0f, 0.0f, 0.35f);
    else       glColor4f(0.70f, 0.55f, 0.05f, 0.25f);
    retangulo(0, 0, (float)larguraJanela, (float)alturaJanela);
    glDisable(GL_BLEND);

    if (morte) {
        glColor3f(1.0f, 0.35f, 0.30f);
        desenhaTextoCentralizado(FONTE_GRANDE, cx, alturaJanela * 0.72f, "VOCÊ MORREU");
        glColor3f(0.95f, 0.90f, 0.90f);
        desenhaTextoCentralizado(FONTE_TEXTO, cx, alturaJanela * 0.64f, causaDaMorte);
        desenhaBotao(0, "RENASCER");
        desenhaBotao(1, "SAIR");
    } else {
        glColor3f(1.0f, 0.86f, 0.30f);
        desenhaTextoCentralizado(FONTE_GRANDE, cx, alturaJanela * 0.72f, "VITÓRIA!");
        glColor3f(0.95f, 0.95f, 0.90f);
        desenhaTextoCentralizado(FONTE_TEXTO, cx, alturaJanela * 0.64f, textoVitoria);
        desenhaBotao(0, "CONTINUAR");
        desenhaBotao(1, "MENU PRINCIPAL");
    }
}
