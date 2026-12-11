#define QGPU_UI
#define QGPU_SHAPES

#define uint quint
#define Vector2 QV2
#define Vector3 QV3
#include "qgpu.h"
#undef uint
#undef Vector2
#undef Vector3

#define QEngine_Time
#define QEngine_Input
#define QEngine_Math
#define QEngine_Memory
#define QEngine_IO
#define QEngine_Text
#define QEngine_Physics2D
#include "QEngine.h"

#include "qsound.h"
#include "../Data/PROJECT.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <dirent.h>
#include <time.h>
// = = = = = MEMORY = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = =
void *qMalloc(const uint size) { return malloc(size); }
void *qRealloc(void *ptr, const uint size) { return realloc(ptr, size); }
void qFree(void *ptr) { free(ptr); }
// = = = = = IO = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = =
char* qReadFileText(const char* filename) {
	if (!filename) return NULL;
	FILE* file = fopen(filename, "rb");
	if (!file) return NULL;
	fseek(file, 0, SEEK_END);
	const long size = ftell(file);
	fseek(file, 0, SEEK_SET);
	char* buffer = (char*)qMalloc(size + 1);
	if (!buffer) {
		fclose(file);
		return NULL;
	}
	fread(buffer, 1, size, file);
	buffer[size] = '\0';
	fclose(file);
	return buffer;
}
state qWriteFileText(const char* filename, const char* text) {
	if (!filename || !text) return false;
	FILE* file = fopen(filename, "w");
	if (!file) return false;
	const int result = fputs(text, file);
	fclose(file);
	return result != EOF;
}
state qFileExists(const char* filename) {
	if (!filename) return false;
	FILE* file = fopen(filename, "r");
	if (file) {
		fclose(file);
		return true;
	}
	return false;
}
state qPathExists(const char* path) {
	if (!path) return false;
	struct stat st;
	if (stat(path, &st) == 0) return true;
	return false;
}
static char buffer[8192];
state qCopyFile(const char* srcPath, const char* dstPath) {
	if (!srcPath || !dstPath) return false;
	FILE* src = fopen(srcPath, "rb");
	if (!src) return false;
	FILE* dst = fopen(dstPath, "wb");
	if (!dst) {
		fclose(src);
		return false;
	}
	size_t bytesRead;
	while ((bytesRead = fread(buffer, 1, sizeof(buffer), src)) > 0) fwrite(buffer, 1, bytesRead, dst);
	fclose(src);
	fclose(dst);
	return true;
}
// = = = = = ENGINE = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = =
extern void qgVprintc(const int color, const char* format, va_list args);
void print(const char* format, ...) {
	va_list args;
	va_start(args, format);
	qgVprintc(244, format, args);
	va_end(args);
}
state formatText(char* to, const uint length, const char* format, ...) {
	va_list args;
	va_start(args, format);
	const state written = vsnprintf(to, length, format, args);
	va_end(args);
	return written;
}

static Vector2 getPos(const Vector2 pos, const qeAlignMode align) {
	Vector2 v = pos;
	const float w = qgGetWidth() * 0.5f, h = qgGetHeight() * 0.5f;
	switch (align) {
		case Top_Left: v.y += h; v.x -= w; return v;
		case Top: v.y += h; return v;
		case Top_Right: v.y += h; v.x += w; return v;
		case Left: v.x -= w; return v;
		case Center: return v;
		case Right: v.x += w; return v;
		case Bottom_Left: v.y -= h; v.x -= w; return v;
		case Bottom: v.y -= h; return v;
		case Bottom_Right: v.y -= h; v.x += w; return v;
	}
	return v;
}
static struct timespec ts;
static double getTimeSec() {
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static Scene actualScene;
static state isCaps = false, inputOn = false;
static char qinput[MAX_INPUT + 1];
static uint inputLen = 0, userMax = MAX_INPUT;
static Vector2 prevMP = V2_Zero, deltaMP = V2_Zero;
static Camera _camera = (Camera){V3_Zero, V3_Zero, 60};
static double timer = 0.0, lastTime = 0.0, physicTimer = 0.0, deltaTime = 0.0;

static void qeInit() {
	print("Application was made in QEngine v%i.%i.%i\n", QENGINE_VERSION_MAJOR, QENGINE_VERSION_MINOR, QENGINE_VERSION_PATCH);
	lastTime = getTimeSec();
	if (actualScene.init) actualScene.init();
}
static void updatePhysics2D();
static void qeUpdate() {
	while (_camera.rotation.x > 180.0f)  _camera.rotation.x -= 360.0f;
	while (_camera.rotation.x < -180.0f) _camera.rotation.x += 360.0f;
	while (_camera.rotation.y > 180.0f)  _camera.rotation.y -= 360.0f;
	while (_camera.rotation.y < -180.0f) _camera.rotation.y += 360.0f;
	const Vector3 dir = Vector3_Add(qRotationToDir(_camera.rotation), _camera.position);
	qgSetCamera(*(QV3*)&_camera.position, *(QV3*)&dir, _camera.fov);
	if (onKeyDown(KEY_CAPSLOCK)) isCaps = !isCaps;
	const char c = getPressedKey();
	if (c && inputOn) {
		if (c == '\b' && inputLen > 0) {
			inputLen--;
			qinput[inputLen] = '\0';
		}
		else if (inputLen < userMax) {
			qinput[inputLen] = c;
			qinput[inputLen + 1] = '\0';
			inputLen++;
		}
	}
	const double curTime = getTimeSec();
	deltaTime = curTime - lastTime;
	if (deltaTime < 0.0) deltaTime = 0.0;
	lastTime = curTime;
	timer += deltaTime;

	const Vector2 mp = getCursorPosition();
	deltaMP = Vector2_Sub(mp, prevMP);
	prevMP = mp;

	if (actualScene.update) actualScene.update();
	physicTimer += deltaTime;
	while (physicTimer >= QENGINE_PHYSIC_FIXED_DELTA) {
		if (actualScene.fixedUpdate) actualScene.fixedUpdate();
		updatePhysics2D();
		physicTimer -= QENGINE_PHYSIC_FIXED_DELTA;
	}
}
int initEngineProject(const Scene scene) {
	#ifdef QEngine_Audio
	if (!qsInit()) return 1;
	#endif
	qgSetBackground(CLR_RGB(.0f, .0f, .0f));
	actualScene = scene;
	const int qgpu = qgpuCreate(QEP_START_WIDTH, QEP_START_HEIGHT, QEP_NAME, qeInit, qeUpdate);
	#ifdef QEngine_Audio
	qsClose();
	#endif
	return qgpu;
}
void setScene(const Scene scene) { actualScene = scene; }
// = = = = = CAMERA = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = =
uint getWidth() { return qgGetWidth(); }
uint getHeight() { return qgGetHeight(); }
Camera getCamera() { return _camera; }
void setCamera(const Camera camera) { _camera = camera; }
void setCameraPos(const Vector3 position) { _camera.position = position; }
void setCameraRot(const Vector3 rotation) { _camera.rotation = rotation; }
void setCameraFOV(const float fov) { _camera.fov = fov; }
// = = = = = GRAPHIC = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = =
static float b01(const byte v) { return v / 255.0f; }
static void setRot(const Vector3 position, const Vector3 rotation) {
	qgSetRotationPivot(*(QV3*)&position);
	qgSetRotation(*(QV3*)&rotation);
}
static ColorRGBA vte(const Color c) { return (ColorRGBA){b01(c.r), b01(c.g), b01(c.b), b01(c.a)}; }
static ColorRGB vtew(const Color c) { return (ColorRGB){b01(c.r), b01(c.g), b01(c.b)}; }

void addPointLight(const Vector3 position, const float range, const float power, const Color color) { 
	qgAddPointLight(*(QV3*)&position, range, power, vtew(color)); }
void addSpotLight(const Vector3 position, const Vector3 direction, const float angleDeg, const float range, const float power, const Color color) { 
	qgAddSpotLight(*(QV3*)&position, *(QV3*)&direction, angleDeg, range, power, vtew(color)); }
void addDirectionalLight(const Vector3 direction, const float power, const Color color) { 
	qgAddDirectionalLight(*(QV3*)&direction, power, vtew(color)); }
void setLayer(const uint layer) { qgSetLayerUI(layer); }
// = = = = = 2D
void drawRect(const Vector2 position, const Vector2 size, const qeAlignMode align, const Color color) {
	const Vector2 p = getPos(position, align);
	qgAddRect(*(QV2*)&p, *(QV2*)&size, vte(color));
}
void drawCircle(const Vector2 position, const uint segments, const float radius, const qeAlignMode align, const Color color) {
	const Vector2 p = getPos(position, align);
	qgAddCircle(*(QV2*)&p, segments, radius, vte(color));
}
void drawText(const char* text, const Vector2 position, const float fontSize, const qeAlignMode align, const Color color) {
	const Vector2 p = getPos(position, align);
	qgSetFontData(fontSize, QGPU_FONT_STYLE_REGULAR, vte(color));
	qgAddText(*(QV2*)&p, text);
}
// = = = = = UI
void drawButton(uint8* value, const Vector2 position, const Vector2 size, const qeAlignMode align, const Color color) {
	const Vector2 p = getPos(position, align);
	qgAddButton(value, *(QV2*)&p, *(QV2*)&size, vte(color));
}
state drawSlider(const float min, const float max, float* value, const Vector2 position, const Vector2 size, qeAlignMode align, const Vector2 handleSize, const Color clrFill, const Color clrBack, const Color clrHandle) {
	const Vector2 p = getPos(position, align);
	return qgAddSlider(min, max, value, *(QV2*)&p, *(QV2*)&size, *(QV2*)&handleSize, vte(clrFill), vte(clrBack), vte(clrHandle));
}
void drawToggle(uint8* state, const Vector2 position, const Vector2 size, const qeAlignMode align, const Color color, const Color colorOn) {
	const Vector2 p = getPos(position, align);
	qgAddToggle(state, *(QV2*)&p, *(QV2*)&size, vte(color), vte(colorOn));
}
// = = = = = 3D
void drawTriangle(const Vector3 posA, const Vector3 posB, const Vector3 posC, const Color color) { qgAddTriangle(*(QV3*)&posA, *(QV3*)&posB, *(QV3*)&posC, vte(color)); }
void drawPlane(const Vector3 position, const Vector3 rotation, const Vector2 size, const Color color) {
	setRot(position, rotation);
	qgAddPlane(*(QV3*)&position, *(QV2*)&size, vte(color));
}
void drawBox(const Vector3 position, const Vector3 rotation, const Vector3 size, const Color color) {
	setRot(position, rotation);
	qgAddBox(*(QV3*)&position, *(QV3*)&size, vte(color));
}
void drawDisk(const Vector3 position, const Vector3 rotation, const float radius, const uint segments, const Color color) {
	setRot(position, rotation);
	qgAddCircle3D(*(QV3*)&position, radius, segments, vte(color));
}
void drawCone(const Vector3 position, const Vector3 rotation, const Vector2 radiusAndHeight, const uint segments, const Color color) {
	setRot(position, rotation);
	qgAddCone(*(QV3*)&position, *(QV2*)&radiusAndHeight, segments, vte(color));
}
void drawCylinder(const Vector3 position, const Vector3 rotation, const Vector2 radiusAndHeight, const uint segments, const Color color) {
	setRot(position, rotation);
	qgAddCylinder(*(QV3*)&position, *(QV2*)&radiusAndHeight, segments, vte(color));
}
void drawHemisphere(const Vector3 position, const Vector3 rotation, const float radius, const uint rings, const uint sectors, const Color color) {
	setRot(position, rotation);
	qgAddHemisphere(*(QV3*)&position, radius, rings, sectors, vte(color));
}
void drawSphere(const Vector3 position, const Vector3 rotation, const float radius, const uint rings, const uint sectors, const Color color) {
	setRot(position, rotation);
	qgAddSphere(*(QV3*)&position, radius, rings, sectors, vte(color));
}
void drawCapsule(const Vector3 position, const Vector3 rotation, const Vector2 radiusAndHeight, const uint rings, const uint sectors, const Color color) {
	setRot(position, rotation);
	qgAddCapsule(*(QV3*)&position, *(QV2*)&radiusAndHeight, rings, sectors, vte(color));
}
// = = = = = TIME = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = =
double getTime() { return timer; }
double getDeltaTime() { return deltaTime; }
double getRandom() { return
	timer *
	(deltaTime * 5.2137) *
	lastTime / 0.12345f *
	((uint8)timer % 3 ? 0.18923f : 91.1634f) *
	((uint8)timer % 18 ? 63.78923f : 0.41824f) *
	((uint8)lastTime % 12 ? 122.18923f : 0.2812f);
}
// = = = = = AUDIO = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = =
void convertAudio(const char* qsr_path, const char* qs_path) { qsConvert(qsr_path, qs_path); }
uint loadAudio(const char* path) { return qsOpen(path); }
void playAudio(const uint audioID, const uint8 volume, const float speed) { qsPlay(audioID, volume, speed); }
// = = = = = INPUT = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = =
void clearInput() {
	qinput[0] = '\0';
	inputLen = 0;
}
void enableInput() { inputOn = true; }
void disableInput() { inputOn = false; }
state getInputState() { return inputOn; }
void setMaxInput(uint max) {
	if (max > MAX_INPUT) {
		userMax = MAX_INPUT;
		return;
	}
	userMax = max;
}
void getInput(char* buffor, const uint length) { qCopy(buffor, length, qinput); }
state getKeyState(const uint keyCode) {
	if (keyCode == KEY_CAPSLOCK) return isCaps;
	return qgGetKey(keyCode);
}
state onKeyDown(const uint keyCode) { return qgOnKey(keyCode); }
typedef struct { char normal, shifted; } KeyMap;
static const KeyMap keymap[] = {
	{ '0',')' }, { '1','!' }, { '2','@' }, { '3','#' }, { '4','$' }, { '5','%' }, { '6','^' },
	{ '7','&' }, { '8','*' }, { '9','(' }, { '\'','"'}, { ',','<' }, { '-','_' }, { '.','>'  },
	{ '/','?' }, { ';',':' }, { '=','+' }, { '[','{'  }, { '\\','|'}, { ']','}' }, { '`','~' }
};
static const uint mapSize = sizeof(keymap) / sizeof(KeyMap);
char getPressedKey() {
	if (onKeyDown(KEY_SPACE)) return ' ';
	if (onKeyDown(KEY_BACKSPACE)) return '\b';
	if (onKeyDown(KEY_ENTER)) return '\n';
	const state caps = getKeyState(KEY_CAPSLOCK) != 0,
	shift = getKeyState(KEY_LSHIFT) != 0,
	isUpper = caps ^ shift;
	for (uint8 key = KEY_A; key <= KEY_Z; key++) if (onKeyDown(key)) return isUpper ? key : (key + 32);
	for (uint8 i = 0; i < mapSize; i++) if (onKeyDown(keymap[i].normal)) return shift ? keymap[i].shifted : keymap[i].normal;
	return 0;
}
state getMouseButton(const uint mouseKey) { return qgGetMouse(mouseKey); }
state onMouseDown(const uint mouseKey) { return qgOnMouse(mouseKey); }
Vector2 getCursorPosition() {
	float x, y;
	qgGetMousePos(&x, &y);
	return V2(x, y);
}
Vector2 getMouseDelta() { return deltaMP; }
void setCursorState(const CursorState state) { qgSetCursorState((QgCursorState)state); }
// = = = = = PHYSICS 2D = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = =
static QePhysicBody2D* bodies2D[QENGINE_PHYSIC2D_OBJECT_COUNT];
static uint32 bodiesCount2D = 0;

state addPhysicBody2D(QePhysicBody2D* body) {
	if (!body || bodiesCount2D >= QENGINE_PHYSIC2D_OBJECT_COUNT) return false;
	body->id = bodiesCount2D;
	bodies2D[bodiesCount2D] = body;
	print("[Physics 2D] Added new body! (id: %u)\n", bodiesCount2D);
	bodiesCount2D++;
	return true;
}
void modifyPhysicBody2D(QePhysicBody2D* b, const QePhysicModifyType t, const Vector2 v) {
	if (!b) return;
	if (b->isStatic || b->mass <= 0.0f) return;
	switch (t) {
		case Physic_Force:
			b->velocity.x += (v.x / b->mass) * QENGINE_PHYSIC_FIXED_DELTA;
			b->velocity.y += (v.y / b->mass) * QENGINE_PHYSIC_FIXED_DELTA;
			return;
		case Physic_Acceleration:
			b->velocity.x += v.x * QENGINE_PHYSIC_FIXED_DELTA;
			b->velocity.y += v.y * QENGINE_PHYSIC_FIXED_DELTA;
			return;
		case Physic_Impulse:
			b->velocity.x += v.x / b->mass;
			b->velocity.y += v.y / b->mass;
			return;
		case Physic_Velocity:
			b->velocity.x += v.x;
			b->velocity.y += v.y;
			return;
	}
}

static void resolvePhysic2D(QePhysicBody2D* a, QePhysicBody2D* b) {
	if (!a || !b || b == a) return;
	if (a->isStatic && b->isStatic) return;
	const float
		halfAx = a->size.x * 0.5f,
		halfAy = a->size.y * 0.5f,
		halfBx = b->size.x * 0.5f,
		halfBy = b->size.y * 0.5f,
		dx = a->position.x - b->position.x,
		px = (halfAx + halfBx) - qAbs_f(dx);
	if (px <= 0.0f) return;
	const float
		dy = a->position.y - b->position.y,
		py = (halfAy + halfBy) - qAbs_f(dy);
	if (py <= 0.0f) return;
	const float
		invMassA = (!a->isStatic && a->mass > 0.0f) ? (1.0f / a->mass) : 0.0f,
		invMassB = (!b->isStatic && b->mass > 0.0f) ? (1.0f / b->mass) : 0.0f,
		invMassSum = invMassA + invMassB;
	if (invMassSum <= 0.0f) return;
	const float
		bounce = (a->bounciness > b->bounciness) ? a->bounciness : b->bounciness,
		m = (a->friction + b->friction) * 0.5f;
	if (px < py) {
		const float sign = qSign_f(dx), relVelX = (a->velocity.x - b->velocity.x) * sign;
		a->position.x += px * sign * (invMassA / invMassSum);
		b->position.x -= px * sign * (invMassB / invMassSum);
		float impulse = 0.0f;
		if (relVelX < 0.0f) {
			impulse = -(1.0f + bounce) * relVelX / invMassSum;
			a->velocity.x += impulse * invMassA * sign;
			b->velocity.x -= impulse * invMassB * sign;
		}
		if (m > 0.0f && impulse > 0.0f) {
			const float relVelY = b->velocity.y - a->velocity.y, maxF = impulse * m;
			float jt = relVelY / invMassSum;
			if (jt > maxF) jt = maxF;
			if (jt < -maxF) jt = -maxF;
			a->velocity.y += jt * invMassA;
			b->velocity.y += jt * invMassB;
		}
	} else {
		const float sign = qSign_f(dy), relVelY = (a->velocity.y - b->velocity.y) * sign;
		a->position.y += py * sign * (invMassA / invMassSum);
		b->position.y -= py * sign * (invMassB / invMassSum);
		float impulse = 0.0f;
		if (relVelY < 0.0f) {
			impulse = -(1.0f + bounce) * relVelY / invMassSum;
			a->velocity.y += impulse * invMassA * sign;
			b->velocity.y -= impulse * invMassB * sign;
		}
		if (m > 0.0f && impulse > 0.0f) {
			const float relVelX = b->velocity.x - a->velocity.x, maxF = impulse * m;
			float jt = relVelX / invMassSum;
			if (jt > maxF) jt = maxF;
			if (jt < -maxF) jt = -maxF;
			a->velocity.x += jt * invMassA;
			b->velocity.x -= jt * invMassB;
		}
	}
}
static void updatePhysics2D() {
	if (!bodiesCount2D) return;
	for (uint i = 0; i < bodiesCount2D; i++) {
		QePhysicBody2D* b = bodies2D[i];
		if (!b || b->isStatic || b->mass <= 0.0f) continue;
		b->velocity.x += b->acceleration.x * QENGINE_PHYSIC_FIXED_DELTA;
		b->velocity.y += (b->acceleration.y + QENGINE_PHYSIC_GRAVITY * b->gravityMultiplier) * QENGINE_PHYSIC_FIXED_DELTA;
		if (b->linearDrag > 0.0f) {
			float d = 1.0f - b->linearDrag * QENGINE_PHYSIC_FIXED_DELTA;
			if (d < 0.0f) d = 0.0f;
			b->velocity.x *= d;
			b->velocity.y *= d;
		}
		b->position.x += b->velocity.x * QENGINE_PHYSIC_FIXED_DELTA;
		b->position.y += b->velocity.y * QENGINE_PHYSIC_FIXED_DELTA;
		b->acceleration.x = 0.0f;
		b->acceleration.y = 0.0f;
	}
	for (uint i = 0; i < bodiesCount2D; i++) for (uint j = i + 1; j < bodiesCount2D; j++) resolvePhysic2D(bodies2D[i], bodies2D[j]);
}

void raycast2D(QeRaycastHit2D* hit, const Vector2 origin, const Vector2 dir, const float maxDist, const uint32 ignoreId) {
	if (!hit) return;
	hit->hit = false;
	hit->distance = maxDist > 0.0f ? maxDist : 0.0f;
	hit->point = origin;
	hit->normal = V2_Zero;
	hit->body = NULL;
	if (maxDist <= 0.0f) return;
	const float lenSq = dir.x * dir.x + dir.y * dir.y;
	if (lenSq <= 1e-8f) return;
	const float
		invLen = 1.0f / qSqrt(lenSq),
		dx = dir.x * invLen,
		dy = dir.y * invLen;
	hit->point = V2(origin.x + dx * maxDist, origin.y + dy * maxDist);
	float bestT = maxDist;
	for (uint32 i = 0; i < bodiesCount2D; i++) {
		QePhysicBody2D* b = bodies2D[i];
		if (!b || b->id == ignoreId) continue;
		const float
			halfW = b->size.x * 0.5f,
			halfH = b->size.y * 0.5f,
			minX = b->position.x - halfW,
			maxX = b->position.x + halfW,
			minY = b->position.y - halfH,
			maxY = b->position.y + halfH;
		float
			tMin = 0.0f,
			tMax = bestT,
			hitNx = 0.0f,
			hitNy = 0.0f;
		if (qAbs_f(dx) <= 1e-8f) { if (origin.x < minX || origin.x > maxX) continue; }
		else {
			const float invDx = 1.0f / dx;
			float
				t1 = (minX - origin.x) * invDx,
				t2 = (maxX - origin.x) * invDx,
				nx = -1.0f;
			if (t1 > t2) {
				float tmp = t1; t1 = t2; t2 = tmp;
				nx = 1.0f;
			}
			if (t1 > tMin) {
				tMin = t1;
				hitNx = nx;
				hitNy = 0.0f;
			}
			if (t2 < tMax) tMax = t2;
			if (tMin > tMax) continue;
		}
		if (qAbs_f(dy) <= 1e-8f) { if (origin.y < minY || origin.y > maxY) continue; }
		else {
			const float invDy = 1.0f / dy;
			float
				t1 = (minY - origin.y) * invDy,
				t2 = (maxY - origin.y) * invDy,
				ny = -1.0f;
			if (t1 > t2) {
				const float tmp = t1;
				t1 = t2;
				t2 = tmp;
				ny = 1.0f;
			}
			if (t1 > tMin) {
				tMin = t1;
				hitNx = 0.0f;
				hitNy = ny;
			}
			if (t2 < tMax) tMax = t2;
			if (tMin > tMax) continue;
		}
		if (tMin >= 0.0f && tMin < bestT) {
			bestT = tMin;
			hit->hit = true;
			hit->distance = tMin;
			hit->point = V2(origin.x + dx * tMin, origin.y + dy * tMin);
			hit->normal = V2(hitNx, hitNy);
			hit->body = b;
		}
	}
}
