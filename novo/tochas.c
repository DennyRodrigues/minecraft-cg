/*
 * novo/tochas.c: as tochas iluminam os arredores com luz pontual.
 *
 * Usa do mine.c: pedacos[] (para achar as tochas) e a posição do
 * personagem.
 */

#include "../jogo.h"

/* ------------------------------------------------------------------ */
/* POR QUE SÓ 4 TOCHAS ACENDEM                                        */
/*                                                                    */
/* O pipeline fixo do OpenGL (a iluminação da aula, glLight) tem um   */
/* número fixo de luzes: GL_LIGHT0 a GL_LIGHT7, oito no mínimo, e     */
/* cada uma é calculada para TODO vértice desenhado, perto ou longe.  */
/* O jogo já usa a GL_LIGHT0 (o sol ou a lâmpada, tecla O). Sobram    */
/* sete; usamos quatro, GL_LIGHT1 a GL_LIGHT4, e as damos às quatro   */
/* tochas mais próximas do personagem. As outras ficam apagadas, o    */
/* que quase não se nota: a luz de uma tocha cai depressa com a       */
/* distância (ver atenuação abaixo), então uma tocha longe do         */
/* personagem iluminaria pouco do que ele vê.                         */
/*                                                                    */
/* Achar as mais próximas: a cada INTERVALO_BUSCA ms (e não a cada    */
/* quadro: as tochas não andam, e o personagem anda pouco em 0,2 s),  */
/* percorre os blocos dos pedaços ativos a até RAIO_BUSCA_TOCHA do    */
/* personagem e guarda as 4 mais próximas num vetor ORDENADO pela     */
/* distância. Cada tocha achada entra no lugar certo, empurrando as   */
/* mais distantes uma posição para trás (a última sai), como na       */
/* ordenação por inserção. Assim não é preciso guardar todas para     */
/* ordenar depois.                                                    */
/* ------------------------------------------------------------------ */

typedef struct { float x, y, z, d2; } Tocha;

static Tocha tochas[MAX_LUZES_TOCHA];
static int   numTochas = 0;
static int   ultimaBusca = -INTERVALO_BUSCA;

static void guardaSeMaisProxima(float x, float y, float z, float d2)
{
    int i = numTochas < MAX_LUZES_TOCHA ? numTochas : MAX_LUZES_TOCHA - 1;

    if (numTochas == MAX_LUZES_TOCHA && d2 >= tochas[i].d2) return;   /* longe demais */
    while (i > 0 && tochas[i - 1].d2 > d2) {    /* abre espaço, das mais */
        tochas[i] = tochas[i - 1];              /* distantes para trás   */
        i--;
    }
    tochas[i].x = x;  tochas[i].y = y;  tochas[i].z = z;  tochas[i].d2 = d2;
    if (numTochas < MAX_LUZES_TOCHA) numTochas++;
}

static void buscaTochas(void)
{
    const float raio2 = RAIO_BUSCA_TOCHA * RAIO_BUSCA_TOCHA;
    int k, lx, y, lz;

    numTochas = 0;
    for (k = 0; k < MAX_PEDACOS; k++) {
        Pedaco *p = &pedacos[k];
        float cx, cz;

        if (!p->ativo) continue;
        /* pedaço inteiro longe demais: nem olha os blocos (o centro do
           pedaço mais meia diagonal, ~11,3 blocos, é o ponto mais
           próximo possível) */
        cx = p->px * LADO_PEDACO + LADO_PEDACO / 2.0f - jogadorX;
        cz = p->pz * LADO_PEDACO + LADO_PEDACO / 2.0f - jogadorZ;
        if (sqrtf(cx * cx + cz * cz) > RAIO_BUSCA_TOCHA + 11.4f) continue;

        for (lx = 0; lx < LADO_PEDACO; lx++)
            for (y = 0; y < ALTURA_MUNDO; y++)
                for (lz = 0; lz < LADO_PEDACO; lz++)
                    if (p->blocos[lx][y][lz] == TOCHA) {
                        /* a luz sai da chama, no alto da tocha */
                        float x = p->px * LADO_PEDACO + lx + 0.5f;
                        float z = p->pz * LADO_PEDACO + lz + 0.5f;
                        float ly = y + 0.75f;
                        float dx = x - jogadorX, dy = ly - jogadorY, dz = z - jogadorZ;
                        float d2 = dx * dx + dy * dy + dz * dz;

                        if (d2 <= raio2) guardaSeMaisProxima(x, ly, z, d2);
                    }
    }
}

/* ------------------------------------------------------------------ */
/* UMA LUZ PONTUAL                                                    */
/*                                                                    */
/* Posição com w = 1: o OpenGL entende que a luz está NUM PONTO e     */
/* calcula, para cada vértice, a direção dele até a luz (com w = 0    */
/* seria uma direção fixa, como o sol). glLightfv(GL_POSITION) passa  */
/* a posição pela matriz MODELVIEW corrente, como um vértice; por     */
/* isso é chamada depois do gluLookAt: a luz fica presa ao mundo, não */
/* à câmera.                                                          */
/*                                                                    */
/* Atenuação: a intensidade que chega a um vértice a distância d é    */
/* multiplicada por                                                   */
/*                                                                    */
/*                    1                                               */
/*        ---------------------------      c = 1, l = 0,22, q = 0,20  */
/*         c  +  l * d  +  q * d * d                                  */
/*                                                                    */
/*   d = 1 bloco   0,70        d = 3   0,29        d = 6   0,10       */
/*                                                                    */
/* O termo quadrático domina longe: a luz cai como 1/d^2, como uma    */
/* luz de verdade, e some em poucos blocos. O constante (1) impede a  */
/* divisão por zero e o brilho infinito junto da tocha.               */
/*                                                                    */
/* Cor: laranja (a luz do fogo tem pouco azul), sem componente        */
/* ambiente (senão clarearia o mundo inteiro, longe ou perto) e com   */
/* um especular fraco.                                                */
/*                                                                    */
/* Tremulação: a intensidade oscila com a soma de dois senos de       */
/* frequências que não são múltiplas uma da outra (13 e 7,3): a soma  */
/* nunca se repete de um jeito óbvio e parece uma chama irregular.    */
/* Cada tocha tem uma fase diferente (i), para não piscarem juntas.   */
/*                                                                    */
/* Limitação: a iluminação do pipeline fixo é calculada nos VÉRTICES  */
/* (Gouraud) e interpolada no meio da face. Como as faces dos blocos  */
/* têm 1 bloco de lado, o círculo de luz no chão sai "quadriculado",  */
/* com o brilho de cada quadrado vindo dos seus 4 cantos. Uma         */
/* iluminação por pixel exigiria um shader para todos os blocos.      */
/* ------------------------------------------------------------------ */

void defineLuzesDasTochas(void)
{
    const GLfloat zero[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    const GLfloat especular[] = { 0.25f, 0.18f, 0.08f, 1.0f };
    float t = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    int agora = glutGet(GLUT_ELAPSED_TIME);
    int i;

    if (agora - ultimaBusca >= INTERVALO_BUSCA) {
        buscaTochas();
        ultimaBusca = agora;
    }

    for (i = 0; i < MAX_LUZES_TOCHA; i++) {
        GLenum luz = GL_LIGHT1 + i;

        if (i < numTochas) {
            float chama = 0.85f + 0.08f * sinf(t * 13.0f + i * 1.7f)
                                + 0.07f * sinf(t * 7.3f + i * 2.9f);
            const GLfloat difusa[] = { 1.00f * chama, 0.62f * chama, 0.28f * chama, 1.0f };
            const GLfloat posicao[] = { tochas[i].x, tochas[i].y, tochas[i].z, 1.0f };

            glLightfv(luz, GL_AMBIENT, zero);
            glLightfv(luz, GL_DIFFUSE, difusa);
            glLightfv(luz, GL_SPECULAR, especular);
            glLightf(luz, GL_CONSTANT_ATTENUATION, 1.0f);
            glLightf(luz, GL_LINEAR_ATTENUATION, 0.22f);
            glLightf(luz, GL_QUADRATIC_ATTENUATION, 0.20f);
            glLightfv(luz, GL_POSITION, posicao);
            glEnable(luz);
        } else
            glDisable(luz);
    }
}

void desligaLuzesDasTochas(void)
{
    int i;
    for (i = 0; i < MAX_LUZES_TOCHA; i++)
        glDisable(GL_LIGHT1 + i);
}
