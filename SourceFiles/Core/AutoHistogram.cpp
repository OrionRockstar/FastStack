#include "pch.h"
#include "AutoHistogram.h"
#include "HistogramTransformation.h"
#include "Histogram.h"
#include "FastStack.h"



float AutoHistogram::shadowClipping(ColorComponent comp)const {
    if (comp == ColorComponent::rgb_k)
        return m_shadow_clipping[0];
    else
        return m_shadow_clipping[int(comp)];
}

void AutoHistogram::setShadowClipping(ColorComponent comp, float percentage) {

    if (comp == ColorComponent::rgb_k)
        m_shadow_clipping = { percentage, percentage, percentage };
    else
        m_shadow_clipping[int(comp)] = percentage;
}

float AutoHistogram::highlightClipping(ColorComponent comp)const {
    if (comp == ColorComponent::rgb_k)
        return m_highlight_clipping[0];
    else
        return m_highlight_clipping[int(comp)];
}

void AutoHistogram::setHighlightClipping(ColorComponent comp, float percentage) {
    
    if (comp == ColorComponent::rgb_k)
        m_highlight_clipping = { percentage, percentage, percentage };
    else
        m_highlight_clipping[int(comp)] = percentage;
}

float AutoHistogram::targetMedian(ColorComponent comp)const {
    if (comp == ColorComponent::rgb_k)
        return m_target_median[0];
    else
        return m_target_median[int(comp)];
}

void AutoHistogram::setTargetMedian(ColorComponent comp, float tgt_median) {

    if (comp == ColorComponent::rgb_k)
        m_target_median = { tgt_median, tgt_median, tgt_median };

    else 
        m_target_median[int(comp)] = tgt_median;
}

double AutoHistogram::computeLogMultiplier(float median, float tgt_median) {

    double xn = median;
    double xnm1 = tgt_median;

    auto ltf = [](double val, double b)->double {return log(1 + val * b); };

    for (int i = 0; i < 100; ++i) {

        double num = (ltf(median, xn) / ltf(1, xn)) - tgt_median;
        double denom = ((ltf(median, xn) / ltf(1, xn)) - (ltf(median, xnm1) / ltf(1, xnm1))) / (xn - xnm1);

        float xnp1 = xn - num / denom;

        if (isnan(xnp1) || isnan(xn))
            return -1;

        if (abs(xn - xnp1) < 0.00001)
            return xnp1;

        xnm1 = xn;
        xn = xnp1;
    }

    return 1.0;
}

template<typename T>
static void rescaleChannel(Image<T>& img, T a, T b, uint32_t channel) {

    if (b <= a)
        return;

    float dba = 1 / Pixel<float>::toType(T(b - a));
    float fa = Pixel<float>::toType(a);

    for (T& pixel : img.channel(channel)) {

        if (pixel < a)
            pixel = 0;

        else if (pixel > b)
            pixel = b;

        else
            pixel = Pixel<T>::toType((Pixel<float>::toType(pixel) - fa) * dba);
    }
}

template<typename T>
static void truncateChannel(Image<T>& img, T a, T b, uint32_t channel) {

    for(T& pixel : img.channel(channel)) {
        if (pixel < a)
            pixel = a;
        else if (pixel > b)
            pixel = b;
    }
}

template <typename T>
void AutoHistogram::apply(Image<T>& img)const {

    Histogram histogram;
    for (int ch = 0; ch < img.channels(); ++ch) {

        histogram.constructHistogram(img, ch);
        float median = (img.type() == ImageType::FLOAT) ? histogram.medianf() : float(histogram.median()) / Pixel<T>::max();

        if (m_histogram_clipping) {

            int i = 0, count = 0;
            auto total = histogram.count();
            while (count < m_shadow_clipping[ch] * 0.01 * total)
                count += histogram[i++];

            float shadow = float(i) / (histogram.resolution() - 1);

            i = histogram.resolution() - 1;
            count = 0;

            while (count < m_highlight_clipping[ch] * 0.01 * total)
                count += histogram[i--];

            float highlight = float(i) / (histogram.resolution() - 1);

            if (shadow >= median)
                median = 0;
            else if (median >= highlight)
                median = 1;
            else
                median = (median - shadow) / (highlight - shadow);

            T low = Pixel<T>::toType(shadow);
            T high = Pixel<T>::toType(highlight);

            truncateChannel(img, low, high, ch);
            rescaleChannel(img, low, high, ch);
        }

        if (m_stretch) {
            switch (m_stretch_method) {

            case StretchMethod::log: {
                auto ltf = [](float val, float b)->float {return log(1 + val * b); };
                float b = computeLogMultiplier(median, m_target_median[ch]);

                if (b != -1.0f) {

                    float c = 1 / ltf(1, b);

                    if (isUByteImage(img) || isUShortImage(img)) {

                        std::vector<uint16_t> lut(Pixel<T>::max() + 1);
                        for (int i = 0; i < lut.size(); ++i)
                            lut[i] = Pixel<T>::toType(c * ltf(Pixel<float>::toType(T(i)), b));

                        for (T& pixel : img.channel(ch))
                            pixel = lut[pixel];
                    }

                    else {
                        for (T& pixel : img.channel(ch))
                            pixel = c * ltf(pixel, b);
                    }
                }
                break;
            }

            case StretchMethod::gamma: {
                
                float gamma = log10(m_target_median[ch]) / log10(median);
                std::cout << img.channels() << "\n";
                if (isUByteImage(img) || isUShortImage(img)) {

                    std::vector<uint16_t> lut(Pixel<T>::max() + 1);

                    for (int i = 0; i < lut.size(); ++i)
                        lut[i] = Pixel<T>::toType(pow(Pixel<float>::toType(T(i)), gamma));

                    for (T& pixel : img.channel(ch))
                        pixel = lut[pixel];
                }

                else
                    for (T& pixel : img.channel(ch))
                        pixel = pow(pixel, gamma);

                break;
            }

            case StretchMethod::mtf: {

                HistogramTransformation ht;
                Component comp = Component::rgb_k;

                if (img.channels() == 3)
                    comp = Component(ch);

                ht.setMidtone(comp, MTFCurve::MTF(median, m_target_median[ch]));
                ht.apply(img);

                break;
            }
            }
        }
    }
}
template void AutoHistogram::apply(Image8&)const;
template void AutoHistogram::apply(Image16&)const;
template void AutoHistogram::apply(Image32&)const;
