#include "poligonos.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>


Polygon* create_disk(int id, Vector center, double radio, Vector normal, RGB color, double Kd, double Ka, double Kn, double Ks){
	if (radio <= 0.0) {
		fprintf(stderr, "Disco %d: el radio debe ser positivo.\n", id);
		return NULL;
	}

	// Normalizar N
	double L = sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
	if (L < EPSILON) {
		fprintf(stderr, "Disco %d: la normal no puede ser nula.\n", id);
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
