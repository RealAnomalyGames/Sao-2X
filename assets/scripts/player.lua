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

    if Input.is_key_down(87) then
        position.y = position.y - 200 * delta
    end

    if Input.is_key_down(83) then
        position.y = position.y + 200 * delta
    end

    if Input.is_key_down(65) then
        position.x = position.x - 200 * delta
    end

    if Input.is_key_down(68) then
        position.x = position.x + 200 * delta
    end

    Object.set_position(position)
end
