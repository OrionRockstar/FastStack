#pragma once
#include "FITS.h"
#include "Maths.h"
#include "Star.h"
#include "ImageFileReader.h"
#include "ProcessSignals.h"
#include "ImageStackingFiles.h"

//#include "SpecializedWidgets.h"

class ImageStacking {

	std::unique_ptr<ProcessSignals> m_ps = std::make_unique<ProcessSignals>();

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

	struct Estimators {
		std::vector<std::array<float, 3>> location;
		std::vector<std::array<float, 3>> scale;
	};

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

	bool m_weight_maps = false;

	ImageStacking& operator=(const ImageStacking& other) {

		if (this != &other) {
			m_rej_norm = other.rejectionNormalizationMethod();
			m_rejection = other.rejectionMethod();
			m_out_norm = other.outputNormalizationMethod();
			m_integration = other.integrationMethod();

			m_minmax_low = other.minMaxLow();
			m_minmax_high = other.minMaxHigh();
			m_perc_low = other.percentileLow();
			m_perc_high = other.percentileHigh();
			m_sigma_low = other.sigmaLow();
			m_sigma_high = other.sigmaHigh();
			m_liner_low = other.linearFitLow();
			m_linear_high = other.linearFitHigh();
			m_weight_maps = other.weightMapsEnabled();
		}
		return *this;
	}

public:
	ImageStacking() = default;

	ProcessSignals* processSignals()const { return m_ps.get(); }

	Rejection rejectionMethod()const { return m_rejection; }

	void setRejectionMethod(Rejection method) { m_rejection = method; }

	Integration integrationMethod()const { return m_integration; }

	void setIntegrationMethod(Integration method) { m_integration = method; }

	RejectionNormalization rejectionNormalizationMethod()const { return m_rej_norm; }

	void setRejectionNormalizationMethod(RejectionNormalization rej_norm) { m_rej_norm = rej_norm; }

	OutputNormalization outputNormalizationMethod()const { return m_out_norm; }

	void setOutputNormalizationMethod(OutputNormalization out_norm) { m_out_norm = out_norm; }

	bool weightMapsEnabled()const { return m_weight_maps; }

	void createWeightMaps(bool create) { m_weight_maps = create; }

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
		*this = ImageStacking();
	}

	static bool areImagesSameShape(const SFVector& files);

private:
	static Estimators fetchEstimators(const SFVector& files);

	static float mean(const Pixelstack& pixelstack);

	static float standardDeviation(const Pixelstack& pixelstack);

	static float median(Pixelstack& pixelstack);

	void minMaxClipping(Pixelstack& pixelstack)const;

	void percintileClipping(Pixelstack& pixelstack)const;

	void sigmaClip(Pixelstack& pixelstack, float med, float sigma)const;

	void sigmaClipping(Pixelstack& pixelstack)const;

	void winsorizedSigmaClipping(Pixelstack& pixelstack)const;

	void averagedSigmaClipping(Pixelstack& pixelstack)const;

	void linearFitClipping(Pixelstack& pixelstack)const;

	struct Pixel_t {
		float value = 0;
		uint32_t img_num = 0;
		bool rejected = false;

		bool operator()(Pixel_t& a, Pixel_t& b) { return (a.value < b.value); }
	};

	typedef std::vector<Pixel_t> Pixelstack_t;

	class PixelRows_t {

		std::vector<float> m_pixels;
		int m_width = 0; //size of row
		int m_num_imgs = 0;
		int m_size = 0;

	public:
		PixelRows_t(int num_imgs, int width);

		float& operator() (int x, int img_num) { return m_pixels[img_num * m_width + x]; }

		float operator() (int x, int img_num)const { return m_pixels[img_num * m_width + x]; }

		int count()const { return m_num_imgs; }

		void fillPixelStack(Pixelstack_t& pixelstack, int x)const;
	};

	class FITSReader {
		std::mutex m_mutex;
		std::vector<std::unique_ptr<FITS>> m_data;

	public:
		FITSReader(SFVector& files) {
			m_data.reserve(files.size());

			for (auto it = files.begin(); it != files.end(); ) {
				if (FITS::isFITS(it->light)) {
					m_data.push_back(std::make_unique<FITS>(it->light));
					it++;
				}
				else
					it = files.erase(it);
			}
		}

		size_t count()const { return m_data.size(); }

		int rows(int index = 0)const { return m_data.at(index)->rows(); }

		int cols(int index = 0)const { return m_data.at(index)->cols(); }

		int channels(int index = 0)const { return m_data.at(index)->channels(); }

		void fillPixelRows(PixelRows_t& pr, int y, int ch) {
			m_mutex.lock();
			for (int i = 0; i < m_data.size(); ++i)
				m_data[i]->readRowAs(&pr(0, i), y, ch);
			m_mutex.unlock();
		}
	};

	static float mean(const Pixelstack_t& pixelstack);

	static float standardDeviation(const Pixelstack_t& pixelstack);

	static float validMedian(const Pixelstack_t& pixelstack);

	static float median(Pixelstack_t& pixelstack);

	static float min(const Pixelstack_t& pixelstack);

	static float max(const Pixelstack_t& pixelstack);


	void minMaxClipping(Pixelstack_t& pixelstack)const;

	void percintileClipping(Pixelstack_t& pixelstack)const;

	void sigmaClip(Pixelstack_t& pixelstack, float med, float sigma)const;

	void sigmaClipping(Pixelstack_t& pixelstack)const;

	void winsorizedSigmaClipping(Pixelstack_t& pixelstack)const;

	void averagedSigmaClipping(Pixelstack_t& pixelstack)const;

	void linearFitClipping(Pixelstack_t& pixelstack)const;


	void rejectionNormalization(Pixelstack_t& pixelstack, const Estimators& estimators, int ch)const;

	void pixelRejection(Pixelstack_t& pixelstack);

	void outputNormalization(Pixelstack_t& pixelstack, const Estimators& estimators, int ch)const;

	float pixelIntegration(Pixelstack_t& pixelstack);

public:
	Status stackImages(SFVector files, Image32& output);
};

