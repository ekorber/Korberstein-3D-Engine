#pragma once

void raycastRendererInit(int screenWidth, int screenHeight);
void raycastRenderLoop(float dt);

// Sprite rendering
void initSprites();
void renderSprites(float* depthBuffer);