#include "pch.h"
#include "Drizzle.h"
#include "ImageGeometry.h"
#include "ImageFile.h"
#include "FITS.h"
#include "ImageIntegrationProcess.h"
#include "Bitmap.h"
#include "BitImage.h"

float Drizzle::addPixel(float inp, float pix_weight, float out, float area) {

	if (out == 0.0f)
		return inp * pix_weight * s2;

	float dw = area * pix_weight + 1;

	return (dw != 0.0f) ? ((inp * area * pix_weight * s2) + (out * 1)) / dw : out;
}

void Drizzle::drizzlePixel(float source_pix, const ImagePointD& dst_pt, Image32& output, float pix_weight) {

	double sx = dst_pt.x() * m_scale_factor;
	double sy = dst_pt.y() * m_scale_factor;

	int x_f = (int)floor(sx);
	int y_f = (int)floor(sy);

	if (x_f < 0 || output.cols() - m_scale_factor <= x_f || y_f < 0 || output.rows() - m_scale_factor <= y_f) return;

	float vx = (1 - (sx - x_f));
	float vy = (1 - (sy - y_f));

	int limity = (1 - vy) + m_new_drop;
	if (vy > m_new_drop) {
		limity = 0;
		vy = m_new_drop;
	}

	int limitx = (1 - vx) + m_new_drop;
	if (vx > m_new_drop) {
		limitx = 0;
		vx = m_new_drop;
	}

	float lx, ly;

	for (int j = 0, el = 0; j <= limity; ++j) {
		if (j == 0)
			ly = vy;
		else if (j == limity)
			ly = (m_new_drop - vy - (j - 1));
		else ly = 1;

		for (int i = 0; i <= limitx; ++i) {
			if (i == 0)
				lx = vx;
			else if (i == limitx)
				lx = (m_new_drop - vx - (i - 1));
			else lx = 1;

			output(x_f + i, y_f + j, dst_pt.channel()) = addPixel(source_pix, pix_weight, output(x_f + i, y_f + j, dst_pt.channel()), lx * ly / m_new_drop_area);
		}
	}
}

void Drizzle::drizzleFrame(const Image32& input, const Matrix& homography, Image32& output) {

	Matrix drizzle_homography = homography.inverse();

	for (uint32_t ch = 0; ch < input.channels(); ++ch) {
#pragma omp parallel for
		for (int y = 0; y < input.rows(); ++y) {

			double yx = y * drizzle_homography(0, 1);
			double yy = y * drizzle_homography(1, 1);
			double yz = y * drizzle_homography(2, 1);

			for (int x = 0; x < input.cols(); ++x) {

				double x_s = x * drizzle_homography(0, 0) + yx + drizzle_homography(0, 2);
				double y_s = x * drizzle_homography(1, 0) + yy + drizzle_homography(1, 2);
				double z = x * drizzle_homography(2, 0) + yz + drizzle_homography(2, 2);

				drizzlePixel(input(x,y,ch), { (x_s / z) + m_offset, (y_s / z) + m_offset,ch }, output);
			}
		}
	}
}

void Drizzle::drizzleFrame(const Image32& src, const Image8& weight_map, const Matrix& homography, Image32& output) {

	Matrix drizzle_homography = homography.inverse();

	for (uint32_t ch = 0; ch < src.channels(); ++ch) {
#pragma omp parallel for
		for (int y = 0; y < src.rows(); ++y) {

			double dyx = y * drizzle_homography(0, 1) + drizzle_homography(0, 2);
			double dyy = y * drizzle_homography(1, 1) + drizzle_homography(1, 2);
			double dyz = y * drizzle_homography(2, 1) + drizzle_homography(2, 2);

			for (int x = 0; x < src.cols(); ++x) {
				double x_o = x * drizzle_homography(0, 0) + dyx;
				double y_o = x * drizzle_homography(1, 0) + dyy;
				double z_o = x * drizzle_homography(2, 0) + dyz;
				x_o = (x_o / z_o) + m_offset;
				y_o = (y_o / z_o) + m_offset;
				int rx_o = round(x_o);
				int ry_o = round(y_o);

				float weight = (weight_map.isInBounds(rx_o, ry_o)) ? 1 - weight_map(rx_o, ry_o) : 0;

				drizzlePixel(src(x, y, ch), { x_o,y_o,ch }, output, weight);
			}
		}
	}
}



void DrizzleIntegrationProcesss::setPaths(const PathVector& alignment_paths, const std::filesystem::path& dark, const std::filesystem::path& flat) {

	m_paths.clear();
	m_calibrator.setMasterDarkPath(dark);
	m_calibrator.setMasterFlatPath(flat);

	for (auto file : alignment_paths) {
		if (file.extension() == AlignmentFile::extension) {
			auto light = AlignmentFile::lightPathReader(file);
			auto align = file;
			auto rm = light.parent_path();
			rm /= "RejectionMaps";
			rm /= align.stem();
			rm += ".bmp";
			m_paths.push_back({light, align,rm });
		}
	}
}

Status DrizzleIntegrationProcesss::drizzleImages(Image32& output) {

	if (m_paths.empty())
		return {false, "Insufficient data available!"};


	ImageCalibrator calibrator(m_calibrator);
	int sf = m_drizzle.scaleFactor();

	m_ps->text("Drizzling " + QString::number(m_paths.size()) + " Images...");
	m_ps->text("Drop size: " + QString::number(m_drizzle.dropSize()));
	m_ps->text("Scale Factor: " + QString::number(sf));

	int i = 0;
	Image8 wmi;
	for (auto file : m_paths) {

		Image32 src;
		//read diff light file types
		FITS fits(file.light);
		fits.readAny(src);

		calibrator.calibrateImage(src);
		if (!output.exists())
			output = Image32(src.rows() * sf, src.cols() * sf, src.channels());

		if (m_include_rejection && std::filesystem::exists(file.rejection_map)) {
			Bitmap bmp(file.rejection_map);
			bmp.read(wmi);
			//BitImage::readBitImage(file.rejection_map, wmi);
			m_drizzle.drizzleFrame(src, wmi, AlignmentFile::homographyReader(file.alignment), output);
		}
		else
			m_drizzle.drizzleFrame(src, AlignmentFile::homographyReader(file.alignment), output);
		m_ps->progress((++i * 100) / m_paths.size());
	}
	//output.normalize();

	return Status();
}