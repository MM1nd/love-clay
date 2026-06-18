local clay

function love.load()
    clay = require("clay")
    local minMemorySize = clay.minMemorySize()

    assert(type(minMemorySize) == "number", "clay.minMemorySize() must return a number")
    assert(minMemorySize > 0, "clay.minMemorySize() must return a positive value")

    print(("love-clay smoke test passed (minimum arena size: %d bytes)"):format(minMemorySize))
end

function love.draw()
    clay.smokeRender(love.graphics.getDimensions())
end
