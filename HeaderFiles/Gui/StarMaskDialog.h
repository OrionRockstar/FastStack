#pragma once
#include "StarMask.h"
#include "CustomWidgets.h"
#include "ProcessDialog.h"
#include "SpecializedWidgets.h"

class StarMaskDialog : public ProcessDialog {
	Q_OBJECT
private:
	StarMask m_sm;

	StarInputs::Threshold* m_threshold_inp = nullptr;
	StarInputs::Roundness* m_roundness_inp = nullptr;
	StarInputs::PSFCombo* m_psf_combo = nullptr;

	DoubleInput* m_gblur_sigma_input = nullptr;

	DoubleSpinBox* m_beta_sb = nullptr;
	CheckBox* m_real_value_cb = nullptr;

public:
	StarMaskDialog(Workspace* parent);

private: 
signals:
	void image8(Image8 img, QString name);
	void image16(Image16 img, QString name);
	void imagef(Image32 img, QString name);

private:
	void addGaussianBlurInputs();

	void addPSFInputs();

	void resetDialog();

	void showPreview() {}

	void apply();
};