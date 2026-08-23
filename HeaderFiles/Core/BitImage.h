#pragma once
class BitImage {

#pragma pack(push, 1)
    struct Header {
        const char signature[3] = { 'B','I','T' };
        uint32_t file_size = 0; //bytes
        const uint16_t data_offset = 20;
        uint32_t rows = 0;
        uint32_t cols = 0;
        uint16_t channels = 0;
        uint8_t buffer = 0;
    };
#pragma pack(pop)

    std::unique_ptr<uint8_t[]> m_data;
    int m_rows = 0;
    int m_cols = 0;
    int m_channels = 0;
    uint32_t m_px_count = 0;
    int m_byte_width = 0;
    int m_channel_size = 0; //bytes

public:
    BitImage(int rows, int cols, int channels = 1);

    uint8_t* data()const { return m_data.get(); }

    int rows()const { return m_rows; }

    int cols()const { return m_cols; }

    int channels()const { return m_channels; }

    uint32_t byteSize()const { return m_channel_size * m_channels; }

    bool getBit(int x, int y, int ch)const;

    void setBit(int x, int y, int ch, bool bit);

    Image8 toByteImage()const;

    void writeBitImage(std::filesystem::path path)const;

    static void readBitImage(const std::filesystem::path& path, Image8& img);
};

