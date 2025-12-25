#pragma once

#define MAX_SPRITES 64

struct Sprite {
	int type;		// Sprite type (0=none, 1=lamp, 2=barrel, 3=pillar, etc.)
	int state;		// Animation state
	float x, y;		// Position in world space
	float distance;	// Distance from player (calculated each frame for sorting)
};

// Global sprite array
extern Sprite sprites[MAX_SPRITES];
extern int numSprites;
