#include "comandos.h"
#include <stdlib.h>
#include <string.h>

static void uso(const char *prog) {
    fprintf(stderr, "Uso:\n");
    fprintf(stderr, "  %s formatear [-f] <archivo_disco> <tamano_MB>\n", prog);
    fprintf(stderr, "  %s copiar [rv|vr] <archivo_disco> <archivo_origen> <archivo_destino>\n", prog);
    fprintf(stderr, "  %s borrar <archivo_disco> <nombre_archivo_virtual>\n", prog);
    fprintf(stderr, "  %s listar <archivo_disco>\n", prog);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        uso(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "formatear") == 0) {
        int forzar = 0;
        int i = 2;
        char *fin;

        if (i < argc && strcmp(argv[i], "-f") == 0) {
            forzar = 1;
            i++;
        }
        if (argc - i != 2) {
            uso(argv[0]);
            return 1;
        }
        long mb = strtol(argv[i + 1], &fin, 10);
        if (*fin != '\0') {
            fprintf(stderr, "Error: '%s' no es un numero valido\n", argv[i + 1]);
            return 1;
        }
        return cmd_formatear(argv[i], mb, forzar);
    }

        if (strcmp(argv[1], "listar") == 0) {
        if (argc != 3) {
            uso(argv[0]);
            return 1;
        }
        return cmd_listar(argv[2]);
    }

        if (strcmp(argv[1], "copiar") == 0) {
        if (argc != 6) {
            uso(argv[0]);
            return 1;
        }
        return cmd_copiar(argv[2], argv[3], argv[4], argv[5]);
    }

        if (strcmp(argv[1], "borrar") == 0) {
        if (argc != 4) {
            uso(argv[0]);
            return 1;
        }
        return cmd_borrar(argv[2], argv[3]);
    }

    fprintf(stderr, "Comando desconocido: %s\n", argv[1]);
    uso(argv[0]);
    return 1;
}
