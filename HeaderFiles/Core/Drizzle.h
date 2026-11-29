#pragma once
#include "Image.h"
#include "Interpolator.h"
#include "Maths.h"
#include "ImageIntegrationProcess.h"

class Drizzle {

	float m_drop = 0.9;
	uint8_t m_scale_factor = 2;

	float m_offset = (1 - m_drop) / 2;
	float m_scaled_drop = m_scale_factor * m_drop;
	float m_scaled_drop_area = m_scaled_drop * m_scaled_drop;
	float s2 = m_drop * m_drop;

	//float m_out_weight = 1.0f;
	bool m_initial = false;

public:
	Drizzle() = default;

	float dropSize()const { return m_drop; }
	
	void setDropSize(float drop) { 
		m_drop = drop; 
	    m_offset = (1 - m_drop) / 2;
		m_scaled_drop = m_scale_factor * m_drop;
		m_scaled_drop_area = scaledDrop() * scaledDrop();
		s2 = m_drop * m_drop;
	}

	uint8_t scaleFactor()const { return m_scale_factor; }

	void setScaleFactor(uint8_t scale_factor) {
		m_scale_factor = scale_factor; 
		m_offset = m_scale_factor * (1 - m_drop) / 2;
		m_scaled_drop = m_scale_factor * m_drop;
		m_scaled_drop_area = scaledDrop() * scaledDrop();
	}

	//void setOutputWeight(float weight) { m_out_weight = weight; }
	void setIsInitialFrame(bool v) { m_initial = v; }

private:
	float scaledDrop()const { return m_scaled_drop; }

	float scaledDropArea()const { return m_scaled_drop_area; }

	float addPixel(float inp, float pix_weight, float out, float area)const;

	void drizzlePixel(float source_pix, const PointF& dst_pt, int channel, Image32& output, float _pix_weight = 1.0f)const;

public:
	void drizzleFrame(const Image32& src, const Matrix& homography, Image32& output);

	void drizzleFrame(const Image32& src, const Image8& weight_map, const Matrix& homography, Image32& output);
};






class DrizzleIntegrationProcesss {

	std::unique_ptr<ProcessSignals> m_ps = std::make_unique<ProcessSignals>();

	Drizzle m_drizzle;
	bool m_include_rejection = true;

	SFVector getStackingFiles(const PathVector& alignment);

public:
	DrizzleIntegrationProcesss() = default;

	Drizzle& drizzle() { return m_drizzle; }

	bool rejectionMapsIncluded()const { return m_include_rejection; }

	void includeRejectionMaps(bool include) { m_include_rejection = include; }

	ProcessSignals* processSignals()const { return m_ps.get(); }

	Status drizzleImages(const ImageFiles& files, Image32& output);

	void reset() {

		m_drizzle = Drizzle();
		m_include_rejection = true;
	}
};