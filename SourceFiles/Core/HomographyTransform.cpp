#include "pch.h"
#include "HomographyTransform.h"



template<typename T>
void HomographyTransform::apply(Image<T>& src, const HomographyMatrix& h)const {

	Image<T> temp(src.rows(), src.cols(), src.channels());

	for (uint32_t ch = 0; ch < src.channels(); ++ch) {
#pragma omp parallel for
		for (int y = 0; y < src.rows(); ++y) {

			double yx = y * h(0, 1) + h(0, 2);
			double yy = y * h(1, 1) + h(1, 2);
			double yz = y * h(2, 1) + h(2, 2);

			for (int x = 0; x < src.cols(); ++x) {
				double x_s = x * h(0, 0) + yx;
				double y_s = x * h(1, 0) + yy;
				double z = x * h(2, 0) + yz;

				temp(x, y, ch) = m_interpolator.interpolatePixel(src, { x_s / z, y_s / z }, ch);
			}
		}
	}
	temp.moveTo(src);
}
template void HomographyTransform::apply(Image8&, const HomographyMatrix&)const;
template void HomographyTransform::apply(Image16&, const HomographyMatrix&)const;
template void HomographyTransform::apply(Image32&, const HomographyMatrix&)const;