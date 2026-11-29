#pragma once
#include "pch.h"
#include <numbers>
#include <Complex>



typedef std::complex<float> Complexf;
typedef std::complex<double> Complex;
typedef std::vector<Complexf> ComplexVectorf;
typedef std::vector<Complex> ComplexVector;
//typedef std::filesystem::path Path;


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



//requires works!!!
template<typename T>
requires std::is_same_v<T, uint8_t> || std::is_same_v<T, uint16_t> || std::is_floating_point_v<T>//std::is_same_v<T, float> || std::is_same_v<T, double>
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

