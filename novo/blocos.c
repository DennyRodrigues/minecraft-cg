/*
 * novo/blocos.c: o "cadastro" dos blocos novos do seminário.
 *
 * Num jogo de blocos, cada tipo precisa responder às mesmas perguntas:
 * que textura tem cada face? É opaco, recortado ou semitransparente? Dá
 * para atravessar? Que nome aparece na tela? Que som faz ao quebrar? De
 * que cor são os fragmentos? No mine.c, cada pergunta é uma função com
 * um switch pelos tipos das aulas (celulaDaFace, passadaDoBloco,
 * nomeDoTipo, materialSom, corBloco...). Para não espalhar os tipos novos
 * por todos esses switch, cada um deles ganhou, no caso "default", uma
 * chamada para a função correspondente daqui. Assim:
 *
 *   - o mine.c continua respondendo do mesmo jeito para os tipos antigos;
 *   - tudo o que um tipo novo é fica reunido neste arquivo, numa tabela.
 *
 * Usa do mine.c: atlas (a textura), coordenadasDaCelula, tiposItensAulas,
 * tiposItens e tituloSujo.
 */

#include "../jogo.h"

/* ------------------------------------------------------------------ */
/* A tabela dos tipos novos. Uma linha por tipo, indexada por         */
/* (tipo - ARENITO). As colunas:                                      */
/*   topo, lado, base  célula do atlas de cada face; os planos        */
/*                     cruzados usam só "lado"                        */
/*   passada           PASSADA_OPACA, _RECORTE ou _TRANSLUCIDA (as    */
/*                     três passadas de desenho da aula de texturas)  */
/*   plano             1 se é desenhado como dois planos cruzados     */
/*                     (planta, tocha) em vez de cubo                 */
/*   atravessa         1 se o personagem passa por dentro (não é      */
/*                     sólido para a colisão)                         */
/*   nome              o que aparece no título; ASCII puro, porque a  */
/*                     barra de título da janela não usa UTF-8        */
/*   som               material do som de passo, quebrar e colocar:   */
/*                     escolhe entre os arquivos de sons/ que já      */
/*                     existem (pedra, madeira, areia, neve, vidro e  */
/*                     grama)                                         */
/*   r, g, b           cor dos fragmentos e da poeira (semana 11)     */
/* ------------------------------------------------------------------ */

typedef struct {
    int topo, lado, base;
    int passada;
    int plano;
    int atravessa;
    const char *nome;
    const char *som;
    float r, g, b;
} TipoNovo;

static const TipoNovo tabela[] = {
    /* ARENITO */
    { CEL_ARENITO_TOPO, CEL_ARENITO_LADO, CEL_ARENITO_TOPO,
      PASSADA_OPACA, 0, 0, "Arenito", "pedra", .84f, .74f, .50f },
    /* CACTO */
    { CEL_CACTO_TOPO, CEL_CACTO_LADO, CEL_CACTO_TOPO,
      PASSADA_OPACA, 0, 0, "Cacto", "grama", .25f, .50f, .20f },
    /* LAVA: passada própria, desenhada com shader (novo/lava.c) */
    { CEL_LAVA, CEL_LAVA, CEL_LAVA,
      PASSADA_LAVA, 0, 1, "Lava", "pedra", .95f, .40f, .08f },
    /* MINERIO_OURO */
    { CEL_OURO, CEL_OURO, CEL_OURO,
      PASSADA_OPACA, 0, 0, "Ouro", "pedra", .95f, .80f, .25f },
    /* ALTAR */
    { CEL_ALTAR_TOPO, CEL_ALTAR_LADO, CEL_ALTAR_LADO,
      PASSADA_OPACA, 0, 0, "Altar", "pedra", .32f, .28f, .36f },
    /* GELO: o único semitransparente novo */
    { CEL_GELO, CEL_GELO, CEL_GELO,
      PASSADA_TRANSLUCIDA, 0, 0, "Gelo", "vidro", .70f, .85f, .97f },
    /* TOCHA: planos cruzados, como as plantas */
    { CEL_TOCHA, CEL_TOCHA, CEL_TOCHA,
      PASSADA_RECORTE, 1, 1, "Tocha", "madeira", .55f, .38f, .20f },
    /* ARBUSTO_SECO */
    { CEL_ARBUSTO, CEL_ARBUSTO, CEL_ARBUSTO,
      PASSADA_RECORTE, 1, 1, "Arbusto seco", "grama", .55f, .40f, .22f },
    /* FLOR_VERMELHA */
    { CEL_FLOR_VERMELHA, CEL_FLOR_VERMELHA, CEL_FLOR_VERMELHA,
      PASSADA_RECORTE, 1, 1, "Flor vermelha", "grama", .80f, .15f, .15f },
    /* COGUMELO */
    { CEL_COGUMELO, CEL_COGUMELO, CEL_COGUMELO,
      PASSADA_RECORTE, 1, 1, "Cogumelo", "grama", .78f, .18f, .14f },
    /* PICARETA e ESPADA: não são blocos; a tabela só dá a célula do
       ícone e o nome (novo/ferramentas.c) */
    { CEL_PICARETA, CEL_PICARETA, CEL_PICARETA,
      PASSADA_RECORTE, 0, 1, "Picareta", "pedra", .70f, .72f, .76f },
    { CEL_ESPADA, CEL_ESPADA, CEL_ESPADA,
      PASSADA_RECORTE, 0, 1, "Espada", "pedra", .80f, .82f, .86f },
    /* BASALTO e CABECA: as peças da invocação (novo/chefe.c) */
    { CEL_BASALTO_TOPO, CEL_BASALTO_LADO, CEL_BASALTO_TOPO,
      PASSADA_OPACA, 0, 0, "Basalto", "pedra", .22f, .21f, .25f },
    { CEL_CABECA_TOPO, CEL_CABECA_FRENTE, CEL_CABECA_TOPO,
      PASSADA_OPACA, 0, 0, "Cabeca de pedra", "pedra", .45f, .42f, .38f },
    /* ARCO: a terceira arma, como a picareta e a espada (só na mão) */
    { CEL_ARCO, CEL_ARCO, CEL_ARCO,
      PASSADA_RECORTE, 0, 1, "Arco", "madeira", .55f, .36f, .18f },
    /* TNT: cubo comum no mundo; aceso, vira objeto à parte (tnt.c) */
    { CEL_TNT_TOPO, CEL_TNT_LADO, CEL_TNT_TOPO,
      PASSADA_OPACA, 0, 0, "TNT", "areia", .80f, .20f, .15f },
};

#define NUM_NOVOS ((int)(sizeof tabela / sizeof tabela[0]))

/* A linha da tabela do tipo, ou NULL se ele não é um tipo novo */
static const TipoNovo *novo(int tipo)
{
    int i = tipo - ARENITO;
    return (i >= 0 && i < NUM_NOVOS) ? &tabela[i] : NULL;
}

/* ------------------------------------------------------------------ */
/* As consultas. Cada uma responde para os tipos novos e devolve um   */
/* valor "não sei" (SEM_TEXTURA, -1, NULL ou 0) para os outros, que   */
/* o mine.c continua tratando como antes.                             */
/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/* O altar é o único bloco cuja textura depende do estado do jogo:    */
/* ela mostra quantos ouros já foram entregues (ouroNoAltar, em       */
/* objetivo.c). O lado tem 5 encaixes, e k deles ficam cheios de ouro */
/* com k entregues (células 30 a 34; a 18 é a dos encaixes vazios). O */
/* topo tem um losango: vazio sem ouro (17), de ouro com 1 a 4 (35) e */
/* com moldura e raios dourados quando o objetivo é cumprido (36).    */
/*                                                                    */
/* Não basta mudar a resposta desta função: o desenho dos pedaços é   */
/* gravado em display lists (aula de otimização), com as coordenadas  */
/* de textura de cada face já calculadas. Por isso usaAltar, depois   */
/* de uma entrega, manda regravar os pedaços (sujaTodosOsPedacos);    */
/* na regravação, gravaListas pergunta de novo a célula de cada face  */
/* e pega a textura nova. Com USA_LISTAS 0 o mundo é desenhado do     */
/* zero a cada quadro, e a troca aparece sem precisar de nada.        */
/* ------------------------------------------------------------------ */

static int celulaDoAltar(int face)
{
    int ouro = ouroNoAltar();

    if (face == FACE_TOPO) {
        if (ouro >= OURO_NECESSARIO) return CEL_ALTAR_TOPO_COMPLETO;
        return ouro > 0 ? CEL_ALTAR_TOPO_OURO : CEL_ALTAR_TOPO;
    }
    if (face == FACE_BASE || ouro == 0) return CEL_ALTAR_LADO;
    return CEL_ALTAR_LADO_1 + (ouro - 1);   /* 1 a 5 ouros: células 30 a 34 */
}

int celulaDaFaceNova(int tipo, int face)
{
    const TipoNovo *t = novo(tipo);

    if (t == NULL) return SEM_TEXTURA;
    if (tipo == ALTAR) return celulaDoAltar(face);
    if (face == FACE_TOPO) return t->topo;
    if (face == FACE_BASE) return t->base;
    return t->lado;
}

int passadaDoBlocoNovo(int tipo)
{
    const TipoNovo *t = novo(tipo);
    return t ? t->passada : -1;
}

/* A flor das aulas (PLANTA) também é plano cruzado: incluí-la aqui deixa
   o mine.c perguntar uma coisa só ("é plano cruzado?") em vez de
   "é PLANTA ou é um dos tipos novos que também são planta?". */
int ehPlanoCruzado(int tipo)
{
    const TipoNovo *t = novo(tipo);
    return tipo == PLANTA || (t != NULL && t->plano);
}

int celulaDoPlano(int tipo)
{
    const TipoNovo *t = novo(tipo);
    return t ? t->lado : CEL_FLOR;          /* PLANTA: a flor amarela */
}

/* Antes, a regra de colisão era "VAZIO, AGUA e PLANTA deixam passar"
   (blocoSolido, no mine.c). Agora é ela mais os tipos novos marcados
   como atravessáveis na tabela. */
int blocoAtravessavel(int tipo)
{
    const TipoNovo *t = novo(tipo);

    if (tipo == VAZIO || tipo == AGUA || tipo == PLANTA) return 1;
    return t != NULL && t->atravessa;
}

/* Líquidos: o raio da mira passa por eles (não dá para "quebrar" água)
   e eles não servem de chão para os inimigos surgirem. */
int ehLiquido(int tipo)
{
    return tipo == AGUA || tipo == LAVA;
}

int ehFerramenta(int tipo)
{
    return tipo == PICARETA || tipo == ESPADA || tipo == ARCO;
}

const char *nomeDoTipoNovo(int tipo)
{
    const TipoNovo *t = novo(tipo);
    if (tipo == VAZIO) return "Nada";       /* espaço vazio da barra */
    return t ? t->nome : NULL;
}

const char *materialSomNovo(int tipo)
{
    const TipoNovo *t = novo(tipo);
    return t ? t->som : NULL;
}

int corBlocoNova(int tipo, float *r, float *g, float *b)
{
    const TipoNovo *t = novo(tipo);

    if (t == NULL) return 0;
    *r = t->r;  *g = t->g;  *b = t->b;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Material (aula de iluminação). Com GL_COLOR_MATERIAL, a cor difusa */
/* vem da textura; o que muda de um material para outro é o reflexo   */
/* especular: a cor do brilho e o expoente (GL_SHININESS), que diz    */
/* quão concentrado ele é. Expoente alto = ponto de brilho pequeno e  */
/* intenso, como numa superfície polida.                              */
/*   gelo  brilho branco-azulado forte e concentrado, como o vidro    */
/*   ouro  brilho amarelado: metais refletem na cor do próprio metal  */
/* ------------------------------------------------------------------ */

int materialNovo(int tipo, float especular[3], float *brilho)
{
    if (tipo == GELO) {
        especular[0] = 0.70f; especular[1] = 0.80f; especular[2] = 0.90f;
        *brilho = 80.0f;
        return 1;
    }
    if (tipo == MINERIO_OURO) {
        especular[0] = 0.90f; especular[1] = 0.75f; especular[2] = 0.30f;
        *brilho = 40.0f;
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Ícone de planta ou tocha na barra de itens. O cubo girado que os   */
/* outros blocos usam (desenhaIconeBloco3D) não serve: a planta não é */
/* um cubo. Desenha-se um quadrado com a célula do atlas, de frente   */
/* para a tela. Não há iluminação na interface, e o magenta do atlas  */
/* já virou alfa 0: o teste de alfa descarta esses texels, e sobra o  */
/* recorte da planta.                                                 */
/* glPushAttrib/glPopAttrib guardam e devolvem os estados ligados e a */
/* cor corrente, para a barra continuar exatamente como estava.       */
/* ------------------------------------------------------------------ */

void desenhaIconePlano(int tipo, float x, float y, float lado)
{
    float s0, t0, l;
    float m = lado * 0.12f;                 /* margem dentro do espaço */

    coordenadasDaCelula(celulaDoPlano(tipo), &s0, &t0, &l);

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, atlas);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);
    glColor3f(1.0f, 1.0f, 1.0f);

    /* t0 é o ALTO da célula (a primeira linha do arquivo); na tela, y
       cresce para cima, então o vértice de baixo recebe t0 + l */
    glBegin(GL_QUADS);
        glTexCoord2f(s0,     t0 + l); glVertex2f(x + m,        y + m);
        glTexCoord2f(s0 + l, t0 + l); glVertex2f(x + lado - m, y + m);
        glTexCoord2f(s0 + l, t0);     glVertex2f(x + lado - m, y + lado - m);
        glTexCoord2f(s0,     t0);     glVertex2f(x + m,        y + lado - m);
    glEnd();

    glPopAttrib();
}

/* ------------------------------------------------------------------ */
/* Barra de itens em TRÊS páginas de dez espaços. A barra das aulas   */
/* tinha nove espaços (teclas 1 a 9); ganhou um décimo (tecla 0). Os  */
/* itens novos são 12 (2 ferramentas e 10 blocos) e não cabem com os  */
/* 9 blocos das aulas em duas páginas; em vez de alargar ainda mais a */
/* barra, a tecla B passa pelas páginas, em ciclo:                    */
/*                                                                    */
/*   página 1  os blocos das aulas e a flor amarela                   */
/*   página 2  picareta, espada e arco, e os blocos novos             */
/*   página 3  plantas novas, basalto, cabeça e TNT (o resto vazio)   */
/*                                                                    */
/* Como funciona: no mine.c, tiposItens deixou de ser o vetor e virou */
/* um PONTEIRO para o vetor da página atual. Todo código que lê       */
/* tiposItens[i] continua igual: em C, ponteiro[i] e vetor[i] são a   */
/* mesma conta. Trocar de página é só apontar para outro vetor.       */
/* Um espaço VAZIO não desenha ícone e não coloca nada.               */
/* ------------------------------------------------------------------ */

static const int paginaNova[NUM_ITENS] = {
    PICARETA, ESPADA, ARCO,                 /* as três armas, juntas */
    ARENITO, CACTO, LAVA, MINERIO_OURO, ALTAR, GELO, TOCHA
};

static const int paginaPlantas[NUM_ITENS] = {
    ARBUSTO_SECO, FLOR_VERMELHA, COGUMELO, BASALTO, CABECA, TNT,
    VAZIO, VAZIO, VAZIO, VAZIO
};

static const int *const paginas[NUM_PAGINAS] = {
    tiposItensAulas, paginaNova, paginaPlantas
};

int paginaBarra = 0;

/* ------------------------------------------------------------------ */
/* Itens iniciais: o jogo começa com ITENS_INICIAIS (5, blocos.h) de  */
/* cada bloco novo (páginas 2 e 3), para dar para experimentar todos  */
/* logo no início, sem precisar achar o deserto. Isso inclui o        */
/* minério de ouro: os 5 iniciais já bastam para o objetivo (5 no     */
/* altar), o que deixa a demonstração curta; o ouro do deserto        */
/* continua lá para mostrar a mineração com a picareta. As duas       */
/* ferramentas começam com 1, já que não se gastam.                   */
/* contagem[] é o mesmo vetor da semana 9, em que atualizaItens soma  */
/* os itens recolhidos; o número aparece no canto de cada espaço da   */
/* barra. Com CONSOME_ITENS 1 (jogo.h, o padrão da versão do grupo),  */
/* colocar um bloco gasta 1 da contagem, e sem ele não dá para        */
/* colocar.                                                           */
/* Chamada uma vez, em iniciaMundo.                                   */
/* ------------------------------------------------------------------ */

void itensIniciaisNovos(void)
{
    int pagina, i;

    for (pagina = 1; pagina < NUM_PAGINAS; pagina++)
        for (i = 0; i < NUM_ITENS; i++) {
            int tipo = paginas[pagina][i];
            if (ehFerramenta(tipo)) contagem[tipo] = 1;
            else if (tipo != VAZIO) contagem[tipo] = ITENS_INICIAIS;
        }
    tituloSujo = 1;
}

void alternaPaginaBarra(void)
{
    paginaBarra = (paginaBarra + 1) % NUM_PAGINAS;
    tiposItens = paginas[paginaBarra];
    tituloSujo = 1;                         /* o título mostra o bloco */
}
