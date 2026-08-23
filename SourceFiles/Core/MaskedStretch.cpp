#include "pch.h"
#include "MaskedStretch.h"
#include "Histogram.h"
#include "HistogramTransformation.h"
#include "RGBColorSpace.h"

template<typename T>
float MaskedStretch::computeInitalBackground(Image<T>& img)const {

	auto resolution = (img.type() == ImageType::UBYTE) ? Histogram::Resolution::_8bit : Histogram::Resolution::_16bit;
	Histogram h(resolution);
	int r = int(resolution) - 1;
	
	for (T pixel : img) {
		float p = Pixel<float>::toType(pixel);
		if (m_low_clip < p && p <= m_high_clip)
			h[p * r]++;
	}

	return float(h.median()) / r;
}

static float transform(float pixel, float midtone) {
	return pixel * pixel + (1 - pixel) * HistogramTransformation::MTF(pixel, midtone);
}

template<typename T>
void MaskedStretch::apply(Image<T>& img)const {

	using HT = HistogramTransformation;
	float background = computeInitalBackground(img);

	Threads().run([this, &img, background](uint32_t start, uint32_t end)mutable {
		for (int i = 0; i < iterations(); ++i) {

			float b = background + (targetBackground() - background) / (iterations() - i);
			float m = HistogramTransformation::MTF(background, b);
			background = background * background + (1 - background) * b;

			if (img.channels() == 3) {
				for (int y = start; y < end; ++y) {
					for (int x = 0; x < img.cols(); ++x) {
						switch (colorMask()) {
						case ColorMask::HSI: {
							double H = 0, S = 0, I = 0;
							ColorSpace::RGBtoHSI(img.color<double>(x, y), H, S, I);
							I = transform(I, m);
							img.setColor(x, y, ColorSpace::HSItoRGB(H, S, I));
							break;
						}
						case ColorMask::HSV: {
							double H = 0, S = 0, V = 0;
							ColorSpace::RGBtoHSV(img.color<double>(x, y), H, S, V);
							V = transform(V, m);
							img.setColor(x, y, ColorSpace::HSVtoRGB(H, S, V));
							break;
						}
						case ColorMask::CIELab: {
							double L = 0, a = 0, b = 0;
							ColorSpace::RGBtoCIELab(img.color<double>(x, y), L, a, b);
							L = transform(L, m);
							img.setColor(x, y, ColorSpace::CIELabtoRGB(L, a, b));
							break;
						}
						}
					}
				}
			}
			else {
				for (int y = start; y < end; ++y) {
					for (int x = 0; x < img.cols(); ++x) {
						float p = Pixel<float>::toType(img(x, y));
						img(x, y) = Pixel<T>::toType(transform(p, m));
					}
				}
			}
			}
		}, img.rows());
}
template void MaskedStretch::apply(Image8&)const;
template void MaskedStretch::apply(Image16&)const;
template void MaskedStretch::apply(Image32&)const;