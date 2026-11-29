#pragma once
#include <filesystem>
#include "Maths.h"

typedef std::filesystem::path Path;
typedef std::vector<std::filesystem::path> FileVector;
typedef std::vector<std::filesystem::path> PathVector;




struct Status {
    bool success = true;
    QString message = "";

    Status() = default;

    Status(bool _success, QString _message) : success(_success), message(_message) {}

    explicit operator bool()const { return success; }
};




class PointF;

class Point {
    int m_x = 0;
    int m_y = 0;

public:
    Point() = default;

    Point(int x, int y) : m_x(x), m_y(y) {}

    friend bool operator!=(const Point& lhs, const Point& rhs) {
        return (lhs.x() != rhs.x() || lhs.y() != rhs.y());
    }

    friend bool operator==(const Point& lhs, const Point& rhs) {
        return (lhs.x() == rhs.x() && lhs.y() == rhs.y());
    }

    friend std::ostream& operator<<(std::ostream& stream, const Point& point) {
        return stream << point.x() << " " << point.y();
    }

    int x()const { return m_x; }

    int& rx() { return m_x; }

    void setX(int x) { m_x = x; }

    int y()const { return m_y; }

    int& ry() { return m_y; }

    void setY(int y) { m_y = y; }

    PointF toPointF()const;

    //PointFt toPointFt()const { return PointFt(m_x, m_y); }
};



class PointF {
    double m_x = 0;
    double m_y = 0;

public:
    PointF() = default;

    PointF(double x, double y) : m_x(x), m_y(y) {}

    friend bool operator!=(const PointF& lhs, const PointF& rhs) {
        return (lhs.x() != rhs.x() || lhs.y() != rhs.y());
    }

    friend bool operator==(const PointF& lhs, const PointF& rhs) {
        return (lhs.x() == rhs.x() && lhs.y() == rhs.y());
    }

    friend std::ostream& operator<<(std::ostream& stream, const PointF& point) {
        return stream << point.x() << " " << point.y();
    }

    double x()const { return m_x; }

    double& rx() { return m_x; }

    void setX(double x) { m_x = x; }

    double y()const { return m_y; }

    double& ry() { return m_y; }

    void setY(double y) { m_y = y; }

    Point toPoint()const { return Point(m_x, m_y); }
};

PointF Point::toPointF()const {
    return PointF(m_x, m_y);
}





class Rect {

    int m_x0 = 0;
    int m_y0 = 0;
    int m_x1 = 0;
    int m_y1 = 0;

public:
    Rect() = default;

    Rect(int x, int y, int w, int h) : m_x0(x), m_y0(y), m_x1(x + w), m_y1(y + h) {}

    Rect(Point top_left, Point bottom_right) : m_x0(top_left.x()), m_y0(top_left.y()), m_x1(bottom_right.x()), m_y1(bottom_right.y()) {}

    bool isNull()const { return (left() == 0 && right() == 0 && top() == 0 && bottom() == 0); }

    int left()const { return m_x0; }

    int right()const { return m_y0; }

    int top()const { return m_x1; }

    int bottom()const { return m_y1; }

    int width()const { return m_x1 - m_x0; }

    int height()const { return m_y1 - m_y0; }

    Point topLeft()const { return { m_x0,m_y0 }; }

    Point bottomLeft()const { return { m_x0,m_y1 }; }

    Point topRight()const { return { m_x1,m_y0 }; }

    Point bottomRight()const { return { m_x1,m_y1 }; }
};





struct Threads {

    template<class Func, class... Args>
    static std::thread::id runThread(Func&& func, Args&&... args) {
        std::thread thread(func, args...);
        auto id = thread.get_id();
        thread.detach();
        return id;
    }

    static void run(std::function<void(uint32_t start, uint32_t end)> func, uint32_t size, uint32_t thread_count = std::thread::hardware_concurrency()) {

        if (size == 0 || thread_count == 0)
            return;

        thread_count = math::min(size, thread_count);
        uint32_t chunk_size = (size > thread_count) ? (size / thread_count) + 1 : 1;

        std::vector<std::jthread> threads;

        for (uint32_t i = 0; i < thread_count; ++i) {
            uint32_t start = i * chunk_size;
            threads.emplace_back(func, start, math::min(start + chunk_size, size));
        }
    }

    static void run(std::function<void(uint32_t start, uint32_t end, uint32_t thread_num)> func, uint32_t size, uint32_t thread_count = std::thread::hardware_concurrency()) {

        if (size == 0 || thread_count == 0)
            return;

        thread_count = math::min(size, thread_count);
        uint32_t chunk_size = (size > thread_count) ? (size / thread_count) + 1 : 1;

        std::vector<std::jthread> threads;

        for (uint32_t i = 0; i < thread_count; ++i) {
            uint32_t start = i * chunk_size;
            threads.emplace_back(func, start, math::min(start + chunk_size, size), i);
        }
    }
};