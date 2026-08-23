#pragma once
#include "Image.h"
#include "Interpolator.h"
#include "Maths.h"
#include "ImageCalibration.h"
#include "ImageIntegrationProcess.h"

class Drizzle {

	float m_drop = 0.9;
	uint8_t m_scale_factor = 2;

	float m_offset = (1 - m_drop) / 2;
	float m_new_drop = m_scale_factor * m_drop;
	float m_new_drop_area = m_new_drop * m_new_drop;
	float s2 = m_drop * m_drop;

	//float m_out_weight = 1.0f;
	bool m_initial = false;

public:
	Drizzle() = default;

	float dropSize()const { return m_drop; }
	
	void setDropSize(float drop) { 
		m_drop = drop; 
	    m_offset = (1 - m_drop) / 2;
		m_new_drop = m_scale_factor * m_drop;
		m_new_drop_area = m_new_drop * m_new_drop;
		s2 = m_drop * m_drop;
	}

	uint8_t scaleFactor()const { return m_scale_factor; }

	void setScaleFactor(uint8_t scale_factor) {
		m_scale_factor = scale_factor; 
		m_offset = m_scale_factor * (1 - m_drop) / 2;
		m_new_drop = m_scale_factor * m_drop;
		m_new_drop_area = m_new_drop * m_new_drop;
	}

	//void setOutputWeight(float weight) { m_out_weight = weight; }
	void setIsInitialFrame(bool v) { m_initial = v; }

private:
	float addPixel(float inp, float pix_weight, float out, float area);

	void drizzlePixel(float source_pix, const ImagePointD& dst_pt, Image32& output, float _pix_weight = 1.0f);

public:
	void drizzleFrame(const Image32& src, const Matrix& homography, Image32& output);

	void drizzleFrame(const Image32& src, const Image8& weight_map, const Matrix& homography, Image32& output);
};






class DrizzleIntegrationProcesss {

	std::unique_ptr<ProcessSignals> m_ps = std::make_unique<ProcessSignals>();

	Drizzle m_drizzle;
	ImageCalibrator m_calibrator;

	std::vector<ImageStackingFiles> m_paths;

	std::filesystem::path m_dark_path;
	std::filesystem::path m_flat_path;

	bool m_include_rejection = true;

public:
	DrizzleIntegrationProcesss() = default;

	Drizzle& drizzle() { return m_drizzle; }

	bool rejectionMapsIncluded()const { return m_include_rejection; }

	void includeRejectionMaps(bool include) { m_include_rejection = include; }

	ProcessSignals* processSignals()const { return m_ps.get(); }

	void setPaths(const PathVector& alignment_paths, const std::filesystem::path& dark, const std::filesystem::path& flat);

	Status drizzleImages(Image32& output);
};