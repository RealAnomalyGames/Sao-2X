function start()
    Object.set_name("Player")

    Object.set_position({
        x = 100,
        y = 100,
        z = 0
    })
end

function update(delta)
    local position = Object.get_position()
    local speed = 200 * delta

    -- Key values are numeric KeyCode values.
    -- These examples assume the engine's KeyCode values
    -- correspond to the usual ASCII values for these letters.

    if Input.is_key_down(87) then
        position.y = position.y - speed
    end

    if Input.is_key_down(83) then
        position.y = position.y + speed
    end

    if Input.is_key_down(65) then
        position.x = position.x - speed
    end

    if Input.is_key_down(68) then
        position.x = position.x + speed
    end

    Object.set_position(position)
end
