#pragma once
#include <cmath>
#include <cassert>

struct Vector
{
    float x = 0.f;
    float y = 0.f;
    float z = 0.f;

    // Constructors
    constexpr Vector() noexcept = default;
    constexpr Vector(float x, float y, float z) noexcept
        : x(x), y(y), z(z) {}
    explicit constexpr Vector(float scalar) noexcept
        : x(scalar), y(scalar), z(scalar) {}
    explicit constexpr Vector(const float* arr) noexcept
        : x(arr[0]), y(arr[1]), z(arr[2]) {}

    // Array indexing (needed for body.m_vecVelocity[i])
    constexpr float& operator[](int i) noexcept
    {
        assert(i >= 0 && i < 3);
        return (&x)[i];
    }

    constexpr const float& operator[](int i) const noexcept
    {
        assert(i >= 0 && i < 3);
        return (&x)[i];
    }

    // Raw pointer access (useful for engine/ImGui/SDK interop)
    constexpr float* Base() noexcept
    {
        return &x;
    }
    constexpr const float* Base() const noexcept
    {
        return &x;
    }

    // Comparison
    constexpr bool operator==(const Vector& other) const noexcept
    {
        return x == other.x && y == other.y && z == other.z;
    }

    constexpr bool operator!=(const Vector& other) const noexcept
    {
        return !(*this == other);
    }

    bool IsZero(float tolerance = 0.f) const noexcept
    {
        return std::fabs(x) <= tolerance &&
               std::fabs(y) <= tolerance &&
               std::fabs(z) <= tolerance;
    }

    bool IsFinite() const noexcept
    {
        return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
    }

    // Unary operators
    constexpr Vector operator-() const noexcept
    {
        return Vector(-x, -y, -z);
    }

    // Binary vector operators
    constexpr Vector operator+(const Vector& o) const noexcept
    {
        return Vector(x + o.x, y + o.y, z + o.z);
    }
    constexpr Vector operator-(const Vector& o) const noexcept
    {
        return Vector(x - o.x, y - o.y, z - o.z);
    }
    constexpr Vector operator*(const Vector& o) const noexcept
    {
        return Vector(x * o.x, y * o.y, z * o.z);
    }
    constexpr Vector operator/(const Vector& o) const noexcept
    {
        return Vector(x / o.x, y / o.y, z / o.z);
    }

    // Scalar operators
    constexpr Vector operator*(float s) const noexcept
    {
        return Vector(x * s, y * s, z * s);
    }
    constexpr Vector operator/(float s) const noexcept
    {
        return Vector(x / s, y / s, z / s);
    }

    // Compound assignment
    constexpr Vector& operator+=(const Vector& o) noexcept
    {
        x += o.x;
        y += o.y;
        z += o.z;
        return *this;
    }
    constexpr Vector& operator-=(const Vector& o) noexcept
    {
        x -= o.x;
        y -= o.y;
        z -= o.z;
        return *this;
    }
    constexpr Vector& operator*=(float s) noexcept
    {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }
    constexpr Vector& operator/=(float s) noexcept
    {
        x /= s;
        y /= s;
        z /= s;
        return *this;
    }

    // Math helpers
    constexpr float Dot(const Vector& o) const noexcept
    {
        return x * o.x + y * o.y + z * o.z;
    }

    constexpr Vector Cross(const Vector& o) const noexcept
    {
        return Vector(
            y * o.z - z * o.y,
            z * o.x - x * o.z,
            x * o.y - y * o.x);
    }

    constexpr float LengthSqr() const noexcept
    {
        return x * x + y * y + z * z;
    }
    float Length() const noexcept
    {
        return std::sqrt(LengthSqr());
    }

    constexpr float Length2DSqr() const noexcept
    {
        return x * x + y * y;
    }
    float Length2D() const noexcept
    {
        return std::sqrt(Length2DSqr());
    }

    float NormalizeInPlace() noexcept
    {
        const float len = Length();
        if (len > 0.f)
            *this /= len;
        return len;
    }

    Vector Normalized() const noexcept
    {
        Vector copy = *this;
        copy.NormalizeInPlace();
        return copy;
    }
};

// Allow scalar * Vector (e.g., 0.5f * vec)
constexpr inline Vector operator*(float s, const Vector& v) noexcept
{
    return Vector(v.x * s, v.y * s, v.z * s);
}
struct Vectori
{
    int x = 0, y = 0, z = 0;
};

struct Color
{
    uint8_t r, g, b, a;
};

struct Vector2D
{
    float x, y;
};

struct Vector4D
{
    float x, y, z, w;
};

struct Vector4Di
{
    int x, y, z, w;
};

typedef Vector QAngle;