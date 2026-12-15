/*
 * novo/objetivo.h: o objetivo do jogo, com condição de vitória.
 *
 * Requisito: "1 objetivo de jogo com condição de vitória". Juntar
 * OURO_NECESSARIO minérios de ouro e entregá-los no ALTAR, perto do
 * início.
 *
 *   - O ouro é juntado como qualquer bloco: quebrado (só com a picareta,
 *     ver ferramentas.c), ele cai como item e vai para contagem[].
 *   - Com o botão direito mirando o altar, todo o ouro que o jogador
 *     carrega é entregue (até completar OURO_NECESSARIO).
 *   - O HUD mostra "Ouro no altar: n/5"; ao completar, o estado passa a
 *     ESTADO_VITORIA (tela em telas.c) e toca o som de vitória.
 *
 * Usa do mine.c: alvo, blocoNoMundo, contagem, emitir, escreve, liberaCursor.
 */

#ifndef NOVO_OBJETIVO_H
#define NOVO_OBJETIVO_H

#define ALTAR_X 13          /* coluna do altar: à vista do início, dentro */
#define ALTAR_Z 13          /* da clareira (sem árvore em cima)           */
#define OURO_NECESSARIO 5

/* Põe o altar no mundo; chamado em cenarioFixo, a cada pedaço gerado
   (colocaBloco só grava se a coluna cair no pedaço em geração). */
void altarEm(void);

/* Botão direito: se a mira está no altar, entrega o ouro e devolve 1
   (o clique não coloca bloco). Devolve 0 se a mira está em outra coisa. */
int usaAltar(void);

/* Linha do objetivo no HUD, abaixo das informações da semana 12 */
void desenhaObjetivo(void);

/* Quantos ouros já estão no altar (0 a OURO_NECESSARIO) */
int ouroNoAltar(void);

#endif /* NOVO_OBJETIVO_H */
