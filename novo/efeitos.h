/*
 * novo/efeitos.h: partículas e sons novos.
 *
 * Requisito: "2 novos efeitos de partículas e 5 novos efeitos sonoros".
 *   partículas  EXPLOSÃO (bola de fogo que vira fumaça) e BRASAS (sobem
 *               da lava e das tochas)
 *   sons        arco disparando, flecha acertando, pavio, explosão,
 *               vitória e o borbulhar contínuo da lava (posicional);
 *               e mais 6: a corda do arco sendo puxada, o ouro
 *               entregue no altar, e o totem acordando, pousando,
 *               cuspindo fogo e desmoronando. Os 12 arquivos são
 *               gerados por ferramentas/gera_sons.py
 *
 * Tudo usa o sistema da semana 11 (mine.c): o mesmo vetor de partículas,
 * a mesma fila de transparência e o mesmo motor de áudio (miniaudio).
 */

#ifndef NOVO_EFEITOS_H
#define NOVO_EFEITOS_H

#define S11_EXPLOSAO 5          /* continuam os tipos S11_ das aulas (0 a 4) */
#define S11_BRASA    6

/* Partículas: chamadas de dentro do sistema da semana 11 */
void iniciaParticulaNova(S11Particula *q);          /* em emitir */
int  atualizaParticulaNova(S11Particula *q, float dt);  /* em s11_update; 0: não é nova */
int  particulaAditiva(int tipo);                    /* mistura que soma luz */

/* A cada quadro, no jogo: brasas da lava e das tochas por perto */
void atualizaEfeitos(float dt);

/* Fonte do som contínuo da lava: a lava mais próxima, ou NAN */
void fonteDeLava(float *x, float *y, float *z);

/* Eventos */
void efeitoExplosao(float x, float y, float z);
void faiscaPavio(float x, float y, float z);
void somPavio(float x, float y, float z);
void somFlechaDisparada(float x, float y, float z);
void somFlechaAcertou(float x, float y, float z);
void somVitoria(void);
void somPuxarArco(void);                            /* o arco do personagem */
void somOuroEntregue(void);                         /* entrega no altar */
void somTotemDesperta(float x, float y, float z);   /* o totem: invocação, */
void somTotemPouso(float x, float y, float z);      /* tremor do pouso,     */
void somBolaDeFogo(float x, float y, float z);      /* fogo cuspido e       */
void somTotemDesmorona(float x, float y, float z);  /* derrota              */

#endif /* NOVO_EFEITOS_H */
