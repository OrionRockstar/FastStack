#include "pch.h"
#include "AdaptiveStretchDialog.h"
#include "FastStack.h"

using ASD = AdaptiveStretchDialog;

ChartDialog::ChartDialog(QWidget* parent) : Dialog(parent) {

	this->resizeDialog(420, 420);
	this->setTitle("CDF Curve");

	m_series = new QLineSeries();

	m_chart = new QChart();
	m_chart->addSeries(m_series);
	m_chart->legend()->hide();
	m_chart->setBackgroundRoundness(0);
	m_chart->setTheme(QChart::ChartThemeBlueCerulean);
	m_chart->setMargins({ 0,0,0,0 });
	m_chart->resize(420, 420);
	QPen pen(m_series->pen());
	pen.setWidthF(1.5);
	pen.setColor({0,169,0});
	m_series->setPen(pen);

	for (int i = 0; i < 2; ++i) {
		QValueAxis* axis = new QValueAxis();
		axis->setRange(0.0, 1.0);
		axis->setLabelFormat("%0.1f");
		axis->setTickCount(11);
		m_chart->addAxis(axis, ((i == 0) ? Qt::AlignBottom : Qt::AlignLeft));
	}

	QChartView* view = new QChartView(m_chart, drawArea());
	view->setBackgroundBrush(Qt::transparent);
	view->setRenderHints(QPainter::Antialiasing);

	this->show();
}

void ChartDialog::setCDFCurve(const AdaptiveStretch::CDFCurve& curve) {

	int w = m_chart->plotArea().width();
	int h = m_chart->plotArea().height();
	QList<QPointF> list(math::min<int>(w, curve.size()));
	int n = math::max<int>(curve.size() / w, 1);

	for (int i = 0; i < list.size(); ++i) 
		list[i] = QPointF(float(i) / list.size(), curve[i * n] / curve.max());
	
	m_series->replace(list);
}





ASD::AdaptiveStretchDialog(Workspace* parent) : ProcessDialog("AdaptiveStretch", QSize(650, 135), parent) {

	setTimerInterval(500);

	addNoiseThresholdInputs();
	addContrastProtectionInputs();

	m_curve_pts_le = new IntLineEdit(1000000, new IntValidator(100, 10'000'000), drawArea());
	//m_curve_pts_le->setFixedWidth(75);
	m_curve_pts_le->move(360, 90);
	addLabel(m_curve_pts_le, new QLabel("Maximum Curve Points:", drawArea()));
	connect(m_curve_pts_le, &QLineEdit::editingFinished, this, [this]() {
		m_as.setDataPoints(m_curve_pts_le->value());
		applytoPreview(); });

	this->show();
}

void ASD::addNoiseThresholdInputs() {

	int dy = 15;

	m_noise_le = new DoubleLineEdit(0.001, new DoubleValidator(0.0, 1.0, 6), drawArea());
	m_noise_le->setFixedWidth(85);
	m_noise_le->move(150, dy);
	addLabel(m_noise_le, new QLabel("Noise Threshold:", drawArea()));

	m_noise_coef_le = new DoubleLineEdit(1.0, new DoubleValidator(1.00, 9.99, 2), 4, drawArea());
	m_noise_coef_le->setFixedWidth(50);
	m_noise_coef_le->move(240, dy);

	m_noise_coef_slider = new Slider(drawArea());
	m_noise_coef_slider->setRange(100, 999);
	m_noise_coef_slider->setFixedWidth(250);
	m_noise_coef_le->addSlider(m_noise_coef_slider);


	m_noise_coef_exp = new SpinBox(drawArea());
	m_noise_coef_exp->setRange(-6, 0);
	m_noise_coef_exp->setValue(-3);
	m_noise_coef_exp->move(565, dy);

	connectNoiseInputs();
}

void ASD::connectNoiseInputs() {

	auto edited_noise = [this]() {

		double val = m_noise_le->value();

		int exp = floor(log10(val));
		double coef = val / pow(10, exp);
		m_noise_coef_exp->setValue(exp);
		m_noise_coef_le->setValue(coef);

		if (exp == 0)
			m_noise_coef_slider->setValue(0);
		else
			m_noise_coef_slider->setValue(coef * 100);

		m_as.setNoiseThreshold(val);
		applytoPreview();
	};
	connect(m_noise_le, &QLineEdit::editingFinished, this, edited_noise);

	auto edited_coef = [this]() {

		double val = m_noise_coef_le->value();

		m_noise_coef_slider->setValue(val * 100);

		val *= pow(10, m_noise_coef_exp->value());
		m_noise_le->setValue(val);

		m_as.setNoiseThreshold(val);
		applytoPreview();
	};
	connect(m_noise_coef_le, &QLineEdit::editingFinished, this, edited_coef);

	auto action = [this](int) {

		if (m_noise_coef_exp->value() == 0)
			return m_noise_coef_slider->setValue(0);

		double coef = m_noise_coef_slider->sliderPosition() / 100.0;

		m_noise_coef_le->setValue(coef);
		coef *= pow(10, m_noise_coef_exp->value());
		m_noise_le->setValue(coef);

		m_as.setNoiseThreshold(coef);
		startTimer();
	};
	connect(m_noise_coef_slider, &QSlider::actionTriggered, this, action);

	auto onValueChanged = [this](int val) {

		double coef = m_noise_coef_le->value();

		if (val == 0) {
			m_noise_coef_slider->setValue(0);
			m_noise_coef_le->setValue(coef = 1.0);
		}

		coef *= pow(10, val);
		m_noise_le->setValue(coef);

		m_as.setNoiseThreshold(coef);
		startTimer();
	};
	connect(m_noise_coef_exp, &QSpinBox::valueChanged, this, onValueChanged);
}

void ASD::addContrastProtectionInputs() {

	int dy = 55;

	m_contrast_le = new DoubleLineEdit(0.01, new DoubleValidator(0.0, 1.0, 6), drawArea());
	m_contrast_le->setFixedWidth(85);
	m_contrast_le->move(150, dy);
	addLabel(m_contrast_le, new QLabel("Contrast:", drawArea()));

	m_contrast_coef_le = new DoubleLineEdit(1.0, new DoubleValidator(1.00, 9.99, 2), 4, drawArea());
	m_contrast_coef_le->setFixedWidth(50);
	m_contrast_coef_le->move(240, dy);

	m_contrast_coef_slider = new Slider(drawArea());
	m_contrast_coef_slider->setRange(100, 999);
	m_contrast_coef_slider->setFixedWidth(250);
	m_contrast_coef_le->addSlider(m_contrast_coef_slider);

	m_contrast_coef_exp = new SpinBox(drawArea());
	m_contrast_coef_exp->move(565, dy);
	m_contrast_coef_exp->setRange(-6, 0);
	m_contrast_coef_exp->setValue(-2);

	m_contrast_cb = new QCheckBox(drawArea());
	m_contrast_cb->move(620, dy + 5);

	connectContrastInputs();
	m_contrast_cb->clicked(false);
}

void ASD::connectContrastInputs() {

	auto edited_contrast = [this]() {

		double val = m_contrast_le->value();

		int exp = floor(log10(val));
		double coef = val / pow(10, exp);
		m_contrast_coef_exp->setValue(exp);
		m_contrast_coef_le->setValue(coef);

		if (exp == 0)
			m_contrast_coef_slider->setValue(0);
		else
			m_contrast_coef_slider->setValue(coef * 100);

		m_as.setContrastThreshold(val);
		applytoPreview();
	};
	connect(m_contrast_le, &QLineEdit::editingFinished, this, edited_contrast);

	auto edited_coef = [this]() {

		double val = m_contrast_coef_le->value();

		m_contrast_coef_slider->setValue(val * 100);

		val *= pow(10, m_contrast_coef_exp->value());
		m_contrast_le->setValue(val);

		m_as.setContrastThreshold(val);
		applytoPreview();
	};
	connect(m_contrast_coef_le, &QLineEdit::editingFinished, this, edited_coef);

	auto action = [this](int) {

		if (m_contrast_coef_exp->value() == 0)
			return m_contrast_coef_slider->setValue(0);

		double coef = m_contrast_coef_slider->sliderPosition() / 100.0;

		m_contrast_coef_le->setValue(coef);
		coef *= pow(10, m_contrast_coef_exp->value());
		m_contrast_le->setValue(coef);

		m_as.setContrastThreshold(coef);
		startTimer();
	};
	connect(m_contrast_coef_slider, &QSlider::actionTriggered, this, action);

	auto onValueChanged = [this](int val) {

		double coef = m_contrast_coef_le->value();

		if (val == 0) {
			m_contrast_coef_slider->setValue(0);
			m_contrast_coef_le->setValue(coef = 1.0);
		}

		coef *= pow(10, val);
		m_contrast_le->setValue(coef);

		m_as.setContrastThreshold(coef);
		startTimer();
	};
	connect(m_contrast_coef_exp, &QSpinBox::valueChanged, this, onValueChanged);

	auto onClicked = [this](bool v) {

		m_contrast_le->setEnabled(v);
		m_contrast_coef_le->setEnabled(v);
		m_contrast_coef_slider->setEnabled(v);
		m_contrast_coef_exp->setEnabled(v);

		m_as.setContrastProtection(v);

		applytoPreview();
	};
	connect(m_contrast_cb, &QCheckBox::clicked, this, onClicked);
}

void ASD::resetDialog() {

	m_noise_coef_le->setValue(1.0);
	m_noise_coef_slider->setValue(0);
	m_noise_coef_exp->setValue(-3);
	m_noise_le->setValue(0.001);

	m_contrast_coef_le->setValue(1.0);
	m_contrast_coef_slider->setValue(0);
	m_contrast_coef_exp->setValue(-2);
	m_contrast_le->setValue(0.0001);

	m_contrast_cb->setChecked(false);
	m_contrast_cb->clicked(false);
}

void ASD::showPreview() {

	ProcessDialog::showPreview();

	if (m_chart_dialog == nullptr && preview()) {
		m_chart_dialog = std::make_unique<ChartDialog>(workspace());
		connect(m_chart_dialog.get(), &Dialog::windowClosed, this, [this]() { m_chart_dialog.reset(); });
		connect(preview(), &PreviewWindowBase::windowClosed, this, [this]() { m_chart_dialog.reset(); });
		m_chart_dialog->setCDFCurve(m_cdf_curve);
	}
}

void ASD::apply() {

	if (!workspace()->hasSubWindows())
		return;

	switch (currentImageType()) {
	case ImageType::UBYTE: 
		return currentImageWindow()->applyToSource(m_as, &AdaptiveStretch::apply);
	
	case ImageType::USHORT: 
		return currentImageWindow<uint16_t>()->applyToSource(m_as, &AdaptiveStretch::apply);
	
	case ImageType::FLOAT:
		return currentImageWindow<float>()->applyToSource(m_as, &AdaptiveStretch::apply);
	}
}

void ASD::applyPreview() {

	if (!isPreviewValid())
		return;

	connect(preview(), &PreviewWindowBase::windowUpdated, this, [this]() {
		if (m_chart_dialog)
			m_chart_dialog->setCDFCurve(m_cdf_curve); }, Qt::SingleShotConnection);

	switch (preview()->type()) {
	case ImageType::UBYTE: {
		auto p = preview();
		m_cdf_curve = m_as.computeCDF(p->imageWindow()->source());
		p->updatePreview(m_as, m_cdf_curve);
		break;
	}
	case ImageType::USHORT: {
		auto p = preview<uint16_t>();
		m_cdf_curve = m_as.computeCDF(p->imageWindow()->source());
		p->updatePreview(m_as, m_cdf_curve);
		break;
	}
	case ImageType::FLOAT: {
		auto p = preview<float>();
		m_cdf_curve = m_as.computeCDF(p->imageWindow()->source());
		p->updatePreview(m_as, m_cdf_curve);
	}
	}

	//if (m_chart_dialog)
		//m_chart_dialog->setCDFCurve(m_cdf_curve);
}