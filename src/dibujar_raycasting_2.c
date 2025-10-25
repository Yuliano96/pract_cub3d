#include "raycasting.h"

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <mlx.h>

static char map[MAP_H][MAP_W] =
{
    {'1','1','1','1','1'},
    {'1','0','0','0','1'},
    {'1','0','p','0','1'}, // p en el centro (2,2)
    {'1','0','0','1','1'},
    {'1','1','1','1','1'},
};


/* Contexto MLX */
typedef struct s_app
{
    void    *mlx;
    void    *win;
    int     width;
    int     height;

    void    *img;
    char    *addr;
    int     bpp;
    int     line_length;
    int     endian;
}   t_app;

/* ===== Utilidades de dibujo (estáticas a este archivo) ===== */

static int create_trgb(int t, int r, int g, int b)
{
    return (t << 24 | r << 16 | g << 8 | b);
}

/* Píxel sin clipping */
static void my_mlx_pixel_put(t_app *data, int x, int y, int color)
{
    char *dst;

    if (x < 0 || x >= data->width || y < 0 || y >= data->height)
        return;

    dst = data->addr + (y * data->line_length + x * (data->bpp / 8));
    *(int *)dst = color;
}

/* Rellena un rectángulo en (x, y) de tamaño (w, h) dentro del mismo buffer */
static void dibujar_rectangulo_at(t_app *ctx, int x, int y, int w, int h, int color)
{
    int i, j;
    int x2 = x + w;
    int y2 = y + h;

    // Clipping básico
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x2 > ctx->width)  x2 = ctx->width;
    if (y2 > ctx->height) y2 = ctx->height;

    for (j = y; j < y2; ++j)
        for (i = x; i < x2; ++i)
            my_mlx_pixel_put(ctx, i, j, color);
}

/* Rellena toda la pantalla de un color (fondo) */
static void dibujar_fondo(t_app *ctx, int color)
{
    dibujar_rectangulo_at(ctx, 0, 0, ctx->width, ctx->height, color);
}


/*
// Proyección con fish-eye: altura = screen_height / (d * cos(delta)) 
static double Altura_muro_basica(int altura_pantalla, double distancia_perp)
{
    if (distancia_perp < 1e-6)
        distancia_perp = 1e-6;
    double h = (double)altura_pantalla / distancia_perp;
    if (h > altura_pantalla) h = (double)altura_pantalla;   // clamp
    if (h < 1.0) h = 1.0;
    return h;
}
*/
static double Altura_muro_basica(int altura_pantalla, double distancia_perp)
{
    if (distancia_perp < 1e-6)
        distancia_perp = 1e-6;

    // altura ~ (screen_height * escala) / d_perp
    double h = (altura_pantalla * WALL_SCALE) / distancia_perp;

    if (h > altura_pantalla) h = (double)altura_pantalla;   // clamp
    if (h < 1.0) h = 1.0;
    return h;
}



//Dibuja los muros como columnas en el mismo buffer (un solo put_image al final)
static void dibujar_muros(t_app *ctx, int color, t_rayo *r, t_player *p)
{
    printf("Jugador en celda: (x=%.1f, y=%.1f)\n", p->x, p->y);
    printf("Vista: %.3f rad | FOV: %.3f rad | Rayos: %d\n\n",
           r->angulo_de_vista, r->campo_de_vision, r->numero_de_rayos);

    // Ancho de cada columna (entero)
    int ancho_col = (int)Ancho_columna(ctx->width, r->numero_de_rayos);
	//int ancho_col = 1;
    if (ancho_col < 1) ancho_col = 1;

    for (int i = 0; i < r->numero_de_rayos; ++i)
    {
        double d = lanzar_rayo(r->angulo_de_rayo[i], p, map);

        // Corrección fish-eye:
        double delta = r->angulo_de_rayo[i] - r->angulo_de_vista;
        // Normalización opcional:
        // while (delta > M_PI)  delta -= 2.0*M_PI;
        // while (delta < -M_PI) delta += 2.0*M_PI;

        double d_perp = d * cos(delta);             // distancia perpendicular
        if (d_perp < 1e-6) d_perp = 1e-6;

        int altura_muro = (int)(Altura_muro_basica(ctx->height, d_perp) + 0.5);
        if (altura_muro > ctx->height) altura_muro = ctx->height;
        if (altura_muro < 1) altura_muro = 1;

        int pos_x = i * ancho_col;
        int pos_y = (ctx->height - altura_muro) / 2;

        dibujar_rectangulo_at(ctx, pos_x, pos_y, ancho_col, altura_muro, color);
    }
}



int main(void)
{
    t_app    ctx;
    t_rayo   r;
    t_player p;

    ctx.width  = MAP_W * 120;
    ctx.height = MAP_H * 120;

    ctx.mlx = mlx_init();
    if (!ctx.mlx) return (1);

    ctx.win = mlx_new_window(ctx.mlx, ctx.width, ctx.height, "cub3D");
    if (!ctx.win) return (1);

    ctx.img = mlx_new_image(ctx.mlx, ctx.width, ctx.height);
    if (!ctx.img) return (1);

    ctx.addr = mlx_get_data_addr(ctx.img, &ctx.bpp, &ctx.line_length, &ctx.endian);
    if (!ctx.addr) return (1);

    // 1) Fondo blanco
    int white = create_trgb(255, 255, 255, 255);
    dibujar_fondo(&ctx, white);

    // 2) Configurar raycasting y jugador
    init_confi(&r, &p, map);  // NO hace malloc de p; solo coloca sus coords
	// Usar 1 rayo por píxel para columnas de 1px
	r.numero_de_rayos = ctx.width;
    cal_angulo_de_rayos(&r);
    para_cada_rayo(&r);

    // 3) Muros negros
    int black = create_trgb(0, 0, 0, 0);
    dibujar_muros(&ctx, black, &r, &p);

    // 4) Enviar una sola vez la imagen compuesta
    mlx_put_image_to_window(ctx.mlx, ctx.win, ctx.img, 0, 0);

    // Loop
    mlx_loop(ctx.mlx);

    // (Opcional) Limpieza si sales del loop con hooks
    // if (r.angulo_de_rayo) free(r.angulo_de_rayo);
    // mlx_destroy_image(ctx.mlx, ctx.img);
    // mlx_destroy_window(ctx.mlx, ctx.win);

    return (0);
}
