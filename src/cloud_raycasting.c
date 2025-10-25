#include "raycasting.h"

/*
** init_confi
** Objetivo: Inicializar la configuración del jugador y parámetros
** base del ray casting. Busca la posición 'p' en el mapa.
*/
void init_confi(t_rayo *rayo, t_player *player, char map[MAP_H][MAP_W])
{
    int y, x;

    // Buscar jugador 'p' en el mapa
    for (y = 0; y < MAP_H; ++y)
    {
        for (x = 0; x < MAP_W; ++x)
        {
            if (map[y][x] == 'p')
            {
                // Guardar posición en el CENTRO de la celda (+0.5)
                player->x = x + 0.5;  // X = columna
                player->y = y + 0.5;  // Y = fila
            }
        }
    }

    // Parámetros del ray casting
    rayo->angulo_de_vista  = 00.0;                      // Mirando a la derecha (0°)
    rayo->campo_de_vision  = 60.0 * (M_PI / 180.0);   // 60° en radianes
    rayo->numero_de_rayos  = 61;
    rayo->angulo_de_rayo   = NULL;
}

/*
** cal_angulo_de_rayos
** Objetivo: PASO 2 - Calcular los parámetros para distribuir los rayos
** uniformemente a lo largo del campo de visión.
** - angulo_inicial: Extremo izquierdo del FOV
** - paso_angular: Separación entre rayos consecutivos
*/
void cal_angulo_de_rayos(t_rayo *rayo)
{
    // Calcular ángulo inicial (extremo izquierdo del FOV)
    rayo->angulo_inicial = rayo->angulo_de_vista - (rayo->campo_de_vision / 2.0);

    // Calcular paso angular (separación entre rayos)
    rayo->paso_angular = rayo->campo_de_vision / (double)rayo->numero_de_rayos;
}

/*
** para_cada_rayo
** Objetivo: Generar el array con el ángulo específico de cada rayo.
** Crea una lista donde cada elemento es el ángulo de un rayo.
*/
void para_cada_rayo(t_rayo *rayo)
{
    int i;

    if (rayo->numero_de_rayos <= 0)
        return;

    // Asignar memoria para todos los ángulos
    rayo->angulo_de_rayo = (double *)malloc(sizeof(double) * rayo->numero_de_rayos);
    if (!rayo->angulo_de_rayo)
        return;

    // Calcular el ángulo de cada rayo
    for (i = 0; i < rayo->numero_de_rayos; ++i)
        rayo->angulo_de_rayo[i] = rayo->angulo_inicial + (i * rayo->paso_angular);
}

/*
** lanzar_rayo
** Objetivo: PASO 3 - Lanzar UN rayo desde la posición del jugador
** en una dirección específica, avanzando paso a paso hasta colisionar.
** Retorna la distancia al muro.
*/
double lanzar_rayo(double angulo_rayo, const t_player *player, char map[MAP_H][MAP_W])
{
    const double tam_paso = 0.10;
    double dir_x;
    double dir_y;
    double rayo_x;
    double rayo_y;
    double distancia;
    int map_x;
    int map_y;

    // 1. Calcular dirección del rayo (vector unitario)
    //    cos/sin pueden dar negativos (necesario para todas direcciones)
    dir_x = cos(angulo_rayo);
    dir_y = sin(angulo_rayo);

    // 2. Inicializar rayo EN LA POSICIÓN DEL JUGADOR
    //    (player ya tiene +0.5 del init_confi)
    rayo_x = player->x;
    rayo_y = player->y;
    
    // 3. Inicializar distancia
    distancia = 0.0;

    // 4. Avanzar el rayo paso a paso hasta colisión
    while (1)
    {
        // Avanzar el rayo en su dirección
        rayo_x += dir_x * tam_paso;
        rayo_y += dir_y * tam_paso;
        distancia += tam_paso;

        // Convertir posición decimal a índices de celda
        map_x = (int)floor(rayo_x);
        map_y = (int)floor(rayo_y);

        // Verificar límites del mapa
        if (map_x < 0 || map_x >= MAP_W || map_y < 0 || map_y >= MAP_H)
            return distancia;

        // Verificar colisión con muro
        if (map[map_y][map_x] == '1')
            return distancia;

        // Límite de seguridad (basado en tamaño del mapa)
        if (distancia > 20.0)
            return distancia;
    }
}

/*
** Altura_muro
** Objetivo: PASO 5 - Calcular la altura en píxeles que debe tener
** el muro en pantalla según su distancia (perspectiva inversa).
*/
double Altura_muro(int altura_pantalla, double factor_proyeccion, double distancia)
{
    double altura_muro;
    
    // Evitar división por cero
    if (distancia <= 0.0001)
        distancia = 0.0001;

    // Fórmula de perspectiva: altura = constante / distancia
    altura_muro = (factor_proyeccion * (double)altura_pantalla) / distancia;

    // Limitar altura máxima a la pantalla
    if (altura_muro > altura_pantalla)
        altura_muro = (double)altura_pantalla;

    return altura_muro;
}

/*
** Ancho_columna
** Objetivo: Calcular el ancho en píxeles de cada columna
** (una columna por cada rayo).
*/
double Ancho_columna(int ancho_pantalla, int numeros_rayos)
{
    if (numeros_rayos <= 0)
        return ancho_pantalla;
    return (double)ancho_pantalla / (double)numeros_rayos;
}