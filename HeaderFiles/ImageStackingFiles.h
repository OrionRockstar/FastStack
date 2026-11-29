#pragma once
#include <filesystem>
#include <regex>

struct StackingFiles {

	std::filesystem::path light;
	std::filesystem::path alignment;
	std::filesystem::path rejection_map;
	//std::filesystem::path temp;
};
typedef std::vector<StackingFiles> SFVector;


struct ImageFiles {
	PathVector data;
	Path dark;
	Path flat;
};




namespace AlignmentFile {

	const std::string extension = ".info";
	const std::string typelist = "INFO file(*.info);;";

	std::filesystem::path dataWriter(const std::filesystem::path& file_path, const Image32& img, const HomographyMatrix& homography = HomographyMatrix::identity());

	HomographyMatrix homographyReader(const std::filesystem::path& file_path);

	void estimatorReader(const std::filesystem::path& file_path, std::array<float, 3>& loc_est, std::array<float, 3>& scale_est);

	//alignment files
	FileVector getFiles(const std::filesystem::path& parent_path);

	std::filesystem::path lightPathReader(const std::filesystem::path& file_path);

	std::filesystem::path weightmapPathReader(const std::filesystem::path& file_path);
}




class TempFolder {

	std::filesystem::path m_temp_path = std::filesystem::temp_directory_path();
	PathVector m_pv;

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

	const PathVector& filePaths()const { return m_pv; }

	template<typename T>
	void writeTempFits(const Image<T>& src, std::filesystem::path file_name, ImageType save_type);
};
