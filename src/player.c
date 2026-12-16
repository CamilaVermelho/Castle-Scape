#include "player.h"

#define PLAYER_FRAME_SIZE 64

static Texture2D idleRunningTexture;
static Texture2D jumpingTexture;
static Texture2D normalAttackTexture;
static bool playerTexturesLoaded = false;
static bool facingRight = true;
static bool playerSpriteGrounded = false;
static float animationTimer = 0.0f;
static float jumpTimer = 0.0f;
static float attackTimer = 0.0f;
static bool attackActive = false;

static void loadPlayerTextures(void);
static void drawPlayerSprite(Player *player);

void defStPlayer(Player,*player, int width, int height) {
	loadPlayerTextures();
	attackActive = false;
	animationTimer = 0.0f;
	jumpTimer = 0.0f;
	facingRight = true;

	player->position.x = width * 0.10;
	player->position.y = height * 0.8;
	player->hitbox.x = player->position.x;
	player->hitbox.y = player->position.y;
	player->hitbox.width = width * 0.02;
	player->hitbox.height = height * 0.05;
	player->life = 120;
	player->damage = 100;
	player->speed = 6.7;

	player->damageCd = 0;
	player->damageCdMax = 1.5f;
}

void movePlayer(Player *player, Rectangle chao[]) {
	if (IsKeyDown(KEY_D)) {
		player->position.x += player->speed;
	}
	if (IsKeyDown(KEY_A)) {
		player->position.x -= player->speed;
	}
	if (IsKeyDown(KEY_W) && player->tanochao) {
		player->vspeed = -10; 
		player->tanochao = false;
	}
	if (!player->tanochao) {
		player->vspeed += 0.5f; 
		player->position.y += player->vspeed;
	}
	player->hitbox.x = player->position.x;
	player->hitbox.y = player->position.y;

	if (CheckCollisionRecs(player->hitbox, chao[0])) {
		if (player->vspeed >= 0) {
			player->position.y = chao[0].y - player->hitbox.height;
			player->hitbox.y = player->position.y;

			player->vspeed = 0;
			player->tanochao = true;
		}
	}
	else {
		player->tanochao = false;
	}

}

void drawPlayer(Player *player) {
	player->hitbox.x = player->position.x;
	player->hitbox.y = player->position.y;
	drawPlayerSprite(player);
}

void killPlayer(Player *player) { 
	if (player->life <= 0) {
		player->vspeed = 0;
		player->speed = 0;
	}
}

void updatePlayer(Player *player, Rectangle chao[]) {
	movePlayer(&player, chao);

	if (player->life <= 0) {
	killPlayer(&player);
	}
}

static void loadPlayerTextures(void) {
	if (playerTexturesLoaded) return;

	idleRunningTexture = LoadTexture("Sprites/ArcherHero/Final/Idle and running.png");
	jumpingTexture = LoadTexture("Sprites/ArcherHero/Final/Jumping.png");
	normalAttackTexture = LoadTexture("Sprites/ArcherHero/Final/Normal Attack.png");
	playerTexturesLoaded = true;
}

static void drawPlayerSprite(Player *player) {
	if (IsKeyDown(KEY_A)) facingRight = false;
	if (IsKeyDown(KEY_D)) facingRight = true;
	if (player->tanochao) playerSpriteGrounded = true;
	else if (player->vspeed != 0.0f) playerSpriteGrounded = false;

	float frameTime = GetFrameTime();
	Rectangle source = { 0 };
	Texture2D *texture = &idleRunningTexture;
	int frame = 0;

	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
		attackActive = true;
		attackTimer = 0.0f;
	}

	if (!playerSpriteGrounded) {
		jumpTimer += frameTime;
		frame = (int)(jumpTimer / 0.10f);
		if (frame > 7) frame = 7;
		texture = &jumpingTexture;
		source = (Rectangle){ frame * PLAYER_FRAME_SIZE, 0, PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE };
	}
	else if (attackActive) {
		attackTimer += frameTime;
		frame = (int)(attackTimer / 0.075f);
		if (frame >= 11) {
			attackActive = false;
		}
		else {
			texture = &normalAttackTexture;
			if (frame < 8) {
				source = (Rectangle){ frame * PLAYER_FRAME_SIZE, 0, PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE };
			}
			else {
				source = (Rectangle){ (frame - 8) * PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE };
			}
		}
	}

	if (playerSpriteGrounded && !attackActive) {
		jumpTimer = 0.0f;

		if (IsKeyDown(KEY_A) || IsKeyDown(KEY_D)) {
			animationTimer += frameTime;
			frame = (int)(animationTimer / 0.10f) % 8;
			source = (Rectangle){ frame * PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE };
		}
		else {
			animationTimer = 0.0f;
			source = (Rectangle){ 0, 0, PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE };
		}
	}

	if (idleRunningTexture.id == 0 || jumpingTexture.id == 0 || normalAttackTexture.id == 0) {
		DrawRectangle(player->hitbox.x, player->hitbox.y, player->hitbox.width, player->hitbox.height, PINK);
		return;
	}

	if (!facingRight) {
		source.width = -PLAYER_FRAME_SIZE;
	}

	Rectangle destination = {
		player->position.x - (PLAYER_FRAME_SIZE - player->hitbox.width) / 2.0f,
		player->position.y + player->hitbox.height - PLAYER_FRAME_SIZE + 12.0f,
		PLAYER_FRAME_SIZE,
		PLAYER_FRAME_SIZE
	};
	DrawTexturePro(*texture, source, destination, (Vector2){ 0, 0 }, 0.0f, WHITE);
}
