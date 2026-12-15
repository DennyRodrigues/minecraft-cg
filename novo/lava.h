/*
 * novo/lava.h: a lava animada por shader GLSL.
 *
 * Requisito: "1 novo efeito com shader, como lava". O shader segue o
 * molde dos da água e do fogo das aulas (inicializaShaders, no mine.c).
 */

#ifndef NOVO_LAVA_H
#define NOVO_LAVA_H

/* A lava não entra nas três passadas das aulas (opaca, recorte,
   translúcida): ela tem a sua, desenhada por desenhaLava, logo depois
   dos opacos. passadaDoBloco(LAVA) devolve este valor, que nenhuma das
   passadas das aulas desenha. */
#define PASSADA_LAVA 3

void inicializaLava(void);                  /* compila o shader; em main */
void geometriaLavaDoPedaco(Pedaco *p);      /* faces da lava (4ª lista) */
void desenhaLava(void);                     /* a cada quadro, após os opacos */

#endif /* NOVO_LAVA_H */
