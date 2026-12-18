#include "vec3f.h"

#include <cmath>
#include <ostream>

float Vec3f::magnitude() const {
    return std::sqrt(magnitudeSquared());
}

Vec3f Vec3f::normalized(float epsilon) const {
    const float length = magnitude();
    if (length <= epsilon) return {};
    return *this / length;
}

std::ostream& operator<<(std::ostream& output, const Vec3f& value) {
    output << '(' << value.x << ", " << value.y << ", " << value.z << ')';
    return output;
}
