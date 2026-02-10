#pragma once
#include "FITS.h"
#include "Maths.h"
#include "Star.h"
#include "ImageFileReader.h"
#include "ProcessSignals.h"
//#include "SpecializedWidgets.h"

class ImageStacking {

public:
	enum class Integration {
		average,
		median,
		min,
		max
	};

	enum class RejectionNormalization {
		none,
		scaling_zero_offset,
		flux_equalization,
	};

	enum class Rejection {
		none,
		min_max,
		percintile,
		sigma,
		winsorized_sigma,
		averaged,
		linear_fit
	};

	enum class OutputNormalization {
		none,
		additive,
		multiplicative,
		additive_scaling,
		multiplicative_scaling,
	};

protected:
	typedef std::vector<float> Pixelstack;
	typedef std::vector<std::unique_ptr<ImageFile>> ImageFilePtrVector;

	class PixelRows {

		std::vector<float> m_pixels;
		int m_width = 0; //size of row
		int m_num_imgs = 0; //number of rows/images
		int m_size = 0;

		int m_max_threads = (omp_get_max_threads() < 4) ? omp_get_max_threads() : 4;

	public:
		PixelRows(int num_imgs, int width);

		float& operator() (int x, int img_num) { return m_pixels[img_num * m_width + x]; }

		int count()const { return m_num_imgs; }

		void fill(const ImageFilePtrVector& vec, const ImagePoint& start_point);

		void fillPixelStack(Pixelstack& pixelstack, int x, int ch);
	};
	
	//need to reset image stacking to default values, unable to easily do with signals  
	std::unique_ptr<ProcessSignals> m_ps = std::make_unique<ProcessSignals>();

	std::vector<std::array<float, 3>> m_lev; //location estimator
	std::vector<std::array<float, 3>> m_sfv; //scale factors

	RejectionNormalization m_rej_norm = RejectionNormalization::scaling_zero_offset;
	Rejection m_rejection = Rejection::none;
	OutputNormalization m_out_norm = OutputNormalization::none;
	Integration m_integration = Integration::average;

	int m_minmax_low = 1;
	int m_minmax_high = 1;

	float m_perc_low = 0.2f;
	float m_perc_high = 0.1f;

	float m_sigma_low = 4.0f;
	float m_sigma_high = 3.0f;

	float m_liner_low = 5.0f;
	float m_linear_high = 4.0f;

public:
	ImageStacking() = default;

	ImageStacking(const ImageStacking& other) {
	
		m_lev = other.m_lev;
		m_sfv = other.m_sfv;

		m_integration = other.m_integration;
		//m_normalization = other.m_normalization;
		m_rejection = other.m_rejection;

		m_sigma_low = other.m_sigma_low;
		m_sigma_high = other.m_sigma_high;

		m_perc_low = other.m_perc_low;
		m_perc_high = other.m_perc_high;
	}

	ProcessSignals* processSignals()const { return m_ps.get(); }

	void setRejectionMethod(Rejection method) { m_rejection = method; }

	Integration integrationMethod()const { return m_integration; }

	void setIntegrationMethod(Integration method) { m_integration = method; }

	void setRejectionNormalization(RejectionNormalization rej_norm) { m_rej_norm = rej_norm; }

	void setOutputNormalization(OutputNormalization out_norm) { m_out_norm = out_norm; }

	int minMaxLow()const { return m_minmax_low; }

	void setMinMaxLow(int num) { m_minmax_low = num; }

	int minMaxHigh()const { return m_minmax_high; }

	void setMinMaxHigh(int num) { m_minmax_high = num; }

	float percentileLow()const { return m_perc_low; }

	void setPercentileLow(float perc) { m_perc_low = perc; }

	float percentileHigh()const { return m_perc_high; }

	void setPercentileHigh(float perc) { m_perc_high = perc; }

	float sigmaLow()const { return m_sigma_low; }

	void setSigmaLow(float sigma_low) { m_sigma_low = sigma_low; }

	float sigmaHigh()const { return m_sigma_high; }

	void setSigmaHigh(float sigma_high) { m_sigma_high = sigma_high; }

	float linearFitLow()const { return m_liner_low; }

	void setLinearFitLow(float linear_low) { m_liner_low = linear_low; }

	float linearFitHigh()const { return m_linear_high; }

	void setLinearFitHigh(float linear_high) { m_linear_high = linear_high; }

	void reset() {

		m_lev.clear();
		m_sfv.clear();

		//m_normalization = Normalization::none;
		m_integration = Integration::average;
		m_rejection = Rejection::none;
		m_rej_norm = RejectionNormalization::scaling_zero_offset;

		m_sigma_low = 4.0;
	    m_sigma_high = 3.0;

		m_perc_low = 0.1f;
		m_perc_high = 0.2f;
	}

private:
	float mean(const Pixelstack& pixelstack);

	float standardDeviation(const Pixelstack& pixelstack);

	float median(Pixelstack& pixelstack);

	float min(const Pixelstack& pixelstack);

	float max(const Pixelstack& pixelstack);

	void minMaxClipping(Pixelstack& pixelstack, int num_min, int num_max);

	void percintileClipping(Pixelstack& pixelstack, float p_low, float p_high);

	static void sigmaClip(Pixelstack& pixelstack, float med, float sigma, float s_low, float s_high);

	void sigmaClipping(Pixelstack& pixelstack, float s_low, float s_high);

	void winsorizedSigmaClipping(Pixelstack& pixelstack, float s_low, float s_high);

	void averagedSigmaClipping(Pixelstack& pixelstack, float s_low, float s_high);

	void linearFitClipping(Pixelstack& pixelstack, float s_low, float s_high);

	void rejectionNormalization(Pixelstack& pixelstack, int ch);

	void pixelRejection(Pixelstack& pixelstack);

	void outputNormalization(Pixelstack& pixelstack, int ch);

	float pixelIntegration(Pixelstack& pixelstack);

protected:
	void computeScaleEstimators(const ImageFilePtrVector& files);

	static ImageFilePtrVector openFiles(const FileVector& files);

public:
	static bool isSameShapeImages(const FileVector& files);

	Status stackImages(const FileVector& light_paths, const FileVector& alignment_paths, Image32& output);
};



class ImageStackingWeightMap : public ImageStacking {

	struct Pixel_t {
		float value = 0;
		uint32_t img_num = 0;

		bool operator()(Pixel_t& a, Pixel_t& b) { return (a.value < b.value); }
	};

	typedef std::vector<Pixel_t> Pixelstack_t;

	std::vector<Image8> m_weight_maps;

	struct PixelRows_t: public PixelRows {
		PixelRows_t(int num_imgs, int cols) : PixelRows(num_imgs, cols) {}

		void fillPixelStack(Pixelstack_t& pixelstack, int x, int ch);
	};

public:
	ImageStackingWeightMap(const ImageStacking& is) : ImageStacking(is) {}

private:
	float mean(const Pixelstack_t& pixelstack);

	float standardDeviation(const Pixelstack_t& pixelstack);

	float median(Pixelstack_t& pixelstack);

	float min(const Pixelstack_t& pixelstack);

	float max(const Pixelstack_t& pixelstack);


	void sigmaClip(const ImagePoint& point, Pixelstack_t& pixelstack, float l_sigma = 2, float u_sigma = 3);

	void winsorizedSigmaClip(const ImagePoint& point, Pixelstack_t& pixelstack, float l_sigma = 2, float u_sigma = 3);

	void pixelRejection(const ImagePoint& point, Pixelstack_t& pixelstack);

	void outputNormalization(Pixelstack_t& pixelstack, int ch);

	float pixelIntegration(Pixelstack_t& pixelstack);

	void writeWeightMaps(std::filesystem::path parent_directory, const FileVector& files);

public:
	Status stackImages(const FileVector& paths, Image32& output, std::filesystem::path wm_parent_directory);
};

