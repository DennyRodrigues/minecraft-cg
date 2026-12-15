/*
 * novo/inimigos.h: os dois inimigos novos e o que eles têm em comum.
 *
 * Requisito: "2 novos tipos de inimigo, com animação e comportamento
 * diferentes do inimigo feito em aula, como um que ataca à distância e
 * um que voa ou explode".
 *   ARQUEIRO   mantém distância e atira flechas em arco (novo/arqueiro.c)
 *   EXPLOSIVO  chega perto, acende o pavio e explode (novo/explosivo.c)
 *
 * O vetor inimigos[] das aulas continua o mesmo: cada inimigo ganhou um
 * campo tipo, e as funções do zumbi (atualizaInimigo, desenhaInimigo)
 * perguntam primeiro aqui se o inimigo é de um tipo novo.
 */

#ifndef NOVO_INIMIGOS_H
#define NOVO_INIMIGOS_H

#define TIPO_ZUMBI     0        /* o das aulas */
#define TIPO_ARQUEIRO  1
#define TIPO_EXPLOSIVO 2
#define TIPO_CHEFE     3        /* o totem de basalto, só por invocação (novo/chefe.c) */

/* Chance de cada tipo ao surgir (o resto é zumbi) */
#define CHANCE_ARQUEIRO  0.30f
#define CHANCE_EXPLOSIVO 0.25f

/* ------------------------------------------------------------------ */
/* Cores dos inimigos novos. Como PELE, CAMISA ou ZUMBI_PELE nas      */
/* aulas, são "tipos" que nunca aparecem no mundo: só escolhem a cor  */
/* sólida de uma peça em desenhaBloco (corDaFace). Ficam acima de     */
/* NUM_TIPOS, porque não são itens nem blocos e não precisam de lugar */
/* nos vetores indexados pelo tipo (contagem[]).                      */
/* ------------------------------------------------------------------ */
#define COR_OSSO        40
#define COR_OSSO_ESCURO 41
#define COR_ARCO        42
#define COR_FLECHA      43
#define COR_PONTA       44
#define COR_PEDRA_VIVA  45      /* explosivo: corpo de pedra */
#define COR_PEDRA_ESCURA 46     /* explosivo: cabeça e patas */
#define COR_OLHO_BRASA  47
#define COR_MUSGO       48      /* explosivo: musgo no dorso */
#define COR_PISCA       49
#define COR_FENDA       50      /* explosivo: fenda em brasa, apagada */

int corDaFaceNova(int tipo, float *r, float *g, float *b);  /* 1 se tratou */

/* Comum (novo/inimigos.c) */
void  sorteiaTipoInimigo(Inimigo *e);         /* ao surgir */
int   atualizaInimigoNovo(Inimigo *e, float dt);  /* 0: é zumbi */
int   desenhaInimigoNovo(const Inimigo *e);       /* 0: é zumbi */
int   inimigoFereNoContato(const Inimigo *e);
const char *causaDoContato(const Inimigo *e); /* texto da tela de morte */
float larguraDoInimigo(const Inimigo *e);     /* a caixa: o totem é maior */
float alturaDoInimigo(const Inimigo *e);
int   inimigoQueSome(void);                   /* de dia: qualquer um, menos o totem */
void  inimigoDerrotado(const Inimigo *e);     /* vida chegou a 0 */
void  removeInimigosMortos(void);
int   moveInimigo(Inimigo *e, float mx, float mz, float velocidade, float dt); /* bits BLOQ_ */
float distanciaAoJogador(const Inimigo *e, float *dx, float *dz);
int   linhaDeVisao(float ax, float ay, float az, float bx, float by, float bz);

/* Arqueiro e flechas (novo/arqueiro.c) */
void atualizaArqueiro(Inimigo *e, float dt);
void desenhaArqueiro(const Inimigo *e);
void atualizaFlechas(float dt);
void soltaFlechaDoJogador(float x, float y, float z,       /* o arco */
                          float vx, float vy, float vz, int dano);
void desenhaFlechas(void);
void limpaFlechas(void);

/* Explosivo (novo/explosivo.c) */
void atualizaExplosivo(Inimigo *e, float dt);
void desenhaExplosivo(const Inimigo *e);

#endif /* NOVO_INIMIGOS_H */
