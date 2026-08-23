#pragma once
#include "pch.h"
#include <numbers>
#include <Complex>



typedef std::complex<float> Complexf;
typedef std::complex<double> Complex;
typedef std::vector<Complexf> ComplexVectorf;
typedef std::vector<Complex> ComplexVector;



namespace math {
    constexpr inline double _2pi = 2 * std::numbers::pi;

    double clip(double value, double low = 0.0, double high = 1.0);

    float clipf(float value, float low = 0.0, float high = 1.0);

    /*inline int clip(int value, int low, int high) {
        if (value > high)
            return high;
        else if (value < low)
            return low;
        return value;
    }*/

    template<typename T>
    T min(T a, T b);
    
    template<typename T>
    T max(T a, T b);

    inline double distance(double x1, double y1, double x2, double y2) { return sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1)); }

    inline float distancef(float x1, float y1, float x2, float y2) { return sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1)); }

    constexpr inline float radiansToDegrees(float rads) { return rads * 180 / std::numbers::pi; }

    constexpr inline double radiansToDegrees(double rads) { return rads * 180 / std::numbers::pi; }

    constexpr inline float degreesToRadians(float deg) { return deg * std::numbers::pi / 180; }

    constexpr inline double degreesToRadians(double deg) { return deg * std::numbers::pi / 180; }

    /*template<typename T>
    double mean(const std::vector<T>& vector) {

        double sum = 0;
        for (T val : vector)
            sum += val;

        return sum / vector.size();
    }*/

    //what if vec value is less than mean and is an unsighed int??!!!
    //template <typename T>

    /*inline double standardDeviation(const std::vector<double>& vector) {

        double mean = math::mean(vector);

        double d;
        double var = 0;
        for (float v : vector) {
            d = v - mean;
            var += d * d;
        }

        return sqrt(var / vector.size());
    }

    inline double standardDeviation(const std::vector<float>& vector) {

        double mean = math::mean(vector);

        double d;
        double var = 0;
        for (float v : vector) {
            d = v - mean;
            var += d * d;
        }

        return sqrt(var / vector.size());
    }

    inline double standardDeviation(const std::vector<uint16_t>& vector) {

        int mean = math::mean(vector);

        int d;
        double var = 0;
        for (uint16_t v : vector) {
            d = int(v) - mean;
            var += d * d;
        }

        return sqrt(var / vector.size());
    }

    inline double standardDeviation(const std::vector<uint8_t>& vector) {

        int mean = math::mean(vector);

        int d;
        double var = 0;
        for (uint8_t v : vector) {
            d = int(v) - mean;
            var += d * d;
        }

        return sqrt(var / vector.size());
    }*/

    template<typename T>
    T median(std::vector<T>& vector, bool inplace = true);

    template<typename T>
    double avgDev(const std::vector<T>& vector, T median) {

        double sum = 0;

        for (auto val : vector)
            sum += abs(double(val) - median);

        return sum / vector.size();
    }

    template<typename T>
    T mad(std::vector<T>& vector, T median, bool inplace = true);

    inline float magnitude(const Complexf& n) {
        return sqrtf(std::norm(n));
    }

    void fft(ComplexVectorf& sample);

    void ifft(ComplexVectorf& sample);
}

inline std::chrono::steady_clock::time_point getTimePoint() {
    return std::chrono::high_resolution_clock().now();
}

inline float duration(std::chrono::steady_clock::time_point start_point) {
    return std::chrono::duration<float, std::milli>(std::chrono::high_resolution_clock::now() - start_point).count();
}

inline void displayTimeDuration(std::chrono::steady_clock::time_point start_point) {
    float dt = std::chrono::duration<float, std::milli>(std::chrono::high_resolution_clock().now() - start_point).count();
    std::cout << ((dt > 1000) ? dt / 1000 : dt)<< ((dt > 1000) ? "s" : "ms") << "\n";
}

inline float byteswap_float(const float inp) {

    unsigned int buff = *(unsigned int*)&inp;
    buff = _byteswap_ulong(buff);

    return *(float*)&buff;
}


struct Status {
    bool m_success = true;
    QString m_message = "";

    Status() = default;

    Status(bool success, QString message) : m_success(success), m_message(message) {}

    explicit operator bool()const { return m_success; }
};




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

    //PointFt toPointFt()const { return PointFt(m_x, m_y); }
};



class PointF {
    float m_x = 0;
    float m_y = 0;

public:
    PointF() = default;

    PointF(float x, float y) : m_x(x), m_y(y) {}

    friend bool operator!=(const PointF& lhs, const PointF& rhs) {
        return (lhs.x() != rhs.x() || lhs.y() != rhs.y());
    }

    friend bool operator==(const PointF& lhs, const PointF& rhs) {
        return (lhs.x() == rhs.x() && lhs.y() == rhs.y());
    }

    friend std::ostream& operator<<(std::ostream& stream, const PointF& point) {
        return stream << point.x() << " " << point.y();
    }

    float x()const { return m_x; }

    float& rx() { return m_x; }

    void setX(float x) { m_x = x; }

    float y()const { return m_y; }

    float& ry() { return m_y; }

    void setY(float y) { m_y = y; }

    //PointFt toPointFt()const { return PointFt(m_x, m_y); }
};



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





class ImagePoint {

    int m_x = 0;
    int m_y = 0;
    uint32_t m_channel = 0;

public:
    ImagePoint() = default;

    ImagePoint(int x, int y) : m_x(x), m_y(y) {}

    ImagePoint(int x, int y, uint32_t ch) : m_x(x), m_y(y), m_channel(ch) {}

    int x()const { return m_x; }

    int& rx() { return m_x; }

    void setX(int x) { m_x = x; }

    int y()const { return m_y; }

    int& ry() { return m_y; }

    void setY(int y) { m_y = y; }

    uint32_t channel()const { return m_channel; }

    bool operator()(ImagePoint& a, ImagePoint& b) { return (a.x() < b.x()); }
};





class ImagePointD {

    double m_x = 0;
    double m_y = 0;
    uint32_t m_channel = 0;

public:
    ImagePointD() = default;

    ImagePointD(double x, double y) : m_x(x), m_y(y) {}

    ImagePointD(double x, double y, uint32_t ch) : m_x(x), m_y(y), m_channel(ch) {}

    double x()const { return m_x; }

    double& rx() { return m_x; }

    void setX(double x) { m_x = x; }

    double y()const { return m_y; }

    double& ry() { return m_y; }

    void setY(double y) { m_y = y; }

    uint32_t channel()const { return m_channel; }

    bool operator()(ImagePointD& a, ImagePointD& b) { return (a.x() < b.x()); }
};


template<typename T>
//requires std::is_same_v<T, uint8_t> || std::is_same_v<T, uint16_t> || std::is_same_v<T, float> || std::is_same_v<T, double>
struct Color {
    T red = 0;
    T green = 0;
    T blue = 0;

    Color(T red, T green, T blue) : red(red), green(green), blue(blue) {}

    Color() = default;
};
typedef Color<uint8_t> Color8;
typedef Color<uint16_t> Color16;
typedef Color<float> ColorF;
typedef Color<double> ColorD;



struct ColorConversion {
    inline static const uint16_t u8_u16 = 257;
    inline static const float u8_f = 1 / 255.0;
    inline static const float u16_f = 1 / 65535.0;

    inline static const uint8_t f_u8 = 255;

public:
    static Color8 toColor8(const Color8& color) {
        return color;
    }

    static Color8 toColor8(const Color16& color) {
        return Color8(color.red / u8_u16, color.green / u8_u16, color.blue / u8_u16);
    }

    static Color8 toColor8(const ColorF& color) {
        return Color8(color.red * f_u8, color.green * f_u8, color.blue * f_u8);
    }


    static Color16 toColor16(const Color8& color) {
        return Color16(color.red * u8_u16, color.green * u8_u16, color.blue * u8_u16);
    }


    static ColorF toColorF(const Color8& color) {
        return ColorF(color.red * u8_f, color.green * u8_f, color.blue * u8_f);
    }

    static ColorF toColorF(const Color16& color) {
        return ColorF(color.red * u16_f, color.green * u16_f, color.blue * u16_f);
    }

    static ColorF toColorF(const ColorF& color) {
        return color;
    }


};



class Threads {

    uint32_t m_thread_count = std::thread::hardware_concurrency();

public:
    std::mutex mutex;

    Threads(uint32_t thread_count) : m_thread_count(thread_count) {}

    Threads() = default;

    uint32_t threadCount()const { return m_thread_count; }

    void setThreadCount(uint32_t thread_count) { m_thread_count = thread_count; }

    template<class Func, class... Args>
    static void runThread(Func&& func, Args&&... args) {
        std::thread(func, args...).detach();
    }

    void run(std::function<void(uint32_t start, uint32_t end)> func, uint32_t size)const {

        if (size == 0 || m_thread_count == 0)
            return;

        uint32_t thread_count = math::min<uint32_t>(size, m_thread_count);
        uint32_t chunk_size = (size > m_thread_count) ? (size / m_thread_count) + 1 : 1;

        std::vector<std::thread> threads;

        for (uint32_t i = 0; i < thread_count; ++i) {
            uint32_t start = i * chunk_size;
            threads.emplace_back(func, start, math::min(start + chunk_size, size));
        }

        for (auto& th : threads)
            th.join();
    }

    void run(std::function<void(uint32_t start, uint32_t end, uint32_t thread_num)> func, uint32_t size)const {

        if (size == 0 || m_thread_count == 0)
            return;

        uint32_t thread_count = math::min<uint32_t>(size, m_thread_count);
        uint32_t chunk_size = (size > m_thread_count) ? (size / m_thread_count) + 1 : 1;

        std::vector<std::thread> threads;

        for (uint32_t i = 0; i < thread_count; ++i) {
            uint32_t start = i * chunk_size;
            threads.emplace_back(func, start, math::min(start + chunk_size, size), i);
        }

        for (auto& th : threads)
            th.join();
    }
};





/*class QEventThreads : QObject {

    uint32_t m_thread_count = std::thread::hardware_concurrency();
    //std::mutex m;
public:
    QMutex qmutex;

    QEventThreads(uint32_t thread_count = std::thread::hardware_concurrency()) : m_thread_count(thread_count) {}

    template<class Func, class... Args>
    static void runThread(Func&& func, Args&&... args) {

        QEventLoop loop;
        auto thread = QThread::create(func, args...);
        connect(thread, &QThread::finished, [&]() { loop.quit(); });
        thread->start();
        loop.exec();
    }

    void run(std::function<void(uint32_t start, uint32_t end)> func, uint32_t size) {

        if (size == 0)
            return;

        uint32_t thread_count = math::min<uint32_t>(size, m_thread_count);
        uint32_t chunk_size = (size > m_thread_count) ? (size / m_thread_count) + 1 : 1;

        std::vector<QThread*> threads;

        std::atomic_uint32_t finished_counter;
        QEventLoop loop;

        auto onFinished = [&, thread_count]() {
            if (++finished_counter >= thread_count)
                loop.quit();
        };

        for (uint32_t i = 0; i < thread_count; ++i) {
            uint32_t start = i * chunk_size;
            auto t = threads.emplace_back(QThread::create(func, start, math::min(start + chunk_size, size)));
            connect(t, &QThread::finished, onFinished);
            t->start();
        }

        loop.exec();
    }

    void run(std::function<void(uint32_t start, uint32_t end, uint32_t thread_num)> func, uint32_t size) {

        if (size == 0)
            return;

        //std::lock_guard<std::mutex> lg(m);

        uint32_t thread_count = math::min<uint32_t>(size, m_thread_count);
        uint32_t chunk_size = (size > m_thread_count) ? (size / m_thread_count) + 1 : 1;

        std::vector<QThread*> threads;

        std::atomic_uint32_t finished_counter;
        QEventLoop loop;

        auto onFinished = [&, thread_count]() {
            if (++finished_counter >= thread_count)
                loop.quit();
        };

        for (uint32_t i = 0; i < thread_count; ++i) {
            uint32_t start = i * chunk_size;
            auto t = threads.emplace_back(QThread::create(func, start, math::min(start + chunk_size, size), i));
            connect(t, &QThread::finished, onFinished);
            t->start();
        }

        loop.exec();
    }
};*/