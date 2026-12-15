/*
 * novo/vida.h: vida do jogador, dano e morte.
 *
 * Requisito: "Barra de vida do jogador, com dano por inimigos e por
 * queda, e tela de morte com renascimento". A barra de vida são os dez
 * corações das aulas (desenhaCoracoes); aqui ficam as fontes de dano
 * novas e a passagem para a tela de morte (novo/telas.c).
 */

#ifndef NOVO_VIDA_H
#define NOVO_VIDA_H

#define QUEDA_SEGURA     3.0f   /* blocos de queda sem dano */
#define DANO_CACTO       1
#define DANO_LAVA        4
#define INTERVALO_LAVA   0.5f   /* s entre duas queimaduras na lava */

/* Toda perda de vida passa por aqui: inimigos, queda, cacto, lava,
   flecha, explosão. Respeita a invulnerabilidade curta depois de cada
   dano (a menos que ignoraInvulneravel), toca o som, e com a vida a
   zero abre a tela de morte. causa é a frase mostrada nela. Devolve 1
   se o jogador morreu. */
int danoAoJogador(int quantidade, const char *causa, int ignoraInvulneravel);

/* A cada quadro, logo depois de moveJogador: queda, cacto e lava.
   estavaNoChao e velocidadeImpacto são lidos ANTES do movimento. */
void atualizaVida(float dt, int estavaNoChao, float velocidadeImpacto);

/* Faixa vermelha na borda da tela logo depois de levar dano */
void desenhaEfeitoDano(void);

extern const char *causaDaMorte;

#endif /* NOVO_VIDA_H */
