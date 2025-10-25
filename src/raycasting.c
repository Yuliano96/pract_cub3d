
#include "raycasting.h"

void init_confi(t_rayo *rayo, t_player *player, char map[MAP_H][MAP_W])
{
    int y, x;

    // Busca 'p' y guarda x=columna, y=fila
    for (y = 0; y < MAP_H; ++y)
    {
        for (x = 0; x < MAP_W; ++x)
        {
            if (map[y][x] == 'p')
            {
                player->x = x;
                player->y = y;
            }
        }
    }

    // Parámetros del ray casting
    rayo->angulo_de_vista  = 0.0;                     // mirando a la derecha
    rayo->campo_de_vision  = 60.0 * (M_PI / 180.0);   // 60°
    rayo->numero_de_rayos  = 10;
    rayo->angulo_de_rayo   = NULL;                    // init defensivo
}

void cal_angulo_de_rayos(t_rayo *rayo)
{
    rayo->angulo_inicial = rayo->angulo_de_vista - (rayo->campo_de_vision / 2.0);

    // Usar (N-1) intervalos para cubrir extremos
    rayo->paso_angular = (rayo->numero_de_rayos > 1)
        ? (rayo->campo_de_vision / (double)(rayo->numero_de_rayos - 1))
        : 0.0;
}

void para_cada_rayo(t_rayo *rayo)
{
    int i;

    if (rayo->numero_de_rayos <= 0)
        return;

    rayo->angulo_de_rayo = (double *)malloc(sizeof(double) * rayo->numero_de_rayos);
    if (!rayo->angulo_de_rayo)
        return;

    for (i = 0; i < rayo->numero_de_rayos; ++i)
        rayo->angulo_de_rayo[i] = rayo->angulo_inicial + i * rayo->paso_angular;
}

double lanzar_rayo(double angulo_rayo, const t_player *player, char map[MAP_H][MAP_W])
{
    const double tam_paso = 0.10;
    double dir_x = cos(angulo_rayo);
    double dir_y = sin(angulo_rayo);

    // Empezar en el centro de la celda
    double rayo_x = player->x + 0.5;   // X = columna
    double rayo_y = player->y + 0.5;   // Y = fila
    double distancia = 0.0;
    int map_x;
    int map_y;

    while (1)
    {
        // Avanza el rayo
        rayo_x += dir_x * tam_paso;
        rayo_y += dir_y * tam_paso;
        distancia += tam_paso;

        // Pasa a índices de celda
        map_x = (int)floor(rayo_x);
        map_y = (int)floor(rayo_y);

        // Límites del mapa
        if (map_x < 0 || map_x >= MAP_W || map_y < 0 || map_y >= MAP_H)
            return distancia;

        // ¿Golpea muro?
        if (map[map_y][map_x] == '1')
            return distancia;

        // Freno de seguridad
        if (distancia > 50.0)
            return distancia;
    }
}



double Altura_muro(int altura_pantalla, double factor_proyeccion, double distancia)
{
    if (distancia <= 0.0001)
        distancia = 0.0001; // evita división por cero

    double altura_muro = factor_proyeccion * (double)altura_pantalla / distancia;

    // Limitar altura máxima
    if (altura_muro > altura_pantalla)
        altura_muro = (double)altura_pantalla;

    return altura_muro;
}


// Antes:
// double Altura_muro(int altura_pantalla, double factor_proyeccion, double distancia)


/*
// Después:
double Altura_muro(double dist_plane, double tile, double distancia)
{
    if (distancia <= 1e-6)
        distancia = 1e-6;
    return (dist_plane * tile) / distancia;
}
*/
double Ancho_columna(int ancho_pantalla, int numeros_rayos)
{
    if (numeros_rayos <= 0)
        return ancho_pantalla;
    return (double)ancho_pantalla / (double)numeros_rayos;
}



/*
int main(void)
{
    t_rayo rayo;
    t_player *player;
    

    init_confi(&rayo, &player);
    cal_angulo_de_rayos(&rayo);
    para_cada_rayo(&rayo);

    printf("Jugador en celda: (x=%.1f, y=%.1f)\n", player->x, player->y);
    printf("Vista: %.3f rad | FOV: %.3f rad | Rayos: %d\n\n",
           rayo.angulo_de_vista, rayo.campo_de_vision, rayo.numero_de_rayos);

    for (int i = 0; i < rayo.numero_de_rayos; ++i)
    {
        double d = lanzar_rayo(rayo.angulo_de_rayo[i], player);
        printf("Rayo %2d  θ=%.3f rad  → distancia = %.3f\n", i, rayo.angulo_de_rayo[i], d);
    }

    free(rayo.angulo_de_rayo);
    free(player);
    return 0;
}
*/