#ifndef LOVE_NATIVE_API_H
#define LOVE_NATIVE_API_H

/*
 * Adapter for calling LÖVE's Lua-facing API from native code.
 *
 * This is not a supported LÖVE C or C++ API. It encodes assumptions about
 * the global `love` table and the names and signatures of its Lua functions.
 * Keep those assumptions isolated here and verify them against the LÖVE
 * version used to build and run the native module.
 *
 * Background: https://github.com/love2d/love/issues/1205
 */

#include <lua.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Each function returns nonzero on success. On failure it returns zero and
 * leaves a Lua error object on top of the stack. */
int LoveNativeGraphics_PushAll(lua_State *L);
int LoveNativeGraphics_Pop(lua_State *L);
int LoveNativeGraphics_SetColor(
	lua_State *L,
	double red,
	double green,
	double blue,
	double alpha);
int LoveNativeGraphics_FillRectangle(
	lua_State *L,
	double x,
	double y,
	double width,
	double height);

#ifdef LOVE_NATIVE_API_IMPLEMENTATION

static int LoveNative_PushGraphicsFunction(lua_State *L, const char *name)
{
	int stackBase = lua_gettop(L);

	lua_getglobal(L, "love");
	if (!lua_istable(L, -1)) {
		lua_settop(L, stackBase);
		lua_pushliteral(L, "LOVE Lua adapter requires the global love table");
		return 0;
	}

	lua_getfield(L, -1, "graphics");
	if (!lua_istable(L, -1)) {
		lua_settop(L, stackBase);
		lua_pushliteral(L, "LOVE Lua adapter requires love.graphics");
		return 0;
	}

	lua_getfield(L, -1, name);
	if (!lua_isfunction(L, -1)) {
		lua_settop(L, stackBase);
		lua_pushfstring(L, "LOVE Lua adapter requires love.graphics.%s", name);
		return 0;
	}

	lua_remove(L, -2);
	lua_remove(L, -2);
	return 1;
}

int LoveNativeGraphics_PushAll(lua_State *L)
{
	if (!LoveNative_PushGraphicsFunction(L, "push")) {
		return 0;
	}
	lua_pushliteral(L, "all");
	return lua_pcall(L, 1, 0, 0) == 0;
}

int LoveNativeGraphics_Pop(lua_State *L)
{
	if (!LoveNative_PushGraphicsFunction(L, "pop")) {
		return 0;
	}
	return lua_pcall(L, 0, 0, 0) == 0;
}

int LoveNativeGraphics_SetColor(
	lua_State *L,
	double red,
	double green,
	double blue,
	double alpha)
{
	if (!LoveNative_PushGraphicsFunction(L, "setColor")) {
		return 0;
	}
	lua_pushnumber(L, red);
	lua_pushnumber(L, green);
	lua_pushnumber(L, blue);
	lua_pushnumber(L, alpha);
	return lua_pcall(L, 4, 0, 0) == 0;
}

int LoveNativeGraphics_FillRectangle(
	lua_State *L,
	double x,
	double y,
	double width,
	double height)
{
	if (!LoveNative_PushGraphicsFunction(L, "rectangle")) {
		return 0;
	}
	lua_pushliteral(L, "fill");
	lua_pushnumber(L, x);
	lua_pushnumber(L, y);
	lua_pushnumber(L, width);
	lua_pushnumber(L, height);
	return lua_pcall(L, 5, 0, 0) == 0;
}

#endif

#ifdef __cplusplus
}
#endif

#endif
