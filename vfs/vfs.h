#ifndef VFS_H
#define VFS_H

#include <stdint.h>
#include <stdio.h>
#include <time.h>

#define BLOCK_SIZE        1024
#define FIRMA             "VFS_INODE_ESCOM"
#define NUM_INODOS        128
#define NUM_DIRECTOS      10
#define PTRS_POR_BLOQUE   256
#define MAX_NOMBRE        28
#define INODO_SIZE        128
#define ENTRADA_SIZE      32


typedef struct {
    char     firma[16];            
    uint32_t tam_bloque;
    uint32_t total_bloques;        
    uint32_t total_inodos;        
    uint32_t inodos_libres;
    uint32_t bloques_libres;       
    uint32_t ini_bitmap_inodos;
    uint32_t ini_bitmap_datos;
    uint32_t ini_tabla_inodos;
    uint32_t ini_directorio;
    uint32_t ini_datos;
    uint32_t blq_bitmap_datos;
    uint32_t blq_tabla_inodos;
    uint32_t blq_directorio;
    uint32_t total_bloques_datos;
} Superbloque;

typedef struct {
    int64_t  fecha_creacion;
    uint32_t ocupado;             
    uint32_t tam_bytes;
    uint32_t num_bloques;          
    uint32_t directos[NUM_DIRECTOS];
    uint32_t indirecto_simple;     
    uint32_t indirecto_doble;      
    uint8_t  relleno[60];          
} Inodo;

typedef struct {
    char     nombre[MAX_NOMBRE];
    uint32_t num_inodo;
} EntradaDir;

_Static_assert(sizeof(Inodo) == INODO_SIZE, "Inodo debe medir 128 bytes");
_Static_assert(sizeof(EntradaDir) == ENTRADA_SIZE, "EntradaDir debe medir 32 bytes");

#endif
