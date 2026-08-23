#pragma once
#include "Image.h"
#include "ImageStacking.h"
#include "ProcessDialog.h"

class ImageCalibrator {

	std::filesystem::path m_dark_path;
	std::filesystem::path m_flat_path;

	Image32 m_master_dark;
	Image32 m_master_flat;

	std::array<float, 3> m_flat_mean = { 0.0,0.0,0.0 };

	void loadMasterDark();

	void loadMasterFlat();
public:
	ImageCalibrator() = default;

	ImageCalibrator(const ImageCalibrator& other) {

		m_dark_path = other.m_dark_path;
		m_flat_path = other.m_flat_path;
	}

	ImageCalibrator& operator=(const ImageCalibrator& other) {
		this->m_dark_path = other.m_dark_path;
		this->m_flat_path = other.m_flat_path;
		return *this;
	}

	void clearPaths() {
		m_dark_path = "";
		m_flat_path = "";
	}

	void setMasterDarkPath(const std::filesystem::path& dark_path) { m_dark_path = dark_path; }

	void setMasterFlatPath(const std::filesystem::path& flat_path) { m_flat_path = flat_path; }

	void calibrateImage(Image32& src);
};
