#ifndef POLYGON_H
#define POLYGON_H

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
} PolygonData;

typedef struct{
	Vector center;
	double radio;
	double A, B, C, D;
} DiskData;

typedef struct{
	Vector foco1;
	Vector foco2;
	double R;           
	double A, B, C, D;  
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

Polygon* create_disk(int id, Vector center, double radio, Vector normal,
                     RGB color, double Kd, double Ka, double Kn, double Ks,
                     int n_reflejos, double O1, double O2, double O3);

int ellipse_intersect
	(void* private_data,
	const Ray* ray,
	Intersection* intersection);

Vector normal_ellipse(Vector* point, void* private_data);

Polygon* create_ellipse(int id, Vector foco1, Vector foco2, double R,
                        Vector normal, RGB color,
                        double Kd, double Ka, double Kn, double Ks,
                        int n_reflejos, double O1, double O2, double O3);

#endif
