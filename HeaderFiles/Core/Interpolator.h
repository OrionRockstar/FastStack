#pragma once
#include "Image.h"
#include <array>
#include "Maths.h"


class Interpolator {
public:
	enum class Type {
		nearest_neighbor,
		bilinear,
		bicubic_spline,
		bicubic_b_spline,
		cubic_b_spline,
		catmull_rom,
		lanczos3
	};

	Interpolator::Type m_type = Interpolator::Type::bicubic_spline;
	float m_clamp_thresh = 0.3f;

	Interpolator(Interpolator::Type type = Interpolator::Type::bicubic_spline) : m_type(type) {}

private:
	template <typename T>
	static std::array<float, 4> getKernelRow(const Image<T>& img, int x, int y, int ch) {
		std::array<float, 4> pixrow;
		const T* im = &img(x, y, ch);

		pixrow[0] = *(--im);
		pixrow[1] = *(++im);
		pixrow[2] = *(++im);
		pixrow[3] = *(++im);

		return pixrow;
	}

	template <typename T>
	static std::array<float, 6> getKernelRow6(const Image<T>& img, int x, int y, int ch) {
		std::array<float, 6> pixrow;
		const T* im = &img(x, y, ch);

		pixrow[0] = *(im -= 2);
		pixrow[1] = *(++im);
		pixrow[2] = *(++im);
		pixrow[3] = *(++im);
		pixrow[4] = *(++im);
		pixrow[5] = *(++im);

		return pixrow;
	}

	float interpolatePixel(const std::array<float, 4>& pixrow, const std::array<float, 4>& vec)const {

		float f03 = pixrow[0] * vec[0] + pixrow[3] * vec[3];
		float f12 = pixrow[1] * vec[1] + pixrow[2] * vec[2];

		return (-f03 < m_clamp_thresh * f12) ? f03 + f12 : f12 / (vec[1] + vec[2]);
	}

	float interpolatePixel(const std::array<float, 6>& pixrow, const std::array<float, 6>& vec)const {
		float f05 = pixrow[0] * vec[0] + pixrow[5] * vec[5];
		float f14 = pixrow[1] * vec[1] + pixrow[4] * vec[4];
		float f23 = pixrow[2] * vec[2] + pixrow[3] * vec[3];
		return (-f14 < .3 * f23) ? f05 + f14 + f23 : f23 / (vec[2] + vec[3]);
	}

	static double R(double x) {
		double Px = (x > 0) ? x * x * x : 0;

		double xp1 = x + 1;
		xp1 = (xp1 > 0) ? xp1 * xp1 * xp1 : 0;

		double xp2 = x + 2;
		xp2 = (xp2 > 0) ? xp2 * xp2 * xp2 : 0;

		double xm1 = x - 1;
		xm1 = (xm1 > 0) ? xm1 * xm1 * xm1 : 0;

		return (xp2 - 4 * xp1 + 6 * Px - 4 * xm1) / 6;
	}

	static bool isBetween(int val, int low, int high) {
		return (low < val && val < high);
	}

	static double sinc(double val) {
		val *= M_PI;
		return (val == 0) ? 1 : sin(val) / (val);
	}

	static double L3(double val) {
		return (abs(val) < 3.0) ? sinc(val) * sinc(val * 0.333333) : 0;
	}

	static float getWeight(std::array<float, 6>& vecx, std::array<float, 6>& vecy) {
		float w = 0;
		w += vecx[0] * vecy[0];
		w += vecx[1] * vecy[0];
		w += vecx[2] * vecy[0];
		w += vecx[3] * vecy[0];
		w += vecx[4] * vecy[0];
		w += vecx[5] * vecy[0];

		w += vecx[0] * vecy[1];
		w += vecx[1] * vecy[1];
		w += vecx[2] * vecy[1];
		w += vecx[3] * vecy[1];
		w += vecx[4] * vecy[1];
		w += vecx[5] * vecy[1];

		w += vecx[0] * vecy[2];
		w += vecx[1] * vecy[2];
		w += vecx[2] * vecy[2];
		w += vecx[3] * vecy[2];
		w += vecx[4] * vecy[2];
		w += vecx[5] * vecy[2];

		w += vecx[0] * vecy[3];
		w += vecx[1] * vecy[3];
		w += vecx[2] * vecy[3];
		w += vecx[3] * vecy[3];
		w += vecx[4] * vecy[3];
		w += vecx[5] * vecy[3];

		w += vecx[0] * vecy[4];
		w += vecx[1] * vecy[4];
		w += vecx[2] * vecy[4];
		w += vecx[3] * vecy[4];
		w += vecx[4] * vecy[4];
		w += vecx[5] * vecy[4];

		w += vecx[0] * vecy[5];
		w += vecx[1] * vecy[5];
		w += vecx[2] * vecy[5];
		w += vecx[3] * vecy[5];
		w += vecx[4] * vecy[5];
		w += vecx[5] * vecy[5];

		return w;
	}

	template <typename T>
	static float nearestNeighbor(const Image<T>& img, const ImagePointD& p) {

		return img.at(p.x() + 0.5, p.y() + 0.5, p.channel());
	}

	template <typename T>
	static float Bilinear(const Image<T>& img, const ImagePointD& p) {

		int x_f = (int)floor(p.x());
		float dx = p.x() - x_f;
		int y_f = (int)floor(p.y());
		float dy = p.y() - y_f;

		if (!isBetween(x_f, 0, img.cols() - 1) || !isBetween(y_f, 0, img.rows() - 1)) {
			x_f += dx + .5;
			y_f += dy + .5;
			return img.at(x_f, y_f, p.channel());
		}

		float r1 = img(x_f, y_f, p.channel()) * (1 - dx) + img(x_f + 1, y_f, p.channel()) * dx;
		float r2 = img(x_f, y_f + 1, p.channel()) * (1 - dx) + img(x_f + 1, y_f + 1, p.channel()) * dx;

		return r1 * (1 - dy) + r2 * dy;
	}

	template <typename T>
	float bicubicSpline(const Image<T>& img, const ImagePointD& p)const {

		int x_f = (int)floor(p.x());
		double dx = p.x() - x_f;
		int y_f = (int)floor(p.y());
		double dy = p.y() - y_f;

		if (!isBetween(x_f, 0, img.cols() - 2) || !isBetween(y_f, 0, img.rows() - 2)) {
			x_f += dx + .5;
			y_f += dy + .5;
			return img.at(x_f, y_f, p.channel());
		}

		std::array<float, 4> vecx;
		std::array<float, 4> vecy;

		dx++;
		vecx[0] = float(-.5 * (dx * dx * dx) + 2.5 * (dx * dx) - 4 * dx + 2);
		dx--;
		vecx[1] = float(1.5 * (dx * dx * dx) - 2.5 * (dx * dx) + 1);
		dx = 1 - dx;
		vecx[2] = float(1.5 * (dx * dx * dx) - 2.5 * (dx * dx) + 1);
		dx++;
		vecx[3] = float(-.5 * (dx * dx * dx) + 2.5 * (dx * dx) - 4 * dx + 2);

		dy++;
		vecy[0] = float(-.5 * (dy * dy * dy) + 2.5 * (dy * dy) - 4 * dy + 2);
		dy--;
		vecy[1] = float(1.5 * (dy * dy * dy) - 2.5 * (dy * dy) + 1);
		dy = 1 - dy;
		vecy[2] = float(1.5 * (dy * dy * dy) - 2.5 * (dy * dy) + 1);
		dy++;
		vecy[3] = float(-.5 * (dy * dy * dy) + 2.5 * (dy * dy) - 4 * dy + 2);

		std::array<float, 4> resxv;

		y_f--;
		resxv[0] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[1] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[2] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[3] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);

		return interpolatePixel(resxv, vecy);
	}

	template <typename T>
	float bicubicBSpline(const Image<T>& img, const ImagePointD& p)const {

		int x_f = (int)floor(p.x());
		double dx = p.x() - x_f;
		int y_f = (int)floor(p.y());
		double dy = p.y() - y_f;

		if (!isBetween(x_f, 0, img.cols() - 2) || !isBetween(y_f, 0, img.rows() - 2)) {
			x_f += dx + .5;
			y_f += dy + .5;
			return img.at(x_f, y_f, p.channel());
		}

		double rdxm1 = R(-1 - dx);
		double rdx = R(-dx);
		double rdxp1 = R(1 - dx);
		double rdxp2 = R(2 - dx);

		double rdym1 = R(-1 - dy);
		double rdy = R(-dy);
		double rdyp1 = R(1 - dy);
		double rdyp2 = R(2 - dy);

		return img(x_f - 1, y_f - 1) * rdxm1 * rdym1 +
			img(x_f, y_f - 1) * rdx * rdym1 +
			img(x_f + 1, y_f - 1) * rdxp1 * rdym1 +
			img(x_f + 2, y_f - 1) * rdxp2 * rdym1 +

			img(x_f - 1, y_f) * rdxm1 * rdy +
			img(x_f, y_f) * rdx * rdy +
			img(x_f + 1, y_f) * rdxp1 * rdy +
			img(x_f + 2, y_f) * rdxp2 * rdy +

			img(x_f - 1, y_f + 1) * rdxm1 * rdyp1 +
			img(x_f, y_f + 1) * rdx * rdyp1 +
			img(x_f + 1, y_f + 1) * rdxp1 * rdyp1 +
			img(x_f + 2, y_f + 1) * rdxp2 * rdyp1 +

			img(x_f - 1, y_f + 2) * rdxm1 * rdyp2 +
			img(x_f, y_f + 2) * rdx * rdyp2 +
			img(x_f + 1, y_f + 2) * rdxp1 * rdyp2 +
			img(x_f + 2, y_f + 2) * rdxp2 * rdyp2;
	}

	template <typename T>
	float cubicBSpline(const Image<T>& img, const ImagePointD& p)const {

		int x_f = (int)floor(p.x());
		double dx = p.x() - x_f;
		int y_f = (int)floor(p.y());
		double dy = p.y() - y_f;

		if (!isBetween(x_f, 0, img.cols() - 2) || !isBetween(y_f, 0, img.rows() - 2)) {
			x_f += dx + .5;
			y_f += dy + .5;
			return img.at(x_f, y_f, p.channel());
		}

		std::array<float, 4> vecx;
		std::array<float, 4> vecy;

		dx++;
		vecx[0] = float(-(dx * dx * dx) + 6 * (dx * dx) - 12 * dx + 8) / 6;
		dx--;
		vecx[1] = float(3 * (dx * dx * dx) - 6 * (dx * dx) + 4) / 6;
		dx = 1 - dx;
		vecx[2] = float(3 * (dx * dx * dx) - 6 * (dx * dx) + 4) / 6;
		dx++;
		vecx[3] = float(-(dx * dx * dx) + 6 * (dx * dx) - 12 * dx + 8) / 6;

		dy++;
		vecy[0] = float(-(dy * dy * dy) + 6 * (dy * dy) - 12 * dy + 8) / 6;
		dy--;
		vecy[1] = float(3 * (dy * dy * dy) - 6 * (dy * dy) + 4) / 6;
		dy = 1 - dy;
		vecy[2] = float(3 * (dy * dy * dy) - 6 * (dy * dy) + 4) / 6;
		dy++;
		vecy[3] = float(-(dy * dy * dy) + 6 * (dy * dy) - 12 * dy + 8) / 6;

		std::array<float, 4> resxv;

		y_f--;
		resxv[0] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[1] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[2] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[3] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);

		return interpolatePixel(resxv, vecy);
	}

	template <typename T>
	float catmullRom(const Image<T>& img, const ImagePointD& p)const {

		int x_f = (int)floor(p.x());
		double dx = p.x() - x_f;
		int y_f = (int)floor(p.y());
		double dy = p.y() - y_f;

		if (!isBetween(x_f, 0, img.cols() - 2) || !isBetween(y_f, 0, img.rows() - 2)) {
			x_f += dx + .5;
			y_f += dy + .5;
			return img.at(x_f, y_f, p.channel());
		}

		std::array<float, 4> vecx;
		std::array<float, 4> vecy;

		dx++;
		vecx[0] = float(-3 * (dx * dx * dx) + 15 * (dx * dx) - 24 * dx + 12) / 6;
		dx--;
		vecx[1] = float(9 * (dx * dx * dx) - 15 * (dx * dx) + 6) / 6;
		dx = 1 - dx;
		vecx[2] = float(9 * (dx * dx * dx) - 15 * (dx * dx) + 6) / 6;
		dx++;
		vecx[3] = float(-3 * (dx * dx * dx) + 15 * (dx * dx) - 24 * dx + 12) / 6;

		dy++;
		vecy[0] = float(-3 * (dy * dy * dy) + 15 * (dy * dy) - 24 * dy + 12) / 6;
		dy--;
		vecy[1] = float(9 * (dy * dy * dy) - 15 * (dy * dy) + 6) / 6;
		dy = 1 - dy;
		vecy[2] = float(9 * (dy * dy * dy) - 15 * (dy * dy) + 6) / 6;
		dy++;
		vecy[3] = float(-3 * (dy * dy * dy) + 15 * (dy * dy) - 24 * dy + 12) / 6;

		std::array<float, 4> resxv;

		y_f--;
		resxv[0] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[1] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[2] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[3] = interpolatePixel(getKernelRow(img, x_f, y_f, p.channel()), vecx);

		return interpolatePixel(resxv, vecy);
	}

	template <typename T>
	float Lanczos3(const Image<T>& img, const ImagePointD& p)const {

		int x_f = (int)floor(p.x());
		double dx = p.x() - x_f;
		int y_f = (int)floor(p.y());
		double dy = p.y() - y_f;

		if (!isBetween(x_f, 1, img.cols() - 3) || !isBetween(y_f, 1, img.rows() - 3)) {
			x_f += dx + .5;
			y_f += dy + .5;
			return img.at(x_f, y_f, p.channel());
		}

		std::array<float, 6> vecx;
		std::array<float, 6> vecy;

		dx += 2;
		vecx[0] = L3(dx);
		dx--;
		vecx[1] = L3(dx);
		dx--;
		vecx[2] = L3(dx);
		dx = 1 - dx;
		vecx[3] = L3(dx);
		dx++;
		vecx[4] = L3(dx);
		dx++;
		vecx[5] = L3(dx);


		dy += 2;
		vecy[0] = L3(dy);
		dy--;
		vecy[1] = L3(dy);
		dy--;
		vecy[2] = L3(dy);
		dy = 1 - dy;
		vecy[3] = L3(dy);
		dy++;
		vecy[4] = L3(dy);
		dy++;
		vecy[5] = L3(dy);

		std::array<float, 6> resxv;

		y_f -= 2;
		resxv[0] = interpolatePixel(getKernelRow6(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[1] = interpolatePixel(getKernelRow6(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[2] = interpolatePixel(getKernelRow6(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[3] = interpolatePixel(getKernelRow6(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[4] = interpolatePixel(getKernelRow6(img, x_f, y_f, p.channel()), vecx);
		y_f++;
		resxv[5] = interpolatePixel(getKernelRow6(img, x_f, y_f, p.channel()), vecx);
		y_f++;

		return interpolatePixel(resxv, vecy) / getWeight(vecx, vecy);
	}

public:
	static bool isClampedType(Interpolator::Type type) {
		using IT = Interpolator::Type;
		switch (type) {
		case IT::bicubic_spline:
			return true;
		case IT::lanczos3:
			return true;
		default:
			return false;
		}
	}

	Interpolator::Type interpolate()const { return m_type; }

	void setInterpolate(Interpolator::Type type) { m_type = type; }

	float clampTheshod()const { return m_clamp_thresh; }

	void setClampThreshold(float thresh) { m_clamp_thresh = thresh; }

	template <typename T>
	T interpolatePixel(const Image<T>& img, const ImagePointD& p)const {
		using enum Type;
		
		float min = Pixel<T>::min();
		float max = Pixel<T>::max();

		switch (m_type) {
		case nearest_neighbor:
			return nearestNeighbor(img, p);

		case bilinear:
			return Bilinear(img, p);

		case bicubic_spline:
			return math::clip(bicubicSpline(img, p), min, max);

		case bicubic_b_spline:
			return math::clip(bicubicBSpline(img, p), min, max);

		case cubic_b_spline:
			return math::clip(cubicBSpline(img, p), min, max);

		case catmull_rom:
			return math::clip(catmullRom(img, p), min, max);

		case lanczos3:
			return math::clip(Lanczos3(img, p), min, max);

		default:
			return math::clip(bicubicSpline(img, p), min, max);
		}
	}
};
