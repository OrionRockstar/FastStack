#include "pch.h"
#include "CurvesTransformation.h"
#include "FastStack.h"

void CurveTransform::setInterpolation(ColorComponent comp, Curve::Type type) {
	curve(comp).setInterpolation(type);
}

void CurveTransform::setDataPoints(ColorComponent comp, std::vector<QPointF> points) {
	curve(comp).setDataPoints(points);
}

template<typename T>
void CurveTransform::apply(Image<T>& img)const {

	using CC = ColorComponent;
	using CCR = const Curve&;

	auto applyChannel = [&, this](const Curve& curve, int ch) {
		for (auto& p : ImageChannel(img, ch))
			p = Pixel<T>::toType(math::clip(curve.interpolate(Pixel<float>::toType(p))));
	};

	CCR RGB_K = curve(CC::rgb_k);

	if (!RGB_K.isIdentity()) {

		for (int ch = 0; ch < img.channels(); ++ch)
			std::thread(applyChannel, RGB_K, ch).join();
	}

	if (img.channels() == 1)
		return;

	CCR red = curve(CC::red);
	CCR green = curve(CC::green);
	CCR blue = curve(CC::blue);

	if (!red.isIdentity() || !green.isIdentity() || !blue.isIdentity()) {
		std::thread(applyChannel, red, 0).join();
		std::thread(applyChannel, green, 1).join();
		std::thread(applyChannel, blue, 2).join();
	}

	CCR Lightness = curve(CC::Lightness);
	CCR a = curve(CC::a);
	CCR b = curve(CC::b);

	if (!Lightness.isIdentity() || !a.isIdentity() || !b.isIdentity()) {

#pragma omp parallel for num_threads(3)
		for (int y = 0; y < img.rows(); ++y) {
			for (int x = 0; x < img.cols(); ++x) {
				auto rgb = img.template color<double>(x, y);

				double L, _a, _b;
				ColorSpace::RGBtoCIELab(rgb, L, _a, _b);
				rgb = ColorSpace::CIELabtoRGB(Lightness.interpolate(L), a.interpolate(_a), b.interpolate(_b));
				
				img.template setColor<>(x, y, rgb);
			}
		}
	}



	CCR c = curve(CC::c);

	if (!c.isIdentity()) {

#pragma omp parallel for num_threads(3)
		for (int y = 0; y < img.rows(); ++y) {
			for (int x = 0; x < img.cols(); ++x) {
				auto rgb = img.template color<double>(x, y);

				double L, _c, _h;
				ColorSpace::RGBtoCIELch(rgb, L, _c, _h);
				rgb = ColorSpace::CIELchtoRGB(L, c.interpolate(_c), _h);

				img.template setColor<>(x, y, rgb);
			}
		}
	}



	CCR Hue = curve(CC::hue);
	CCR Saturation = curve(CC::saturation);

	if (!Hue.isIdentity() || !Saturation.isIdentity()) {
#pragma omp parallel for num_threads(3)
		for (int y = 0; y < img.rows(); ++y) {
			for (int x = 0; x < img.cols(); ++x) {
				auto rgb = img.template color<double>(x, y);

				double H, S, V, L;
				ColorSpace::RGBtoHSVL(rgb, H, S, V, L);
				rgb = ColorSpace::HSVLtoRGB(Hue.interpolate(H), Saturation.interpolate(S), V, L);

				img.template setColor<>(x, y, rgb);
			}
		}
	}
}
template void CurveTransform::apply(Image8&)const;
template void CurveTransform::apply(Image16&)const;
template void CurveTransform::apply(Image32&)const;

