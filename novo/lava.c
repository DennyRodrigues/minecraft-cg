/*
 * novo/lava.c: a lava, desenhada com um shader GLSL próprio.
 *
 * Usa do mine.c: criaPrograma (compila e liga os dois shaders),
 * facesDoBloco e facesVisiveis (a geometria das faces), gravaListas,
 * pedacos[], atlas e brilhoDoCeu.
 */

#include "../jogo.h"

static GLuint programaLava = 0;
static GLint  tempoLavaLoc = -1, luzLavaLoc = -1;

/* ------------------------------------------------------------------ */
/* O SHADER DA LAVA                                                   */
/*                                                                    */
/* O pipeline fixo pinta cada pixel com textura x cor iluminada. Um   */
/* shader troca essa conta por um programa nosso, que roda na placa   */
/* de vídeo: o de VÉRTICE uma vez por vértice, o de FRAGMENTO uma vez */
/* por pixel coberto. Os dois conversam por variáveis "varying": o    */
/* que o de vértice escreve chega ao de fragmento interpolado entre   */
/* os vértices do quadrado (a mesma interpolação da semana 2).        */
/*                                                                    */
/* Vértice: só repassa a posição no MUNDO (gl_Vertex: as listas já    */
/* gravam os blocos em coordenadas de mundo) e a normal; e calcula a  */
/* distância ao olho, para a neblina.                                 */
/*                                                                    */
/* Fragmento, em 4 passos:                                            */
/*                                                                    */
/*  1. Coordenada da superfície. No topo do bloco, (x, z) do mundo;   */
/*     nas laterais, (x + z, y). Como vem do mundo e não da textura,  */
/*     a lava é contínua de um bloco para o outro: uma poça grande    */
/*     parece uma superfície só, sem a grade dos blocos.              */
/*                                                                    */
/*  2. Ruído de valor, a MESMA ideia do relevo da semana 12, agora    */
/*     dentro do shader: valores sorteados nos vértices inteiros de   */
/*     uma grade e interpolados com 3t^2 - 2t^3. O "sorteio" é         */
/*     fract(sin(...) * 43758,5): o seno de um número grande varia    */
/*     tão depressa que a parte fracionária parece aleatória, mas     */
/*     sempre dá o mesmo valor no mesmo ponto (é uma função, como o   */
/*     espalha do mine.c).                                            */
/*                                                                    */
/*  3. Movimento por DISTORÇÃO DO DOMÍNIO (domain warping). Em vez de */
/*     só deslizar o ruído com o tempo (o que pareceria uma imagem    */
/*     arrastada), usamos um primeiro ruído, que muda com o tempo,    */
/*     para ENTORTAR a coordenada onde lemos o segundo:               */
/*                                                                    */
/*        desvio = (ruido(q + t*0,3), ruido(q + t*0,25))              */
/*        n      = ruido(q * 1,7 + desvio * 2 - t*0,4)                */
/*                                                                    */
/*     As manchas se esticam, giram e se fundem como um líquido       */
/*     grosso. Uma terceira camada, mais fina, dá os detalhes.        */
/*                                                                    */
/*  4. Cor por FAIXAS do valor n, como um mapa de calor:              */
/*        n baixo  crosta vermelho-escura (a lava que esfriou)        */
/*        n médio  laranja                                            */
/*        n alto   amarelo (a parte mais quente)                      */
/*     com smoothstep entre as faixas. A lava tem luz própria: a cor  */
/*     NÃO é multiplicada pela iluminação da cena, só escurece um     */
/*     pouco à noite (uLuz = brilhoDoCeu). Por isso ela brilha no     */
/*     escuro. No fim entra a neblina, com a mesma conta da neblina   */
/*     linear do pipeline fixo, para a lava sumir na distância junto  */
/*     com o resto do mundo:                                          */
/*                                                                    */
/*        f = (fim - distancia) / (fim - inicio)   0 longe, 1 perto   */
/*        cor = mix(corDaNeblina, corDaLava, f)                       */
/*                                                                    */
/*     gl_Fog.* são os valores de glFog que o jogo já configurou.     */
/* ------------------------------------------------------------------ */

static const char *vertLava =
    "#version 120\n"
    "varying vec3 vMundo;\n"
    "varying vec3 vNormal;\n"
    "void main() {\n"
    "    vMundo = gl_Vertex.xyz;\n"
    "    vNormal = gl_Normal;\n"
    "    gl_FogFragCoord = length((gl_ModelViewMatrix * gl_Vertex).xyz);\n"
    "    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;\n"
    "}\n";

static const char *fragLava =
    "#version 120\n"
    "uniform float uTempo;\n"
    "uniform float uLuz;\n"
    "varying vec3 vMundo;\n"
    "varying vec3 vNormal;\n"
    "\n"
    "float sorteio(vec2 p) {\n"
    "    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);\n"
    "}\n"
    "float ruido(vec2 p) {\n"
    "    vec2 i = floor(p), f = fract(p);\n"
    "    f = f * f * (3.0 - 2.0 * f);\n"
    "    float baixo = mix(sorteio(i), sorteio(i + vec2(1.0, 0.0)), f.x);\n"
    "    float cima  = mix(sorteio(i + vec2(0.0, 1.0)), sorteio(i + vec2(1.0, 1.0)), f.x);\n"
    "    return mix(baixo, cima, f.y);\n"
    "}\n"
    "\n"
    "void main() {\n"
    "    vec2 uv = abs(vNormal.y) > 0.5 ? vMundo.xz : vec2(vMundo.x + vMundo.z, vMundo.y);\n"
    "    vec2 q = uv * 1.5;\n"
    "    vec2 desvio = vec2(ruido(q + vec2(uTempo * 0.30, 0.0)),\n"
    "                       ruido(q + vec2(5.2, uTempo * 0.25)));\n"
    "    float n = ruido(q * 1.7 + desvio * 2.0 + vec2(0.0, -uTempo * 0.4));\n"
    "    n = 0.65 * n + 0.35 * ruido(q * 4.0 + desvio * 3.0 - uTempo * 0.2);\n"
    "\n"
    "    vec3 crosta  = vec3(0.30, 0.04, 0.01);\n"
    "    vec3 laranja = vec3(1.00, 0.38, 0.04);\n"
    "    vec3 amarelo = vec3(1.00, 0.86, 0.30);\n"
    "    vec3 c = n < 0.5 ? mix(crosta, laranja, smoothstep(0.25, 0.5, n))\n"
    "                     : mix(laranja, amarelo, smoothstep(0.5, 0.8, n));\n"
    "    c *= 0.9 + 0.1 * sin(uTempo * 2.0 + vMundo.x * 0.7 + vMundo.z * 0.5);\n"
    "    c *= mix(0.8, 1.0, uLuz);\n"
    "\n"
    "    float f = clamp((gl_Fog.end - gl_FogFragCoord) * gl_Fog.scale, 0.0, 1.0);\n"
    "    gl_FragColor = vec4(mix(gl_Fog.color.rgb, c, f), 1.0);\n"
    "}\n";

void inicializaLava(void)
{
    programaLava = criaPrograma(vertLava, fragLava);
    if (programaLava) {
        tempoLavaLoc = glGetUniformLocation(programaLava, "uTempo");
        luzLavaLoc   = glGetUniformLocation(programaLava, "uLuz");
        printf("Shader da lava compilado com sucesso.\n");
    } else
        fprintf(stderr, "Aviso: shader da lava indisponivel; lava sem animacao.\n");
}

/* ------------------------------------------------------------------ */
/* Geometria: as faces de lava do pedaço que ficam à mostra (as que   */
/* encostam em outra lava ou num bloco opaco são puladas, como em     */
/* todos os blocos; ver facesVisiveis). Gravada na 4ª display list do */
/* pedaço por gravaListas, e regravada só quando o pedaço muda. As    */
/* coordenadas de textura (a célula CEL_LAVA do atlas) vão junto: o   */
/* shader não as usa, mas sem shader a lava é desenhada com elas.     */
/* ------------------------------------------------------------------ */

void geometriaLavaDoPedaco(Pedaco *p)
{
    int lx, y, lz;

    glBegin(GL_QUADS);
    for (lx = 0; lx < LADO_PEDACO; lx++)
        for (y = 0; y < ALTURA_MUNDO; y++)
            for (lz = 0; lz < LADO_PEDACO; lz++)
                if (p->blocos[lx][y][lz] == LAVA) {
                    int x = p->px * LADO_PEDACO + lx;   /* local -> mundo */
                    int z = p->pz * LADO_PEDACO + lz;
                    int faces = facesVisiveis(x, y, z);

                    if (faces)
                        facesDoBloco(LAVA, 1.0f, faces, (float)x, (float)y, (float)z);
                }
    glEnd();
}

/* ------------------------------------------------------------------ */
/* Desenho, a cada quadro, logo depois dos opacos: a lava é opaca     */
/* (escreve na profundidade, sem mistura), então não precisa entrar   */
/* na fila ordenada dos semitransparentes. A iluminação é desligada:  */
/* com o shader ela já seria ignorada; sem o shader (placa sem        */
/* OpenGL 2.0), desligá-la faz a textura da lava aparecer com o       */
/* brilho total, de dia e de noite.                                   */
/* ------------------------------------------------------------------ */

void desenhaLava(void)
{
    int k;

    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, atlas);
    glColor3f(1.0f, 1.0f, 1.0f);
    if (programaLava) {
        glUseProgram(programaLava);
        glUniform1f(tempoLavaLoc, glutGet(GLUT_ELAPSED_TIME) / 1000.0f);
        glUniform1f(luzLavaLoc, brilhoDoCeu);
    }

    for (k = 0; k < MAX_PEDACOS; k++)
        if (pedacos[k].ativo) {
#if USA_LISTAS
            if (pedacos[k].sujo) gravaListas(&pedacos[k]);
            glCallList(pedacos[k].listas + PASSADA_LAVA);
#else
            geometriaLavaDoPedaco(&pedacos[k]);
#endif
        }

    if (programaLava) glUseProgram(0);
    glEnable(GL_LIGHTING);
}
