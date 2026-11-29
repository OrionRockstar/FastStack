#pragma once

template<typename T>
class Pixel {
	Pixel() = delete;
};

template<>
class Pixel<double> {
public:
	static constexpr double max()noexcept { return 1.0f; }

	static constexpr double min()noexcept { return 0.0f; }

	static double toType(uint8_t pixel) {
		return pixel / 255.0;
	}

	static double toType(uint16_t pixel) {
		return pixel / 65535.0;
	}

	static double toType(float pixel) {
		return double(pixel);
	}

	static double toType(double pixel) {
		return pixel;
	}

	static void fromType(double a, uint8_t& pixel) {
		pixel = a * 255;
	}

	static void fromType(double a, uint16_t& pixel) {
		pixel = a * 65535;
	}

	static void fromType(double a, float& pixel) {
		pixel = float(a);
	}

	static void fromType(double a, double& pixel) {
		pixel = a;
	}
};

template<>
class Pixel<float> {
public:
	static constexpr float max()noexcept { return 1.0f; }

	static constexpr float min()noexcept { return 0.0f; }

	static float toType(uint8_t pixel) {
		return pixel / 255.0;
	}

	static float toType(uint16_t pixel) {
		return pixel / 65535.0;
	}

	static float toType(float pixel) {
		return pixel;
	}

	static float toType(double pixel) {
		return float(pixel);
	}

	static void fromType(float a, uint8_t& pixel) {
		pixel = a * 255;
	}

	static void fromType(float a, uint16_t& pixel) {
		pixel = a * 65535;
	}

	static void fromType(float a, float& pixel) {
		pixel = a;
	}

	static void fromType(float a, double& pixel) {
		pixel = double(a);
	}
};

template<>
class Pixel<uint16_t> {
public:
	static constexpr uint16_t max()noexcept { return 65535; }

	static constexpr uint16_t min() { return 0; }

	static uint16_t toType(uint8_t pixel) {
		return pixel * 257;
	}

	static uint16_t toType(uint16_t pixel) {
		return pixel;
	}

	static uint16_t toType(float pixel) {
		return pixel * 65535;
	}

	static uint16_t toType(double pixel) {
		return pixel * 65535;
	}

	static void fromType(uint16_t a, uint8_t& pixel) {
		pixel = a / 257;
	}

	static void fromType(uint16_t a, uint16_t& pixel) {
		pixel = a;
	}

	static void fromType(uint16_t a, float& pixel) {
		pixel = a / 65535.0f;
	}

	static void fromType(uint16_t a, double& pixel) {
		pixel = a / 65535.0;
	}
};

template<>
class Pixel<uint8_t> {
public:
	static constexpr uint8_t max()noexcept { return 255; }

	static constexpr uint8_t min()noexcept { return 0; }

	static uint8_t toType(uint8_t pixel) {
		return pixel;
	}

	static uint8_t toType(uint16_t pixel) {
		return pixel / 257;
	}

	static uint8_t toType(float pixel) {
		return pixel * 255.0f;
	}

	static uint8_t toType(double pixel) {
		return pixel * 255.0;
	}

	static void fromType(uint8_t a, uint8_t& pixel) {
		pixel = a;
	}

	static void fromType(uint8_t a, uint16_t& pixel) {
		pixel = a * 257;
	}

	static void fromType(uint8_t a, float& pixel) {
		pixel = a / 255.0f;
	}

	static void fromType(uint8_t a, double& pixel) {
		pixel = a / 255.0;
	}
};