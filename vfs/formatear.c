#include "comandos.h"
#include "disco.h"
#include <string.h>

#define MAX_MB 1024
#define MIN_BLOQUES_DATOS 64
#define BITS_POR_BLOQUE (BLOCK_SIZE * 8)

static int existe(const char *ruta) {
    FILE *f = fopen(ruta, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

static int confirmar(const char *ruta) {
    char resp[16];
    printf("El archivo '%s' ya existe. Sobrescribir? (s/n): ", ruta);
    if (!fgets(resp, sizeof(resp), stdin)) return 0;
    return resp[0] == 's' || resp[0] == 'S';
}

int cmd_formatear(const char *ruta, long mb, int forzar) {
    Superbloque sb;
    uint8_t ceros[BLOCK_SIZE];
    FILE *f;

    if (mb <= 0 || mb > MAX_MB) {
        fprintf(stderr, "Error: el tamano debe estar entre 1 y %d MB\n", MAX_MB);
        return 1;
    }

    uint32_t total = (uint32_t)mb * 1024;
    uint32_t blq_bitmap_datos = (total + BITS_POR_BLOQUE - 1) / BITS_POR_BLOQUE;
    uint32_t blq_tabla = (NUM_INODOS * INODO_SIZE) / BLOCK_SIZE;
    uint32_t blq_dir = (NUM_INODOS * ENTRADA_SIZE) / BLOCK_SIZE;

    uint32_t ini_bitmap_inodos = 1;
    uint32_t ini_bitmap_datos = 2;
    uint32_t ini_tabla = ini_bitmap_datos + blq_bitmap_datos;
    uint32_t ini_dir = ini_tabla + blq_tabla;
    uint32_t ini_datos = ini_dir + blq_dir;

    if (total < ini_datos + MIN_BLOQUES_DATOS) {
        fprintf(stderr, "Error: %ld MB no alcanzan para las regiones de control y un area de datos minima\n", mb);
        return 1;
    }

    if (existe(ruta) && !forzar && !confirmar(ruta)) {
        printf("Operacion cancelada\n");
        return 1;
    }

    f = fopen(ruta, "wb+");
    if (!f) {
        perror("Error al crear el archivo");
        return 1;
    }

    memset(ceros, 0, BLOCK_SIZE);
    for (uint32_t i = 0; i < total; i++) {
        if (fwrite(ceros, BLOCK_SIZE, 1, f) != 1) {
            perror("Error al inicializar el disco");
            fclose(f);
            return 1;
        }
    }

    memset(&sb, 0, sizeof(Superbloque));
    memcpy(sb.firma, FIRMA, sizeof(FIRMA));
    sb.tam_bloque = BLOCK_SIZE;
    sb.total_bloques = total;
    sb.total_inodos = NUM_INODOS;
    sb.inodos_libres = NUM_INODOS;
    sb.total_bloques_datos = total - ini_datos;
    sb.bloques_libres = sb.total_bloques_datos;
    sb.ini_bitmap_inodos = ini_bitmap_inodos;
    sb.ini_bitmap_datos = ini_bitmap_datos;
    sb.ini_tabla_inodos = ini_tabla;
    sb.ini_directorio = ini_dir;
    sb.ini_datos = ini_datos;
    sb.blq_bitmap_datos = blq_bitmap_datos;
    sb.blq_tabla_inodos = blq_tabla;
    sb.blq_directorio = blq_dir;

    if (escribir_superbloque(f, &sb) != 0) {
        fprintf(stderr, "Error al escribir el superbloque\n");
        fclose(f);
        return 1;
    }

    fclose(f);

    printf("Disco '%s' formateado: %ld MB, %u bloques de %d bytes\n", ruta, mb, total, BLOCK_SIZE);
    printf("  Superbloque:        bloque 0\n");
    printf("  Bitmap de nodos-i:  bloque %u\n", ini_bitmap_inodos);
    printf("  Bitmap de datos:    bloques %u-%u\n", ini_bitmap_datos, ini_tabla - 1);
    printf("  Tabla de nodos-i:   bloques %u-%u\n", ini_tabla, ini_dir - 1);
    printf("  Directorio raiz:    bloques %u-%u\n", ini_dir, ini_datos - 1);
    printf("  Area de datos:      bloques %u-%u (%u bloques)\n", ini_datos, total - 1, sb.total_bloques_datos);
    return 0;
}
