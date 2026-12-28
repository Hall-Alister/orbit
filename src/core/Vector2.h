#pragma once

#include <cmath>

namespace orbit::core {

struct Vector2 final {
    double x = 0.0;
    double y = 0.0;

    [[nodiscard]] constexpr Vector2 operator+(const Vector2 &other) const noexcept
    {
        return {x + other.x, y + other.y};
    }

    [[nodiscard]] constexpr Vector2 operator-(const Vector2 &other) const noexcept
    {
        return {x - other.x, y - other.y};
    }

    [[nodiscard]] constexpr Vector2 operator*(double scalar) const noexcept
    {
        return {x * scalar, y * scalar};
    }

    [[nodiscard]] constexpr Vector2 operator/(double scalar) const noexcept
    {
        return {x / scalar, y / scalar};
    }

    constexpr Vector2 &operator+=(const Vector2 &other) noexcept
    {
        x += other.x;
        y += other.y;
        return *this;
    }

    constexpr Vector2 &operator-=(const Vector2 &other) noexcept
    {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    [[nodiscard]] constexpr double lengthSquared() const noexcept
    {
        return x * x + y * y;
    }

    [[nodiscard]] double length() const noexcept
    {
        return std::sqrt(lengthSquared());
    }

    [[nodiscard]] Vector2 normalized() const noexcept
    {
        const double magnitude = length();
        return magnitude > 0.0 ? *this / magnitude : Vector2{};
    }

    [[nodiscard]] bool isFinite() const noexcept
    {
        return std::isfinite(x) && std::isfinite(y);
    }
};

[[nodiscard]] constexpr Vector2 operator*(double scalar, const Vector2 &vector) noexcept
{
    return vector * scalar;
}

} // namespace orbit::core
