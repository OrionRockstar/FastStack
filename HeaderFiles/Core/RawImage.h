#pragma once
#include "Image.h"
#include <QImage>

class RawImage {

public:
	enum class Bitdepth : uint8_t {
		_8bit = 8,
		_16bit = 16
	};

private:
	std::unique_ptr<uint8_t[]> m_data;
	uint32_t m_width = 0;
	uint32_t m_height = 0;
	uint32_t m_channels = 1;
	uint32_t m_px_count = 0;
	Bitdepth m_bpp = Bitdepth::_8bit;
	uint32_t m_memsize = 0;

	uint16_t* m_data16 = nullptr;
public:
	RawImage(int w, int h, int ch, Bitdepth bpp);

	RawImage() = default;

	uint8_t* data()const { return m_data.get(); }

	uint32_t width()const { return m_width; }

	uint32_t height()const { return m_height; }

	uint32_t channels()const { return m_channels; }

	uint32_t pxCount()const { return m_px_count; }

	Bitdepth bitdepth()const { return m_bpp; }

	uint32_t memsize()const { return m_memsize; }

	uint16_t pixel(int x, int y, int ch = 0)const;

	uint16_t pixelAt(int x, int y, int ch = 0)const;
	//bool isSameShape(const RawImage& other) {
		//return (width() == other.width() && height() == other.height() && channels() == other.channels());
	//}

	void toImage8(Image8& img)const;

	void toImage16(Image16& img)const;

	void toQImage(QImage& img)const;

	bool empty()const { return (m_data.get() == nullptr); }
};




struct RawImageStatistics {
	uint32_t width = 0;
	uint32_t height = 0;
	float mean = 0.0f;
	uint16_t median = 0;
	float std_dev = 0.0f;
	uint16_t MAD = 0;
	uint16_t minimum = 0;
	uint16_t maximum = 65535;
	std::vector<uint16_t> stf_lut;

	static RawImageStatistics computeStatistics(const RawImage& img);
};

