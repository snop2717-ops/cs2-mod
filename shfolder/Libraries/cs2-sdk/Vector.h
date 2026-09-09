#pragma once

struct Vector
{
    float x = 0, y = 0, z = 0;

    bool operator==(const Vector& other) const
    {
        return x == other.x &&
               y == other.y &&
               z == other.z;
    }
    float Length2D() const
    {
        return x * x + y * y;
    }
    Vector operator-(const Vector& other) const
    {
        return Vector(x - other.x, y - other.y, z - other.z);
    }
};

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