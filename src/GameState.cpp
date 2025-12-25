#include "GameState.h"

GameState gameState;

void initGameState() {
	gameState.health = 100;
	gameState.maxHealth = 100;
	gameState.ammo = 99;
	gameState.score = 0;
	gameState.currentWeapon = 1;  // Start with pistol
}
