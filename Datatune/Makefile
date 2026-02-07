CC = gcc
CFLAGS = -Wall -g `pkg-config --cflags gtk+-3.0` -I./src
LIBS = `pkg-config --libs gtk+-3.0` -lsqlite3 -lcurl

SRC = src/db.c src/ds_linkedlist.c src/ds_queue.c src/ds_stack.c src/gui.c src/main.c src/server.c src/player.c
OBJ = $(SRC:.c=.o)

datatune: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(SRC) $(LIBS)

clean:
	rm -f datatune $(OBJ)
