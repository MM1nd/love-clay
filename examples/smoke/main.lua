local claySmoke

function love.load()
    claySmoke = require("clay_smoke")
    print("love-clay native renderer smoke test loaded")
end

function love.draw()
    claySmoke.render(love.graphics.getDimensions())
end
