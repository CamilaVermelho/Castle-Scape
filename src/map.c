#include "map.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

static bool readJsonInt(const cJSON* object, const char* name, int* value)
{
	const cJSON* item = cJSON_GetObjectItemCaseSensitive(object, name);
	if (!cJSON_IsNumber(item)) return false;
	*value = item->valueint;
	return true;
}

bool loadMap(Map* mapa, const char* arquivo, const char* tilesetArquivo, int tilesetColumns)
{
	if (mapa == NULL || arquivo == NULL || tilesetArquivo == NULL || tilesetColumns <= 0) return false;
	memset(mapa, 0, sizeof(*mapa));

	char* content = LoadFileText(arquivo);
	if (content == NULL) return false;
	cJSON* root = cJSON_Parse(content);
	UnloadFileText(content);
	if (root == NULL) return false;

	bool valid = readJsonInt(root, "width", &mapa->width)
		&& readJsonInt(root, "height", &mapa->height)
		&& readJsonInt(root, "tilewidth", &mapa->tileWidth)
		&& readJsonInt(root, "tileheight", &mapa->tileHeight);
	const cJSON* layers = cJSON_GetObjectItemCaseSensitive(root, "layers");
	if (!valid || mapa->width <= 0 || mapa->height <= 0 || mapa->tileWidth <= 0 ||
		mapa->tileHeight <= 0 || !cJSON_IsArray(layers)) {
		cJSON_Delete(root);
		memset(mapa, 0, sizeof(*mapa));
		return false;
	}

	size_t tileCount = (size_t)mapa->width * (size_t)mapa->height;
	cJSON* layer;
	cJSON_ArrayForEach(layer, (cJSON*)layers) {
		const cJSON* type = cJSON_GetObjectItemCaseSensitive(layer, "type");
		if (!cJSON_IsString(type) || strcmp(type->valuestring, "tilelayer") != 0) continue;
		const cJSON* data = cJSON_GetObjectItemCaseSensitive(layer, "data");
		if (!cJSON_IsArray(data) || (size_t)cJSON_GetArraySize(data) != tileCount) {
			cJSON_Delete(root);
			memset(mapa, 0, sizeof(*mapa));
			return false;
		}
		mapa->layerCount++;
	}
	if (mapa->layerCount == 0 || tileCount > SIZE_MAX / (size_t)mapa->layerCount / sizeof(*mapa->tiles)) {
		cJSON_Delete(root);
		memset(mapa, 0, sizeof(*mapa));
		return false;
	}
	mapa->tiles = (int*)malloc(tileCount * (size_t)mapa->layerCount * sizeof(*mapa->tiles));
	if (mapa->tiles == NULL) {
		cJSON_Delete(root);
		memset(mapa, 0, sizeof(*mapa));
		return false;
	}
	int layerIndex = 0;
	cJSON_ArrayForEach(layer, (cJSON*)layers) {
		const cJSON* type = cJSON_GetObjectItemCaseSensitive(layer, "type");
		if (!cJSON_IsString(type) || strcmp(type->valuestring, "tilelayer") != 0) continue;
		const cJSON* data = cJSON_GetObjectItemCaseSensitive(layer, "data");
		size_t i = 0;
		const cJSON* gid;
		cJSON_ArrayForEach(gid, (cJSON*)data) {
			if (!cJSON_IsNumber(gid) || gid->valuedouble < 0) {
				free(mapa->tiles);
				mapa->tiles = NULL;
				cJSON_Delete(root);
				memset(mapa, 0, sizeof(*mapa));
				return false;
			}
			mapa->tiles[(size_t)layerIndex * tileCount + i] = gid->valueint;
			i++;
		}
		layerIndex++;
	}
	cJSON_Delete(root);

	mapa->tilesetColumns = tilesetColumns;
	mapa->tileset = LoadTexture(tilesetArquivo);
	if (mapa->tileset.id == 0) {
		free(mapa->tiles);
		memset(mapa, 0, sizeof(*mapa));
		return false;
	}
	SetTextureFilter(mapa->tileset, TEXTURE_FILTER_POINT);
	return true;
}

void drawMap(const Map* mapa, Camera2D camera, Vector2 offset)
{
	if (mapa == NULL || mapa->tiles == NULL || mapa->tileset.id == 0) return;
	Vector2 corners[4] = {
		GetScreenToWorld2D((Vector2){ 0, 0 }, camera),
		GetScreenToWorld2D((Vector2){ (float)GetScreenWidth(), 0 }, camera),
		GetScreenToWorld2D((Vector2){ 0, (float)GetScreenHeight() }, camera),
		GetScreenToWorld2D((Vector2){ (float)GetScreenWidth(), (float)GetScreenHeight() }, camera)
	};
	float minX = corners[0].x, maxX = corners[0].x;
	float minY = corners[0].y, maxY = corners[0].y;
	for (int i = 1; i < 4; i++) {
		if (corners[i].x < minX) minX = corners[i].x;
		if (corners[i].x > maxX) maxX = corners[i].x;
		if (corners[i].y < minY) minY = corners[i].y;
		if (corners[i].y > maxY) maxY = corners[i].y;
	}
	int firstX = (int)floorf((minX - offset.x) / mapa->tileWidth);
	int firstY = (int)floorf((minY - offset.y) / mapa->tileHeight);
	int lastX = (int)ceilf((maxX - offset.x) / mapa->tileWidth)+55;
	int lastY = (int)ceilf((maxY - offset.y) / mapa->tileHeight)+80;
	if (firstX < 0) firstX = 0;
	if (firstY < 0) firstY = 0;
	if (firstX > mapa->width) firstX = mapa->width;
	if (firstY > mapa->height) firstY = mapa->height;
	if (lastX < 0) lastX = 0;
	if (lastY < 0) lastY = 0;
	if (lastX > mapa->width) lastX = mapa->width;
	if (lastY > mapa->height) lastY = mapa->height;

	size_t tileCount = (size_t)mapa->width * (size_t)mapa->height;
	for (int layer = 0; layer < mapa->layerCount; layer++) {
	for (int y = firstY; y < lastY; y++) {
		for (int x = firstX; x < lastX; x++) {
			// Tiled stores empty cells as 0; the remaining GIDs are one-based.
			int gid = mapa->tiles[(size_t)layer * tileCount + y * mapa->width + x] & 0x1fffffff;
			if (gid == 0) continue;
			int tile = gid - 1;
			int sourceX = (tile % mapa->tilesetColumns) * mapa->tileWidth;
			int sourceY = (tile / mapa->tilesetColumns) * mapa->tileHeight;
			if (sourceX + mapa->tileWidth > mapa->tileset.width ||
				sourceY + mapa->tileHeight > mapa->tileset.height) continue;

			Rectangle source = { (float)sourceX, (float)sourceY,
				(float)mapa->tileWidth, (float)mapa->tileHeight };
			Vector2 destination = { offset.x + x * mapa->tileWidth,
				offset.y + y * mapa->tileHeight };
			DrawTextureRec(mapa->tileset, source, destination, WHITE);
		}
	}
	}
}

void unloadMap(Map* mapa)
{
	if (mapa == NULL) return;
	if (mapa->tileset.id != 0) UnloadTexture(mapa->tileset);
	free(mapa->tiles);
	memset(mapa, 0, sizeof(*mapa));
}
