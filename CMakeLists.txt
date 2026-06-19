set(LOVE_CLAY_CLAY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/deps/clay")

if(NOT EXISTS "${LOVE_CLAY_CLAY_DIR}/clay.h")
	message(FATAL_ERROR
		"Missing Clay checkout. From the love-native-modules repository root, run:\n"
		"  git clone https://github.com/nicbarker/clay.git modules/love-clay/deps/clay")
endif()

add_library(love-native-api INTERFACE)
target_include_directories(love-native-api INTERFACE
	"${CMAKE_CURRENT_SOURCE_DIR}/include"
	${LOVE_NATIVE_MODULES_LUAJIT_INCLUDE})
target_compile_features(love-native-api INTERFACE c_std_99)

add_library(love-clay-renderer INTERFACE)
target_include_directories(love-clay-renderer INTERFACE
	"${LOVE_CLAY_CLAY_DIR}")
target_link_libraries(love-clay-renderer INTERFACE love-native-api)

add_love_native_module(love-clay-smoke
	OUTPUT_NAME clay_smoke
	SOURCES
		examples/smoke/native/clay_impl.c
		examples/smoke/native/clay_smoke.c
		examples/smoke/native/love_clay_renderer_impl.c)

target_link_libraries(love-clay-smoke PRIVATE love-clay-renderer)
