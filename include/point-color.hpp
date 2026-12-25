#ifndef P2D_H
#define P2D_H

#include <concepts>

/**
 * UnRAPS a Point into its x and y components.
 * @param p The point.
 * @return The expanded terms (fun(PointUnRAP(p)) becomes fun(p.x, p.y)
 */
#define PointUnRAP(p) (p).x, (p).y

template <typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;

template <Numeric T = int> struct Point {
    T x, y;
    constexpr Point(T x = 0, T y = 0) : x(x), y(y) {}
    constexpr Point operator+(Point o) const { return Point{x + o.x, y + o.y}; }
    constexpr Point operator+(T o) const { return Point{x + o, y + o}; }
    constexpr Point operator-(Point o) const { return Point{x - o.x, y - o.y}; }
    constexpr Point operator-(T o) const { return Point{x - o, y - o}; }
    constexpr Point operator*(Point o) const { return Point{x * o.x, y * o.y}; }
    constexpr Point operator*(T o) const { return Point{x * o, y * o}; }
    constexpr Point operator/(T o) const { return Point{x / o, y / o}; }
    constexpr bool operator==(Point o) const {
        return (x == o.x) && (y == o.y);
    }
    constexpr Point& operator+=(Point o) const {
        x += o.x;
        y += o.y;
        return *this;
    }
    constexpr Point& operator+=(T o) const {
        x += o;
        y += o;
        return *this;
    }
    constexpr Point& operator-=(Point o) const {
        x -= o.x;
        y -= o.y;
        return *this;
    }
    constexpr Point& operator-=(T o) const {
        x -= o;
        y -= o;
        return *this;
    }
    constexpr Point& operator*=(Point o) const {
        x *= o.x;
        y *= o.y;
        return *this;
    }
    constexpr Point& operator*=(T o) const {
        x *= o;
        y *= o;
        return *this;
    }
    constexpr Point& operator/=(T o) const {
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


#endif
