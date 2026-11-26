#include "poligonos.h"
#include <stdlib.h>
#include <math.h>


Polygon* create_ellipse(int id, Vector foco1, Vector foco2, double R, Vector normal, RGB color, double Kd, double Ka, double Kn, double Ks, int n_reflejos, double O1, double O2, double O3){
	// Normalizar N
	double L = sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
	if (L < EPSILON) {
		return NULL;
	}

	double A = normal.x / L;
	double B = normal.y / L;
	double C = normal.z / L;

	// Distancia entre focos
	double fx = foco2.x - foco1.x;
	double fy = foco2.y - foco1.y;
	double fz = foco2.z - foco1.z;
	double dist_focos = sqrt(fx * fx + fy * fy + fz * fz);

	
	if (R <= dist_focos) {
		return NULL;
	}

	//  N . (F2 - F1) = 0
	if (fabs(A * fx + B * fy + C * fz) > EPSILON * fmax(1.0, dist_focos)) {
		return NULL;
	}

	Polygon* obj = malloc(sizeof *obj);
	EllipseData* ellipse = malloc(sizeof *ellipse);
	if (!obj || !ellipse) {
		free(obj);
		free(ellipse);
		return NULL;
	}

	ellipse->foco1 = foco1;
	ellipse->foco2 = foco2;
	ellipse->R = R;
	ellipse->A = A;
	ellipse->B = B;
	ellipse->C = C;

	// D = -(N . F1)
	ellipse->D = -(A * foco1.x + B * foco1.y + C * foco1.z);

	obj->id = id;
	obj->color = color;
	obj->next_p = NULL;
	obj->private_data = ellipse;
	obj->calculate_intersection = ellipse_intersect;
	obj->calculate_normal = normal_ellipse;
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

int ellipse_intersect(void* private_data, const Ray* ray, Intersection* intersection){
	EllipseData* ellipse = (EllipseData*)private_data;

	
	double denom = ellipse->A * ray->rayo.x + ellipse->B * ray->rayo.y + ellipse->C * ray->rayo.z;

	if (fabs(denom) < EPSILON) {
		return 0;
	}

	double t = -(ellipse->A * ray->origin.x + ellipse->B * ray->origin.y + ellipse->C * ray->origin.z + ellipse->D) / denom;

	if (t <= EPSILON) {
		return 0;
	}

	Vector P;
	P.x = ray->origin.x + t * ray->rayo.x;
	P.y = ray->origin.y + t * ray->rayo.y;
	P.z = ray->origin.z + t * ray->rayo.z;

	
	double dx1 = P.x - ellipse->foco1.x;
	double dy1 = P.y - ellipse->foco1.y;
	double dz1 = P.z - ellipse->foco1.z;
	double d1 = sqrt(dx1 * dx1 + dy1 * dy1 + dz1 * dz1);

	double dx2 = P.x - ellipse->foco2.x;
	double dy2 = P.y - ellipse->foco2.y;
	double dz2 = P.z - ellipse->foco2.z;
	double d2 = sqrt(dx2 * dx2 + dy2 * dy2 + dz2 * dz2);

	if (d1 + d2 > ellipse->R) {
		return 0;
	}

	intersection->t = t;
	intersection->point = P;

	return 1;
}

Vector normal_ellipse(Vector* point, void* private_data){
	(void)point;
	EllipseData* ellipse = (EllipseData*)private_data;
	Vector normal = {ellipse->A, ellipse->B, ellipse->C};
	return normal;
}
