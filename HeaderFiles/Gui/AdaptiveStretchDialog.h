#pragma once
#include "ProcessDialog.h"
#include "AdaptiveStretch.h"
#include <QChart>
#include <QLineSeries>
#include <QChartView>
#include <qvalueaxis.h>

class ChartDialog : public Dialog {

	QLineSeries* m_series = nullptr;
	QChart* m_chart = nullptr;
	QChartView* m_view = nullptr;

public:
	ChartDialog(QWidget* parent);

	void setCDFCurve(const AdaptiveStretch::CDFCurve& curve);
};


class AdaptiveStretchDialog : public ProcessDialog {

	Q_OBJECT

private:
	AdaptiveStretch m_as;

	DoubleLineEdit* m_noise_le;
	DoubleLineEdit* m_noise_coef_le;
	Slider* m_noise_coef_slider;
	SpinBox* m_noise_coef_exp;

	DoubleLineEdit* m_contrast_le;
	DoubleLineEdit* m_contrast_coef_le;
	Slider* m_contrast_coef_slider;
	SpinBox* m_contrast_coef_exp;

	QCheckBox* m_contrast_cb;

	IntLineEdit* m_curve_pts_le;

	AdaptiveStretch::CDFCurve m_cdf_curve;
	std::unique_ptr<ChartDialog> m_chart_dialog;
	//QLineSeries* m_series = nullptr;
	//QChart* m_graph = nullptr;
public:
	AdaptiveStretchDialog(Workspace* parent);

private:
	void addNoiseThresholdInputs();

	void connectNoiseInputs();

	void addContrastProtectionInputs();

	void connectContrastInputs();

	void resetDialog();

	void showPreview()override;

	void apply();

	void applyPreview();
};

