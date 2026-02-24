#pragma once
#include "ProcessDialog.h"
#include "Sharpen.h"

class SharpenDialog : public ProcessDialog {

	Sharpen m_sharpen;
	DoubleInput* m_radius_inp = nullptr;
	DoubleInput* m_threhsold_inp = nullptr;
	DoubleInput* m_amount_inp = nullptr;

public:
	SharpenDialog(Workspace* parent = nullptr);

private:
	void resetDialog()override;

	void apply()override;

	void applyPreview()override;
};

