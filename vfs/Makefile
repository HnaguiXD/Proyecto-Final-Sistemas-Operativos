CC = gcc
CFLAGS = -Wall -Wextra -std=c11

OBJ = main.o disco.o formatear.o listar.o copiar.o borrar.o

vfs: $(OBJ)
	$(CC) $(CFLAGS) -o vfs $(OBJ)

%.o: %.c vfs.h disco.h comandos.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o vfs
