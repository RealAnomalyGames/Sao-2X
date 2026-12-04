#pragma once

#include "sao/input/input_manager.hpp"
#include "sao/rendering/color.hpp"
#include "sao/rendering/renderer2d.hpp"
#include "sao/rendering/sprite.hpp"

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <type_traits>
#include <utility>

namespace sao {

struct UIRect {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;

    bool contains(float px, float py) const noexcept {
        return px >= x && py >= y &&
               px <= x + width && py <= y + height;
    }
};

enum class UITextAlign {
    Left,
    Center,
    Right
};

enum class UILayoutDirection {
    Horizontal,
    Vertical
};

enum class UIAnchor {
    TopLeft,
    TopCenter,
    TopRight,
    CenterLeft,
    Center,
    CenterRight,
    BottomLeft,
    BottomCenter,
    BottomRight
};

class UIElement {
public:
    virtual ~UIElement() = default;

    UIElement() = default;
    UIElement(const UIElement&) = delete;
    UIElement& operator=(const UIElement&) = delete;

    template<typename T, typename... Args>
    T& add_child(Args&&... args) {
        static_assert(
            std::is_base_of<UIElement, T>::value,
            "T must derive from UIElement"
        );

        auto child = std::make_unique<T>(
            std::forward<Args>(args)...
        );

        T& reference = *child;
        children_.push_back(std::move(child));
        return reference;
    }

    void remove_all_children() {
        children_.clear();
    }

    std::size_t child_count() const noexcept {
        return children_.size();
    }

    UIElement* child(std::size_t index) noexcept;
    const UIElement* child(std::size_t index) const noexcept;

    void set_bounds(const UIRect& bounds) noexcept;
    void set_position(float x, float y) noexcept;
    void set_size(float width, float height) noexcept;

    const UIRect& bounds() const noexcept;

    void set_anchor(UIAnchor anchor) noexcept;
    UIAnchor anchor() const noexcept;

    void set_visible(bool visible) noexcept;
    bool is_visible() const noexcept;

    void set_enabled(bool enabled) noexcept;
    bool is_enabled() const noexcept;

    void set_background(Color color) noexcept;
    Color background() const noexcept;

    bool hit_test(float x, float y) const noexcept;

    virtual void render_self(Renderer2D& renderer);

protected:
    std::vector<std::unique_ptr<UIElement>>& children() noexcept {
        return children_;
    }

private:
    friend class UIManager;

    void resolve_layout(const UIRect& parent_bounds);

    UIRect bounds_{};
    UIAnchor anchor_ = UIAnchor::TopLeft;

    Color background_ = Color::transparent();

    bool visible_ = true;
    bool enabled_ = true;

    float offset_x_ = 0.0f;
    float offset_y_ = 0.0f;

    std::vector<std::unique_ptr<UIElement>> children_;
};

class UILabel : public UIElement {
public:
    UILabel() = default;
    explicit UILabel(std::string text);

    void set_text(std::string text);
    const std::string& text() const noexcept;

    void set_color(Color color) noexcept;
    Color color() const noexcept;

    void set_text_scale(int scale) noexcept;
    int text_scale() const noexcept;

    void set_alignment(UITextAlign alignment) noexcept;

    void render_self(Renderer2D& renderer) override;

private:
    std::string text_;
    Color color_ = Color::white();
    int text_scale_ = 1;
    UITextAlign alignment_ = UITextAlign::Left;
};

class UIImage : public UIElement {
public:
    UIImage() = default;
    explicit UIImage(const Sprite& sprite);

    void set_sprite(const Sprite& sprite);
    const Sprite& sprite() const noexcept;

    void render_self(Renderer2D& renderer) override;

private:
    Sprite sprite_{};
};

class UIButton : public UIElement {
public:
    using Callback = std::function<void()>;

    UIButton() = default;
    explicit UIButton(std::string text);

    void set_text(std::string text);
    const std::string& text() const noexcept;

    void set_on_click(Callback callback);

    void set_text_color(Color color) noexcept;
    void set_normal_color(Color color) noexcept;
    void set_hover_color(Color color) noexcept;
    void set_pressed_color(Color color) noexcept;
    void set_disabled_color(Color color) noexcept;

    bool is_hovered() const noexcept;
    bool is_pressed() const noexcept;
    void click();

    void render_self(Renderer2D& renderer) override;

private:
    friend class UIManager;

    void set_interaction_state(bool hovered, bool pressed) noexcept;

    std::string text_;
    Callback on_click_;

    Color text_color_ = Color::white();
    Color normal_color_ = {55, 90, 145, 255};
    Color hover_color_ = {75, 120, 185, 255};
    Color pressed_color_ = {35, 65, 110, 255};
    Color disabled_color_ = {90, 90, 90, 255};

    bool hovered_ = false;
    bool pressed_ = false;
};

class UILayout : public UIElement {
public:
    explicit UILayout(
        UILayoutDirection direction = UILayoutDirection::Vertical
    );

    void set_direction(UILayoutDirection direction) noexcept;
    UILayoutDirection direction() const noexcept;

    void set_spacing(float spacing) noexcept;
    float spacing() const noexcept;

    void set_padding(float padding) noexcept;
    float padding() const noexcept;

    void arrange();

private:
    UILayoutDirection direction_;
    float spacing_ = 4.0f;
    float padding_ = 4.0f;
};

class UIMenu : public UIElement {
public:
    using Callback = std::function<void(std::size_t)>;

    struct Item {
        std::string text;
        bool enabled = true;
    };

    std::size_t add_item(const std::string& text);
    void clear_items();

    std::size_t item_count() const noexcept;

    void set_selected_index(std::size_t index) noexcept;
    std::size_t selected_index() const noexcept;

    void set_on_select(Callback callback);

    void move_selection(int direction);
    void activate_selected();

    void set_item_height(float height) noexcept;
    float item_height() const noexcept;

    void render_self(Renderer2D& renderer) override;

private:
    std::vector<Item> items_;
    std::size_t selected_index_ = 0;
    float item_height_ = 28.0f;
    Callback on_select_;
};

class UIManager {
public:
    UIManager();

    UIElement& root() noexcept;
    const UIElement& root() const noexcept;

    template<typename T, typename... Args>
    T& add(Args&&... args) {
        return root_.add_child<T>(
            std::forward<Args>(args)...
        );
    }

    void set_size(float width, float height) noexcept;

    void set_navigation_keys(
        KeyCode up,
        KeyCode down,
        KeyCode confirm
    ) noexcept;

    void update(InputManager& input);
    void render(Renderer2D& renderer);

    UIButton* focused_button() const noexcept;
    void focus_next(int direction);

private:
    void collect_buttons(
        UIElement& element,
        std::vector<UIButton*>& result
    );

    void update_element_layout(
        UIElement& element,
        const UIRect& parent_bounds
    );

    void render_element(
        UIElement& element,
        Renderer2D& renderer
    );

    UIElement root_;

    UIButton* focused_button_ = nullptr;
    UIButton* pressed_button_ = nullptr;

    KeyCode navigation_up_ = KeyCode::Up;
    KeyCode navigation_down_ = KeyCode::Down;
    KeyCode navigation_confirm_ = KeyCode::Enter;

    float width_ = 1280.0f;
    float height_ = 720.0f;

    bool touch_was_pressed_ = false;
};

} // namespace sao
