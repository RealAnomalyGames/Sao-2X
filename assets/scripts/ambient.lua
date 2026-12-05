function start()
    Audio.play_music("assets/audio/ambient.wav", true)
end

function update(delta)
    -- Scene-specific behavior can go here.
end

function on_destroy()
    Audio.stop_music()
end
