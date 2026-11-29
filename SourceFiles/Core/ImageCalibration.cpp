#include "pch.h"
#include "ImageCalibration.h"
#include "FITS.h"
#include "TIFF.h"
#include "FastStack.h"
//#include "ImageStackingDialog.h"

ImageCalibrator::ImageCalibrator(const Path& dark_path, const Path& flat_path) {

	loadMasterDark(dark_path);
	loadMasterFlat(flat_path);
}

void ImageCalibrator::loadMasterDark(const Path& path) {

	if (m_master_dark.exists() || !std::filesystem::exists(path))
		return;

	if (FITS::isFITS(path)) {
		FITS fits;
		fits.open(path);
		fits.readAny(m_master_dark);
	}

	else if (TIFF::isTIFF(path)) {
		TIFF tiff;
		tiff.open(path);
		tiff.readAny(m_master_dark);
	}

	else
		return;
}

void ImageCalibrator::loadMasterFlat(const Path& path) {

	if (m_master_flat.exists() || !std::filesystem::exists(path))
		return;

	if (FITS::isFITS(path)) {
		FITS fits;
		fits.open(path);
		fits.readAny(m_master_flat);
	}

	else if (TIFF::isTIFF(path)) {
		TIFF tiff;
		tiff.open(path);
		tiff.readAny(m_master_flat);
	}

	else
		return;

	for (int ch = 0; ch < m_master_flat.channels(); ++ch)
		m_flat_mean[ch] = m_master_flat.computeMean(ch);
}

template<typename T>
void ImageCalibrator::calibrateImage(Image<T>& img) {

	bool dark = false, flat = false;

	if (m_master_dark.exists() && img.isSameShape(m_master_dark))
		dark = true;

	if (m_master_flat.exists() && img.isSameShape(m_master_flat))
		flat = true;

	float step = 1.0f / Pixel<uint16_t>::max();

	if (dark && flat) {
		for (int ch = 0; ch < img.channels(); ++ch) {
			float mean = m_flat_mean[ch];
//#pragma omp parallel for num_threads(2)
			for (int y = 0; y < img.rows(); ++y) {
				for (int x = 0; x < img.cols(); ++x) {
					float f = m_master_flat(x, y, ch);
					f = (f >= step) ? mean / f : 1;
					img(x, y, ch) = Pixel<T>::toType(math::clipf((img.pixel<float>(x, y, ch) - m_master_dark(x, y, ch)) * f));
				}
			}
		}
	}

	else if (dark && !flat) {
		for (int i = 0; i < img.totalPxCount(); ++i)
			img[i] = Pixel<T>::toType(math::clipf(Pixel<float>::toType(img[i]) - m_master_dark[i]));
	}

	else if (!dark && flat) {
		for (int ch = 0; ch < img.channels(); ++ch) {
			float mean = m_flat_mean[ch];
			for (int y = 0; y < img.rows(); ++y) {
				for (int x = 0; x < img.cols(); ++x) {
					float f = m_master_flat(x, y, ch);
					f = (f >= step) ? mean / f : 1;
					img(x, y, ch) = Pixel<T>::toType(math::clipf(img.pixel<float>(x, y, ch) * f));
				}
			}
		}
	}
}
template void ImageCalibrator::calibrateImage(Image8&);
template void ImageCalibrator::calibrateImage(Image16&);
template void ImageCalibrator::calibrateImage(Image32&);