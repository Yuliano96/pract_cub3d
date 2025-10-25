#include "raycasting.h"
#include <stdlib.h>
#include <stdio.h>
#include <mlx.h>

// Mapa del juego
static char map[MAP_H][MAP_W] =
{
    {'1', '1', '1', '1', '1'},
    {'1', '1', '1', '0', '1'},
    {'1', '0', '0', '0', '1'},
    {'1', 'p', '0', '0', '1'},
    {'1', '1', '1', '1', '1'},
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

static int create_trgb(int t, int r, int g, int b)
{
    return (t << 24 | r << 16 | g << 8 | b);
}

static void my_mlx_pixel_put(t_app *data, int x, int y, int color)
{
    char *dst;

    // Verificar límites antes de escribir
    if (x < 0 || x >= data->width || y < 0 || y >= data->height)
        return;

    dst = data->addr + (y * data->line_length + x * (data->bpp / 8));
    *(int *)dst = color;
}

static void dibujar_rectangulo_at(t_app *ctx, int x, int y, int w, int h, int color)
{
    int i, j;
    int x2 = x + w;
    int y2 = y + h;

    // Clipping
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x2 > ctx->width)  x2 = ctx->width;
    if (y2 > ctx->height) y2 = ctx->height;

    for (j = y; j < y2; ++j)
        for (i = x; i < x2; ++i)
            my_mlx_pixel_put(ctx, i, j, color);
}


static void dibujar_fondo(t_app *ctx, int color)
{
    dibujar_rectangulo_at(ctx, 0, 0, ctx->width, ctx->height, color);
}

// En lugar de fondo blanco completo:
void dibujar_cielo_y_suelo(t_app *ctx)
{
    int azul_cielo = create_trgb(0, 135, 206, 235);  // Azul cielo
    int gris_suelo = create_trgb(0, 105, 105, 105);  // Gris oscuro
    
    // Cielo (mitad superior)
    dibujar_rectangulo_at(ctx, 0, 0, ctx->width, ctx->height / 2, azul_cielo);
    
    // Suelo (mitad inferior)
    dibujar_rectangulo_at(ctx, 0, ctx->height / 2, ctx->width, ctx->height / 2, gris_suelo);
}

static void dibujar_muros(t_app *ctx, int color_muro, t_rayo *r, t_player *p)
{
    int i;
    double distancia;
    double distancia_corregida;
    double angulo_diferencia;
    double altura_muro_float;
    int altura_muro;
    int ancho_col;
    int pos_x;
    int pos_y;
    
    // FACTOR DE PROYECCIÓN AJUSTADO
    double factor_proyeccion = 1.5;  // ← CAMBIO PRINCIPAL

    printf("═══════════════════════════════════════\n");
    printf("Jugador en: (%.2f, %.2f)\n", p->x, p->y);
    printf("Ángulo vista: %.3f rad (%.0f°)\n", 
           r->angulo_de_vista, r->angulo_de_vista * (180.0 / M_PI));
    printf("FOV: %.3f rad (%.0f°)\n", 
           r->campo_de_vision, r->campo_de_vision * (180.0 / M_PI));
    printf("Número rayos: %d\n", r->numero_de_rayos);
    printf("Factor proyección: %.1f\n", factor_proyeccion);
    printf("═══════════════════════════════════════\n\n");

    ancho_col = (int)Ancho_columna(ctx->width, r->numero_de_rayos);
    if (ancho_col < 1) 
        ancho_col = 1;

    printf("→ Ancho ventana: %d px\n", ctx->width);
    printf("→ Ancho columna: %d px\n", ancho_col);
    printf("→ Cobertura total: %d px\n\n", ancho_col * r->numero_de_rayos);

    for (i = 0; i < r->numero_de_rayos; ++i)
    {
        // PASO 3: Lanzar rayo
        distancia = lanzar_rayo(r->angulo_de_rayo[i], p, map);

        // PASO 4: Corrección fish-eye
        angulo_diferencia = r->angulo_de_rayo[i] - r->angulo_de_vista;
        distancia_corregida = distancia * cos(angulo_diferencia);

        // PASO 5: Calcular altura con FACTOR AJUSTADO
        altura_muro_float = Altura_muro(ctx->height, factor_proyeccion, distancia_corregida);
        altura_muro = (int)altura_muro_float;
        
        // Altura mínima
        if (altura_muro < 1) 
            altura_muro = 1;
        
        // NO limitar a altura máxima, dejar que sea natural
        // (si sale > 600, el clipping lo maneja)

        // PASO 6: Calcular posición
        pos_x = i * ancho_col;
        pos_y = (ctx->height - altura_muro) / 2;

        // DEBUG
        printf("Rayo %2d | θ=%.3f rad (%4.0f°) | dist=%.3f | corr=%.3f | h=%3d | x=%3d y=%3d\n",
               i, 
               r->angulo_de_rayo[i],
               r->angulo_de_rayo[i] * (180.0 / M_PI),
               distancia,
               distancia_corregida,
               altura_muro,
               pos_x,
               pos_y);

        // PASO 7: Dibujar columna
        dibujar_rectangulo_at(ctx, pos_x, pos_y, ancho_col, altura_muro, color_muro);
    }

    printf("\n═══════════════════════════════════════\n");
    printf("Renderizado completado\n");
    printf("═══════════════════════════════════════\n\n");
}

int main(void)
{
    t_app    ctx;
    t_rayo   r;
    t_player p;
    int white;
    int black;

    // Tamaño ventana
    ctx.width  = 800;
    ctx.height = 600;

    // Inicializar MLX
    ctx.mlx = mlx_init();
    if (!ctx.mlx) 
        return (1);

    ctx.win = mlx_new_window(ctx.mlx, ctx.width, ctx.height, "Ray Casting - Cub3D");
    if (!ctx.win) 
        return (1);

    ctx.img = mlx_new_image(ctx.mlx, ctx.width, ctx.height);
    if (!ctx.img) 
        return (1);

    ctx.addr = mlx_get_data_addr(ctx.img, &ctx.bpp, &ctx.line_length, &ctx.endian);
    if (!ctx.addr) 
        return (1);

    // Colores
    white = create_trgb(0, 255, 255, 255);
    black = create_trgb(0, 0, 0, 0);

    // PASO 1 y 2: Configuración
    init_confi(&r, &p, map);
    cal_angulo_de_rayos(&r);
    para_cada_rayo(&r);

    
    dibujar_fondo(&ctx,white);

    
    dibujar_muros(&ctx, black, &r, &p);

    // Mostrar
    mlx_put_image_to_window(ctx.mlx, ctx.win, ctx.img, 0, 0);

    // Loop
    mlx_loop(ctx.mlx);

    if (r.angulo_de_rayo)
        free(r.angulo_de_rayo);

    return (0);
}

/*
```

---

## **PRINCIPALES CORRECCIONES:**

### **raycasting.c:**

1. ✅ **`init_confi`**: Ahora guarda `player->x = x + 0.5` y `player->y = y + 0.5` (centro de celda)

2. ✅ **`cal_angulo_de_rayos`**: Usa división simple sin `(N-1)` (cubrirá de -30° a +30° aproximadamente)

3. ✅ **`lanzar_rayo`**: Ya no suma +0.5 porque player ya lo tiene desde `init_confi`

4. ✅ **Comentarios**: Cada función explica su objetivo

### **dibujar_raycasting.c:**

1. ✅ **Tamaño ventana fijo**: `800×600` píxeles (no basado en mapa)

2. ✅ **PASO 4 añadido**: Corrección fish-eye con `distancia_corregida`

3. ✅ **Bucle principal claro**: 
   - PASO 3: Lanzar rayo
   - PASO 4: Corrección fish-eye
   - PASO 5: Calcular altura
   - PASO 6: Calcular posición
   - PASO 7: Dibujar columna

4. ✅ **Debug mejorado**: Imprime información clara de cada rayo

5. ✅ **`pos_x = i * ancho_col`**: La columna ES el índice `i`

6. ✅ **Colores corregidos**: 
   - Fondo blanco: `create_trgb(0, 255, 255, 255)`
   - Muros negros: `create_trgb(0, 0, 0, 0)`

---

## **SALIDA ESPERADA:**
```
═══════════════════════════════════════
Jugador en: (1.50, 3.50)
Ángulo vista: 0.000 rad (0°)
FOV: 1.047 rad (60°)
Número rayos: 10
═══════════════════════════════════════

Rayo  0 | θ=-0.524 rad (-30°) | dist=1.20 | corr=1.04
Rayo  1 | θ=-0.419 rad (-24°) | dist=1.15 | corr=1.05
Rayo  2 | θ=-0.314 rad (-18°) | dist=1.10 | corr=1.05
...
Rayo  9 | θ=0.419 rad (24°) | dist=1.10 | corr=1.01

═══════════════════════════════════════
Renderizado completado
═══════════════════════════════════════
*/