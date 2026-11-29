#pragma once
#include "ProcessDialog.h"
#include "EdgeDetection.h"

class EdgeDetectionDialog : public ProcessDialog {

	EdgeDetection m_ed;
	QButtonGroup* m_operator_bg;

public:
	EdgeDetectionDialog(Workspace* paerent);

	void resetDialog() {
		m_ed.setOperator(EdgeDetection::Operator::sobel);
		m_operator_bg->button(int(EdgeDetection::Operator::sobel))->setChecked(true);
	}

	void showPreview() {}

	void apply();
};