#pragma once
#include "Image.h"
#include "ImageStacking.h"
#include "ProcessDialog.h"

class ImageCalibrator {

	Image32 m_master_dark;
	Image32 m_master_flat;

	std::array<float, 3> m_flat_mean = { 0.0,0.0,0.0 };

	void loadMasterDark(const Path& path);

	void loadMasterFlat(const Path& path);
public:
	ImageCalibrator(const Path& dark_path, const Path& flat_path);

	template<typename T>
	void calibrateImage(Image<T>& img);
};
