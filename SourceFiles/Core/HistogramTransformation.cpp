#include "pch.h"
#include "HistogramTransformation.h"
#include "Histogram.h"
#include "FastStack.h"


using HT = HistogramTransformation;

float MTFCurve::MTF(float pixel, float midtone) {

	if (pixel <= 0.0f) return 0;

	else if (pixel >= 1) return 1;

	else if (pixel == midtone)  return 0.5;

	return ((midtone - 1) * pixel) / (((2 * midtone - 1) * pixel) - midtone);
}

float MTFCurve::transformPixel(float pixel)const {
	pixel = (pixel - m_shadow) * m_dv;
	return MTF(pixel);
}

float MTFCurve::MTF(float pixel)const {

	if (pixel <= 0.0f) return 0;

	else if (pixel >= 1) return 1;

	else if (pixel == m_midtone)  return 0.5;

	return (m_m1 * pixel) / ((m_m2 * pixel) - m_midtone);
}

std::vector<uint16_t> MTFCurve::generate16Bit_LUT()const {

	std::vector<uint16_t>lut(65536);
	for (int el = 0; el < 65536; ++el)
		lut[el] = transformPixel(el / 65535.0f) * 65535;

	return lut;
}

std::vector<uint16_t> MTFCurve::generate8Bit_LUT()const {

	std::vector<uint16_t> lut(256);
	for (int el = 0; el < 256; ++el)
		lut[el] = transformPixel(el / 255.0f) * 255;

	return lut;
}

template <typename T>
void MTFCurve::apply(Image<T>& img, int ch)const {

	if (isFloatImage(img))
		for (T& pixel : img.channel(ch))
			pixel = transformPixel(pixel);

	else {
		auto lut = (isUShortImage(img)) ? generate16Bit_LUT() : generate8Bit_LUT();
		for (T& pixel : img.channel(ch))
			pixel = lut[pixel];
	}
}

template <typename T>
void MTFCurve::apply(Image<T>& img)const {

	if (isFloatImage(img))
		for (T& pixel : img)
			pixel = transformPixel(pixel);

	else {
		auto lut = (isUShortImage(img)) ? generate16Bit_LUT() : generate8Bit_LUT();
		for (T& pixel : img)
			pixel = lut[pixel];
	}
}




float HT::MTF(float pixel, float midtone) {

	if (pixel <= 0.0f) return 0;

	else if (pixel >= 1) return 1;

	else if (pixel == midtone)  return 0.5;

	return ((midtone - 1) * pixel) / (((2 * midtone - 1) * pixel) - midtone);
}

float HT::transformPixel(Component component, float pixel)const {
	return (*this)[component].transformPixel(pixel);
}

Histogram HT::transformHistogram(Component component, const Histogram& histogram)const {

	if ((*this)[component].isIdentity())
		return histogram;

	auto transformed = histogram;
	transformed.fillZero();
	float m = histogram.resolution() - 1;

	for (int el = 0; el < histogram.resolution(); ++el)
		transformed[transformPixel(component, el / m) * m] += histogram[el];

	return transformed;
}

template<typename T>
void HT::apply(Image<T>& img)const {

	using C = Component;

	if (!(*this)[C::rgb_k].isIdentity())
		(*this)[C::rgb_k].apply(img);
		
	if (img.channels() == 1)
		return;

	if (!(*this)[C::red].isIdentity())
		(*this)[C::red].apply(img, 0);

	if (!(*this)[C::green].isIdentity())
		(*this)[C::green].apply(img, 1);

	if (!(*this)[C::blue].isIdentity())
		(*this)[C::blue].apply(img, 2);

}
template void HT::apply(Image8&)const;
template void HT::apply(Image16&)const;
template void HT::apply(Image32&)const;





template<typename T>
void ScreenTransferFunction::computeSTF(const Image<T>& img) {

	m_mtf.setMidtone(0.25);

	float median = 0, nMAD = 0;
	for (int ch = 0; ch < img.channels(); ++ch) {
		T cm = img.computeMedian(ch, true);
		median += cm;
		nMAD += img.compute_nMAD(ch, cm, true);
	}

	median = Pixel<float>::toType(T(median / img.channels()));
	nMAD = Pixel<float>::toType(T(nMAD / img.channels()));

	float shadow = (median > 2.8 * nMAD) ? median - 2.8f * nMAD : 0;
	float midtone = MTFCurve::MTF(median - shadow, m_mtf.midtone());

	m_mtf.setShadow(shadow);
	m_mtf.setMidtone(midtone);
}
template void ScreenTransferFunction::computeSTF(const Image8&);
template void ScreenTransferFunction::computeSTF(const Image16&);
template void ScreenTransferFunction::computeSTF(const Image32&);

float ScreenTransferFunction::transformPixel(float pixel)const { return m_mtf.transformPixel(pixel); }