#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <cmath>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>

const int TABLE_W = 880;
const int TABLE_H = 480;
const int CUSHION = 40;
const int WINDOW_W = CUSHION * 2 + TABLE_W;
const int WINDOW_H = CUSHION * 2 + TABLE_H + 50;
int BALL_R = 10;
int POCKET_R = 18;
double FRICTION = 0.992;
double MIN_SPEED = 0.03;
double BOUNCE = 0.85;
double MAX_POWER = 22.0;

void load_config() {
    std::ifstream file("pool_config.ini");
    if (!file.is_open()) return;
    std::string line;
    while (std::getline(file, line)) {
        // Skip comments and empty lines
        line.erase(0, line.find_first_not_of(" \t"));
        if (line.empty() || line[0] == '#') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        // Trim whitespace
        key.erase(key.find_last_not_of(" \t") + 1);
        val.erase(0, val.find_first_not_of(" \t"));
        val.erase(val.find_last_not_of(" \t") + 1);
        if (key == "friction") FRICTION = atof(val.c_str());
        else if (key == "min_speed") MIN_SPEED = atof(val.c_str());
        else if (key == "bounce") BOUNCE = atof(val.c_str());
        else if (key == "max_power") MAX_POWER = atof(val.c_str());
        else if (key == "ball_r") BALL_R = atoi(val.c_str());
        else if (key == "pocket_r") POCKET_R = atoi(val.c_str());
    }
    fprintf(stderr, "Config loaded: friction=%.3f, min_speed=%.3f, bounce=%.2f, max_power=%.1f, ball_r=%d, pocket_r=%d\n",
            FRICTION, MIN_SPEED, BOUNCE, MAX_POWER, BALL_R, POCKET_R);
}

struct Vec2 { double x, y; };
struct Ball {
    int id;
    double x, y;
    double vx, vy;
    bool pocketed;
};

void end_turn();

SDL_Color BALL_COLORS[] = {
    {255,255,255,255}, {245,200,66,255}, {46,111,207,255},
    {192,57,43,255}, {91,44,111,255}, {230,126,34,255},
    {35,155,86,255}, {139,0,0,255}, {44,44,44,255},
    {245,200,66,255}, {46,111,207,255}, {192,57,43,255},
    {91,44,111,255}, {230,126,34,255}, {35,155,86,255},
    {139,0,0,255}
};

struct Pocket { double x, y; };
Pocket pockets[6] = {
    {CUSHION, CUSHION},
    {CUSHION + TABLE_W/2, CUSHION - 4},
    {CUSHION + TABLE_W, CUSHION},
    {CUSHION, CUSHION + TABLE_H},
    {CUSHION + TABLE_W/2, CUSHION + TABLE_H + 4},
    {CUSHION + TABLE_W, CUSHION + TABLE_H}
};

SDL_Window* window = nullptr;
SDL_Renderer* renderer = nullptr;
TTF_Font* font = nullptr;
TTF_Font* font_small = nullptr;

std::vector<Ball> balls;
int current_player = 1;
int player_groups[3] = {0, 0, 0}; // 0=unset, 1=solid, 2=stripe
bool game_over = false;
bool aiming = false;
Vec2 aim_start, aim_end;
bool balls_moving = false;
bool turn_over = false;
int first_hit = -1;
std::vector<int> pocketed_this_turn;
bool foul = false;
bool place_mode = false;
std::string hint_text;
Uint32 hint_timer = 0;

void show_hint(const std::string& msg) {
    hint_text = msg;
    hint_timer = SDL_GetTicks() + 3000;
}

bool check_win(int player) {
    int g = player_groups[player];
    if (!g) return false;
    int start = (g == 1) ? 1 : 9;
    int end = (g == 1) ? 7 : 15;
    for (int id = start; id <= end; id++) {
        for (auto& b : balls) {
            if (b.id == id && !b.pocketed) return false;
        }
    }
    for (auto& b : balls) {
        if (b.id == 8) return b.pocketed;
    }
    return false;
}

int get_group(int id) {
    if (id >= 1 && id <= 7) return 1; // solid
    if (id >= 9 && id <= 15) return 2; // stripe
    return 0;
}

void init_balls() {
    balls.clear();
    balls.push_back({0, CUSHION + TABLE_W * 0.25, CUSHION + TABLE_H / 2.0, 0, 0, false});
    double sx = CUSHION + TABLE_W * 0.72;
    double sy = CUSHION + TABLE_H / 2.0;
    int order[] = {1,9,2,10,8,3,11,4,12,5,13,6,14,7,15};
    int idx = 0;
    for (int r = 0; r < 5; r++) {
        for (int c = 0; c <= r; c++) {
            double bx = sx + r * BALL_R * 1.732;
            double by = sy + (c - r / 2.0) * BALL_R * 2.0;
            balls.push_back({order[idx], bx, by, 0, 0, false});
            idx++;
        }
    }
}

void reset_game() {
    current_player = 1;
    player_groups[1] = player_groups[2] = 0;
    game_over = false;
    aiming = false;
    balls_moving = false;
    turn_over = false;
    first_hit = -1;
    pocketed_this_turn.clear();
    foul = false;
    place_mode = false;
    hint_text.clear();
    init_balls();
}

void draw_text(const std::string& text, int x, int y, SDL_Color color, TTF_Font* f = nullptr) {
    if (!f) f = font;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(f, text.c_str(), color);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_Rect dst = {x, y, surf->w, surf->h};
    SDL_RenderCopy(renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

void draw_table() {
    // Outer frame
    SDL_SetRenderDrawColor(renderer, 90, 58, 26, 255);
    SDL_Rect outer = {0, 0, WINDOW_W, WINDOW_H - 50};
    SDL_RenderFillRect(renderer, &outer);
    // Inner frame
    SDL_SetRenderDrawColor(renderer, 58, 37, 18, 255);
    SDL_Rect inner = {4, 4, WINDOW_W - 8, WINDOW_H - 58};
    SDL_RenderFillRect(renderer, &inner);
    // Felt
    SDL_SetRenderDrawColor(renderer, 26, 122, 58, 255);
    SDL_Rect felt = {CUSHION, CUSHION, TABLE_W, TABLE_H};
    SDL_RenderFillRect(renderer, &felt);
    // Felt border
    SDL_SetRenderDrawColor(renderer, 26, 107, 50, 255);
    SDL_RenderDrawRect(renderer, &felt);
    // Pockets
    SDL_SetRenderDrawColor(renderer, 17, 17, 17, 255);
    for (auto& p : pockets) {
        const int steps = 32;
        for (int i = 0; i < steps; i++) {
            double a1 = 2 * M_PI * i / steps;
            double a2 = 2 * M_PI * (i + 1) / steps;
            SDL_Vertex verts[3] = {
                {{p.x, p.y}, {17,17,17,255}, {0,0}},
                {{p.x + POCKET_R * cos(a1), p.y + POCKET_R * sin(a1)}, {17,17,17,255}, {0,0}},
                {{p.x + POCKET_R * cos(a2), p.y + POCKET_R * sin(a2)}, {17,17,17,255}, {0,0}}
            };
            SDL_RenderGeometry(renderer, nullptr, verts, 3, nullptr, 0);
        }
    }
}

void draw_ball(const Ball& b) {
    if (b.pocketed) return;
    SDL_Color c = BALL_COLORS[b.id];
    bool is_stripe = (b.id >= 9 && b.id <= 15);

    // Shadow
    const int steps = 32;
    for (int i = 0; i < steps; i++) {
        double a1 = 2 * M_PI * i / steps;
        double a2 = 2 * M_PI * (i + 1) / steps;
        SDL_Vertex verts[3] = {
            {{(float)(b.x+2), (float)(b.y+2)}, {0,0,0,38}, {0,0}},
            {{(float)(b.x+2 + BALL_R*cos(a1)), (float)(b.y+2 + BALL_R*sin(a1))}, {0,0,0,38}, {0,0}},
            {{(float)(b.x+2 + BALL_R*cos(a2)), (float)(b.y+2 + BALL_R*sin(a2))}, {0,0,0,38}, {0,0}}
        };
        SDL_RenderGeometry(renderer, nullptr, verts, 3, nullptr, 0);
    }

    // Ball body
    for (int i = 0; i < steps; i++) {
        double a1 = 2 * M_PI * i / steps;
        double a2 = 2 * M_PI * (i + 1) / steps;
        SDL_Vertex verts[3] = {
            {{(float)b.x, (float)b.y}, c, {0,0}},
            {{(float)(b.x + BALL_R*cos(a1)), (float)(b.y + BALL_R*sin(a1))}, c, {0,0}},
            {{(float)(b.x + BALL_R*cos(a2)), (float)(b.y + BALL_R*sin(a2))}, c, {0,0}}
        };
        SDL_RenderGeometry(renderer, nullptr, verts, 3, nullptr, 0);
    }

    // Stripe: white rectangle drawn on top of the ball body
    if (is_stripe) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_Rect stripe = {(int)(b.x - BALL_R), (int)(b.y - BALL_R*0.35), BALL_R*2, (int)(BALL_R*0.7)};
        SDL_RenderFillRect(renderer, &stripe);
    }

    // White ball border
    if (b.id == 0) {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 38);
        for (int i = 0; i < steps; i++) {
            double a = 2 * M_PI * i / steps;
            double x1 = b.x + BALL_R * cos(a);
            double y1 = b.y + BALL_R * sin(a);
            double x2 = b.x + BALL_R * cos(a + 2*M_PI/steps);
            double y2 = b.y + BALL_R * sin(a + 2*M_PI/steps);
            SDL_RenderDrawLine(renderer, (int)x1, (int)y1, (int)x2, (int)y2);
        }
    }

    // Highlight
    for (int i = 0; i < steps; i++) {
        double a1 = 2 * M_PI * i / steps;
        double a2 = 2 * M_PI * (i + 1) / steps;
        SDL_Vertex verts[3] = {
            {{(float)(b.x - BALL_R*0.3), (float)(b.y - BALL_R*0.3)}, {255,255,255,89}, {0,0}},
            {{(float)(b.x - BALL_R*0.3 + BALL_R*0.3*cos(a1)), (float)(b.y - BALL_R*0.3 + BALL_R*0.3*sin(a1))}, {255,255,255,89}, {0,0}},
            {{(float)(b.x - BALL_R*0.3 + BALL_R*0.3*cos(a2)), (float)(b.y - BALL_R*0.3 + BALL_R*0.3*sin(a2))}, {255,255,255,89}, {0,0}}
        };
        SDL_RenderGeometry(renderer, nullptr, verts, 3, nullptr, 0);
    }

    // Ball number
    if (b.id > 0 && b.id <= 15) {
        SDL_Color num_color = (b.id == 8) ? (SDL_Color){255,255,255,255} : (SDL_Color){0,0,0,255};
        // White circle background for number
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 220);
        for (int i = 0; i < steps; i++) {
            double a1 = 2 * M_PI * i / steps;
            double a2 = 2 * M_PI * (i + 1) / steps;
            SDL_Vertex verts[3] = {
                {{(float)b.x, (float)b.y}, {255,255,255,220}, {0,0}},
                {{(float)(b.x + BALL_R*0.45*cos(a1)), (float)(b.y + BALL_R*0.45*sin(a1))}, {255,255,255,220}, {0,0}},
                {{(float)(b.x + BALL_R*0.45*cos(a2)), (float)(b.y + BALL_R*0.45*sin(a2))}, {255,255,255,220}, {0,0}}
            };
            SDL_RenderGeometry(renderer, nullptr, verts, 3, nullptr, 0);
        }
        // Draw number
        std::string num = std::to_string(b.id);
        SDL_Surface* surf = TTF_RenderUTF8_Blended(font_small, num.c_str(), num_color);
        if (surf) {
            SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
            int tw = surf->w, th = surf->h;
            SDL_Rect dst = {(int)(b.x - tw/2), (int)(b.y - th/2), tw, th};
            SDL_RenderCopy(renderer, tex, nullptr, &dst);
            SDL_DestroyTexture(tex);
            SDL_FreeSurface(surf);
        }
    }
}

void draw_aim_line() {
    if (!aiming) return;
    Ball& white = balls[0];
    if (white.pocketed) return;

    double dx = aim_start.x - aim_end.x;
    double dy = aim_start.y - aim_end.y;
    double dist = sqrt(dx*dx + dy*dy);
    double power = (dist / 8 < MAX_POWER) ? dist / 8 : MAX_POWER;
    double angle = atan2(dy, dx);

    // Dashed aim line
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 128);
    double len = 300;
    double dash = 8, gap = 6;
    for (double d = 0; d < len; d += dash + gap) {
        double start_d = d;
        double end_d = d + dash;
        if (end_d > len) end_d = len;
        SDL_RenderDrawLine(renderer,
            (int)(white.x + cos(angle) * start_d),
            (int)(white.y + sin(angle) * start_d),
            (int)(white.x + cos(angle) * end_d),
            (int)(white.y + sin(angle) * end_d));
    }

    // Power bar
    double bar_w = 60, bar_h = 6;
    double bx = white.x - bar_w / 2;
    double by = white.y + BALL_R + 20;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 102);
    SDL_Rect bg = {(int)bx, (int)by, (int)bar_w, (int)bar_h};
    SDL_RenderFillRect(renderer, &bg);

    double ratio = power / MAX_POWER;
    SDL_Color col;
    if (ratio < 0.5) col = {46, 204, 113, 255};
    else if (ratio < 0.8) col = {241, 196, 15, 255};
    else col = {231, 76, 60, 255};
    SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, col.a);
    SDL_Rect bar = {(int)bx, (int)by, (int)(bar_w * ratio), (int)bar_h};
    SDL_RenderFillRect(renderer, &bar);
}

void update_physics() {
    if (!balls_moving || game_over) return;

    bool any_moving = false;
    for (auto& b : balls) {
        if (b.pocketed) continue;
        if (fabs(b.vx) < MIN_SPEED && fabs(b.vy) < MIN_SPEED) {
            b.vx = 0; b.vy = 0;
            continue;
        }
        any_moving = true;
        b.x += b.vx;
        b.y += b.vy;
        b.vx *= FRICTION;
        b.vy *= FRICTION;
    }

    // Wall collisions
    for (auto& b : balls) {
        if (b.pocketed) continue;
        double left = CUSHION + BALL_R;
        double right = CUSHION + TABLE_W - BALL_R;
        double top = CUSHION + BALL_R;
        double bottom = CUSHION + TABLE_H - BALL_R;
        if (b.x < left) { b.x = left; b.vx = -b.vx * BOUNCE; if (b.id == 0 && first_hit < 0) first_hit = -2; }
        if (b.x > right) { b.x = right; b.vx = -b.vx * BOUNCE; if (b.id == 0 && first_hit < 0) first_hit = -2; }
        if (b.y < top) { b.y = top; b.vy = -b.vy * BOUNCE; if (b.id == 0 && first_hit < 0) first_hit = -2; }
        if (b.y > bottom) { b.y = bottom; b.vy = -b.vy * BOUNCE; if (b.id == 0 && first_hit < 0) first_hit = -2; }
    }

    // Ball-ball collisions
    for (size_t i = 0; i < balls.size(); i++) {
        if (balls[i].pocketed) continue;
        for (size_t j = i + 1; j < balls.size(); j++) {
            if (balls[j].pocketed) continue;
            auto& a = balls[i]; auto& b = balls[j];
            double dx = b.x - a.x, dy = b.y - a.y;
            double dist = sqrt(dx*dx + dy*dy);
            double min_dist = BALL_R * 2;
            if (dist < min_dist && dist > 0) {
                double nx = dx / dist, ny = dy / dist;
                double overlap = min_dist - dist;
                a.x -= nx * overlap / 2; a.y -= ny * overlap / 2;
                b.x += nx * overlap / 2; b.y += ny * overlap / 2;
                double dvx = a.vx - b.vx, dvy = a.vy - b.vy;
                double dvn = dvx * nx + dvy * ny;
                if (dvn > 0) {
                    a.vx -= dvn * nx; a.vy -= dvn * ny;
                    b.vx += dvn * nx; b.vy += dvn * ny;
                }
                if (first_hit < 0) {
                    if (a.id == 0) first_hit = b.id;
                    else if (b.id == 0) first_hit = a.id;
                }
            }
        }
    }

    // Pocket detection
    for (auto& b : balls) {
        if (b.pocketed) continue;
        for (auto& p : pockets) {
            double dx = b.x - p.x, dy = b.y - p.y;
            if (sqrt(dx*dx + dy*dy) < POCKET_R) {
                b.pocketed = true;
                b.vx = 0; b.vy = 0;
                if (b.id == 0) {
                    foul = true;
                } else {
                    pocketed_this_turn.push_back(b.id);
                }
                break;
            }
        }
    }

    if (!any_moving) {
        balls_moving = false;
        end_turn();
    }
}

void end_turn() {
    turn_over = true;
    int player = current_player;

    if (foul) {
        show_hint("犯规！对方自由球");
        current_player = (player == 1) ? 2 : 1;
        balls[0].pocketed = false;
        balls[0].x = CUSHION + TABLE_W * 0.25;
        balls[0].y = CUSHION + TABLE_H * 0.5;
        balls[0].vx = 0; balls[0].vy = 0;
        place_mode = true;
        return;
    }

    if (first_hit < 0) {
        show_hint("未碰球！对方自由球");
        current_player = (player == 1) ? 2 : 1;
        balls[0].pocketed = false;
        balls[0].x = CUSHION + TABLE_W * 0.25;
        balls[0].y = CUSHION + TABLE_H * 0.5;
        balls[0].vx = 0; balls[0].vy = 0;
        place_mode = true;
        return;
    }

    // Assign groups
    if (player_groups[1] == 0 && player_groups[2] == 0) {
        for (int pid : pocketed_this_turn) {
            int g = get_group(pid);
            if (g) {
                player_groups[player] = g;
                player_groups[(player == 1) ? 2 : 1] = (g == 1) ? 2 : 1;
                show_hint("玩家" + std::to_string(player) + "获得" + ((g == 1) ? "实心球" : "条纹球"));
                break;
            }
        }
    }

    // Check win
    if (check_win(player)) {
        game_over = true;
        hint_text = "玩家 " + std::to_string(player) + " 获胜！";
        return;
    }

    // Check 8-ball pocketed early
    for (int pid : pocketed_this_turn) {
        if (pid == 8) {
            int g = player_groups[player];
            bool all_done = true;
            int s = (g == 1) ? 1 : 9, e = (g == 1) ? 7 : 15;
            for (int id = s; id <= e; id++) {
                for (auto& b : balls) {
                    if (b.id == id && !b.pocketed) { all_done = false; break; }
                }
                if (!all_done) break;
            }
            if (!all_done) {
                game_over = true;
                hint_text = "玩家 " + std::to_string((player == 1) ? 2 : 1) + " 获胜！";
                return;
            }
        }
    }

    bool scored = false;
    for (int pid : pocketed_this_turn) {
        if (pid == 8) continue;
        int g = get_group(pid);
        if (g == player_groups[player] || player_groups[player] == 0) {
            scored = true; break;
        }
    }

    if (scored) {
        show_hint("玩家" + std::to_string(player) + " 进球，继续击球");
        turn_over = false; first_hit = -1; pocketed_this_turn.clear();
    } else {
        current_player = (player == 1) ? 2 : 1;
        show_hint("轮到玩家 " + std::to_string(current_player));
        turn_over = false; first_hit = -1; pocketed_this_turn.clear();
    }
}

void render_ui() {
    // Player info
    SDL_Color white = {255,255,255,255};
    SDL_Color gray = {180,180,180,255};
    draw_text("玩家: " + std::to_string(current_player), 20, WINDOW_H - 40, white, font);

    int g = player_groups[current_player];
    std::string group_str = "未定";
    SDL_Color group_col = {128,128,128,255};
    if (g == 1) { group_str = "实心球"; group_col = {231,76,60,255}; }
    else if (g == 2) { group_str = "条纹球"; group_col = {241,196,15,255}; }
    draw_text("球组: " + group_str, 120, WINDOW_H - 40, group_col, font);

    // Hint
    if (!hint_text.empty() && SDL_GetTicks() < hint_timer) {
        draw_text(hint_text, 260, WINDOW_H - 40, gray, font);
    } else if (SDL_GetTicks() >= hint_timer) {
        hint_text.clear();
    }

    // Game over overlay
    if (game_over) {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 180);
        SDL_Rect overlay = {0, 0, WINDOW_W, WINDOW_H - 50};
        SDL_RenderFillRect(renderer, &overlay);
        draw_text(hint_text, WINDOW_W/2 - 120, WINDOW_H/2 - 80, {255,255,0,255}, font);
        draw_text("按R重新开始", WINDOW_W/2 - 80, WINDOW_H/2 - 30, white, font);
    }

    // Place mode hint
    if (place_mode && !game_over) {
        draw_text("自由球 - 点击放置白球", WINDOW_W/2 - 100, CUSHION + TABLE_H/2 - 20, {255,255,0,255}, font);
    }
}

int main(int argc, char* argv[]) {
    load_config();
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError());
        return 1;
    }
    if (TTF_Init() < 0) {
        fprintf(stderr, "TTF initialization failed: %s\n", TTF_GetError());
        SDL_Quit();
        return 1;
    }

    window = SDL_CreateWindow("Pool Game - SDL", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_W, WINDOW_H, 0);
    if (!window) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        TTF_Quit();
        SDL_Quit();
        return 1;
    }
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        fprintf(stderr, "Renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    char* basePath = SDL_GetBasePath();
    std::string fontDir = basePath ? std::string(basePath) + "fonts/" : "fonts/";
    if (basePath) SDL_free(basePath);

    std::string fontPaths[] = {
        fontDir + "SimHei.ttf",
        fontDir + "msyh.ttc",
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/msyh.ttc"
    };
    for (auto& path : fontPaths) {
        font = TTF_OpenFont(path.c_str(), 18);
        if (font) break;
    }
    if (!font) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Font Error", "Failed to load font. Please ensure fonts/SimHei.ttf exists.", window);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    for (auto& path : fontPaths) {
        font_small = TTF_OpenFont(path.c_str(), 9);
        if (font_small) break;
    }
    if (!font_small) font_small = font;

    srand((unsigned)time(NULL));
    reset_game();

    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;

            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_r) {
                reset_game();
            }

            if (game_over) continue;

            if (place_mode) {
                if (event.type == SDL_MOUSEMOTION) {
                    // Visual feedback handled in render
                }
                if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                    int mx = event.button.x;
                    int my = event.button.y;
                    if (mx > CUSHION + BALL_R && mx < CUSHION + TABLE_W - BALL_R &&
                        my > CUSHION + BALL_R && my < CUSHION + TABLE_H - BALL_R) {
                        balls[0].x = mx;
                        balls[0].y = my;
                        balls[0].pocketed = false;
                        balls[0].vx = 0; balls[0].vy = 0;
                        place_mode = false;
                        turn_over = false;
                        first_hit = -1;
                        pocketed_this_turn.clear();
                        foul = false;
                        show_hint("轮到玩家 " + std::to_string(current_player));
                    }
                }
                continue;
            }

            if (balls_moving || turn_over) continue;

            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                Ball& white = balls[0];
                if (white.pocketed) continue;
                double dx = event.button.x - white.x;
                double dy = event.button.y - white.y;
                if (sqrt(dx*dx + dy*dy) < BALL_R * 2.5) {
                    aiming = true;
                    aim_start = {(double)white.x, (double)white.y};
                    aim_end = {(double)event.button.x, (double)event.button.y};
                }
            }

            if (event.type == SDL_MOUSEMOTION && aiming) {
                aim_end = {(double)event.motion.x, (double)event.motion.y};
            }

            if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT && aiming) {
                aiming = false;
                double dx = aim_start.x - aim_end.x;
                double dy = aim_start.y - aim_end.y;
                double dist = sqrt(dx*dx + dy*dy);
                if (dist > 5) {
                    double power = (dist / 8 < MAX_POWER) ? dist / 8 : MAX_POWER;
                    double angle = atan2(dy, dx);
                    balls[0].vx = cos(angle) * power;
                    balls[0].vy = sin(angle) * power;
                    balls_moving = true;
                    turn_over = true;
                }
                aim_start = {0, 0}; aim_end = {0, 0};
            }
        }

        update_physics();

        SDL_SetRenderDrawColor(renderer, 26, 26, 46, 255);
        SDL_RenderClear(renderer);

        draw_table();
        for (auto& b : balls) draw_ball(b);
        draw_aim_line();
        render_ui();

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    if (font) TTF_CloseFont(font);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    return 0;
}
