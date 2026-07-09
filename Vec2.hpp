#pragma once
#include <cmath>

struct Vec2 {
    float x, y;

    Vec2 operator+(const Vec2& other) const {
        return {x + other.x, y + other.y};
    }

    Vec2 operator-(const Vec2& other) const {
        return {x - other.x, y - other.y};
    }

    Vec2 operator*(float scalar) const {
        return {x * scalar, y * scalar};
    }

    Vec2 operator/(float scalar) const {
        return {x / scalar, y / scalar};
    }

    Vec2& operator+=(const Vec2& other) {
        x += other.x;
        y += other.y;
        return *this;
    }

    Vec2& operator-=(const Vec2& other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    // Dot product: projects one vector onto another. Used to split a velocity
    // into components along/across a collision normal.
    float dot(const Vec2& other) const {
        return x * other.x + y * other.y;
    }

    float lengthSquared() const {
        return x * x + y * y;
    }

    float length() const {
        return std::sqrt(lengthSquared());
    }

    // Unit vector in the same direction. Returns the zero vector for a
    // (near) zero-length input to avoid dividing by zero.
    Vec2 normalized() const {
        float len = length();
        return len > 1e-8f ? Vec2{x / len, y / len} : Vec2{0.0f, 0.0f};
    }
};