#pragma once
#include "CustomWidgets.h"
#include "StarDetector.h"
#include "Interpolator.h"
#include "ImageWindow.h"
#include "Star.h"
#include "Matrix.h"
#include "ImageStacking.h"
#include "Wavelet.h"


namespace StarInputs {

	struct Threshold : DoubleInput {

		Threshold(StarDetector& sd, QWidget* parent = nullptr);
	};

	struct Roundness : DoubleInput {

		Roundness(StarDetector& sd, QWidget* parent = nullptr);
	};

	struct PSFCombo : ComboBox {

		PSFCombo(StarDetector& sd, QWidget* parent = nullptr);

		PSF::Type currentPSF()const { return currentData().value<PSF::Type>(); }
	};
}



class StarDetectionCollapsable : public CollapsableWidget {

	StarInputs::Threshold* m_threshold_inp = nullptr;
	StarInputs::Roundness* m_roundness_inp = nullptr;
	//QLabel* m_psf_label = nullptr;
	StarInputs::PSFCombo* m_psf_combo = nullptr;
	//QLabel* m_beta_label = nullptr;
	DoubleSpinBox* m_beta_sb = nullptr;

	using CollapsableWidget::setSectionHeight;
public:
	StarDetectionCollapsable(StarDetector& sd, QWidget* parent = nullptr);

	void setWidth(int w) override;

	void reset();
};


struct ScalingFunctionCombo : ComboBox {

	ScalingFunctionCombo(QWidget* parent = nullptr);

	int findFunction(Wavelet::ScalingFunction sf) {
		return findData(QVariant().fromValue(sf));
	}

	Wavelet::ScalingFunction currentFunction()const {
		return currentData().value<Wavelet::ScalingFunction>();
	}
};





class InterpolationComboBox : public ComboBox {
	Q_OBJECT

private:
	int m_defualt_index = 2;

public:
	InterpolationComboBox(QWidget* parent = nullptr);

	Interpolator::Type typeAt(int index)const { return itemData(index).value<Interpolator::Type>(); }

	Interpolator::Type currentType()const { return currentData().value<Interpolator::Type>(); }

	void reset() { setCurrentIndex(m_defualt_index); }

signals:
	void dataActivated(Interpolator::Type type);
};



class InterpolationCollapsable : public CollapsableWidget {

	QLabel* m_label = nullptr;
	InterpolationComboBox* m_interpolation_combo = nullptr;
	DoubleInput* m_clamping_inp = nullptr;

	using CollapsableWidget::setSectionHeight;
public:
	InterpolationCollapsable(Interpolator& interpolator, QWidget* parent = nullptr);

	void setWidth(int w) override;

	void reset();
};




class ImageComboBox : public ComboBox {

public:
	ImageComboBox(QWidget* parent = nullptr) : ComboBox(parent) { this->addItem("No Image Selected"); }

	void addImage(const ImageWindow8* iw);

	const Image8* currentImage();

	const Image8* imageAt(int index);

	int findImage(const Image8* img);

	ImageWindow8* currentImageWindow();

	ImageWindow8* imageWindowAt(int index);

	int findImageWindow(ImageWindow8* img);
};



class StackingCollapsable : public CollapsableWidget {
	Q_OBJECT

private:
	ImageStacking* m_is;

	int combow_width = 225;
	ComboBox* m_integration_combo = nullptr;
	ComboBox* m_rejection_combo = nullptr;
	ComboBox* m_rejnorm_combo = nullptr;
	ComboBox* m_out_norm_combo = nullptr;

	SpinBox* m_minmax_low_sb = nullptr;
	SpinBox* m_minmax_high_sb = nullptr;

	DoubleInput* m_perc_low_inp = nullptr;
	DoubleInput* m_perc_high_inp = nullptr;

	DoubleInput* m_sigma_low_inp = nullptr;
	DoubleInput* m_sigma_high_inp = nullptr;

	DoubleInput* m_linearfit_low_inp = nullptr;
	DoubleInput* m_linearfit_high_inp = nullptr;
	using CollapsableWidget::setSectionHeight;
public:
	StackingCollapsable(ImageStacking& is, QWidget* parent = nullptr);

	void setWidth(int w) override;

	void reset();

signals:
	void rejectionEnabled(bool enabled);

private:
	void addIntegrationCombo();

	void addRejectionCombo();

	void addRejectionNormCombo();

	void addOutputNormCombo();

	void addInputs();
};