#include "pch.h"
#include "EdgeDetection.h"
#include "FastStack.h"
#include "RGBColorSpace.h"

template<typename T>
EdgeDetection::Gradient EdgeDetection::Sobel(const Image<T>& img, const Point& p) {
	float sumx = 0, sumy = 0;

	for (int j = -1, el = 0; j < 2; ++j) {
		for (int i = -1; i < 2; ++i, ++el) {
			float pixel = Pixel<float>::toType(img.at_mirrored(p.x() + i, p.y() + j));
			sumx += pixel * m_sobelx[el];
			sumy += pixel * m_sobely[el];
		}
	}

	return { sqrtf(sumx * sumx + sumy * sumy), atanf(sumy / sumx) };
}

template<typename T>
EdgeDetection::Gradient EdgeDetection::Scharr(const Image<T>& img, const const Point& p) {
	float sumx = 0, sumy = 0;

	for (int j = -1, el = 0; j < 2; ++j) {
		for (int i = -1; i < 2; ++i, ++el) {
			float pixel = Pixel<float>::toType(img.at_mirrored(p.x() + i, p.y() + j));
			sumx += pixel * m_scharrx[el];
			sumy += pixel * m_scharry[el];
		}
	}

	return { sqrtf(sumx * sumx + sumy * sumy), atanf(sumy / sumx) };
}

template<typename T>
EdgeDetection::Gradient EdgeDetection::Roberts_Cross(const Image<T>& img, const Point& p) {
	float sumx = 0, sumy = 0;

	float pixel = Pixel<float>::toType(img(p.x(), p.y()));
	sumx += pixel * m_robertsx[0];
	sumy += pixel * m_robertsy[0];

	pixel = Pixel<float>::toType(img.at_mirrored(p.x() + 1, p.y()));
	sumx += pixel * m_robertsx[1];
	sumy += pixel * m_robertsy[1];

	pixel = Pixel<float>::toType(img.at_mirrored(p.x(), p.y() + 1));
	sumx += pixel * m_robertsx[2];
	sumy += pixel * m_robertsy[2];

	pixel = Pixel<float>::toType(img.at_mirrored(p.x() + 1, p.y() + 1));
	sumx += pixel * m_robertsx[3];
	sumy += pixel * m_robertsy[3];

	return { sqrtf(sumx * sumx + sumy * sumy), atanf(sumy / sumx) };
}

template<typename T>
EdgeDetection::Gradient EdgeDetection::Prewitt(const Image<T>& img, const const Point& p) {
	float sumx = 0, sumy = 0;

	for (int j = -1, el = 0; j < 2; ++j) {
		for (int i = -1; i < 2; ++i, ++el) {
			float pixel = Pixel<float>::toType(img.at_mirrored(p.x() + i, p.y() + j));
			sumx += pixel * m_prewittx[el];
			sumy += pixel * m_prewitty[el];
		}
	}

	return { sqrtf(sumx * sumx + sumy * sumy), atanf(sumy / sumx) };
}

QString EdgeDetection::getOperator_qstring()const {

	QList<QString> l = { "Sobel_","Scharr_","Roberts_Cross_","Prewitt_" };

	return l[int(m_operator)];
}

template<typename T>
static void RGBtoGray(const Image<T>& src, Image<T>& dst) {
	src.copyTo(dst);
	dst.RGBtoGray();
}

template<typename T>
Image32 EdgeDetection::apply(const Image<T>& img) {

	auto gradient = [this](const Image<T>& img, const Point& p) {
		switch (m_operator) {
		case Operator::sobel: 
			return Sobel(img, p);
		
		case Operator::scharr: 
			return Scharr(img, p);
		
		case Operator::roberts_cross: 
			return Roberts_Cross(img, p);
		
		case Operator::prewitt: 
			return Prewitt(img, p);
		
		default:
			return EdgeDetection::Gradient(0,0);
		}
	};

	Image<float> g_mag(img.rows(), img.cols());
	Image<float> g_theta(img.rows(), img.cols());

//compute operator gradients and gradient direction
	if (img.channels() == 3) {
		Image<T> gray = img.createGrayscaleImage();

#pragma omp parallel for
		for (int y = 0; y < img.rows(); ++y) {
			for (int x = 0; x < img.cols(); ++x) {
				Gradient g = gradient(gray, { x,y });
				g_mag(x, y) = g.magnitude;
				g_theta(x, y) = g.theta;
			}
		}
	}

	else {
#pragma omp parallel for
		for (int y = 0; y < img.rows(); ++y) {
			for (int x = 0; x < img.cols(); ++x) {
				Gradient g = gradient(img, { x,y });
				g_mag(x, y) = g.magnitude;
				g_theta(x, y) = g.theta;
			}
		}
	}

	g_mag.normalize();

	float median = g_mag.computeMedian(0, true);

	float minVal = median;
	float maxVal = 3 * median;

	Image8 strong(img.rows(), img.cols());

	//identify sure edge pixels
#pragma omp parallel for
	for (int y = 0; y < img.rows(); ++y) {
		for (int x = 0; x < img.cols(); ++x) {
			float theta = g_theta(x, y);
			float a = g_mag.at(x + 1.5 * cos(theta), y + 1.5 * sin(theta));
			theta += std::numbers::pi;
			float b = g_mag.at(x + 1.5 * cos(theta), y + 1.5 * sin(theta));
			float g = g_mag(x, y);

			if (g > math::max(a, b)) {
				if (g > maxVal)
					strong(x, y) = 1;
				else if (minVal < g && g <= maxVal)
					0;
				else
					g_mag(x, y, 0) = 0;
			}
			else
				g_mag(x, y, 0) = 0;
		}
	}

	auto edgepixel = [&](int x, int y) {
		for (int j = -1; j < 2; ++j) 
			for (int i = -1; i < 2; ++i) 
				if (strong.at(x + i, y + j) == 1)
					return true;
		return false;
	};

	Image32 out(img.rows(), img.cols());

	//identify sure edge pixels cont.
#pragma omp parallel for
	for (int y = 0; y < img.rows(); ++y) {
		for (int x = 0; x < img.cols(); ++x) {
			float g = g_mag(x, y);

			if (g > maxVal)
				out(x, y) = g;

			else if (minVal < g && g <= maxVal) {
				if (edgepixel(x, y))
					out(x, y) = g;
				else
					out(x, y) = 0;
			}
			else
				out(x, y) = 0;
		}
	}

	return out;
}
template Image32 EdgeDetection::apply(const Image8&);
template Image32 EdgeDetection::apply(const Image16&);
template Image32 EdgeDetection::apply(const Image32&);
