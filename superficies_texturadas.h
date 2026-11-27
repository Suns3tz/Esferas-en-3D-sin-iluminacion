#ifndef SUPERFICIES_TEXTURADAS_H
#define SUPERFICIES_TEXTURADAS_H

#include "poligonos.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const double PI_UV = 3.14159265358979323846;

static Vector diferencia_uv(Vector p, Vector origen) {
    return (Vector){p.x-origen.x, p.y-origen.y, p.z-origen.z};
}

static double producto_uv(Vector a, Vector b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}

static Vector cruz_uv(Vector a, Vector b) {
    return (Vector){a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}

static Vector unitario_uv(Vector p) {
    double l = hypot(hypot(p.x, p.z), p.y);
    if (l == 0) return (Vector){0,0,0};
    return (Vector){p.x/l, p.y/l, p.z/l};
}

static double vuelta_uv(double x, double z) {
    if (x == 0 && z == 0) return 0;
    double u = atan2(z,x) / (2*PI_UV);
    return u - floor(u);
}

static RGB textura_esfera(Vector p, const Sphere* esfera, Textura* tex) {
    Vector w = diferencia_uv(p, esfera->center);
    double latitud = atan2(w.y, hypot(w.x, w.z));
    return texel_uv(tex, vuelta_uv(w.x,w.z), 0.5 + latitud/PI_UV);
}

// Q es el eje de la figura. El intervalo [b,f] usa distancias sobre ese eje.
static RGB textura_lateral(Vector p, Vector origen, Vector Q, double b,
                           double f, Textura* tex) {
    Q = unitario_uv(Q);
    Vector referencia = fabs(Q.x) < 0.9 ? (Vector){1,0,0} : (Vector){0,0,1};
    Vector tangente = unitario_uv(cruz_uv(referencia,Q));
    Vector inicio = cruz_uv(Q,tangente);
    Vector w = diferencia_uv(p,origen);
    double altura = producto_uv(w,Q);
    double u = vuelta_uv(producto_uv(w,inicio),producto_uv(w,tangente));
    double v = f != b ? (altura-b)/(f-b) : 0;
    return texel_uv(tex,u,v);
}

// Coordenadas locales respecto al origen de la cuadrica.
// F(x,y,z) = Ax²+By²+Cz²+Dxy+Exz+Fyz+Gx+Hy+Iz+J
typedef struct {
    Vector origen;
    double A,B,C,D,E,F,G,H,I,J;
    double periodo;
} Cuadrica;

static double termino_segundo(const Cuadrica* s, Vector w) {
    return s->A*w.x*w.x + s->B*w.y*w.y + s->C*w.z*w.z
         + s->D*w.x*w.y + s->E*w.x*w.z + s->F*w.y*w.z;
}

static Vector gradiente(const Cuadrica* s, Vector w) {
    return (Vector){2*s->A*w.x + s->D*w.y + s->E*w.z + s->G,
                    2*s->B*w.y + s->D*w.x + s->F*w.z + s->H,
                    2*s->C*w.z + s->E*w.x + s->F*w.y + s->I};
}

static int interseccion_cuadrica(void* datos, const Ray* ray, Intersection* hit) {
    const Cuadrica* s = datos;
    Vector w = diferencia_uv(ray->origin,s->origen);
    Vector d = ray->rayo;
    double a = termino_segundo(s,d);
    double b = producto_uv(gradiente(s,w),d);
    double c = termino_segundo(s,w) + s->G*w.x + s->H*w.y + s->I*w.z + s->J;
    double t;
    if (a == 0) {
        if (b == 0) return 0;
        t = -c/b;
    } else {
        double disc = fma(-4*a,c,b*b);
        if (disc < 0) return 0;
        if (disc == 0) {
            t = -0.5*b/a;
        } else {
            double q = -0.5*(b + copysign(sqrt(disc),b));
            double t1 = q/a, t2 = c/q;
            t = fmin(t1,t2);
            if (t <= EPSILON) t = fmax(t1,t2);
        }
    }
    if (!isfinite(t) || t <= EPSILON) return 0;
    hit->t = t;
    hit->point = (Vector){ray->origin.x+t*d.x,ray->origin.y+t*d.y,ray->origin.z+t*d.z};
    return 1;
}

static Vector normal_cuadrica(Vector* p, void* datos) {
    const Cuadrica* s = datos;
    return unitario_uv(gradiente(s,diferencia_uv(*p,s->origen)));
}

// Proyeccion por eje dominante. Un periodo equivale a una copia de la imagen.
static RGB textura_cuadrica(Vector p, const Cuadrica* s, Textura* tex) {
    Vector w = diferencia_uv(p,s->origen);
    Vector n = gradiente(s,w);
    double u,v;
    if (fabs(n.x) >= fabs(n.y) && fabs(n.x) >= fabs(n.z)) {
        u = w.z; v = w.y;
    } else if (fabs(n.y) >= fabs(n.z)) {
        u = w.x; v = w.z;
    } else {
        u = w.x; v = w.y;
    }
    u /= s->periodo;
    v /= s->periodo;
    return texel_uv(tex,u-floor(u),v-floor(v));
}

static Polygon* leer_cuadrica(int id, const char* linea) {
    Cuadrica s;
    Polygon material = {0};
    int campos = sscanf(linea,
        "%*s %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf"
        " %lf %lf %lf %lf %lf %lf %lf %d %lf %lf %lf",
        &s.origen.x,&s.origen.y,&s.origen.z,
        &s.A,&s.B,&s.C,&s.D,&s.E,&s.F,&s.G,&s.H,&s.I,&s.J,&s.periodo,
        &material.color.R,&material.color.G,&material.color.B,
        &material.light_kd,&material.light_ka,&material.light_kn,&material.light_ks,
        &material.N_rec,&material.O1,&material.O2,&material.O3);
    if (campos < 24 || !(s.periodo > 0) || !isfinite(s.periodo)) return NULL;
    Polygon* obj = malloc(sizeof *obj);
    Cuadrica* datos = malloc(sizeof *datos);
    if (!obj || !datos) {
        free(obj);
        free(datos);
        return NULL;
    }
    *datos = s;
    *obj = material;
    obj->id = id;
    obj->private_data = datos;
    obj->calculate_intersection = interseccion_cuadrica;
    obj->calculate_normal = normal_cuadrica;
    obj->free_data = free;
    return obj;
}

#endif