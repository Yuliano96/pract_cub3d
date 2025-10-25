#ifndef RAYCASTING_H
#define RAYCASTING_H

#include <stdlib.h>
#include <math.h>
#include <stdbool.h>

#ifndef M_PI
# define M_PI 3.14159265358979323846
#endif

#define MAP_W 5
#define MAP_H 5
/* Arriba del archivo (cerca de los includes) */
#define WALL_SCALE 0.60   // 60% de la altura “física” del muro



/*
typedef struct s_player {
    double x; // columna
    double y; // fila
} t_player;
*/
typedef struct s_rayo {
    double angulo_de_vista;     // dirección central (rad)
    double campo_de_vision;     // FOV (rad)
    int    numero_de_rayos;
    double angulo_inicial;
    double paso_angular;
    double *angulo_de_rayo;     // array de N rayos
} t_rayo;

//double lanzar_rayo(double angulo_rayo, const t_player *player, char map[MAP_H][MAP_W]);

//void init_confi(t_rayo *rayo, t_player *player, char map[MAP_H][MAP_W]);
void cal_angulo_de_rayos(t_rayo *rayo);
void para_cada_rayo(t_rayo *rayo);

double Altura_muro(int altura_pantalla, double factor_proyeccion, double distancia);
//double Altura_muro(double dist_plane, double tile, double distancia);
double Ancho_columna(int ancho_pantalla, int numeros_rayos);

#endif
