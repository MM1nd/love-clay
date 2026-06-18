#include <lua.h>
#include <lauxlib.h>

#include <clay.h>
#include <love_clay_renderer.h>

#ifdef _WIN32
#define LOVE_CLAY_EXPORT __declspec(dllexport)
#else
#define LOVE_CLAY_EXPORT
#endif

typedef struct LoveClaySmokeState {
	Clay_Context *context;
	Clay_ErrorType errorType;
	bool hadError;
} LoveClaySmokeState;

static void love_clay_smoke_error_handler(Clay_ErrorData error)
{
	LoveClaySmokeState *state = (LoveClaySmokeState *)error.userData;
	state->errorType = error.errorType;
	state->hadError = true;
}

static int love_clay_smoke_state_gc(lua_State *L)
{
	LoveClaySmokeState *state = (LoveClaySmokeState *)lua_touserdata(L, 1);

	if (state != NULL) {
		if (Clay_GetCurrentContext() == state->context) {
			Clay_SetCurrentContext(NULL);
		}
		state->context = NULL;
	}
	return 0;
}

static LoveClaySmokeState *love_clay_create_smoke_state(lua_State *L)
{
	size_t arenaSize = Clay_MinMemorySize();
	LoveClaySmokeState *state = (LoveClaySmokeState *)lua_newuserdata(
		L,
		sizeof(LoveClaySmokeState) + arenaSize);
	Clay_Arena arena = Clay_CreateArenaWithCapacityAndMemory(
		arenaSize,
		(void *)(state + 1));
	Clay_ErrorHandler errorHandler = {
		love_clay_smoke_error_handler,
		state
	};
	Clay_Dimensions dimensions = { 1.0f, 1.0f };

	state->context = NULL;
	state->hadError = false;
	if (luaL_newmetatable(L, "love-clay.smoke-state")) {
		lua_pushcfunction(L, love_clay_smoke_state_gc);
		lua_setfield(L, -2, "__gc");
	}
	lua_setmetatable(L, -2);

	state->context = Clay_Initialize(arena, dimensions, errorHandler);

	if (state->context == NULL || state->hadError) {
		luaL_error(L, "failed to initialize the Clay smoke-test context");
	}

	return state;
}

static int love_clay_min_memory_size(lua_State *L)
{
	lua_pushnumber(L, (lua_Number)Clay_MinMemorySize());
	return 1;
}

static int love_clay_smoke_render(lua_State *L)
{
	LoveClaySmokeState *state = (LoveClaySmokeState *)lua_touserdata(
		L,
		lua_upvalueindex(1));
	float width = (float)luaL_checknumber(L, 1);
	float height = (float)luaL_checknumber(L, 2);
	Clay_RenderCommandArray commands;

	Clay_SetCurrentContext(state->context);
	Clay_SetLayoutDimensions((Clay_Dimensions){ width, height });
	state->hadError = false;

	Clay_BeginLayout();
	CLAY(CLAY_ID("LoveClaySmokeContainer"), {
		.layout = {
			.sizing = {
				.width = CLAY_SIZING_GROW(0),
				.height = CLAY_SIZING_GROW(0)
			},
			.padding = CLAY_PADDING_ALL(64)
		}
	}) {
		CLAY(CLAY_ID("LoveClaySmokeRectangle"), {
			.layout = {
				.sizing = {
					.width = CLAY_SIZING_FIXED(320),
					.height = CLAY_SIZING_FIXED(180)
				}
			},
			.backgroundColor = { 235, 95, 80, 255 }
		}) {}
	}
	commands = Clay_EndLayout(0.0f);

	if (state->hadError) {
		return luaL_error(L, "Clay reported error type %d", (int)state->errorType);
	}

	if (!LoveClayRenderer_Render(L, commands)) {
		return lua_error(L);
	}
	return 0;
}

LOVE_CLAY_EXPORT int luaopen_clay(lua_State *L)
{
	lua_newtable(L);

	lua_pushcfunction(L, love_clay_min_memory_size);
	lua_setfield(L, -2, "minMemorySize");

	love_clay_create_smoke_state(L);
	lua_pushcclosure(L, love_clay_smoke_render, 1);
	lua_setfield(L, -2, "smokeRender");

	return 1;
}
