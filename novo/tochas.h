/*
 * novo/tochas.h: a luz das tochas.
 *
 * Requisito: "1 bloco que emita luz, como tocha, lava ou lanterna,
 * iluminando os arredores com luz pontual".
 */

#ifndef NOVO_TOCHAS_H
#define NOVO_TOCHAS_H

#define MAX_LUZES_TOCHA   4     /* GL_LIGHT1 a GL_LIGHT4 */
#define RAIO_BUSCA_TOCHA 20     /* só tochas a até 20 blocos acendem */
#define INTERVALO_BUSCA 200     /* ms entre duas buscas */

/* Liga GL_LIGHT1..4 nas tochas mais próximas do personagem. Chamada no
   fim de atualizaCeuELuz, a cada quadro, depois do gluLookAt (a posição
   da luz é transformada pela matriz corrente, como um vértice). */
void defineLuzesDasTochas(void);

/* Desliga as luzes das tochas (demonstração de iluminação, tecla I). */
void desligaLuzesDasTochas(void);

#endif /* NOVO_TOCHAS_H */
