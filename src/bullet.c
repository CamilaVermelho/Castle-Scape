#include "raylib.h"
#include "raymath.h"
#include "bullet.h"
#include "enemy.h"
#include "player.h"

void criarPilha(PilhaIndices *pilha) {
	if (pilha == NULL) return;
	pilha->topo = -1;
}

bool empilhar(PilhaIndices *pilha, int indice) {
	if (pilha == NULL || pilha->topo >= MAX_BULLETS - 1) return false;
	if (indice < 0 || indice >= MAX_BULLETS) return false;

	pilha->indices[++pilha->topo] = indice;
	return true;
}

bool desempilhar(PilhaIndices *pilha, int *indice) {
	if (pilha == NULL || indice == NULL || pilha->topo < 0) return false;

	*indice = pilha->indices[pilha->topo--];
	return true;
}

void initPool(Bullet bullets[], int maxBullets, PilhaIndices *pilha) {
	if (bullets == NULL || pilha == NULL || maxBullets < 0 || maxBullets > MAX_BULLETS) return;

	criarPilha(pilha);
	for (int i = 0; i < maxBullets; i++) {
		bullets[i].active = false;
		empilhar(pilha, i);
	}
}

void defStBullet(Bullet *bullet, Vector2 initialPosition, Vector2 direction, bulletType type, Player *player) {
	switch (type) {
	case BULLET_PLAYER:
		bullet->position = initialPosition;
		bullet->direction = direction;
		bullet->radius = 4;
		bullet->speed = 6;
		bullet->damage = player->damage;
		bullet->lifeTime = 300;
		bullet->type = type;
		bullet->bulletCd = 1.0f;
		break;
	case BULLET_SKELETON:
		bullet->position = initialPosition;
		bullet->direction = direction;
		bullet->radius = 4;
		bullet->speed = 6;
		bullet->damage = 15;
		bullet->lifeTime = 300;
		bullet->type = type;
		bullet->bulletCd = 2.0f;
		break;
	case BULLET_SLIME:
		bullet->position = initialPosition;
		bullet->direction = direction;
		bullet->radius = 4;
		bullet->speed = 2;
		bullet->damage = 10;
		bullet->lifeTime = 300;
		bullet->type = type;
		bullet->bulletCd = 4.0f;
		break;

	}
}

void spawnBullet(Bullet bullets[], int mAX_BULLETS, Vector2 initialPosition, Vector2 direction, bulletType type, Player *player, PilhaIndices *pilha) {
	int indice;
	if (bullets == NULL || pilha == NULL || !desempilhar(pilha, &indice)) return;
	if (indice < 0 || indice >= mAX_BULLETS) {
		empilhar(pilha, indice);
		return;
	}

	defStBullet(&bullets[indice], initialPosition, direction, type, player);
	bullets[indice].active = true;
}

void drawBullet(Bullet bullet[], int mAX_BULLETS) {
	for (int i = 0; i < mAX_BULLETS; i++) {
		if (!bullet[i].active) continue;


		if (bullet[i].type == BULLET_PLAYER) {
			DrawCircleV(bullet[i].position, bullet[i].radius, BLUE);
		}
		if (bullet[i].type == BULLET_SKELETON) {
			DrawCircleV(bullet[i].position, bullet[i].radius, ORANGE);
		}
		if (bullet[i].type == BULLET_SLIME) {
			DrawCircleV(bullet[i].position, bullet[i].radius, RED);
		}
	}
}

void updateBullet(Bullet bullet[], int mAX_BULLETS, PilhaIndices *pilha) {
	for (int i = 0; i < mAX_BULLETS; i++) {
		if (!bullet[i].active) continue;

		bullet[i].position.x += bullet[i].direction.x * bullet[i].speed;
		bullet[i].position.y += bullet[i].direction.y * bullet[i].speed;

		bullet[i].lifeTime -= 1;

		if (bullet[i].lifeTime <= 0) {
			bullet[i].active = false;
			empilhar(pilha, i);
		}

	}
}

void checkBulletColl(Bullet bullet[], int mAX_BULLET, Enemy enemy[], int MAX_ENEMY, Player *player, PilhaIndices *pilha, Rectangle chao) {
	for (int i = 0; i < mAX_BULLET; i++) {
		if (!bullet[i].active) continue;

		if (bullet[i].type == BULLET_PLAYER) {
			for (int j = 0; j < MAX_ENEMY; j++) {
				if (!enemy[j].active) continue;

				if (CheckCollisionCircleRec(bullet[i].position, bullet[i].radius, enemy[j].hitbox)) {
					bullet[i].active = false;
					empilhar(pilha, i);
					enemy[j].life -= bullet[i].damage;
					break;
				}
				if (CheckCollisionCircleRec(bullet[i].position, bullet[i].radius, chao)) {
					bullet[i].active = false;
					empilhar(pilha, i);
				}
			}
		}
		else {
			if (CheckCollisionCircleRec(bullet[i].position, bullet[i].radius, player->hitbox)) {
				bullet[i].active = false;
				empilhar(pilha, i);
				player->life -= bullet[i].damage;
			}
			if (CheckCollisionCircleRec(bullet[i].position, bullet[i].radius, chao)) {
				bullet[i].active = false;
				empilhar(pilha, i);
			}
		}
	}
}