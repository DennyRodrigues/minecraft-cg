/*
 * novo/telas.h: as telas de morte e de vitória.
 *
 * São dois estados novos do jogo (ESTADO_MORTO e ESTADO_VITORIA, no
 * enum EstadoJogo do jogo.h), no mesmo esquema dos menus da semana 10:
 * cada estado decide o que a interface desenha e o que o teclado e o
 * mouse fazem. As funções do mine.c que tratam os menus (botões,
 * cliques, teclas, desenho) perguntam aqui quando o estado é um destes.
 */

#ifndef NOVO_TELAS_H
#define NOVO_TELAS_H

int  ehTelaNova(void);                  /* 1 em ESTADO_MORTO ou _VITORIA */
int  numeroBotoesTelaNova(void);
void acionaBotaoNovo(int indice);
void teclaTelaNova(unsigned char tecla);
void desenhaTelaNova(void);

/* Aviso curto no meio da tela, durante o jogo ("Só a picareta quebra o
   ouro", "Ouro entregue: 3/5"...). Some sozinho em 2 s. */
void mostraAviso(const char *texto);

/* Frase da tela de vitória: muda conforme o caminho (altar ou totem) */
extern const char *textoVitoria;
void desenhaAviso(void);

#endif /* NOVO_TELAS_H */
