/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main_2.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ypacileo <ypacileo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/19 15:07:03 by ypacileo          #+#    #+#             */
/*   Updated: 2025/10/19 18:25:08 by ypacileo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include<stdlib.h>
#include <stdio.h>
//#include <mlx.h> 
#include <math.h>

char map[5][5] = {
				{'1', '1', '1', '1', '1'},
				{'1', '0', '1', '0', '1'},
				{'1', '0', '0', '0', '1'},
				{'1', 'p', '0', '1', '1'},
				{'1', '1', '1', '1', '1'},
				};

typedef struct s_data
{
	void	*mlx;
	void	*win;
	void	*img;            // puntero opaco a la imagen creada por MLX
	char	*addr;           // dirección base del buffer de píxeles
	int		bits_per_pixel;  // profundidad en bits de cada píxel (p.ej. 32)
	int		line_length;     // número de bytes por línea = stride
	int		endian;          // 0: little endian, 1: big endian (informativo)
	
}	t_data;

typedef struct s_rayo
{
	double angulo_de_vista;
	double campo_de_vision;
	double numero_de_rayos;
	double angulo_inicial;
	double paso_angular;
	double *angulo_de_rayo;
}	t_rayo;

typedef struct s_player
{
	double x;
	double y;
}	t_player;

void init_confi(t_rayo *rayo, t_player **player, char **map)
{
	int i,j;
	*player = malloc(sizeof(t_player));
	if (*player == NULL)
		return ;
	i = 0;
	while(i < 5) // eje y
	{
		j = 0;
		while (j < 5) // eje x
		{
			if (map [i][j] == 'p')
			{
				(*player)->y = j;
				(*player)->x = i;
			}
		}
	}
	
	rayo->angulo_de_vista = 0;
	rayo->campo_de_vision =  1.047197551; //60 grados en radianes
	rayo->numero_de_rayos = 10;
}

void cal_angulo_de_rayos(t_rayo *rayo)
{
	rayo->angulo_inicial = rayo->angulo_de_vista - (rayo->campo_de_vision / 2);
	rayo->paso_angular = rayo->campo_de_vision / rayo->numero_de_rayos;
}

void para_cada_rayo(t_rayo *rayo)
{
	int i;

	rayo->angulo_de_rayo = malloc(sizeof(double));
	if(rayo->angulo_de_rayo == NULL)
		return ;
	i = 0;
	while(i < rayo->numero_de_rayos)
	{
		rayo->angulo_de_rayo[i] = rayo->angulo_inicial + (i * rayo->paso_angular);
		i++;
	}
}

void	lanzar_rayo(double angulo_rayo, t_player *player, char **map)
{
	double dir_x;
	double dir_y;
	double rayo_x;
	double rayo_y;
	double distancia;
	double tam_paso;

	dir_x = cos(angulo_rayo);
	dir_y = sen(angulo_rayo);
	rayo_x = player->x;
	rayo_y = player->y;
	distancia = 0;
	tam_paso = 0.05;


	/*while (map[rayo_y][rayo_x] != '1')
	{
		
	}*/
}

int main()
{
	return (0);
}