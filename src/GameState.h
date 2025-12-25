#pragma once

struct GameState {
	int health;
	int maxHealth;
	int ammo;
	int score;
	int currentWeapon;  // 0=knife, 1=pistol, 2=machine gun
};

// Global game state
extern GameState gameState;

void initGameState();
