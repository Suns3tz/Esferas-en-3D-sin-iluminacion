#include "imagen_avs.h"

#include <errno.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// Escribe un entero de 32 bits en orden big-endian
static int escribir_entero_32(FILE* archivo, uint32_t valor) {
    unsigned char bytes[4] = {
        (unsigned char)((valor >> 24) & 0xFF),
        (unsigned char)((valor >> 16) & 0xFF),
        (unsigned char)((valor >> 8) & 0xFF),
        (unsigned char)(valor & 0xFF)
    };

    return fwrite(bytes, 1, sizeof(bytes), archivo) == sizeof(bytes);
}

// Convierte un componente entre 0.0 y 1.0 a un byte
static unsigned char convertir_color(double valor) {
    if (!(valor > 0.0)) {
        return 0;
    }

    if (valor >= 1.0) {
        return 255;
    }

    return (unsigned char)(valor * 255.0 + 0.5);
}

FILE* avs_abrir(const char* nombre, unsigned int ancho, unsigned int alto) {
    if (nombre == NULL || nombre[0] == '\0' ||
        ancho == 0 || alto == 0) {
        return NULL;
    }

    FILE* archivo = fopen(nombre, "wb");

    if (archivo == NULL) {
        return NULL;
    }

    // Cabecera del AVS: 4 bytes de ancho y 4 bytes de alto
    if (!escribir_entero_32(archivo, (uint32_t)ancho) ||
        !escribir_entero_32(archivo, (uint32_t)alto)) {
        fclose(archivo);
        return NULL;
    }

    return archivo;
}

int avs_escribir_pixel(FILE* archivo, double rojo, double verde, double azul) {
    if (archivo == NULL) {
        return 0;
    }

    unsigned char pixel[4] = {
        255,
        convertir_color(rojo),
        convertir_color(verde),
        convertir_color(azul)
    };

    return fwrite(pixel, 1, sizeof(pixel), archivo) == sizeof(pixel);
}

int avs_cerrar(FILE* archivo) {
    if (archivo == NULL) {
        return 0;
    }

    return fclose(archivo) == 0;
}

int avs_mostrar(const char* nombre) {
    if (nombre == NULL || nombre[0] == '\0') {
        return 0;
    }

    pid_t proceso = fork();

    if (proceso < 0) {
        return 0;
    }

    if (proceso == 0) {
        // ImageMagick 6 o instalaciones con "display"
        execlp("display", "display", nombre, (char*)NULL);

        // Si no se encontró el ejecutable, probar ImageMagick 7
        if (errno == ENOENT) {
            execlp("magick", "magick", "display",
                   nombre, (char*)NULL);
        }

        _exit(127);
    }

    int estado;
    pid_t resultado;

    do {
        resultado = waitpid(proceso, &estado, 0);
    } while (resultado < 0 && errno == EINTR);

    if (resultado < 0) {
        return 0;
    }

    return WIFEXITED(estado) && WEXITSTATUS(estado) == 0;
}
// Lee un entero de 32 bits en orden big-endian
static int leer_entero_32(FILE* archivo, uint32_t* valor) {
    unsigned char bytes[4];

    if (fread(bytes, 1, sizeof(bytes), archivo) != sizeof(bytes)) {
        return 0;
    }

    *valor = ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
             ((uint32_t)bytes[2] << 8)  |  (uint32_t)bytes[3];
    return 1;
}

Textura* avs_leer(const char* nombre) {
    if (nombre == NULL || nombre[0] == '\0') {
        return NULL;
    }

    FILE* archivo = fopen(nombre, "rb");

    if (archivo == NULL) {
        return NULL;
    }

    // Cabecera: 4 bytes de ancho (THres) y 4 bytes de alto (TVres)
    uint32_t ancho, alto;

    if (!leer_entero_32(archivo, &ancho) || !leer_entero_32(archivo, &alto) ||
        ancho == 0 || alto == 0 || (size_t)ancho > SIZE_MAX / 3 / sizeof(double) / alto) {
        fclose(archivo);
        return NULL;
    }

    size_t cantidad = (size_t)ancho * alto;
    Textura* textura = malloc(sizeof *textura);
    double* texeles = malloc(cantidad * 3 * sizeof *texeles);

    if (textura == NULL || texeles == NULL) {
        free(textura);
        free(texeles);
        fclose(archivo);
        return NULL;
    }

    // Cada texel: A, R, G, B (un byte cada uno). El alfa se ignora.
    for (size_t k = 0; k < cantidad; k++) {
        unsigned char pixel[4];

        if (fread(pixel, 1, sizeof(pixel), archivo) != sizeof(pixel)) {
            free(textura);
            free(texeles);
            fclose(archivo);
            return NULL;
        }

        texeles[3 * k]     = pixel[1] / 255.0;
        texeles[3 * k + 1] = pixel[2] / 255.0;
        texeles[3 * k + 2] = pixel[3] / 255.0;
    }

    fclose(archivo);

    textura->THres = ancho;
    textura->TVres = alto;
    textura->texeles = texeles;
    return textura;
}

void textura_liberar(Textura* textura) {
    if (textura == NULL) {
        return;
    }

    free(textura->texeles);
    free(textura);
}
