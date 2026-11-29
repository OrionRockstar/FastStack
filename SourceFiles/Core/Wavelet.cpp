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

void Wavelet::atrous(uint8_t layer, Images& images)const {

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

void Wavelet::gaussian(uint8_t layer, Images& images)const {

	int _2i = (m_scaling_method == ScalingMethod::linear) ?  layer : pow(2, layer);

	images.source.copyTo(images.convolved);
	GaussianFilter gf;
	gf.setKernelDimension(2 * _2i + 1);
	gf.apply(images.convolved);

	for (int el = 0; el < images.source.totalPxCount(); ++el)
		images.wavelet[el] = images.source[el] - images.convolved[el];

	images.convolved.copyTo(images.source);
}





template<typename T>
std::vector<Image32> WaveletLayerCreator::generateWaveletLayers(const Image<T>& src) {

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

NoiseReduction::WaveletHist::WaveletHist(const Image32& img, int channel) {

	m_data.resize(max16 * 2 + 1, 0);

	for (float pix : img.channel(channel))
		m_data[pix * max16 + max16]++;

	m_count = img.pxCount();
}

NoiseReduction::WaveletHist::WaveletHist(const Image32& img, int channel, float median) {

	m_data.resize(max16 + 1, 0);

	for (float pix : img.channel(channel))
		m_data[abs(pix - median) * max16]++;

	m_count = img.pxCount();
}

float NoiseReduction::WaveletHist::median()const {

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

float NoiseReduction::computeSigma(const Image32& img, int channel) {

	WaveletHist hist(img, channel);
	float med = hist.median();
	hist = WaveletHist(img, channel, med);
	return sqrt(2) * hist.median() / 0.6745;
}

template<typename T>
void NoiseReduction::apply(Image<T>& img)const {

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
						for (auto& pixel : w.channel(ch))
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
template void NoiseReduction::apply(Image8&)const;
template void NoiseReduction::apply(Image16&)const;
template void NoiseReduction::apply(Image32&)const;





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

	generateImage();
}
template void NoiseReductionPreview::generateWaveletLayers(const Image8&);
template void NoiseReductionPreview::generateWaveletLayers(const Image16&);
template void NoiseReductionPreview::generateWaveletLayers(const Image32&);

void NoiseReductionPreview::generateImage() {

	if (m_wavelets.size() != m_nr->layers())
		return;

	if (!m_result.isSameShape(m_residual)) 
		m_result = Image32(m_residual.rows(), m_residual.cols(), m_residual.channels());
	
	m_result.fillZero();

	for (int i = 0; i < m_nr->layers(); ++i) {

		const auto& params = m_nr->parameter(i + 1);
		auto& w = m_wavelets[i];

		if (params.include) {

			float m = (params.bias != 0.0f) ? ((params.bias > 0) ? params.bias + 1 : 1 / (1 - params.bias)) : 1.0f;

			if (params.enable) {

				float amount = params.amount;
				float _amount = 1 - amount;

				if (params.iterations > 1) {

					Image32 temp;
					w.copyTo(temp);

					for (int iter = 0; iter < params.iterations; ++iter) {
						for (int ch = 0; ch < w.channels(); ++ch) {
							float t = params.threshold * ((iter == 0) ? m_sigmas[i][ch] : NoiseReduction::computeSigma(temp, ch));
							int end = (ch + 1) * w.pxCount();
							for (int el = ch * w.pxCount(); el < end; ++el)
								temp[el] = m * (amount * softThreshold(t, temp[el]) + _amount * temp[el]);
						}
					}

					for (int el = 0; el < w.totalPxCount(); ++el)
						m_result[el] += m * temp[el];
				}
				else {
					for (int ch = 0; ch < w.channels(); ++ch) {
						float t = params.threshold * m_sigmas[i][ch];
						int end = (ch + 1) * w.pxCount();
						for (int el = ch * w.pxCount(); el < end; ++el)
							m_result[el] += m * (amount * softThreshold(t, w[el]) + _amount * w[el]);
					}
				}
			}
			else
				for (int el = 0; el < w.totalPxCount(); ++el)
					m_result[el] += m * w[el];
		}
	}

	const auto& params = m_nr->parameter(m_wavelets.size());
	float m = (params.bias != 0.0f) ? ((params.bias > 0) ? params.bias + 1 : 1 / (1 - params.bias)) : 1.0f;
	for (int el = 0; el < m_residual.totalPxCount(); ++el)
		m_result[el] += m * m_residual[el];

	m_result.truncate(0, 1);
	//result.normalize();
}
