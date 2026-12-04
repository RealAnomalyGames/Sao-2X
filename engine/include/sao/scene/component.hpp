#pragma once

#include <cstdint>

namespace sao {

class GameObject;

class Component {
public:
    virtual ~Component() = default;

    Component(const Component&) = delete;
    Component& operator=(const Component&) = delete;

    GameObject& owner() noexcept;
    const GameObject& owner() const noexcept;

    bool is_initialized() const noexcept;

protected:
    Component() = default;

    virtual void on_initialize() {}
    virtual void on_update(float delta_time) {
        (void)delta_time;
    }
    virtual void on_destroy() {}

private:
    friend class GameObject;

    void attach(GameObject* owner);
    void initialize();
    void update(float delta_time);
    void destroy() noexcept;

    GameObject* owner_ = nullptr;
    bool initialized_ = false;
    bool destroyed_ = false;
};

} // namespace sao
