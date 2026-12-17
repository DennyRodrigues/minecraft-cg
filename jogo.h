/*
 * jogo.h: o que os arquivos do jogo compartilham.
 *
 * O jogo das aulas está todo em mine.c. Para o seminário, o código novo
 * fica em arquivos próprios, na pasta novo/, e todos precisam conhecer
 * as mesmas constantes (tipos de bloco, tamanho do mundo...), os mesmos
 * tipos (Pedaco, Inimigo, Item, EstadoJogo...) e os protótipos das
 * funções e variáveis do mine.c que eles usam.
 *
 * Este arquivo é o bloco de "constantes e declarações antecipadas" que
 * ficava no topo do mine.c, movido para cá. As poucas mudanças do
 * seminário estão marcadas com um comentário "seminário". O mine.c passa
 * a incluí-lo, e cada arquivo de novo/ também.
 *
 * O que NÃO está aqui:
 *   - a miniaudio (MINIAUDIO_IMPLEMENTATION só pode aparecer em um
 *     arquivo do programa; fica no mine.c);
 *   - as declarações "static" do mine.c: static quer dizer "visível só
 *     dentro deste arquivo", então não faz sentido num cabeçalho, que é
 *     copiado em vários arquivos. Elas ficaram no mine.c, logo depois do
 *     #include "jogo.h".
 *
 * A guarda #ifndef JOGO_H impede que o conteúdo entre duas vezes no
 * mesmo arquivo, se ele for incluído de mais de um lugar.
 */

#ifndef JOGO_H
#define JOGO_H

#ifdef _WIN32
#include <windows.h>
#endif

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#include <OpenGL/glu.h>
#else
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <GL/glu.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define PI 3.14159265f
#define INFINITO 1e30f          /* "nunca": distância de um eixo paralelo ao raio */

/* Modos didáticos opcionais para a demonstração da Semana 10.
   Sem nenhuma flag, o projeto mantém o comportamento original. */
#ifndef DEMO_UI_MATRIX_ONLY   //Simula uma interface de usuário mínima, só com a matriz de blocos
#define DEMO_UI_MATRIX_ONLY 0 //Guarda apenas a matriz de projeção
#endif

#ifndef DEMO_UI_FIXED_BAR   //Simula uma interface de usuário mínima, só com a barra fixa de itens
#define DEMO_UI_FIXED_BAR 0 //A barra sai do centro ao redimensionar a janela
#endif

#ifndef DEMO_UI_RAW_MOUSE_Y   //Simula a necessidade de considerar o espelhamento do mouse
#define DEMO_UI_RAW_MOUSE_Y 0 //A GLUT fornece a posição do mouse com origem no canto superior esquerdo
#endif                        //A interface OpenGL foi configurada com origem no canto inferior esquerdo

#ifndef DEMO_UI_PAUSE_CLOCK   //Simula o arremesso do personagem na pausa segurando botão de movimento
#define DEMO_UI_PAUSE_CLOCK 0 //O relógio do jogo continua contando mesmo pausado, precisa reiniciar
#endif

#define DEMO_UI_FIXED_BAR_X 215.0f

/* Modos didáticos da Semana 12 (geração procedural). Cada um reproduz
   um defeito que a aula mostra antes da regra que o corrige. Sem
   nenhuma flag, o mundo é gerado do jeito certo. Ver
   demonstracao/semana12/README.md. */
#ifndef DEMO_PCG_RAND     /* 1: altura de cada coluna sorteada com rand(): */
#define DEMO_PCG_RAND 0   /*    espetos, e o terreno muda ao voltar        */
#endif

#ifndef DEMO_PCG_LOCAL    /* 1: o ruído recebe a posição DENTRO do pedaço: */
#define DEMO_PCG_LOCAL 0  /*    o mesmo pedaço repetido em toda direção    */
#endif

#ifndef DEMO_PCG_TRUNCA   /* 1: índice do pedaço com divisão que trunca    */
#define DEMO_PCG_TRUNCA 0 /*    rumo a zero: faixa duplicada perto da      */
#endif                    /*    origem, nas coordenadas negativas          */

/* ------------------------------------------------------------------ */
/* Tipos de bloco                                                     */
/* Cada tipo é só um número com nome. O número não muda a forma do    */
/* bloco (todos são o mesmo cubo); ele só escolhe a aparência: a      */
/* célula do atlas de cada face, em celulaDaFace(), ou a cor sólida,  */
/* em corDaFace(). Para criar um tipo novo: um #define aqui e um case */
/* em uma das duas.                                                   */
/* VAZIO marca uma posição sem bloco na matriz do mundo. Os tipos de  */
/* PELE a OLHO não aparecem no mundo: são as cores do personagem.     */
/* ------------------------------------------------------------------ */

#define VAZIO   0
#define GRAMA   1
#define TERRA   2
#define PEDRA   3
#define TRONCO  4
#define FOLHA   5
#define AREIA   6
#define AGUA    7
#define NUVEM   8
#define NEVE    9
#define PELE    10
#define CABELO  11
#define CAMISA  12
#define CALCA   13
#define SAPATO  14
#define OLHO_BRANCO 15
#define OLHO    16
#define VIDRO   17      /* semitransparente, da casinha de vidro */
#define PLANTA  18      /* planta em plano cruzado (semana 8) */
#define ZUMBI_PELE   19 /* cores do inimigo; ZUMBI_PELE também é o item */
#define ZUMBI_CAMISA 20 /* que ele deixa ao morrer ("carne")            */
#define ZUMBI_CALCA  21
#define ZUMBI_DANO   22 /* o inimigo todo fica vermelho ao ser atingido */
#define MACA         23 /* item: maçã, só aparece solta no chão          */
/* seminário: os tipos novos (ARENITO, CACTO, LAVA, ...) continuam a
   numeração daqui, e o NUM_TIPOS passou para lá, depois do último. */
#include "novo/blocos.h"

/* Em que passada de desenho cada tipo entra (ver desenhaOpacos):
   opacos primeiro, depois o recorte (folhas, com vazados) e por último
   os semitransparentes (vidro e água) */
#define PASSADA_OPACA       0
#define PASSADA_RECORTE     1
#define PASSADA_TRANSLUCIDA 2

/* ------------------------------------------------------------------ */
/* Tamanho do mundo e dos pedaços (semana 12)                         */
/* O mundo não tem borda: é dividido em pedaços (chunks) de           */
/* LADO_PEDACO x LADO_PEDACO colunas e altura total ALTURA_MUNDO.     */
/* Só os pedaços a até RAIO_PEDACOS do pedaço do personagem existem   */
/* na memória: (2 * RAIO_PEDACOS + 1)^2 deles.                        */
/* ------------------------------------------------------------------ */

#define LADO_PEDACO   16  /* colunas de cada pedaço, em x e em z */
#define ALTURA_MUNDO  32  /* andares em y, de 0 a 31 */
#ifndef RAIO_PEDACOS
#define RAIO_PEDACOS   2  /* pedaços gerados em volta do jogador: 5 x 5 */
#endif
#define MAX_PEDACOS   ((2 * RAIO_PEDACOS + 1) * (2 * RAIO_PEDACOS + 1))

/* ------------------------------------------------------------------ */
/* Terreno por ruído (semana 12). Efeito ao aumentar cada um:         */
/*                                                                    */
/*   FREQUENCIA    colinas mais estreitas e próximas                  */
/*   AMPLITUDE     diferença maior entre vales e picos                */
/*   OITAVAS       mais detalhe fino, mais cálculo por coluna         */
/*   PERSISTENCIA  detalhes mais fortes em relação à forma geral      */
/*   NIVEL_AGUA    mais área coberta por água                         */
/* ------------------------------------------------------------------ */

#define SEMENTE_PADRAO  35u   /* início em terra firme, com lago e picos à vista */
#define ALTURA_BASE     10
#define AMPLITUDE       16.0f
#ifndef FREQUENCIA
#define FREQUENCIA      0.03f /* -DFREQUENCIA=0.06 deixa as colinas mais juntas */
#endif
#ifndef OITAVAS
#define OITAVAS         4     /* -DOITAVAS=1 mostra uma camada só */
#endif
#define PERSISTENCIA    0.5f  /* razão entre amplitudes */
#define LACUNARIDADE    2.0f  /* razão entre frequências */
#define NIVEL_AGUA      7     /* nível do mar: abaixo disso, água */
#define FAIXA_AREIA     1     /* colunas até NIVEL_AGUA + isto viram areia */
#define NIVEL_NEVE      16    /* colunas a partir desta altura têm neve
                                 no topo em vez de grama */
#define ALTURA_NUVEM    28    /* altura (y) das nuvens, acima da neve */
#define PROB_ARVORE     0.015f
#define PROB_FLOR       0.04f
#define RAIO_CLAREIRA   7     /* sem árvores nem flores perto do início */

/* canais do espalhamento: usos independentes do mesmo hash */
#define CANAL_TERRENO   0u
#define CANAL_VEGETACAO 1u

/* ------------------------------------------------------------------ */
/* Atlas de texturas                                                  */
/* Uma única imagem com a aparência de todas as faces, dividida em    */
/* CELULAS_POR_LADO x CELULAS_POR_LADO células de mesmo tamanho. Cada */
/* CEL_ é o índice de uma célula, contado da esquerda para a direita  */
/* e de cima para baixo.                                              */
/* ------------------------------------------------------------------ */

#define ARQUIVO_ATLAS    "atlas.ppm"
#define CELULAS_POR_LADO 8      /* N: o atlas tem N x N células (seminário: era 4) */
#define TAMANHO_CELULA   16     /* pixels de lado de cada célula */

#define CEL_GRAMA_TOPO  0
#define CEL_GRAMA_LADO  1       /* terra com faixa de grama no alto */
#define CEL_TERRA       2
#define CEL_PEDRA       3
#define CEL_ANEIS       4       /* topo e base do tronco */
#define CEL_CASCA       5       /* laterais do tronco */
#define CEL_FOLHA       6       /* com vazados em magenta (cor-chave) */
#define CEL_VIDRO       7
#define CEL_AGUA        8
#define CEL_AREIA       9
#define CEL_NEVE        10
#define SEM_TEXTURA     (-1)    /* nuvem e personagem: cor sólida */
/* As 6 faces de um bloco, uma por bit, para dizer quais desenhar:
   FACE_TOPO | FACE_BASE são só o topo e a base */
#define FACE_FRENTE   1         /* z = 1 */
#define FACE_TRAS     2         /* z = 0 */
#define FACE_DIREITA  4         /* x = 1 */
#define FACE_ESQUERDA 8         /* x = 0 */
#define FACE_TOPO     16        /* y = 1 */
#define FACE_BASE     32        /* y = 0 */
#define TODAS_FACES   63

/* opacidade (alfa, de 0 a 255) dada às células semitransparentes no
   carregamento: o PPM não tem canal alfa */
#define ALFA_VIDRO 102          /* 0,4 */
#define ALFA_AGUA  153          /* 0,6 */

/* ------------------------------------------------------------------ */
/* Personagem                                                         */
/* Para a colisão, o personagem é uma caixa de LARGURA_JOGADOR x      */
/* ALTURA_JOGADOR x LARGURA_JOGADOR, centrada em x e z e apoiada nos  */
/* pés. Os olhos ficam ALTURA_OLHOS acima dos pés.                    */
/* ------------------------------------------------------------------ */

#define LARGURA_JOGADOR 0.6f    /* lado da caixa em x e z */
#define ALTURA_JOGADOR  1.8f    /* dos pés ao topo da cabeça */
#define ALTURA_OLHOS    1.6f    /* dos pés aos olhos */

#define VELOCIDADE       5.0f   /* blocos por segundo */
#define VELOCIDADE_GIRO  90.0f  /* graus por segundo (setas) */
#define DT_MAXIMO        0.1f   /* maior tempo de quadro aceito, em s */
#define FATOR_CORRIDA    2.0f   /* segurando R, a velocidade dobra */
#define PASSO_MAXIMO     0.5f   /* maior deslocamento testado de uma vez */

#define SENSIBILIDADE 0.1f      /* graus de giro por pixel de mouse */
#define LIMITE_PITCH  89.0f     /* inclinação máxima, para cima e para baixo */

/* ------------------------------------------------------------------ */
/* Câmera                                                             */
/* ------------------------------------------------------------------ */

#define PRIMEIRA_PESSOA 0
#define TERCEIRA_PESSOA 1

#define DISTANCIA_CAMERA 4.0f   /* recuo da câmera em terceira pessoa */
#define ELEVACAO_CAMERA  1.5f   /* altura da câmera acima da cabeça */

/* ------------------------------------------------------------------ */
/* Boneco (desenho do personagem em terceira pessoa)                  */
/* Medidas em blocos, no estilo do Minecraft: pernas, tronco e cabeça */
/* empilhados até ALTURA_JOGADOR, braços dos lados do tronco. Tudo    */
/* cabe num círculo de raio 0.3 em volta do eixo vertical, para o     */
/* boneco girado não sair da caixa de colisão (ver desenhaJogador).   */
/* ------------------------------------------------------------------ */

#define COMPRIMENTO_MEMBRO 0.7f /* braços e pernas */
#define PROFUNDIDADE_CORPO 0.2f /* espessura (z) de tronco e membros */
#define LARGURA_PERNA      0.15f
#define LARGURA_TRONCO     0.3f
#define LARGURA_BRACO      0.1f
#define LADO_CABECA        0.38f
#define BALANCO_MAXIMO     30.0f    /* graus de balanço de braços e pernas */
#define FASE_POR_BLOCO     3.9f     /* radianos de balanço por bloco andado */
#define VELOCIDADE_AMPLITUDE 6.0f   /* quão rápido o balanço começa e para */

#define FOV_MIN 20.0f
#define FOV_MAX 90.0f

/* ------------------------------------------------------------------ */
/* Semana 9: seleção, edição, física, itens, inimigos e dia e noite   */
/* ------------------------------------------------------------------ */

/* seleção e edição de blocos */
#define ALCANCE        5.0f     /* até onde a mira alcança, em blocos */
#define FOLGA_CONTORNO 0.003f   /* o contorno é maior que o bloco por isso,
                                   para as linhas não brigarem com as faces
                                   no buffer de profundidade (semana 4) */
#ifndef CONSOME_ITENS             /* seminário: -DCONSOME_ITENS=0 para testar */
#define CONSOME_ITENS  1        /* 1: colocar gasta um item do tipo (precisa
                                   tê-lo recolhido); 0: blocos ilimitados
                                   (seminário: era 0 nas aulas) */
#endif

/* início do personagem (também usado ao reaparecer). A altura não é
   constante: depende do terreno gerado pela semente (posicaoInicial). */
#define INICIO_X 8.5f
#define INICIO_Z 10.5f

/* física: blocos e segundos */
#define GRAVIDADE        20.0f  /* aceleração para baixo, blocos/s^2 */
#define VELOCIDADE_PULO   7.0f  /* altura do pulo = v^2 / 2g = 1,22 bloco */
#define VELOCIDADE_QUEDA_MAXIMA 30.0f   /* limite da queda, blocos/s */
#define VIDA_JOGADOR     20
#define DANO_CONTATO      2     /* vida perdida a cada contato com um inimigo */
#define INVULNERAVEL_TEMPO 1.0f /* s sem perder vida depois de um contato */

/* itens soltos */
#define MAX_ITENS     128
#define LADO_ITEM     0.25f     /* o item é um cubo pequeno */
#define RAIO_COLETA   1.5f      /* distância para recolher, em blocos */
#define ATRASO_COLETA 0.5f      /* s antes de poder recolher o item solto */

/* inimigos */
#define MAX_INIMIGOS       8        /* seminário: era 5 (agora há 3 tipos) */
#define LARGURA_INIMIGO    0.6f     /* a caixa é igual à do personagem */
#define ALTURA_INIMIGO     1.8f
#define VELOCIDADE_INIMIGO 2.5f     /* blocos por segundo */
#define PARADA_INIMIGO     0.55f    /* distância mínima até o jogador */
#define VIDA_INIMIGO       6
#define DANO_ATAQUE        2        /* vida tirada por golpe do jogador */
#define RECUO_HORIZONTAL   7.0f     /* velocidade do empurrão, blocos/s */
#define RECUO_VERTICAL     4.5f
#define INTERVALO_SPAWN    3.0f     /* s entre tentativas de surgir */
#define DISTANCIA_SPAWN    6.0f     /* surgem a pelo menos isto do jogador */
#define DESAPARECEM_DE_DIA 1        /* 1: somem ao amanhecer, sem deixar item */



/* ================================================================== */
/* Declarações antecipadas                                            */
/* Funções e variáveis usadas antes do ponto do arquivo em que        */
/* são definidas. Servem também de índice do que cada parte faz.      */
/* ================================================================== */

/*
 * Texturas e transparência: o atlas, a célula de cada face, as faces
 * ocultas, a casinha de vidro e o desenho em três passadas. Tudo
 * definido na seção TEXTURAS E TRANSPARÊNCIA.
 */
/* 1. atlas: leitura do arquivo e envio à placa de vídeo */
extern GLuint atlas;                /* objeto de textura do atlas */
unsigned char *lerPPM(const char *nome, int *l, int *a);
unsigned char *converteRGBA(const unsigned char *rgb, int l, int a);
void carregaAtlas(void);
void carregaTexturasUI(void);

/* 2. célula do atlas de cada face */
int  celulaDaFace(int tipo, int face);
void coordenadasDaCelula(int celula, float *s0, float *t0, float *lado);

/* 3. passada de cada tipo e faces que um vizinho esconde */
int  passadaDoBloco(int tipo);
int  blocoOpaco(int tipo);
int  faceVisivel(int tipo, int vizinho);
int  facesVisiveis(int x, int y, int z);    /* soma de bits FACE_ */

/* 4. casinha de vidro */
void casinhaEm(int x, int z);

/* 5. desenho da cena, em três passadas (ver desenhaOpacos) */
typedef struct {
    int x, y, z;                    /* posição do bloco na matriz */
    float distancia;                /* ao olho, ao quadrado */
} BlocoTransparente;
#define MAX_TRANSPARENTES (MAX_PEDACOS * LADO_PEDACO * ALTURA_MUNDO * LADO_PEDACO)

void desenhaOpacos(void);           /* passadas 1 (opacos) e 2 (recorte) */
int  listaTransparentes(float olhoX, float olhoY, float olhoZ,
                        BlocoTransparente *lista);
void desenhaTransparentes(void);    /* passada 3 (vidro e água) */

/* 6. posição do olho da câmera */
void posicaoDoOlho(float *x, float *y, float *z);

/*
 * O cenário: a geração procedural (semente, ruído e oitavas), os
 * pedaços do mundo, cada um com a sua matriz 3D, e o desenho dos blocos.
 */
/* Um pedaço do mundo (semana 12): LADO_PEDACO x LADO_PEDACO colunas.
   A coluna x do mundo vai de px * LADO_PEDACO a px * LADO_PEDACO + 15. */
typedef struct {
    int ativo;                  /* 1 se esta entrada da tabela está em uso */
    int px, pz;                 /* índice do pedaço */
    unsigned char blocos[LADO_PEDACO][ALTURA_MUNDO][LADO_PEDACO];  /* [x][y][z] locais */
    GLuint listas;              /* 3 display lists: opacos, recorte e a  */
    int sujo;                   /* superfície da água; sujo = regravar   */
} Pedaco;

/* Display lists por pedaço. O desenho de um pedaço só muda quando ele
   (ou um vizinho) é gerado ou editado, então é gravado uma vez numa
   lista e repetido com glCallList, em vez de refazer milhares de
   glBegin/glEnd por quadro. -DUSA_LISTAS=0 volta ao desenho direto,
   bloco a bloco (para comparar o FPS na semana de desempenho). */
#ifndef USA_LISTAS
#define USA_LISTAS 1
#endif
void sujaPedacoEVizinhos(int px, int pz);   /* regravar na próxima vez */
void sujaTodosOsPedacos(void);
extern Pedaco pedacos[MAX_PEDACOS]; /* a tabela dos pedaços ativos (ver MUNDO) */
extern unsigned int semente;        /* semente do mundo (lida de argv em main) */

/* Barra de itens da Semana 10. Os nove tipos são os blocos que o botão
   direito coloca; o número de cada espaço é quantos itens daquele tipo
   foram recolhidos (contagem[], da semana 9). */
#define NUM_ITENS 10     /* seminário: eram 9; o 10º espaço é a tecla 0 */
/* seminário: tiposItens aponta para a página atual da barra (tecla B,
   ver novo/blocos.c); tiposItensAulas é a página das aulas. Um espaço
   com VAZIO fica em branco na barra e não coloca nada. */
extern const int tiposItensAulas[NUM_ITENS];
extern const int *tiposItens;
extern int itemSelecionado;

/* desenho de um bloco */
void corDaFace(int tipo, float brilho, float tom);
void desenhaBloco(int tipo, float tom, int faces);  /* cubo de lado 1 na origem */
void blocoEm(int tipo, int x, int y, int z);

/* Iluminação fixa (OpenGL 1.0) e demonstração isolada do Bloco 3. */
void inicializaIluminacao(void);
void atualizaComponentesLuz(void);
void defineLuzDoCenario(void);
void aplicaMaterial(int tipo);
void desenhaDemonstracao(void);
extern int modoDemonstracao, modoComponentesLuz, modoSombreamento;
extern float anguloDemonstracao;

/* Recursos acrescentados: texturas procedurais e shaders de agua/fogo
   (as variáveis deles são static, ficaram no mine.c). */
extern float brilhoDoCeu;          /* 0,25 noite a 1 dia */

/* Semana 11: áudio e partículas (ver ÁUDIO E PARTÍCULAS) */
#define S11_CAPACIDADE 768          /* partículas vivas ao mesmo tempo */
/* seminário: tipos e estrutura das partículas, antes no mine.c (seção
   ÁUDIO E PARTÍCULAS); os tipos novos estão em novo/efeitos.h */
#define S11_FRAGMENTO 0
#define S11_FUMACA    1
#define S11_FAISCA    2
#define S11_RESPINGO  3
#define S11_POEIRA    4

typedef struct {
    float x, y, z, vx, vy, vz, vida, total, tamanho, r, g, b, alpha;
    int tipo, vivo;
} S11Particula;
int  s11_init(void);
void s11_shutdown(void);
void s11_audio_pause(void);
void s11_update(float dt, float x, float y, float z,
                float cx, float cy, float cz,
                float dx, float dy, float dz, int blocoPes,
                int noChao, float noiteMix, float gravidade,
                float fx, float fy, float fz,
                float ax, float ay, float az);
void s11_draw_opacas(void);
int  s11_posicao_transparente(int i, float *x, float *y, float *z);
void s11_draw_transparente(int i);
void s11_break(int tipo, float x, float y, float z);
void s11_place(int tipo, float x, float y, float z);
void s11_jump(float x, float y, float z);
void s11_collect(float x, float y, float z);
void s11_hit(float x, float y, float z);
void s11_dano_jogador(int fatal);
void s11_splash(float x, float y, float z);
void s11_land(float x, float y, float z, int blocoPes);
/* billboard: geometria dos itens da semana 8, também usada pelas partículas */
void desenhaBillboard(float meiaLargura, float base, float topo,
                      int texturizado, float s0, float t0, float lado);

/* geração procedural (semana 12) */
float espalha(int x, int z, unsigned int canal);
float ruidoValor(float x, float z);
float ruidoOitavas(float x, float z);
int   alturaDoTerreno(int x, int z);
int   vegetacaoEm(int x, int z);

/* pedaços e acesso à matriz, sempre em coordenadas de MUNDO */
int  pedacoDe(int c);               /* índice do pedaço da coluna c */
int  localDe(int c);                /* posição de c dentro do pedaço, 0..15 */
Pedaco *pedacoEm(int px, int pz);   /* NULL se não está gerado */
int  dentroDoMundo(int x, int y, int z);
void colocaBloco(int tipo, int x, int y, int z);
int  blocoNoMundo(int x, int y, int z);

/* construção de cada pedaço e do mundo em volta do personagem */
void colunaEm(int x, int z);
void arvoreEm(int x, int z);
void nuvemEm(int x, int z, int largura, int fundo);
void geraPedaco(Pedaco *p, int px, int pz);
void atualizaPedacos(void);
void iniciaMundo(void);
void registraAlteracao(int x, int y, int z, int tipo);
int  topoDaColuna(int x, int z);    /* y do bloco mais alto, ou -1 */
void posicaoInicial(void);          /* põe o personagem no início, no chão */
void saltoDemonstracao(void);       /* tecla K: 4 pedaços à frente */

/*
 * A posição do personagem e a colisão dele com o mundo.
 */
/* posição do personagem; jogadorY é a altura dos PÉS (ver COLISÃO) */
extern float jogadorX, jogadorY, jogadorZ;

extern float velocidadeY;           /* velocidade vertical, blocos/s */
extern int   jogadorNoChao;         /* 1 se está apoiado em um bloco */

/* resultado de moveCaixa: eixos em que o movimento foi barrado */
#define BLOQ_X     1
#define BLOQ_Z     2
#define BLOQ_BAIXO 4                /* desceu e achou chão */
#define BLOQ_CIMA  8                /* subiu e bateu a cabeça */

int  blocoSolido(int x, int y, int z);
int  caixaLivre(float x, float y, float z, float largura, float altura);
int  posicaoLivre(float x, float y, float z);
int  moveCaixa(float *x, float *y, float *z, float largura, float altura,
               float dx, float dy, float dz);
void moveJogador(float dx, float dy, float dz);

/*
 * Orientação do olhar, lente (projeção), posição da câmera em primeira
 * e terceira pessoa e desenho do personagem.
 */
extern float yaw, pitch;            /* orientação do olhar, em graus */
extern int   modoCamera;            /* PRIMEIRA_PESSOA ou TERCEIRA_PESSOA */

extern int   larguraJanela, alturaJanela;
extern int   projecaoOrtogonal;     /* 0 perspectiva, 1 ortográfica */
extern float campoDeVisao;          /* graus */

void aplicaProjecao(void);
void redimensiona(int largura, int altura);
void direcaoDoOlhar(float *dx, float *dy, float *dz);
void desenhaJogador(void);
void posicionaCamera(void);

/*
 * Semana 9. Seleção do bloco sob a mira: percurso em grade, contorno e
 * a edição do mundo (quebrar e colocar).
 */
typedef struct {
    int   acertou;                  /* 1 se há bloco dentro do alcance */
    int   x, y, z;                  /* célula sólida atingida (quebrar) */
    int   ax, ay, az;               /* célula vazia anterior (colocar) */
    float distancia;                /* do início do raio até a célula, em blocos */
} Alvo;

extern Alvo alvo;                   /* resultado do quadro corrente */
extern int  inimigoMirado;          /* índice do inimigo sob a mira, ou -1 */

int  blocoSelecionavel(int tipo);
int  percursoEmGrade(float ox, float oy, float oz, float dx, float dy, float dz,
                     float inicio, float fim, Alvo *resultado);
void raioDaMira(float *ox, float *oy, float *oz, float *dx, float *dy, float *dz,
                float *inicio, float *fim);
void atualizaMira(void);
void desenhaContorno(void);
void quebraBloco(void);
void colocaBlocoMirado(void);
void cliqueEdicao(int botao);

/*
 * Semana 9. Itens soltos e a contagem recolhida de cada tipo.
 */
typedef struct {
    float x, y, z;                  /* y é a base do cubo */
    float vy;                       /* velocidade vertical */
    float idade;                    /* s desde que apareceu */
    int   tipo;
} Item;

extern Item itens[MAX_ITENS];
extern int  numItens;
extern int  contagem[NUM_TIPOS];    /* itens recolhidos, por tipo */

void criaItem(int tipo, float x, float y, float z);
void atualizaItens(float dt);
void desenhaItens(void);

/*
 * Semana 9. Inimigos: estrutura, atualização, desenho e combate.
 */
typedef struct {
    float x, y, z;                  /* pés, centro da caixa */
    float vy;                       /* velocidade vertical */
    float kx, kz;                   /* velocidade do recuo, decai sozinha */
    float yaw;                      /* orientação, como a da câmera */
    float fase, amplitude;          /* animação das pernas */
    float ferido;                   /* s restantes de vermelho */
    int   vida;
    int   tipo;                     /* seminário: TIPO_ZUMBI, _ARQUEIRO, */
    int   estado;                   /* _EXPLOSIVO; estado e temporizador */
    float temporizador;             /* (novo/arqueiro.c, novo/explosivo.c) */
} Inimigo;

extern Inimigo inimigos[MAX_INIMIGOS];
extern int     numInimigos;
extern int     vidaJogador;
extern float   invulnerabilidade;   /* s restantes sem levar dano */

int  raioContraCaixa(float ox, float oy, float oz, float dx, float dy, float dz,
                     const float minimo[3], const float maximo[3], float *entrada);
int  criaInimigo(float x, float y, float z);
void atualizaInimigo(Inimigo *e, float dt);
void atualizaInimigos(float dt);
void desenhaInimigo(const Inimigo *e);
void atacaInimigo(int i);
void reapareceJogador(void);

/*
 * Dia e noite: o relógio é o ângulo do sol (semana 8).
 */
extern float anguloSol;             /* graus: 0 nasce, 90 meio-dia, 270 meia-noite */
int  ehNoite(void);

/*
 * Teclado, mouse e roda, e a atualização do movimento a cada quadro.
 * As funções de callback são registradas na GLUT por main().
 */
extern int ultimoTempo;             /* tempo da atualização anterior, em ms */

/* animação de caminhada, atualizada em atualiza() e usada pelo desenho
   do personagem */
extern float faseCaminhada;         /* radianos; avança com a distância */
extern float amplitudeCaminhada;    /* 0 parado, 1 andando */

/* teclado */
void teclado(unsigned char tecla, int x, int y);
void tecladoSolto(unsigned char tecla, int x, int y);
void especial(int tecla, int x, int y);
void especialSolto(int tecla, int x, int y);

/* mouse */
void movimentoMouse(int x, int y);
void capturaCursor(void);
void liberaCursor(void);
void alternaCaptura(void);
void cliqueMouse(int botao, int estado, int x, int y);
void entradaJanela(int estado);
void mudaZoom(int direcao);
void rodaMouse(int roda, int direcao, int x, int y);

/* atualização */
void atualiza(void);

/* Interface e estados do jogo. */
typedef enum {
    ESTADO_MENU_PRINCIPAL,
    ESTADO_JOGANDO,
    ESTADO_PAUSADO,
    ESTADO_INSTRUCOES,
    ESTADO_MORTO,                   /* seminário: tela de morte */
    ESTADO_VITORIA                  /* seminário: tela de vitória */
} EstadoJogo;

extern EstadoJogo estadoJogo;
extern int botaoSelecionado;

void iniciaInterface(void);
void terminaInterface(void);
void abreMenu(void);
void fechaMenu(void);
void alternaMenu(void);
void desenhaInterface(void);
void movimentoInterface(int x, int y);

/*
 * Mira no centro da tela e informações provisórias no título da janela
 * (a interface completa fica para a semana 10).
 */
extern int tituloSujo;              /* 1: refazer o título no próximo quadro */

void desenhaMira(void);
void atualizaTitulo(int fps);
const char *nomeDoTipo(int tipo);


/* seminário: os módulos novos (pasta novo/). O novo/blocos.h já entrou
   lá em cima, junto com os tipos de bloco. */
#include "novo/bioma.h"
#include "novo/objetivo.h"
#include "novo/lava.h"
#include "novo/tochas.h"
#include "novo/vida.h"
#include "novo/telas.h"
#include "novo/ferramentas.h"
#include "novo/inimigos.h"
#include "novo/chefe.h"
#include "novo/tnt.h"
#include "novo/efeitos.h"

/* seminário: funções do mine.c que eram static e passaram a ser usadas
   pelos módulos novos */
void   facesDoBloco(int tipo, float tom, int faces,
                    float ox, float oy, float oz);  /* novo/lava.c */
GLuint criaPrograma(const char *vert, const char *frag);   /* idem */
#if USA_LISTAS
void   gravaListas(Pedaco *p);                      /* idem */
#endif
void   escreve(void *fonte, float x, float y, const char *texto);  /* telas */
void   retangulo(float x0, float y0, float x1, float y1);
void   desenhaTextoCentralizado(void *fonte, float x, float y, const char *texto);
void   desenhaBotao(int indice, const char *texto);
void   caixa(int tipo, float x, float y, float z,           /* inimigos */
             float largura, float altura, float profundidade);
void   membro(float x, float y, float angulo, float largura,
              int tipoCima, int tipoBaixo, float alturaBaixo);
void   tocar(const char *arq);                              /* efeitos */
void   emitir(int tipo, float x, float y, float z, int n,
              float r, float g, float b);

#endif /* JOGO_H */
