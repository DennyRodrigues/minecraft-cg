# Compila o jogo: mine.c (o jogo das aulas) e os arquivos do seminário em
# novo/. Cada .c vira um .o separado; ao mudar um arquivo de novo/, só
# ele é recompilado (o mine.c, que traz a miniaudio inteira, é o mais
# demorado).
#
#   make                compila ./mine
#   make clean          apaga o executável e os .o
#   make CFLAGS+=-DS11_SEM_AUDIO     sem áudio
#   make CFLAGS+=-DUSA_LISTAS=0      sem display lists
#
# No Windows (MinGW), use mingw32-make: o Makefile detecta o sistema.

CC      ?= gcc
CFLAGS  ?= -Wall -O2
FONTES  := mine.c $(wildcard novo/*.c)
OBJETOS := $(FONTES:.c=.o)
CABECALHOS := jogo.h $(wildcard novo/*.h)

ifeq ($(OS),Windows_NT)
    EXECUTAVEL := mine.exe
    LIBS := -lglew32 -lfreeglut -lopengl32 -lglu32 -lwinmm -lole32 -luuid -lm
    EXTRAS := mine.res.o
else ifeq ($(shell uname -s),Darwin)
    EXECUTAVEL := mine
    CC := clang
    LIBS := -framework OpenGL -framework GLUT -framework ApplicationServices -lpthread -lm
    EXTRAS :=
else
    EXECUTAVEL := mine
    LIBS := -lGLEW -lGL -lGLU -lglut -lm -lpthread -ldl
    EXTRAS :=
endif

$(EXECUTAVEL): $(OBJETOS) $(EXTRAS)
	$(CC) $(CFLAGS) $^ -o $@ $(LIBS)

# todo .o depende do seu .c e dos cabeçalhos compartilhados
%.o: %.c $(CABECALHOS)
	$(CC) $(CFLAGS) -c $< -o $@

# ícone da janela no Windows
mine.res.o: mine.rc
	windres mine.rc -O coff -o mine.res.o

clean:
	rm -f $(EXECUTAVEL) mine.exe $(OBJETOS) mine.res.o

.PHONY: clean
