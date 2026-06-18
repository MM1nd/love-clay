#ifndef LOVE_CLAY_RENDERER_H
#define LOVE_CLAY_RENDERER_H

#include <clay.h>
#include <love_native_api.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Returns nonzero on success. On failure, returns zero and leaves the Lua
 * error object on top of the stack. */
int LoveClayRenderer_Render(lua_State *L, Clay_RenderCommandArray commands);

#ifdef LOVE_CLAY_RENDERER_IMPLEMENTATION

static int LoveClayRenderer_DrawRectangle(
	lua_State *L,
	Clay_BoundingBox bounds,
	Clay_RectangleRenderData rectangle)
{
	if (!LoveNativeGraphics_SetColor(
		L,
		rectangle.backgroundColor.r / 255.0,
		rectangle.backgroundColor.g / 255.0,
		rectangle.backgroundColor.b / 255.0,
		rectangle.backgroundColor.a / 255.0)) {
		return 0;
	}

	return LoveNativeGraphics_FillRectangle(
		L,
		bounds.x,
		bounds.y,
		bounds.width,
		bounds.height);
}

/* Replace the two error objects on top of the stack with one message that
 * preserves both the rendering failure and the subsequent cleanup failure. */
static void LoveClayRenderer_CombineErrors(lua_State *L)
{
	const char *renderError = lua_tostring(L, -2);
	const char *cleanupError = lua_tostring(L, -1);

	if (renderError == NULL) {
		renderError = "non-string Lua error";
	}
	if (cleanupError == NULL) {
		cleanupError = "non-string Lua error";
	}

	lua_pushfstring(
		L,
		"rendering failed: %s\nadditionally, restoring graphics state failed: %s",
		renderError,
		cleanupError);
	lua_remove(L, -3);
	lua_remove(L, -2);
}

int LoveClayRenderer_Render(lua_State *L, Clay_RenderCommandArray commands)
{
	int32_t index;

	if (!LoveNativeGraphics_PushAll(L)) {
		return 0;
	}

	for (index = 0; index < commands.length; index++) {
		Clay_RenderCommand *command = Clay_RenderCommandArray_Get(&commands, index);
		int rendered = 0;

		if (command == NULL) {
			lua_pushfstring(L, "invalid Clay render command at index %d", (int)index);
		} else {
			switch (command->commandType) {
			case CLAY_RENDER_COMMAND_TYPE_RECTANGLE:
				rendered = LoveClayRenderer_DrawRectangle(
					L,
					command->boundingBox,
					command->renderData.rectangle);
				break;

			default:
				lua_pushfstring(
					L,
					"love-clay renderer does not support command %d at index %d",
					(int)command->commandType,
					(int)index);
				break;
			}
		}

		if (!rendered) {
			if (!LoveNativeGraphics_Pop(L)) {
				LoveClayRenderer_CombineErrors(L);
			}
			return 0;
		}
	}

	if (!LoveNativeGraphics_Pop(L)) {
		return 0;
	}

	return 1;
}

#endif

#ifdef __cplusplus
}
#endif

#endif
