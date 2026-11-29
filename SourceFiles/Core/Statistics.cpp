#include "pch.h"
#include "Statistics.h"


template<typename T>
StatsVector  Statistics::computeStatistics(const Image<T>& img, bool clip) {

	StatsVector  statsvector;
	statsvector.reserve(img.channels());

	for (int ch = 0; ch < img.channels(); ++ch) {
		Statistics stats;
		switch (img.type()) {
		case ImageType::UBYTE:
			stats.bitdepth = _8bit;
			break;
		case ImageType::USHORT:
			stats.bitdepth = _16bit;
			break;
		case ImageType::FLOAT:
			stats.bitdepth = _float;
		}
		stats.pixel_count = (clip) ?  img.computeClippedPxCount(ch) : img.pxCount();
		stats.min = img.computeMin(ch, clip);
		stats.max = img.computeMax(ch, clip);
		stats.mean = img.computeMean(ch, clip);
		stats.median = img.computeMedian(ch, clip);
		stats.stdDev = img.computeStdDev(ch, stats.mean, clip);
		stats.avgDev = img.computeAvgDev(ch, T(stats.median), clip);
		stats.MAD = img.computeMAD(ch, T(stats.median), clip);

		statsvector.emplace_back(stats);
	}

	return statsvector;
}
template StatsVector  Statistics::computeStatistics(const Image8& img, bool clip);
template StatsVector  Statistics::computeStatistics(const Image16& img, bool clip);
template StatsVector  Statistics::computeStatistics(const Image32& img, bool clip);



Statistics Statistics::toBitDepth(BitDepth bit)const {

	Statistics s;
	s.pixel_count = pixel_count;
	s.bitdepth = bit;
	BitDepth old_bit = bitdepth;
	float v = float(bit) / old_bit;

	s.mean = mean * v;
	s.median = median * v;
	s.stdDev = stdDev * v;
	s.avgDev = avgDev * v;
	s.MAD = MAD * v;
	s.min = min * v;
	s.max = max * v;

	return s;
}