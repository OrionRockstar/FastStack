#pragma once
#include "Matrix.h"
#include "Star.h"

class Homography {

	static HomographyMatrix toHomography(const Matrix& hv);

	//random number vector generator
	static std::vector<int> RNVG(int max_num);

	static HomographyMatrix computeInitialHomography(const StarPairVector& spv);

	static HomographyMatrix computeFinalHomography(const StarPairVector& spv);

public:
	static HomographyMatrix computeHomography(const StarPairVector& starpairs);
};
