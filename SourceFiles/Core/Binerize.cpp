#include "pch.h"
#include "Binerize.h"
#include "FastStack.h"

template<typename T>
void Binerize::apply(Image<T>& img)const {

	std::array<T, 3> threshold;
	for (int i = 0; i < m_threshold.size(); ++i)
		threshold[i] = Pixel<T>::toType(m_threshold[i]);

	for (int ch = 0; ch < img.channels(); ++ch)
		for (auto pixel = img.begin(ch); pixel != img.end(ch); ++pixel)
			*pixel = (*pixel > threshold[ch]) ? Pixel<T>::max() : 0;
}
template void Binerize::apply(Image8&)const;
template void Binerize::apply(Image16&)const;
template void Binerize::apply(Image32&)const;