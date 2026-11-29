#pragma once
#include "Image.h"
//#include "Histogram.h"
#include "CustomWidgets.h"
//#include "HistogramView.h"
//#include "StarDetector.h"

struct Statistics;
typedef std::vector<Statistics> StatsVector;

struct Statistics {

	enum BitDepth {
		_float = 1,
		_8bit = 255,
		_10bit = 1023,
		_12bit = 4095,
		_14bit = 16383,
		_16bit = 65535
	};

	BitDepth bitdepth;
	uint32_t pixel_count;
	float mean = 0.0;
	float median = 0;
	float stdDev = 0.0;
	float avgDev = 0.0;
	float MAD = 0;
	//float sqrtBWMV = 0.0;
	float min = 0;
	float max = 1;

	template<typename T>
	static StatsVector computeStatistics(const Image<T>& img, bool clip = false);

	Statistics toBitDepth(BitDepth bitdepth)const;
};
