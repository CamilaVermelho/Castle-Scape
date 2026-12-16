#pragma once
#include "raylib.h"

#define MAX_BULLETS 1200

typedef struct Enemy Enemy;
typedef struct Player Player;

typedef enum {
	BULLET_PLAYER,
	BULLET_SKELETON,
	BULLET_SLIME
}bulletType;

typedef struct Bullet {
	Vector2 position;
	Vector2 direction;
	float radius;
	float speed;
	float damage;
	int lifeTime;
	bool active;
	bulletType type;
	float bulletCd;
}Bullet;

typedef struct PilhaIndices {
	int indices[MAX_BULLETS];
	int topo;
} PilhaIndices;

void criarPilha(PilhaIndices *pilha);
bool empilhar(PilhaIndices *pilha, int indice);
bool desempilhar(PilhaIndices *pilha, int *indice);
void initPool(Bullet bullets[], int maxBullets, PilhaIndices *pilha);

void defStBullet(Bullet *bullet, Vector2 initialPosition, Vector2 direction, bulletType type, Player *player);
void spawnBullet(Bullet bullets[], int mAX_BULLETS, Vector2 initialPosition, Vector2 direction, bulletType type, Player *player, PilhaIndices* pilha);
void drawBullet(Bullet bullet[], int mAX_BULLETS);
void updateBullet(Bullet bullet[], int mAX_BULLETS, PilhaIndices *pilha);
void checkBulletColl(Bullet bullet[], int MAX_BULLET, Enemy enemy[], int MAX_ENEMY, Player *player, PilhaIndices *pilha, Rectangle chao);