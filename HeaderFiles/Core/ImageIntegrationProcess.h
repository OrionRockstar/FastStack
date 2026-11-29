#pragma once
#include "StarDetector.h"
#include "ImageStacking.h"
#include "ImageCalibration.h"
#include "HomographyTransform.h"


bool changeToReadOnly(const std::filesystem::path& path) {

	if (!std::filesystem::exists(path))
		return false;

	namespace fs = std::filesystem;
	std::filesystem::perms p = fs::status(path).permissions();
	p &= ~fs::perms::owner_write;
	p &= ~fs::perms::group_write;
	p &= ~fs::perms::others_write;
	fs::permissions(path, p, fs::perm_options::replace);

	return true;
}


bool changeToReadWrite(const std::filesystem::path& path) {

	if (!std::filesystem::exists(path))
		return false;

	namespace fs = std::filesystem;
	std::filesystem::perms p = fs::status(path).permissions();
	p &= fs::perms::others_write;
	p &= fs::perms::group_write;
	p &= fs::perms::others_write;
	fs::permissions(path, p, fs::perm_options::replace);

	return true;
}






class ImageIntegrationProcess {

	std::unique_ptr<ProcessSignals> m_ps = std::make_unique<ProcessSignals>();

	StarDetector m_sd;
	HomographyTransform m_ht;
	ImageStacking m_is;

	SFVector getStackingFiles(const PathVector& lights);

public:
	Interpolator& interpolator() { return m_ht.interpolator(); }

	StarDetector& starDetector() { return m_sd; }

	ImageStacking& imageStacker() { return m_is; }

	ProcessSignals* processSignals()const { return m_ps.get(); }

	void reset() {
		m_sd = StarDetector();
		m_is.reset();
		m_ht = HomographyTransform();
	}

	Status integrateImages(const ImageFiles& files, Image32& output);
};

