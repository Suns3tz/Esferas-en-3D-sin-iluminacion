#ifndef POLYGON_H
#define POLYGON_H

#include "imagen_avs.h"   // tipo Textura

#define EPSILON 0.0005

// Declaración adelantada porque Polygon se referencia a sí mismo
typedef struct Polygon Polygon;

typedef struct {
	double R;
	double G;
	double B;
} RGB;

typedef struct {
	double x;
	double y; 
	double z;
} Vector;

typedef struct {
	Vector origin;
	Vector destiny;
	Vector rayo;
} Ray;

typedef struct {
	double t;
	Polygon* object;
	Vector point;
	Vector object_point;
} Intersection;

struct Polygon {
    int id;
    RGB color;
    Polygon* next_p;
    double light_kd; 
    double light_ka;
    double light_kn;
    double light_ks;
	int N_rec;
	double O1;
	double O2;
	double O3;
    void* private_data;
    int (*calculate_intersection)(
        void* private_data,
        const Ray* ray,
        Intersection* intersection
    );
    Vector (*calculate_normal)(
    Vector* point,
    void* private_data);
    void (*free_data)(void* private_data);
    int* cuts;          // ids de los planos de corte
    int N_cuts;         // cuantos planos de corte tiene 
    Textura* texture;   // textura del objeto (NULL = usa su color base)
};


typedef struct {
	double A, B, C, D;
} CutPlane;

typedef struct {
	double light_Ip;
	Vector PoL;
	double c1;
	double c2;
	double c3;
} Light;

typedef struct {
	double light_amb;
	Polygon* head;
	Light** lights;
	int N_lights;
	CutPlane* planes;   
	int N_planes;
	Textura** textures;   // texturas cargadas en RAM (indice = id de TEXTURE)
	int N_textures;
	int Count;
} Scene;

typedef struct{
	double radio;
	Vector center;
} Sphere;

typedef struct{
	double radio;
	Vector Q;
	Vector base;
	double b;
	double f;
} CylinderData;

typedef struct{
	int n;              
	Vector* vertices;   
	double A, B, C, D;  
	int ignored_axis;           // coordenada eliminada 0 = x, 1 = y, 2 = z
	double* u;
	double* v;
	// Textura: rectangulo desde la esquina base (se calcula en tiempo de carga)
	Vector tex_P0;              // esquina base (x0, y0, z0)
	Vector tex_U;               // vector unitario a lo ancho
	Vector tex_V;               // vector unitario a lo alto
	double tex_w;               // ancho del rectangulo
	double tex_h;               // alto del rectangulo
} PolygonData;

typedef struct{
	Vector center;
	double radio;
	double A, B, C, D;
	// Textura: rectangulo que encierra al disco (se calcula en tiempo de carga)
	Vector tex_d1;      // vector unitario a lo ancho (en el plano)
	Vector tex_d2;      // vector unitario a lo alto (en el plano)
} DiskData;

typedef struct{
	Vector foco1;
	Vector foco2;
	double R;           
	double A, B, C, D;  
	// Textura: rectangulo que encierra a la elipse (se calcula en tiempo de carga)
	Vector tex_C;       // centro (punto medio entre los focos)
	Vector tex_d1;      // vector unitario a lo ancho (uno de los ejes de la elipse)
	Vector tex_d2;      // vector unitario a lo alto (el eje que apunta mas hacia arriba)
	double tex_a;       // semieje a lo ancho
	double tex_b;       // semieje a lo alto
} EllipseData;

typedef struct {
    Vector vertice;
    Vector Q;
    double pendiente;
    double b;
    double f;
} ConeData;

int sphere_intersect
	(void* private_data, 
	const Ray* ray, 
	Intersection* intersection);
	
Vector normal_sphere(Vector* point, void* private_data);


Polygon* create_sphere(int id, Vector center, double radio, RGB color, double Kd, double Ka, double Kn, double Ks, int n_reflejos, double O1, double O2, double O3);

int polygon_intersect
	(void* private_data,
	const Ray* ray,
	Intersection* intersection);

Vector normal_polygon(Vector* point, void* private_data);

// Texel de la textura en el punto del poligono
RGB polygon_texel(Vector* point, void* private_data, Textura* textura);

// Texel de la textura en las coordenadas (u, v) entre 0 y 1 (u: ancho, v: alto desde abajo)
RGB texel_uv(Textura* textura, double u, double v);

Polygon* create_polygon(int id, Vector* vertices, int n, RGB color, double Kd, double Ka, double Kn, double Ks, int n_reflejos, double O1, double O2, double O3);

Polygon* create_cylinder(int id, Vector base, Vector Q, double radio, double b, double f,
                         RGB color, double Kd, double Ka, double Kn, double Ks,
                         int n_reflejos, double O1, double O2, double O3);

int cylinder_intersect(void* private_data, const Ray* ray, Intersection* intersection);

Vector normal_cylinder(Vector* point, void* private_data);

Polygon* create_cone(int id, Vector vertice, Vector Q,
                     double m, double n, double b, double f,
                     RGB color, double Kd, double Ka, double Kn, double Ks,
                     int n_reflejos, double O1, double O2, double O3);

int cone_intersect(void* private_data, const Ray* ray, Intersection* intersection);

Vector normal_cone(Vector* point, void* private_data);

int disk_intersect
	(void* private_data,
	const Ray* ray,
	Intersection* intersection);

Vector normal_disk(Vector* point, void* private_data);

RGB disk_texel(Vector* point, void* private_data, Textura* textura);

Polygon* create_disk(int id, Vector center, double radio, Vector normal,
                     RGB color, double Kd, double Ka, double Kn, double Ks,
                     int n_reflejos, double O1, double O2, double O3);

int ellipse_intersect
	(void* private_data,
	const Ray* ray,
	Intersection* intersection);

Vector normal_ellipse(Vector* point, void* private_data);

RGB ellipse_texel(Vector* point, void* private_data, Textura* textura);

Polygon* create_ellipse(int id, Vector foco1, Vector foco2, double R,
                        Vector normal, RGB color,
                        double Kd, double Ka, double Kn, double Ks,
                        int n_reflejos, double O1, double O2, double O3);

#endif
