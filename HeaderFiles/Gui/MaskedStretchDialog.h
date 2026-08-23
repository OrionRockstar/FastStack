#pragma once
#include "ProcessDialog.h"
#include "MaskedStretch.h"

class MaskedStretchDialog : public ProcessDialog {

	MaskedStretch m_ms;

	DoubleInput* m_tgt_bkgd_input = nullptr;
	SpinBox* m_iter_sb = nullptr;
	ComboBox* m_color_mask_combo = nullptr;
	DoubleInput* m_low_clip_input = nullptr;
	DoubleInput* m_high_clip_input = nullptr;

public:
	MaskedStretchDialog(Workspace* parent);

	void apply()override;
};

