#include "pch.h"
#include "BitImage.h"



BitImage::BitImage(int rows, int cols, int channels) {

    m_byte_width = (cols / 8) + ((cols % 8 == 0) ? 0 : 1);

    m_data = std::make_unique<uint8_t[]>(rows * m_byte_width);
    for (int i = 1; i <= rows; ++i)
        m_data[i - 1] = i;

    m_rows = rows;
    m_cols = cols;
    m_channels = channels;
    m_px_count = rows * cols;
    m_channel_size = rows * m_byte_width;
}

bool BitImage::getBit(int x, int y, int ch)const {

    int col = x / 8;
    int ox = 7 - (x % 8);

    return (m_data[ch * m_channel_size + y * m_byte_width + col] >> ox) & 1;
}

void BitImage::setBit(int x, int y, int ch, bool bit) {

    int col = x / 8;
    int ox = 7 - (x % 8);
    int pos = ch * m_channel_size + y * m_byte_width + col;
    uint8_t byte = m_data[pos];
    uint8_t mask = (1 << ox);

    m_data[pos] = (bit) ? byte | mask : byte & ~mask;
}

Image8 BitImage::toByteImage()const {

    Image8 img(rows(), cols(), channels());
    for (int ch = 0; ch < channels(); ++ch)
        for (int y = 0; y < rows(); ++y)
            for (int x = 0; x < cols(); ++x)
                img(x, y, ch) = getBit(x, y, ch);

    return img;
}

void BitImage::writeBitImage(std::filesystem::path path)const {

    path += ".bit";
    std::fstream stream(path, std::ios::out | std::ios::binary);

    Header h;
    h.file_size = h.data_offset + byteSize();
    h.rows = rows();
    h.cols = cols();
    h.channels = channels();
    stream.write((char*)&h, sizeof(h));
    stream.write((char*)data(), byteSize());
}

void BitImage::readBitImage(const std::filesystem::path& path, Image8& img) {

    std::fstream stream(path, std::ios::in | std::ios::binary);
    Header h;
    stream.read((char*)&h, sizeof(h));

    BitImage bit(h.rows, h.cols, h.channels);
    stream.read((char*)bit.data(), bit.byteSize());

    img = bit.toByteImage();
}