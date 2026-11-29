#include "pch.h"
#include "CurvesTransformation.h"
#include "FastStack.h"


Curve::Curve(const PointF& a, const PointF& b) {
	m_points = { a, b };
	computeCoeffecients();
}

void Curve::setInterpolation(Type type) { m_type = type; computeCoeffecients(); }

void Curve::setDataPoints(const std::vector<PointF>& pts) {

	if (m_points.size() != pts.size())
		m_points.resize(pts.size());
	memcpy(&m_points[0], &pts[0], m_points.size() * sizeof(QPointF));
	computeCoeffecients();
}

bool Curve::isIdentity()const {
	return (m_points.size() == 2 && m_points[0].x() == 0.0f && m_points[0].y() == 0.0f && m_points[1].x() == 1.0f && m_points[1].y() == 1.0f);
}

bool Curve::validPoints()const {

	for (int el = 0; el < m_points.size() - 1; ++el)
		if (m_points[el].x() == m_points[el + 1].x())
			return false;

	return true;
}

void Curve::computeCoeffecients() {
	using enum Type;

	switch (m_type) {
	case akima_spline:
		if (m_points.size() > 4)
			return akimaSplineCurve();

	case cubic_spline:
		return cubicSplineCurve();

	case linear:
		return linearCurve();

	}
}

void Curve::cubicSplineCurve() {

	std::sort(m_points.begin(), m_points.end(), comapare);

	if (!validPoints())
		return;

	int dim = 4 * (m_points.size() - 1);

	Matrix x(dim, dim);
	Matrix constants(dim);
	Matrix y(dim);

	int start = 0;
	for (int row = start, offset = 0, el = 0; row < 2 * m_points.size() - 2; ++row) {

		x(row, 3 + offset) = 1;
		x(row, 2 + offset) = m_points[el].x();
		x(row, 1 + offset) = m_points[el].x() * m_points[el].x();
		x(row, offset) = m_points[el].x() * x(row, 1 + offset);

		y[row] = m_points[el].y();

		if (row % 2 != 0 && row != start)
			offset += 4;
		if (row % 2 == 0)
			el++;
	}

	start += (2 * m_points.size() - 2);
	for (int row = start, offset = 0, el = 1; row < start + (m_points.size() - 2); ++row, offset += 4, ++el) {

		x(row, offset) = 3 * (m_points[el].x() * m_points[el].x());
		x(row, 1 + offset) = 2 * m_points[el].x();
		x(row, 2 + offset) = 1;
		x(row, 4 + offset) = -x(row, offset);
		x(row, 5 + offset) = -x(row, 1 + offset);
		x(row, 6 + offset) = -1;

		y[row] = 0;
	}

	start += (m_points.size() - 2);
	for (int row = start, offset = 0, el = 1; row < start + (m_points.size() - 2); ++row, offset += 4, ++el) {
		x(row, offset) = 6 * m_points[el].x();
		x(row, 1 + offset) = 2;
		x(row, 4 + offset) = -x(row, offset);
		x(row, 5 + offset) = -2;

		y[row] = 0;
	}

	start += (m_points.size() - 2);
	x(start, 1) = 2;
	start++;
	x(start, dim - 4) = 6 * m_points[m_points.size() - 1].x();
	x(start, dim - 3) = 2;


	constants = Matrix::leastSquares(x, y);

	m_splc.resize(m_points.size() - 1);


	for (int el = 0, offset = 0; el < m_splc.size(); ++el, offset += 4)
		m_splc[el] = { constants[offset],constants[1 + offset],constants[2 + offset],constants[3 + offset] };
}

void Curve::akimaSplineCurve() {

	std::sort(m_points.begin(), m_points.end(), comapare);

	if (!validPoints())
		return;

	int spline_count = m_points.size() - 1;

	MyVector<double, 2> m_vec(spline_count + 4);
	for (int el = 0; el < spline_count; ++el)
		m_vec[el] = (m_points[el + 1].y() - m_points[el].y()) / (m_points[el + 1].x() - m_points[el].x());

	std::vector<double> s_vec(m_points.size());

	m_vec[-2] = 3 * m_vec[0] - 2 * m_vec[1];
	m_vec[-1] = 2 * m_vec[0] - m_vec[1];
	m_vec[spline_count] = 2 * m_vec[spline_count - 1] - m_vec[spline_count - 2];
	m_vec[spline_count + 1] = 3 * m_vec[spline_count - 1] - 2 * m_vec[spline_count - 2];


	for (int el = 0; el <= spline_count; ++el) {

		double a = abs(m_vec[el + 1] - m_vec[el]);
		double b = abs(m_vec[el - 1] - m_vec[el - 2]);

		s_vec[el] = (a + b != 0) ? ((a * m_vec[el - 1]) + (b * m_vec[el])) / (a + b) : 0.5 * (m_vec[el - 1] + m_vec[el]);
	}

	m_splc.resize(spline_count);

	for (int el = 0; el < spline_count; ++el) {

		m_splc[el][3] = m_points[el].y();
		m_splc[el][2] = s_vec[el];
		double dx = m_points[el + 1].x() - m_points[el].x();
		m_splc[el][1] = (3 * m_vec[el] - 2 * s_vec[el] - s_vec[el + 1]) / dx;
		m_splc[el][0] = (s_vec[el] + s_vec[el + 1] - 2 * m_vec[el]) / (dx * dx);
	}
}

void Curve::linearCurve() {

	std::sort(m_points.begin(), m_points.end(), comapare);

	if (!validPoints())
		return;

	m_splc.resize(m_points.size() - 1);

	for (int i = 0; i < m_points.size() - 1; ++i)
		m_splc[i][0] = (m_points[i + 1].y() - m_points[i].y()) / (m_points[i + 1].x() - m_points[i].x());
}

double Curve::interpolate(double pixel)const {

	if (isIdentity())
		return pixel;

	switch (m_type) {
	case Type::akima_spline:
		if (m_points.size() > 4)
			return akimaInterpolator(pixel);

	case Type::cubic_spline:
		return cubicInterpolator(pixel);

	case Type::linear:
		return linearInterpolator(pixel);

	default:
		return cubicInterpolator(pixel);
	}
}

double Curve::akimaInterpolator(double pixel)const {

	if (m_points.size() < 2) return pixel;

	for (int el = 0; el < m_points.size() - 1; ++el) {
		if (m_points[el].x() <= pixel && pixel < m_points[el + 1].x()) {
			pixel -= m_points[el].x();
			return (m_splc[el][0] * pixel * pixel * pixel + m_splc[el][1] * pixel * pixel + m_splc[el][2] * pixel + m_splc[el][3]);
		}
	}

	return pixel;
}

double Curve::cubicInterpolator(double pixel)const {

	if (m_points.size() < 2) return pixel;

	for (int el = 0; el < m_points.size() - 1; ++el)
		if (m_points[el].x() <= pixel && pixel < m_points[el + 1].x())
			return (m_splc[el][0] * pixel * pixel * pixel + m_splc[el][1] * pixel * pixel + m_splc[el][2] * pixel + m_splc[el][3]);

	return pixel;
}

double Curve::linearInterpolator(double pixel)const {

	if (m_points.size() < 2) return pixel;

	for (int el = 0; el < m_points.size() - 1; ++el)
		if (m_points[el].x() <= pixel && pixel < m_points[el + 1].x())
			return (m_splc[el][0] * (pixel - m_points[el].x()) + m_points[el].y());

	return pixel;
}


void CurveTransform::setInterpolation(ColorComponent comp, Curve::Type type) {
	curve(comp).setInterpolation(type);
}

void CurveTransform::setDataPoints(ColorComponent comp, const std::vector<PointF>& points) {
	curve(comp).setDataPoints(points);
}

template<typename T>
void CurveTransform::apply(Image<T>& img)const {

	using CC = ColorComponent;
	using CCR = const Curve&;

	auto applyChannel = [&, this](const Curve& curve, int ch) {
		for (auto& p : img.channel(ch))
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

