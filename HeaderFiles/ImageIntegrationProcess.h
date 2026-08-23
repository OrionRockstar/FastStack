#pragma once
#include "StarDetector.h"
#include "ImageStacking.h"
#include "ImageCalibration.h"
#include "ImageGeometry.h"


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

	HomographyTransformation m_ht;

	ImageStacking m_is;

	ISFVector m_paths;

	ImageCalibrator m_ic;

	bool m_generate_rejection_maps = false;

	bool isLightsSameSize();

public:
	void setPaths(const PathVector& light_paths, const std::filesystem::path& dark, const std::filesystem::path& flat);

	bool generateRejectionMaps()const { return m_generate_rejection_maps; }

	void setGenerateRejectionMaps(bool generate = false) { m_generate_rejection_maps = generate; }

	Interpolator& interpolator() { return m_ht.interpolator(); }

	StarDetector& starDetector() { return m_sd; }

	ImageStacking& imageStacker() { return m_is; }

	ProcessSignals* processSignals()const { return m_ps.get(); }

	void reset() {

		m_ic.clearPaths();
		m_sd = StarDetector();
		m_is.reset();

	}

	Status integrateImages(Image32& out);
};

