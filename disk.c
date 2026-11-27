#include "poligonos.h"
#include <stdlib.h>
#include <math.h>


Polygon* create_disk(int id, Vector center, double radio, Vector normal, RGB color, double Kd, double Ka, double Kn, double Ks, int n_reflejos, double O1, double O2, double O3){
	if (radio <= 0.0) {
		return NULL;
	}

	// Normalizar N
	double L = sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
	if (L < EPSILON) {
		return NULL;
	}

	Polygon* obj = malloc(sizeof *obj);
	DiskData* disk = malloc(sizeof *disk);
	if (!obj || !disk) {
		free(obj);
		free(disk);
		return NULL;
	}

	disk->center = center;
	disk->radio = radio;
	disk->A = normal.x / L;
	disk->B = normal.y / L;
	disk->C = normal.z / L;

	disk->D = -(disk->A * center.x + disk->B * center.y + disk->C * center.z);

	// Textura: d1 y d2 unitarios y perpendiculares en el plano del disco.
	// d2 (alto) = el eje y proyectado en el plano; si el disco es horizontal, el eje z.
	Vector N = {disk->A, disk->B, disk->C};
	Vector arriba = (fabs(N.y) < 0.99) ? (Vector){0, 1, 0} : (Vector){0, 0, 1};
	double p = arriba.x * N.x + arriba.y * N.y + arriba.z * N.z;
	Vector d2 = {arriba.x - p * N.x, arriba.y - p * N.y, arriba.z - p * N.z};
	double l2 = sqrt(d2.x * d2.x + d2.y * d2.y + d2.z * d2.z);
	d2.x /= l2; d2.y /= l2; d2.z /= l2;
	// d1 (ancho) = N x d2: visto desde el lado de la normal, d1 apunta a la derecha
	disk->tex_d1 = (Vector){N.y * d2.z - N.z * d2.y,
	                        N.z * d2.x - N.x * d2.z,
	                        N.x * d2.y - N.y * d2.x};
	disk->tex_d2 = d2;

	obj->id = id;
	obj->color = color;
	obj->next_p = NULL;
	obj->private_data = disk;
	obj->calculate_intersection = disk_intersect;
	obj->calculate_normal = normal_disk;
	obj->free_data = free;
	obj->light_ka = Ka;
	obj->light_kd = Kd;
	obj->light_kn = Kn;
	obj->light_ks = Ks;
	obj->N_rec = n_reflejos;
	obj->O1 = O1;
	obj->O2 = O2;
	obj->O3 = O3;
	return obj;
}

int disk_intersect(void* private_data, const Ray* ray, Intersection* intersection){
	DiskData* disk = (DiskData*)private_data;

	// Caso 1: rayo paralelo al plano, no hay interseccion
	double denom = disk->A * ray->rayo.x + disk->B * ray->rayo.y + disk->C * ray->rayo.z;

	if (fabs(denom) < EPSILON) {
		return 0;
	}

	double t = -(disk->A * ray->origin.x + disk->B * ray->origin.y + disk->C * ray->origin.z + disk->D) / denom;

	
	if (t <= EPSILON) {
		return 0;
	}

	Vector P;
	P.x = ray->origin.x + t * ray->rayo.x;
	P.y = ray->origin.y + t * ray->rayo.y;
	P.z = ray->origin.z + t * ray->rayo.z;

	// Caso 2: toca el plano,cae dentro del circulo?

	// |P - C|^2 <= R^2 
	double dx = P.x - disk->center.x;
	double dy = P.y - disk->center.y;
	double dz = P.z - disk->center.z;

	if (dx * dx + dy * dy + dz * dz > disk->radio * disk->radio) {
		return 0;
	}

	intersection->t = t;
	intersection->point = P;

	return 1;
}

Vector normal_disk(Vector* point, void* private_data){
	(void)point;
	DiskData* disk = (DiskData*)private_data;
	Vector normal = {disk->A, disk->B, disk->C};
	return normal;
}

// Texel en el punto del disco (mapeo plano: el disco encerrado en un cuadrado de 2R x 2R)
RGB disk_texel(Vector* point, void* private_data, Textura* textura){
	DiskData* disk = (DiskData*)private_data;

	// W = Pi - C
	double wx = point->x - disk->center.x;
	double wy = point->y - disk->center.y;
	double wz = point->z - disk->center.z;

	// u = (W . d1 + R) / 2R     v = (W . d2 + R) / 2R
	double u = (wx * disk->tex_d1.x + wy * disk->tex_d1.y + wz * disk->tex_d1.z + disk->radio) / (2.0 * disk->radio);
	double v = (wx * disk->tex_d2.x + wy * disk->tex_d2.y + wz * disk->tex_d2.z + disk->radio) / (2.0 * disk->radio);

	return texel_uv(textura, u, v);
}
