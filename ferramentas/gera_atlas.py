#!/usr/bin/env python3
"""
Gera o atlas.ppm de 8 x 8 células (128 x 128 pixels) do seminário.

Uso, da pasta do projeto:
    python3 ferramentas/gera_atlas.py            # reescreve atlas.ppm
    python3 ferramentas/gera_atlas.py --png      # também grava atlas.png,
                                                 # para conferir as texturas

As 11 células das aulas (0 a 10) são COPIADAS do atlas.ppm atual, pixel a
pixel. O script aceita tanto o atlas antigo (4 x 4, 64 x 64 pixels) quanto
um já gerado por ele (8 x 8), então pode ser rodado de novo sem estragar
nada: as células antigas continuam iguais, e as novas são redesenhadas.

As células novas são desenhadas aqui, à mão, em código: cada uma é uma
função que recebe uma grade de 16 x 16 e pinta pixel a pixel. Para os
padrões "aleatórios" (grãos de areia, rachaduras, pintas do minério),
usa-se um gerador pseudoaleatório com semente fixa: o atlas sai idêntico
toda vez que o script roda.

Magenta (255, 0, 255) é a cor-chave: o jogo (converteRGBA, no mine.c)
troca esse pixel por transparente. É assim que as plantas, a tocha, as
ferramentas e as rachaduras têm forma recortada.

A numeração das células precisa bater com os #define CEL_ do jogo:
células 0 a 10 em jogo.h, 11 em diante em novo/blocos.h.
"""

import math
import random
import sys
import zlib
import struct

N = 8               # células por lado
T = 16              # pixels por célula
ARQUIVO = "atlas.ppm"
MAGENTA = (255, 0, 255)

# ------------------------------------------------------------------
# Leitura do atlas atual (PPM binário P6, sem comentários)
# ------------------------------------------------------------------

def le_ppm(nome):
    dados = open(nome, "rb").read()
    partes = dados.split(maxsplit=4)          # P6, largura, altura, 255, pixels
    assert partes[0] == b"P6"
    l, a, m = int(partes[1]), int(partes[2]), int(partes[3])
    assert m == 255
    pixels = partes[4]
    assert len(pixels) >= 3 * l * a
    return l, a, pixels


def celula_antiga(pixels, largura, n_antigo, i):
    """Os 16 x 16 pixels da célula i de um atlas com n_antigo células por lado."""
    col, lin = i % n_antigo, i // n_antigo
    grade = []
    for y in range(T):
        linha = []
        for x in range(T):
            px = col * T + x
            py = lin * T + y
            k = 3 * (py * largura + px)
            linha.append(tuple(pixels[k:k + 3]))
        grade.append(linha)
    return grade

# ------------------------------------------------------------------
# Ajudantes de desenho
# ------------------------------------------------------------------

def nova(cor=MAGENTA):
    return [[cor for _ in range(T)] for _ in range(T)]


def limita(v):
    return max(0, min(255, int(v)))


def varia(cor, d):
    return tuple(limita(c + d) for c in cor)


def ruido(grade, base, amplitude, semente):
    """Preenche com a cor base, cada pixel um pouco mais claro ou escuro."""
    r = random.Random(semente)
    for y in range(T):
        for x in range(T):
            grade[y][x] = varia(base, r.randint(-amplitude, amplitude))


def ponto(grade, x, y, cor):
    if 0 <= x < T and 0 <= y < T:
        grade[y][x] = cor

# ------------------------------------------------------------------
# Células novas. Cada uma devolve uma grade 16 x 16 (linha 0 = topo).
# ------------------------------------------------------------------

def arenito_lado():
    """Arenito: areia compactada em camadas horizontais."""
    g = nova()
    ruido(g, (214, 190, 128), 6, 11)
    for y in (4, 5, 11):                      # faixas mais escuras
        for x in range(T):
            g[y][x] = varia(g[y][x], -22)
    for x in range(T):                        # borda de cima mais clara
        g[0][x] = varia(g[0][x], 14)
    return g


def arenito_topo():
    g = nova()
    ruido(g, (220, 198, 138), 5, 12)
    for i in range(T):                        # moldura levemente escura
        for a, b in ((0, i), (15, i), (i, 0), (i, 15)):
            g[a][b] = varia(g[a][b], -16)
    return g


def cacto_lado():
    """Cacto: verde com nervuras verticais e espinhos claros."""
    g = nova()
    ruido(g, (64, 128, 52), 6, 13)
    for y in range(T):
        for x in (1, 5, 10, 14):              # nervuras escuras
            g[y][x] = varia(g[y][x], -30)
    r = random.Random(14)
    for _ in range(10):                       # espinhos
        x, y = r.choice((3, 7, 8, 12)), r.randrange(T)
        g[y][x] = (232, 228, 190)
    return g


def cacto_topo():
    g = nova()
    ruido(g, (82, 146, 62), 6, 15)
    for i in range(T):
        for a, b in ((0, i), (15, i), (i, 0), (i, 15)):
            g[a][b] = varia(g[a][b], -28)
    for x, y in ((7, 7), (8, 8), (7, 8), (8, 7)):
        g[y][x] = (110, 170, 80)
    return g


def lava():
    """Lava: laranja com manchas amarelas e crosta escura.
    No jogo, a superfície é animada por shader; esta célula aparece nas
    laterais e quando os shaders não estão disponíveis."""
    g = nova()
    r = random.Random(16)
    for y in range(T):
        for x in range(T):
            v = r.random()
            if v < 0.12:
                cor = (120, 28, 8)            # crosta
            elif v < 0.45:
                cor = (255, 190, 40)          # amarelo quente
            else:
                cor = (232, 92, 18)           # laranja
            g[y][x] = cor
    return g


def minerio_ouro(base_pedra):
    """Minério de ouro: a pedra das aulas com pintas douradas."""
    g = [linha[:] for linha in base_pedra]
    r = random.Random(17)
    for _ in range(6):                        # 6 pepitas de 2 x 2 com brilho
        x, y = r.randrange(1, T - 2), r.randrange(1, T - 2)
        ponto(g, x, y, (255, 222, 70))
        ponto(g, x + 1, y, (236, 186, 40))
        ponto(g, x, y + 1, (236, 186, 40))
        ponto(g, x + 1, y + 1, (196, 140, 24))
    return g


# O altar muda conforme o ouro entregue (novo/blocos.c, celulaDaFaceNova):
#   topo: losango vazio (0 ouro), de ouro (1 a 4) e de ouro com moldura
#         dourada e raios (5, objetivo cumprido);
#   lado: 5 encaixes, um por ouro; k encaixes cheios para k ouros.
PEDRA_ALTAR = (70, 62, 82)
ENTALHE = (46, 40, 56)
OURO_CLARO, OURO_ESCURO = (240, 200, 60), (180, 140, 40)


def altar_topo(estado=0):
    """Pedra lavrada escura com um losango no centro.
    estado 0: losango vazio (rebaixado); 1: de ouro; 2: completo."""
    g = nova()
    ruido(g, PEDRA_ALTAR, 5, 18)
    borda = OURO_ESCURO if estado == 2 else ENTALHE
    for i in range(T):
        for a, b in ((0, i), (15, i), (i, 0), (i, 15), (1, i), (14, i), (i, 1), (i, 14)):
            g[a][b] = borda
    for y in range(T):
        for x in range(T):
            d = abs(x - 7.5) + abs(y - 7.5)
            if estado == 0:
                if d < 4.5:
                    g[y][x] = (34, 30, 42) if d < 3.5 else ENTALHE
            elif d < 4.5:
                g[y][x] = OURO_CLARO if d < 2.5 else OURO_ESCURO
            elif estado == 2 and (x in (7, 8) or y in (7, 8)) and d < 7:
                g[y][x] = (220, 180, 60)          # raios até a moldura
    if estado == 2:
        for x, y in ((7, 7), (8, 7), (7, 8), (8, 8)):
            g[y][x] = (255, 244, 170)             # centro mais claro
    return g


def altar_lado(cheios=0):
    """Frisos, um filete dourado e 5 encaixes; os 'cheios' primeiros têm ouro."""
    g = nova()
    ruido(g, (78, 70, 90), 5, 19)
    for x in range(T):                        # frisos em cima e embaixo
        for y in (0, 1, 14, 15):
            g[y][x] = OURO_ESCURO if cheios == 5 else ENTALHE
        g[3][x] = (200, 160, 50)
    for n in range(5):                        # encaixes: 2 px de largura, 1 de folga
        x0 = 1 + 3 * n
        for y in range(7, 11):
            for x in (x0, x0 + 1):
                if n < cheios:
                    g[y][x] = OURO_CLARO if y < 9 else OURO_ESCURO
                else:
                    g[y][x] = (34, 30, 42) if y > 7 else ENTALHE
    return g


# Blocos da invocação do chefe (novo/chefe.c): o basalto, pedra
# vulcânica escura com veios, e a cabeça de pedra, um rosto entalhado
# de totem, com olhos em brasa. Montados num T com 3 cabeças em cima,
# acordam o totem de basalto.
BASALTO = (44, 42, 50)


def basalto_lado():
    """Pedra escura em colunas verticais (como basalto colunar)."""
    g = nova()
    ruido(g, BASALTO, 6, 37)
    for x in (0, 5, 10, 15):                  # juntas verticais das colunas
        for y in range(T):
            g[y][x] = (28, 27, 33)
    r = random.Random(370)
    for _ in range(10):                       # pontos claros (vesículas)
        g[r.randrange(T)][r.randrange(T)] = (70, 68, 78)
    return g


def basalto_topo():
    """Topo: seções hexagonais das colunas, aproximadas por losangos."""
    g = nova()
    ruido(g, (52, 50, 58), 6, 38)
    for y in range(T):
        for x in range(T):
            if (x + y) % 8 == 0 or (x - y) % 8 == 0:
                g[y][x] = (28, 27, 33)
    return g


def cabeca_frente():
    """Rosto de totem: testa saliente, olhos em brasa, boca em fenda."""
    g = nova()
    ruido(g, (88, 84, 76), 6, 39)
    escuro, fundo = (40, 37, 34), (24, 22, 20)
    for x in range(T):                        # testa: faixa saliente
        g[3][x] = (112, 106, 96)
        g[4][x] = escuro
    for x0 in (3, 9):                         # olhos: órbita escura e brasa
        for y in range(6, 9):
            for x in range(x0, x0 + 4):
                g[y][x] = fundo
        g[7][x0 + 1] = (255, 150, 40)
        g[7][x0 + 2] = (255, 200, 80)
        g[6][x0 + 1] = (200, 80, 20)
    for y in (8, 9, 10):                      # nariz
        g[y][7] = g[y][8] = (104, 98, 88)
    for x in range(4, 12):                    # boca
        g[12][x] = fundo
    for x in (4, 6, 9, 11):                   # dentes
        g[11][x] = (150, 142, 128)
    for y in range(T):                        # laterais mais escuras
        g[y][0] = g[y][15] = escuro
    return g


def cabeca_topo():
    g = nova()
    ruido(g, (80, 76, 70), 6, 40)
    for i in range(T):
        g[0][i] = g[15][i] = g[i][0] = g[i][15] = (40, 37, 34)
    for y in range(5, 11):                    # sulco em cruz, entalhado
        g[y][7] = g[y][8] = (52, 48, 44)
    for x in range(5, 11):
        g[7][x] = g[8][x] = (52, 48, 44)
    return g


def gelo():
    """Gelo: azul claro com riscos brancos. No jogo é semitransparente
    (o alfa é aplicado em converteRGBA, pela célula)."""
    g = nova()
    ruido(g, (150, 196, 240), 6, 20)
    for i in range(5):                        # riscos diagonais
        ponto(g, 3 + i, 2 + i, (235, 245, 255))
        ponto(g, 9 + i, 8 + i, (235, 245, 255))
        ponto(g, 12 - i, 3 + i, (210, 230, 250))
    return g


def tocha():
    """Tocha: cabo de madeira com a chama no alto, fundo magenta."""
    g = nova()
    for y in range(6, 16):                    # cabo
        g[y][7] = (110, 74, 38)
        g[y][8] = (92, 60, 30)
    for y, xs, cor in ((5, (7, 8), (255, 220, 80)),
                       (4, (6, 7, 8, 9), (255, 170, 40)),
                       (3, (7, 8), (255, 240, 150)),
                       (2, (7, 8), (255, 130, 30)),
                       (1, (8,), (240, 90, 20))):
        for x in xs:
            g[y][x] = cor
    return g


def arbusto_seco():
    """Arbusto seco: galhos marrons finos abrindo em leque."""
    g = nova()
    marrom, claro = (120, 84, 46), (150, 110, 64)
    for y in range(9, 16):
        g[y][8] = marrom
    galhos = [((8, 12), (-1, -1)), ((8, 11), (1, -1)), ((8, 10), (-1, -1)),
              ((8, 9), (1, -1)), ((8, 13), (1, -1))]
    for (x, y), (dx, dy) in galhos:
        for k in range(1, 6):
            ponto(g, x + dx * k, y + dy * k, claro if k % 2 else marrom)
    return g


def flor_vermelha():
    """Flor vermelha: caule verde e quatro pétalas vermelhas."""
    g = nova()
    for y in range(7, 16):
        g[y][8] = (52, 120, 40)
    for x, y in ((6, 12), (7, 11), (10, 11), (9, 12)):   # folhas
        g[y][x] = (64, 140, 48)
    for x, y in ((7, 3), (8, 3), (6, 4), (9, 4), (6, 5), (9, 5), (7, 6), (8, 6),
                 (5, 4), (10, 5), (7, 2), (8, 7)):
        g[y][x] = (210, 30, 34)
    for x, y in ((7, 4), (8, 4), (7, 5), (8, 5)):         # miolo
        g[y][x] = (250, 210, 60)
    return g


def cogumelo():
    """Cogumelo: chapéu vermelho com pintas brancas sobre o pé claro."""
    g = nova()
    for y in range(10, 16):
        for x in (7, 8):
            g[y][x] = (230, 222, 200)
    for y, (x0, x1) in ((6, (5, 10)), (7, (4, 11)), (8, (3, 12)), (9, (3, 12))):
        for x in range(x0, x1 + 1):
            g[y][x] = (196, 36, 30)
    for x, y in ((5, 8), (9, 7), (11, 9), (7, 9)):
        g[y][x] = (250, 250, 250)
    return g


def flor_amarela():
    """A flor das aulas (tipo PLANTA), que usava a textura da folha,
    ganha uma textura própria: amarela."""
    g = flor_vermelha()
    for y in range(T):
        for x in range(T):
            if g[y][x] == (210, 30, 34):
                g[y][x] = (246, 208, 46)
            elif g[y][x] == (250, 210, 60):
                g[y][x] = (190, 110, 30)
    return g


def picareta():
    """Picareta: cabo na diagonal e cabeça de ferro em arco."""
    g = nova()
    for k in range(11):                       # cabo, do canto de baixo
        ponto(g, 3 + k, 14 - k, (120, 82, 44))
        ponto(g, 4 + k, 14 - k, (92, 62, 32))
    cabeca = [(4, 2), (5, 2), (6, 2), (7, 2), (8, 3), (9, 3), (10, 4), (11, 5),
              (12, 6), (12, 7), (13, 8), (13, 9), (13, 10), (5, 1), (6, 1), (7, 1),
              (3, 3), (4, 3), (12, 5), (13, 6), (14, 9), (14, 10)]
    for x, y in cabeca:
        ponto(g, x, y, (190, 196, 206))
    for x, y in ((8, 4), (9, 4), (10, 5), (11, 6)):
        ponto(g, x, y, (120, 124, 134))
    return g


def arco():
    """Arco: madeira curva (meia elipse) com a corda reta, na diagonal.
    O empunhadura fica no meio; no jogo, o centro da célula vai à mão."""
    import math
    g = nova()
    madeira, escura = (140, 92, 46), (96, 60, 28)
    # a madeira: pontos de uma meia elipse, girada 45 graus
    for i in range(41):
        a = math.pi * i / 40                    # 0..pi
        u, v = 7.5 * math.cos(a), 4.0 * math.sin(a)    # semi-eixos 7,5 e 4
        x = 7.5 + (u - v) * 0.7071
        y = 7.5 - (u + v) * 0.7071
        ponto(g, int(round(x)), int(round(y)), madeira)
    for x, y in ((4, 5), (5, 4), (5, 5)):     # empunhadura (meio do arco)
        ponto(g, x, y, escura)
    # a corda: reta entre as pontas da madeira
    for k in range(12):
        ponto(g, 2 + k, 13 - k, (225, 225, 215))
    return g


def tnt_lado():
    """TNT: um feixe de bananas de dinamite vermelhas, em pé, amarradas
    por duas voltas de corda."""
    g = nova()
    r = random.Random(42)
    for x in range(T):
        banana = x // 4                       # 4 bananas de 4 pixels
        borda = x % 4 in (0, 3)
        base = (176, 38, 30) if banana % 2 == 0 else (196, 52, 38)
        for y in range(T):
            c = varia(base, r.randint(-8, 8))
            if borda:
                c = (120, 24, 20)             # sombra entre as bananas
            g[y][x] = c
    for y in (4, 5, 10, 11):                  # as voltas de corda
        for x in range(T):
            g[y][x] = (150, 120, 70) if (x + y) % 3 else (110, 86, 48)
    return g


def tnt_topo():
    """Topo: as pontas das bananas (círculos claros com o miolo de
    pólvora) e o pavio no meio."""
    g = nova()
    ruido(g, (150, 34, 28), 6, 43)
    for cy in (3.5, 11.5):
        for cx in (3.5, 11.5):
            for y in range(T):
                for x in range(T):
                    d = math.hypot(x - cx, y - cy)
                    if d < 3.0:
                        g[y][x] = (200, 190, 170) if d > 1.6 else (60, 54, 50)
    for x, y in ((7, 7), (8, 7), (7, 8), (8, 8), (8, 6), (9, 5)):
        g[y][x] = (40, 36, 34)                # o pavio
    return g


def espada():
    """Espada: lâmina na diagonal, guarda e cabo."""
    g = nova()
    for k in range(10):                       # lâmina
        ponto(g, 5 + k, 10 - k, (214, 220, 230))
        ponto(g, 6 + k, 10 - k, (160, 168, 180))
        ponto(g, 5 + k, 9 - k, (240, 244, 250))
    for x, y in ((3, 9), (4, 10), (5, 11), (6, 12), (7, 13)):   # guarda
        ponto(g, x, y, (150, 110, 40))
    for k in range(3):                        # cabo
        ponto(g, 3 - k + 1, 12 + k, (96, 62, 32))
        ponto(g, 3 - k, 12 + k, (120, 82, 44))
    return g


def rachadura(estagio):
    """Rachaduras desenhadas por cima do bloco enquanto ele é quebrado.
    Estágio 1 a 3: cada um acrescenta mais linhas ao anterior. O fundo
    magenta fica transparente; as linhas são quase pretas."""
    g = nova()
    r = random.Random(30)
    linhas = []
    for _ in range(9):                        # 9 caminhos tortos a partir
        x, y = 7 + r.randint(-1, 1), 7 + r.randint(-1, 1)   # do centro
        dx, dy = r.choice((-1, 0, 1)), r.choice((-1, 1))
        caminho = []
        for _ in range(r.randint(4, 8)):
            caminho.append((x, y))
            x += dx if r.random() < 0.7 else r.choice((-1, 1))
            y += dy if r.random() < 0.7 else 0
        linhas.append(caminho)
    for caminho in linhas[:3 * estagio]:
        for x, y in caminho:
            ponto(g, x, y, (28, 24, 22))
    return g

# ------------------------------------------------------------------
# Montagem
# ------------------------------------------------------------------

def main():
    l, a, pixels = le_ppm(ARQUIVO)
    n_antigo = l // T
    assert l == a and n_antigo in (4, 8), "atlas inesperado: %dx%d" % (l, a)

    celulas = {i: celula_antiga(pixels, l, n_antigo, i) for i in range(11)}
    pedra = celulas[3]

    novas = [                                  # índice = número da célula
        (11, arenito_lado()), (12, arenito_topo()),
        (13, cacto_lado()), (14, cacto_topo()),
        (15, lava()), (16, minerio_ouro(pedra)),
        (17, altar_topo()), (18, altar_lado()),
        (19, gelo()), (20, tocha()),
        (21, arbusto_seco()), (22, flor_vermelha()), (23, cogumelo()),
        (24, flor_amarela()),
        (25, picareta()), (26, espada()),
        (27, rachadura(1)), (28, rachadura(2)), (29, rachadura(3)),
        # altar com ouro: lado com 1 a 5 encaixes cheios (30 a 34),
        # topo com ouro (35) e topo do altar completo (36)
        (30, altar_lado(1)), (31, altar_lado(2)), (32, altar_lado(3)),
        (33, altar_lado(4)), (34, altar_lado(5)),
        (35, altar_topo(1)), (36, altar_topo(2)),
        (37, basalto_lado()), (38, basalto_topo()),
        (39, cabeca_frente()), (40, cabeca_topo()),
        (41, arco()),
        (42, tnt_lado()), (43, tnt_topo()),
    ]
    celulas.update(dict(novas))

    lado = N * T
    imagem = [[(40, 40, 40)] * lado for _ in range(lado)]   # células livres: cinza
    for i, grade in celulas.items():
        col, lin = i % N, i // N
        for y in range(T):
            for x in range(T):
                imagem[lin * T + y][col * T + x] = grade[y][x]

    with open(ARQUIVO, "wb") as f:
        f.write(b"P6\n%d %d\n255\n" % (lado, lado))
        f.write(bytes(c for linha in imagem for px in linha for c in px))
    print("gravado %s (%d x %d, %d células usadas)" % (ARQUIVO, lado, lado, len(celulas)))

    if "--png" in sys.argv:
        grava_png("atlas.png", imagem)


def grava_png(nome, imagem):
    """PNG mínimo (sem bibliotecas), só para olhar o atlas."""
    a, l = len(imagem), len(imagem[0])
    cru = b"".join(b"\x00" + bytes(c for px in linha for c in px) for linha in imagem)

    def bloco(tipo, dados):
        return (struct.pack(">I", len(dados)) + tipo + dados +
                struct.pack(">I", zlib.crc32(tipo + dados) & 0xffffffff))

    png = (b"\x89PNG\r\n\x1a\n" +
           bloco(b"IHDR", struct.pack(">IIBBBBB", l, a, 8, 2, 0, 0, 0)) +
           bloco(b"IDAT", zlib.compress(cru, 9)) + bloco(b"IEND", b""))
    open(nome, "wb").write(png)
    print("gravado", nome)


if __name__ == "__main__":
    main()
