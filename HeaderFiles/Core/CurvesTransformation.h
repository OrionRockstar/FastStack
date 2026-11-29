#pragma once
#include "Image.h"
#include "Maths.h"
#include "RGBColorSpace.h"



class Curve {
public:
	enum class Type : uint8_t {
		akima_spline,
		cubic_spline,
		linear
	};

private:
	template<typename T, int Offset>
	struct MyVector {
		std::unique_ptr<T[]> data;
		int m_offset = Offset;
		int m_size = 0;

		MyVector(int size) : m_size(size) {
			data = std::make_unique<T[]>(size);
		}
		MyVector() = default;
		~MyVector() {};

		T& operator[](int index) {
			return data[index + m_offset];
		}

		int size()const { return m_size; }
	};

	typedef std::vector < std::array<double, 4>> SplineCoefs;

	std::vector<PointF> m_points = { PointF(0,0), PointF(1, 1) };
	SplineCoefs m_splc;
	Type m_type = Type::akima_spline;

	static bool comapare(const PointF& a, const PointF& b) { return (a.x() < b.x()); }

public:
	Curve() = default;

	Curve(const PointF& a, const PointF& b);

	void setInterpolation(Type type);

	void setDataPoints(const std::vector<PointF>& pts);

	bool isIdentity()const;

private:
	bool validPoints()const;

	void computeCoeffecients();

	void cubicSplineCurve();

	void akimaSplineCurve();

	void linearCurve();

public:

	double interpolate(double pixel)const;

private:
	double akimaInterpolator(double pixel)const;

	double cubicInterpolator(double pixel)const;

	double linearInterpolator(double pixel)const;
};




class CurveTransform {
private:
	std::array<Curve, 10> m_curves;

public:
	CurveTransform() = default;

	~CurveTransform() {};

	void setInterpolation(ColorComponent comp, Curve::Type type);

	void setDataPoints(ColorComponent comp, const std::vector<PointF>& points);

	Curve& curve(ColorComponent comp) { return m_curves[int(comp)]; }

	const Curve& curve(ColorComponent comp)const { return m_curves[int(comp)]; }

	template<typename T>
	void apply(Image<T>& img)const;
};

