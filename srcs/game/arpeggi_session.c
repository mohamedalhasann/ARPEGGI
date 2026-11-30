#include "includes/arpeggi.h"

static void set_mode(t_arpeggi *g, int mode)
{
    g->mode = mode;
    g->selection = 0;
    g->mouse_ready = false;
    mlx_set_cursor_mode(g->base->mlx, mode == PLAY ? MLX_MOUSE_DISABLED : MLX_MOUSE_NORMAL);
    if (glfwRawMouseMotionSupported())
        glfwSetInputMode(g->base->mlx->window, GLFW_RAW_MOUSE_MOTION, mode == PLAY);
}

static void title(t_arpeggi *g)
{
    reset_play(g);
    g->title_time = 0;
    set_mode(g, TITLE);
}

static void fullscreen(t_arpeggi *g)
{
    if (g->settings.fullscreen) {
        glfwSetWindowMonitor(g->base->mlx->window, NULL, g->window_x, g->window_y,
            g->window_w, g->window_h, GLFW_DONT_CARE);
        g->settings.fullscreen = false;
    } else {
        GLFWmonitor *monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode *video = monitor ? glfwGetVideoMode(monitor) : NULL;
        if (!video)
            return;
        glfwGetWindowPos(g->base->mlx->window, &g->window_x, &g->window_y);
        glfwGetWindowSize(g->base->mlx->window, &g->window_w, &g->window_h);
        glfwSetWindowMonitor(g->base->mlx->window, monitor, 0, 0, video->width, video->height, video->refreshRate);
        g->settings.fullscreen = true;
    }
    g->mouse_ready = false;
    glfwSwapInterval(1);
}

static void choose(t_arpeggi *g, int direction)
{
    if (g->mode == SETTINGS) {
        switch (g->selection) {
            case 0:
                g->settings.volume = (int)clamp(g->settings.volume+direction*5, 0, 100);
                break;
            case 1:
                g->settings.sensitivity = (int)clamp(g->settings.sensitivity+direction*5, 5, 100);
                break;
            case 2: fullscreen(g); break;
            case 3: g->settings.motion = !g->settings.motion; break;
            case 4: set_mode(g, g->previous_menu); break;
        }
    } else if (g->selection == 1) {
        g->previous_menu = g->mode;
        set_mode(g, SETTINGS);
    } else if (g->selection == 0) {
        if (g->mode == TITLE)
            reset_play(g);
        set_mode(g, PLAY);
    } else if (g->mode == TITLE) {
        mlx_close_window(g->base->mlx);
    } else {
        title(g);
    }
}

static void key_event(mlx_key_data_t data, void *context)
{
    if (data.action != MLX_PRESS && data.action != MLX_REPEAT)
        return;
    t_arpeggi *g = context;
    int key = data.key;
    bool pressed = data.action == MLX_PRESS;
    if (key == MLX_KEY_F11 && pressed) {
        fullscreen(g);
        return;
    }
    if (g->mode == PLAY) {
        if (pressed && key == MLX_KEY_ESCAPE)
            set_mode(g, PAUSE);
        if (pressed && key == MLX_KEY_E)
            interact(g);
        return;
    }
    if (g->mode == ENDING) {
        if (pressed && (key == MLX_KEY_ENTER || key == MLX_KEY_ESCAPE))
            title(g);
        return;
    }
    if (g->mode == FADE)
        return;
    int rows = g->mode == SETTINGS ? 5 : 3;
    if (key == MLX_KEY_UP || key == MLX_KEY_W)
        g->selection = (g->selection+rows-1)%rows;
    else if (key == MLX_KEY_DOWN || key == MLX_KEY_S)
        g->selection = (g->selection+1)%rows;
    else if (pressed && (key == MLX_KEY_ENTER || key == MLX_KEY_SPACE))
        choose(g, 1);
    else if (g->mode == SETTINGS && (key == MLX_KEY_LEFT || key == MLX_KEY_RIGHT)
        && (g->selection < 2 || (pressed && g->selection < 4)))
        choose(g, key == MLX_KEY_LEFT ? -1 : 1);
    else if (pressed && key == MLX_KEY_ESCAPE) {
        if (g->mode == SETTINGS)
            set_mode(g, g->previous_menu);
        else if (g->mode == PAUSE)
            set_mode(g, PLAY);
        else
            mlx_close_window(g->base->mlx);
    }
}

static double presentation_scale(const t_arpeggi *g, int w, int h)
{
    double scale = fmin(w/(double)g->width, h/(double)g->height);
    return scale >= 1 ? floor(scale) : scale;
}

static void mouse_event(mouse_key_t button, action_t action, modifier_key_t mods, void *context)
{
    (void)mods;
    if (button != MLX_MOUSE_BUTTON_LEFT || action != MLX_PRESS)
        return;
    t_arpeggi *g = context;
    if (g->mode == ENDING) {
        title(g);
        return;
    }
    if (g->mode != TITLE && g->mode != PAUSE && g->mode != SETTINGS)
        return;
    mlx_t *mlx = g->base->mlx;
    mlx_image_t *frame = g->base->frame;
    int px, py;
    mlx_get_mouse_pos(mlx, &px, &py);
    double x = (px-frame->instances[0].x)*g->width/(double)frame->width;
    double y = (py-frame->instances[0].y)*g->height/(double)frame->height;
    double relative_y = y-menu_y(g);
    int row = (int)floor(relative_y/16);
    int max = g->mode == SETTINGS ? 5 : 3;
    if (fabs(x-g->width*.5) < 67 && row >= 0 && row < max && fmod(relative_y,16) < 12) {
        g->selection = row;
        choose(g, x < g->width*.5 && g->mode == SETTINGS && row < 2 ? -1 : 1);
    }
}

static void draw_window(t_arpeggi *g)
{
    mlx_t *mlx = g->base->mlx;
    mlx_image_t *frame = g->base->frame;
    int w = mlx->width, h = mlx->height;
    if (w < 2 || h < 2)
        return;
    double scale = presentation_scale(g, w, h);
    unsigned vw = (unsigned)fmax(1, g->width*scale);
    unsigned vh = (unsigned)fmax(1, g->height*scale);
    if ((vw != frame->width || vh != frame->height) && !mlx_resize_image(frame, vw, vh))
        return;
    frame->instances[0].x = (w-(int)vw)/2;
    frame->instances[0].y = (h-(int)vh)/2;
    uint32_t *out = (uint32_t *)frame->pixels;
    for (unsigned y = 0; y < vh; ++y) {
        const uint32_t *row = g->pixels + (size_t)(y*g->height/vh)*g->width;
        for (unsigned x = 0; x < vw; ++x)
            *out++ = row[x*g->width/vw];
    }
}

static bool down(t_arpeggi *g, keys_t key)
{
    return mlx_is_key_down(g->base->mlx, key);
}

static void tick(t_arpeggi *g, double dt)
{
    if (g->mode == TITLE) {
        g->title_time += dt;
        g->clock = g->title_time;
        if (g->settings.motion)
            camera_pose(g, g->world.spawn.x, g->world.spawn.y,
                g->world.angle + .14*sin(g->title_time*.20));
    }
    if (g->mode == PLAY) {
        int mx, my;
        mlx_get_mouse_pos(g->base->mlx, &mx, &my);
        double turn = (down(g, MLX_KEY_RIGHT)-down(g, MLX_KEY_LEFT))*dt*1.65;
        double tilt = (down(g, MLX_KEY_UP)-down(g, MLX_KEY_DOWN))*dt*1.25;
        if (g->mouse_ready) {
            double sensitivity = g->settings.sensitivity*.000083;
            turn += clamp(mx-g->mouse_x, -480, 480)*sensitivity;
            tilt -= clamp(my-g->mouse_y, -480, 480)*sensitivity;
        }
        g->pitch = clamp(g->pitch + tilt, -LOOK_LIMIT, LOOK_LIMIT);
        g->mouse_x = mx;
        g->mouse_y = my;
        g->mouse_ready = true;
        update_world(g, dt, down(g, MLX_KEY_W)-down(g, MLX_KEY_S),
            down(g, MLX_KEY_D)-down(g, MLX_KEY_A), turn, sprint_held(g->base->mlx));
    } else if (g->mode == FADE || g->mode == ENDING) {
        g->fade += dt;
        if (g->mode == FADE && g->fade >= 2.8) {
            set_mode(g, ENDING);
            g->fade = 0;
        }
    }
}

static void draw(t_arpeggi *g)
{
    if (g->mode != ENDING)
        render_world(g);
    render_interface(g);
}

bool arpeggi_prepare(t_arpeggi *g, int width, int height)
{
    g->width = width;
    g->height = height;
    g->settings = (Settings){65, 45, false, true};
    size_t count = (size_t)width*height;
    g->pixels = malloc(count*sizeof(*g->pixels));
    g->depth = malloc(count*sizeof(*g->depth));
    if (!g->pixels || !g->depth || !load_art(&g->art))
        return false;
    reset_play(g);
    return true;
}

void arpeggi_attach(t_arpeggi *g, const char *music)
{
    mlx_t *mlx = g->base->mlx;
    mlx_key_hook(mlx, key_event, g);
    mlx_mouse_hook(mlx, mouse_event, g);
    mlx_set_window_limit(mlx, 384, 216, GLFW_DONT_CARE, GLFW_DONT_CARE);
    if (g->world.music_cue == MUSIC_NONE)
        music = NULL;
    g->audio = audio_open(music);
}

void arpeggi_tick(t_arpeggi *g)
{
    mlx_t *mlx = g->base->mlx;
    if (g->mode == PLAY && !glfwGetWindowAttrib(mlx->window, GLFW_FOCUSED))
        set_mode(g, PAUSE);
    tick(g, clamp(mlx->delta_time, 0, .055));
    draw(g);
    audio_play(g->audio, g->settings.volume, g->mode == PLAY || g->mode == FADE,
        g->area, g->music_cued, g->mode == PLAY || g->mode == FADE || g->mode == ENDING);
    draw_window(g);
}

void arpeggi_destroy(t_arpeggi *g)
{
    if (!g)
        return;
    audio_close(g->audio);
    free_art(&g->art);
    free(g->pixels);
    free(g->depth);
    free(g);
}
