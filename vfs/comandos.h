#ifndef COMANDOS_H
#define COMANDOS_H

#include "vfs.h"

int cmd_formatear(const char *ruta, long mb, int forzar);
int cmd_listar(const char *ruta);
int cmd_copiar(const char *modo, const char *disco, const char *origen, const char *destino);
int cmd_borrar(const char *ruta, const char *nombre);

#endif
