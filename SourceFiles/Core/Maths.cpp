#include "pch.h"
#include "Maths.h"

double math::clip(double value, double low, double high) {
    if (value > high)
        return high;
    else if (value < low)
        return low;
    return value;
}

float math::clipf(float value, float low, float high) {
    if (value > high)
        return high;
    else if (value < low)
        return low;
    return value;
}

template<typename T>
T math::min(T a, T b) { return (a < b) ? a : b; }
template int8_t math::min(int8_t, int8_t);
template uint8_t math::min(uint8_t, uint8_t);
template int16_t math::min(int16_t, int16_t);
template uint16_t math::min(uint16_t, uint16_t);
template int math::min(int, int);
template uint32_t math::min(uint32_t, uint32_t);
template float math::min(float, float);
template double math::min(double, double);

template<typename T>
T math::max(T a, T b) { return (a > b) ? a : b; }
template int8_t math::max(int8_t, int8_t);
template uint8_t math::max(uint8_t, uint8_t);
template int16_t math::max(int16_t, int16_t);
template uint16_t math::max(uint16_t, uint16_t);
template int math::max(int, int);
template uint32_t math::max(uint32_t, uint32_t);
template float math::max(float, float);
template double math::max(double, double);

template<typename T>
T math::median(std::vector<T>& vector, bool inplace) {

    if (inplace) {
        size_t mid = vector.size() / 2;
        std::nth_element(vector.begin(), vector.begin() + mid, vector.end());
        return vector[mid];
    }

    std::vector<T> copy(vector.size());
    memcpy(&copy[0], &vector[0], vector.size() * sizeof(T));

    size_t mid = copy.size() / 2;
    std::nth_element(copy.begin(), copy.begin() + mid, copy.end());
    return copy[mid];
}
template uint8_t math::median(std::vector<uint8_t>& vector, bool);
template uint16_t math::median(std::vector<uint16_t>& vector, bool);
template float math::median(std::vector<float>& vector, bool);

template<typename T>
T math::mad(std::vector<T>& vector, T median, bool inplace) {

    if (inplace) {
        size_t mid = vector.size() / 2;

        for (auto& val : vector)
            val = abs(double(val) - median);

        std::nth_element(vector.begin(), vector.begin() + mid, vector.end());
        return vector[mid];
    }

    std::vector<T> copy(vector.size());
    memcpy(&copy[0], &vector[0], vector.size() * sizeof(T));

    size_t mid = copy.size() / 2;
    for (auto& val : copy)
        val = abs(double(val) - median);

    std::nth_element(copy.begin(), copy.begin() + mid, copy.end());
    return copy[mid];
}
template uint8_t math::mad(std::vector<uint8_t>&, uint8_t, bool);
template uint16_t math::mad(std::vector<uint16_t>&, uint16_t, bool);
template float math::mad(std::vector<float>&, float, bool);

void math::fft(ComplexVectorf& sample) {

    int n = sample.size();
    int n_2 = n / 2;

    if (n <= 1)
        return;

    ComplexVectorf evens(n_2);
    ComplexVectorf odds(n_2);

    for (int i = 0, j = 0; i < n_2; ++i) {
        evens[i] = sample[j++];
        odds[i] = sample[j++];
    }

    fft(evens);
    fft(odds);

    const double c = -math::_2pi / n;
    const Complex w = Complex(cos(c), sin(c));
    Complex wn = { 1, 0 };

    for (int j = 0; j < n_2; ++j) {
        Complex t = wn * Complex(odds[j]);

        sample[j] = Complex(evens[j]) + t;
        sample[j + n_2] = Complex(evens[j]) - t;

        wn *= w;
    }
}

static void _ifft(ComplexVectorf& sample) {

    int n = sample.size();
    int n_2 = n / 2;

    if (n <= 1)
        return;

    ComplexVectorf evens(n_2);
    ComplexVectorf odds(n_2);

    for (int i = 0, j = 0; i < n_2; ++i) {
        evens[i] = sample[j++];
        odds[i] = sample[j++];
    }

    _ifft(evens);
    _ifft(odds);

    const double c = -math::_2pi / n;
    const Complex w = Complex(cos(c), sin(c));
    Complex wn = { 1, 0 };

    for (int j = 0; j < n_2; ++j) {
        Complex t = wn * Complex(odds[j]);

        sample[j] = Complex(evens[j]) + t;
        sample[j + n_2] = Complex(evens[j]) - t;

        wn *= w;
    }
}

void math::ifft(ComplexVectorf& sample) {

    //_ifft(sample);

    //for (auto& s : sample)
        //s /= sample.size();

    auto func = [](auto&& self, ComplexVectorf& sample) {
        int n = sample.size();
        int n_2 = n / 2;

        if (n <= 1)
            return;

        ComplexVectorf evens(n_2);
        ComplexVectorf odds(n_2);

        for (int i = 0, j = 0; i < n_2; ++i) {
            evens[i] = sample[j++];
            odds[i] = sample[j++];
        }

        self(self, evens);
        self(self, odds);

        const double c = -math::_2pi / n;
        const Complex w = Complex(cos(c), -sin(c));
        Complex wn = { 1, 0 };

        for (int j = 0; j < n_2; ++j) {
            Complex t = wn * Complex(odds[j]);

            sample[j] = Complex(evens[j]) + t;
            sample[j + n_2] = Complex(evens[j]) - t;

            wn *= w;
        }
        };

    func(func, sample);

    for (auto& s : sample)
        s /= sample.size();
}



template struct Color<uint8_t>;
template struct Color<uint16_t>;
template struct Color<float>;
template struct Color<double>;