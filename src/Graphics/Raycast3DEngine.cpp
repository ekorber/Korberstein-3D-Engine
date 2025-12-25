#include "Raycast3DEngine.h"
#include "GLRenderer.h"
#include "../Controls/InputControls.h"
#include "../Map.h"
#include "../Sprite.h"
#include "../GameState.h"
#include "../../images/doors.ppm"
#include "../../images/brick.ppm"
#include <iostream>
#include <algorithm>

#define PI 3.14159f
#define PI2 PI * 0.5f
#define PI3 PI * 1.5f
#define RAD 0.0174533f	// one degree in radians
#define DEG 57.2957795f  // on radian in degrees

static float playerPosX = 200, playerPosY = 100, playerDX = 0, playerDY = 0, playerAngle = 0;
static float moveSpeed = 300;
static float rotSpeed = 4;
static int log2MapBlockSize = 0;

// Sprite system
Sprite sprites[MAX_SPRITES];
int numSprites = 0;

// Depth buffer for sprite rendering
static float depthBuffer[600];

//Initialization
void raycastRendererInit(int screenW, int screenH) {
	init(screenW, screenH);
	log2MapBlockSize = (int) log2(mapBlockSize);
	initSprites();
	initGameState();
}

void initSprites() {
	numSprites = 0;

	// Clear all sprites
	for (int i = 0; i < MAX_SPRITES; i++) {
		sprites[i].type = 0;
		sprites[i].state = 0;
		sprites[i].x = 0;
		sprites[i].y = 0;
		sprites[i].distance = 0;
	}

	// Add test sprites to the map
	// Lamp in center of room
	sprites[numSprites].type = 1;
	sprites[numSprites].x = 192;
	sprites[numSprites].y = 192;
	numSprites++;

	// Barrel
	sprites[numSprites].type = 2;
	sprites[numSprites].x = 128;
	sprites[numSprites].y = 256;
	numSprites++;

	// Pillar
	sprites[numSprites].type = 3;
	sprites[numSprites].x = 320;
	sprites[numSprites].y = 192;
	numSprites++;

	// Green object
	sprites[numSprites].type = 4;
	sprites[numSprites].x = 256;
	sprites[numSprites].y = 128;
	numSprites++;

	// Additional lamps
	sprites[numSprites].type = 1;
	sprites[numSprites].x = 160;
	sprites[numSprites].y = 160;
	numSprites++;

	sprites[numSprites].type = 2;
	sprites[numSprites].x = 224;
	sprites[numSprites].y = 224;
	numSprites++;
}

float get2DVectorLength(float ax, float ay, float bx, float by) {
	return sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
}

/*	Sets new angle value, keeping it between 0 and (2 * PI). Wraps around if out of bounds */
float getNewAngleSafely(float newAngle) {
	
	//Prevent new value from going out of bounds
	if (newAngle < 0) {
		newAngle += 2.0f * 3.14159f;
	}
	if (newAngle > 2 * 3.14159) {
		newAngle -= 2.0f * 3.14159f;
	}

	return newAngle;
}

void draw3DMap(float drawThickness = 1.0f) {
	
	const int numRays = screenWidth / drawThickness;
	const int maxCheckDepth = 8;
	
	//The x, y coordinates where the ray hits a grid intersection
	float rayHitX = 0, rayHitY = 0;

	//The x, y distances from one grid intersection to the next
	float xOffset = 0, yOffset = 0;

	//The angle the ray is facing, in radians
	float rayAngle = getNewAngleSafely(playerAngle - RAD * 30.0f);

	setPointSize(drawThickness);
	startDrawingPoints();

	//Render each vertical slice of graphics on-screen
	for (int x = 0; x < numRays; x++) {

		//Precalculate tan-related values
		float rayTanShifted = tan(rayAngle + PI2);
		float rayNegativeTan = -tan(rayAngle);

		//Setup horizontal and vertical ray values
		float distHor = 1000000, distVer = 1000000;
		float horRayPosX = playerPosX, horRayPosY = playerPosY;
		float verRayPosX = playerPosX, verRayPosY = playerPosY;

		int mapTileValueH = 0;
		int mapTileValueV = 0;

		/* ------------------------------------------------- */
		/* Calculate raycast hit for walls running West/East */
		/* ------------------------------------------------- */

		int checkDepth = 0;

		//If facing south
		if (rayAngle > PI) {

			// Round float down to integer, then bit shift digits down to divide by mapBlockSize,
			// and bit shift digits back up into its original slot, to multiply by mapBlockSize.
			
			// We're trying to find the first intersection of the ray and the grid, on the y-axis.
			rayHitY = (((int)playerPosY >> log2MapBlockSize) << log2MapBlockSize) - 0.0001f;

			// Player's x position, factoring in the angle the ray is facing,
			// along with the distance from the grid intersection.
			rayHitX = playerPosX + (rayTanShifted * (playerPosY - rayHitY));

			yOffset = -mapBlockSize;
			xOffset = mapBlockSize * rayTanShifted;
		}

		//If facing north
		if (rayAngle < PI) {

			//Same as above, but just adding mapBlockSize to check the block above the player
			rayHitY = (((int)playerPosY >> log2MapBlockSize) << log2MapBlockSize) + mapBlockSize;

			// Player's x position, factoring in the angle the ray is facing,
			// along with the distance from the grid intersection.
			rayHitX = playerPosX + (rayTanShifted * (playerPosY - rayHitY));

			yOffset = mapBlockSize;
			xOffset = -mapBlockSize * rayTanShifted;
		}

		//If facing directly east or west
		if (rayAngle == 0 || rayAngle == PI || rayAngle == 2 * PI) {
			rayHitX = playerPosX;
			rayHitY = playerPosY;
		}
		

		//Check grid, increasingly further out, until either a wall is found, or maxCheckDepth is reached
		while (checkDepth < maxCheckDepth) {
			int mapX = (int) rayHitX >> log2MapBlockSize;
			int mapY = (int) rayHitY >> log2MapBlockSize;
			int mapIndex = (mapY * mapLengthX) + mapX;

			//If hit wall
			if (mapIndex > 0 && mapIndex < (mapLengthX * mapLengthY) && mapWalls[mapIndex] > 0) {
				checkDepth = maxCheckDepth;

				horRayPosX = rayHitX;
				horRayPosY = rayHitY;

				distHor = get2DVectorLength(playerPosX, playerPosY, rayHitX, rayHitY);

				mapTileValueH = mapWalls[mapIndex];
				
			} else {	//Next grid piece
				rayHitX += xOffset;
				rayHitY += yOffset;
				checkDepth++;
			}
		}



		/* --------------------------------------------------- */
		/* Calculate raycast hit for walls running North/South */
		/* --------------------------------------------------- */

		checkDepth = 0;
		
		//If facing west
		if (rayAngle > PI2 || rayAngle < PI3) {

			// Round float down to integer, then bit shift digits down to divide by mapBlockSize,
			// and bit shift digits back up into its original slot, to multiply by mapBlockSize.

			// We're trying to find the first intersection of the ray and the grid, on the y-axis.
			rayHitX = (((int) playerPosX >> log2MapBlockSize) << log2MapBlockSize) - 0.0001f;

			// Player's x position, factoring in the angle the ray is facing,
			// along with the distance from the grid intersection.
			rayHitY = playerPosY + (rayNegativeTan * (playerPosX - rayHitX));

			xOffset = -mapBlockSize;
			yOffset = mapBlockSize * rayNegativeTan;
		}

		//If facing east
		if (rayAngle < PI2 || rayAngle > PI3) {

			//Same as above, but just adding mapBlockSize to check the block above the player
			rayHitX = (((int)playerPosX >> log2MapBlockSize) << log2MapBlockSize) + mapBlockSize;

			// Player's x position, factoring in the angle the ray is facing,
			// along with the distance from the grid intersection.
			rayHitY = playerPosY + (rayNegativeTan * (playerPosX - rayHitX));

			xOffset = mapBlockSize;
			yOffset = -mapBlockSize * rayNegativeTan;
		}

		//If facing north or south
		if (rayAngle == PI2 || rayAngle == PI3) {
			rayHitX = playerPosX;
			rayHitY = playerPosY;

			//Skips the upcoming loop
			checkDepth = maxCheckDepth;
		}

		//Check grid, increasingly further out, until either a wall is found, or maxCheckDepth is reached
		while (checkDepth < maxCheckDepth) {
			int mapX = (int)rayHitX >> log2MapBlockSize;
			int mapY = (int)rayHitY >> log2MapBlockSize;
			int mapIndex = (mapY * mapLengthX) + mapX;

			//If hit wall
			if (mapIndex > 0 && mapIndex < (mapLengthX * mapLengthY) && mapWalls[mapIndex] > 0) {
				checkDepth = maxCheckDepth;

				verRayPosX = rayHitX;
				verRayPosY = rayHitY;

				distVer = get2DVectorLength(playerPosX, playerPosY, rayHitX, rayHitY);

				mapTileValueV = mapWalls[mapIndex];
			}
			else {	//Next grid piece
				rayHitX += xOffset;
				rayHitY += yOffset;
				checkDepth++;
			}
		}



		/* ------------------------------------------------ */
		/* Select the shorter distance between the two rays */
		/* ------------------------------------------------ */

		float rayDist;
		float shadingValue;

		//Establish shortest distance to wall, between the horizontal and vertical rays
		if (distHor < distVer) {
			rayHitX = horRayPosX;
			rayHitY = horRayPosY;
			rayDist = distHor;
			shadingValue = 0.5;
		}
		else {
			rayHitX = verRayPosX;
			rayHitY = verRayPosY;
			rayDist = distVer;
			shadingValue = 1;
		}




		/* ----------------------------------------------- */
		/* Render the current vertical slice of the screen */
		/* ----------------------------------------------- */
		
		//Get rid of fisheye lens look
		float antiFisheyeAngle = getNewAngleSafely(playerAngle - rayAngle);
		rayDist *= cos(antiFisheyeAngle);

		// Store depth for sprite rendering
		depthBuffer[x] = rayDist;

		//Setup 3D walls
		float maxWallHeight = screenHeight;
		float lineHeight = (mapLengthX * mapLengthY * maxWallHeight) / rayDist;
		float textureStep = 32.0f / lineHeight;
		float textureYOffset = 0;

		if (lineHeight > maxWallHeight) {
			textureYOffset = (lineHeight - maxWallHeight) * 0.5f;
			lineHeight = maxWallHeight;
		}
		
		float heightOffset = (maxWallHeight * 0.5f) - (lineHeight * 0.5f);
		
		float textureX;
		float textureY = textureYOffset * textureStep;
		int mapTileValue = 0;

		//Fix potential texture orientation issues
		if (shadingValue == 0.5f) {
			textureX = (int)(rayHitX * 0.5f) % 32;
			
			//To fix x-mirror issue when facing north vs south
			if (rayAngle < PI) {
				textureX = 31 - textureX;
			}

			mapTileValue = mapTileValueH;
		}
		else {
			textureX = (int)(rayHitY * 0.5f) % 32;

			//To fix x-mirror issue when facing north vs south
			if (rayAngle > PI2 && rayAngle < PI3) {
				textureX = 31 - textureX;
			}

			mapTileValue = mapTileValueV;
		}

		//Draw 3D walls
		
		for (int y = 0; y < lineHeight; y++) {
			
			int pixel = ((int)textureY * 32 + (int)textureX) * 3;
			int r = 1, g = 1, b = 1;

			switch (mapTileValue) {
			case 1:
				r = brickTexture[pixel];
				g = brickTexture[pixel + 1];
				b = brickTexture[pixel + 2];
				break;
			case 2:
				r = doorsTexture[pixel];
				g = doorsTexture[pixel + 1];
				b = doorsTexture[pixel + 2];
				break;

			default:
				break;
			}

			setDrawColor(r * shadingValue, g * shadingValue, b * shadingValue);
			drawVertex(x * drawThickness, y + heightOffset);
			textureY += textureStep;
		}

		//Draw floor
		for (int y = lineHeight + heightOffset; y < screenHeight; y++) {
			setDrawColor(100, 100, 100);
			drawVertex(x * drawThickness, y);
		}

		//Draw ceiling
		for (int y = 0; y < heightOffset; y++) {
			setDrawColor(140, 140, 140);
			drawVertex(x * drawThickness, y);
		}

		/* -------------------------------------- */
		/* Prepare for next vertical render slice */
		/* -------------------------------------- */

		//Update angle for next iteration
		rayAngle = getNewAngleSafely(rayAngle + (RAD * drawThickness / 12.0f));
	}
	stopDrawing();
}

void draw2DMap() {

	float x0, y0;

	for (int x = 0; x < mapLengthX; x++) {
		for (int y = 0; y < mapLengthY; y++) {

			//If a wall
			if (mapWalls[(x * mapLengthY) + y] > 1) {
				setDrawColor(255, 255, 255);
			}
			else {
				setDrawColor(0, 0, 0);
			}


			x0 = x * mapBlockSize;
			y0 = y * mapBlockSize;
			
			drawRect(x0, y0, x0 + mapBlockSize, y0 + mapBlockSize, 2);
		}
	}
}

void drawPlayerOn2DMap() {
	setDrawColor(255, 0, 0);

	drawPoint(playerPosX, playerPosY, 8);
	drawLine(playerPosX, playerPosY, playerPosX + (playerDX * 15), playerPosY + (playerDY * 15), 3);
}

/* Useful for checking collisions against walls, or even doors that need to be opened */
bool isTileNearPlayer(float offsetValue, bool checkInFront, bool returnXAxisResult, int mapValue) {
	
	float xOffset = 0;
	float yOffset = 0;

	if (playerDX < 0) {
		xOffset = -offsetValue;
	}
	else {
		xOffset = offsetValue;
	}

	if (playerDY < 0) {
		yOffset = -offsetValue;
	}
	else {
		yOffset = offsetValue;
	}

	int playerGridPosX = playerPosX / mapBlockSize;
	int playerGridPosY = playerPosY / mapBlockSize;

	int gridPosXAddingOffset = (playerPosX + xOffset) / mapBlockSize;
	int gridPosXSubtractingOffset = (playerPosX - xOffset) / mapBlockSize;

	int gridPosYAddingOffset = (playerPosY + yOffset) / mapBlockSize;
	int gridPosYSubtractingOffset = (playerPosY - yOffset) / mapBlockSize;

	int mapIndex;

	if (checkInFront) {
		if (returnXAxisResult) {
			mapIndex = playerGridPosY * mapLengthX + gridPosXAddingOffset;
		}
		else {
			mapIndex = gridPosYAddingOffset * mapLengthX + playerGridPosX;
		}
	}
	else {
		if (returnXAxisResult) {
			mapIndex = playerGridPosY * mapLengthX + gridPosXSubtractingOffset;
		}
		else {
			mapIndex = gridPosYSubtractingOffset * mapLengthX + playerGridPosX;
		}
	}

	return (mapWalls[mapIndex] == mapValue);
}

int getIndexOfTileInFrontOfPlayer(float offsetValue, bool returnXAxisResult) {

	float xOffset = 0;
	float yOffset = 0;

	if (playerDX < 0) {
		xOffset = -offsetValue;
	}
	else {
		xOffset = offsetValue;
	}

	if (playerDY < 0) {
		yOffset = -offsetValue;
	}
	else {
		yOffset = offsetValue;
	}

	int playerGridPosX = playerPosX / mapBlockSize;
	int playerGridPosY = playerPosY / mapBlockSize;

	int gridPosXAddingOffset = (playerPosX + xOffset) / mapBlockSize;
	int gridPosYAddingOffset = (playerPosY + yOffset) / mapBlockSize;
	int mapIndex;

	if (returnXAxisResult) {
		mapIndex = playerGridPosY * mapLengthX + gridPosXAddingOffset;
	}
	else {
		mapIndex = gridPosYAddingOffset * mapLengthX + playerGridPosX;
	}

	return mapIndex;
}

void swapTileIfInFrontOfPlayer(int tileToDestroy, int replacementTile) {
	int index = getIndexOfTileInFrontOfPlayer(30, true);
	if (mapWalls[index] == tileToDestroy) {
		mapWalls[index] = replacementTile;
	}

	index = getIndexOfTileInFrontOfPlayer(30, false);
	if (mapWalls[index] == tileToDestroy) {
		mapWalls[index] = replacementTile;
	}
}

void renderSprites(float* depthBuffer) {
	// Calculate distance from player to each sprite
	for (int i = 0; i < numSprites; i++) {
		sprites[i].distance = get2DVectorLength(playerPosX, playerPosY, sprites[i].x, sprites[i].y);
	}

	// Sort sprites by distance (farthest first)
	std::sort(sprites, sprites + numSprites, [](const Sprite& a, const Sprite& b) {
		return a.distance > b.distance;
	});

	// Render each sprite
	for (int i = 0; i < numSprites; i++) {
		if (sprites[i].type == 0) continue;

		// Translate sprite position to relative to camera
		float spriteX = sprites[i].x - playerPosX;
		float spriteY = sprites[i].y - playerPosY;

		// Transform sprite with inverse camera matrix
		float invDet = 1.0f / (playerDX * (-playerDY) - (-playerDX) * playerDY);
		float transformX = invDet * ((-playerDY) * spriteX - (-playerDX) * spriteY);
		float transformY = invDet * (-playerDY * spriteX + playerDX * spriteY);

		// Skip if sprite is behind player
		if (transformY <= 0) continue;

		// Calculate sprite screen x position
		int spriteScreenX = (int)((screenWidth / 2) * (1 + transformX / transformY));

		// Calculate sprite height
		int spriteSize = 32;  // Sprite texture size
		int spriteHeight = abs((int)(screenHeight / transformY));
		int drawStartY = -spriteHeight / 2 + screenHeight / 2;
		if (drawStartY < 0) drawStartY = 0;
		int drawEndY = spriteHeight / 2 + screenHeight / 2;
		if (drawEndY >= screenHeight) drawEndY = screenHeight - 1;

		// Calculate sprite width
		int spriteWidth = abs((int)(screenHeight / transformY));
		int drawStartX = -spriteWidth / 2 + spriteScreenX;
		if (drawStartX < 0) drawStartX = 0;
		int drawEndX = spriteWidth / 2 + spriteScreenX;
		if (drawEndX >= screenWidth) drawEndX = screenWidth - 1;

		// Draw sprite
		for (int stripe = drawStartX; stripe < drawEndX; stripe++) {
			// Check if sprite is in front of wall
			if (transformY < depthBuffer[stripe]) {
				for (int y = drawStartY; y < drawEndY; y++) {
					// Calculate texture coordinates
					int texX = (int)(256 * (stripe - (-spriteWidth / 2 + spriteScreenX)) * spriteSize / spriteWidth) / 256;
					int texY = (int)(((y - drawStartY) * spriteSize) / (drawEndY - drawStartY));

					// Draw sprite pixel based on type
					int r = 0, g = 0, b = 0;
					switch (sprites[i].type) {
					case 1: // Lamp (yellow)
						r = 255; g = 255; b = 0;
						break;
					case 2: // Barrel (brown)
						r = 139; g = 69; b = 19;
						break;
					case 3: // Pillar (gray)
						r = 128; g = 128; b = 128;
						break;
					case 4: // Green object
						r = 0; g = 255; b = 0;
						break;
					default:
						r = 255; g = 0; b = 255; // Magenta for unknown
						break;
					}

					// Simple transparency check (skip black pixels)
					if (r != 0 || g != 0 || b != 0) {
						setDrawColor(r, g, b);
						drawPoint(stripe, y, 1);
					}
				}
			}
		}
	}
}

void drawHUD() {
	// Draw health bar background
	setDrawColor(50, 50, 50);
	drawRect(10, screenHeight - 40, 210, screenHeight - 10, 0);

	// Draw health bar fill
	float healthPercent = (float)gameState.health / (float)gameState.maxHealth;
	int healthWidth = (int)(200 * healthPercent);

	if (healthPercent > 0.6f) {
		setDrawColor(0, 255, 0);  // Green
	} else if (healthPercent > 0.3f) {
		setDrawColor(255, 255, 0);  // Yellow
	} else {
		setDrawColor(255, 0, 0);  // Red
	}

	if (healthWidth > 0) {
		drawRect(10, screenHeight - 40, 10 + healthWidth, screenHeight - 10, 0);
	}

	// Draw ammo counter background
	setDrawColor(50, 50, 50);
	drawRect(screenWidth - 110, screenHeight - 40, screenWidth - 10, screenHeight - 10, 0);

	// Draw ammo text (simplified - just colored boxes representing digits)
	setDrawColor(255, 255, 255);
	// Draw simple representation of ammo count
	int ammoBarWidth = (gameState.ammo > 99) ? 100 : gameState.ammo;
	if (ammoBarWidth > 0) {
		drawRect(screenWidth - 110, screenHeight - 40, screenWidth - 110 + ammoBarWidth, screenHeight - 10, 0);
	}

	// Draw score counter (top right)
	setDrawColor(50, 50, 50);
	drawRect(screenWidth - 110, 10, screenWidth - 10, 40, 0);

	// Draw score representation
	setDrawColor(255, 215, 0);  // Gold color
	int scoreBarWidth = (gameState.score > 100) ? 100 : gameState.score;
	if (scoreBarWidth > 0) {
		drawRect(screenWidth - 110, 10, screenWidth - 110 + scoreBarWidth, 40, 0);
	}

	// Draw weapon indicator at bottom center
	setDrawColor(100, 100, 100);
	drawRect(screenWidth / 2 - 30, screenHeight - 60, screenWidth / 2 + 30, screenHeight - 10, 0);

	// Draw weapon type indicator
	setDrawColor(200, 200, 200);
	switch (gameState.currentWeapon) {
	case 0:  // Knife
		drawRect(screenWidth / 2 - 25, screenHeight - 55, screenWidth / 2 - 15, screenHeight - 15, 0);
		break;
	case 1:  // Pistol
		drawRect(screenWidth / 2 - 20, screenHeight - 50, screenWidth / 2 + 20, screenHeight - 20, 0);
		break;
	case 2:  // Machine gun
		drawRect(screenWidth / 2 - 25, screenHeight - 55, screenWidth / 2 + 25, screenHeight - 15, 0);
		break;
	}
}

//Loop called every frame
void raycastRenderLoop(float dt) {

	if (leftPressed) {
		playerAngle -= rotSpeed * dt;
		
		if (playerAngle < 0)
			playerAngle += 2 * PI;

		playerDX = cos(playerAngle);
		playerDY = sin(playerAngle);
	}
	if (rightPressed) {
		playerAngle += rotSpeed * dt;

		if (playerAngle >= 2 * PI)
			playerAngle -= 2 * PI;

		playerDX = cos(playerAngle);
		playerDY = sin(playerAngle);
	}
	if (upPressed) {
		
		if (isTileNearPlayer(20, true, true, 0))
			playerPosX += playerDX * moveSpeed * dt;
		if (isTileNearPlayer(20, true, false, 0))
			playerPosY += playerDY * moveSpeed * dt;

		//Open doors
		swapTileIfInFrontOfPlayer(2, 0);
	}
	if (downPressed) {
		
		if (isTileNearPlayer(20, false, true, 0))
			playerPosX -= playerDX * moveSpeed * dt;
		if (isTileNearPlayer(20, false, false, 0))
			playerPosY -= playerDY * moveSpeed * dt;
	}

	//draw2DMap();
	//drawPlayerOn2DMap();
	draw3DMap();
	renderSprites(depthBuffer);
	drawHUD();
}