# love-clay

Lua bindings and a [LÖVE](https://love2d.org/) renderer for
[Clay](https://github.com/nicbarker/clay).

## Development setup

`love-clay` is built inside the
[love-native-modules](https://github.com/MM1nd/love-native-modules) workspace so
it uses the same LuaJIT and native toolchain as the local LÖVE build. Set up
that repository first by following its README.

From the `love-native-modules` repository root, clone this repository into the
modules directory:

```powershell
git clone https://github.com/MM1nd/love-clay.git modules/love-clay
```

Then clone Clay into the location expected by `love-clay`:

```powershell
git clone https://github.com/nicbarker/clay.git modules/love-clay/deps/clay
```

## Smoke test

After building and packaging the module from the `love-native-modules`
repository, run:

```powershell
.\dist\love\Release\love.exe --console .\modules\love-clay\examples\smoke
```

The app loads `clay.dll`, verifies that the native binding returns a valid
minimum arena size, and displays a rectangle produced by a real Clay layout and
the native LÖVE renderer.

## LÖVE integration boundary

LÖVE does not provide a stable external C or C++ API. Its maintainers explain
the compatibility and maintenance reasons in
[love2d/love#1205](https://github.com/love2d/love/issues/1205), including that
internal APIs and ABI may change between releases.

The renderer therefore does not call LÖVE's internal C++ implementation. It
uses the Lua C API and the supplied `lua_State` to invoke the Lua-facing
`love.graphics` API. This still relies on specific Lua function names and
signatures, so those assumptions are isolated in
[`include/love_native_api.h`](include/love_native_api.h). That header is a
project-maintained compatibility adapter, not an official LÖVE native API, and
must be verified when updating the LÖVE version used by this project.

Native modules in the same CMake build can consume the header-only targets
directly:

```cmake
target_link_libraries(my-module PRIVATE love-native-api)
target_link_libraries(my-clay-module PRIVATE love-clay-renderer)
```

`love-native-api` exposes only the LÖVE adapter. `love-clay-renderer` adds the
Clay headers and depends on `love-native-api`.

## Goals

This project aims to provide:

- Lua bindings for declaring layouts and interacting with Clay from a LÖVE
  application.
- A renderer that translates Clay render commands into LÖVE drawing calls.
- A supported way for other native Lua modules to use the same Clay integration.
- An example LÖVE application that also serves as an end-to-end test.

## Prior art

[revolucas/clay_lua_bindings](https://github.com/revolucas/clay_lua_bindings)
is useful prior art for exploring possible Lua API shapes. It is not used
directly: it has no LÖVE renderer, no usable license grant, and its architecture
is not a suitable foundation for this project.

## License

`love-clay` is distributed under the BSD 3-Clause License. See [LICENSE](LICENSE).
