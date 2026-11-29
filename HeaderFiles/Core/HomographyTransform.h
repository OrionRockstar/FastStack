#pragma once
#include "Matrix.h"
#include "Image.h"
#include "Interpolator.h"

class HomographyTransform {

	Interpolator m_interpolator;

public:
	Interpolator& interpolator() { return m_interpolator; }

	template<typename T>
	void apply(Image<T>& src, const HomographyMatrix& h)const;
};