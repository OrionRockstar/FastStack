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

protected:
	void atrous(uint8_t layer, Images& images)const;

	void gaussian(uint8_t layer, Images& images)const;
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
	std::vector<Image32> generateWaveletLayers(const Image<T>& src);
};





class NoiseReduction : public Wavelet {

	class WaveletHist {
		std::vector<uint32_t> m_data;
		uint32_t m_count = 0;
		uint32_t max16 = Pixel<uint16_t>::max();

	public:
		WaveletHist(const Image32& img, int channel);

		WaveletHist(const Image32& img, int channel, float median);

		WaveletHist() = delete;

		float median()const;
	};

public:
	struct LayerParams {
		bool include = true;
		float bias = 0.0;

		bool enable = false;
		float threshold = 3.0;
		float amount = 1.0;
		int iterations = 1;
	};
	typedef std::vector<LayerParams> ParametersVector;

private:
	ScaleTransform m_transform = ScaleTransform::starlet;
	int m_layers = 4;
	ParametersVector m_params = ParametersVector(m_layers + 1);

public:
	NoiseReduction() : Wavelet() {
		setScalingFuntion(Wavelet::ScalingFunction::linear_3);
	}

	static float computeSigma(const Image32& img, int channel);

	ParametersVector& params() { return m_params; }

	const LayerParams& parameter(int layer)const { return m_params[layer - 1]; }

	int layers()const { return m_layers; }

	void setLayers(int layers) { m_layers = layers; m_params.resize(layers + 1); }

	void includeLayer(int layer, bool include) { m_params[layer - 1].include = include; }

	void setBias(int layer, float bias) { m_params[layer - 1].bias = bias; }

	void enableNoiseReduction(int layer, bool enable) { m_params[layer - 1].enable = enable; }

	void setThreshold(int layer, float t) { m_params[layer - 1].threshold = t; }


	void setAmount(int layer, float a) { m_params[layer - 1].amount = a; }

	int iterations(int layer)const { return m_params[layer - 1].iterations; }

	void setIterations(int layer, int i) { m_params[layer - 1].iterations = i; }

	ScaleTransform scaleTransform()const { return m_transform; }

	void setScaleTransform(ScaleTransform transform) { m_transform = transform; }

	template<typename T>
	void apply(Image<T>& img)const;
};





class NoiseReductionPreview : public Wavelet {

public:
	std::vector<Image32> m_wavelets;
	std::vector<std::vector<float>> m_sigmas;
	Image32 m_residual;

	const NoiseReduction* m_nr;
	bool m_generating = false;
	Image32 m_result;
public:
	class NoiseReductionPreview(const NoiseReduction& nr) : m_nr(&nr) {}

	const Image32& resultImage()const { return m_result; }

	//automatically generates resulatant image
	template<typename T>
	void generateWaveletLayers(const Image<T>& src);

	void generateImage();
};