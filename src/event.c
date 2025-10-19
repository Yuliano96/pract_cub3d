/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   event.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yuliano <yuliano@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/18 19:33:29 by yuliano           #+#    #+#             */
/*   Updated: 2025/10/19 01:29:00 by yuliano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#include <mlx.h>        // Prototipos de MiniLibX (mlx_init, mlx_new_window, etc.)
#include <stdlib.h>     // exit, NULL
#include <stdint.h>     // uint32_t
#include <stdio.h>      // fprintf (opcional para mensajes de error)
#include <unistd.h>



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

int handle_keypress(int keycode, t_data *data)
{
	(void)data;
	printf("%d\n",keycode);
	int x = 0;
	int y = 0;
	(void)y;
	if (keycode == 65307) // ESC
	{
		mlx_loop_end(data->mlx);
		
	}
	if (keycode == 65363)
	{
		mlx_put_image_to_window(data->mlx,data->win,data->img, x += 5, 0);
	}
    
    return (0);
}


/*
 * Hook para cerrar la ventana con el botón de cierre de la X.
 * MLX manda el evento DestroyNotify -> llamamos a mlx_loop_end.
 */
static int	close_window(t_data *data)
{
	(void)data;
	mlx_loop_end(data->mlx);
	return (0);
}


int handle_mouse_click(int button, int x, int y, t_data *data)
{
	(void)data;
    printf("¡Clic de ratón detectado!\n");
    printf("Botón: %d\n", button);
    printf("Coordenadas: (%d, %d)\n", x, y);

    // Ejemplo: Identificar el botón y realizar una acción.
    // (Los códigos de botón dependen del sistema X11, siendo 1=Izq, 2=Medio, 3=Der los comunes)
    
    if (button == 1) // Botón izquierdo presionado
    {
        printf("Botón izquierdo en la posición (%d, %d)\n", x, y);
    }
    else if (button == 3) // Botón derecho presionado
    {
        printf("Botón derecho. Puedes usar esto para abrir un menú o disparar.\n");
    }
    // Si se presiona un botón específico, se podría cerrar el programa.
    // Esta lógica es similar a la pulsación de la tecla ESC [13].
    else if (button == 2) // Botón central (rueda) presionado
    {
        printf("Saliendo del programa...\n");
        // Aquí se deberían limpiar todos los recursos (memoria, imágenes, ventana)
        exit(0);
    }
    
    return (0);
}

void	my_mlx_pixel_put(t_data *data, int x, int y, int color)
{
	char	*dst;

	dst = data->addr + (y * data->line_length + x * (data->bits_per_pixel / 8));
	*(unsigned int*)dst = color;
}

int	create_trgb(int t, int r, int g, int b)
{
	return (t << 24 | r << 16 | g << 8 | b);
}



/*
int frame(void *d)
{
	t_data *data = (t_data *)d;
	
	sleep(100);
	return (0);
}*/

int main()
{
	// 1. **ERROR: Faltaba verificar malloc**
	t_data *data = malloc(sizeof(t_data));
	if (data == NULL)
		return (-1); // Fallo de asignación de memoria

	int width = 500;
	int height = 500;
	int y_img = 50;
	int x_img = 50;
	

	// 2. **ERROR: Faltaba verificar mlx_init()**
	data->mlx = mlx_init();
	if (data->mlx == NULL)
	{
		free(data);
		return (-1); // Fallo al iniciar la conexión MLX
	}
	
	data->win = mlx_new_window(data->mlx, width, height, "hello word");
	if (data->win == NULL)
	{
		// Si la ventana falla, se debe limpiar la estructura y la conexión MLX
		// Nota: mlx_destroy_display (o equivalente) no es estándar en MLX simple.
		free(data);
		return (-1);
	}

	data->img = mlx_new_image(data->mlx, x_img, y_img);
	if (data->img == NULL)
	{
		// Manejar error de imagen
		mlx_destroy_window(data->mlx, data->win);
		free(data);
		return (-1);
	}
	
	data->addr = mlx_get_data_addr(data->img, &data->bits_per_pixel, 
		&data->line_length, &data->endian);
	
	int color_rojo_fuerte = create_trgb(0, 255, 10, 50);

	// 3. **ERROR: Argumentos y puntero a estructura incorrectos en la función.**
	// Se corrige el orden de i (Y) y j (X), y se pasa el puntero 'data' correcto.
	for(int i = 0; i < y_img; i++ ) // i es el eje Y
	{
		for(int j = 0; j < x_img; j++) // j es el eje X
		{
			// Corrección 1: Primer argumento debe ser el puntero a la estructura `data`.
			// Corrección 2: Coordenadas deben ser (X, Y) -> (j, i).
			my_mlx_pixel_put(data, j, i, color_rojo_fuerte); 
		}
	}
   mlx_loop_hook(data->mlx,handle_keypress,(void *)data);
	
    
    // Asignación de hooks (Se asume que handle_keypress/mouse_click y close_window existen)
	//mlx_key_hook(data->win, handle_keypress, (void *)data);
    
    // mlx_hook con evento 17 (DestroyNotify) para cerrar la ventana (cruz roja) [3].
	mlx_hook(data->win, 17, 0, close_window, (void *)data); 
    
	mlx_mouse_hook(data->win, handle_mouse_click, (void *)data);
    
	mlx_loop(data->mlx);
    
    // La liberación de memoria debe ocurrir en close_window, ya que mlx_loop nunca retorna [4].
	return (0);
}