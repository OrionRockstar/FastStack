#include "pch.h"
#include "Binerize.h"
#include "FastStack.h"

template<typename T>
void Binerize::apply(Image<T>& img)const {

	std::array<T, 3> threshold;
	for (int i = 0; i < m_threshold.size(); ++i)
		threshold[i] = Pixel<T>::toType(m_threshold[i]);

	for (int ch = 0; ch < img.channels(); ++ch)
		for (auto& pixel : img.channel(ch))
			pixel = (pixel > threshold[ch]) ? Pixel<T>::max() : 0;
}
template void Binerize::apply(Image8&)const;
template void Binerize::apply(Image16&)const;
template void Binerize::apply(Image32&)const;


template<typename T>
void Invert::apply(Image<T>& img) {

	for (T& pixel : img)
		pixel = Pixel<T>::max() - pixel;
}
template void Invert::apply(Image8&);
template void Invert::apply(Image16&);
template void Invert::apply(Image32&);