#include "pch.h"
#include "SpecializedWidgets.h"
#include "Wavelet.h"
#include "Interpolator.h"

StarInputs::Threshold::Threshold(StarDetector& sd, QWidget* parent) : DoubleInput("Star signal threshold:   ", sd.K(), new DoubleValidator(0.0, 5.0, 2), parent, 20) {

	this->setSliderWidth(200);
	QString txt = "Sets K value of star threshold, defined as median + K * avg deviation.";
	this->lineEdit()->setToolTip(txt);

	auto func = [this, &sd]() { sd.setK(valuef()); };
	connect(this, &InputBase::actionTriggered, this, func);
	connect(this, &InputBase::editingFinished, this, func);
}

StarInputs::Roundness::Roundness(StarDetector& sd, QWidget* parent) : DoubleInput("Roundness threshold:   ", sd.roundness(), new DoubleValidator(0.01, 1.0, 2), parent, 100) {

	this->setSliderWidth(200);

	auto func = [this, &sd]() { sd.setRoundness(valuef()); };
	connect(this, &InputBase::actionTriggered, this, func);
	connect(this, &InputBase::editingFinished, this, func);
}

StarInputs::PSFCombo::PSFCombo(StarDetector& sd, QWidget* parent) : ComboBox(parent) {

	this->addItem("Gaussian", QVariant::fromValue(PSF::Type::gaussian));
	this->addItem("Moffat", QVariant::fromValue(PSF::Type::moffat));
	connect(this, &QComboBox::activated, this, [this, &sd](int) { sd.setPSF(currentPSF()); });
}



StarDetectionCollapsable::StarDetectionCollapsable(StarDetector& sd, QWidget* parent) : CollapsableWidget("Star Detection",false, parent) {

	setSectionHeight(130);
	setMinimumWidth(470);
	CollapsableWidget::setWidth(490);

	m_threshold_inp = new StarInputs::Threshold(sd, drawArea());
	m_threshold_inp->move(170, 10);

	m_roundness_inp = new StarInputs::Roundness(sd, drawArea());
	m_roundness_inp->move(170, 50);

	m_psf_combo = new StarInputs::PSFCombo(sd, drawArea());
	m_psf_combo->move(120, 90);
	addLabel(m_psf_combo, new QLabel("PSF:"));

	m_beta_sb = new DoubleSpinBox(sd.beta(), 1.0, 10.0, 2, drawArea());
	m_beta_sb->move(340, 90);
	m_beta_sb->setDisabled(true);
	addLabel(m_beta_sb, new QLabel("Beta:"));
	connect(m_psf_combo, &QComboBox::activated, this, [this]() { m_beta_sb->setEnabled((m_psf_combo->currentPSF() == PSF::Type::moffat)); });

	setWidth(490);
}

void StarDetectionCollapsable::setWidth(int w) {

	int old_width = width();
	CollapsableWidget::setWidth(w);

	QPoint dwp = { (width() - old_width) / 2,0 };

	for (auto child : drawArea()->children()) {
		QWidget* qw = dynamic_cast<QWidget*>(child);
		if (qw)
			qw->move(qw->pos() + dwp);
	}
	//m_threshold_inp->move(m_threshold_inp->pos() + dwp);
	//m_roundness_inp->move(m_roundness_inp->pos() + dwp);
	//m_psf_combo->move(m_psf_combo->pos() + dwp);
	//m_psf_label->move(m_psf_label->pos() + dwp);
	//m_beta_sb->move(m_beta_sb->pos() + dwp);
	//m_beta_label->move(m_beta_label->pos() + dwp);
}

void StarDetectionCollapsable::reset() {

	m_threshold_inp->reset();
	m_roundness_inp->reset();
	m_psf_combo->setCurrentIndex(0);
	m_beta_sb->setDisabled(true);
	m_beta_sb->setValue(10.0);
}



ScalingFunctionCombo::ScalingFunctionCombo(QWidget* parent) : ComboBox(parent) {

	using WSF = Wavelet::ScalingFunction;
	this->addItem("Linear Interpolation (3)", QVariant::fromValue(WSF::linear_3));
	this->addItem("B3 Spline (5)", QVariant::fromValue(WSF::b3spline_5));
	this->addItem("Small Scale (3)", QVariant::fromValue(WSF::smallscale3_3));
	this->addItem("Gaussian (5)", QVariant::fromValue(WSF::gaussian_5));
}



InterpolationComboBox::InterpolationComboBox(QWidget* parent) : ComboBox(parent) {

	using IT = Interpolator::Type;
	this->addItem("Nearest Neighbor", QVariant::fromValue(IT::nearest_neighbor));
	this->addItem("Bilinear", QVariant::fromValue(IT::bilinear));
	this->addItem("Bicubic Spline", QVariant::fromValue(IT::bicubic_spline));
	this->addItem("Bicubic B-Spline", QVariant::fromValue(IT::bicubic_b_spline));
	this->addItem("Cubic B-Spline", QVariant::fromValue(IT::cubic_b_spline));
	this->addItem("Catmull-Rom", QVariant::fromValue(IT::catmull_rom));
	this->addItem("Lanczos-3", QVariant::fromValue(IT::lanczos3));

	connect(this, &QComboBox::activated, this, [this](int index) { emit dataActivated(typeAt(index)); });
	setCurrentIndex(m_defualt_index);
}



InterpolationCollapsable::InterpolationCollapsable(Interpolator& interpolator, QWidget* parent) : CollapsableWidget("Interpolation", false, parent) {

	setSectionHeight(90);

	m_interpolation_combo = new InterpolationComboBox(drawArea());
	m_interpolation_combo->move(0.5 * drawArea()->width(), 10);
	addLabel(m_interpolation_combo, m_label = new QLabel("Interpolation Method:"));

	m_clamping_inp = new DoubleInput("Clamp Threshold:   ", 0.3, new DoubleValidator(0.0, 1.0, 2), drawArea(), 100);
	m_clamping_inp->move(0.45 * drawArea()->width(), 50);
	m_clamping_inp->setSliderWidth(200);
	auto clamp = [this, &interpolator]() { interpolator.setClampThreshold(m_clamping_inp->valuef()); };
	connect(m_clamping_inp, &InputBase::actionTriggered, this, clamp);
	connect(m_clamping_inp, &InputBase::editingFinished, this, clamp);
	connect(m_interpolation_combo, &QComboBox::activated, this, [this]() { 
		m_clamping_inp->setEnabled(Interpolator::isClampedType(m_interpolation_combo->currentType()));
		});
}

void InterpolationCollapsable::setWidth(int w) {

	int old_width = width();
	CollapsableWidget::setWidth(w);

	QPoint dwp = { (width() - old_width) / 2,0 };
	m_interpolation_combo->move(m_interpolation_combo->pos() + dwp);
	m_label->move(m_label->pos() + dwp);
}

void InterpolationCollapsable::reset() {

	m_interpolation_combo->reset();
	m_clamping_inp->reset();
}



void ImageComboBox::addImage(const ImageWindow8* iw) {

	if (iw) {
		this->addItem(iw->name(), QVariant::fromValue(iw));
		connect(iw, &ImageWindowBase::renamed, this, [this, iw](const QString& txt) {
			this->setItemText(this->findData(QVariant::fromValue(iw)), txt); });
	}
}

const Image8* ImageComboBox::currentImage() {
	if (currentData().isValid())
		return &currentData().value<ImageWindow8*>()->source();
	return nullptr;
}

const Image8* ImageComboBox::imageAt(int index) {
	if (itemData(index).isValid())
		return &itemData(index).value<ImageWindow8*>()->source();
	return nullptr;
}

int ImageComboBox::findImage(const Image8* img) {

	for (int i = 0; i < count(); ++i)
		if (img == imageAt(i))
			return i;

	return -1;
}

ImageWindow8* ImageComboBox::currentImageWindow() {
	return currentData().value<ImageWindow8*>();
}

ImageWindow8* ImageComboBox::imageWindowAt(int index) {
	return itemData(index).value<ImageWindow8*>();
}

int ImageComboBox::findImageWindow(ImageWindow8* iw) {

	for (int i = 0; i < count(); ++i)
		if (iw == imageWindowAt(i))
			return i;

	return -1;
}



StackingCollapsable::StackingCollapsable(ImageStacking& is, QWidget* parent) : m_is(&is), CollapsableWidget("Integration & Rejection", false, parent) {

	this->setWidth(520);
	this->setMinimumWidth(520);
	//385
	this->setSectionHeight(455);

	addIntegrationCombo();
	addRejectionCombo();
	addRejectionNormCombo();
	addOutputNormCombo();
	addInputs();
}

void StackingCollapsable::setWidth(int w)  {

	int old_width = width();
	CollapsableWidget::setWidth(w);

	QPoint dwp = { (width() - old_width) / 2,0 };

	for (auto child : drawArea()->children()) {
		QWidget* qw = dynamic_cast<QWidget*>(child);
		if (qw)
			qw->move(qw->pos() + dwp);
	}
}

void StackingCollapsable::reset() {

	m_integration_combo->setCurrentIndex(0);
	m_rejection_combo->setCurrentIndex(0);
	m_rejnorm_combo->setCurrentIndex(1);
	m_out_norm_combo->setCurrentIndex(0);

	m_perc_low_inp->reset();
	m_perc_high_inp->reset();
	m_sigma_low_inp->reset();
	m_sigma_high_inp->reset();
	m_linearfit_low_inp->reset();
	m_linearfit_high_inp->reset();

	m_rejection_combo->activated(0);
}

void StackingCollapsable::addIntegrationCombo() {

	using ISI = ImageStacking::Integration;

	m_integration_combo = new ComboBox(drawArea());
	m_integration_combo->move(200, 10);
	m_integration_combo->setWidth(combow_width);
	addLabel(m_integration_combo, new QLabel("Integration Method:"));
	m_integration_combo->addItem("Average", QVariant::fromValue(ISI::average));
	m_integration_combo->addItem("Median", QVariant::fromValue(ISI::median));
	m_integration_combo->addItem("Min", QVariant::fromValue(ISI::min));
	m_integration_combo->addItem("Max", QVariant::fromValue(ISI::max));

	connect(m_integration_combo, &QComboBox::currentIndexChanged, this, [this]() { m_is->setIntegrationMethod(m_integration_combo->currentData().value<ISI>()); });
}

void StackingCollapsable::addRejectionCombo() {

	using ISR = ImageStacking::Rejection;

	m_rejection_combo = new ComboBox(drawArea());
	m_rejection_combo->move(200, 50);
	m_rejection_combo->setWidth(combow_width);
	addLabel(m_rejection_combo, new QLabel("Rejection Method:"));
	m_rejection_combo->addItem("None", QVariant::fromValue(ISR::none));
	m_rejection_combo->addItem("Min/Max Clipping", QVariant::fromValue(ISR::min_max));
	m_rejection_combo->addItem("Percentile Clipping", QVariant::fromValue(ISR::percintile));
	m_rejection_combo->addItem("Sigma Clipping", QVariant::fromValue(ISR::sigma));
	m_rejection_combo->addItem("Winsorized Sigma Clipping", QVariant::fromValue(ISR::winsorized_sigma));
	m_rejection_combo->addItem("Averaged Sigma Clipping", QVariant::fromValue(ISR::averaged));
	m_rejection_combo->addItem("Linear Fit Clipping", QVariant::fromValue(ISR::linear_fit));

	connect(m_rejection_combo, &QComboBox::currentIndexChanged, this, [this](int index) {
		auto v = m_rejection_combo->itemData(index).value<ISR>();
		m_is->setRejectionMethod(v);
		emit rejectionEnabled(v != ISR::none);
		});
}

void StackingCollapsable::addRejectionNormCombo() {
	
	using ISRN = ImageStacking::RejectionNormalization;

	m_rejnorm_combo = new ComboBox(drawArea());
	m_rejnorm_combo->move(200, 90);
	m_rejnorm_combo->setWidth(combow_width);
	addLabel(m_rejnorm_combo, new QLabel("Rejection Normalization:"));
	m_rejnorm_combo->addItem("None", QVariant::fromValue(ISRN::none));
	m_rejnorm_combo->addItem("Scaling + Zero Offset", QVariant::fromValue(ISRN::scaling_zero_offset));
	m_rejnorm_combo->addItem("Flux Equalization", QVariant::fromValue(ISRN::flux_equalization));
	m_rejnorm_combo->setCurrentIndex(1);
	m_rejnorm_combo->setDisabled(true);
	connect(m_rejnorm_combo, &QComboBox::currentIndexChanged, this, [this]() { m_is->setRejectionNormalizationMethod(m_rejnorm_combo->currentData().value<ISRN>()); });
}

void StackingCollapsable::addOutputNormCombo() {

	using ISON = ImageStacking::OutputNormalization;

	m_out_norm_combo = new ComboBox(drawArea());
	m_out_norm_combo->move(200, 130);
	m_out_norm_combo->setWidth(combow_width);
	addLabel(m_out_norm_combo, new QLabel("OutputNormalization:"));
	m_out_norm_combo->addItem("None", QVariant::fromValue(ISON::none));
	m_out_norm_combo->addItem("Additive", QVariant::fromValue(ISON::additive));
	m_out_norm_combo->addItem("Multiplicative", QVariant::fromValue(ISON::multiplicative));
	m_out_norm_combo->addItem("Additive + Scaling", QVariant::fromValue(ISON::additive_scaling));
	m_out_norm_combo->addItem("Multiplicative + Scaling", QVariant::fromValue(ISON::multiplicative_scaling));
	m_out_norm_combo->setDisabled(true);
	connect(m_out_norm_combo, &QComboBox::currentIndexChanged, this, [this]() { m_is->setOutputNormalizationMethod(m_out_norm_combo->currentData().value<ISON>()); });
}

void StackingCollapsable::addInputs() {

	using ISR = ImageStacking::Rejection;

	m_minmax_low_sb = new SpinBox(m_is->minMaxLow(), 0, 99, drawArea());
	m_minmax_low_sb->move(200, 170);
	m_minmax_low_sb->resize(80, m_minmax_low_sb->height());
	addLabel(m_minmax_low_sb, new QLabel("Min/Max Low:"));
	m_minmax_low_sb->setDisabled(true);
	connect(m_minmax_low_sb, &QSpinBox::valueChanged, this, [this](int val) { m_is->setMinMaxLow(val); });

	m_minmax_high_sb = new SpinBox(m_is->minMaxHigh(), 0, 99, drawArea());
	m_minmax_high_sb->move(200, 205);
	m_minmax_high_sb->resize(80, m_minmax_high_sb->height());
	addLabel(m_minmax_high_sb, new QLabel("Min/Max High:"));
	m_minmax_high_sb->setDisabled(true);
	connect(m_minmax_high_sb, &QSpinBox::valueChanged, this, [this](int val) { m_is->setMinMaxHigh(val); });


	m_perc_low_inp = new DoubleInput("Percentile Low:   ", m_is->percentileLow(), new DoubleValidator(0.0, 1.0, 3), drawArea(), 100);
	m_perc_low_inp->move(200, 240);
	m_perc_low_inp->setSliderWidth(200);
	m_perc_low_inp->setEnabled(false);
	auto funca = [this]() { m_is->setPercentileLow(m_perc_low_inp->valuef()); };
	connect(m_perc_low_inp, &InputBase::actionTriggered, this, funca);
	connect(m_perc_low_inp, &InputBase::editingFinished, this, funca);

	m_perc_high_inp = new DoubleInput("Percentile High:   ", m_is->percentileHigh(), new DoubleValidator(0.0, 1.0, 3), drawArea(), 100);
	m_perc_high_inp->move(200, 275);
	m_perc_high_inp->setSliderWidth(200);
	m_perc_high_inp->setEnabled(false);
	auto funcb = [this]() { m_is->setPercentileHigh(m_perc_high_inp->valuef()); };
	connect(m_perc_high_inp, &InputBase::actionTriggered, this, funcb);
	connect(m_perc_high_inp, &InputBase::editingFinished, this, funcb);


	m_sigma_low_inp = new DoubleInput("Sigma Low:   ", m_is->sigmaLow(), new DoubleValidator(0.0, 10.0, 3), drawArea(), 10);
	m_sigma_low_inp->move(200, 310);
	m_sigma_low_inp->setSliderWidth(200);
	m_sigma_low_inp->setEnabled(false);
	auto funcc = [this]() { m_is->setSigmaLow(m_sigma_low_inp->valuef()); };
	connect(m_sigma_low_inp, &InputBase::actionTriggered, this, funcc);
	connect(m_sigma_low_inp, &InputBase::editingFinished, this, funcc);

	m_sigma_high_inp = new DoubleInput("Sigma High:   ", m_is->sigmaHigh(), new DoubleValidator(0.0, 10.0, 3), drawArea(), 10);
	m_sigma_high_inp->move(200, 345);
	m_sigma_high_inp->setSliderWidth(200);
	m_sigma_high_inp->setEnabled(false);
	auto funcd = [this]() { m_is->setSigmaHigh(m_sigma_high_inp->valuef()); };
	connect(m_sigma_high_inp, &InputBase::actionTriggered, this, funcd);
	connect(m_sigma_high_inp, &InputBase::editingFinished, this, funcd);


	m_linearfit_low_inp = new DoubleInput("Linear Fit Low:   ", m_is->linearFitLow(), new DoubleValidator(0.0, 10.0, 3), drawArea(), 10);
	m_linearfit_low_inp->move(200, 380);
	m_linearfit_low_inp->setSliderWidth(200);
	m_linearfit_low_inp->setEnabled(false);

	m_linearfit_high_inp = new DoubleInput("Linear Fit High:   ", m_is->linearFitHigh(), new DoubleValidator(0.0, 10.0, 3), drawArea(), 10);
	m_linearfit_high_inp->move(200, 415);
	m_linearfit_high_inp->setSliderWidth(200);
	m_linearfit_high_inp->setEnabled(false);

	auto onIndexChanged = [this](int) {

		auto v = m_rejection_combo->currentData().value<ISR>();

		m_rejnorm_combo->setEnabled(v != ISR::none);
		m_out_norm_combo->setEnabled(v != ISR::none);

		m_minmax_low_sb->setEnabled(v == ISR::min_max);
		m_minmax_high_sb->setEnabled(v == ISR::min_max);

		m_perc_low_inp->setEnabled(v == ISR::percintile);
		m_perc_high_inp->setEnabled(v == ISR::percintile);

		bool sig = v == ISR::sigma || v == ISR::winsorized_sigma || v == ISR::averaged;
		m_sigma_low_inp->setEnabled(sig);
		m_sigma_high_inp->setEnabled(sig);

		m_linearfit_low_inp->setEnabled(v == ISR::linear_fit);
		m_linearfit_high_inp->setEnabled(v == ISR::linear_fit);
		};

	connect(m_rejection_combo, &ComboBox::currentIndexChanged, this, onIndexChanged);
}