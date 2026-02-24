#pragma once
#include "Image.h"
#include "CurveInterpolation.h"
#include "Maths.h"
#include "RGBColorSpace.h"




class CurveTransform {
private:
	std::array<Curve, 10> m_curves;

public:
	CurveTransform() = default;

	~CurveTransform() {};

	void setInterpolation(ColorComponent comp, Curve::Type type);

	void setDataPoints(ColorComponent comp, std::vector<QPointF> points);

	Curve& curve(ColorComponent comp) { return m_curves[int(comp)]; }

	const Curve& curve(ColorComponent comp)const { return m_curves[int(comp)]; }

	template<typename T>
	void apply(Image<T>& img)const;
};

