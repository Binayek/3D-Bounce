#pragma once

#include <iosfwd>

// Small, dependency-free 3D vector used by game logic and rendering.
class Vec3f {
public:
    float x{0.0f};
    float y{0.0f};
    float z{0.0f};

    constexpr Vec3f() = default;
    constexpr Vec3f(float xValue, float yValue, float zValue)
        : x(xValue), y(yValue), z(zValue) {}

    constexpr float& operator[](int index) {
        return index == 0 ? x : (index == 1 ? y : z);
    }
    constexpr float operator[](int index) const {
        return index == 0 ? x : (index == 1 ? y : z);
    }

    constexpr Vec3f operator+(const Vec3f& rhs) const {
        return {x + rhs.x, y + rhs.y, z + rhs.z};
    }
    constexpr Vec3f operator-(const Vec3f& rhs) const {
        return {x - rhs.x, y - rhs.y, z - rhs.z};
    }
    constexpr Vec3f operator-() const { return {-x, -y, -z}; }
    constexpr Vec3f operator*(float scalar) const {
        return {x * scalar, y * scalar, z * scalar};
    }
    constexpr Vec3f operator/(float scalar) const {
        return scalar == 0.0f ? Vec3f{} : Vec3f{x / scalar, y / scalar, z / scalar};
    }

    constexpr Vec3f& operator+=(const Vec3f& rhs) {
        x += rhs.x; y += rhs.y; z += rhs.z; return *this;
    }
    constexpr Vec3f& operator-=(const Vec3f& rhs) {
        x -= rhs.x; y -= rhs.y; z -= rhs.z; return *this;
    }
    constexpr Vec3f& operator*=(float scalar) {
        x *= scalar; y *= scalar; z *= scalar; return *this;
    }
    constexpr Vec3f& operator/=(float scalar) {
        if (scalar != 0.0f) { x /= scalar; y /= scalar; z /= scalar; }
        return *this;
    }

    constexpr float magnitudeSquared() const { return x*x + y*y + z*z; }
    float magnitude() const;
    Vec3f normalized(float epsilon = 1.0e-6f) const;
    constexpr float dot(const Vec3f& rhs) const {
        return x*rhs.x + y*rhs.y + z*rhs.z;
    }
    constexpr Vec3f cross(const Vec3f& rhs) const {
        return {y*rhs.z - z*rhs.y, z*rhs.x - x*rhs.z, x*rhs.y - y*rhs.x};
    }
};

constexpr Vec3f operator*(float scalar, const Vec3f& value) {
    return value * scalar;
}

std::ostream& operator<<(std::ostream& output, const Vec3f& value);
