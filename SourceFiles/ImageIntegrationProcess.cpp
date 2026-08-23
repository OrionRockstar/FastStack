#include "pch.h"
#include "ImageIntegrationProcess.h"
#include "StarMatching.h"
#include "Homography.h"
#include "ImageGeometry.h"
#include "FITS.h"
#include "TIFF.h"
#include "FastStack.h"


bool ImageIntegrationProcess::isLightsSameSize() {
	int ref_rows = 1;
	int ref_cols = 1;
	int ref_channels = 1;

	for (auto file_it = m_paths.begin(); file_it != m_paths.end(); ++file_it) {

		auto file = (*file_it).light;

		std::unique_ptr<ImageFile>imagefile;

		if (FITS::isFITS(file)) {
			imagefile = std::make_unique<FITS>();
			dynamic_cast<FITS*>(imagefile.get())->open(file);
		}

		else if (TIFF::isTIFF(file)) {
			imagefile = std::make_unique<TIFF>();
			dynamic_cast<TIFF*>(imagefile.get())->open(file);
		}

		if (file_it == m_paths.begin()) {
			ref_rows = imagefile->rows();
			ref_cols = imagefile->cols();
			ref_channels = imagefile->channels();
		}

		else {
			if (imagefile->rows() != ref_rows)
				return false;
			if (imagefile->cols() != ref_cols)
				return false;
			if (imagefile->channels() != ref_channels)
				return false;
		}
	}
	return true;
}

void ImageIntegrationProcess::setPaths(const PathVector& light_paths, const std::filesystem::path& dark, const std::filesystem::path& flat) {

	m_ic.setMasterDarkPath(dark);
	m_ic.setMasterFlatPath(flat);

	m_paths.clear();
	m_paths.reserve(light_paths.size());

	for (auto path : light_paths)
		m_paths.emplace_back(path);

	auto ap = m_paths[0].light.parent_path().append("AlignmentData");

	if (std::filesystem::exists(ap)) {
		for (auto file : std::filesystem::directory_iterator(ap)) {
			auto light = AlignmentFile::lightPathReader(file);
			for (auto& p : m_paths)
				if (light == p.light)
					p.alignment = file;
		}
	}
}

Status ImageIntegrationProcess::integrateImages(Image32& output) {

	if (m_paths.size() < 2)
		return {false,"Insufficient light frames."};

	if (!isLightsSameSize())
		return { false, "Light frames are not the same size." };

	int maxstars = 200;
	TempFolder temp;

	StarVector ref_sv;

	ImageCalibrator calibrator(m_ic);

	StarMatching sm;

	bool compute_ref = false;
	for (auto p : m_paths)
		if (p.alignment.empty()) {
			compute_ref = true;
			break;
		}

	
	for (auto file_it = m_paths.begin(); file_it != m_paths.end(); ++file_it) {

		auto file = (*file_it).light;
		emit m_ps->text(file.filename().string().c_str());
		ImageType type = ImageType::UBYTE;
		if (FITS::isFITS(file)) {
			FITS fits(file);
			type = fits.imageType();
			fits.readAny(output);
		}

		else if (TIFF::isTIFF(file)) {
			TIFF tiff(file);
			type = tiff.imageType();
			tiff.readAny(output);
		}

		calibrator.calibrateImage(output);

		if (file_it == m_paths.begin()) {
			if ((*file_it).alignment.empty() || compute_ref) {
				ref_sv = m_sd.daofind(output);
				emit m_ps->psfData(ref_sv.size(), m_sd.meanPSF());
				ref_sv.shrink_to_size(maxstars);
				if ((*file_it).alignment.empty())
					(*file_it).alignment = AlignmentFile::dataWriter(file, output);
			}
		}
		else {
			if ((*file_it).alignment.empty()) {
				StarVector tgt_sv = m_sd.daofind(output);
				emit m_ps->psfData(tgt_sv.size(), m_sd.meanPSF());
				tgt_sv.shrink_to_size(maxstars);
				StarPairVector spv = sm.matchStars(ref_sv, tgt_sv);

				auto h = Homography::computeHomography(spv);
				emit m_ps->matrix(h);

				if (isnan(h(0, 0))) {
					file_it = m_paths.erase(file_it);
					continue; //use to pass over bad frame
				}

				m_ht.setHomography(h);
				m_ht.apply(output);
				(*file_it).alignment = AlignmentFile::dataWriter(file, output, h);
			}

			else {
				auto h = AlignmentFile::homographyReader((*file_it).alignment);
				emit m_ps->matrix(h);
				m_ht.setHomography(h);
				m_ht.apply(output);
			}
		}
		temp.writeTempFits(output, file.stem(), type);
	}

	for (int i = 0; i < m_paths.size(); ++i)
		m_paths[i].light = temp.filePaths()[i];

	if (m_generate_rejection_maps)
		return m_is.stackImages_RejectionMap(m_paths, output);
	else
		return m_is.stackImages(m_paths, output);
}