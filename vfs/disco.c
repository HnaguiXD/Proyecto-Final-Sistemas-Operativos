#include "disco.h"
#include <string.h>

#define BITS_POR_BLOQUE (BLOCK_SIZE * 8)

int leer_bloque(FILE *f, uint32_t n, void *buf) {
    if (fseek(f, (long)n * BLOCK_SIZE, SEEK_SET) != 0) return -1;
    if (fread(buf, BLOCK_SIZE, 1, f) != 1) return -1;
    return 0;
}

int escribir_bloque(FILE *f, uint32_t n, const void *buf) {
    if (fseek(f, (long)n * BLOCK_SIZE, SEEK_SET) != 0) return -1;
    if (fwrite(buf, BLOCK_SIZE, 1, f) != 1) return -1;
    return 0;
}

int leer_superbloque(FILE *f, Superbloque *sb) {
    if (fseek(f, 0, SEEK_SET) != 0) return -1;
    if (fread(sb, sizeof(Superbloque), 1, f) != 1) return -1;
    return 0;
}

int escribir_superbloque(FILE *f, const Superbloque *sb) {
    if (fseek(f, 0, SEEK_SET) != 0) return -1;
    if (fwrite(sb, sizeof(Superbloque), 1, f) != 1) return -1;
    fflush(f);
    return 0;
}

int bit_leer(FILE *f, uint32_t ini, uint32_t bit) {
    uint8_t buf[BLOCK_SIZE];
    uint32_t pos = bit % BITS_POR_BLOQUE;
    if (leer_bloque(f, ini + bit / BITS_POR_BLOQUE, buf) != 0) return -1;
    return (buf[pos / 8] >> (pos % 8)) & 1;
}

int bit_escribir(FILE *f, uint32_t ini, uint32_t bit, int valor) {
    uint8_t buf[BLOCK_SIZE];
    uint32_t blq = ini + bit / BITS_POR_BLOQUE;
    uint32_t pos = bit % BITS_POR_BLOQUE;

    if (leer_bloque(f, blq, buf) != 0) return -1;
    if (valor)
        buf[pos / 8] |= (uint8_t)(1u << (pos % 8));
    else
        buf[pos / 8] &= (uint8_t)~(1u << (pos % 8));
    return escribir_bloque(f, blq, buf);
}

int bit_buscar_libre(FILE *f, uint32_t ini, uint32_t total_bits, uint32_t *bit) {
    uint8_t buf[BLOCK_SIZE];
    uint32_t nblq = (total_bits + BITS_POR_BLOQUE - 1) / BITS_POR_BLOQUE;

    for (uint32_t b = 0; b < nblq; b++) {
        if (leer_bloque(f, ini + b, buf) != 0) return -1;
        for (uint32_t by = 0; by < BLOCK_SIZE; by++) {
            if (buf[by] == 0xFF) continue;
            for (uint32_t k = 0; k < 8; k++) {
                uint32_t actual = b * BITS_POR_BLOQUE + by * 8 + k;
                if (actual >= total_bits) return -1;
                if (((buf[by] >> k) & 1) == 0) {
                    *bit = actual;
                    return 0;
                }
            }
        }
    }
    return -1;
}

int asignar_bloque(FILE *f, Superbloque *sb, uint32_t *num) {
    uint32_t bit;
    uint8_t ceros[BLOCK_SIZE];

    if (sb->bloques_libres == 0) return -1;
    if (bit_buscar_libre(f, sb->ini_bitmap_datos, sb->total_bloques_datos, &bit) != 0)
        return -1;
    if (bit_escribir(f, sb->ini_bitmap_datos, bit, 1) != 0) return -1;

    *num = sb->ini_datos + bit;

    memset(ceros, 0, BLOCK_SIZE);
    if (escribir_bloque(f, *num, ceros) != 0) return -1;

    sb->bloques_libres--;
    return escribir_superbloque(f, sb);
}

int liberar_bloque(FILE *f, Superbloque *sb, uint32_t num) {
    if (num < sb->ini_datos || num >= sb->total_bloques) return -1;
    uint32_t bit = num - sb->ini_datos;

    if (bit_leer(f, sb->ini_bitmap_datos, bit) != 1) return -1;
    if (bit_escribir(f, sb->ini_bitmap_datos, bit, 0) != 0) return -1;

    sb->bloques_libres++;
    return escribir_superbloque(f, sb);
}

int asignar_inodo(FILE *f, Superbloque *sb, uint32_t *num) {
    if (sb->inodos_libres == 0) return -1;
    if (bit_buscar_libre(f, sb->ini_bitmap_inodos, sb->total_inodos, num) != 0)
        return -1;
    if (bit_escribir(f, sb->ini_bitmap_inodos, *num, 1) != 0) return -1;

    sb->inodos_libres--;
    return escribir_superbloque(f, sb);
}

int liberar_inodo(FILE *f, Superbloque *sb, uint32_t num) {
    Inodo vacio;
    if (num >= sb->total_inodos) return -1;
    if (bit_leer(f, sb->ini_bitmap_inodos, num) != 1) return -1;
    if (bit_escribir(f, sb->ini_bitmap_inodos, num, 0) != 0) return -1;

    memset(&vacio, 0, sizeof(Inodo));
    if (escribir_inodo(f, sb, num, &vacio) != 0) return -1;

    sb->inodos_libres++;
    return escribir_superbloque(f, sb);
}

int leer_inodo(FILE *f, const Superbloque *sb, uint32_t num, Inodo *ino) {
    long off = (long)sb->ini_tabla_inodos * BLOCK_SIZE + (long)num * INODO_SIZE;
    if (fseek(f, off, SEEK_SET) != 0) return -1;
    return fread(ino, sizeof(Inodo), 1, f) == 1 ? 0 : -1;
}

int escribir_inodo(FILE *f, const Superbloque *sb, uint32_t num, const Inodo *ino) {
    long off = (long)sb->ini_tabla_inodos * BLOCK_SIZE + (long)num * INODO_SIZE;
    if (fseek(f, off, SEEK_SET) != 0) return -1;
    if (fwrite(ino, sizeof(Inodo), 1, f) != 1) return -1;
    fflush(f);
    return 0;
}

int leer_entrada(FILE *f, const Superbloque *sb, uint32_t idx, EntradaDir *e) {
    long off = (long)sb->ini_directorio * BLOCK_SIZE + (long)idx * ENTRADA_SIZE;
    if (fseek(f, off, SEEK_SET) != 0) return -1;
    return fread(e, sizeof(EntradaDir), 1, f) == 1 ? 0 : -1;
}

int escribir_entrada(FILE *f, const Superbloque *sb, uint32_t idx, const EntradaDir *e) {
    long off = (long)sb->ini_directorio * BLOCK_SIZE + (long)idx * ENTRADA_SIZE;
    if (fseek(f, off, SEEK_SET) != 0) return -1;
    if (fwrite(e, sizeof(EntradaDir), 1, f) != 1) return -1;
    fflush(f);
    return 0;
}

int buscar_archivo(FILE *f, const Superbloque *sb, const char *nombre, uint32_t *idx) {
    EntradaDir e;
    for (uint32_t i = 0; i < sb->total_inodos; i++) {
        if (leer_entrada(f, sb, i, &e) != 0) return -1;
        if (e.nombre[0] != '\0' && strncmp(e.nombre, nombre, MAX_NOMBRE) == 0) {
            *idx = i;
            return 0;
        }
    }
    return -1;
}

int buscar_entrada_libre(FILE *f, const Superbloque *sb, uint32_t *idx) {
    EntradaDir e;
    for (uint32_t i = 0; i < sb->total_inodos; i++) {
        if (leer_entrada(f, sb, i, &e) != 0) return -1;
        if (e.nombre[0] == '\0') {
            *idx = i;
            return 0;
        }
    }
    return -1;
}

void liberar_bloques_inodo(FILE *f, Superbloque *sb, const Inodo *ino) {
    uint32_t nivel1[PTRS_POR_BLOQUE];
    uint32_t nivel2[PTRS_POR_BLOQUE];

    for (int i = 0; i < NUM_DIRECTOS; i++)
        if (ino->directos[i] != 0) liberar_bloque(f, sb, ino->directos[i]);

    if (ino->indirecto_simple != 0) {
        if (leer_bloque(f, ino->indirecto_simple, nivel1) == 0)
            for (int i = 0; i < PTRS_POR_BLOQUE; i++)
                if (nivel1[i] != 0) liberar_bloque(f, sb, nivel1[i]);
        liberar_bloque(f, sb, ino->indirecto_simple);
    }

    if (ino->indirecto_doble != 0) {
        if (leer_bloque(f, ino->indirecto_doble, nivel1) == 0) {
            for (int i = 0; i < PTRS_POR_BLOQUE; i++) {
                if (nivel1[i] == 0) continue;
                if (leer_bloque(f, nivel1[i], nivel2) == 0)
                    for (int j = 0; j < PTRS_POR_BLOQUE; j++)
                        if (nivel2[j] != 0) liberar_bloque(f, sb, nivel2[j]);
                liberar_bloque(f, sb, nivel1[i]);
            }
        }
        liberar_bloque(f, sb, ino->indirecto_doble);
    }
}
