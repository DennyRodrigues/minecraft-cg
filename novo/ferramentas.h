/*
 * novo/ferramentas.h: picareta, espada, quebra com tempo e o item na mão.
 *
 * Requisito: "2 ferramentas ou armas que mudem a ação, como uma picareta
 * que quebra pedra mais rápido e uma espada que causa mais dano,
 * exibidas na mão do personagem". Fizemos 3: a picareta, a espada e o
 * arco, que atira flechas (puxar com o botão direito e soltar).
 */

#ifndef NOVO_FERRAMENTAS_H
#define NOVO_FERRAMENTAS_H

#define FATOR_PICARETA  5.0f    /* quebra pedra, arenito e ouro 5x mais rápido */
#define FATOR_ESPADA    2       /* a espada dobra o dano do golpe */
#define DURACAO_GOLPE   0.25f   /* s do movimento do braço */
#define TEMPO_TENSAO    1.0f    /* s segurando para puxar o arco até o fim */
#define TENSAO_MINIMA   0.15f   /* menos que isto, soltar não atira */

int  itemNaMao(void);           /* tipo do espaço selecionado da barra */

/* Quebra com tempo: o clique começa, segurar continua. */
void comecaQuebra(void);        /* clique esquerdo num bloco */
void soltaBotaoEsquerdo(void);  /* o botão subiu: para de quebrar */
void atualizaQuebra(float dt);  /* a cada quadro, em atualizaJogo */
void desenhaRachadura(void);    /* por cima do bloco mirado */

int  danoDoAtaque(void);        /* DANO_ATAQUE, dobrado com a espada */
void iniciaGolpe(void);         /* balanço do braço (golpe ou quebra) */
float anguloGolpe(void);        /* graus a somar ao braço direito */

/* Arco: segurar o botão direito puxa a corda, soltar atira. */
void  comecaPuxarArco(void);    /* botão direito desceu, com o arco na mão */
void  soltaBotaoDireito(void);  /* botão direito subiu: atira, se puxado */
float tensaoDoArco(void);       /* 0 (solto) a 1 (puxado até o fim) */
void  desenhaTensaoDoArco(void);    /* barrinha abaixo da mira */

/* O item na mão: em terceira pessoa, preso à mão do boneco (chamada
   dentro de desenhaJogador, com a matriz do braço direito); em
   primeira pessoa, o braço no canto da tela. */
void desenhaItemNaMaoDoBoneco(void);
void desenhaMaoPrimeiraPessoa(void);

#endif /* NOVO_FERRAMENTAS_H */
