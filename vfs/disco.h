#ifndef DISCO_H
#define DISCO_H

#include "vfs.h"

int leer_bloque(FILE *f, uint32_t n, void *buf);
int escribir_bloque(FILE *f, uint32_t n, const void *buf);

int leer_superbloque(FILE *f, Superbloque *sb);
int escribir_superbloque(FILE *f, const Superbloque *sb);

int bit_leer(FILE *f, uint32_t ini_bloque, uint32_t bit);
int bit_escribir(FILE *f, uint32_t ini_bloque, uint32_t bit, int valor);
int bit_buscar_libre(FILE *f, uint32_t ini_bloque, uint32_t total_bits, uint32_t *bit);

int asignar_bloque(FILE *f, Superbloque *sb, uint32_t *num);
int liberar_bloque(FILE *f, Superbloque *sb, uint32_t num);

int asignar_inodo(FILE *f, Superbloque *sb, uint32_t *num);
int liberar_inodo(FILE *f, Superbloque *sb, uint32_t num);
int leer_inodo(FILE *f, const Superbloque *sb, uint32_t num, Inodo *ino);
int escribir_inodo(FILE *f, const Superbloque *sb, uint32_t num, const Inodo *ino);

int leer_entrada(FILE *f, const Superbloque *sb, uint32_t idx, EntradaDir *e);
int escribir_entrada(FILE *f, const Superbloque *sb, uint32_t idx, const EntradaDir *e);
int buscar_archivo(FILE *f, const Superbloque *sb, const char *nombre, uint32_t *idx);
int buscar_entrada_libre(FILE *f, const Superbloque *sb, uint32_t *idx);
void liberar_bloques_inodo(FILE *f, Superbloque *sb, const Inodo *ino);

#endif
