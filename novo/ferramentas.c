/*
 * novo/ferramentas.c: ferramentas e armas (picareta, espada e arco),
 * quebra com tempo e o item na mão.
 *
 * Usa do mine.c: alvo e inimigoMirado (a mira da semana 9), quebraBloco,
 * blocoNoMundo, desenhaBloco, coordenadasDaCelula, tiposItens,
 * itemSelecionado, a animação de caminhada e as medidas da janela.
 */

#include "../jogo.h"

static void atualizaArco(float dt);         /* mais abaixo, na parte do arco */

int itemNaMao(void)
{
    return tiposItens[itemSelecionado];
}

/* ================================================================== */
/* QUEBRA COM TEMPO                                                   */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* Nas aulas, um clique quebrava o bloco na hora. Para uma picareta   */
/* "quebrar mais rápido", quebrar precisa levar tempo. Agora:         */
/*                                                                    */
/*   - o clique esquerdo num bloco só COMEÇA a quebra;                */
/*   - enquanto o botão segue pressionado e a mira continua no MESMO  */
/*     bloco, o progresso cresce de dt / tempoDeQuebra a cada quadro  */
/*     (vai de 0 a 1, como uma barra de carregamento);                */
/*   - em 1, o bloco quebra (quebraBloco, a mesma função das aulas:   */
/*     item, som e fragmentos continuam iguais);                      */
/*   - soltar o botão ou mirar outro bloco zera o progresso.          */
/*                                                                    */
/* Segurar o botão e varrer a mira quebra um bloco depois do outro,   */
/* com um intervalo curto entre eles.                                 */
/*                                                                    */
/* O botão pressionado é um ESTADO, como as teclas WASD (semana 5): o */
/* GLUT avisa quando ele desce e quando sobe, e guardamos um 0 ou 1.  */
/* ------------------------------------------------------------------ */

static int   botaoPreso = 0;
static int   quebraX, quebraY, quebraZ;     /* o bloco em quebra */
static float progresso = 0.0f;              /* 0..1 */
static float espera = 0.0f;                 /* s até começar o próximo */
static float golpe = 0.0f;                  /* s restantes do balanço */

/* ------------------------------------------------------------------ */
/* Tempo para quebrar cada tipo, em segundos, com a mão vazia (ou     */
/* qualquer item que não seja a picareta). -1: não quebra.            */
/*                                                                    */
/*   tipo                  à mão     com picareta                     */
/*   plantas, tocha        0,05      0,05   (quase na hora)           */
/*   folha, neve           0,3       0,3                              */
/*   terra, areia, cacto   0,5       0,5                              */
/*   vidro, gelo           0,5       0,1                              */
/*   tronco                1,5       1,5                              */
/*   arenito               1,8       0,36                             */
/*   pedra                 2,5       0,5                              */
/*   minério de ouro       não       0,8    (só com picareta)         */
/*   altar                 não       não    (protege o objetivo)      */
/*                                                                    */
/* A picareta divide o tempo da pedra, do arenito, do vidro e do gelo */
/* por FATOR_PICARETA. Nos outros materiais ela não ajuda.            */
/* ------------------------------------------------------------------ */

static int ehRocha(int tipo)
{
    return tipo == PEDRA || tipo == ARENITO || tipo == MINERIO_OURO ||
           tipo == VIDRO || tipo == GELO || tipo == BASALTO || tipo == CABECA;
}

static float tempoDeQuebra(int tipo, int ferramenta)
{
    float t;

    if (ehPlanoCruzado(tipo)) return 0.05f;
    switch (tipo) {
        case FOLHA: case NEVE:                     t = 0.3f; break;
        case TERRA: case AREIA: case CACTO:        t = 0.5f; break;
        case GRAMA:                                t = 0.6f; break;
        case VIDRO: case GELO: case NUVEM:         t = 0.5f; break;
        case TRONCO:                               t = 1.5f; break;
        case ARENITO:                              t = 1.8f; break;
        case PEDRA: case BASALTO:                  t = 2.5f; break;
        case CABECA:                               t = 1.5f; break;
        case MINERIO_OURO:                         t = 4.0f; break;
        case ALTAR: case VAZIO: case AGUA: case LAVA: return -1.0f;
        default:                                   t = 1.0f;
    }
    if (tipo == MINERIO_OURO && ferramenta != PICARETA) return -1.0f;
    if (ferramenta == PICARETA && ehRocha(tipo)) t /= FATOR_PICARETA;
    return t;
}

void comecaQuebra(void)
{
    if (blocoNoMundo(alvo.x, alvo.y, alvo.z) == TNT) {  /* TNT não quebra: */
        acendeTNT(alvo.x, alvo.y, alvo.z, 0);           /* acende (tnt.c) */
        iniciaGolpe();
        return;
    }
    botaoPreso = 1;
    progresso = 0.0f;
    espera = 0.0f;
    quebraX = alvo.x;  quebraY = alvo.y;  quebraZ = alvo.z;
    iniciaGolpe();
}

void soltaBotaoEsquerdo(void)
{
    botaoPreso = 0;
    progresso = 0.0f;
}

void atualizaQuebra(float dt)
{
    int tipo;
    float t;

    if (golpe > 0.0f) golpe -= dt;
    atualizaArco(dt);                       /* a tensão da corda */
    if (espera > 0.0f) { espera -= dt; return; }
    if (!botaoPreso || !alvo.acertou || inimigoMirado >= 0) {
        progresso = 0.0f;
        return;
    }

    /* mirou outro bloco: recomeça do zero, no novo */
    if (alvo.x != quebraX || alvo.y != quebraY || alvo.z != quebraZ) {
        quebraX = alvo.x;  quebraY = alvo.y;  quebraZ = alvo.z;
        progresso = 0.0f;
    }

    tipo = blocoNoMundo(quebraX, quebraY, quebraZ);
    t = tempoDeQuebra(tipo, itemNaMao());
    if (t < 0.0f) {
        if (tipo == MINERIO_OURO && progresso == 0.0f) {
            mostraAviso("Só a picareta quebra o ouro");
            progresso = -1.0f;              /* marca: o aviso já foi dado */
        } else if (tipo == ALTAR && progresso == 0.0f) {
            mostraAviso("O altar não pode ser quebrado");
            progresso = -1.0f;
        }
        return;
    }
    if (progresso < 0.0f) progresso = 0.0f;

    progresso += dt / t;
    if (golpe <= 0.0f) iniciaGolpe();       /* o braço bate enquanto quebra */
    if (progresso >= 1.0f) {
        quebraBloco();                      /* o mesmo das aulas */
        progresso = 0.0f;
        espera = 0.15f;
    }
}

/* ------------------------------------------------------------------ */
/* Rachaduras: o cubo do bloco mirado é desenhado de novo, um pouco   */
/* maior (como o contorno, FOLGA_CONTORNO), com uma das três células  */
/* de rachadura do atlas: progresso 0 a 1/3, a primeira; 1/3 a 2/3, a */
/* segunda; depois, a terceira. A célula tem fundo magenta (alfa 0):  */
/* o teste de alfa descarta o fundo e só as linhas escuras aparecem   */
/* por cima da textura do bloco. Sem iluminação: as rachaduras são    */
/* pretas de dia e de noite.                                          */
/* ------------------------------------------------------------------ */

static const float cantosDaFace[6][4][3] = {
    { {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1} },     /* frente */
    { {1,0,0}, {0,0,0}, {0,1,0}, {1,1,0} },     /* trás */
    { {1,0,1}, {1,0,0}, {1,1,0}, {1,1,1} },     /* direita */
    { {0,0,0}, {0,0,1}, {0,1,1}, {0,1,0} },     /* esquerda */
    { {0,1,1}, {1,1,1}, {1,1,0}, {0,1,0} },     /* topo */
    { {0,0,0}, {1,0,0}, {1,0,1}, {0,0,1} },     /* base */
};

void desenhaRachadura(void)
{
    float s0, t0, l, f = FOLGA_CONTORNO * 2.0f;
    int estagio, face, v;

    if (progresso <= 0.0f || !alvo.acertou || inimigoMirado >= 0) return;
    estagio = (int)(progresso * 3.0f);
    if (estagio > 2) estagio = 2;
    coordenadasDaCelula(CEL_RACHADURA_1 + estagio, &s0, &t0, &l);

    {
        /* a coordenada de textura de cada canto, na ordem da tabela */
        const float s[4] = { s0, s0 + l, s0 + l, s0 };
        const float t[4] = { t0 + l, t0 + l, t0, t0 };

        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, atlas);
        glEnable(GL_ALPHA_TEST);
        glAlphaFunc(GL_GREATER, 0.5f);
        glColor3f(1.0f, 1.0f, 1.0f);

        glPushMatrix();
        glTranslatef(quebraX - f, quebraY - f, quebraZ - f);
        glScalef(1.0f + 2.0f * f, 1.0f + 2.0f * f, 1.0f + 2.0f * f);
        glBegin(GL_QUADS);
        for (face = 0; face < 6; face++)
            for (v = 0; v < 4; v++) {
                glTexCoord2f(s[v], t[v]);
                glVertex3fv(cantosDaFace[face][v]);
            }
        glEnd();
        glPopMatrix();
        glPopAttrib();
    }
}

/* ================================================================== */
/* ESPADA E GOLPE                                                     */
/* ================================================================== */

int danoDoAtaque(void)
{
    return itemNaMao() == ESPADA ? DANO_ATAQUE * FATOR_ESPADA : DANO_ATAQUE;
}

void iniciaGolpe(void)
{
    golpe = DURACAO_GOLPE;
}

/* O golpe é meia volta de um seno: o braço sobe de 0 a 70 graus e volta
   a 0, mais rápido nas pontas e devagar no alto, como um movimento de
   verdade (a velocidade é a derivada: cosseno, zero no alto). */
static float anguloSoGolpe(void)
{
    float fase;

    if (golpe <= 0.0f) return 0.0f;
    fase = 1.0f - golpe / DURACAO_GOLPE;    /* 0..1 */
    return 70.0f * sinf(fase * PI);
}

/* ================================================================== */
/* ARCO                                                               */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* Com o arco na mão, o botão direito não coloca bloco: SEGURAR puxa  */
/* a corda, e SOLTAR atira. Como o botão esquerdo na quebra, o botão  */
/* preso é um estado (0 ou 1), e a tensão cresce com o tempo:         */
/*                                                                    */
/*      tensao = min(1, tempo segurando / TEMPO_TENSAO)               */
/*                                                                    */
/* A tensão decide a rapidez e o dano da flecha:                      */
/*                                                                    */
/*      rapidez = 10 + 22 · tensao   blocos/s   (10 a 32)             */
/*      dano    = 1 + 5 · tensao, arredondado   (1 a 6; a espada: 4)  */
/*                                                                    */
/* Abaixo de TENSAO_MINIMA, soltar não atira (foi só um clique).      */
/*                                                                    */
/* A flecha sai dos olhos, na direção do olhar (direcaoDoOlhar, a     */
/* mesma da câmera e da mira), e daí em diante é um projétil como as  */
/* do arqueiro (novo/arqueiro.c): a gravidade puxa, e ela cai em      */
/* parábola. Bem puxada, a 32 blocos/s, cai pouco; fraca, cai logo.   */
/* Para acertar longe, é preciso mirar um pouco acima do alvo, como   */
/* com um arco de verdade.                                            */
/* ------------------------------------------------------------------ */

static int   puxando = 0;
static float tempoPuxando = 0.0f;

float tensaoDoArco(void)
{
    if (!puxando) return 0.0f;
    return fminf(1.0f, tempoPuxando / TEMPO_TENSAO);
}

void comecaPuxarArco(void)
{
    puxando = 1;
    tempoPuxando = 0.0f;
    somPuxarArco();                         /* o rangido da corda */
}

void soltaBotaoDireito(void)
{
    float t = tensaoDoArco();
    float dx, dy, dz, rapidez;

    if (!puxando) return;
    puxando = 0;
    if (itemNaMao() != ARCO || t < TENSAO_MINIMA) return;

    direcaoDoOlhar(&dx, &dy, &dz);
    rapidez = 10.0f + 22.0f * t;
    soltaFlechaDoJogador(jogadorX + dx * 0.4f, jogadorY + ALTURA_OLHOS + dy * 0.4f,
                         jogadorZ + dz * 0.4f,
                         dx * rapidez, dy * rapidez, dz * rapidez,
                         (int)lroundf(1.0f + 5.0f * t));
}

static void atualizaArco(float dt)
{
    if (!puxando) return;
    if (itemNaMao() != ARCO) { puxando = 0; return; }  /* trocou de item */
    tempoPuxando += dt;
}

/* Terceira pessoa: com a corda puxada, o braço direito fica erguido à
   frente (80 graus), mirando; fora isso, o golpe. */
float anguloGolpe(void)
{
    if (puxando) return 80.0f;
    return anguloSoGolpe();
}

/* ================================================================== */
/* O ITEM NA MÃO                                                      */
/* ================================================================== */

/* ------------------------------------------------------------------ */
/* Um item "plano" (ferramenta, planta, tocha): a célula do atlas num */
/* quadrado de lado 1, no plano z = 0, do canto (0, 0) ao (1, 1), com */
/* as duas faces visíveis (sem descarte de faces). O canto de baixo à */
/* esquerda da imagem fica na origem: nas ferramentas, é a ponta do   */
/* cabo, que é por onde a mão segura.                                 */
/* ------------------------------------------------------------------ */

static void quadradoDoItem(int tipo)
{
    float s0, t0, l;

    coordenadasDaCelula(celulaDoPlano(tipo), &s0, &t0, &l);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, atlas);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);
    glColor3f(1.0f, 1.0f, 1.0f);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_QUADS);
        glTexCoord2f(s0,     t0 + l); glVertex3f(0.0f, 0.0f, 0.0f);
        glTexCoord2f(s0 + l, t0 + l); glVertex3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(s0 + l, t0);     glVertex3f(1.0f, 1.0f, 0.0f);
        glTexCoord2f(s0,     t0);     glVertex3f(0.0f, 1.0f, 0.0f);
    glEnd();
    glPopAttrib();
}

/* Desenha o item com a origem na mão: plano (ferramenta, planta,
   tocha) ou um cubinho (bloco). */
static void itemNaOrigem(int tipo, float tamanho)
{
    glPushMatrix();
    if (ehFerramenta(tipo) || ehPlanoCruzado(tipo)) {
        glScalef(tamanho, tamanho, tamanho);
        if (tipo == ARCO)                   /* segurado pela empunhadura, */
            glTranslatef(-0.31f, -0.69f, 0.0f); /* no meio da madeira (o  */
                                                /* pixel 5, 5 da célula)  */
        quadradoDoItem(tipo);
    } else {
        float c = tamanho * 0.45f;
        glTranslatef(-c / 2.0f, 0.0f, -c / 2.0f);
        glScalef(c, c, c);
        desenhaBloco(tipo, 1.0f, TODAS_FACES);
    }
    glPopMatrix();
}

/* ------------------------------------------------------------------ */
/* Terceira pessoa. desenhaJogador chama esta função logo depois de   */
/* desenhar o braço direito, com a matriz já levada ao OMBRO e girada */
/* pelo ângulo do braço. É a modelagem hierárquica da semana 9: o     */
/* item é "filho" do braço; ao balançar o braço, o item vai junto,    */
/* sem nenhuma conta a mais. A mão fica COMPRIMENTO_MEMBRO abaixo do  */
/* ombro; ali o item é posto no plano y-z do braço (de lado para o    */
/* boneco), com o cabo na mão e a ponta para a frente (-z) e para     */
/* cima.                                                              */
/* ------------------------------------------------------------------ */

void desenhaItemNaMaoDoBoneco(void)
{
    int tipo = itemNaMao();

    if (tipo == VAZIO) return;              /* espaço vazio: mão livre */
    glPushMatrix();
    glTranslatef(0.0f, -COMPRIMENTO_MEMBRO + 0.05f, 0.0f);
    if (ehFerramenta(tipo) || ehPlanoCruzado(tipo)) {
        /* 90 graus deixariam o plano exatamente no y-z do braço, e a
           câmera, que fica atrás do boneco, o veria de perfil (uma linha);
           com 60, ele fica um pouco aberto para fora e aparece */
        glRotatef(60.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(-20.0f, 0.0f, 0.0f, 1.0f);    /* cabo na mão, ponta à frente
                                                   e um pouco para cima */
        glTranslatef(-0.1f, -0.1f, 0.0f);
        itemNaOrigem(tipo, 0.75f);
    } else {
        glTranslatef(0.0f, -0.12f, -0.1f);
        itemNaOrigem(tipo, 0.45f);
    }
    glPopMatrix();
}

/* ------------------------------------------------------------------ */
/* PRIMEIRA PESSOA: O BRAÇO NO CANTO DA TELA                          */
/*                                                                    */
/* Em primeira pessoa a câmera está dentro da cabeça e o boneco não é */
/* desenhado. O braço é desenhado à parte, DEPOIS da cena, como um    */
/* objeto preso à câmera:                                             */
/*                                                                    */
/*  1. glClear(GL_DEPTH_BUFFER_BIT): apaga só a PROFUNDIDADE, não a   */
/*     cor. A imagem do mundo continua na tela, mas o teste de        */
/*     profundidade "esquece" tudo o que foi desenhado. Sem isso, o   */
/*     braço, que fica a meio bloco do olho, entraria dentro de uma   */
/*     parede encostada (a parede está mais perto do que a ponta do   */
/*     braço) e sumiria. Com a profundidade limpa, o braço sempre     */
/*     aparece por cima do mundo, mas continua usando o teste entre   */
/*     as suas próprias peças (braço e item).                         */
/*                                                                    */
/*  2. Projeção própria, com campo de visão fixo de 70 graus: o       */
/*     aproximar/afastar (+ / -) muda o campo de visão do mundo, mas  */
/*     não deve deformar o braço.                                     */
/*                                                                    */
/*  3. MODELVIEW = identidade: o sistema de coordenadas é o do olho   */
/*     (x para a direita, y para cima, olhando para -z). O braço é    */
/*     posto no canto de baixo à direita, apontando para a frente.    */
/*     As luzes já foram posicionadas neste quadro (glLightfv guarda  */
/*     a posição já transformada para o olho), então o braço recebe a */
/*     mesma luz do mundo em volta.                                   */
/*                                                                    */
/*  4. Movimento: ao andar, o braço sobe e desce com a mesma fase da  */
/*     caminhada do boneco; no golpe, gira para cima e para dentro.   */
/* ------------------------------------------------------------------ */

void desenhaMaoPrimeiraPessoa(void)
{
    int tipo = itemNaMao();
    float balanco = 0.025f * amplitudeCaminhada * sinf(faseCaminhada * 2.0f);
    float g = anguloSoGolpe();
    float t = tensaoDoArco();

    if (modoCamera != PRIMEIRA_PESSOA || modoDemonstracao) return;

    glClear(GL_DEPTH_BUFFER_BIT);                           /* 1 */

    glMatrixMode(GL_PROJECTION);                            /* 2 */
    glPushMatrix();
    glLoadIdentity();
    gluPerspective(70.0, (double)larguraJanela / (double)alturaJanela, 0.05, 10.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();                                       /* 3 */

    glPushAttrib(GL_ENABLE_BIT);
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_FOG);                      /* o braço está colado ao olho */
    glEnable(GL_CULL_FACE);

    /* arco puxado: o braço vem para o centro, à altura da mira, e
       um pouco para trás com a tensão (a corda puxa a mão) */
    glTranslatef(0.42f - 0.30f * (t > 0.0f), -0.42f + balanco + 0.16f * (t > 0.0f),
                 -0.55f + 0.10f * t);                       /* 4 */
    glRotatef(g, 1.0f, 0.0f, 0.0f);         /* golpe: para cima */
    glRotatef(g * 0.4f, 0.0f, 1.0f, 0.0f);  /* e para dentro */
    glRotatef(-8.0f, 0.0f, 1.0f, 0.0f);     /* aponta um pouco para o centro */

    /* antebraço: caixa de 0,14 x 0,14 x 0,6, da origem para a frente */
    glPushMatrix();
    glTranslatef(-0.07f, -0.07f, -0.45f);
    glScalef(0.14f, 0.14f, 0.6f);
    desenhaBloco(PELE, 1.0f, TODAS_FACES);
    glPopMatrix();

    /* o item, na ponta do antebraço (a mão) */
    if (tipo != VAZIO) {
        glPushMatrix();
        glTranslatef(0.0f, 0.05f, -0.45f);
        if (tipo == ARCO && t > 0.0f) {
            /* mirando: o arco de pé, de frente, e a flecha encaixada ao
               longo do olhar (as mesmas peças das flechas do mundo) */
            glRotatef(45.0f, 0.0f, 0.0f, 1.0f);
            itemNaOrigem(tipo, 0.42f);
            glRotatef(-45.0f, 0.0f, 0.0f, 1.0f);
            glRotatef(10.0f, 0.0f, 1.0f, 0.0f);    /* a ponta um pouco para o
                                                       centro: aparece de lado */
            caixa(COR_PONTA,  -0.02f,  -0.02f,  -0.44f, 0.04f, 0.04f, 0.06f);
            caixa(COR_FLECHA, -0.012f, -0.012f, -0.38f, 0.024f, 0.024f, 0.46f);
        } else if (ehFerramenta(tipo) || ehPlanoCruzado(tipo)) {
            glRotatef(-25.0f, 0.0f, 1.0f, 0.0f);   /* quase de frente para a câmera */
            glTranslatef(-0.06f, -0.05f, 0.0f);
            itemNaOrigem(tipo, 0.42f);
        } else {
            glTranslatef(0.0f, 0.0f, 0.02f);
            glRotatef(25.0f, 0.0f, 1.0f, 0.0f);
            itemNaOrigem(tipo, 0.42f);
        }
        glPopMatrix();
    }

    glPopAttrib();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

/* ------------------------------------------------------------------ */
/* HUD: com a corda puxada, uma barrinha logo abaixo da mira mostra a */
/* tensão; cheia, fica dourada (tiro mais forte).                     */
/* ------------------------------------------------------------------ */

void desenhaTensaoDoArco(void)
{
    float t = tensaoDoArco();
    float cx = larguraJanela / 2.0f, cy = alturaJanela / 2.0f - 22.0f;

    if (t <= 0.0f) return;
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.1f, 0.1f, 0.1f);
    retangulo(cx - 22.0f, cy - 3.0f, cx + 22.0f, cy + 3.0f);
    if (t >= 1.0f) glColor3f(1.0f, 0.85f, 0.25f);
    else           glColor3f(0.9f, 0.9f, 0.9f);
    retangulo(cx - 21.0f, cy - 2.0f, cx - 21.0f + 42.0f * t, cy + 2.0f);
}
