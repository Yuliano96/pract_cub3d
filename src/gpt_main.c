/* ************************************************************************** */
/*                                                                            */
/*                         cloud_main.c (RGB + ANOTADO)                        */
/*                                                                            */
/*  Objetivo general del archivo:                                              */
/*  - Configurar MiniLibX y una ventana de 800x600.                            */
/*  - Renderizar un raycaster sencillo: 1 rayo por columna de pantalla.        */
/*  - Proyección canónica con corrección de fish-eye (distancia corregida).    */
/*  - Usar colores **RGB puros** (0xRRGGBB), sin canal alfa.                   */
/*  - Sombrear la pared según distancia (factor k en [0,1]).                   */
/*                                                                            */
/* ************************************************************************** */

#include <mlx.h>                 // API de MiniLibX: ventanas e imágenes
#include <math.h>                // Trigonometría y constantes (cos, sin, atan, tan, M_PI)
#include <stdlib.h>              // Utilidades estándar
#include <unistd.h>              // POSIX (no se usa directamente aquí)
#include <stdint.h>              // Tipos de tamaño fijo (uint32_t)
#include "raycasting.h"          // Debe definir MAP_W y MAP_H

/* --------------------------- Dimensiones ventana -------------------------- */
#define WIDTH   800              // Ancho de la ventana en píxeles
#define HEIGHT  600              // Alto de la ventana en píxeles

/* ------------------------ Parámetros de proyección ------------------------ */
#define FOV_RAD  (60.0 * (M_PI / 180.0)) // Campo de visión horizontal: 60° en radianes
#define TILE_SZ  1.0             // Altura/escala de una pared en el mundo (1 unidad por celda)
#define STEP     0.02            // Paso de avance incremental para el rayo
#define EPS      1e-9            // Épsilon para evitar divisiones por cero

/* ----------------------------- Colores RGB -------------------------------- */
/* Formato **RGB puro** (0xRRGGBB). 42 exige R, G, B en [0..255].             */
#define CEIL_COL   0xC7E7FF      // Cielo azulado   (R=0xC7, G=0xE7, B=0xFF)
#define FLOOR_COL  0x777777      // Suelo gris      (R=0x77, G=0x77, B=0x77)
#define WALL_COL   0x111111      // Pared base gris muy oscuro

/* --------------------------------- MAPA ----------------------------------- */
// Mapa 5x5. '1' = muro; '0' = espacio libre; 'p' = jugador (posición inicial)
static char g_map[MAP_H][MAP_W] =
{
    {'1','1','1','1','1'},
    {'1','1','1','0','1'},
    {'1','0','0','0','1'},
    {'1','p','0','0','1'},
    {'1','1','1','1','1'}
};

/* ------------------------------- Tipos ------------------------------------ */
typedef struct s_img {
    void    *ptr;        // Puntero a la imagen MLX
    char    *addr;       // Dirección de memoria del buffer de píxeles
    int     bpp;         // Bits por píxel (normalmente 32 en MLX Linux)
    int     line_len;    // Bytes por fila (stride)
    int     endian;      // Endianness del buffer
}   t_img;

typedef struct s_player {
    double x;            // Posición X en el mundo (columna), en unidades de celda
    double y;            // Posición Y en el mundo (fila), en unidades de celda
    double dir;          // Dirección de la cámara en radianes (0 = Este)
}   t_player;

typedef struct s_app {
    void     *mlx;       // Contexto MLX
    void     *win;       // Ventana MLX
    t_img     frame;     // Framebuffer donde dibujamos
    t_player  pl;        // Estado del jugador/cámara
    double    proj_dist; // Distancia al plano de proyección: (WIDTH/2)/tan(FOV/2)
}   t_app;

/* -------------------------------------------------------------------------- */
/*  pack_rgb                                                                  */
/*  Objetivo: Empaquetar tres componentes R,G,B (0..255) en un entero 0xRRGGBB.*/
/* -------------------------------------------------------------------------- */
static int pack_rgb(int r, int g, int b)
{
    if (r < 0) r = 0; if (r > 255) r = 255;   // Asegura rango válido para R
    if (g < 0) g = 0; if (g > 255) g = 255;   // Asegura rango válido para G
    if (b < 0) b = 0; if (b > 255) b = 255;   // Asegura rango válido para B
    return ((r << 16) | (g << 8) | b);        // Combina R, G y B en 0xRRGGBB
}

/* -------------------------------------------------------------------------- */
/*  put_px                                                                    */
/*  Objetivo: Escribir un color **RGB** (0xRRGGBB) en el píxel (x,y) del      */
/*            framebuffer, siempre que esté dentro de la ventana.             */
/* -------------------------------------------------------------------------- */
static void put_px(t_img *img, int x, int y, int rgb)
{
    char *dst;                                 // Puntero destino dentro del buffer

    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT)
        return;                                // Si (x,y) cae fuera de pantalla, no dibujamos
    dst = img->addr + (y * img->line_len       // Avanza 'y' filas completas (bytes)
                       + x * (img->bpp / 8));  // Avanza 'x' píxeles dentro de la fila (bytes)
    *(unsigned int *)dst = (unsigned int)rgb;  // Escribe 0xRRGGBB en el buffer (MLX usa 32 bpp)
}

/* -------------------------------------------------------------------------- */
/*  mul_color_rgb                                                              */
/*  Objetivo: Aplicar un factor 'k' (0..1) al color RGB 0xRRGGBB, afectando   */
/*            solo los canales R,G,B (sin alfa). Devuelve 0xRRGGBB.           */
/* -------------------------------------------------------------------------- */
static int mul_color_rgb(int color, double k)
{
    int r, g, b;                               // Componentes extraídos

    if (k < 0.0) k = 0.0;                      // Clampea k al rango [0,1]
    if (k > 1.0) k = 1.0;

    r = (color >> 16) & 0xFF;                  // Extrae R (bits 23..16)
    g = (color >> 8)  & 0xFF;                  // Extrae G (bits 15..8)
    b =  color        & 0xFF;                  // Extrae B (bits 7..0)

    r = (int)(r * k);                          // Escala R por k
    g = (int)(g * k);                          // Escala G por k
    b = (int)(b * k);                          // Escala B por k

    if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255; // Seguridad
    return pack_rgb(r, g, b);                  // Reempaqueta y devuelve 0xRRGGBB
}

/* -------------------------------------------------------------------------- */
/*  map_is_wall                                                               */
/*  Objetivo: Indicar si la celda (mx,my) es un muro. Si está fuera del mapa, */
/*            se considera muro para cerrar el mundo.                          */
/* -------------------------------------------------------------------------- */
static int map_is_wall(int mx, int my)
{
    if (mx < 0 || mx >= MAP_W || my < 0 || my >= MAP_H)
        return (1);                             // Fuera de límites ⇒ muro implícito
    return (g_map[my][mx] == '1');              // '1' representa muro
}

/* -------------------------------------------------------------------------- */
/*  find_player                                                               */
/*  Objetivo: Localizar 'p' en el mapa y posicionar al jugador en el centro   */
/*            de esa celda, mirando al Este (dir=0).                           */
/* -------------------------------------------------------------------------- */
static void find_player(t_player *pl)
{
    int y = 0;                                  // Iterador filas
    int x;                                      // Iterador columnas

    while (y < MAP_H)
    {
        x = 0;                                  // Reinicia columnas en cada fila
        while (x < MAP_W)
        {
            if (g_map[y][x] == 'p')             // ¿Encontramos la 'p'?
            {
                pl->x = x + 0.5;                // Centro de celda en X
                pl->y = y + 0.5;                // Centro de celda en Y
                pl->dir = 0.0;                  // Mirando al Este
                return;                          // Termina al ubicar al jugador
            }
            x++;                                // Siguiente columna
        }
        y++;                                    // Siguiente fila
    }
    pl->x = 1.5; pl->y = 1.5; pl->dir = 0.0;    // Fallback si no se encontró 'p'
}

/* -------------------------------------------------------------------------- */
/*  cast_ray                                                                  */
/*  Objetivo: Lanzar un rayo con ángulo 'ax' desde la posición del jugador,   */
/*            avanzando en pasos 'STEP' hasta colisionar con un muro.         */
/*            Devuelve la distancia recorrida en unidades de mundo.           */
/* -------------------------------------------------------------------------- */
static double cast_ray(double ax, const t_player *pl)
{
    double rx = pl->x;                          // Posición X del rayo (inicia en jugador)
    double ry = pl->y;                          // Posición Y del rayo
    double dirx = cos(ax);                      // Dirección unitaria X del rayo
    double diry = sin(ax);                      // Dirección unitaria Y del rayo
    double dist = 0.0;                          // Distancia acumulada

    while (dist < 64.0)                         // Tope de seguridad
    {
        rx += dirx * STEP;                      // Avanza un paso en X
        ry += diry * STEP;                      // Avanza un paso en Y
        dist += STEP;                           // Suma distancia recorrida
        if (map_is_wall((int)floor(rx), (int)floor(ry)))
            break;                              // Si impacta con muro, detiene el rayo
    }
    return (dist);                              // Devuelve la distancia de impacto
}

/* -------------------------------------------------------------------------- */
/*  shade_from_dist                                                           */
/*  Objetivo: Calcular factor de sombreado (0.2..1.0) a partir de la          */
/*            distancia **corregida** (anti fish-eye).                         */
/*            - Cerca  ⇒ k≈1 (más claro)                                       */
/*            - Lejos  ⇒ k≈0.2 (más oscuro)                                    */
/* -------------------------------------------------------------------------- */
static double shade_from_dist(double corr)
{
    double k = 1.0 / (1.0 + 0.15 * corr * corr); // Curva suave decreciente con la distancia
    if (k < 0.20) k = 0.20;                      // Clamp mínimo (evita negro total)
    return (k);
}

/* -------------------------------------------------------------------------- */
/*  draw_column                                                               */
/*  Objetivo: Dibujar la columna x con una pared centrada de altura wall_h,   */
/*            rellenando techo y suelo con sus colores.                        */
/* -------------------------------------------------------------------------- */
static void draw_column(t_app *app, int x, double wall_h, int wall_rgb)
{
    int y_top;                                   // Y inicial de pared
    int y;                                       // Iterador vertical
    int y_bot;                                   // Y final de pared

    if (wall_h > HEIGHT)
        wall_h = HEIGHT;                         // Recorte si excede el alto de ventana
    y_top = (int)((HEIGHT - wall_h) * 0.5);      // Centrado vertical de la pared
    if (y_top < 0) y_top = 0;                    // No permitir negativos
    y_bot = y_top + (int)wall_h;                 // Fin de pared

    y = 0;                                       // Empieza en el tope de pantalla
    while (y < y_top)
        put_px(&app->frame, x, y++, CEIL_COL);   // Techo (cielo)
    while (y < y_bot)
        put_px(&app->frame, x, y++, wall_rgb);   // Pared (ya sombreada)
    while (y < HEIGHT)
        put_px(&app->frame, x, y++, FLOOR_COL);  // Suelo
}

/* -------------------------------------------------------------------------- */
/*  render_frame                                                              */
/*  Objetivo: Para cada columna de pantalla:                                  */
/*            - Calcular ángulo del rayo con modelo pinhole.                  */
/*            - Medir distancia hasta muro.                                   */
/*            - Corregir fish-eye: corr = dist * cos(rel).                    */
/*            - Proyectar altura: wall_h = TILE_SZ * proj_dist / corr.        */
/*            - Sombrear y dibujar columna.                                   */
/* -------------------------------------------------------------------------- */
static void render_frame(t_app *app)
{
    int     x;                                // Columna actual
    double  ray_ang;                              // Ángulo del rayo para x
    double  rel;                                  // Ángulo relativo al frente de la cámara
    double  dist;                                 // Distancia sin corregir
    double  corr;                                 // Distancia corregida (anti fish-eye)
    double  wall_h;                               // Altura proyectada en píxeles
    double  shade;                                // Factor de sombreado [0.2..1]

    x = 0;
    while (x < WIDTH)
    {
        // Pinhole: ángulo relativo = atan((x - WIDTH/2) / proj_dist)
        ray_ang = app->pl.dir + atan(((double)x - (WIDTH / 2.0)) / app->proj_dist);

        dist = cast_ray(ray_ang, &app->pl);       // Distancia a primer muro

        rel  = ray_ang - app->pl.dir;             // Diferencia angular respecto al frente
        corr = dist * cos(rel);                    // Distancia corregida (proyección ortogonal)

        wall_h = (TILE_SZ * app->proj_dist) / (corr + EPS); // Altura proyectada estable

        shade = shade_from_dist(corr);             // Luz decreciente con distancia
        draw_column(app, x, wall_h, mul_color_rgb(WALL_COL, shade)); // Dibuja columna
        x++;                                       // Siguiente columna
    }
}

/* -------------------------------------------------------------------------- */
/*  loop_hook                                                                 */
/*  Objetivo: Función de refresco por frame. Dibuja el frame y lo blittea     */
/*            a la ventana.                                                    */
/* -------------------------------------------------------------------------- */
static int loop_hook(t_app *app)
{
    render_frame(app);                              // Rellena el framebuffer con la escena
    mlx_put_image_to_window(app->mlx,               // Blit a la ventana en (0,0)
                            app->win, app->frame.ptr, 0, 0);
    return (0);                                     // Continuar el loop
}

/* -------------------------------------------------------------------------- */
/*  main                                                                      */
/*  Objetivo: Inicializar MLX/ventana/framebuffer, ubicar jugador, calcular   */
/*            proj_dist y arrancar el bucle principal.                         */
/* -------------------------------------------------------------------------- */
int main(void)
{
    t_app app;                                      // Contexto de la aplicación

    app.mlx = mlx_init();                           // Inicializa MLX
    if (!app.mlx)
        return (1);                                 // Error al iniciar MLX

    app.win = mlx_new_window(app.mlx, WIDTH, HEIGHT,
                             "Ray Casting - Cub3D (RGB)"); // Crea ventana
    if (!app.win)
        return (1);                                 // Error al crear ventana

    app.frame.ptr = mlx_new_image(app.mlx, WIDTH, HEIGHT); // Crea imagen
    app.frame.addr = mlx_get_data_addr(app.frame.ptr,       // Obtiene buffer crudo
                                       &app.frame.bpp,
                                       &app.frame.line_len,
                                       &app.frame.endian);

    find_player(&app.pl);                           // Localiza 'p' en el mapa y centra jugador
    app.proj_dist = (WIDTH / 2.0) / tan(FOV_RAD / 2.0); // Distancia al plano de proyección

    mlx_loop_hook(app.mlx, &loop_hook, &app);      // Hook de render por frame
    mlx_loop(app.mlx);                             // Bucle de eventos MLX
    return (0);                                    // Fin (normalmente no se alcanza)
}
