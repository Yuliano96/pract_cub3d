/* ************************************************************************** */
/*                                                                            */
/*                            mini_pixel_demo.c                               */
/*                                                                            */
/* ************************************************************************** */

#include <mlx.h>        // Prototipos de MiniLibX (mlx_init, mlx_new_window, etc.)
#include <stdlib.h>     // exit, NULL
#include <stdint.h>     // uint32_t
#include <stdio.h>      // fprintf (opcional para mensajes de error)

/* Estructura para manejar un "buffer" de imagen con sus metadatos */
typedef struct s_data
{
	void	*img;            // puntero opaco a la imagen creada por MLX
	char	*addr;           // dirección base del buffer de píxeles
	int		bits_per_pixel;  // profundidad en bits de cada píxel (p.ej. 32)
	int		line_length;     // número de bytes por línea = stride
	int		endian;          // 0: little endian, 1: big endian (informativo)
}	t_data;

/*
 * Escribe un píxel (x, y) en 'data' con el color dado.
 * IMPORTANTE: Este acceso no hace clipping: ¡asegúrate de que (x,y) están dentro!
 */
static void	my_mlx_pixel_put(t_data *data, int x, int y, uint32_t color)
{
	char	*dst;

	// Calcula la dirección del píxel: base + y*stride + x*(bytes por píxel)
	dst = data->addr + (y * data->line_length + x * (data->bits_per_pixel / 8));
	// Escribimos el color (asumimos 32 bpp). En Linux suele ser 0x00RRGGBB.
	*(uint32_t *)dst = color;
}

/* Pequeña estructura para pasar contexto a hooks si quieres ampliarlo */
typedef struct s_app
{
	void	*mlx;     // puntero al contexto MLX
	void	*win;     // puntero a la ventana
	t_data	img;      // imagen donde pintamos
	int		width;    // ancho ventana/imagen
	int		height;   // alto ventana/imagen
}	t_app;

/*
 * Hook para cerrar la ventana con el botón de cierre de la X.
 * MLX manda el evento DestroyNotify -> llamamos a mlx_loop_end.
 */
static int	close_window(t_app *app)
{
	(void)app;
	mlx_loop_end(app->mlx);
	return (0);
}

/*
 * Opcional: hook de teclado para salir con ESC.
 * keycode 65307 es ESC en X11; si usas otra keymap, ajústalo.
 */
static int	key_hook(int keycode, t_app *app)
{
	if (keycode == 65307) // ESC
	{
		mlx_loop_end(app->mlx);
		(void)app;
	}
	return (0);
}


int	create_trgb(int t, int r, int g, int b)
{
	return (t << 24 | r << 16 | g << 8 | b);
}

int	get_b(int trgb)
{
	return (trgb & 0xFF);
}

int	main(void)
{
	t_app	app;
	int y_img = 120;
	int x_img = 120;
	int color_rojo_fuerte = create_trgb(0, 255, 10, 50);

	// 1) Inicializa MLX (debe ser lo primero): devuelve un manejador/ctx.
	app.mlx = mlx_init();
	if (!app.mlx)
	{
		fprintf(stderr, "Error: mlx_init() fallo\n");
		return (1);
	}

	// Dimensiones de la ventana/imagen
	app.width = 500;
	app.height = 500;

	// 2) Crea la ventana (título "Hello world!")
	app.win = mlx_new_window(app.mlx, app.width, app.height, "Hello world!");
	if (!app.win)
	{
		fprintf(stderr, "Error: mlx_new_window() fallo\n");
		return (1);
	}

	// 3) Crea una imagen con mismo tamaño que la ventana
	app.img.img = mlx_new_image(app.mlx, 250, 250);
	if (!app.img.img)
	{
		fprintf(stderr, "Error: mlx_new_image() fallo\n");
		return (1);
	}

	// 4) Obtiene el puntero al buffer de píxeles y la metainfo (bpp, stride, endian)
	app.img.addr = mlx_get_data_addr(app.img.img,
			&app.img.bits_per_pixel, &app.img.line_length, &app.img.endian);
	int azul_componente = get_b(color_rojo_fuerte);
	for(int i = 0; i < y_img; i++ )
	{
		for(int j = 0; j < x_img; j++)
		{
			my_mlx_pixel_put(&app.img, j, i, azul_componente);
			printf("[%d][%d]",i,j);
			
		}
			
		printf("\n");
	}
		
	// 5) Volcamos la imagen a la ventana en (0,0)
	mlx_put_image_to_window(app.mlx, app.win, app.img.img, 50, 120);

	// 6) Hooks: cerrar ventana y tecla ESC
	mlx_hook(app.win, 17, 0, (int (*)(void *))close_window, &app); // 17 = DestroyNotify
	mlx_key_hook(app.win, (int (*)(int, void *))key_hook, &app);

	// 7) Bucle de eventos (bloqueante hasta cerrar/ESC)
	mlx_loop(app.mlx);

	// 8) Limpieza (tras salir del loop)
	mlx_destroy_image(app.mlx, app.img.img);
	mlx_destroy_window(app.mlx, app.win);
	// Si tu MLX tiene mlx_destroy_display (Linux), puedes llamarlo y luego free(mlx)
	// mlx_destroy_display(app.mlx);
	// free(app.mlx);

	return (0);
}

