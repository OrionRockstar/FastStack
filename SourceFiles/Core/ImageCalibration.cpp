#include "pch.h"
#include "ImageCalibration.h"
#include "FITS.h"
#include "TIFF.h"
#include "FastStack.h"
//#include "ImageStackingDialog.h"

void ImageCalibrator::loadMasterDark() {

	if (m_master_dark.exists() || !std::filesystem::exists(m_dark_path))
		return;

	if (FITS::isFITS(m_dark_path)) {
		FITS fits;
		fits.open(m_dark_path);
		fits.readAny(m_master_dark);
	}

	else if (TIFF::isTIFF(m_dark_path)) {
		TIFF tiff;
		tiff.open(m_dark_path);
		tiff.readAny(m_master_dark);
	}

	else
		return;
}

void ImageCalibrator::loadMasterFlat() {

	if (m_master_flat.exists() || !std::filesystem::exists(m_flat_path))
		return;

	if (FITS::isFITS(m_flat_path)) {
		FITS fits;
		fits.open(m_flat_path);
		fits.readAny(m_master_flat);
	}

	else if (TIFF::isTIFF(m_flat_path)) {
		TIFF tiff;
		tiff.open(m_flat_path);
		tiff.readAny(m_master_flat);
	}

	else
		return;

	for (int ch = 0; ch < m_master_flat.channels(); ++ch)
		m_flat_mean[ch] = m_master_flat.computeMean(ch);
}

void ImageCalibrator::calibrateImage(Image32& src) {

	loadMasterDark();
	loadMasterFlat();

	bool dark = false, flat = false;

	if (m_master_dark.exists() && src.isSameShape(m_master_dark))
		dark = true;

	if (m_master_flat.exists() && src.isSameShape(m_master_flat))
		flat = true;

	float step = 1.0f / Pixel<uint16_t>::max();

	if (dark && flat) {
		for (int ch = 0; ch < src.channels(); ++ch) {
			float mean = m_flat_mean[ch];
			for (int y = 0; y < src.rows(); ++y)
				for (int x = 0; x < src.cols(); ++x)
					src(x, y, ch) = (m_master_flat(x, y, ch) >= step) ? math::clip((src(x, y, ch) - m_master_dark(x, y, ch) * mean) / m_master_flat(x, y, ch)) : 0.0f;
		}
	}

	else if (dark && !flat) {
		for (int i = 0; i < src.totalPxCount(); ++i)
			src[i] = math::clip(src[i] - m_master_dark[i]);
	}

	else if (dark && !flat) {
		for (int ch = 0; ch < src.channels(); ++ch) {
			float mean = m_flat_mean[ch];
			for (int y = 0; y < src.rows(); ++y)
				for (int x = 0; x < src.cols(); ++x)
					src(x, y, ch) = (m_master_flat(x, y, ch) >= step) ? math::clip((src(x, y, ch) * mean) / m_master_flat(x, y, ch)) : 0.0f;
		}
	}
}
