#include "pch.h"
#include "AdaptiveStretch.h"
#include "FastStack.h"

template<typename T>
static Image<T> RGBtoL(const Image<T>& src) {

	if (src.channels() == 1)
		return src;

	Image<T> dst(src.rows(), src.cols());

	for (int y = 0; y < src.rows(); ++y)
		for (int x = 0; x < src.cols(); ++x) 
			dst(x, y) = ColorSpace::HSL_L(src.color(x, y));

	return dst;
}

//breaks with ushort(uint8)
template<typename T>
AdaptiveStretch::CDFCurve AdaptiveStretch::computeCDF(const Image<T>& img)const {

	if (img.channels() == 3) {
		Image<T> temp = RGBtoL(img);
		return computeCDF(temp);
	}


	std::vector<uint32_t> pos;
	std::vector<uint32_t> neg;

	int size = [&]() {
		switch (img.type()) {
		case ImageType::UBYTE:
			return 256;
		case ImageType::USHORT:
			return 65536;
		case ImageType::FLOAT:
			return pointCount();
		default:
			return 256;
		}
	}();

	int sx = 0; 
	int sy = 0;
	int cols = img.cols();
	int rows = img.rows();

	if (m_include_roi) {
		sx = (m_roi.left() >= img.cols()) ? 0 : math::max(m_roi.left(), 0);
		sy = (m_roi.top() >= img.rows()) ? 0 : math::max(m_roi.top(), 0);
		cols = math::min(m_roi.right(), cols);
		rows = math::min(m_roi.bottom(), rows);
	}


	uint32_t K = size - 1;
	pos.resize(size, 0);
	neg.resize(size, 0);
	CDFCurve cdf(size);

	float thresh = noiseThreshold();
	
#pragma omp parallel for firstprivate(K, thresh) num_threads(4)
	for (int y = 0; y < img.rows(); ++y) {
		for (int x = 0; x < img.cols(); ++x) {

			float a0 = img.template pixel<float>(x, y);

			float a1 = Pixel<float>::toType(img.at_replicated(x + 1, y));
			uint32_t l1 = math::min(a0, a1) * K;

			float a2 = Pixel<float>::toType(img.at_replicated(x - 1, y + 1));
			uint32_t l2 = math::min(a0, a2) * K;

			float a3 = Pixel<float>::toType(img.at_replicated(x, y + 1));
			uint32_t l3 = math::min(a0, a3) * K;

			float a4 = Pixel<float>::toType(img.at_replicated(x + 1, y + 1));
			uint32_t l4 = math::min(a0, a4) * K;

			if (abs(a0 - a1) > thresh)
				pos[l1]++;
			else
				neg[l1]++;

			if (abs(a0 - a2) > thresh)
				pos[l2]++;
			else
				neg[l2]++;

			if (abs(a0 - a3) > thresh)
				pos[l3]++;
			else
				neg[l3]++;

			if (abs(a0 - a4) > thresh)
				pos[l4]++;
			else
				neg[l4]++;
		}
	}

	float contrast = (m_contrast_protection) ? contrastTreshold() : 0;
	cdf[0] = pos[0] - contrast * neg[0];
	for (int i = 1; i < cdf.size(); ++i)
		cdf[i] = pos[i] - contrast * neg[i] + cdf[i - 1];

	//T min, max;
	//img.computeMinMax(min, max, 0);

	int bm = 0, bM = K;// Pixel<float>::toType(max)* K;
	double mindiff = 0;

	//find "greatest" net_cdf decrease
	for (int i = bm; i < bM; ++i) {
		float d = cdf[i + 1] - cdf[i];
		if (d < mindiff)
			mindiff = d;
	}

	if (mindiff < 0) {
		mindiff = -mindiff;
		for (int i = bm; i <= bM; ++i)
			cdf[i] += (i - bm) * (mindiff + 1 / (bM - bm));
	}

	cdf.setMin(cdf[bm]);
	cdf.setMax(cdf[bM]);

	return cdf;
}
template AdaptiveStretch::CDFCurve AdaptiveStretch::computeCDF(const Image8& img)const;
template AdaptiveStretch::CDFCurve AdaptiveStretch::computeCDF(const Image16& img)const;
template AdaptiveStretch::CDFCurve AdaptiveStretch::computeCDF(const Image32& img)const;

template <typename T>
void AdaptiveStretch::apply(Image<T>& img)const {

	auto cdf = computeCDF(img);

	int multiplier = (img.type() == ImageType::FLOAT) ? m_data_points - 1 : 1;

	float n = 1.0 / (cdf.max() - cdf.min());

	for (auto& v : img)
		v = Pixel<T>::toType((cdf[v * multiplier] - cdf.min()) * n);

}
template void AdaptiveStretch::apply(Image8&)const;
template void AdaptiveStretch::apply(Image16&)const;
template void AdaptiveStretch::apply(Image32&)const;

template <typename T>
void AdaptiveStretch::applyWith(Image<T>& img, CDFCurve& cdf)const {

	if (cdf.empty())
		cdf = computeCDF(img);

	int multiplier = (isFloatImage(img)) ? m_data_points - 1 : 1;

	float n = 1.0 / (cdf.max() - cdf.min());

	for (auto& v : img)
		v = Pixel<T>::toType((cdf[v * multiplier] - cdf.min()) * n);
}
template void AdaptiveStretch::applyWith(Image8&, CDFCurve&)const;
template void AdaptiveStretch::applyWith(Image16&, CDFCurve&)const;
template void AdaptiveStretch::applyWith(Image32&, CDFCurve&)const;
