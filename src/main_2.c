/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main_2.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yuliano <yuliano@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/19 15:07:03 by ypacileo          #+#    #+#             */
/*   Updated: 2025/10/20 20:39:38 by yuliano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdlib.h>
#include <stdio.h>
#include <math.h>

char map[5][5] = {
    {'1', '1', '1', '1', '1'},
    {'1', '0', '1', '0', '1'},
    {'1', '0', '0', '0', '1'},
    {'1', 'p', '0', '1', '1'},
    {'1', '1', '1', '1', '1'},
};

typedef struct s_rayo
{
    double angulo_de_vista;      // Ángulo hacia donde mira el jugador (centro de visión)
    double campo_de_vision;      // Amplitud total del FOV en radianes
    double numero_de_rayos;      // Cantidad de rayos a lanzar
    double angulo_inicial;       // Ángulo del primer rayo (extremo izquierdo)
    double paso_angular;         // Separación en radianes entre rayos consecutivos
    double *angulo_de_rayo;      // Array con el ángulo de cada rayo
} t_rayo;

typedef struct s_player
{
    double x;  // Posición X del jugador (fila en el mapa)
    double y;  // Posición Y del jugador (columna en el mapa)
} t_player;

/*
** init_confi
** Objetivo: Inicializar la configuración del jugador y los parámetros
** base del sistema de ray casting (ángulo de vista, FOV, número de rayos).
** Busca la posición del jugador 'p' en el mapa.
*/
void init_confi(t_rayo *rayo, t_player **player)
{
    int i, j;
    
    // Asignar memoria para el jugador
    *player = malloc(sizeof(t_player));
    if (*player == NULL)
        return;
    
    // Buscar posición del jugador en el mapa
    i = 0;
    while (i < 5) // Recorrer filas (eje Y)
    {
        j = 0;
        while (j < 5) // Recorrer columnas (eje X)
        {
            if (map[i][j] == 'p')
            {
                (*player)->x = i;  // Fila (coordenada Y en el mundo)
                (*player)->y = j;  // Columna (coordenada X en el mundo)
            }
            j++;
        }
        i++;
    }
    
    // Configurar parámetros del ray casting
    rayo->angulo_de_vista = 0;           // Mirando a 0° (derecha)
    rayo->campo_de_vision = 1.047197551; // 60 grados en radianes
    rayo->numero_de_rayos = 10;          // 10 rayos
}

/*
** cal_angulo_de_rayos
** Objetivo: PASO 2 - Calcular los parámetros para distribuir los rayos
** uniformemente a lo largo del campo de visión.
** - angulo_inicial: Dónde empieza el FOV (extremo izquierdo)
** - paso_angular: Separación entre cada rayo
*/
void cal_angulo_de_rayos(t_rayo *rayo)
{
    // PASO 2.1: Calcular ángulo inicial (extremo izquierdo del FOV)
    rayo->angulo_inicial = rayo->angulo_de_vista - (rayo->campo_de_vision / 2);
    
    // PASO 2.2: Calcular paso angular (separación entre rayos)
    rayo->paso_angular = rayo->campo_de_vision / rayo->numero_de_rayos;
}

/*
** para_cada_rayo
** Objetivo: Generar la lista de ángulos para cada rayo.
** Crea un array donde cada elemento es el ángulo específico de un rayo.
*/
void para_cada_rayo(t_rayo *rayo)
{
    int i;
    
    // Asignar memoria para el array de ángulos (CORREGIDO: era solo 1 double)
    rayo->angulo_de_rayo = malloc(sizeof(double) * (int)rayo->numero_de_rayos);
    if (rayo->angulo_de_rayo == NULL)
        return;
    
    // Calcular el ángulo de cada rayo
    i = 0;
    while (i < (int)rayo->numero_de_rayos)
    {
        rayo->angulo_de_rayo[i] = rayo->angulo_inicial + (i * rayo->paso_angular);
        i++;
    }
}

/*
** lanzar_rayo
** Objetivo: PASO 3 - Lanzar un rayo específico desde la posición del jugador
** en una dirección dada, avanzando paso a paso hasta colisionar con un muro.
** Retorna la distancia al muro.
*/
double lanzar_rayo(double angulo_rayo, t_player *player)
{
    double dir_x;       // Componente X de la dirección
    double dir_y;       // Componente Y de la dirección
    double rayo_x;      // Posición X actual del rayo
    double rayo_y;      // Posición Y actual del rayo
    double distancia;   // Distancia acumulada
    double tam_paso;    // Tamaño de cada paso
    int map_x;          // Índice X en el mapa
    int map_y;          // Índice Y en el mapa
    
    // 1. Calcular dirección del rayo (vector unitario)
    dir_x = cos(angulo_rayo);
    dir_y = sin(angulo_rayo);  // CORREGIDO: era "sen"
    
    // 2. Inicializar posición del rayo EN LA POSICIÓN DEL JUGADOR
    rayo_x = player->x;
    rayo_y = player->y;
    
    // 3. Inicializar distancia y tamaño de paso
    distancia = 0;
    tam_paso = 0.05;
    
    // 4. Avanzar el rayo paso a paso hasta colisión
    while (1)
    {
        // Avanzar el rayo
        rayo_x += dir_x * tam_paso;
        rayo_y += dir_y * tam_paso;
        distancia += tam_paso;  // CORREGIDO: era "distancia * tam_paso"
        
        // Convertir posición decimal a índices del mapa
        map_x = (int)floor(rayo_x);
        map_y = (int)floor(rayo_y);
        
        // Verificar límites del mapa (AÑADIDO)
        if (map_x < 0 || map_x >= 5 || map_y < 0 || map_y >= 5)
            return distancia;  // Salió del mapa
        
        // Verificar colisión con muro
        if (map[map_x][map_y] == '1')
            return distancia;  // Encontró un muro
        
        // Límite de seguridad para evitar bucles infinitos (AÑADIDO)
        if (distancia > 20.0)
            return distancia;
    }
    
    return 0;  // No debería llegar aquí
}

int main()
{
    t_rayo rayo;
    t_player *player;
    int i;
    
    // Inicializar configuración
    init_confi(&rayo, &player);
    
    // PASO 2: Calcular ángulos de rayos
    cal_angulo_de_rayos(&rayo);
    
    // Generar array con ángulos específicos de cada rayo
    para_cada_rayo(&rayo);
    
    printf("Posición jugador: (%.1f, %.1f)\n", player->x, player->y);
    printf("Ángulo de vista: %.2f radianes\n", rayo.angulo_de_vista);
    printf("FOV: %.2f radianes (60°)\n", rayo.campo_de_vision);
    printf("Número de rayos: %.0f\n\n", rayo.numero_de_rayos);
    
    // PASO 3: Lanzar cada rayo
    i = 0;
    while (i < (int)rayo.numero_de_rayos)
    {
        double distancia = lanzar_rayo(rayo.angulo_de_rayo[i], player);
        printf("Rayo %d (ángulo: %.3f rad): distancia = %.2f\n", 
               i, rayo.angulo_de_rayo[i], distancia);
        i++;
    }
    
    // Liberar memoria
    free(rayo.angulo_de_rayo);
    free(player);
    
    return 0;
}