local movement_speed = 75

function start()
    Object.set_name("Enemy")
end

function update(delta)
    local velocity = Physics.get_velocity()

    if velocity then
        velocity.x = movement_speed
        Physics.set_velocity(velocity)
    end
end
