set(LOVE_CLAY_CLAY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/deps/clay")

if(NOT EXISTS "${LOVE_CLAY_CLAY_DIR}/clay.h")
	message(FATAL_ERROR
		"Missing Clay checkout. From the love-native-modules repository root, run:\n"
		"  git clone https://github.com/nicbarker/clay.git modules/love-clay/deps/clay")
endif()

add_love_native_module(love-clay
	OUTPUT_NAME clay
	SOURCES
		src/clay_impl.c
		src/love_clay.c)

target_include_directories(love-clay PRIVATE "${LOVE_CLAY_CLAY_DIR}")
target_compile_features(love-clay PRIVATE c_std_99)
