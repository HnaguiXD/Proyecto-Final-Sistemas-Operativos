#include "comandos.h"
#include "disco.h"
#include <string.h>

int cmd_borrar(const char *ruta, const char *nombre) {
    FILE *f;
    Superbloque sb;
    Inodo ino;
    EntradaDir e;
    uint32_t idx_dir, num_inodo, antes;

    f = fopen(ruta, "rb+");
    if (!f) {
        perror("Error al abrir el disco");
        return 1;
    }
    if (leer_superbloque(f, &sb) != 0 || strncmp(sb.firma, FIRMA, sizeof(FIRMA)) != 0) {
        fprintf(stderr, "Error: '%s' no es un disco VFS valido\n", ruta);
        fclose(f);
        return 1;
    }

    if (buscar_archivo(f, &sb, nombre, &idx_dir) != 0) {
        fprintf(stderr, "Error: no existe el archivo virtual '%s'\n", nombre);
        fclose(f);
        return 1;
    }
    if (leer_entrada(f, &sb, idx_dir, &e) != 0) {
        fprintf(stderr, "Error al leer el directorio\n");
        fclose(f);
        return 1;
    }

    num_inodo = e.num_inodo;
    if (num_inodo >= sb.total_inodos ||
        leer_inodo(f, &sb, num_inodo, &ino) != 0 || !ino.ocupado) {
        fprintf(stderr, "Error: el nodo-i de '%s' es invalido\n", nombre);
        fclose(f);
        return 1;
    }

    antes = sb.bloques_libres;
    liberar_bloques_inodo(f, &sb, &ino);

    if (liberar_inodo(f, &sb, num_inodo) != 0) {
        fprintf(stderr, "Error al liberar el nodo-i %u\n", num_inodo);
        fclose(f);
        return 1;
    }

    memset(&e, 0, sizeof(EntradaDir));
    if (escribir_entrada(f, &sb, idx_dir, &e) != 0) {
        fprintf(stderr, "Error al limpiar la entrada del directorio\n");
        fclose(f);
        return 1;
    }

    printf("Borrado '%s' (%u bloques liberados, nodo-i %u)\n",
           nombre, sb.bloques_libres - antes, num_inodo);
    fclose(f);
    return 0;
}
