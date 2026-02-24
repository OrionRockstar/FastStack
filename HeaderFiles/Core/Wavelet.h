#pragma once
#include "Image.h"
//#include "GaussianFilter.h"

class Wavelet {

public:
	enum class ScalingFunction {
		linear_3,
		smallscale3_3,
		b3spline_5,
		gaussian_5
	};

	enum class ScaleTransform {
		starlet,
		linear,
		//median
	};

	enum class ScalingMethod {
		dyadic,
		linear
	};

private:
	const std::vector<float> linear = { 0.25f,0.5f,0.25f };
	const std::vector<float> ss3_3 = { 0.333333f,1.0f,0.333333f };
	const std::vector<float> b3 = { 0.0625f,0.25f,0.375f,0.25f,0.0625f };
	const std::vector<float> g_5 = { 0.01f,0.316228f,1.0f,0.316228f,0.01f };

	ScalingFunction m_scaling_func = ScalingFunction::b3spline_5;
	//not needed
	//int m_layers = 5;

	const std::vector<float>& scalingFunctionKernel(ScalingFunction sf) const;
	ScalingMethod m_scaling_method = ScalingMethod::dyadic;

protected:
	struct Images {
		Image32 source;
		Image32 convolved;
		Image32 wavelet;

		template<typename T>
		Images(const Image<T> src, bool to_grayscale = false);
	};

	Wavelet() = default;
public:
	//Wavelet() = default;

	Wavelet(const Wavelet& other) {
		m_scaling_func = other.m_scaling_func;
	}

	Wavelet& operator=(const Wavelet& other) {

		if (this != &other)
			m_scaling_func = other.m_scaling_func;

		return *this;
	}

	ScalingFunction scalingFuntion()const { return m_scaling_func; }

	void setScalingFuntion(ScalingFunction scaling_func) { m_scaling_func = scaling_func; }

	ScalingMethod scalingMethod()const { return m_scaling_method; }

	void setScalingMethod(ScalingMethod method) { m_scaling_method = method; }
	//int layers()const { return m_layers; }

	//virtual void setLayers(int layers) { m_layers = layers; }

protected:
	void atrous(uint8_t layer, Images& images);

	void gaussian(uint8_t layer, Images& images);

	void MedianNoiseReduction(float threshold = 3, float amount = 1);
};




class WaveletLayerCreator : public Wavelet {
	bool m_residual = false;
	int m_layers = 5;

public:
	bool residual()const { return m_residual; }

	void setResidual(bool v) { m_residual = v; }

	int layers()const { return m_layers; }

	void setLayers(int layers) { m_layers = layers; }

	template<typename T>
	ImageVector<float> generateWaveletLayers(const Image<T>& src);
};


/*class StructureMaps : public Wavelet {

	float m_K = 3.0;
	
public:
	StructureMaps() { setLayers(3); };

	float sigmaK()const { return m_K; }

	void setSigmaK(float K) { m_K = K; }

private:
	double kSigma(const Image32& img, float K = 3.0f, float eps = 0.01f, int n = 10);

public:
	template<typename T>
	Image8Vector generateMaps(const Image<T>& img);
};*/


class NoiseReduction : public Wavelet {
public:
	struct LayerParams {
		bool include = true;
		float bias = 0.0;

		bool enable = false;
		float threshold = 3.0;
		float amount = 1.0;
		int iterations = 1;
	};
private:
	class WaveletHist {
		std::vector<uint32_t> m_data;
		uint32_t m_count = 0;
		uint32_t max16 = Pixel<uint16_t>::max();

	public:
		WaveletHist(const Image32& img, int channel) {
			m_data.resize(max16 * 2 + 1, 0);

			for (float pix : image_channel(img,channel))
				m_data[pix * max16 + max16]++;

			m_count = img.totalPxCount();
		}

		WaveletHist(const Image32& img, int channel, float median) {
			m_data.resize(max16 + 1, 0);

			for (float pix : image_channel(img, channel))
				m_data[abs(pix - median) * max16]++;

			m_count = img.totalPxCount();
		}

		WaveletHist() = delete;

		float median()const {

			int occurrences = 0;
			int median1 = 0, median2 = 0;
			int medianlength = m_count / 2;

			for (int i = 0; i < m_data.size(); ++i) {
				occurrences += m_data[i];
				if (occurrences > medianlength) {
					median1 = i;
					median2 = i;

					break;
				}
				else if (occurrences == medianlength) {
					median1 = i;
					for (int j = i + 1; j < m_data.size(); j++) {
						if (m_data[j] > 0) {
							median2 = j;
							break;
						}
					}
					break;
				}
			}

			float med = (median1 + median2) / 2.0;

			med += float(medianlength - (occurrences - m_data[median1])) / m_data[med];

			//only for wavelet histogram median
			if (m_data.size() == 2 * max16 + 1)
				med -= Pixel<uint16_t>::max();

			med /= (Pixel<uint16_t>::max() - 1);

			return med;

		}
	};

	ScaleTransform m_transform = ScaleTransform::starlet;
	//bool m_linear_transform = false;
	int m_layers = 4;
	std::vector<LayerParams> m_params = std::vector<LayerParams>(m_layers + 1);

	//static float computeSigma(const Image32& img, int channel);

	//static void applyBias(Image32& img, float bias);
public:
	static float computeSigma(const Image32& img, int channel);

	typedef std::vector<LayerParams> ParametersVector;

	NoiseReduction() : Wavelet() {
		setScalingFuntion(Wavelet::ScalingFunction::linear_3);
	}

	std::vector<LayerParams>& params() { return m_params; }

	const LayerParams& parameter(int layer)const { return m_params[layer - 1]; }

	int layers()const { return m_layers; }

	void setLayers(int layers) { m_layers = layers; m_params.resize(layers + 1); }

	void includeLayer(int layer, bool include) { m_params[layer - 1].include = include; }

	void setBias(int layer, float bias) { m_params[layer - 1].bias = bias; }

	void enableNoiseReduction(int layer, bool enable) { m_params[layer - 1].enable = enable; }

	void setThreshold(int layer, float t) { m_params[layer - 1].threshold = t; }

	void setAmount(int layer, float a) { m_params[layer - 1].amount = a; }

	void setIterations(int layer, int i) { m_params[layer - 1].iterations = i; }

	ScaleTransform scaleTransform()const { return m_transform; }

	void setScaleTransform(ScaleTransform transform) { m_transform = transform; }
	//bool linearTransformEnabled()const { return m_linear_transform; }

	//void enableLinearTransform(bool enable) { m_linear_transform = enable; }

	template<typename T>
	void apply(Image<T>& img);
};



class NoiseReductionPreview : public Wavelet {

public:
	std::vector<Image32> m_wavelets;
	std::vector<std::vector<float>> m_sigmas;
	Image32 m_residual;
	const NoiseReduction* m_nr;

public:
	class NoiseReductionPreview(const NoiseReduction& nr) : m_nr(&nr) {}

	template<typename T>
	void generateWaveletLayers(const Image<T>& img);

	void generateImage(Image32& result)const;
};