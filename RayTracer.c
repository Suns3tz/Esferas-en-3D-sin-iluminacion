#include "poligonos.h"
#include "imagen_avs.h"
#include "superficies_texturadas.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdint.h>

int WIDTH = 0;
int HEIGHT = 0;

RGB background = {0.0, 0.0, 0.0};
Vector eye = {0.0, 0.0, 0.0};

// Para antialiasing:
//Nivel 1: 3 x 3 puntos. Nivel 3: hasta 9 x 9 puntos por pixel.
#define AA_NIVEL_MAX 3
#define AA_UMBRAL 0.10
#define AA_PASOS (1 << AA_NIVEL_MAX)

// Prototipos
Scene* create_scene();
void scene_add_object(Scene* scene, Polygon* obj);
Intersection* First_Intersection(Vector* a, Vector* b, Scene* scene);
RGB* De_Que_Color(Vector a, Vector b, Scene* scene, int rebotes);

// Texel de la textura del objeto en el punto, segun la figura
static RGB color_textura(Polygon* obj, Vector* punto){
	if (obj->calculate_intersection == polygon_intersect) {
		return polygon_texel(punto, obj->private_data, obj->texture);
	}
	if (obj->calculate_intersection == disk_intersect) {
		return disk_texel(punto, obj->private_data, obj->texture);
	}
	if (obj->calculate_intersection == ellipse_intersect) {
		return ellipse_texel(punto, obj->private_data, obj->texture);
	}
	if (obj->calculate_intersection == sphere_intersect)
		return textura_esfera(*punto, obj->private_data, obj->texture);
	if (obj->calculate_intersection == cylinder_intersect) {
		CylinderData* c = obj->private_data;
		return textura_lateral(*punto, c->base, c->Q, c->b, c->f, obj->texture);
	}
	if (obj->calculate_intersection == cone_intersect) {
		ConeData* c = obj->private_data;
		return textura_lateral(*punto, c->vertice, c->Q, c->b, c->f, obj->texture);
	}
	if (obj->calculate_intersection == interseccion_cuadrica)
		return textura_cuadrica(*punto, obj->private_data, obj->texture);
	return obj->color;
}

// Carga el .avs a memoria y lo guarda en la posicion id de la tabla de texturas
static int agregar_textura(Scene* scene, int id, const char* archivo){
	if (id < 0) {
		return 0;
	}

	Textura* textura = avs_leer(archivo);
	if (!textura) {
		fprintf(stderr, "No se pudo leer la textura %s\n", archivo);
		return 0;
	}

	if (id >= scene->N_textures) {
		Textura** nuevas = realloc(scene->textures, (id + 1) * sizeof(Textura*));
		if (!nuevas) {
			textura_liberar(textura);
			return 0;
		}
		// Los ids que no se definan quedan en NULL (color base)
		for (int k = scene->N_textures; k <= id; k++) {
			nuevas[k] = NULL;
		}
		scene->textures = nuevas;
		scene->N_textures = id + 1;
	}

	if (scene->textures[id]) {
		for (Polygon* obj = scene->head; obj; obj = obj->next_p) {
			if (obj->texture == scene->textures[id]) obj->texture = textura;
		}
	}
	textura_liberar(scene->textures[id]);   // si se repite el id, queda la ultima
	scene->textures[id] = textura;
	return 1;
}

static int agregar_plano(Scene* scene, int id, double A, double B, double C, double D){
	double L = sqrt(A * A + B * B + C * C);
	if (id < 0 || L < EPSILON) {
		return 0;
	}

	if (id >= scene->N_planes) {
		CutPlane* nuevos = realloc(scene->planes, (id + 1) * sizeof(CutPlane));
		if (!nuevos) return 0;
		// Los ids que no se definan quedan en 0, que no corta nada
		for (int k = scene->N_planes; k <= id; k++) {
			nuevos[k] = (CutPlane){0.0, 0.0, 0.0, 0.0};
		}
		scene->planes = nuevos;
		scene->N_planes = id + 1;
	}

	scene->planes[id] = (CutPlane){A / L, B / L, C / L, D / L};
	return 1;
}

// Lee los CUTS y le asigna esos planos al objeto
static void leer_cortes(Scene* scene, Polygon* obj, const char* line){
	int n, leidos;
	if (sscanf(line, "%*s %d%n", &n, &leidos) != 1 || n <= 0) {
		return;
	}
	line += leidos;

	int* cuts = realloc(obj->cuts, (obj->N_cuts + n) * sizeof(int));
	if (!cuts) return;
	obj->cuts = cuts;

	for (int k = 0; k < n; k++) {
		int id;
		if (sscanf(line, "%d%n", &id, &leidos) != 1) {
			break;              
		}
		line += leidos;

		if (id < 0 || id >= scene->N_planes) {
			continue;           
		}
		obj->cuts[obj->N_cuts++] = id;
	}
}

Scene* load_scene(const char* file_name){
	FILE* file = fopen(file_name, "r");
	if (!file) {
		printf("Error al abrir el archivo de la escena. \n");
		return NULL;
	}
	
	Scene* scene = create_scene();
	
	char line[2048];
	Polygon* ultimo = NULL;   
	while(fgets(line, sizeof(line), file)){
		if(line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;

		char keyword[32];
		if (sscanf(line, "%31s", keyword) != 1) continue;
		int count_antes = scene->Count;
		if (strcmp(keyword, "CUTS") != 0 && strcmp(keyword, "TEX") != 0) {
			ultimo = NULL;    // CUTS y TEX aplican al objeto de la linea anterior
		}

		if(strcmp(keyword, "RES") == 0){
			sscanf(line, "%*s %d %d",&WIDTH,&HEIGHT);
		}
		else if(strcmp(keyword, "EYE") == 0){
			sscanf(line, "%*s %lf %lf %lf", &eye.x, &eye.y, &eye.z);
		}
		else if(strcmp(keyword, "BACKGROUND") == 0){
			sscanf(line, "%*s %lf %lf %lf", &background.R, &background.G, &background.B);
		}
		else if(strcmp(keyword, "LIGHT_AMB") == 0){
			sscanf(line, "%*s %lf", &scene->light_amb);
		}
		else if(strcmp(keyword, "LIGHT") == 0){
			double x, y, z, ip, c1, c2, c3;
			sscanf(line, "%*s %lf %lf %lf %lf %lf %lf %lf", &x, &y, &z, &ip, &c1, &c2, &c3);
			scene->N_lights++;
			scene->lights = (Light**)realloc(scene->lights, scene->N_lights * sizeof(Light*));
			scene->lights[scene->N_lights - 1] = (Light*)malloc(sizeof(Light));
			scene->lights[scene->N_lights - 1]->PoL = (Vector){x , y, z};
			scene->lights[scene->N_lights - 1]->light_Ip = ip;
			scene->lights[scene->N_lights - 1]->c1 = c1;
			scene->lights[scene->N_lights - 1]->c2 = c2;
			scene->lights[scene->N_lights - 1]->c3 = c3;
		}
		else if(strcmp(keyword, "SPHERE") == 0){
			double x, y, z, radio, r, g, b, Kd, Ka, Kn, Ks, O1, O2;
			double O3 = 0.0;
			int n_reflejos;
			sscanf(line, "%*s %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %d %lf %lf %lf", &x, &y, &z, &radio, &r, &g, &b, &Kd, &Ka, &Kn, &Ks, &n_reflejos, &O1, &O2, &O3 );
			
			Polygon* obj = create_sphere(scene->Count + 1, (Vector){x, y, z}, radio, (RGB){r, g, b}, Kd, Ka, Kn, Ks, n_reflejos, O1, O2, O3);
			if(obj){
				scene_add_object(scene, obj);
			}
		}
		else if (strcmp(keyword, "DISK") == 0) {
			Vector center, normal;
			RGB color;
			double radio, Kd, Ka, Kn, Ks;
			int n_reflejos = 0;
			double O1 = 1.0, O2 = 0.0, O3 = 0.0;

			int parsed = sscanf(line, "%*s %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %d %lf %lf %lf",
				&center.x, &center.y, &center.z, &radio, &normal.x, &normal.y, &normal.z,
				&color.R, &color.G, &color.B, &Kd, &Ka, &Kn, &Ks, &n_reflejos, &O1, &O2, &O3);

			if (parsed != 14 && parsed != 17 && parsed != 18) {
				continue;
			}

			Polygon* obj = create_disk(scene->Count + 1, center, radio, normal,
									color, Kd, Ka, Kn, Ks, n_reflejos, O1, O2, O3);
			if (obj) {
				scene_add_object(scene, obj);
			}
		}
		else if (strcmp(keyword, "ELLIPSE") == 0) {
			Vector foco1, foco2, normal;
			RGB color;
			double R, Kd, Ka, Kn, Ks;
			int n_reflejos = 0;
			double O1 = 1.0, O2 = 0.0, O3 = 0.0;

			int parsed = sscanf(line, "%*s %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %d %lf %lf %lf",
				&foco1.x, &foco1.y, &foco1.z, &foco2.x, &foco2.y, &foco2.z, &R,
				&normal.x, &normal.y, &normal.z, &color.R, &color.G, &color.B,
				&Kd, &Ka, &Kn, &Ks, &n_reflejos, &O1, &O2, &O3);

			if (parsed != 17 && parsed != 20 && parsed != 21) {
				continue;
			}

			Polygon* obj = create_ellipse(scene->Count + 1, foco1, foco2, R,
										normal, color, Kd, Ka, Kn, Ks, n_reflejos, O1, O2, O3);
			if (obj) {
				scene_add_object(scene, obj);
			}
		}
		else if(strcmp(keyword, "POLYGON") == 0){
			double r, g, b, Kd, Ka, Kn, Ks, O1, O2;
			int n;
			int n_reflejos;
			double O3 = 0.0;
			sscanf(line, "%*s %lf %lf %lf %lf %lf %lf %lf %d %d %lf %lf %lf", &r, &g, &b, &Kd, &Ka, &Kn, &Ks,  &n, &n_reflejos, &O1, &O2, &O3 );

			Vector* vertices = (Vector*)malloc(n * sizeof(Vector));
			if(!vertices) continue;

			
			for(int k = 0; k < n && fgets(line, sizeof(line), file); k++){
				sscanf(line, "%*s %lf %lf %lf", &vertices[k].x, &vertices[k].y, &vertices[k].z);
			}

			Polygon* obj = create_polygon(scene->Count + 1, vertices, n, (RGB){r, g, b}, Kd, Ka, Kn, Ks, n_reflejos, O1, O2, O3);
			if(obj){
				scene_add_object(scene, obj);
			}
			free(vertices);
		}
		else if(strcmp(keyword, "CYLINDER") == 0){
			double r, g, b_col, Kd, Ka, Kn, Ks, O1, O2;
			double bx, by, bz;
			double qx, qy, qz;
			double radio, b_lim, f_lim;
			int n_reflejos;
			double O3 = 0.0;

			int parsed = sscanf(line, "%*s %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %d %lf %lf %lf",
			                    &bx, &by, &bz,
			                    &qx, &qy, &qz,
			                    &radio, &b_lim, &f_lim,
			                    &r, &g, &b_col,
			                    &Kd, &Ka, &Kn, &Ks,
			                    &n_reflejos, &O1, &O2, &O3);

			if(parsed >= 19){
				Vector base = {bx, by, bz};
				Vector Q = {qx, qy, qz};
				Polygon* obj = create_cylinder(scene->Count + 1, base, Q, radio, b_lim, f_lim,
				                               (RGB){r, g, b_col}, Kd, Ka, Kn, Ks,
				                               n_reflejos, O1, O2, O3);
				if(obj){
					scene_add_object(scene, obj);
				}
			}
		}
		else if (strcmp(keyword, "CONE") == 0) {
			Vector vertice, Q;
			RGB color;
			double m, n, b_lim, f_lim;
			double Kd, Ka, Kn, Ks, O1, O2, O3 = 0.0;
			int n_reflejos;

			int parsed = sscanf(line, "%*s %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %d %lf %lf %lf",
				&vertice.x, &vertice.y, &vertice.z, &Q.x, &Q.y, &Q.z, &m, &n, &b_lim, &f_lim,
				&color.R, &color.G, &color.B, &Kd, &Ka, &Kn, &Ks, &n_reflejos, &O1, &O2, &O3);

			if (parsed < 20) {
				fprintf(stderr, "Faltan parametros en CONE: %s", line);
				continue;
			}

			Polygon* obj = create_cone(scene->Count + 1, vertice, Q, m, n, b_lim, f_lim, color,
									Kd, Ka, Kn, Ks, n_reflejos, O1, O2, O3);
			if (obj) {
				scene_add_object(scene, obj);
			} else {
				fprintf(stderr, "No se pudo crear el cono: %s", line);
			}
		}
		
		else if (strcmp(keyword, "QUADRIC") == 0) {
			Polygon* obj = leer_cuadrica(scene->Count + 1, line);
			if (obj) scene_add_object(scene, obj);
			else fprintf(stderr, "No se pudo cargar QUADRIC: %s", line);
		}
		else if (strcmp(keyword, "PLANE") == 0) {
			int id;
			double A, B, C, D;
			if (sscanf(line, "%*s %d %lf %lf %lf %lf", &id, &A, &B, &C, &D) == 5) {
				agregar_plano(scene, id, A, B, C, D);
			}
		}
		else if (strcmp(keyword, "CUTS") == 0) {
			if (ultimo) {
				leer_cortes(scene, ultimo, line);
			}
		}
		// ---------- Texturas ----------
		else if (strcmp(keyword, "TEXTURE") == 0) {
			// TEXTURE id archivo.avs   (se carga a memoria una sola vez)
			int id;
			char archivo[200];
			if (sscanf(line, "%*s %d %199s", &id, archivo) == 2) {
				agregar_textura(scene, id, archivo);
			}
		}
		else if (strcmp(keyword, "TEX") == 0) {
			// TEX id   (textura del objeto de la linea anterior: cualquier figura)
			int id;
			if (ultimo &&
			    sscanf(line, "%*s %d", &id) == 1 &&
			    id >= 0 && id < scene->N_textures) {
				ultimo->texture = scene->textures[id];
			}
		}

		if (scene->Count != count_antes) {
			ultimo = scene->head;
		}
	}
	fclose(file);
	return scene;
}

Scene* create_scene(){
	Scene* scene = (Scene*)malloc(sizeof(Scene));
	if (!scene) return NULL;
	scene->head = NULL;
	scene->lights = NULL;
	scene->N_lights = 0;
	scene->planes = NULL;
	scene->N_planes = 0;
	scene->textures = NULL;
	scene->N_textures = 0;
	scene->Count = 0;
	return scene;
}

void scene_add_object(Scene* scene, Polygon* obj){
	obj->cuts = NULL;      
	obj->N_cuts = 0;
	obj->texture = NULL;   // color base hasta que se lea un TEX
	obj->next_p = scene->head;
	scene->head = obj;
	scene->Count++;
}

RGB* De_Que_Color(Vector a, Vector b, Scene* scene, int rebotes){

	Intersection* inter = First_Intersection(&a, &b, scene);

	if (inter == NULL) {
        return &background;
    }else{
		Polygon* obj = inter->object;
		Vector Normal = obj->calculate_normal(&inter->object_point, obj->private_data);
		//Revisar si Normal esta del lado correcto
		if (((b.x * Normal.x) + (b.y * Normal.y) + (b.z * Normal.z)) > 0){
			Normal = (Vector){Normal.x * -1, Normal.y * -1, Normal.z * -1};
		}
		double I = 0.0;
		double E = 0.0;
		int k;
		for (k = 0; k < scene->N_lights; k++){
			double dx =(scene->lights[k]->PoL.x - inter->object_point.x);
			double dy =(scene->lights[k]->PoL.y - inter->object_point.y);
			double dz =(scene->lights[k]->PoL.z - inter->object_point.z);
			double dist = sqrt(dx * dx + dy * dy + dz * dz);
			Vector L = { dx / dist,
				         dy / dist,
				         dz / dist};
			double prod_punto = (Normal.x * L.x) + (Normal.y * L.y) + (Normal.z * L.z);
			if (prod_punto > 0.0){
				Intersection* obstaculo = First_Intersection(&inter->object_point, &L, scene);
			
			if ( !obstaculo || obstaculo->t > dist){
				double Fatt =  fmin(1.0, 1.0 / (scene->lights[k]->c1 + 
			                       scene->lights[k]->c2 * dist + 
			                       scene->lights[k]->c3 * dist * dist));
			
				I += (prod_punto *  obj->light_kd * Fatt * scene->lights[k]->light_Ip);
				// Reflexion Especular
				Vector V = { -b.x, -b.y, -b.z};
				Vector R = 
				{
					2.0 * Normal.x * prod_punto - L.x,
					2.0 * Normal.y * prod_punto - L.y,
					2.0 * Normal.z * prod_punto - L.z
					};
				double prod_punto_E = (R.x * V.x) + (R.y * V.y) + (R.z * V.z);
				if (prod_punto_E > 0.0){
					int exp = (int)obj->light_kn;
					double fact_E = 1.0;
					for (int s = 0; s < exp; s++){
						fact_E *= prod_punto_E;
					}	
					E += (fact_E * Fatt * scene->lights[k]->light_Ip * obj->light_ks); 
				}
				
				
				}
			free(obstaculo);
			}
		} 
		I += scene->light_amb * obj->light_ka;
		I = fmin(1.0 , I);
		E = fmin(1.0 , E);
		// Color base: el del objeto, o el texel de su textura
		RGB base = obj->color;
		if (obj->texture) {
			base = color_textura(obj, &inter->object_point);
		}
		RGB* color_og = (RGB*)malloc(sizeof(RGB));
		color_og->R = base.R * I + E;
		color_og->G = base.G * I + E;
		color_og->B = base.B * I + E;
		
		RGB* color = (RGB*)malloc(sizeof(RGB));

		int n_profundidad = (rebotes < obj->N_rec) ? rebotes : obj->N_rec;

		// 1. Empezar con el color local que ya calculaste.
		double peso_local = obj->O1;
		if (n_profundidad <= 0) {
			peso_local += obj->O2;  // Al agotarse los reflejos, usar ese peso para el color local.
		}

		color->R = peso_local * color_og->R;
		color->G = peso_local * color_og->G;
		color->B = peso_local * color_og->B;

		// 2. Sumar el reflejo usando tu mismo vector R.
		if (n_profundidad > 0 && obj->O2 > 0.0) {
			Vector V = { -b.x, -b.y, -b.z };
			double N_punto_V = V.x * Normal.x + V.y * Normal.y + V.z * Normal.z;
			Vector R = {
				2.0 * Normal.x * N_punto_V - V.x,
				2.0 * Normal.y * N_punto_V - V.y,
				2.0 * Normal.z * N_punto_V - V.z
			};

			RGB* reflex = De_Que_Color(inter->object_point, R, scene, n_profundidad - 1);

			color->R += obj->O2 * reflex->R;
			color->G += obj->O2 * reflex->G;
			color->B += obj->O2 * reflex->B;

			if (reflex != &background) {
				free(reflex);
			}
		}

		// 3. Sumar lo que se ve al continuar en la dirección original b.
		if (obj->O3 > 0.0) {
			RGB* transmitido = &background;

			if (rebotes > 0) {
				transmitido = De_Que_Color(inter->object_point, b, scene, rebotes - 1);
			}

			color->R += obj->O3 * transmitido->R;
			color->G += obj->O3 * transmitido->G;
			color->B += obj->O3 * transmitido->B;

			if (transmitido != &background) {
				free(transmitido);
			}
		}

		color->R = fmin(1.0, color->R);
		color->G = fmin(1.0, color->G);
		color->B = fmin(1.0, color->B);

		free(color_og);
		free(inter);
		return color;
	}
}

static int check_cut_planes(Polygon* obj, Scene* scene, Vector P){
	for (int k = 0; k < obj->N_cuts; k++) {
		CutPlane* p = &scene->planes[obj->cuts[k]];
		if (p->A * P.x + p->B * P.y + p->C * P.z + p->D > EPSILON) {
			return 0;
		}
	}
	return 1;
}

Intersection* First_Intersection(Vector* a, Vector* b, Scene* scene){
	Intersection* interseccion;
	Intersection actual;
	long double tmin;
	Ray ray = {0};

	ray.origin = *a;
	ray.rayo = *b;		

	interseccion = NULL;
	tmin = INFINITY;
	actual.t = EPSILON;
	Polygon* current = scene->head;
	while (current != NULL) {
		int hay = current->calculate_intersection(current->private_data, &ray, &actual);

		if (hay && !check_cut_planes(current, scene, actual.point)) {
			double t_corte = actual.t + EPSILON;
			Ray resto = ray;
			resto.origin.x = a->x + t_corte * b->x;
			resto.origin.y = a->y + t_corte * b->y;
			resto.origin.z = a->z + t_corte * b->z;
			hay = current->calculate_intersection(current->private_data, &resto, &actual)
			      && check_cut_planes(current, scene, actual.point);
			actual.t += t_corte;   
		}

		if (hay && actual.t < tmin && actual.t > EPSILON) {
			tmin = actual.t;	
			actual.object = current;
			actual.object_point.x = a->x + (tmin * b->x);
			actual.object_point.y = a->y + (tmin * b->y);
			actual.object_point.z = a->z + (tmin * b->z);
			if (interseccion == NULL) {
				interseccion = malloc(sizeof *interseccion);

				if (interseccion == NULL) {
					fprintf(stderr, "No se pudo reservar la interseccion.\n");
					exit(EXIT_FAILURE);
				}
			}
			*interseccion = actual;
		}
		current = current->next_p;
	}
	return interseccion;
}

static void liberar_escena(Scene* scene) {
    if (scene == NULL) {
        return;
    }
	
    Polygon* actual = scene->head;

    while (actual != NULL) {
        Polygon* siguiente = actual->next_p;

        actual->free_data(actual->private_data);
        free(actual->cuts);
        free(actual);

        actual = siguiente;
    }

    for (int k = 0; k < scene->N_textures; k++) {
        textura_liberar(scene->textures[k]);
    }
    free(scene->textures);
    free(scene->planes);
    free(scene);
}

typedef struct {
    Scene* escena;
    double x0, y0;       // Esquina inferior izquierda del pixel en z = 0
    double ancho, alto;  // Dimensiones del pixel en ese plano
    unsigned char usado[AA_PASOS + 1][AA_PASOS + 1];
    RGB colores[AA_PASOS + 1][AA_PASOS + 1];
} PixelAA;

// Las coordenadas enteras permiten reconocer esquinas compartidas.
static int muestra_aa(PixelAA* p, int x, int y, RGB* salida) {
    if (!p->usado[y][x]) {
        double dx = p->x0 + p->ancho * x / AA_PASOS - eye.x;
        double dy = p->y0 + p->alto  * y / AA_PASOS - eye.y;
        double dz = -eye.z;
        double longitud = sqrt(dx*dx + dy*dy + dz*dz);
        if (!isfinite(longitud) || longitud <= 0.0) return 0;

        Vector direccion = {dx / longitud, dy / longitud, dz / longitud};
        RGB* color = De_Que_Color(eye, direccion, p->escena, 5);
        if (!color) return 0;
        p->colores[y][x] = *color;
        if (color != &background) free(color);
        p->usado[y][x] = 1;
    }
    *salida = p->colores[y][x];
    return 1;
}

static int esquinas_distintas(const RGB c[4]) {
    for (int i = 0; i < 4; i++) {
        for (int j = i + 1; j < 4; j++) {
            double dr = c[i].R - c[j].R;
            double dg = c[i].G - c[j].G;
            double db = c[i].B - c[j].B;
            if (dr*dr + dg*dg + db*db > AA_UMBRAL * AA_UMBRAL) return 1;
        }
    }
    return 0;
}

static RGB promedio_cuatro(const RGB c[4]) {
    RGB suma = {0.0, 0.0, 0.0};
    for (int i = 0; i < 4; i++) {
        suma.R += c[i].R;
        suma.G += c[i].G;
        suma.B += c[i].B;
    }
    return (RGB){suma.R / 4.0, suma.G / 4.0, suma.B / 4.0};
}

// Nivel 0 es el pixel completo. Siempre se visitan sus cuatro cuadrantes.
static int evaluar_region(PixelAA* p, int x, int y, int lado, int nivel, RGB* salida) {
    RGB colores[4];
    if (nivel > 0) {
        if (!muestra_aa(p, x,        y,        &colores[0]) ||
            !muestra_aa(p, x + lado, y,        &colores[1]) ||
            !muestra_aa(p, x,        y + lado, &colores[2]) ||
            !muestra_aa(p, x + lado, y + lado, &colores[3])) return 0;

        if (nivel == AA_NIVEL_MAX || !esquinas_distintas(colores)) {
            *salida = promedio_cuatro(colores);
            return 1;
        }
    }

    int mitad = lado / 2;
    for (int fila = 0; fila < 2; fila++) {
        for (int col = 0; col < 2; col++) {
            if (!evaluar_region(p, x + col * mitad, y + fila * mitad, mitad, nivel + 1, &colores[2 * fila + col]))
				return 0;
        }
    }
    *salida = promedio_cuatro(colores);
    return 1;
}

int main(void) {
    Scene* scene = load_scene("scene.txt");

    if (scene == NULL) {
        fprintf(stderr, "Error cargando la escena.\n");
        return EXIT_FAILURE;
    }

    int Hres = WIDTH;
    int Vres = HEIGHT;

    if (Hres <= 0 || Vres <= 0) {
        fprintf(stderr, "La resolucion debe ser positiva.\n");
        liberar_escena(scene);
        return EXIT_FAILURE;
    }
	
    // Ventana de proyección en el plano z = 0
    double xmin = -360.0;
	double xmax =  360.0;

	double altura_ventana = (xmax - xmin) * ((double)Vres / Hres);

	double centro_y = 100.0;
	double ymin = centro_y - altura_ventana / 2.0;
	double ymax = centro_y + altura_ventana / 2.0;

    double ancho_pixel = (xmax - xmin) / Hres;
    double alto_pixel = (ymax - ymin) / Vres;

    // Verificar el tamaño antes de reservar el framebuffer
    if ((size_t)Hres > SIZE_MAX / (size_t)Vres) {
        fprintf(stderr, "La resolucion es demasiado grande.\n");
        liberar_escena(scene);
        return EXIT_FAILURE;
    }

    size_t cantidad = (size_t)Hres * (size_t)Vres;

    if (cantidad > SIZE_MAX / sizeof(RGB)) {
        fprintf(stderr, "El framebuffer es demasiado grande.\n");
        liberar_escena(scene);
        return EXIT_FAILURE;
    }

    RGB* framebuffer = malloc(cantidad * sizeof *framebuffer);

    if (framebuffer == NULL) {
        fprintf(stderr, "No se pudo reservar el framebuffer.\n");
        liberar_escena(scene);
        return EXIT_FAILURE;
    }

    PixelAA pixel;
    pixel.escena = scene;
    pixel.ancho = ancho_pixel;
    pixel.alto = alto_pixel;
    for (int j = 0; j < Vres; j++) {
        pixel.y0 = ymin + j * alto_pixel;
        size_t fila = (size_t)(Vres - 1 - j); // AVS comienza por arriba
        for (int i = 0; i < Hres; i++) {
            pixel.x0 = xmin + i * ancho_pixel;
            memset(pixel.usado, 0, sizeof pixel.usado);
            size_t indice = fila * (size_t)Hres + (size_t)i;
            if (!evaluar_region(&pixel, 0, 0, AA_PASOS, 0, &framebuffer[indice])) {
                fprintf(stderr, "No se pudo calcular una muestra del pixel (%d, %d).\n", i, j);
                free(framebuffer);
                liberar_escena(scene);
                return EXIT_FAILURE;
            }
        }
    }

    const char* nombre_imagen = "escena.avs";

    FILE* archivo = avs_abrir(nombre_imagen, (unsigned int)Hres, (unsigned int)Vres);

    if (archivo == NULL) {
        fprintf(stderr, "No se pudo crear el archivo AVS.\n");
        free(framebuffer);
        liberar_escena(scene);
        return EXIT_FAILURE;
    }

    int escritura_correcta = 1;

    for (size_t k = 0; k < cantidad; k++) {
        RGB color = framebuffer[k];

        if (!avs_escribir_pixel(archivo, color.R, color.G, color.B)) {
            escritura_correcta = 0;
            break;
        }
    }

    int cierre_correcto = avs_cerrar(archivo);

    free(framebuffer);
    liberar_escena(scene);

    if (!escritura_correcta || !cierre_correcto) {
        fprintf(stderr, "No se pudo guardar correctamente la imagen.\n");
        return EXIT_FAILURE;
    }

    if (!avs_mostrar(nombre_imagen)) {
        fprintf(stderr, "No se pudo mostrar la imagen con ImageMagick.\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}