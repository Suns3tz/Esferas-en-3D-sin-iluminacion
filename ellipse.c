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

	// Textura: centro, semiejes y d1, d2 unitarios y perpendiculares en el plano
	// (el rectangulo que encierra a la elipse mide 2a x 2b).
	// R es la suma de distancias a los focos = 2a. La distancia entre focos es 2c.
	double a = R / 2.0;
	double c = dist_focos / 2.0;
	ellipse->tex_C = (Vector){(foco1.x + foco2.x) / 2.0,
	                          (foco1.y + foco2.y) / 2.0,
	                          (foco1.z + foco2.z) / 2.0};
	// Ejes de la elipse: el mayor va del foco 1 al foco 2, el menor es N x mayor
	Vector mayor;
	if (dist_focos > EPSILON) {
		mayor = (Vector){fx / dist_focos, fy / dist_focos, fz / dist_focos};
	} else {
		// Focos iguales (es un circulo): cualquier direccion del plano sirve
		Vector t = (fabs(A) < 0.9) ? (Vector){1, 0, 0} : (Vector){0, 1, 0};
		double p = t.x * A + t.y * B + t.z * C;
		mayor = (Vector){t.x - p * A, t.y - p * B, t.z - p * C};
		double lm = sqrt(mayor.x * mayor.x + mayor.y * mayor.y + mayor.z * mayor.z);
		mayor.x /= lm; mayor.y /= lm; mayor.z /= lm;
	}
	Vector menor = {B * mayor.z - C * mayor.y,
	                C * mayor.x - A * mayor.z,
	                A * mayor.y - B * mayor.x};

	// d2 (alto de la imagen) = el eje que apunte mas hacia arriba (eje y;
	// si la elipse es horizontal, el eje z), igual que en el disco
	Vector arriba = (fabs(B) < 0.99) ? (Vector){0, 1, 0} : (Vector){0, 0, 1};
	double pm = mayor.x * arriba.x + mayor.y * arriba.y + mayor.z * arriba.z;
	double pn = menor.x * arriba.x + menor.y * arriba.y + menor.z * arriba.z;
	Vector d2;
	if (fabs(pm) > fabs(pn)) {
		d2 = (pm >= 0) ? mayor : (Vector){-mayor.x, -mayor.y, -mayor.z};
		ellipse->tex_b = a;                       // alto = eje mayor
		ellipse->tex_a = sqrt(a * a - c * c);     // ancho = eje menor
	} else {
		d2 = (pn >= 0) ? menor : (Vector){-menor.x, -menor.y, -menor.z};
		ellipse->tex_a = a;                       // ancho = eje mayor
		ellipse->tex_b = sqrt(a * a - c * c);     // alto = eje menor
	}
	// d1 (ancho) = N x d2: visto desde el lado de la normal, d1 apunta a la derecha
	ellipse->tex_d2 = d2;
	ellipse->tex_d1 = (Vector){B * d2.z - C * d2.y,
	                           C * d2.x - A * d2.z,
	                           A * d2.y - B * d2.x};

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

// Texel en el punto de la elipse (mapeo plano: la elipse encerrada en un rectangulo de 2a x 2b)
RGB ellipse_texel(Vector* point, void* private_data, Textura* textura){
	EllipseData* ellipse = (EllipseData*)private_data;

	// W = Pi - C
	double wx = point->x - ellipse->tex_C.x;
	double wy = point->y - ellipse->tex_C.y;
	double wz = point->z - ellipse->tex_C.z;

	// u = (W . d1 + a) / 2a     v = (W . d2 + b) / 2b
	double u = (wx * ellipse->tex_d1.x + wy * ellipse->tex_d1.y + wz * ellipse->tex_d1.z + ellipse->tex_a) / (2.0 * ellipse->tex_a);
	double v = (wx * ellipse->tex_d2.x + wy * ellipse->tex_d2.y + wz * ellipse->tex_d2.z + ellipse->tex_b) / (2.0 * ellipse->tex_b);

	return texel_uv(textura, u, v);
}
