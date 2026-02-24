#pragma once
#include "GaussianFilter.h"


class Sharpen {

	GaussianFilter m_gf = GaussianFilter(3.0);
	float m_threshold = 0.00f;
	float m_amount = 0.5;

public:
	float sigma()const { return m_gf.sigma(); }

	void setSigma(float sigma) { m_gf.setSigma(sigma); }

	float threshold()const { return m_threshold; }

	void setThreshold(float threshold) { m_threshold = threshold; }

	float amount()const { return m_amount; }

	void setAmount(float amount) { m_amount = amount; }

	template <typename T>
	void apply(Image<T>& img)const;

private:
	template <typename T>
	void applyRGB(Image<T>& img)const;

	template <typename T>
	void applyMono(Image<T>& img)const;
};

