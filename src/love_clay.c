#include <lua.h>

#include <clay.h>

#ifdef _WIN32
#define LOVE_CLAY_EXPORT __declspec(dllexport)
#else
#define LOVE_CLAY_EXPORT
#endif

static int love_clay_min_memory_size(lua_State *L)
{
	lua_pushnumber(L, (lua_Number)Clay_MinMemorySize());
	return 1;
}

LOVE_CLAY_EXPORT int luaopen_clay(lua_State *L)
{
	lua_newtable(L);

	lua_pushcfunction(L, love_clay_min_memory_size);
	lua_setfield(L, -2, "minMemorySize");

	return 1;
}
