#include "pch.h"
#include "ImageIntegrationProcess.h"
#include "StarMatching.h"
#include "Homography.h"
#include "FITS.h"
#include "TIFF.h"



SFVector ImageIntegrationProcess::getStackingFiles(const PathVector& lights) {

	SFVector isf;

	for (const auto& path : lights)
		isf.emplace_back(path);

	auto ap = isf[0].light.parent_path().append("AlignmentData");

	if (std::filesystem::exists(ap)) {
		for (const auto& file : std::filesystem::directory_iterator(ap)) {
			auto light = AlignmentFile::lightPathReader(file);
			for (auto& p : isf)
				if (light == p.light)
					p.alignment = file;
		}
	}

	return std::move(isf);
}

/*void ImageIntegrationProcess::setPaths(const PathVector& light_paths, const std::filesystem::path& dark, const std::filesystem::path& flat) {

	m_dark_path = dark;
	m_flat_path = flat;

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
}*/


Status ImageIntegrationProcess::integrateImages(const ImageFiles& files, Image32& output) {

	if (files.data.size() < 2)
		return { false,"Insufficient light frames." };

	SFVector isf = getStackingFiles(files.data);

	if (!ImageStacking::areImagesSameShape(isf))
		return { false,"Images are not the same size." };

	int maxstars = 200;
	TempFolder temp;
	StarVector ref_sv;
	ImageCalibrator calibrator(files.dark, files.flat);
	StarMatching sm;

	bool compute_ref = false;
	for (auto p : isf)
		if (p.alignment.empty()) {
			compute_ref = true;
			break;
		}

	for (auto file_it = isf.begin(); file_it != isf.end(); ++file_it) {

		auto file = (*file_it).light;
		emit m_ps->text(file.filename().string().c_str());
		ImageType type = ImageType::UBYTE;

		///get image type(bit depth)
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

		if (file_it == isf.begin()) {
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

				if (isnan(h(0, 0))) {
					emit m_ps->text("Unable to match stars. Image ignored!");
					continue; //use to pass over bad frame
				}

				emit m_ps->matrix(h);
				m_ht.apply(output, h);
				(*file_it).alignment = AlignmentFile::dataWriter(file, output, h);
			}

			else {
				auto h = AlignmentFile::homographyReader((*file_it).alignment);
				emit m_ps->matrix(h);
				m_ht.apply(output, h);
			}
		}
		temp.writeTempFits(output, file.stem(), type);
	}

	for (int i = 0; i < isf.size(); ++i)
		isf[i].light = temp.filePaths()[i];

	return m_is.stackImages(isf, output);
}


/*Status ImageIntegrationProcess::integrateImages(Image32& output) {

	if (m_paths.size() < 2)
		return { false,"Insufficient light frames." };

	if (!ImageStacking::areImagesSameShape(m_paths))
		return { false,"Light frames are not the same size." };

	
	int maxstars = 200;
	TempFolder temp;
	StarVector ref_sv;
	ImageCalibrator calibrator(m_dark_path, m_flat_path);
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

		///get image type(bit depth)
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

				if (isnan(h(0, 0))) {
					emit m_ps->text("Unable to match stars. Image ignored!");
					continue; //use to pass over bad frame
				}

				emit m_ps->matrix(h);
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

	return m_is.stackImages(m_paths, output);
}*/