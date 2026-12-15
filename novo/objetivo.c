/*
 * novo/objetivo.c: o objetivo do jogo (juntar ouro e entregar no altar).
 *
 * Usa do mine.c: alturaDoTerreno, colocaBloco, alvo, blocoNoMundo,
 * contagem, emitir, escreve, liberaCursor e sujaTodosOsPedacos.
 */

#include "../jogo.h"

/* ------------------------------------------------------------------ */
/* O altar é um bloco só, sobre o chão, na coluna (ALTAR_X, ALTAR_Z). */
/* Como a casinha de vidro e a fogueira, faz parte do "cenário fixo": */
/* não é sorteado, está sempre no mesmo lugar, em qualquer semente.   */
/* Se o chão ali estiver abaixo do nível do mar, o altar fica logo    */
/* acima da água, para não sumir num lago.                            */
/* ------------------------------------------------------------------ */

void altarEm(void)
{
    int h = alturaDoTerreno(ALTAR_X, ALTAR_Z);

    if (h < NIVEL_AGUA) h = NIVEL_AGUA;
    colocaBloco(ALTAR, ALTAR_X, h + 1, ALTAR_Z);
}

/* ------------------------------------------------------------------ */
/* A entrega. O estado do objetivo é um número só: quantos ouros já   */
/* estão no altar. A vitória acontece uma vez, na entrega que faz o   */
/* número chegar a OURO_NECESSARIO; depois disso o altar só responde  */
/* com um aviso, e o jogador pode continuar explorando o mundo.       */
/*                                                                    */
/* A entrega exige o minério de ouro selecionado na barra (página 2,  */
/* tecla 7): segurar o ouro e clicar no altar com o botão direito.    */
/* O ouro sai de contagem[MINERIO_OURO], o mesmo vetor da barra de    */
/* itens (semana 10). Cada clique entrega UM ouro: o jogador vê cada  */
/* encaixe do altar se encher e ouve o sino, e a vitória vem no 5º    */
/* clique. (Entregar tudo de uma vez fazia os 5 ouros iniciais darem  */
/* a vitória no primeiro clique.)                                     */
/* ------------------------------------------------------------------ */

static int entregue = 0;

int ouroNoAltar(void)
{
    return entregue;
}

int usaAltar(void)
{
    char texto[96];
    float x, y, z;

    if (!alvo.acertou || blocoNoMundo(alvo.x, alvo.y, alvo.z) != ALTAR)
        return 0;
    /* Só com o OURO na mão. Com outro item, o clique no altar é um
       clique comum (coloca o bloco encostado nele, puxa o arco...). */
    if (itemNaMao() != MINERIO_OURO)
        return 0;

    x = alvo.x + 0.5f;  y = alvo.y + 1.0f;  z = alvo.z + 0.5f;  /* topo do altar */

    if (entregue >= OURO_NECESSARIO) {
        mostraAviso("O altar ja esta completo");
        return 1;
    }
    if (contagem[MINERIO_OURO] <= 0) {
        sprintf(texto, "Traga minerio de ouro (%d/%d). Use a picareta!",
                entregue, OURO_NECESSARIO);
        mostraAviso(texto);
        return 1;
    }

    contagem[MINERIO_OURO]--;               /* um ouro por clique */
    entregue++;
    tituloSujo = 1;                         /* o título da janela lista os itens */
    sujaTodosOsPedacos();                   /* a textura do altar mostra o ouro
                                               (celulaDoAltar, em blocos.c): os
                                               pedaços precisam ser regravados */

    /* um punhado de brasas douradas pelo ouro entregue */
    emitir(S11_BRASA, x, y, z, 8, 1.0f, 0.85f, 0.3f);

    if (entregue < OURO_NECESSARIO) {
        sprintf(texto, "Ouro entregue: %d/%d", entregue, OURO_NECESSARIO);
        mostraAviso(texto);
        somOuroEntregue();                  /* o tilintar (novo/efeitos.c) */
        return 1;
    }

    /* Vitória: uma chuva de faíscas, o som e a tela (telas.c). O cursor
       é liberado para o jogador poder clicar nos botões. */
    emitir(S11_EXPLOSAO, x, y + 0.5f, z, 30, 1.0f, 0.8f, 0.2f);
    emitir(S11_FAISCA, x, y, z, 40, 1.0f, 0.57f, 0.12f);
    somVitoria();
    textoVitoria = "O altar recebeu o ouro. O mundo continua aberto.";
    estadoJogo = ESTADO_VITORIA;
    botaoSelecionado = 0;
    liberaCursor();
    return 1;
}

/* ------------------------------------------------------------------ */
/* HUD: uma linha logo abaixo da linha de FPS e posição, em dourado,  */
/* com o progresso e quanto ouro o jogador carrega.                   */
/* ------------------------------------------------------------------ */

void desenhaObjetivo(void)
{
    char texto[128];

    if (entregue >= OURO_NECESSARIO)
        sprintf(texto, "Objetivo cumprido: o altar recebeu %d ouros", OURO_NECESSARIO);
    else if (totemDerrotado())
        sprintf(texto, "Objetivo cumprido: o totem de basalto caiu");
    else
        sprintf(texto, "Objetivo: ouro no altar %d/%d   (carregando: %d)",
                entregue, OURO_NECESSARIO, contagem[MINERIO_OURO]);
    glDisable(GL_TEXTURE_2D);
    glColor3f(1.0f, 0.84f, 0.25f);
    escreve(GLUT_BITMAP_HELVETICA_18, 14.0f, alturaJanela - 48.0f, texto);

    /* o outro caminho para a vitória (novo/chefe.c) */
    if (entregue < OURO_NECESSARIO && !totemDerrotado() && chefeAtivo() == NULL) {
        const char *dica =
            "Ou: monte um T de basalto com 3 cabecas de pedra em cima e derrote o totem";
        glColor3f(0.0f, 0.0f, 0.0f);        /* sombra: legível sobre o céu */
        escreve(GLUT_BITMAP_HELVETICA_12, 15.0f, alturaJanela - 69.0f, dica);
        glColor3f(1.0f, 0.93f, 0.80f);
        escreve(GLUT_BITMAP_HELVETICA_12, 14.0f, alturaJanela - 68.0f, dica);
    }
    desenhaVidaDoChefe();
}
