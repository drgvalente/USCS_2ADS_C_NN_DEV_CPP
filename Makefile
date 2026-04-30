CC = gcc
CFLAGS = -Wall -std=c99 -I include
LDFLAGS = -L lib -lraylib -lgdi32 -lwinmm -lopengl32 -pthread

SRC = main.c nn.c sim.c neuron.c layer.c train.c teacher.c genetic.c draw.c
OBJ = $(SRC:.c=.o)
EXEC = RoboAprendiz.exe

all: $(EXEC)

$(EXEC): $(OBJ)
	$(CC) $(OBJ) -o $(EXEC) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(EXEC)
