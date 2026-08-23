#pragma once
class MaskedStretch {

public:
	enum class ColorMask {
		HSI,
		HSV,
		CIELab
	};

private:
	float m_target_background = 0.125f;
	int m_iterations = 100;
	ColorMask m_color_mask = ColorMask::HSI;

	float m_low_clip = 0.0f;
	float m_high_clip = 0.05f;

	template<typename T>
	float computeInitalBackground(Image<T>& img)const;

public:
	float targetBackground()const { return m_target_background; }

	void setTargetbackGround(float tgt_bkgd) { m_target_background = tgt_bkgd; }

	int iterations()const { return m_iterations; }

	void setIterations(int iter) { m_iterations = iter; }

	ColorMask colorMask()const { return m_color_mask; }

	void setColorMask(ColorMask mask) { m_color_mask = mask; }

	float lowClipValue()const { return m_low_clip; }

	void setLowClipValue(float value) { m_low_clip = value; }

	float highClipValue()const { return m_high_clip; }

	void setHighClipValue(float value) { m_high_clip = value; }

	template<typename T>
	void apply(Image<T>& img)const;
};

