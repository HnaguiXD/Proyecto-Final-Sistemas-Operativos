#include "comandos.h"
#include "disco.h"
#include <string.h>

static uint32_t contar_bloques_indice(FILE *f, const Inodo *ino) {
    uint32_t total = 0;
    uint32_t nivel1[PTRS_POR_BLOQUE];

    if (ino->indirecto_simple != 0) total++;

    if (ino->indirecto_doble != 0) {
        total++;
        if (leer_bloque(f, ino->indirecto_doble, nivel1) == 0) {
            for (int i = 0; i < PTRS_POR_BLOQUE; i++)
                if (nivel1[i] != 0) total++;
        }
    }
    return total;
}

int cmd_listar(const char *ruta) {
    Superbloque sb;
    Inodo ino;
    EntradaDir e;
    uint32_t archivos = 0;
    FILE *f = fopen(ruta, "rb");

    if (!f) {
        perror("Error al abrir el disco");
        return 1;
    }

    if (leer_superbloque(f, &sb) != 0 || strncmp(sb.firma, FIRMA, sizeof(FIRMA)) != 0) {
        fprintf(stderr, "Error: '%s' no es un disco VFS valido\n", ruta);
        fclose(f);
        return 1;
    }

    printf("%-28s %7s %12s %8s %8s  %s\n",
           "Nombre", "Nodo-i", "Tamano(B)", "B.datos", "B.indice", "Fecha de creacion");
    printf("--------------------------------------------------------------------------------------\n");

    for (uint32_t i = 0; i < sb.total_inodos; i++) {
        if (leer_entrada(f, &sb, i, &e) != 0) {
            fprintf(stderr, "Error al leer el directorio\n");
            fclose(f);
            return 1;
        }
        if (e.nombre[0] == '\0') continue;

        if (leer_inodo(f, &sb, e.num_inodo, &ino) != 0) {
            fprintf(stderr, "Error al leer el nodo-i %u\n", e.num_inodo);
            fclose(f);
            return 1;
        }

        char fecha[32];
        time_t t = (time_t)ino.fecha_creacion;
        struct tm *tm_info = localtime(&t);
        if (tm_info)
            strftime(fecha, sizeof(fecha), "%Y-%m-%d %H:%M:%S", tm_info);
        else
            strcpy(fecha, "desconocida");

        printf("%-28s %7u %12u %8u %8u  %s\n",
               e.nombre, e.num_inodo, ino.tam_bytes, ino.num_bloques,
               contar_bloques_indice(f, &ino), fecha);
        archivos++;
    }

    if (archivos == 0) printf("(sin archivos)\n");

    printf("--------------------------------------------------------------------------------------\n");
    printf("Archivos:           %u\n", archivos);
    printf("Nodos-i libres:     %u / %u\n", sb.inodos_libres, sb.total_inodos);
    printf("Bloques libres:     %u / %u\n", sb.bloques_libres, sb.total_bloques_datos);
    printf("Espacio disponible: %llu bytes (%llu KB)\n",
           (unsigned long long)sb.bloques_libres * BLOCK_SIZE,
           (unsigned long long)sb.bloques_libres * BLOCK_SIZE / 1024);

    fclose(f);
    return 0;
}
