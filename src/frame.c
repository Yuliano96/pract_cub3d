/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   frame.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yuliano <yuliano@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/19 00:33:06 by yuliano           #+#    #+#             */
/*   Updated: 2025/10/19 01:30:17 by yuliano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#include <mlx.h>        // Prototipos de MiniLibX (mlx_init, mlx_new_window, etc.)
#include <stdlib.h>     // exit, NULL
#include <stdint.h>     // uint32_t
#include <stdio.h>      // fprintf (opcional para mensajes de error)
// t_data (Necesaria para manejar el contexto)
typedef struct s_data {
    void    *mlx_ptr;
    void    *win_ptr;
    void    *img_ptr; // Puntero a la imagen
    char    *addr;    // Dirección del buffer de píxeles
    int     bpp;
    int     line_len;
    int     endian;
    
    // VARIABLES DE ESTADO DEL CUADRADO
    int     square_x; // Posición X actual
    int     square_y; // Posición Y actual
    int     move_speed; // Velocidad de movimiento
    int     square_size; // Tamaño del lado del cuadrado
} t_data;

// [Se asume que my_mlx_pixel_put(t_data *data, int x, int y, int color)
// y create_trgb(t, r, g, b) están definidas.]


// Definiciones constantes
#define BACKGROUND_COLOR 0x001A1A1A // Gris Oscuro
#define SQUARE_COLOR     0x00FFD700 // Dorado

int	create_trgb(int t, int r, int g, int b)
{
	return (t << 24 | r << 16 | g << 8 | b);
}

void	my_mlx_pixel_put(t_data *data, int x, int y, int color)
{
	char	*dst;

	dst = data->addr + (y * data->line_len + x * (data->bpp/ 8));
	*(unsigned int*)dst = color;
}

int render_frame(t_data *data)
{
    int x;
    int y;
    int max_x = data->square_x + data->square_size;
    int max_y = data->square_y + data->square_size;
	int color_rojo_fuerte = create_trgb(0, 255, 10, 50);
    
    // 1. Limpiar el frame anterior (pintar todo el buffer de fondo)
    // Esto es crucial para que el cuadrado no deje rastros.
    int i = 0;
    while (i < 500 * data->line_len) // 500x500 ventana
    {
        *(unsigned int *)(data->addr + i) = BACKGROUND_COLOR;
        i += 4; // Asumiendo 4 bytes por píxel
    }
	
	
    // 2. Dibujar el cuadrado en su posición actual (data->square_x, data->square_y)
    for (y = data->square_y; y < max_y; y++)
    {
        for (x = data->square_x; x < max_x; x++)
        {
            // Solo dibujamos si las coordenadas están dentro de los límites del buffer
            if (x >= 0 && x < 500 && y >= 0 && y < 500)
            {
                my_mlx_pixel_put(data, x, y, color_rojo_fuerte);
            }
        }
    }

    // 3. Mostrar el fotograma (el buffer completo) en la ventana.
    // Esta es la fase final de renderizado de alto rendimiento.
    mlx_put_image_to_window(data->mlx_ptr, data->win_ptr, data->img_ptr, 0, 0);
	
    return (0);
}



// Códigos de tecla comunes (pueden variar ligeramente según el entorno)
#define KEY_ESC 65307
#define KEY_W   65362
#define KEY_A   65361 // Izquierda
#define KEY_S   65364  // Abajo
#define KEY_D   65363  // Derecha

int handle_keypress(int keycode, t_data *data)
{
    if (keycode == KEY_ESC)
    {
        mlx_loop_end(data->mlx_ptr);
        exit(0);
    }
    else if (keycode == KEY_W)
    {
        data->square_y -= data->move_speed; // Mover hacia arriba
    }
    else if (keycode == KEY_S)
    {
        data->square_y += data->move_speed; // Mover hacia abajo
    }
    else if (keycode == KEY_A)
    {
        data->square_x -= data->move_speed; // Mover hacia la izquierda
    }
    else if (keycode == KEY_D)
    {
        data->square_x += data->move_speed; // Mover hacia la derecha
    }
    
    // Después de cada movimiento, forzamos un redibujado inmediato.
    // Para renderizado continuo, basta con que el mlx_loop_hook esté activo.
    // render_frame(data); // Opcional, si no se usa mlx_loop_hook
    
    return (0);
}

int main()
{
	// 1. Inicialización y asignación de memoria
    t_data *data = malloc(sizeof(t_data));
	if (data == NULL) return (-1);

    int width = 500;
	int height = 500;

    // Inicializar MLX y la ventana
	data->mlx_ptr = mlx_init();
    if (data->mlx_ptr == NULL) { free(data); return (-1); }
    
	data->win_ptr = mlx_new_window(data->mlx_ptr, width, height, "Cuadrado Movil");
    if (data->win_ptr == NULL) { free(data); return (-1); }

    // Inicializar el buffer de imagen para alto rendimiento
	data->img_ptr = mlx_new_image(data->mlx_ptr, width, height);
	data->addr = mlx_get_data_addr(data->img_ptr, &data->bpp, &data->line_len, &data->endian);
    
    // Inicializar el estado del cuadrado
    data->square_x = 200;
    data->square_y = 200;
    data->square_size = 50;
    data->move_speed = 10;
    
    // 2. Configuración de Ganchos (Hooks)
	
    // Gancho de bucle: llama a render_frame continuamente para la animación.
    // Esto es lo que mantiene el movimiento fluido.
    mlx_loop_hook(data->mlx_ptr, render_frame, (void *)data);
    
    // Gancho de teclado: llama a handle_keypress cuando se pulsa una tecla.
	mlx_key_hook(data->win_ptr, handle_keypress, (void *)data);
    
    // Gancho para cerrar la ventana (evento 17)
    //mlx_hook(data->win_ptr, 17, 0, close_window, (void *)data);

    // 3. Iniciar el bucle de eventos
	mlx_loop(data->mlx_ptr);

	return (0);
}
