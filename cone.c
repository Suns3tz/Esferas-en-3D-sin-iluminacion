#include "poligonos.h"
#include <float.h>
#include <math.h>
#include <stdlib.h>

static double punto(Vector a, Vector b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Componente de v perpendicular al eje unitario Q.
static Vector perpendicular(Vector v, Vector Q, double proyeccion) {
    return (Vector){
        v.x - proyeccion * Q.x,
        v.y - proyeccion * Q.y,
        v.z - proyeccion * Q.z
    };
}

Polygon* create_cone(int id, Vector vertice, Vector Q,
                     double m, double n, double b, double f,
                     RGB color, double Kd, double Ka, double Kn, double Ks,
                     int n_reflejos, double O1, double O2, double O3) {
    double longitud = hypot(hypot(Q.x, Q.y), Q.z);

    if (!(longitud > 0.0 && m > 0.0 && n > 0.0 && b >= 0.0 && f > b)) {
        return NULL;
    }

    ConeData* cono = malloc(sizeof *cono);
    Polygon* obj = malloc(sizeof *obj);

    if (!cono || !obj) {
        free(cono);
        free(obj);
        return NULL;
    }

    *cono = (ConeData){
        .vertice = vertice,
        .Q = {Q.x / longitud, Q.y / longitud, Q.z / longitud},
        .pendiente = n / m,
        .b = b,
        .f = f
    };

    *obj = (Polygon){
        .id = id,
        .color = color,
        .next_p = NULL,
        .light_kd = Kd,
        .light_ka = Ka,
        .light_kn = Kn,
        .light_ks = Ks,
        .N_rec = n_reflejos,
        .O1 = O1,
        .O2 = O2,
        .O3 = O3,
        .private_data = cono,
        .calculate_intersection = cone_intersect,
        .calculate_normal = normal_cone,
        .free_data = free
    };

    return obj;
}

int cone_intersect(void* private_data, const Ray* ray, Intersection* intersection) {
    const ConeData* cono = private_data;
    Vector D = ray->rayo;
    Vector origen_relativo = {
        ray->origin.x - cono->vertice.x,
        ray->origin.y - cono->vertice.y,
        ray->origin.z - cono->vertice.z
    };

    // Altura sobre el eje en cualquier punto del rayo: d(t) = d0 + t*dd.
    double d0 = punto(origen_relativo, cono->Q);
    double dd = punto(D, cono->Q);

    // Desplazamiento perpendicular al eje: r(t) = r0 + t*rd.
    Vector r0 = perpendicular(origen_relativo, cono->Q, d0);
    Vector rd = perpendicular(D, cono->Q, dd);

    // Expandir |r0 + t*rd|^2 - k^2*(d0 + t*dd)^2 = 0.
    double k2 = cono->pendiente * cono->pendiente;
    double rd2 = punto(rd, rd);
    double a = rd2 - k2 * dd * dd;
    double b_quad = 2.0 * (punto(r0, rd) - k2 * d0 * dd);
    double c = punto(r0, r0) - k2 * d0 * d0;

    double candidatos[2];
    int cantidad;

    // Si el término cuadrático se cancela, todavía puede haber un impacto.
    double tol_a = 16.0 * DBL_EPSILON * (rd2 + k2 * dd * dd);
    if (fabs(a) <= tol_a) {
        if (b_quad == 0.0) return 0;
        candidatos[0] = -c / b_quad;
        cantidad = 1;
    } else {
        double disc = b_quad * b_quad - 4.0 * a * c;
        double tol_disc = 16.0 * DBL_EPSILON *
                          (b_quad * b_quad + fabs(4.0 * a * c));

        if (disc < -tol_disc) return 0;

        if (fabs(disc) <= tol_disc) {
            candidatos[0] = -b_quad / (2.0 * a);
            cantidad = 1;
        } else {
            // Forma que evita restar dos números casi iguales.
            double q = -0.5 * (b_quad + copysign(sqrt(disc), b_quad));
            candidatos[0] = q / a;
            candidatos[1] = c / q;
            cantidad = 2;
        }
    }

    double mejor_t = INFINITY;
    for (int i = 0; i < cantidad; i++) {
        double t = candidatos[i];
        double altura = d0 + t * dd;

        if (t > EPSILON && t < mejor_t &&
            altura >= cono->b && altura <= cono->f) {
            mejor_t = t;
        }
    }

    if (!isfinite(mejor_t)) return 0;

    intersection->t = mejor_t;
    intersection->point = (Vector){
        ray->origin.x + mejor_t * D.x,
        ray->origin.y + mejor_t * D.y,
        ray->origin.z + mejor_t * D.z
    };
    return 1;
}

Vector normal_cone(Vector* point, void* private_data) {
    const ConeData* cono = private_data;
    Vector v = {
        point->x - cono->vertice.x,
        point->y - cono->vertice.y,
        point->z - cono->vertice.z
    };

    double altura = punto(v, cono->Q);
    Vector radial = perpendicular(v, cono->Q, altura);

    // La inclinación de la pared aporta una componente en dirección -Q.
    double ajuste = cono->pendiente * cono->pendiente * altura;
    Vector normal = {
        radial.x - ajuste * cono->Q.x,
        radial.y - ajuste * cono->Q.y,
        radial.z - ajuste * cono->Q.z
    };

    double longitud = hypot(hypot(normal.x, normal.y), normal.z);
    if (longitud == 0.0) {
        // En la punta exacta no hay una normal única. Usamos -Q por convenio.
        return (Vector){-cono->Q.x, -cono->Q.y, -cono->Q.z};
    }

    return (Vector){
        normal.x / longitud,
        normal.y / longitud,
        normal.z / longitud
    };
}