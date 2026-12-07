// #define QEngine_Audio
#define QEngine_Input
#define QEngine_Math
// #define QEngine_Memory
// #define QEngine_IO
// #define QEngine_Text
#define QEngine_Physics2D
#include "../Libs/QEngine.h"

PhysicBody2D(body,
	.position = V2(0.0f, 200.0f),
	.size = V2(100.0f, 100.0f),
	.mass = 10.0f,
	.bounciness = 0.4f
)
PhysicBody2D(flr,
	.position = V2(0.0f, -300.0f),
	.size = V2(1000.0f, 20.0f),
	.isStatic = true
)
void init() {
	addPhysicBody2D(&body);
	addPhysicBody2D(&flr);
}
void update() {
	drawRect(body.position, body.size, Center, Color_Light_Magenta);
	drawRect(flr.position, flr.size, Center, Color_Red);
	if (getKeyState(KEY_A)) modifyPhysicBody2D(&body, Physic_Velocity, V2(-5.0f));
	if (getKeyState(KEY_D)) modifyPhysicBody2D(&body, Physic_Velocity, V2(5.0f));
	if (onKeyDown(KEY_SPACE)) modifyPhysicBody2D(&body, Physic_Impulse, V2(0.0f, 5000.0f));
}
const Scene mainScene = {init, update, NULL};
int main() { return initEngineProject(mainScene); }
