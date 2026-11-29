#pragma once
#include "Image.h"
#include "RGBColorSpace.h"
#include "Histogram.h"



class MTFCurve {

	float m_shadow = 0;
	float m_midtone = 0.5;
	float m_highlights = 1.0;

	float m_m1 = m_midtone - 1;
	float m_m2 = 2 * m_midtone - 1;
	float m_dv = 1.0 / (m_highlights - m_shadow);

	//std::vector<uint16_t> m_lut;
	//typedef std::vector<uint16_t> LookupTable;

public:
	MTFCurve(float shadow, float midtone, float highlight) : m_shadow(shadow), m_midtone(midtone), m_highlights(highlight) {
		m_m1 = m_midtone - 1;
		m_m2 = 2 * m_midtone - 1;
		m_dv = 1.0 / (m_highlights - m_shadow);
	}

	MTFCurve() = default;

	bool isIdentity()const { return (m_shadow == 0.0f && m_midtone == 0.5f && m_highlights == 1.0f); }

	float shadow() const { return m_shadow; }

	void setShadow(float shadow) {
		m_shadow = shadow;
		m_dv = 1.0 / (m_highlights - m_shadow);
	}

	float midtone() const { return m_midtone; }

	void setMidtone(float midtone) {
		m_midtone = midtone;
		m_m1 = m_midtone - 1;
		m_m2 = 2 * m_midtone - 1;
	}

	float highlight() const { return m_highlights; }

	void setHighlight(float hightlight) {
		m_highlights = hightlight;
		m_dv = 1.0 / (m_highlights - m_shadow);
	}

	static float MTF(float pixel, float midtone);

	float transformPixel(float pixel)const;

private:
	float MTF(float pixel)const;

	std::vector<uint16_t> generate16Bit_LUT()const;

	std::vector<uint16_t> generate8Bit_LUT()const;

public:
	template <typename T>
	void apply(Image<T>& img, int channel)const;

	template <typename T>
	void apply(Image<T>& img)const;
};



class HistogramTransformation {

	std::array<MTFCurve, 4> m_hist_curves;

	MTFCurve& operator[](Component comp) {
		return m_hist_curves[int(comp)];
	}

	const MTFCurve& operator[](Component comp) const {
		return m_hist_curves[int(comp)];
	}

public:
	HistogramTransformation() = default;

	static float MTF(float pixel, float midtone);

	float shadow(Component component)const {
		return (*this)[component].shadow();
	}

	void setShadow(Component component, float shadow) {
		(*this)[component].setShadow(shadow);
	}

	float midtone(Component component)const {
		return (*this)[component].midtone();
	}

	void setMidtone(Component component, float midtone) {
		(*this)[component].setMidtone(midtone);
	}

	float highlight(Component component)const {
		return (*this)[component].highlight();
	}

	void setHighlight(Component component, float highlight) {
		(*this)[component].setHighlight(highlight);
	}

	float transformPixel(Component component, float pixel)const;

	Histogram transformHistogram(Component component, const Histogram& histogram)const;

	template<typename T>
	void apply(Image<T>& img)const;
};



class ScreenTransferFunction {

	MTFCurve m_mtf;
public:
	template<typename T>
	void computeSTF(const Image<T>& img);

	float transformPixel(float pixel)const;
};