#pragma once
#include "StarMask.h"
#include "CustomWidgets.h"
#include "ProcessDialog.h"
#include "SpecializedWidgets.h"

class StarMaskDialog : public ProcessDialog {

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
	void addGaussianBlurInputs();

	void addPSFInputs();

	void resetDialog();

	void showPreview() {}

	void apply();
};