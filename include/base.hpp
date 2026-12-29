#ifndef BASE_HPP
#define BASE_HPP

#include <concepts>
#include <random>

/**
 * UnRAPS a Point into its x and y components.
 * @param p The point.
 * @return The expanded terms (fun(PointUnRAP(p)) becomes fun(p.x, p.y)
 */
#define PointUnRAP(p) (p).x, (p).y

template <typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;

template <Numeric T = int> struct Point2 {
    T x, y;
    constexpr explicit Point2(T x = 0, T y = 0) : x(x), y(y) {}
    constexpr Point2 operator+(Point2 o) const {
        return Point2{x + o.x, y + o.y};
    }
    constexpr Point2 operator+(T o) const { return Point2{x + o, y + o}; }
    constexpr Point2 operator-(Point2 o) const {
        return Point2{x - o.x, y - o.y};
    }
    constexpr Point2 operator-(T o) const { return Point2{x - o, y - o}; }
    constexpr Point2 operator*(Point2 o) const {
        return Point2{x * o.x, y * o.y};
    }
    constexpr Point2 operator*(T o) const { return Point2{x * o, y * o}; }
    constexpr Point2 operator/(T o) const { return Point2{x / o, y / o}; }
    constexpr bool operator==(Point2 o) const {
        return (x == o.x) && (y == o.y);
    }
    constexpr Point2& operator+=(Point2 o) const {
        x += o.x;
        y += o.y;
        return *this;
    }
    constexpr Point2& operator+=(T o) const {
        x += o;
        y += o;
        return *this;
    }
    constexpr Point2& operator-=(Point2 o) const {
        x -= o.x;
        y -= o.y;
        return *this;
    }
    constexpr Point2& operator-=(T o) const {
        x -= o;
        y -= o;
        return *this;
    }
    constexpr Point2& operator*=(Point2 o) const {
        x *= o.x;
        y *= o.y;
        return *this;
    }
    constexpr Point2& operator*=(T o) const {
        x *= o;
        y *= o;
        return *this;
    }
    constexpr Point2& operator/=(T o) const {
        x /= o;
        y /= o;
        return *this;
    }
};

/**
 * @brief UnRAPs an SDL_Color, with no alpha
 */
#define RGBUnRAP(c) (c).r, (c).g, (c).b
// Same, but WITH alpha!
#define RGBAUnRAP(c) (c).r, (c).g, (c).b, (c).a

std::mt19937_64 fullSeedMt64();
extern thread_local std::mt19937_64 gRand;
/**
 * @brief Generates a random integer from [0, max] inclusive.
 */
int randInt(int max);
/**
 * @brief Generates a random integer from [min, max] inclusive.
 */
int randInt(int min, int max);

#endif
