// #define QEngine_Audio
#define QEngine_Input
#define QEngine_Math
// #define QEngine_Memory
// #define QEngine_IO
// #define QEngine_Text
#define QEngine_Physics2D
#include "../Libs/QEngine.h"

Vector2 pos = V2(0.0f, 150.0f), fPos = V2_Zero;
const Vector2 size = V2(100.0f, 100.0f);
void init() {
	addPhysicBody2D(&pos, size, 10, false);
	addPhysicBody2D(&fPos, V2(400, 20), 0, true);
}
void update() {
	// 2D
	drawRect(pos, size, Center, Color_Light_Magenta);
	drawRect(fPos, V2(400, 20), Center, Color_Red);
	if (getKeyState(KEY_LEFT)) pos.x -= 200 * getDeltaTime();
	if (getKeyState(KEY_RIGHT)) pos.x += 200 * getDeltaTime();
}
const Scene mainScene = {init, update, NULL};
int main() { return initEngineProject(mainScene); }
