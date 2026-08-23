#include "pch.h"
#include "RawImage.h"
#include "HistogramTransformation.h"


RawImage::RawImage(int w, int h, int ch, Bitdepth bpp) : m_width(w), m_height(h), m_channels(ch), m_bpp(bpp) {
    assert((w >= 0 && h >= 0 && (ch == 1 || ch == 3)), "Invalid Image Params");

    m_px_count = w * h;
    m_data = std::make_unique<uint8_t[]>(m_memsize = w * h * ch * int(bpp) / 8);

    if (bpp == Bitdepth::_16bit)
        m_data16 = (uint16_t*)data();
}

uint16_t RawImage::pixel(int x, int y, int ch)const {

    switch (m_bpp) {
    case Bitdepth::_8bit:
        return m_data[m_width * y + x + ch * m_px_count];
    case Bitdepth::_16bit:
        return m_data16[m_width * y + x + ch * m_px_count]; //(uint16_t(data()[pos + 1]) << 8) | data()[pos];
    default:
        return 0;
    }
}

uint16_t RawImage::pixelAt(int x, int y, int ch)const {

    if (x < 0 || width() <= x || y < 0 || height() <= y)
        return 0;

    switch (m_bpp) {
    case Bitdepth::_8bit:
        return m_data[m_width * y + x + ch * m_px_count];
    case Bitdepth::_16bit:
        return m_data16[m_width * y + x + ch * m_px_count]; //(uint16_t(data()[pos + 1]) << 8) | data()[pos];
    default:
        return 0;
    }
}

void RawImage::toImage8(Image8& img)const {

    if (img.rows() != height() || img.cols() != width() || img.channels() != channels())
        img = Image8(height(), width(), channels());

    if (m_bpp == Bitdepth::_16bit) {
        for (int i = 0, j = 0; i < img.totalPxCount(); ++i, j = 2 * i)
            img[i] = Pixel<uint8_t>::toType(uint16_t((uint16_t(data()[j]) << 8) | data()[j + 1]));
    }
    else
        memcpy(img.data(), m_data.get(), width() * height() * channels());
}

void RawImage::toImage16(Image16& img)const {

    if (img.rows() != height() || img.cols() != width() || img.channels() != channels())
        img = Image16(height(), width(), channels());

    if (m_bpp == Bitdepth::_8bit) {
        for (int i = 0; i < img.totalPxCount(); ++i)
            img[i] = Pixel<uint16_t>::toType(data()[i]);
    }
    else
        memcpy(img.data(), m_data.get(), width() * height() * channels() * int(bitdepth()) / 8);
}

void RawImage::toQImage(QImage& img)const {

    if (img.height() != height() || img.width() != width()) {
        if (channels() == 3 && img.format() != QImage::Format_RGB888)
            img = QImage(height(), width(), QImage::Format_RGB888);
        else if (channels() == 1 && img.format() != QImage::Format_Grayscale8)
            img = QImage(height(), width(), QImage::Format_Grayscale8);
    }

    if (m_bpp == Bitdepth::_16bit) {
        int c = width() * height() * channels();
        for (int i = 0, j = 0; i < c; ++i, j = 2 * i)
            img.scanLine(0)[i] = Pixel<uint8_t>::toType(uint16_t((uint16_t(data()[j]) << 8) | data()[j + 1]));
    }
    else
        memcpy(img.scanLine(0), m_data.get(), width() * height() * channels());
}



RawImageStatistics RawImageStatistics::computeStatistics(const RawImage& img) {

    auto res = (img.bitdepth() == RawImage::Bitdepth::_16bit) ? Histogram::Resolution::_16bit : Histogram::Resolution::_8bit;
    Histogram hist(res);

    float mean = 0.0f;
    uint32_t median = 0;
    float std_dev = 0.0f;
    uint32_t MAD = 0;

    RawImageStatistics stats;
    stats.minimum = 65535;
    stats.maximum = 0;

    uint16_t* data16 = reinterpret_cast<uint16_t*>(img.data());
    for (int ch = 0; ch < img.channels(); ++ch) {

        int start = ch * img.pxCount();
        int stop = (ch + 1) * img.pxCount();

        if (img.bitdepth() == RawImage::Bitdepth::_16bit)
            for (int i = start; i < stop; ++i)
                hist[data16[i]]++;
        else
            for (int i = start; i < stop; ++i)
                hist[img.data()[i]]++;

        uint16_t m = hist.median();

        mean += hist.mean();
        median += m;
        std_dev += hist.standardDeviation();
        stats.minimum = math::min(stats.minimum, hist.min());
        stats.maximum = math::max(stats.maximum, hist.max());

        hist.fillZero();

        if (img.bitdepth() == RawImage::Bitdepth::_16bit)
            for (int i = start; i < stop; ++i)
                hist[abs(int(data16[i]) - m)]++;
        else
            for (int i = start; i < stop; ++i)
                hist[abs(int(img.data()[i]) - m)]++;

        MAD += hist.median();
        hist.fillZero();
    }

    stats.width = img.width();
    stats.height = img.height();
    stats.mean = mean / img.channels();
    stats.median = median / img.channels();
    stats.std_dev = std_dev / img.channels();
    stats.MAD = MAD / img.channels();

    stats.stf_lut.resize(int(res));
    uint16_t max = stats.stf_lut.size() - 1;


    float medianf = float(median) / max;
    float nMADf = float(MAD * 1.4826) / max;

    float shadow = (medianf > 2.8 * nMADf) ? medianf - 2.8f * nMADf : 0;
    float midtone = HistogramTransformation::MTF(medianf - shadow, 0.25);
    float dv = 1 / (1 - shadow);

    for (int i = 0; i < stats.stf_lut.size(); ++i)
        stats.stf_lut[i] = HistogramTransformation::MTF(((float(i) / max) - shadow) * dv, midtone) * max;

    return stats;
}