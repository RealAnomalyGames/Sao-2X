#include "sao/ui/ui.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>

namespace sao {

namespace {

// Compact 3x5 bitmap font. Letters are rendered uppercase.
using Glyph = std::array<unsigned char, 5>;

Glyph glyph_for(char character) {
    character = static_cast<char>(
        std::toupper(static_cast<unsigned char>(character))
    );

    switch (character) {
        case 'A': return {2, 5, 7, 5, 5};
        case 'B': return {6, 5, 6, 5, 6};
        case 'C': return {3, 4, 4, 4, 3};
        case 'D': return {6, 5, 5, 5, 6};
        case 'E': return {7, 4, 6, 4, 7};
        case 'F': return {7, 4, 6, 4, 4};
        case 'G': return {3, 4, 5, 5, 3};
        case 'H': return {5, 5, 7, 5, 5};
        case 'I': return {7, 2, 2, 2, 7};
        case 'J': return {1, 1, 1, 5, 2};
        case 'K': return {5, 5, 6, 5, 5};
        case 'L': return {4, 4, 4, 4, 7};
        case 'M': return {5, 7, 7, 5, 5};
        case 'N': return {5, 7, 7, 7, 5};
        case 'O': return {2, 5, 5, 5, 2};
        case 'P': return {6, 5, 6, 4, 4};
        case 'Q': return {2, 5, 5, 7, 3};
        case 'R': return {6, 5, 6, 5, 5};
        case 'S': return {3, 4, 2, 1, 6};
        case 'T': return {7, 2, 2, 2, 2};
        case 'U': return {5, 5, 5, 5, 7};
        case 'V': return {5, 5, 5, 5, 2};
        case 'W': return {5, 5, 7, 7, 5};
        case 'X': return {5, 5, 2, 5, 5};
        case 'Y': return {5, 5, 2, 2, 2};
        case 'Z': return {7, 1, 2, 4, 7};

        case '0': return {7, 5, 5, 5, 7};
        case '1': return {2, 6, 2, 2, 7};
        case '2': return {6, 1, 7, 4, 7};
        case '3': return {6, 1, 3, 1, 6};
        case '4': return {5, 5, 7, 1, 1};
        case '5': return {7, 4, 6, 1, 6};
        case '6': return {3, 4, 7, 5, 7};
        case '7': return {7, 1, 2, 2, 2};
        case '8': return {7, 5, 7, 5, 7};
        case '9': return {7, 5, 7, 1, 6};

        case '.': return {0, 0, 0, 0, 2};
        case ',': return {0, 0, 0, 2, 4};
        case ':': return {0, 2, 0, 2, 0};
        case ';': return {0, 2, 0, 2, 4};
        case '!': return {2, 2, 2, 0, 2};
        case '?': return {6, 1, 2, 0, 2};
        case '-': return {0, 0, 7, 0, 0};
        case '+': return {0, 2, 7, 2, 0};
        case '_': return {0, 0, 0, 0, 7};
        case '/': return {1, 1, 2, 4, 4};
        case '\\': return {4, 4, 2, 1, 1};
        case '(': return {1, 2, 2, 2, 1};
        case ')': return {4, 2, 2, 2, 4};
        case '[': return {3, 2, 2, 2, 3};
        case ']': return {6, 2, 2, 2, 6};
        case '\'': return {2, 2, 0, 0, 0};
        case '"': return {5, 5, 0, 0, 0};
        case '=': return {0, 7, 0, 7, 0};
        case '*': return {0, 5, 2, 5, 0};
        case '#': return {5, 7, 5, 7, 5};
        case ' ': return {0, 0, 0, 0, 0};

        default: return {7, 5, 5, 5, 7};
    }
}

float text_width(const std::string& text, int scale) {
    if (text.empty()) {
        return 0.0f;
    }

    return static_cast<float>(
        text.size() * static_cast<std::size_t>(4 * scale) - scale
    );
}

void draw_bitmap_text(
    Renderer2D& renderer,
    const std::string& text,
    float x,
    float y,
    Color color,
    int scale,
    UITextAlign alignment
) {
    scale = std::max(1, scale);

    const float width = text_width(text, scale);

    if (alignment == UITextAlign::Center) {
        x -= width * 0.5f;
    } else if (alignment == UITextAlign::Right) {
        x -= width;
    }

    for (std::size_t character_index = 0;
         character_index < text.size();
         ++character_index) {
        const Glyph glyph = glyph_for(text[character_index]);

        const float character_x =
            x + static_cast<float>(character_index * 4 * scale);

        for (std::size_t row = 0; row < glyph.size(); ++row) {
            for (int column = 0; column < 3; ++column) {
                if ((glyph[row] & (1u << (2 - column))) == 0) {
                    continue;
                }

                renderer.draw_rectangle(
                    character_x + static_cast<float>(column * scale),
                    y + static_cast<float>(row * scale),
                    static_cast<float>(scale),
                    static_cast<float>(scale),
                    color
                );
            }
        }
    }
}

void draw_centered_text(
    Renderer2D& renderer,
    const std::string& text,
    const UIRect& bounds,
    Color color,
    int scale
) {
    const float width = text_width(text, std::max(1, scale));
    const float x = bounds.x + (bounds.width - width) * 0.5f;
    const float y = bounds.y +
        (bounds.height - 5.0f * std::max(1, scale)) * 0.5f;

    draw_bitmap_text(
        renderer,
        text,
        x,
        y,
        color,
        scale,
        UITextAlign::Left
    );
}

} // namespace

// --------------------------------------------------
// UIElement
// --------------------------------------------------

UIElement* UIElement::child(std::size_t index) noexcept {
    return index < children_.size()
        ? children_[index].get()
        : nullptr;
}

const UIElement* UIElement::child(
    std::size_t index
) const noexcept {
    return index < children_.size()
        ? children_[index].get()
        : nullptr;
}

void UIElement::set_bounds(const UIRect& bounds) noexcept {
    local_bounds_ = bounds;
    bounds_ = bounds;
}

void UIElement::set_position(float x, float y) noexcept {
    local_bounds_.x = x;
    local_bounds_.y = y;
    bounds_.x = x;
    bounds_.y = y;
}

void UIElement::set_size(float width, float height) noexcept {
    local_bounds_.width = std::max(0.0f, width);
    local_bounds_.height = std::max(0.0f, height);
    bounds_.width = local_bounds_.width;
    bounds_.height = local_bounds_.height;
}

const UIRect& UIElement::bounds() const noexcept {
    return bounds_;
}

void UIElement::set_anchor(UIAnchor anchor) noexcept {
    anchor_ = anchor;
}

UIAnchor UIElement::anchor() const noexcept {
    return anchor_;
}

void UIElement::set_visible(bool visible) noexcept {
    visible_ = visible;
}

bool UIElement::is_visible() const noexcept {
    return visible_;
}

void UIElement::set_enabled(bool enabled) noexcept {
    enabled_ = enabled;
}

bool UIElement::is_enabled() const noexcept {
    return enabled_;
}

void UIElement::set_background(Color color) noexcept {
    background_ = color;
}

Color UIElement::background() const noexcept {
    return background_;
}

bool UIElement::hit_test(float x, float y) const noexcept {
    return visible_ && enabled_ && bounds_.contains(x, y);
}

void UIElement::render_self(Renderer2D& renderer) {
    if (background_.a != 0) {
        renderer.draw_rectangle(
            bounds_.x,
            bounds_.y,
            bounds_.width,
            bounds_.height,
            background_
        );
    }
}

void UIElement::resolve_layout(const UIRect& parent_bounds) {
    const float width = local_bounds_.width;
    const float height = local_bounds_.height;

    bounds_.width = width;
    bounds_.height = height;

    switch (anchor_) {
        case UIAnchor::TopLeft:
            bounds_.x = parent_bounds.x + local_bounds_.x;
            bounds_.y = parent_bounds.y + local_bounds_.y;
            break;

        case UIAnchor::TopCenter:
            bounds_.x = parent_bounds.x +
                (parent_bounds.width - width) * 0.5f +
                local_bounds_.x;
            bounds_.y = parent_bounds.y + local_bounds_.y;
            break;

        case UIAnchor::TopRight:
            bounds_.x = parent_bounds.x +
                parent_bounds.width - width + local_bounds_.x;
            bounds_.y = parent_bounds.y + local_bounds_.y;
            break;

        case UIAnchor::CenterLeft:
            bounds_.x = parent_bounds.x + local_bounds_.x;
            bounds_.y = parent_bounds.y +
                (parent_bounds.height - height) * 0.5f +
                local_bounds_.y;
            break;

        case UIAnchor::Center:
            bounds_.x = parent_bounds.x +
                (parent_bounds.width - width) * 0.5f +
                local_bounds_.x;
            bounds_.y = parent_bounds.y +
                (parent_bounds.height - height) * 0.5f +
                local_bounds_.y;
            break;

        case UIAnchor::CenterRight:
            bounds_.x = parent_bounds.x +
                parent_bounds.width - width + local_bounds_.x;
            bounds_.y = parent_bounds.y +
                (parent_bounds.height - height) * 0.5f +
                local_bounds_.y;
            break;

        case UIAnchor::BottomLeft:
            bounds_.x = parent_bounds.x + local_bounds_.x;
            bounds_.y = parent_bounds.y +
                parent_bounds.height - height + local_bounds_.y;
            break;

        case UIAnchor::BottomCenter:
            bounds_.x = parent_bounds.x +
                (parent_bounds.width - width) * 0.5f +
                local_bounds_.x;
            bounds_.y = parent_bounds.y +
                parent_bounds.height - height + local_bounds_.y;
            break;

        case UIAnchor::BottomRight:
            bounds_.x = parent_bounds.x +
                parent_bounds.width - width + local_bounds_.x;
            bounds_.y = parent_bounds.y +
                parent_bounds.height - height + local_bounds_.y;
            break;
    }
}

// --------------------------------------------------
// UILabel
// --------------------------------------------------

UILabel::UILabel(std::string text)
    : text_(std::move(text)) {
}

void UILabel::set_text(std::string text) {
    text_ = std::move(text);
}

const std::string& UILabel::text() const noexcept {
    return text_;
}

void UILabel::set_color(Color color) noexcept {
    color_ = color;
}

Color UILabel::color() const noexcept {
    return color_;
}

void UILabel::set_text_scale(int scale) noexcept {
    text_scale_ = std::max(1, scale);
}

int UILabel::text_scale() const noexcept {
    return text_scale_;
}

void UILabel::set_alignment(UITextAlign alignment) noexcept {
    alignment_ = alignment;
}

void UILabel::render_self(Renderer2D& renderer) {
    UIElement::render_self(renderer);

    float x = bounds().x;

    if (alignment_ == UITextAlign::Center) {
        x += bounds().width * 0.5f;
    } else if (alignment_ == UITextAlign::Right) {
        x += bounds().width;
    }

    const float y = bounds().y +
        (bounds().height - 5.0f * text_scale_) * 0.5f;

    draw_bitmap_text(
        renderer,
        text_,
        x,
        y,
        color_,
        text_scale_,
        alignment_
    );
}

// --------------------------------------------------
// UIImage
// --------------------------------------------------

UIImage::UIImage(const Sprite& sprite)
    : sprite_(sprite) {
}

void UIImage::set_sprite(const Sprite& sprite) {
    sprite_ = sprite;
}

const Sprite& UIImage::sprite() const noexcept {
    return sprite_;
}

void UIImage::render_self(Renderer2D& renderer) {
    UIElement::render_self(renderer);

    if (sprite_.visible && sprite_.texture) {
        renderer.draw_sprite(sprite_);
    }
}

// --------------------------------------------------
// UIButton
// --------------------------------------------------

UIButton::UIButton(std::string text)
    : text_(std::move(text)) {
}

void UIButton::set_text(std::string text) {
    text_ = std::move(text);
}

const std::string& UIButton::text() const noexcept {
    return text_;
}

void UIButton::set_on_click(Callback callback) {
    on_click_ = std::move(callback);
}

void UIButton::set_text_color(Color color) noexcept {
    text_color_ = color;
}

void UIButton::set_normal_color(Color color) noexcept {
    normal_color_ = color;
}

void UIButton::set_hover_color(Color color) noexcept {
    hover_color_ = color;
}

void UIButton::set_pressed_color(Color color) noexcept {
    pressed_color_ = color;
}

void UIButton::set_disabled_color(Color color) noexcept {
    disabled_color_ = color;
}

bool UIButton::is_hovered() const noexcept {
    return hovered_;
}

bool UIButton::is_pressed() const noexcept {
    return pressed_;
}

void UIButton::click() {
    if (is_enabled() && on_click_) {
        on_click_();
    }
}

void UIButton::set_interaction_state(
    bool hovered,
    bool pressed
) noexcept {
    hovered_ = hovered;
    pressed_ = pressed;
}

void UIButton::render_self(Renderer2D& renderer) {
    Color fill = normal_color_;

    if (!is_enabled()) {
        fill = disabled_color_;
    } else if (pressed_) {
        fill = pressed_color_;
    } else if (hovered_) {
        fill = hover_color_;
    }

    renderer.draw_rectangle(
        bounds().x,
        bounds().y,
        bounds().width,
        bounds().height,
        fill
    );

    draw_centered_text(
        renderer,
        text_,
        bounds(),
        text_color_,
        1
    );
}

// --------------------------------------------------
// UILayout
// --------------------------------------------------

UILayout::UILayout(UILayoutDirection direction)
    : direction_(direction) {
}

void UILayout::set_direction(
    UILayoutDirection direction
) noexcept {
    direction_ = direction;
}

UILayoutDirection UILayout::direction() const noexcept {
    return direction_;
}

void UILayout::set_spacing(float spacing) noexcept {
    spacing_ = std::max(0.0f, spacing);
}

float UILayout::spacing() const noexcept {
    return spacing_;
}

void UILayout::set_padding(float padding) noexcept {
    padding_ = std::max(0.0f, padding);
}

float UILayout::padding() const noexcept {
    return padding_;
}

void UILayout::arrange() {
    float cursor = padding_;

    for (auto& child : children()) {
        if (!child || !child->is_visible()) {
            continue;
        }

        UIRect rect = child->bounds();

        if (direction_ == UILayoutDirection::Vertical) {
            rect.x = padding_;
            rect.y = cursor;
            cursor += rect.height + spacing_;
        } else {
            rect.x = cursor;
            rect.y = padding_;
            cursor += rect.width + spacing_;
        }

        child->set_bounds(rect);
    }
}

// --------------------------------------------------
// UIMenu
// --------------------------------------------------

std::size_t UIMenu::add_item(const std::string& text) {
    items_.push_back({text, true});
    return items_.size() - 1;
}

void UIMenu::clear_items() {
    items_.clear();
    selected_index_ = 0;
}

std::size_t UIMenu::item_count() const noexcept {
    return items_.size();
}

void UIMenu::set_selected_index(std::size_t index) noexcept {
    if (index < items_.size() && items_[index].enabled) {
        selected_index_ = index;
    }
}

std::size_t UIMenu::selected_index() const noexcept {
    return selected_index_;
}

void UIMenu::set_on_select(Callback callback) {
    on_select_ = std::move(callback);
}

void UIMenu::move_selection(int direction) {
    if (items_.empty() || direction == 0) {
        return;
    }

    const int count = static_cast<int>(items_.size());
    int index = static_cast<int>(selected_index_);

    for (int attempt = 0; attempt < count; ++attempt) {
        index = (index + (direction > 0 ? 1 : -1) + count) % count;

        if (items_[static_cast<std::size_t>(index)].enabled) {
            selected_index_ = static_cast<std::size_t>(index);
            return;
        }
    }
}

void UIMenu::activate_selected() {
    if (selected_index_ < items_.size() &&
        items_[selected_index_].enabled &&
        on_select_) {
        on_select_(selected_index_);
    }
}

void UIMenu::set_item_height(float height) noexcept {
    item_height_ = std::max(1.0f, height);
}

float UIMenu::item_height() const noexcept {
    return item_height_;
}

void UIMenu::render_self(Renderer2D& renderer) {
    UIElement::render_self(renderer);

    for (std::size_t i = 0; i < items_.size(); ++i) {
        const float y =
            bounds().y + static_cast<float>(i) * item_height_;

        const bool selected = i == selected_index_;

        const Color fill = selected
            ? Color{55, 90, 145, 255}
            : Color{35, 35, 35, 255};

        renderer.draw_rectangle(
            bounds().x,
            y,
            bounds().width,
            item_height_,
            fill
        );

        const Color text_color = items_[i].enabled
            ? Color::white()
            : Color{130, 130, 130, 255};

        draw_bitmap_text(
            renderer,
            items_[i].text,
            bounds().x + 6.0f,
            y + (item_height_ - 5.0f) * 0.5f,
            text_color,
            1,
            UITextAlign::Left
        );
    }
}

// --------------------------------------------------
// UIManager
// --------------------------------------------------

UIManager::UIManager() {
    root_.set_bounds({0.0f, 0.0f, width_, height_});
}

UIElement& UIManager::root() noexcept {
    return root_;
}

const UIElement& UIManager::root() const noexcept {
    return root_;
}

void UIManager::set_size(float width, float height) noexcept {
    width_ = std::max(1.0f, width);
    height_ = std::max(1.0f, height);

    root_.set_bounds({0.0f, 0.0f, width_, height_});
}

void UIManager::set_navigation_keys(
    KeyCode up,
    KeyCode down,
    KeyCode confirm
) noexcept {
    navigation_up_ = up;
    navigation_down_ = down;
    navigation_confirm_ = confirm;
}

void UIManager::collect_buttons(
    UIElement& element,
    std::vector<UIButton*>& result
) {
    if (!element.is_visible() || !element.is_enabled()) {
        return;
    }

    if (auto* button = dynamic_cast<UIButton*>(&element)) {
        result.push_back(button);
    }

    for (std::size_t i = 0; i < element.child_count(); ++i) {
        UIElement* child = element.child(i);

        if (child) {
            collect_buttons(*child, result);
        }
    }
}

void UIManager::update_element_layout(
    UIElement& element,
    const UIRect& parent_bounds
) {
    if (!element.is_visible()) {
        return;
    }

    if (auto* layout = dynamic_cast<UILayout*>(&element)) {
        layout->arrange();
    }

    element.resolve_layout(parent_bounds);

    const UIRect own_bounds = element.bounds();

    for (std::size_t i = 0; i < element.child_count(); ++i) {
        UIElement* child = element.child(i);

        if (child) {
            update_element_layout(*child, own_bounds);
        }
    }
}

void UIManager::update(InputManager& input) {
    update_element_layout(root_, {0.0f, 0.0f, width_, height_});

    std::vector<UIButton*> buttons;
    collect_buttons(root_, buttons);

    if (focused_button_) {
        const auto found = std::find(
            buttons.begin(),
            buttons.end(),
            focused_button_
        );

        if (found == buttons.end()) {
            focused_button_ = nullptr;
        }
    }

    const InputVector2 mouse = input.mouse_position();

    UIButton* hovered_button = nullptr;

    for (auto it = buttons.rbegin(); it != buttons.rend(); ++it) {
        if ((*it)->hit_test(mouse.x, mouse.y)) {
            hovered_button = *it;
            break;
        }
    }

    if (hovered_button) {
        focused_button_ = hovered_button;
    }

    if (input.mouse_button_pressed(MouseButton::Left)) {
        pressed_button_ = hovered_button;
    }

    if (input.mouse_button_released(MouseButton::Left)) {
        if (pressed_button_ &&
            pressed_button_ == hovered_button &&
            pressed_button_->is_enabled()) {
            pressed_button_->click();
        }

        pressed_button_ = nullptr;
    }

    for (UIButton* button : buttons) {
        button->set_interaction_state(
            button == hovered_button,
            button == pressed_button_
        );
    }

    if (input.key_pressed(navigation_down_)) {
        focus_next(1);
    }

    if (input.key_pressed(navigation_up_)) {
        focus_next(-1);
    }

    if (focused_button_ &&
        input.key_pressed(navigation_confirm_)) {
        focused_button_->click();
    }

    if (input.key_pressed(KeyCode::Space) && focused_button_) {
        focused_button_->click();
    }

    // Touch activates a control when a new touch begins.
    bool touch_pressed = false;

    const TouchPoint* touches = input.touches();

    for (std::size_t i = 0; i < 16; ++i) {
        if (!touches[i].active ||
            touches[i].phase != TouchPhase::Began) {
            continue;
        }

        for (auto it = buttons.rbegin(); it != buttons.rend(); ++it) {
            if ((*it)->hit_test(touches[i].x, touches[i].y)) {
                focused_button_ = *it;
                (*it)->click();
                break;
            }
        }
    }

    touch_was_pressed_ = touch_pressed;
    (void)touch_was_pressed_;
}

void UIManager::render_element(
    UIElement& element,
    Renderer2D& renderer
) {
    if (!element.is_visible()) {
        return;
    }

    element.render_self(renderer);

    for (std::size_t i = 0; i < element.child_count(); ++i) {
        UIElement* child = element.child(i);

        if (child) {
            render_element(*child, renderer);
        }
    }
}

void UIManager::render(Renderer2D& renderer) {
    render_element(root_, renderer);
}

UIButton* UIManager::focused_button() const noexcept {
    return focused_button_;
}

void UIManager::focus_next(int direction) {
    std::vector<UIButton*> buttons;
    collect_buttons(root_, buttons);

    if (buttons.empty()) {
        focused_button_ = nullptr;
        return;
    }

    auto found = std::find(
        buttons.begin(),
        buttons.end(),
        focused_button_
    );

    int index = found == buttons.end()
        ? (direction > 0 ? -1 : 0)
        : static_cast<int>(found - buttons.begin());

    const int count = static_cast<int>(buttons.size());

    for (int attempt = 0; attempt < count; ++attempt) {
        index = (index + (direction > 0 ? 1 : -1) + count) % count;

        if (buttons[static_cast<std::size_t>(index)]->is_enabled()) {
            focused_button_ = buttons[static_cast<std::size_t>(index)];
            return;
        }
    }
}

} // namespace sao
