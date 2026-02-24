#include "pch.h"
#include "Sharpen.h"

template <typename T>
void Sharpen::apply(Image<T>& img)const {

	if (m_gf.sigma() == 0.0f)
		return;

	if (img.channels() == 3)
		return applyRGB(img);

	else if (img.channels() == 1)
		return applyMono(img);

}
template void Sharpen::apply(Image8& img)const;
template void Sharpen::apply(Image16& img)const;
template void Sharpen::apply(Image32& img)const;


template <typename T>
void Sharpen::applyRGB(Image<T>& img)const {

	Image<T> blur = img.createGrayscaleImage();
	m_gf.apply(blur);

#pragma omp parallel for
	for (int y = 0; y < img.rows(); ++y) {
		for (int x = 0; x < img.cols(); ++x) {

			double L0, a0, b0;
			ColorSpace::RGBtoCIELab(img.colorAt<double>(x, y), L0, a0, b0);
			double L1 = Pixel<double>::toType(blur(x, y));

			float de = L0 - L1;

			if (abs(de) > threshold()) {
				L0 = math::clipf(L0 + de * amount());
				img.setColor(x, y, ColorSpace::CIELabtoRGB(L0, a0, b0));
			}
		}
	}
}

template <typename T>
void Sharpen::applyMono(Image<T>& img)const {

	Image<T> blur = Image<T>(img);
	m_gf.apply(blur);

	for (int el = 0; el < img.totalPxCount(); ++el) {
		float p = Pixel<float>::toType(img[el]);
		float de = p - Pixel<float>::toType(blur[el]);
		if (abs(de) > threshold())
			img[el] = Pixel<T>::toType(math::clipf(p + de * amount()));
	}
}