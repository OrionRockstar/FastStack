#include "pch.h"
#include "Wavelet.h"
#include "MorphologicalTransformation.h"
#include "GaussianFilter.h"


template<typename T>
Wavelet::Images::Images(const Image<T> src, bool to_grayscale) {

	src.copyTo(source);

	if (to_grayscale)
		source.toGrayscale();

	convolved = Image32(source.rows(), source.cols(), source.channels());
	wavelet = Image32(source.rows(), source.cols(), source.channels());
}

const std::vector<float>& Wavelet::scalingFunctionKernel(ScalingFunction sf)const {
	using enum ScalingFunction;

	switch (sf) {

	case linear_3:
		return linear;

	case smallscale3_3:
		return ss3_3;

	case b3spline_5:
		return b3;

	case gaussian_5:
		return g_5;

	default:
		return b3;
	}
}

void Wavelet::atrous(uint8_t layer, Images& images) {

	int _2i = pow(2, layer);

	const std::vector<float>& sfv = scalingFunctionKernel(m_scaling_func);

	float sfv_sum = 0;
	for (float v : sfv)
		sfv_sum += v;

	int left = -(int(sfv.size() - 1) / 2) * _2i;

	for (int ch = 0; ch < images.source.channels(); ++ch) {
#pragma omp parallel for
		for (int y = 0; y < images.source.rows(); ++y)
			for (int x = 0; x < images.source.cols(); ++x) {

				float sum = 0;

				for (int i = 0, d = left; i < sfv.size(); ++i, d += _2i)
					sum += images.source.at_replicated(x + d, y, ch) * sfv[i];

				images.wavelet(x, y, ch) = sum / sfv_sum;
			}

#pragma omp parallel for
		for (int y = 0; y < images.wavelet.rows(); ++y)
			for (int x = 0; x < images.wavelet.cols(); ++x) {

				float sum = 0;

				for (int i = 0, d = left; i < sfv.size(); ++i, d += _2i)
					sum += images.wavelet.at_replicated(x, y + d, ch) * sfv[i];

				images.convolved(x, y, ch) = sum / sfv_sum;
			}
	}

	for (int el = 0; el < images.source.totalPxCount(); ++el)
		images.wavelet[el] = images.source[el] - images.convolved[el];

	images.convolved.copyTo(images.source);
}

void Wavelet::gaussian(uint8_t layer, Images& images) {

	int _2i = (m_scaling_method == ScalingMethod::linear) ?  layer : pow(2, layer);

	images.source.copyTo(images.convolved);
	GaussianFilter gf;
	gf.setKernelDimension(2 * _2i + 1);
	gf.apply(images.convolved);

	for (int el = 0; el < images.source.totalPxCount(); ++el)
		images.wavelet[el] = images.source[el] - images.convolved[el];

	images.convolved.copyTo(images.source);
}

const int8_t getSign(float val) {
	return (val < 0) ? -1 : 1;
}

void Wavelet::MedianNoiseReduction(float threshold, float amount) {

	/*amount = fabsf(amount - 1);

	for (int ch = 0; ch < m_wavelet.channels(); ++ch) {

		WaveletHistogram histogram(m_wavelet, ch);
		float median = histogram.Median();
		histogram = WaveletHistogram(m_wavelet, ch, median);
		threshold *= histogram.MAD() / 0.6745;

		for (float& w : image_channel(m_wavelet, ch))
			w = (abs(w) < threshold) ? w * amount : w;

	}*/

}




template<typename T>
ImageVector<float> WaveletLayerCreator::generateWaveletLayers(const Image<T>& src) {

	std::vector<Image32> imgs;
	imgs.reserve(layers());

	Images images(src);

	for (int i = 0; i < layers(); ++i) {
		atrous(i, images);
		images.wavelet.normalize();
		imgs.push_back(images.wavelet);
	}

	if (m_residual)
		imgs.push_back(images.convolved);

	return imgs;
}
template std::vector<Image32> WaveletLayerCreator::generateWaveletLayers(const Image8&);
template std::vector<Image32> WaveletLayerCreator::generateWaveletLayers(const Image16&);
template std::vector<Image32> WaveletLayerCreator::generateWaveletLayers(const Image32&);





//only works on non-normalized wavelet images
/*double StructureMaps::kSigma(const Image32& img, float K, float eps, int n) {

	std::vector<float> pixels(img.totalPxCount());
	memcpy(&pixels[0], img.data(), img.totalPxCount() * sizeof(float));

	double s0 = 0;
	for (int it = 0; it < n; ++it) {

		if (pixels.size() < 2)
			return 0;

		double s = math::standardDeviation(pixels);

		if (1 + s == 1)
			return 0;
		if (eps > 0 && it > 1 && (s0 - s) / s0 < eps)
			return s;
		s0 = s;

		std::vector<float> other;
		other.reserve(pixels.size());

		double Ks = K * s;

		for (float val : pixels)
			if (abs(val) < Ks)
				other.emplace_back(val);

		std::swap(pixels, other);
	}

	return 0;
}

template<typename T>
Image8Vector StructureMaps::generateMaps(const Image<T>& img) {

	Image8Vector star_imgs;
	star_imgs.reserve(layers());

	Images images(img, true);

	auto& w = images.wavelet;

	for (int i = 0; i < layers(); ++i) {

		atrous(i, images);
		w.normalize();

		float median = w.computeMedian(0);
		float sigma = w.compute_nMAD(0);

		float threshold = median + m_K * sigma;

		Image8 bi_wavelet(img.rows(), img.cols());

		for (int el = 0; el < bi_wavelet.totalPxCount(); ++el)
			bi_wavelet[el] = (w[el] >= threshold) ? 1 : 0;

		star_imgs.emplace_back(std::move(bi_wavelet));
	}

	return star_imgs;
}
template Image8Vector StructureMaps::generateMaps(const Image8&);
template Image8Vector StructureMaps::generateMaps(const Image16&);
template Image8Vector StructureMaps::generateMaps(const Image32&);*/





static float softThreshold(float t, float val) {

	if (abs(val) <= t)
		return 0;
	else if (val > t)
		return val - t;
	else if (val < -t)
		return val + t;

	return val;
}

static void applyBias(Image32& img, float bias) {

	float m = (bias > 0) ? bias + 1 : 1 / (1 - bias);
	for (auto& pixel : img)
		pixel *= m;
}

float NoiseReduction::computeSigma(const Image32& img, int channel) {

	WaveletHist hist(img, channel);
	float med = hist.median();
	hist = WaveletHist(img, channel, med);
	return sqrt(2) * hist.median() / 0.6745;
}

template<typename T>
void NoiseReduction::apply(Image<T>& img) {

	int lnl = 0;//last needed layer

	for (int i = m_params.size() - 1; i >= 0; --i) {
		auto& p = m_params[i];
		if (p.include) {
			if (!p.include || p.enable || p.bias != 0.0f) {
				lnl = i + 1;
				break;
			}
		}
	}

	if (lnl == 0)
		return;

	Images images(img);
	auto& w = images.wavelet;

	Image32 accum(img.rows(), img.cols(), img.channels());

	for (int i = 0; i < layers(); ++i) {

		if (i == lnl)
			break;

		auto& params = m_params[i];

		if (m_transform == ScaleTransform::linear)
			gaussian(i, images);
		else
			atrous(i, images);

		if (params.include) {

			if (params.enable) {
				float amount = params.amount;
				float _amount = 1 - amount;

				for (int iter = 0; iter < params.iterations; ++iter) {
					for (int ch = 0; ch < w.channels(); ++ch) {

						float t = params.threshold * computeSigma(w, ch);
						for (auto& pixel : image_channel(w, ch))
							pixel = amount * softThreshold(t, pixel) + _amount * pixel;
					}
				}
			}

			if (params.bias != 0.0f)
				applyBias(w, params.bias);
			
			for (int el = 0; el < accum.totalPxCount(); ++el)
				accum[el] += w[el];
		}
	}

	if (m_params.back().include) {

		if (m_params.back().bias != 0.0f)
			applyBias(images.convolved, m_params.back().bias);

		for (int el = 0; el < accum.totalPxCount(); ++el)
			accum[el] += images.convolved[el];
	}

	accum.truncate(0,1);
	//accum.normalize();
	accum.copyTo(img);
}
template void NoiseReduction::apply(Image8&);
template void NoiseReduction::apply(Image16&);
template void NoiseReduction::apply(Image32&);





template<typename T>
void NoiseReductionPreview::generateWaveletLayers(const Image<T>& img) {

	m_wavelets.clear();
	m_wavelets.reserve(m_nr->layers());
	m_sigmas.clear();
	m_sigmas.reserve(m_nr->layers());

	Images images(img);
	auto& w = images.wavelet;

	for (int i = 0; i < m_nr->layers(); ++i) {

		if (m_nr->scaleTransform() == ScaleTransform::linear)
			gaussian(i, images);
		else
			atrous(i, images);

		std::vector<float> sigmas;
		for (int ch = 0; ch < w.channels(); ++ch)
			sigmas.push_back(NoiseReduction::computeSigma(w, ch));
		m_sigmas.push_back(sigmas);
		m_wavelets.push_back(w);
	}

	images.convolved.copyTo(m_residual);
}
template void NoiseReductionPreview::generateWaveletLayers(const Image8&);
template void NoiseReductionPreview::generateWaveletLayers(const Image16&);
template void NoiseReductionPreview::generateWaveletLayers(const Image32&);

void NoiseReductionPreview::generateImage(Image32& result)const {

	if (m_wavelets.size() != m_nr->layers())
		return;

	if (!result.isSameShape(m_residual)) 
		result = Image32(m_residual.rows(), m_residual.cols(), m_residual.channels());
	
	result.fillZero();

	for (int i = 0; i < m_nr->layers(); ++i) {

		const auto& params = m_nr->parameter(i + 1);
		auto& w = m_wavelets[i];

		if (params.include) {

			float m = (params.bias != 0.0f) ? ((params.bias > 0) ? params.bias + 1 : 1 / (1 - params.bias)) : 1.0f;

			if (params.enable) {

				float amount = params.amount;
				float _amount = 1 - amount;

				for (int iter = 0; iter < params.iterations; ++iter) {
					for (int ch = 0; ch < w.channels(); ++ch) {
						float t = params.threshold * m_sigmas[i][ch];
						for (int el = ch * w.pxCount(); el < (ch + 1) * w.pxCount(); ++el)
							result[el] += m * (amount * softThreshold(t, w[el]) + _amount * w[el]);
					}
				}
			}
			else
				for (int el = 0; el < w.totalPxCount(); ++el)
					result[el] += m * w[el];
		}
	}

	const auto& params = m_nr->parameter(m_wavelets.size());
	float m = (params.bias != 0.0f) ? ((params.bias > 0) ? params.bias + 1 : 1 / (1 - params.bias)) : 1.0f;
	for (int el = 0; el < m_residual.totalPxCount(); ++el)
		result[el] += m * m_residual[el];

	result.truncate(0, 1);
	//result.normalize();
}
