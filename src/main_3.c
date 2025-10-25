/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main_3.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yuliano <yuliano@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/20 21:00:25 by yuliano           #+#    #+#             */
/*   Updated: 2025/10/20 21:04:14 by yuliano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdlib.h>
#include <stdio.h>
#include <math.h>

// ═══════════════════════════════════════════════════════════════════════════
// DEFINICIONES Y ESTRUCTURAS
// ═══════════════════════════════════════════════════════════════════════════

#define MAP_WIDTH 5
#define MAP_HEIGHT 5
#define RAY_STEP 0.05
#define M_PI 3.14159265358979323846

typedef struct s_player
{
    double x;  // Posición X del jugador (fila)
    double y;  // Posición Y del jugador (columna)
} t_player;

typedef struct s_rayo
{
    double angulo_de_vista;      // Ángulo hacia donde mira el jugador (centro)
    double campo_de_vision;      // Amplitud total del FOV en radianes
    int numero_de_rayos;         // Cantidad de rayos a lanzar
    double angulo_inicial;       // Ángulo del primer rayo (extremo izquierdo)
    double paso_angular;         // Separación entre rayos consecutivos
    double *angulo_de_rayo;      // Array con ángulo de cada rayo
    double *distancias;          // Array con distancia de cada rayo
} t_rayo;

typedef struct s_game
{
    char **map;           // Mapa del juego
    int map_width;        // Ancho del mapa
    int map_height;       // Alto del mapa
    t_player player;      // Datos del jugador
    t_rayo rayo;          // Datos del ray casting
} t_game;

// ═══════════════════════════════════════════════════════════════════════════
// FUNCIONES AUXILIARES
// ═══════════════════════════════════════════════════════════════════════════

/*
** crear_mapa_ejemplo
** Objetivo: Crear un mapa de ejemplo 5x5 para testing.
** Retorna un array 2D dinámico con el mapa.
*/
char **crear_mapa_ejemplo(void)
{
    char **map;
    int i;
    
    // Asignar filas
    map = malloc(sizeof(char *) * MAP_HEIGHT);
    if (!map)
        return NULL;
    
    // Asignar columnas
    i = 0;
    while (i < MAP_HEIGHT)
    {
        map[i] = malloc(sizeof(char) * MAP_WIDTH);
        if (!map[i])
            return NULL;  // TODO: Liberar memoria previa
        i++;
    }
    
    // Definir mapa manualmente
    char mapa_temp[5][5] = {
        {'1', '1', '1', '1', '1'},
        {'1', '0', '1', '0', '1'},
        {'1', '0', '0', '0', '1'},
        {'1', 'p', '0', '1', '1'},
        {'1', '1', '1', '1', '1'}
    };
    
    // Copiar a memoria dinámica
    i = 0;
    while (i < MAP_HEIGHT)
    {
        int j = 0;
        while (j < MAP_WIDTH)
        {
            map[i][j] = mapa_temp[i][j];
            j++;
        }
        i++;
    }
    
    return map;
}

/*
** calcular_max_distancia
** Objetivo: Calcular la distancia máxima que puede recorrer un rayo
** en el mapa (diagonal × 1.5 como margen de seguridad).
*/
double calcular_max_distancia(int ancho, int alto)
{
    double diagonal = sqrt(ancho * ancho + alto * alto);
    return diagonal * 1.5;
}

/*
** grados_a_radianes
** Objetivo: Convertir grados a radianes.
*/
double grados_a_radianes(double grados)
{
    return grados * (M_PI / 180.0);
}

// ═══════════════════════════════════════════════════════════════════════════
// INICIALIZACIÓN
// ═══════════════════════════════════════════════════════════════════════════

/*
** buscar_jugador
** Objetivo: Buscar la posición del jugador ('p') en el mapa
** y guardar sus coordenadas en la estructura player.
** Retorna 1 si encuentra al jugador, 0 si no.
*/
int buscar_jugador(t_game *game)
{
    int i;
    int j;
    
    i = 0;
    while (i < game->map_height)
    {
        j = 0;
        while (j < game->map_width)
        {
            if (game->map[i][j] == 'p')
            {
                game->player.x = i;  // Centro de la celda
                game->player.y = j;  // Centro de la celda
                return 1;  // Encontrado
            }
            j++;
        }
        i++;
    }
    return 0;  // No encontrado
}

/*
** inicializar_game
** Objetivo: Inicializar toda la estructura del juego:
** - Crear el mapa
** - Buscar posición del jugador
** - Configurar parámetros iniciales del ray casting
*/
int inicializar_game(t_game *game)
{
    // Crear mapa
    game->map = crear_mapa_ejemplo();
    if (!game->map)
        return 0;
    
    game->map_width = MAP_WIDTH;
    game->map_height = MAP_HEIGHT;
    
    // Buscar jugador
    if (!buscar_jugador(game))
    {
        printf("Error: No se encontró jugador en el mapa\n");
        return 0;
    }
    
    // Configurar ray casting
    game->rayo.angulo_de_vista = 0.0;  // Mirando a 0° (derecha)
    game->rayo.campo_de_vision = grados_a_radianes(60);  // 60° de FOV
    game->rayo.numero_de_rayos = 10;
    game->rayo.angulo_de_rayo = NULL;
    game->rayo.distancias = NULL;
    
    return 1;
}

// ═══════════════════════════════════════════════════════════════════════════
// RAY CASTING - PASO 2
// ═══════════════════════════════════════════════════════════════════════════

/*
** calcular_angulos_rayos
** Objetivo: PASO 2 del algoritmo de ray casting.
** Calcula los parámetros para distribuir los rayos:
** - angulo_inicial: Extremo izquierdo del campo de visión
** - paso_angular: Separación entre rayos consecutivos
** - Genera array con el ángulo específico de cada rayo
*/
int calcular_angulos_rayos(t_game *game)
{
    int i;
    
    // PASO 2.1: Calcular ángulo inicial (extremo izquierdo)
    game->rayo.angulo_inicial = game->rayo.angulo_de_vista - 
                                (game->rayo.campo_de_vision / 2.0);
    
    // PASO 2.2: Calcular paso angular (separación entre rayos)
    game->rayo.paso_angular = game->rayo.campo_de_vision / 
                              game->rayo.numero_de_rayos;
    
    // Asignar memoria para array de ángulos
    game->rayo.angulo_de_rayo = malloc(sizeof(double) * game->rayo.numero_de_rayos);
    if (!game->rayo.angulo_de_rayo)
        return 0;
    
    // Asignar memoria para array de distancias
    game->rayo.distancias = malloc(sizeof(double) * game->rayo.numero_de_rayos);
    if (!game->rayo.distancias)
        return 0;
    
    // PASO 2.3: Calcular el ángulo específico de cada rayo
    i = 0;
    while (i < game->rayo.numero_de_rayos)
    {
        game->rayo.angulo_de_rayo[i] = game->rayo.angulo_inicial + 
                                       (i * game->rayo.paso_angular);
        i++;
    }
    
    return 1;
}

// ═══════════════════════════════════════════════════════════════════════════
// RAY CASTING - PASO 3
// ═══════════════════════════════════════════════════════════════════════════

/*
** verificar_colision
** Objetivo: Verificar si una posición del rayo está dentro del mapa
** y si hay un muro en esa posición.
** Retorna 1 si hay colisión (muro o fuera del mapa), 0 si está libre.
*/
int verificar_colision(t_game *game, int map_x, int map_y)
{
    // Verificar límites del mapa
    if (map_x < 0 || map_x >= game->map_width ||
        map_y < 0 || map_y >= game->map_height)
        return 1;  // Fuera del mapa = colisión
    
    // Verificar si hay muro
    if (game->map[map_x][map_y] == '1')
        return 1;  // Hay muro = colisión
    
    return 0;  // Espacio libre
}

/*
** lanzar_un_rayo
** Objetivo: PASO 3 del algoritmo de ray casting.
** Lanza UN SOLO rayo desde la posición del jugador en un ángulo específico.
** Avanza paso a paso hasta colisionar con un muro.
** Retorna la distancia al muro.
*/
double lanzar_un_rayo(t_game *game, double angulo_rayo)
{
    double dir_x;      // Dirección X del rayo (puede ser negativa)
    double dir_y;      // Dirección Y del rayo (puede ser negativa)
    double rayo_x;     // Posición X actual del rayo
    double rayo_y;     // Posición Y actual del rayo
    double distancia;  // Distancia acumulada
    double max_dist;   // Límite de seguridad
    int map_x;         // Índice X en el mapa
    int map_y;         // Índice Y en el mapa
    
    // 1. Calcular dirección del rayo (vector unitario)
    //    cos y sin pueden dar negativos (necesario para todas las direcciones)
    dir_x = cos(angulo_rayo);
    dir_y = sin(angulo_rayo);
    
    // 2. Inicializar rayo EN LA POSICIÓN DEL JUGADOR
    rayo_x = game->player.x;
    rayo_y = game->player.y;
    
    // 3. Inicializar distancia
    distancia = 0.0;
    
    // 4. Calcular límite de seguridad (basado en tamaño del mapa)
    max_dist = calcular_max_distancia(game->map_width, game->map_height);
    
    // 5. Avanzar el rayo paso a paso hasta colisión
    while (1)
    {
        // Avanzar el rayo en su dirección
        rayo_x += dir_x * RAY_STEP;
        rayo_y += dir_y * RAY_STEP;
        distancia += RAY_STEP;
        
        // Convertir posición decimal a índices del mapa
        map_x = (int)floor(rayo_x);
        map_y = (int)floor(rayo_y);
        
        // Verificar colisión
        if (verificar_colision(game, map_x, map_y))
            return distancia;  // Encontró muro o salió del mapa
        
        // Límite de seguridad (evita bucle infinito)
        if (distancia > max_dist)
            return distancia;
    }
}

/*
** ejecutar_raycasting
** Objetivo: Ejecutar el proceso completo de ray casting.
** Lanza todos los rayos (uno por columna de pantalla) y guarda
** las distancias en el array.
*/
void ejecutar_raycasting(t_game *game)
{
    int i;
    
    i = 0;
    while (i < game->rayo.numero_de_rayos)
    {
        // Lanzar rayo con el ángulo calculado en PASO 2
        game->rayo.distancias[i] = lanzar_un_rayo(game, 
                                                   game->rayo.angulo_de_rayo[i]);
        i++;
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// VISUALIZACIÓN Y DEBUG
// ═══════════════════════════════════════════════════════════════════════════

/*
** imprimir_mapa
** Objetivo: Imprimir el mapa en consola para debug.
*/
void imprimir_mapa(t_game *game)
{
    int i;
    int j;
    
    printf("\n=== MAPA ===\n");
    i = 0;
    while (i < game->map_height)
    {
        j = 0;
        while (j < game->map_width)
        {
            printf("%c ", game->map[i][j]);
            j++;
        }
        printf("\n");
        i++;
    }
    printf("\n");
}

/*
** imprimir_info_juego
** Objetivo: Imprimir información general del juego.
*/
void imprimir_info_juego(t_game *game)
{
    printf("=== INFORMACIÓN DEL JUEGO ===\n");
    printf("Tamaño del mapa: %dx%d\n", game->map_width, game->map_height);
    printf("Posición jugador: (%.2f, %.2f)\n", game->player.x, game->player.y);
    printf("Ángulo de vista: %.2f radianes (%.0f°)\n", 
           game->rayo.angulo_de_vista, 
           game->rayo.angulo_de_vista * (180.0 / M_PI));
    printf("Campo de visión: %.2f radianes (%.0f°)\n", 
           game->rayo.campo_de_vision,
           game->rayo.campo_de_vision * (180.0 / M_PI));
    printf("Número de rayos: %d\n", game->rayo.numero_de_rayos);
    printf("Ángulo inicial: %.2f radianes (%.0f°)\n", 
           game->rayo.angulo_inicial,
           game->rayo.angulo_inicial * (180.0 / M_PI));
    printf("Paso angular: %.2f radianes (%.2f°)\n\n", 
           game->rayo.paso_angular,
           game->rayo.paso_angular * (180.0 / M_PI));
}

/*
** imprimir_resultados_rayos
** Objetivo: Imprimir los resultados de cada rayo (ángulo y distancia).
*/
void imprimir_resultados_rayos(t_game *game)
{
    int i;
    
    printf("=== RESULTADOS RAY CASTING ===\n");
    printf("Rayo | Ángulo (rad) | Ángulo (°) | Distancia\n");
    printf("─────┼──────────────┼────────────┼──────────\n");
    
    i = 0;
    while (i < game->rayo.numero_de_rayos)
    {
        double angulo_grados = game->rayo.angulo_de_rayo[i] * (180.0 / M_PI);
        printf(" %2d  │   %7.3f    │  %7.2f   │  %.2f\n",
               i,
               game->rayo.angulo_de_rayo[i],
               angulo_grados,
               game->rayo.distancias[i]);
        i++;
    }
    printf("\n");
}

// ═══════════════════════════════════════════════════════════════════════════
// LIBERACIÓN DE MEMORIA
// ═══════════════════════════════════════════════════════════════════════════

/*
** liberar_game
** Objetivo: Liberar toda la memoria asignada dinámicamente.
*/
void liberar_game(t_game *game)
{
    int i;
    
    // Liberar mapa
    if (game->map)
    {
        i = 0;
        while (i < game->map_height)
        {
            free(game->map[i]);
            i++;
        }
        free(game->map);
    }
    
    // Liberar arrays de rayos
    if (game->rayo.angulo_de_rayo)
        free(game->rayo.angulo_de_rayo);
    
    if (game->rayo.distancias)
        free(game->rayo.distancias);
}

// ═══════════════════════════════════════════════════════════════════════════
// MAIN
// ═══════════════════════════════════════════════════════════════════════════

int main(void)
{
    t_game game;
    
    // INICIALIZACIÓN
    printf("Inicializando juego...\n");
    if (!inicializar_game(&game))
    {
        printf("Error al inicializar el juego\n");
        return 1;
    }
    
    // Imprimir mapa
    imprimir_mapa(&game);
    
    // PASO 2: Calcular ángulos de rayos
    printf("Calculando ángulos de rayos...\n");
    if (!calcular_angulos_rayos(&game))
    {
        printf("Error al calcular ángulos\n");
        liberar_game(&game);
        return 1;
    }
    
    // Imprimir información
    imprimir_info_juego(&game);
    
    // PASO 3: Ejecutar ray casting
    printf("Lanzando rayos...\n");
    ejecutar_raycasting(&game);
    
    // Imprimir resultados
    imprimir_resultados_rayos(&game);
    
    // Liberar memoria
    liberar_game(&game);
    
    printf("Programa finalizado correctamente.\n");
    return 0;
}