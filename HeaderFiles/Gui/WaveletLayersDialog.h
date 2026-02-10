#pragma once
#include "Wavelet.h"
#include "ProcessDialog.h"
#include "SpecializedWidgets.h"

class WaveletLayersDialog : public ProcessDialog {

	WaveletLayerCreator m_wavelet;

	SpinBox* m_layers_sb = nullptr;
	ScalingFunctionCombo* m_scaling_combo = nullptr;
	CheckBox* m_residual_cb = nullptr;

public:
	WaveletLayersDialog(Workspace* parent);

private:
	void resetDialog();

	void showPreview() {}

	void apply();
};