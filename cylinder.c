#include "poligonos.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

Polygon* create_cylinder(int id, Vector base, Vector Q, double radio, double b, double f,
                         RGB color, double Kd, double Ka, double Kn, double Ks,
                         int n_reflejos, double O1, double O2, double O3) {
    double len_q = sqrt(Q.x * Q.x + Q.y * Q.y + Q.z * Q.z);
    if (len_q < 1e-12 || radio <= 0.0) {
        return NULL;
    }

    CylinderData* data = (CylinderData*)malloc(sizeof(CylinderData));
    if (!data) return NULL;

    data->radio = radio;
    data->Q.x = Q.x / len_q;
    data->Q.y = Q.y / len_q;
    data->Q.z = Q.z / len_q;
    data->base = base;
    data->b = fmin(b, f);
    data->f = fmax(b, f);

    Polygon* obj = (Polygon*)malloc(sizeof(Polygon));
    if (!obj) {
        free(data);
        return NULL;
    }

    obj->id = id;
    obj->color = color;
    obj->next_p = NULL;
    obj->light_kd = Kd;
    obj->light_ka = Ka;
    obj->light_kn = Kn;
    obj->light_ks = Ks;
    obj->N_rec = n_reflejos;
    obj->O1 = O1;
    obj->O2 = O2;
    obj->O3 = O3;
    obj->private_data = data;
    obj->calculate_intersection = cylinder_intersect;
    obj->calculate_normal = normal_cylinder;
    obj->free_data = free;

    return obj;
}

int cylinder_intersect(void* private_data, const Ray* ray, Intersection* intersection) {
    CylinderData* cyl = (CylinderData*)private_data;

    double x0 = cyl->base.x;
    double y0 = cyl->base.y;
    double z0 = cyl->base.z;

    double xq = cyl->Q.x;
    double yq = cyl->Q.y;
    double zq = cyl->Q.z;

    double R = cyl->radio;

    double xe = ray->origin.x;
    double ye = ray->origin.y;
    double ze = ray->origin.z;

    double xd = ray->rayo.x;
    double yd = ray->rayo.y;
    double zd = ray->rayo.z;

    // d(t) = d0 + t * dd, donde d = [xq, yq, zq] * [x - x0, y - y0, z - z0]
    double d0 = xq * (xe - x0) + yq * (ye - y0) + zq * (ze - z0);
    double dd = xq * xd + yq * yd + zq * zd;

    // Vector desde el punto del rayo en t=0 hasta (xm0, ym0, zm0) y su variacion con t
    double rx0 = (xe - x0) - d0 * xq;
    double ry0 = (ye - y0) - d0 * yq;
    double rz0 = (ze - z0) - d0 * zq;

    double rxd = xd - dd * xq;
    double ryd = yd - dd * yq;
    double rzd = zd - dd * zq;

    // Ecuacion cuadratica a*t^2 + b_quad*t + c = 0
    double a = rxd * rxd + ryd * ryd + rzd * rzd;
    double b_quad = 2.0 * (rx0 * rxd + ry0 * ryd + rz0 * rzd);
    double c = (rx0 * rx0 + ry0 * ry0 + rz0 * rz0) - R * R;

    if (a < 1e-12) {
        return 0;
    }

    double disc = b_quad * b_quad - 4.0 * a * c;
    if (disc < 0.0) {
        return 0;
    }

    double sqrt_disc = sqrt(disc);
    double t_candidates[2] = {
        (-b_quad - sqrt_disc) / (2.0 * a),
        (-b_quad + sqrt_disc) / (2.0 * a)
    };

    double best_t = -1.0;

    for (int i = 0; i < 2; i++) {
        double t = t_candidates[i];
        if (t > EPSILON) {
            double d = d0 + t * dd;
            if (d >= cyl->b && d <= cyl->f) {
                if (best_t < 0.0 || t < best_t) {
                    best_t = t;
                }
            }
        }
    }

    if (best_t < 0.0) {
        return 0;
    }

    intersection->t = best_t;
    intersection->point.x = xe + best_t * xd;
    intersection->point.y = ye + best_t * yd;
    intersection->point.z = ze + best_t * zd;

    return 1;
}

Vector normal_cylinder(Vector* point, void* private_data) {
    CylinderData* cyl = (CylinderData*)private_data;

    double x0 = cyl->base.x;
    double y0 = cyl->base.y;
    double z0 = cyl->base.z;

    double xq = cyl->Q.x;
    double yq = cyl->Q.y;
    double zq = cyl->Q.z;

    double x = point->x;
    double y = point->y;
    double z = point->z;

    // d = [xq, yq, zq] * [x - x0, y - y0, z - z0]
    double d = xq * (x - x0) + yq * (y - y0) + zq * (z - z0);

    // Punto (xm, ym, zm) sobre el eje central a la altura de (x, y, z)
    double xm = x0 + d * xq;
    double ym = y0 + d * yq;
    double zm = z0 + d * zq;

    double nx = x - xm;
    double ny = y - ym;
    double nz = z - zm;

    double radio = cyl->radio;

    if (radio > EPSILON) {
        return (Vector){nx / radio, ny / radio, nz / radio};
    }

    return (Vector){0.0, 0.0, 1.0};
}