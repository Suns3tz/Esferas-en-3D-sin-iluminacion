#ifndef IMAGEN_AVS_H
#define IMAGEN_AVS_H

#include <stdio.h>

// Devuelve NULL si no puede crear el archivo
FILE* avs_abrir(const char* nombre, unsigned int ancho, unsigned int alto);

// Los colores
int avs_escribir_pixel(FILE* archivo, double rojo, double verde, double azul);

// Cerrar el .avs
int avs_cerrar(FILE* archivo);

// Abre ImageMagick y espera hasta que se cierre el visor
int avs_mostrar(const char* nombre);

// ---------- Texturas ----------
// Matriz de THres x TVres texeles en memoria, la fila de arriba primero
// (igual que en el .avs). Cada canal va de 0.0 a 1.0.
typedef struct {
    unsigned int THres;   // ancho
    unsigned int TVres;   // alto
    double* texeles;      // THres * TVres * 3 valores: R, G, B
} Textura;

// Lee un .avs completo a memoria. Devuelve NULL si no se puede leer.
Textura* avs_leer(const char* nombre);

// Libera la textura y sus texeles
void textura_liberar(Textura* textura);

#endif