#!/usr/bin/env python3
"""
Gera os 12 sons novos do seminário em sons/ (WAV mono, 16 bits, 44,1 kHz,
o mesmo formato dos sons da semana 11). Todos são SINTETIZADOS aqui, com
somas de senos, ruído e envelopes; nenhum vem de outro lugar.

Uso, da pasta do projeto:
    python3 ferramentas/gera_sons.py

Os sorteios usam semente fixa: os arquivos saem idênticos a cada vez.

Ideias usadas (as mesmas de qualquer sintetizador):
  - ENVELOPE: a amplitude ao longo do tempo. Um som de impacto começa
    forte e decai exponencialmente: a(t) = exp(-t / tau). Quanto menor
    o tau, mais seco o som.
  - SENO com frequência variável: a fase é a INTEGRAL da frequência
    (fase += 2*pi*f/taxa a cada amostra). Somar a fase assim permite
    mudar f no meio do som (o "ploc" da bolha sobe de tom) sem estalos.
  - RUÍDO BRANCO: amostras sorteadas; soa como chiado. Passado por um
    FILTRO PASSA-BAIXAS de um polo, y += k * (x - y), perde os agudos e
    vira um rumor grave (a explosão, a lava). k pequeno = mais grave.
  - HARMÔNICOS: senos nas frequências 2f, 3f... com amplitudes menores
    dão o timbre (a corda do arco, as notas da vitória).
  - PARCIAIS INARMÔNICAS: senos em frequências que NÃO são múltiplas
    inteiras da fundamental (2,76f, 5,40f...) soam metálicos, como um
    sino (o ouro no altar).
  - FILTRO QUE SE MOVE: mudar o k do passa-baixas ao longo do tempo
    abre e fecha o som (o sopro da bola de fogo).
"""

import math
import random
import struct
import wave

TAXA = 44100


def grava(nome, amostras):
    """Normaliza para 90% do máximo e grava em 16 bits."""
    pico = max(1e-9, max(abs(a) for a in amostras))
    with wave.open("sons/" + nome, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(TAXA)
        w.writeframes(b"".join(struct.pack("<h", int(32767 * 0.9 * a / pico))
                               for a in amostras))
    print("gravado sons/%s (%.2f s)" % (nome, len(amostras) / TAXA))


def passa_baixas(sinal, k):
    y, saida = 0.0, []
    for x in sinal:
        y += k * (x - y)
        saida.append(y)
    return saida


def arco():
    """Corda do arco: nota grave que cai de tom e some depressa, com
    harmônicos (timbre de corda) e um sopro de ar (ruído) no começo."""
    r = random.Random(1)
    n = int(0.40 * TAXA)
    fase, saida = 0.0, []
    for i in range(n):
        t = i / TAXA
        f = 190 * (1 - 0.25 * min(1, t / 0.1))        # cai um pouco de tom
        fase += 2 * math.pi * f / TAXA
        corda = (math.sin(fase) + 0.5 * math.sin(2 * fase) + 0.25 * math.sin(3 * fase))
        corda *= math.exp(-t / 0.09)
        sopro = r.uniform(-1, 1) * 0.35 * math.exp(-t / 0.04)
        saida.append(corda + sopro)
    return saida


def flecha_acerto():
    """Impacto seco: um "toc" grave curtíssimo e um estalo de ruído."""
    r = random.Random(2)
    n = int(0.22 * TAXA)
    saida = []
    for i in range(n):
        t = i / TAXA
        toc = math.sin(2 * math.pi * 120 * t) * math.exp(-t / 0.035)
        estalo = r.uniform(-1, 1) * math.exp(-t / 0.006)
        saida.append(toc + 0.6 * estalo)
    return saida


def pavio():
    """Pavio queimando por 1,5 s: chiado (ruído com um pouco de filtro)
    que cresce, com crepitações (estalos curtos em instantes sorteados)."""
    r = random.Random(3)
    n = int(1.5 * TAXA)
    chiado = passa_baixas([r.uniform(-1, 1) for _ in range(n)], 0.5)
    estalos = [0.0] * n
    for _ in range(40):
        inicio = r.randrange(n - 400)
        for j in range(300):
            estalos[inicio + j] += r.uniform(-1, 1) * math.exp(-j / 40)
    saida = []
    for i in range(n):
        t = i / TAXA
        env = (0.4 + 0.6 * t / 1.5) * min(1, t / 0.03)
        saida.append(env * (0.6 * chiado[i] + 0.5 * estalos[i]))
    return saida


def explosao():
    """Estrondo: ruído muito filtrado (só os graves) com decaimento
    longo, mais um seno grave que cai de 70 para 35 Hz, e um estalo
    agudo no instante zero."""
    r = random.Random(4)
    n = int(1.8 * TAXA)
    rumor = passa_baixas([r.uniform(-1, 1) for _ in range(n)], 0.02)
    rumor = passa_baixas(rumor, 0.05)
    fase, saida = 0.0, []
    for i in range(n):
        t = i / TAXA
        fase += 2 * math.pi * (35 + 35 * math.exp(-t / 0.3)) / TAXA
        grave = math.sin(fase) * math.exp(-t / 0.45)
        estalo = r.uniform(-1, 1) * math.exp(-t / 0.015)
        saida.append(6.0 * rumor[i] * math.exp(-t / 0.6) + 0.8 * grave + 0.5 * estalo)
    return saida


def nota(freq, dur, inicio, saida, volume=1.0):
    """Soma uma nota (com 3 harmônicos e ataque/decaimento) em saida."""
    a = int(inicio * TAXA)
    for i in range(int(dur * TAXA)):
        t = i / TAXA
        env = min(1, t / 0.01) * math.exp(-t / (dur * 0.6))
        v = (math.sin(2 * math.pi * freq * t) + 0.4 * math.sin(4 * math.pi * freq * t)
             + 0.2 * math.sin(6 * math.pi * freq * t))
        if a + i < len(saida):
            saida[a + i] += volume * env * v


def vitoria():
    """Fanfarra: arpejo subindo (dó, mi, sol, dó agudo) e o acorde final."""
    saida = [0.0] * int(2.4 * TAXA)
    do, mi, sol = 523.25, 659.25, 783.99
    for k, f in enumerate((do, mi, sol, 2 * do)):
        nota(f, 0.25, 0.15 * k, saida)
    for f in (do, mi, sol, 2 * do):
        nota(f, 1.6, 0.7, saida, 0.6)
    return saida


def lava():
    """Borbulhar contínuo, 3 s, para tocar em laço: um rumor grave e
    bolhas, cada uma um seno curto que SOBE de tom (o "ploc"). Para o
    laço não estalar na emenda, o fim é misturado com o começo
    (cross-fade): os últimos 0,3 s vão sumindo enquanto o começo entra."""
    r = random.Random(5)
    n = int(3.3 * TAXA)
    rumor = passa_baixas(passa_baixas([r.uniform(-1, 1) for _ in range(n)], 0.03), 0.08)
    saida = [3.0 * x for x in rumor]
    for _ in range(26):                       # bolhas
        inicio = r.randrange(n - 4000)
        f0, dur = r.uniform(90, 220), r.uniform(0.04, 0.09)
        fase = 0.0
        for j in range(int(dur * TAXA)):
            t = j / TAXA
            fase += 2 * math.pi * f0 * (1 + 3 * t / dur) / TAXA
            saida[inicio + j] += 0.5 * math.sin(fase) * math.sin(math.pi * t / dur)
    cruz = int(0.3 * TAXA)
    final = n - cruz
    for i in range(cruz):                     # cross-fade do fim sobre o começo
        p = i / cruz
        saida[i] = saida[i] * p + saida[final + i] * (1 - p)
    return saida[:final]


# ------------------------------------------------------------------
# Sons do arco, do altar e do totem (os 6 últimos)
# ------------------------------------------------------------------

def puxar_arco():
    """Rangido da corda e da madeira ao puxar: pulsos curtos (cada um um
    estalinho filtrado) cada vez mais próximos, como madeira cedendo."""
    r = random.Random(6)
    n = int(0.55 * TAXA)
    saida = [0.0] * n
    t, intervalo = 0.0, 0.045
    while t < 0.5:
        a = int(t * TAXA)
        f = 300 + 500 * t                     # sobe de tom com a tensão
        for j in range(int(0.02 * TAXA)):
            tj = j / TAXA
            if a + j < n:
                saida[a + j] += (math.sin(2 * math.pi * f * tj) + 0.5 * r.uniform(-1, 1)) \
                    * math.exp(-tj / 0.004)
        t += intervalo
        intervalo = max(0.012, intervalo * 0.85)    # cada vez mais rápido
    return passa_baixas(saida, 0.35)


def ouro_entregue():
    """Tilintar: um sino curto. Parciais inarmônicas (as razões de um
    sino real, aproximadas) com decaimentos diferentes, e um segundo
    toque mais agudo logo depois."""
    saida = [0.0] * int(1.4 * TAXA)
    for inicio, f0 in ((0.0, 880.0), (0.09, 1318.5)):
        a = int(inicio * TAXA)
        for razao, amp, tau in ((1.0, 1.0, 0.5), (2.76, 0.5, 0.25),
                                (5.40, 0.3, 0.12), (8.93, 0.15, 0.06)):
            for i in range(int(1.2 * TAXA)):
                t = i / TAXA
                if a + i < len(saida):
                    saida[a + i] += amp * math.sin(2 * math.pi * f0 * razao * t) \
                        * math.exp(-t / tau) * min(1, t / 0.002)
    return saida


def totem_desperta():
    """O totem acordando: um rumor grave que CRESCE (envelope de entrada
    lenta, ao contrário dos impactos) e um gemido de pedra que desce de
    tom, de 110 para 45 Hz, com vibrato (a frequência oscila um pouco)."""
    r = random.Random(7)
    n = int(2.2 * TAXA)
    rumor = passa_baixas(passa_baixas([r.uniform(-1, 1) for _ in range(n)], 0.02), 0.04)
    fase, saida = 0.0, []
    for i in range(n):
        t = i / TAXA
        f = 45 + 65 * math.exp(-t / 0.8) + 4 * math.sin(2 * math.pi * 5 * t)  # vibrato
        fase += 2 * math.pi * f / TAXA
        gemido = (math.sin(fase) + 0.5 * math.sin(2 * fase) + 0.3 * math.sin(3 * fase))
        sobe = min(1, t / 0.9)                # entra devagar
        some = min(1, (2.2 - t) / 0.6)        # e sai devagar
        saida.append(sobe * some * (5.0 * rumor[i] + 0.6 * gemido))
    return saida


def totem_pouso():
    """Baque do pouso: seno grave que cai depressa (80 -> 30 Hz) e some
    em 0,4 s, com um pouco de ruído grave (a terra tremendo)."""
    r = random.Random(8)
    n = int(0.6 * TAXA)
    terra = passa_baixas([r.uniform(-1, 1) for _ in range(n)], 0.05)
    fase, saida = 0.0, []
    for i in range(n):
        t = i / TAXA
        fase += 2 * math.pi * (30 + 50 * math.exp(-t / 0.05)) / TAXA
        saida.append(math.sin(fase) * math.exp(-t / 0.15) + 3.0 * terra[i] * math.exp(-t / 0.2))
    return saida


def bola_fogo():
    """Sopro do fogo: ruído com um passa-baixas cujo k sobe e desce
    (o filtro abre e fecha), mais um crepitar leve."""
    r = random.Random(9)
    n = int(0.7 * TAXA)
    y, saida = 0.0, []
    for i in range(n):
        t = i / TAXA
        k = 0.02 + 0.25 * math.sin(math.pi * t / 0.7)    # abre e fecha
        y += k * (r.uniform(-1, 1) - y)
        env = math.sin(math.pi * t / 0.7)
        estalo = r.uniform(-1, 1) if r.random() < 0.003 else 0.0
        saida.append(env * (2.0 * y + 0.4 * estalo))
    return saida


def totem_desmorona():
    """Pedras caindo: um rumor que decai e dezenas de estalos (cada um um
    "toc" de tom sorteado), mais densos no começo."""
    r = random.Random(10)
    n = int(2.0 * TAXA)
    rumor = passa_baixas(passa_baixas([r.uniform(-1, 1) for _ in range(n)], 0.03), 0.06)
    saida = [4.0 * rumor[i] * math.exp(-i / TAXA / 0.6) for i in range(n)]
    for _ in range(45):
        t0 = (r.random() ** 2) * 1.6          # mais estalos no começo
        a, f = int(t0 * TAXA), r.uniform(150, 500)
        for j in range(int(0.06 * TAXA)):
            tj = j / TAXA
            saida[a + j] += 0.5 * (math.sin(2 * math.pi * f * tj) + 0.6 * r.uniform(-1, 1)) \
                * math.exp(-tj / 0.012)
    return saida


if __name__ == "__main__":
    grava("arco.wav", arco())
    grava("flecha_acerto.wav", flecha_acerto())
    grava("pavio.wav", pavio())
    grava("explosao.wav", explosao())
    grava("vitoria.wav", vitoria())
    grava("lava.wav", lava())
    grava("puxar_arco.wav", puxar_arco())
    grava("ouro_entregue.wav", ouro_entregue())
    grava("totem_desperta.wav", totem_desperta())
    grava("totem_pouso.wav", totem_pouso())
    grava("bola_fogo.wav", bola_fogo())
    grava("totem_desmorona.wav", totem_desmorona())
