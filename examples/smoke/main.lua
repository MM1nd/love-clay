function love.load()
    local clay = require("clay")
    local minMemorySize = clay.minMemorySize()

    assert(type(minMemorySize) == "number", "clay.minMemorySize() must return a number")
    assert(minMemorySize > 0, "clay.minMemorySize() must return a positive value")

    print(("love-clay smoke test passed (minimum arena size: %d bytes)"):format(minMemorySize))
    love.event.quit(0)
end
