#pragma once
#include "StarDetector.h"
#include "ImageStacking.h"
#include "ImageCalibration.h"
#include "ImageGeometry.h"
#include <regex>



class TempFolder {
	std::filesystem::path m_temp_path = std::filesystem::temp_directory_path();

	FileVector m_fv;
public:
	TempFolder() {

		m_temp_path.append("FastStackTemp");
		if (std::filesystem::exists(m_temp_path))
			std::filesystem::remove_all(m_temp_path);

		std::filesystem::create_directory(m_temp_path);
	}

	TempFolder(const std::string& forlder_name) {

		m_temp_path.append(forlder_name);

		if (std::filesystem::exists(m_temp_path))
			std::filesystem::remove_all(m_temp_path);

		std::filesystem::create_directory(m_temp_path);
	}

	~TempFolder() {

		if (std::filesystem::exists(m_temp_path))
			std::filesystem::remove_all(m_temp_path);

	}

	std::filesystem::path folderPath() const { return m_temp_path; }

	const FileVector& filePaths()const { return m_fv; }

	//template<typename T>
	void writeTempFits(const Image32& src, std::filesystem::path file_path, ImageType save_type);
};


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


namespace AlignmentFile {

	const std::string extension = ".info";
	const std::string typelist = "INFO file(*.info);;";

	inline std::filesystem::path dataWriter(const std::filesystem::path& file_path, const Image32& img, const HomographyMatrix& homography = HomographyMatrix::identity()) {

		auto path = file_path.parent_path().append("AlignmentData");

		if (!std::filesystem::exists(path))
			std::filesystem::create_directory(path);

		path.append(file_path.filename().replace_extension(extension).string());

		if (std::filesystem::exists(path))
			return path;

		std::fstream stream(path, std::ios::out);

		stream << file_path.string() << "\n\n\n";

		stream << "H0: " << homography(0, 0) << "\n";
		stream << "H1: " << homography(0, 1) << "\n";
		stream << "H2: " << homography(0, 2) << "\n";

		stream << "H3: " << homography(1, 0) << "\n";
		stream << "H4: " << homography(1, 1) << "\n";
		stream << "H5: " << homography(1, 2) << "\n";

		stream << "H6: " << homography(2, 0) << "\n";
		stream << "H7: " << homography(2, 1) << "\n";
		stream << "H8: " << homography(2, 2) << "\n\n";

		stream << "Location Estimator: ";
		std::array<float, 3> meds;
		int end = math::min<int>(img.channels(), 3);

		for (int ch = 0; ch < end; ++ch) {
			if (ch > 0)
				stream << " , ";
			meds[ch] = img.computeMedian(ch);
			stream << meds[ch];
		}
		stream << "\n";

		stream << "Scale Estimator: ";
		for (int ch = 0; ch < end; ++ch) {
			if (ch > 0)
				stream << " , ";
			stream << img.computeBWMV(ch, meds[ch]);
		}
		stream << "\n";
		stream.close();

		return path;
	}
	
	inline HomographyMatrix homographyReader(const std::filesystem::path& file_path) {

		if (file_path.extension() != extension)
			return HomographyMatrix::identity();
		
		std::fstream stream(file_path, std::ios::in);

		HomographyMatrix homography;

		std::string line;
		int line_no = 0;
		int i = 0;
		while (std::getline(stream, line)) {
			if (2 < line_no && line_no < 12)
				homography[i++] = std::stod(line.substr(4));
			line_no++;
		}
		stream.close();

		return homography;
	}

	inline void estimatorReader(const std::filesystem::path& file_path, std::array<float, 3>& loc_est, std::array<float, 3>& scale_est) {

		if (file_path.extension() != extension)
			return;

		std::fstream stream(file_path, std::ios::in);

		std::regex reg("[-]?([0-9]*[.])?[0-9]+");

		std::string line;
		int line_no = 0;
		while (std::getline(stream, line)) {

			if (line_no == 13) {
				int i = 0;
				for (auto it = std::sregex_iterator(line.begin(), line.end(), reg); it != std::sregex_iterator(); ++it)
					loc_est[math::min(i++, 2)] = std::stod(std::smatch(*it).str());
			}

			if (line_no == 14) {
				int i = 0;
				for (auto it = std::sregex_iterator(line.begin(), line.end(), reg); it != std::sregex_iterator(); ++it)
					scale_est[math::min(i++, 2)] = std::stod(std::smatch(*it).str());
			}

			line_no++;
		}

		stream.close();
	}

	inline FileVector getFiles(const std::filesystem::path& parent_path) {

		auto path = parent_path;
		path.append("AlignmentData");
		if (!std::filesystem::exists(path))
			return FileVector();

		FileVector vec;
		for (auto file : std::filesystem::directory_iterator(path))
			vec.push_back(file);

		return vec;
	}

	inline std::filesystem::path lightPathReader(const std::filesystem::path& file_path) {

		if (file_path.extension() != extension)
			return "";

		std::fstream stream(file_path, std::ios::in);
		std::string line;
		if (std::getline(stream, line))
			return line;
		
		stream.close();
		return "";
	}
}



struct ImageStackingFiles {

	std::filesystem::path light;
	std::filesystem::path alignment;
	std::filesystem::path weight_map;
};



class ImageIntegrationProcess {

	std::unique_ptr<ProcessSignals> m_ps = std::make_unique<ProcessSignals>();

	StarDetector m_sd;

	HomographyTransformation m_ht;

	ImageStacking m_is;

	std::vector<ImageStackingFiles> m_paths;

	ImageCalibrator m_ic;

	bool m_generate_weight_maps = false;

	bool isLightsSameSize();

public:
	void setPaths(const PathVector& light_paths, const std::filesystem::path& dark, const std::filesystem::path& flat);

	bool generateWeightMaps()const { return m_generate_weight_maps; }

	void setGenerateWeightMaps(bool generate = false) { m_generate_weight_maps = generate; }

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

