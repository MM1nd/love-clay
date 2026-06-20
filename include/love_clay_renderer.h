#ifndef LOVE_CLAY_RENDERER_H
#define LOVE_CLAY_RENDERER_H

#include <clay.h>
#include <love_native_api.h>
#include <lauxlib.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LoveClayRenderer {
	lua_State *L;
	int fontsReference;
} LoveClayRenderer;

/* The renderer keeps strong Lua references to registered fonts. It must be
 * destroyed before its lua_State is closed. */
void LoveClayRenderer_Initialize(LoveClayRenderer *renderer, lua_State *L);
void LoveClayRenderer_Destroy(LoveClayRenderer *renderer);

/* Creates and retains a LÖVE Font, returning its allocated Clay fontId through
 * fontId. A null filename selects LÖVE's default font. */
int LoveClayRenderer_RegisterNewFont(
	LoveClayRenderer *renderer,
	const char *filename,
	size_t filenameLength,
	int size,
	uint16_t *fontId);

/* Suitable for Clay_SetMeasureTextFunction(..., renderer). Every fontId used
 * during layout must have been registered first. */
Clay_Dimensions LoveClayRenderer_MeasureText(
	Clay_StringSlice text,
	Clay_TextElementConfig *config,
	void *userData);

/* Returns nonzero on success. On failure, returns zero and leaves the Lua
 * error object on top of the stack. */
int LoveClayRenderer_Render(
	LoveClayRenderer *renderer,
	Clay_RenderCommandArray commands);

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

typedef struct LoveClayRenderer_FontHandle {
	int registryReference;
	uint16_t fontId;
} LoveClayRenderer_FontHandle;

static void LoveClayRenderer_ProvideFont(lua_State *L, void *userData)
{
	LoveClayRenderer_FontHandle *font =
		(LoveClayRenderer_FontHandle *)userData;

	lua_rawgeti(
		L,
		LUA_REGISTRYINDEX,
		font->registryReference);
	lua_rawgeti(L, -1, (int)font->fontId);
	lua_remove(L, -2);
}

void LoveClayRenderer_Initialize(LoveClayRenderer *renderer, lua_State *L)
{
	renderer->L = L;
	lua_newtable(L);
	renderer->fontsReference = luaL_ref(L, LUA_REGISTRYINDEX);
}

void LoveClayRenderer_Destroy(LoveClayRenderer *renderer)
{
	if (renderer->L == NULL) {
		return;
	}
	if (renderer->fontsReference != LUA_NOREF) {
		luaL_unref(renderer->L, LUA_REGISTRYINDEX, renderer->fontsReference);
	}
	renderer->L = NULL;
	renderer->fontsReference = LUA_NOREF;
}

int LoveClayRenderer_RegisterNewFont(
	LoveClayRenderer *renderer,
	const char *filename,
	size_t filenameLength,
	int size,
	uint16_t *fontId)
{
	lua_State *L = renderer->L;
	int allocatedFontId;

	lua_rawgeti(L, LUA_REGISTRYINDEX, renderer->fontsReference);
	if (!LoveNativeGraphics_NewFont(L, filename, filenameLength, size)) {
		lua_remove(L, -2);
		return 0;
	}

	allocatedFontId = luaL_ref(L, -2);
	if (allocatedFontId > 65535) {
		luaL_unref(L, -1, allocatedFontId);
		lua_pop(L, 1);
		lua_pushliteral(L, "love-clay font registry is full");
		return 0;
	}
	lua_pop(L, 1);
	*fontId = (uint16_t)allocatedFontId;
	return 1;
}

Clay_Dimensions LoveClayRenderer_MeasureText(
	Clay_StringSlice text,
	Clay_TextElementConfig *config,
	void *userData)
{
	LoveClayRenderer *renderer = (LoveClayRenderer *)userData;
	LoveNativeFontProvider font = {
		LoveClayRenderer_ProvideFont,
		&(LoveClayRenderer_FontHandle){
			renderer->fontsReference,
			config->fontId
		}
	};
	double width;
	double height;

	if (!LoveNativeFont_Measure(
		renderer->L,
		font,
		text.chars,
		(size_t)text.length,
		&width,
		&height)) {
		lua_pop(renderer->L, 1);
		return (Clay_Dimensions){ 0.0f, 0.0f };
	}
	return (Clay_Dimensions){ (float)width, (float)height };
}

static int LoveClayRenderer_DrawText(
	LoveClayRenderer *renderer,
	Clay_BoundingBox bounds,
	Clay_TextRenderData text)
{
	lua_State *L = renderer->L;
	LoveNativeFontProvider font = {
		LoveClayRenderer_ProvideFont,
		&(LoveClayRenderer_FontHandle){
			renderer->fontsReference,
			text.fontId
		}
	};

	if (!LoveNativeGraphics_SetColor(
		L,
		text.textColor.r / 255.0,
		text.textColor.g / 255.0,
		text.textColor.b / 255.0,
		text.textColor.a / 255.0)) {
		return 0;
	}
	if (!LoveNativeGraphics_Print(
		L,
		text.stringContents.chars,
		(size_t)text.stringContents.length,
		font,
		bounds.x,
		bounds.y)) {
		return 0;
	}
	return 1;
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

int LoveClayRenderer_Render(
	LoveClayRenderer *renderer,
	Clay_RenderCommandArray commands)
{
	lua_State *L = renderer->L;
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

			case CLAY_RENDER_COMMAND_TYPE_TEXT:
				rendered = LoveClayRenderer_DrawText(
					renderer,
					command->boundingBox,
					command->renderData.text);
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
