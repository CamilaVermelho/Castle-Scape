#pragma once
#include "raylib.h"
#include "cJSON.h"
#include <stdlib.h>
#include <stdio.h>

typedef struct Map {
	int width; 
	int height; 
	int tileWidth; 
	int tileHeight; 
	int tilesetColumns;
	int layerCount;
	int *tiles;
	Texture2D tileset;
}Map;

bool loadMap(Map* mapa, const char* arquivo, const char* tilesetArquivo, int tilesetColumns);
void drawMap(const Map* mapa, Camera2D camera, Vector2 offset);
void unloadMap(Map* mapa);
