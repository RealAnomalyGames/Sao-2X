function start()
    Object.set_name("Projectile")
end

function update(delta)
    local position = Object.get_position()

    position.x = position.x + 500 * delta

    Object.set_position(position)
end
