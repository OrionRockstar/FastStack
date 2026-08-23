#pragma once
#include "Image.h"


class AdaptiveStretch {
public:
	class CDFCurve {
	public:
		std::vector<float> m_curve;
		float m_min = 0.0;
		float m_max = 1.0;

	public:
		CDFCurve() = default;

		CDFCurve(size_t size) : m_curve(size) {}

		size_t size()const { return m_curve.size(); }

		void resize(size_t new_size) { m_curve.resize(new_size); }

		bool empty()const { return m_curve.empty(); }

		float& operator[](int el) { return m_curve[el]; }

		const float& operator[](int el)const { return m_curve[el]; }

		float min()const { return m_min; }

		void setMin(float min) { m_min = min; }

		float max()const { return m_max; }

		void setMax(float max) { m_max = max; }
	};

private:
	float m_noise_thresh = 0.001;

	bool m_contrast_protection = false;
	float m_contrast_threshold = 0.0001;

	int m_data_points = 1'000'000;

	bool m_include_roi = false;
	Rect m_roi;

	//get rid of data member
	//CDFCurve m_cdf_curve;

public:
	AdaptiveStretch() = default;

	float noiseThreshold()const { return m_noise_thresh; }

	void setNoiseThreshold(float noise_thresh) { m_noise_thresh = noise_thresh; }

	void setContrastProtection(bool contrast_protection) { m_contrast_protection = contrast_protection; }

	float contrastTreshold()const { return m_contrast_threshold; }

	void setContrastThreshold(float contrast) { m_contrast_threshold = contrast; }

	int pointCount()const { return m_data_points; }

	void setDataPoints(int num) { m_data_points = num; }

	//CDFCurve& cdfcurve() { return m_cdf_curve; }

	template<typename T>
	CDFCurve computeCDF(const Image<T>& img)const;

	template <typename T>
	void apply(Image<T>&img)const;

	template <typename T>
	void applyWith(Image<T>& img, CDFCurve& cdf)const;
};
