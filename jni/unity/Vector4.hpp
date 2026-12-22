#pragma once
#include <cmath>

struct Vector4 {
    float X, Y, Z, W;

    // Default constructor
    Vector4() : X(0), Y(0), Z(0), W(0) {}

    // Parameterized constructor
    Vector4(float X, float Y, float Z, float W) : X(X), Y(Y), Z(Z), W(W) {}

    // Copy constructor
    Vector4(const Vector4& other) : X(other.X), Y(other.Y), Z(other.Z), W(other.W) {}

    // Addition operator
    Vector4 operator+(const Vector4& other) const {
        return Vector4(X + other.X, Y + other.Y, Z + other.Z, W + other.W);
    }

    // Subtraction operator
    Vector4 operator-(const Vector4& other) const {
        return Vector4(X - other.X, Y - other.Y, Z - other.Z, W - other.W);
    }

    // Multiplication by scalar
    Vector4 operator*(float scalar) const {
        return Vector4(X * scalar, Y * scalar, Z * scalar, W * scalar);
    }

    // Division by scalar
    Vector4 operator/(float scalar) const {
        return Vector4(X / scalar, Y / scalar, Z / scalar, W / scalar);
    }

    // Dot product
    float Dot(const Vector4& other) const {
        return X * other.X + Y * other.Y + Z * other.Z + W * other.W;
    }

    // Magnitude
    float Magnitude() const {
        return sqrt(X * X + Y * Y + Z * Z + W * W);
    }

    // Normalize
    Vector4 Normalize() const {
        float mag = Magnitude();
        if (mag > 0) {
            return *this / mag;
        }
        return Vector4();
    }
};


