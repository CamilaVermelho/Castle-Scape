#include "raylib.h"
#include "raymath.h"
#include "resource_dir.h"
#include "player.h"
#include "enemy.h"
#include "bullet.h"
#include "map.h"

#define WIDTH 1280
#define HEIGHT 720
#define MAX_ENEMY 200
#ifndef MAX_BULLETS
#define MAX_BULLETS 1200
#endif
#define MAX_QUEUE 100
#define MAX_TEXTURE 10

typedef enum {
    PLAYING,
    PAUSED,
    GAME_OVER,
    WIN
} gameState;

SpawnQueue queue;
Player player;
Texture2D enemyTexture[MAX_TEXTURE];
Enemy enemy[MAX_ENEMY];
Bullet bullets[MAX_BULLETS];
PilhaIndices pilhaBullets;
gameState estadoAtual = PLAYING;
Rectangle chao = { 0, 528, 16000, HEIGHT - 528 };

void enqueueEnemyOrders(SpawnQueue *queue);
void dequeueEnemyOrders(SpawnQueue *queue, Enemy enemy[], int maxEnemy, Player *player, float frameTime, int width, int height);

int main()
{
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);
    SetTargetFPS(60);

    InitWindow(WIDTH, HEIGHT, "Hello Raylib");
    initPool(bullets, MAX_BULLETS, &pilhaBullets);

    SearchAndSetResourceDir("resources");


    InitAudioDevice();
    Music basicTheme = LoadMusicStream("Sounds/theme.wav");
    basicTheme.looping = true;
    SetMusicVolume(basicTheme, 0.6f);
    PlayMusicStream(basicTheme);

    Map mapa = { 0 };
    loadMap(&mapa, "Mapa/dungeon_1.tmj", "Mapa/Tilesetv3.png", 17);

    defStPlayer(&player, WIDTH, HEIGHT);


    inicializar(&queue);
    enqueueEnemyOrders(&queue);

    Rectangle continuePlaying = { WIDTH / 2.0f - 100, 280, 200, 50 };
    Rectangle quitGame = { WIDTH / 2.0f - 100, 360, 200, 50 };
    Rectangle resetGame = { WIDTH / 2.0f - 100, 360, 200, 50 };

    int cooldown = 0;
    int cooldownRespawn = 0;

    Camera2D camera = { 0 };

    camera.target = player.position;
    camera.offset = (Vector2){ GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f };
    camera.zoom = 1.1;

    while (!WindowShouldClose())
    {

        UpdateMusicStream(basicTheme);

        switch (estadoAtual)
        {
        case PLAYING:
        {
            float frameTime = GetFrameTime();

            movePlayer(&player, &chao);

            Rectangle gatilhoVitoria = { 16000, 0, 10, 880 };

            if (CheckCollisionRecs(player.hitbox, gatilhoVitoria)) {
                estadoAtual = WIN;
                break;
            }

            float halfViewWidth = camera.offset.x / camera.zoom;
            float mapWidth = (float)mapa.width * mapa.tileWidth;
            camera.target.x = player.position.x;
            if (camera.target.x < halfViewWidth) camera.target.x = halfViewWidth;
            if (camera.target.x > mapWidth - halfViewWidth)
                camera.target.x = mapWidth - halfViewWidth;
            camera.target.y = HEIGHT / 2.0f;

            moveEnemy(enemy, MAX_ENEMY, &player, &chao);
            updateEnemy(enemy, MAX_ENEMY, &player, bullets, &chao, &pilhaBullets);
            checkColl(enemy, MAX_ENEMY, &player);
            updateBullet(bullets, MAX_BULLETS, &pilhaBullets);
            checkBulletColl(bullets, MAX_BULLETS, enemy, MAX_ENEMY, &player, &pilhaBullets, chao);


            dequeueEnemyOrders(&queue, enemy, MAX_ENEMY, &player, frameTime, WIDTH, HEIGHT);

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && cooldown >= 45) {
                Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), camera);

                Vector2 playerCenter = {
                    player.position.x + player.hitbox.width / 2.0f,
                    player.position.y + player.hitbox.height / 2.0f
                };

                Vector2 directionP = Vector2Normalize(Vector2Subtract(mouseWorld, playerCenter));
                cooldown = 0;
                spawnBullet(bullets, MAX_BULLETS, playerCenter, directionP, BULLET_PLAYER, &player, &pilhaBullets);
            }
            else cooldown += 1;
            if (IsKeyPressed(KEY_F1))
                estadoAtual = PAUSED;

            if (player.life <= 0)
                estadoAtual = GAME_OVER;

            break;
        }

        case PAUSED:
        {
            if (CheckCollisionPointRec(GetMousePosition(), continuePlaying)) {
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                    estadoAtual = PLAYING;
            }

            if (CheckCollisionPointRec(GetMousePosition(), quitGame)) {
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    CloseWindow();
                    return 0;
                }
            }

            if (IsKeyPressed(KEY_F1))
                estadoAtual = PLAYING;

            break;
        }

        case WIN:
        case GAME_OVER:
        {
            if (CheckCollisionPointRec(GetMousePosition(), resetGame)) {
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {

                    defStPlayer(&player, WIDTH, HEIGHT);

                    camera.target = player.position;

                    for (int i = 0; i < MAX_ENEMY; i++) {
                        enemy[i].active = false;
                    }

                    initPool(bullets, MAX_BULLETS, &pilhaBullets);

                    inicializar(&queue);
                    enqueueEnemyOrders(&queue);

                    estadoAtual = PLAYING;
                }
            }

            break;
        }
        }


        BeginDrawing();

        ClearBackground(BLACK);


        BeginMode2D(camera);

        if (estadoAtual == PLAYING || estadoAtual == PAUSED)
            DrawRectangleRec(chao, PINK);

        drawMap(&mapa, camera, (Vector2) { 0, 0 });

        switch (estadoAtual)
        {
        case PLAYING:
        {
            drawPlayer(&player);
            drawEnemy(enemy, MAX_ENEMY);
            drawBullet(bullets, MAX_BULLETS);

            break;
        }

        case PAUSED:
        {
            drawPlayer(&player);
            drawEnemy(enemy, MAX_ENEMY);
            drawBullet(bullets, MAX_BULLETS);

            break;
        }

        case GAME_OVER:
        case WIN:
        {
            break;
        }
        }

        EndMode2D();

        switch (estadoAtual)
        {
        case PLAYING:
        {
            break;
        }

        case PAUSED:
        {
            DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(BLACK, 0.7f));

            DrawText("GAME PAUSED", WIDTH / 2 - MeasureText("GAME PAUSED", 40) / 2, 180, 40, WHITE);

            if (CheckCollisionPointRec(GetMousePosition(), continuePlaying)) {
                DrawRectangleRec(continuePlaying, LIGHTGRAY);
                DrawText("CONTINUE", WIDTH / 2 - MeasureText("CONTINUE", 20) / 2, continuePlaying.y + 15, 20, BLACK);
            }
            else {
                DrawRectangleRec(continuePlaying, DARKGRAY);
                DrawText("CONTINUE", WIDTH / 2 - MeasureText("CONTINUE", 20) / 2, continuePlaying.y + 15, 20, WHITE);
            }

            if (CheckCollisionPointRec(GetMousePosition(), quitGame)) {
                DrawRectangleRec(quitGame, LIGHTGRAY);
                DrawText("QUIT GAME", WIDTH / 2 - MeasureText("QUIT GAME", 20) / 2, quitGame.y + 15, 20, BLACK);
            }
            else {
                DrawRectangleRec(quitGame, DARKGRAY);
                DrawText("QUIT GAME", WIDTH / 2 - MeasureText("QUIT GAME", 20) / 2, quitGame.y + 15, 20, WHITE);
            }

            break;
        }

        case GAME_OVER:
        {
            DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(MAROON, 0.8f));

            DrawText("GAME OVER", WIDTH / 2 - MeasureText("GAME OVER", 50) / 2, 200, 50, WHITE);

            if (CheckCollisionPointRec(GetMousePosition(), resetGame)) {
                DrawRectangleRec(resetGame, LIGHTGRAY);
                DrawText("RESTART", WIDTH / 2 - MeasureText("RESTART", 20) / 2, resetGame.y + 15, 20, BLACK);
            }
            else {
                DrawRectangleRec(resetGame, DARKGRAY);
                DrawText("RESTART", WIDTH / 2 - MeasureText("RESTART", 20) / 2, resetGame.y + 15, 20, WHITE);
            }

            break;
        }

        case WIN:
        {
            DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(DARKGREEN, 0.8f));

            DrawText("YOU WIN", WIDTH / 2 - MeasureText("YOU WIN", 50) / 2,
                200, 50, WHITE);

            if (CheckCollisionPointRec(GetMousePosition(), resetGame)) {
                DrawRectangleRec(resetGame, LIGHTGRAY);
                DrawText("RESTART", WIDTH / 2 - MeasureText("RESTART", 20) / 2, resetGame.y + 15, 20, BLACK);
            }
            else {
                DrawRectangleRec(resetGame, DARKGRAY);
                DrawText("RESTART", WIDTH / 2 - MeasureText("RESTART", 20) / 2, resetGame.y + 15, 20, WHITE);
            }

            break;
        }
        }

        EndDrawing();
    }

    unloadMap(&mapa);

    UnloadMusicStream(basicTheme);
    CloseAudioDevice();

    CloseWindow();
    return 0;
}

void enqueueEnemyOrders(SpawnQueue *queue, int *cooldownSpawn)
{

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);
    enqueue(queue, ENEMY_GHOST, 1.5f);
    enqueue(queue, ENEMY_SLIME, 1.5f);
    enqueue(queue, ENEMY_SKELETON, 1.5f);

}

void dequeueEnemyOrders(SpawnQueue *queue, Enemy enemy[], int maxEnemy, Player *player, float frameTime, int width, int height)
{
    EnemiesType type;
    while (dequeue(queue, &type, frameTime)) {
        spawnEnemy(enemy, type, maxEnemy, player, width, height);
    }
}
