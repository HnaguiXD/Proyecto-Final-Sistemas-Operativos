#include "comandos.h"
#include "disco.h"
#include <string.h>

#define MAX_BLOQUES_ARCHIVO (NUM_DIRECTOS + PTRS_POR_BLOQUE + PTRS_POR_BLOQUE * PTRS_POR_BLOQUE)

static uint32_t bloques_indice_necesarios(uint32_t datos) {
    uint32_t idx = 0;
    if (datos > NUM_DIRECTOS) idx++;
    if (datos > NUM_DIRECTOS + PTRS_POR_BLOQUE) {
        uint32_t resto = datos - NUM_DIRECTOS - PTRS_POR_BLOQUE;
        idx += 1 + (resto + PTRS_POR_BLOQUE - 1) / PTRS_POR_BLOQUE;
    }
    return idx;
}

static int registrar_bloque(FILE *f, Superbloque *sb, Inodo *ino, uint32_t i, uint32_t blk) {
    uint32_t nivel1[PTRS_POR_BLOQUE];
    uint32_t nivel2[PTRS_POR_BLOQUE];
    uint32_t a, b;

    if (i < NUM_DIRECTOS) {
        ino->directos[i] = blk;
        return 0;
    }
    i -= NUM_DIRECTOS;

    if (i < PTRS_POR_BLOQUE) {
        if (ino->indirecto_simple == 0 && asignar_bloque(f, sb, &ino->indirecto_simple) != 0)
            return -1;
        if (leer_bloque(f, ino->indirecto_simple, nivel1) != 0) return -1;
        nivel1[i] = blk;
        return escribir_bloque(f, ino->indirecto_simple, nivel1);
    }
    i -= PTRS_POR_BLOQUE;

    a = i / PTRS_POR_BLOQUE;
    b = i % PTRS_POR_BLOQUE;

    if (ino->indirecto_doble == 0 && asignar_bloque(f, sb, &ino->indirecto_doble) != 0)
        return -1;
    if (leer_bloque(f, ino->indirecto_doble, nivel1) != 0) return -1;
    if (nivel1[a] == 0) {
        if (asignar_bloque(f, sb, &nivel1[a]) != 0) return -1;
        if (escribir_bloque(f, ino->indirecto_doble, nivel1) != 0) return -1;
    }
    if (leer_bloque(f, nivel1[a], nivel2) != 0) return -1;
    nivel2[b] = blk;
    return escribir_bloque(f, nivel1[a], nivel2);
}

static int copiar_rv(const char *disco, const char *origen, const char *nombre) {
    FILE *real, *f;
    Superbloque sb;
    Inodo ino;
    EntradaDir e;
    uint32_t idx_dir, num_inodo, datos, necesarios, i, blk;
    uint8_t buf[BLOCK_SIZE];
    long tam;

    if (strlen(nombre) == 0 || strlen(nombre) >= MAX_NOMBRE) {
        fprintf(stderr, "Error: el nombre virtual debe tener entre 1 y %d caracteres\n", MAX_NOMBRE - 1);
        return 1;
    }

    real = fopen(origen, "rb");
    if (!real) {
        perror("Error al abrir el archivo de origen");
        return 1;
    }
    if (fseek(real, 0, SEEK_END) != 0 || (tam = ftell(real)) < 0) {
        fprintf(stderr, "Error al obtener el tamano de '%s'\n", origen);
        fclose(real);
        return 1;
    }
    rewind(real);

    datos = (uint32_t)((tam + BLOCK_SIZE - 1) / BLOCK_SIZE);
    if (datos > MAX_BLOQUES_ARCHIVO) {
        fprintf(stderr, "Error: el archivo excede la capacidad maxima de un nodo-i\n");
        fclose(real);
        return 1;
    }

    f = fopen(disco, "rb+");
    if (!f) {
        perror("Error al abrir el disco");
        fclose(real);
        return 1;
    }
    if (leer_superbloque(f, &sb) != 0 || strncmp(sb.firma, FIRMA, sizeof(FIRMA)) != 0) {
        fprintf(stderr, "Error: '%s' no es un disco VFS valido\n", disco);
        fclose(f);
        fclose(real);
        return 1;
    }

    if (buscar_archivo(f, &sb, nombre, &idx_dir) == 0) {
        fprintf(stderr, "Error: ya existe un archivo llamado '%s'\n", nombre);
        fclose(f);
        fclose(real);
        return 1;
    }
    if (buscar_entrada_libre(f, &sb, &idx_dir) != 0 || sb.inodos_libres == 0) {
        fprintf(stderr, "Error: no hay nodos-i ni entradas de directorio libres\n");
        fclose(f);
        fclose(real);
        return 1;
    }
    necesarios = datos + bloques_indice_necesarios(datos);
    if (sb.bloques_libres < necesarios) {
        fprintf(stderr, "Error: espacio insuficiente (se necesitan %u bloques, hay %u libres)\n",
                necesarios, sb.bloques_libres);
        fclose(f);
        fclose(real);
        return 1;
    }

    memset(&ino, 0, sizeof(Inodo));
    if (asignar_inodo(f, &sb, &num_inodo) != 0) {
        fprintf(stderr, "Error al reservar el nodo-i\n");
        fclose(f);
        fclose(real);
        return 1;
    }

    for (i = 0; i < datos; i++) {
        size_t n;
        memset(buf, 0, BLOCK_SIZE);
        n = fread(buf, 1, BLOCK_SIZE, real);
        if (n == 0 && ferror(real)) goto error;
        if (asignar_bloque(f, &sb, &blk) != 0) goto error;
        if (escribir_bloque(f, blk, buf) != 0 || registrar_bloque(f, &sb, &ino, i, blk) != 0) {
            liberar_bloque(f, &sb, blk);
            goto error;
        }
        ino.num_bloques++;
    }

    ino.ocupado = 1;
    ino.tam_bytes = (uint32_t)tam;
    ino.fecha_creacion = (int64_t)time(NULL);
    if (escribir_inodo(f, &sb, num_inodo, &ino) != 0) goto error;

    memset(&e, 0, sizeof(EntradaDir));
    strncpy(e.nombre, nombre, MAX_NOMBRE - 1);
    e.num_inodo = num_inodo;
    if (escribir_entrada(f, &sb, idx_dir, &e) != 0) goto error;

    printf("Copiado '%s' -> '%s' (%ld bytes, %u bloques de datos, %u de indice, nodo-i %u)\n",
           origen, nombre, tam, ino.num_bloques, bloques_indice_necesarios(datos), num_inodo);
    fclose(f);
    fclose(real);
    return 0;

error:
    fprintf(stderr, "Error durante la copia, se revierten los cambios\n");
    liberar_bloques_inodo(f, &sb, &ino);
    liberar_inodo(f, &sb, num_inodo);
    fclose(f);
    fclose(real);
    return 1;
}

static int obtener_bloque(FILE *f, const Inodo *ino, uint32_t i, uint32_t *blk) {
    uint32_t nivel[PTRS_POR_BLOQUE];
    uint32_t a, b;

    if (i < NUM_DIRECTOS) {
        *blk = ino->directos[i];
        return *blk != 0 ? 0 : -1;
    }
    i -= NUM_DIRECTOS;

    if (i < PTRS_POR_BLOQUE) {
        if (ino->indirecto_simple == 0) return -1;
        if (leer_bloque(f, ino->indirecto_simple, nivel) != 0) return -1;
        *blk = nivel[i];
        return *blk != 0 ? 0 : -1;
    }
    i -= PTRS_POR_BLOQUE;

    a = i / PTRS_POR_BLOQUE;
    b = i % PTRS_POR_BLOQUE;

    if (ino->indirecto_doble == 0) return -1;
    if (leer_bloque(f, ino->indirecto_doble, nivel) != 0) return -1;
    if (nivel[a] == 0) return -1;
    if (leer_bloque(f, nivel[a], nivel) != 0) return -1;
    *blk = nivel[b];
    return *blk != 0 ? 0 : -1;
}

static int copiar_vr(const char *disco, const char *nombre, const char *destino) {
    FILE *f, *out;
    Superbloque sb;
    Inodo ino;
    EntradaDir e;
    uint32_t idx_dir, i, blk, total_bloques;
    uint32_t restante;
    uint8_t buf[BLOCK_SIZE];

    f = fopen(disco, "rb");
    if (!f) {
        perror("Error al abrir el disco");
        return 1;
    }
    if (leer_superbloque(f, &sb) != 0 || strncmp(sb.firma, FIRMA, sizeof(FIRMA)) != 0) {
        fprintf(stderr, "Error: '%s' no es un disco VFS valido\n", disco);
        fclose(f);
        return 1;
    }

    if (buscar_archivo(f, &sb, nombre, &idx_dir) != 0) {
        fprintf(stderr, "Error: no existe el archivo virtual '%s'\n", nombre);
        fclose(f);
        return 1;
    }
    if (leer_entrada(f, &sb, idx_dir, &e) != 0 ||
        leer_inodo(f, &sb, e.num_inodo, &ino) != 0 || !ino.ocupado) {
        fprintf(stderr, "Error: el nodo-i de '%s' es invalido\n", nombre);
        fclose(f);
        return 1;
    }

    out = fopen(destino, "wb");
    if (!out) {
        perror("Error al crear el archivo de destino");
        fclose(f);
        return 1;
    }

    total_bloques = (ino.tam_bytes + BLOCK_SIZE - 1) / BLOCK_SIZE;
    restante = ino.tam_bytes;

    for (i = 0; i < total_bloques; i++) {
        uint32_t n = restante < BLOCK_SIZE ? restante : BLOCK_SIZE;

        if (obtener_bloque(f, &ino, i, &blk) != 0 || leer_bloque(f, blk, buf) != 0) {
            fprintf(stderr, "Error: bloque %u del archivo danado o ilegible\n", i);
            fclose(out);
            fclose(f);
            remove(destino);
            return 1;
        }
        if (fwrite(buf, 1, n, out) != n) {
            perror("Error al escribir el archivo de destino");
            fclose(out);
            fclose(f);
            remove(destino);
            return 1;
        }
        restante -= n;
    }

    printf("Extraido '%s' -> '%s' (%u bytes)\n", nombre, destino, ino.tam_bytes);
    fclose(out);
    fclose(f);
    return 0;
}

int cmd_copiar(const char *modo, const char *disco, const char *origen, const char *destino) {
    if (strcmp(modo, "rv") == 0)
        return copiar_rv(disco, origen, destino);
    if (strcmp(modo, "vr") == 0)
        return copiar_vr(disco, origen, destino);
    fprintf(stderr, "Modo invalido '%s' (usa rv o vr)\n", modo);
    return 1;
}
