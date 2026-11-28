# Louvre 3D - projeto final de Computacao Grafica
#
#   make          compila o programa (louvre3d)
#   make run      compila e roda
#   make testes   compila e roda os testes
#   make clean    apaga os binarios
#
# Rodar sempre de dentro desta pasta: os assets sao lidos por caminho relativo.

CXX      = c++
CXXFLAGS = -Wall -O2 -std=c++11 -Isrc -Ithird_party

ifeq ($(shell uname),Darwin)
  LIBS = -framework OpenGL -framework GLUT
else
  LIBS = -lGL -lGLU -lglut -lm
endif

FONTES  = $(wildcard src/*.cpp)
# os testes usam tudo menos o main.cpp (que abre a janela)
SEM_MAIN = $(filter-out src/main.cpp, $(FONTES))
HEADERS = $(wildcard src/*.h)

all: louvre3d

louvre3d: $(FONTES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(FONTES) -o $@ $(LIBS)

testes: tests/testes.cpp $(SEM_MAIN) $(HEADERS)
	$(CXX) $(CXXFLAGS) tests/testes.cpp $(SEM_MAIN) -o testes_bin $(LIBS)
	./testes_bin

run: louvre3d
	./louvre3d

clean:
	rm -f louvre3d testes_bin

.PHONY: all run testes clean
