#include "pch.h"




std::filesystem::path AlignmentFile::dataWriter(const std::filesystem::path& file_path, const Image32& img, const HomographyMatrix& homography) {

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

HomographyMatrix AlignmentFile::homographyReader(const std::filesystem::path& file_path) {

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

void AlignmentFile::estimatorReader(const std::filesystem::path& file_path, std::array<float, 3>& loc_est, std::array<float, 3>& scale_est) {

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

//alignment files
FileVector AlignmentFile::getFiles(const std::filesystem::path& parent_path) {

	auto path = parent_path;
	path.append("AlignmentData");
	if (!std::filesystem::exists(path))
		return FileVector();

	FileVector vec;
	for (auto file : std::filesystem::directory_iterator(path))
		vec.push_back(file);

	return vec;
}

std::filesystem::path AlignmentFile::lightPathReader(const std::filesystem::path& file_path) {

	if (file_path.extension() != extension)
		return "";

	std::fstream stream(file_path, std::ios::in);
	std::string line;
	if (std::getline(stream, line))
		return line;

	return "";
}

std::filesystem::path AlignmentFile::weightmapPathReader(const std::filesystem::path& file_path) {

	if (file_path.extension() != extension)
		return "";

	std::fstream stream(file_path, std::ios::in);
	std::string line;

	int i = 0;
	while (std::getline(stream, line)) {
		if (i >= 1)
			break;
		i++;
	}

	return line;
}




template<typename T>
void TempFolder::writeTempFits(const Image<T>& src, std::filesystem::path file_name, ImageType save_type) {

	FITS fits;
	auto path = folderPath().append(file_name.concat("_temp").string());
	//auto path = folderPath().append(file_path.stem().concat("_temp").string());
	fits.create(path);
	fits.write(src, save_type);
	m_pv.push_back(path += ".fits");
}
template void TempFolder::writeTempFits(const Image8&, std::filesystem::path, ImageType);
template void TempFolder::writeTempFits(const Image16&, std::filesystem::path, ImageType);
template void TempFolder::writeTempFits(const Image32&, std::filesystem::path, ImageType);
