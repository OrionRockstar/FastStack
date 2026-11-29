#include "pch.h"
#include "NoiseReductionDialog.h"
#include "QtConcurrent/qtconcurrentrun.h"



LayerTable::LayerTable(int rows, int cols, const NoiseReduction& nr,QWidget* parent) : m_nr(&nr), QTableWidget( rows, cols, parent) {

	QPalette pal(this->palette());
	pal.setBrush(QPalette::AlternateBase, QColor(69, 0, 128, 69));
	pal.setBrush(QPalette::Highlight, QColor(255, 0, 255, 69));
	this->setPalette(pal);

	this->setSelectionMode(QAbstractItemView::SingleSelection);
	this->setSelectionBehavior(QAbstractItemView::SelectRows);
	this->setEditTriggers(QAbstractItemView::NoEditTriggers);
	this->setShowGrid(false);
	this->setStyleSheet("QTableView::item { border-right: 1px solid rgba(0,0,0,69); }");
	this->setFocusPolicy(Qt::NoFocus);
	this->setHorizontalHeaderLabels({ "Layer", "Scale", "Parameters" });
	this->horizontalHeader()->setHighlightSections(false);
	this->verticalHeader()->hide();

	for (int c = 0; c < this->columnCount() - 1; ++c)
		this->setColumnWidth(c, 70);

	this->horizontalHeader()->setStretchLastSection(true);
	this->verticalHeader()->setDefaultSectionSize(24);
	this->setAlternatingRowColors(true);

	connect(this, &QTableWidget::cellClicked, this, [this](int r, int) { emit layerSelected(r + 1); });
}

void LayerTable::addLayersFrom(int layer) {

	for (int i = layer - 1; i < rowCount() - 1; ++i) {
		setCellWidget(i, 0, new CheckLabel(QString::number(i + 1)));
		setCellWidget(i, 1, new Label(""));
		setCellWidget(i, 2, new QLabel());
		connect(dynamic_cast<CheckLabel*>(cellWidget(i, 0))->checkCrossBox(), &CheckCrossBox::clicked, this, [this, i](bool v) { emit layerIncluded(i + 1, v); });
	}

	int r = rowCount() - 1;
	setCellWidget(r, 0, new CheckLabel("R"));
	setCellWidget(r, 1, new Label(""));
	setCellWidget(r, 2, new QLabel());
	connect(dynamic_cast<CheckLabel*>(cellWidget(r, 0))->checkCrossBox(), &CheckCrossBox::clicked, this, [this, r](bool v) { emit layerIncluded(r + 1, v); });

	updateScale();
}

void LayerTable::updateParameter(int layer) {
	//why only init hide when selecting
	dynamic_cast<QLabel*>(cellWidget(layer - 1, 2))->setText(paramaeterText(m_nr->parameter(layer)));
}

void LayerTable::includeLayer(int layer, bool include) {
	dynamic_cast<CheckLabel*>(cellWidget(layer - 1, 0))->checkCrossBox()->setChecked(include);
}

void LayerTable::updateScale() {
	for (int i = 0; i < rowCount(); ++i)
		dynamic_cast<Label*>(cellWidget(i, 1))->setText(QString::number(layerScale(i + 1)));
}

int LayerTable::layerScale(int layer)const {
	return (m_nr->scalingMethod() == Wavelet::ScalingMethod::dyadic) ? pow(2, layer - 1) : layer;
}





NoiseReductionDialog::NoiseReductionDialog(Workspace* parent) : ProcessDialog("Noise reduction", {400,650}, parent) {

	setTimerInterval(250);

	m_algo_combo = new ComboBox(drawArea());
	m_algo_combo->addItem("Starlet Transform",QVariant().fromValue(Wavelet::ScaleTransform::starlet));
	m_algo_combo->addItem("Linear Transform", QVariant().fromValue(Wavelet::ScaleTransform::linear));
	m_algo_combo->move(130, 10);
	m_algo_combo->resize(200, m_algo_combo->height());
	addLabel(m_algo_combo, new QLabel("Algorithm:"), 2);

	m_scale_bg = new QButtonGroup(drawArea());
	m_scale_bg->setExclusive(true);
	RadioButton* rb = new RadioButton(drawArea());
	m_scale_bg->addButton(rb,1);
	rb->move(60, 55);
	rb->setChecked(true);
	addLabel(rb, new QLabel("Dyadic:"), 1);
	rb = new RadioButton(drawArea());
	m_scale_bg->addButton(rb,2);
	rb->move(140, 55);
	rb->setDisabled(true);
	addLabel(rb, new QLabel("Linear:"), 1);
	connect(m_algo_combo, &QComboBox::currentIndexChanged, this, [this](int index) { 
		using ST = Wavelet::ScaleTransform;
		switch (m_algo_combo->itemData(index).value<ST>()) {
		case ST::starlet:
			m_nr.setScaleTransform(ST::starlet);
			m_scale_bg->button(1)->setChecked(true);
			m_scale_bg->button(2)->setDisabled(true);
			break;
		case ST::linear:
			m_nr.setScaleTransform(ST::linear);
			m_scale_bg->button(2)->setEnabled(true);
			break;
		} 
		m_layers->updateScale();
		generatePreviewLayers();
		});
	connect(m_scale_bg, &QButtonGroup::idClicked, this, [this](int id) {
		if (id == 1) 
			m_nr.setScalingMethod(Wavelet::ScalingMethod::dyadic);
		else
			m_nr.setScalingMethod(Wavelet::ScalingMethod::linear);

		m_layers->updateScale();
		generatePreviewLayers();
		});


	m_scaling_combo = new ScalingFunctionCombo(drawArea());
	m_scaling_combo->move(170, 90);
	addLabel(m_scaling_combo, new QLabel("Scaling Function:"),2);
	connect(m_scaling_combo, &QComboBox::currentIndexChanged, this, [this](int) { m_nr.setScalingFuntion(m_scaling_combo->currentData().value<Wavelet::ScalingFunction>()); applytoPreview(); });

	m_layers_combo = new ComboBox(drawArea());
	m_layers_combo->move(310, 50);
	addLabel(m_layers_combo, new QLabel("Layers:"), 2);
	for (int i = 1; i <= 10; ++i)
		m_layers_combo->addItem(QString::number(i), i);
	m_layers_combo->setCurrentIndex(3);

	m_layers = new LayerTable(5, 3, m_nr, drawArea());
	m_layers->setGeometry(5, 130, 390, 250);
	connect(m_layers, &LayerTable::layerSelected, this, [this](int layer) {	
		m_current_layer = layer;
		auto param = m_nr.params()[layer - 1];

		m_detail_layer_cw->setChecked(param.include);
		m_bias->setValue(param.bias);

		m_noise_red_cw->setChecked(param.enable);

		//residual layer
		if (m_nr.params().size() == layer)
			m_noise_red_cw->enableItems(false);
		else
			m_noise_red_cw->enableItems(param.include);

		m_nr_threshold->setValue(param.threshold);
		m_nr_amount->setValue(param.amount);
		m_nr_iterations->setValue(param.iterations);
		});
	connect(m_layers, &LayerTable::layerIncluded, this, [this](int layer, bool v) { 
		m_nr.params()[layer - 1].include = v; 
		if (layer == m_current_layer) {
			m_detail_layer_cw->setChecked(v);
			m_noise_red_cw->enableItems(v);
		}
		applytoPreview(); });
	connect(m_layers_combo, &QComboBox::currentIndexChanged, this, [this](int index) {

		int v = m_layers_combo->currentData().toInt();
		int old_count = m_layers->rowCount();

		m_layers->setRowCount(v + 1);
		m_layers->addLayersFrom(old_count);

		m_nr.params().pop_back();
		if (m_layers->rowCount() < old_count)
			m_nr.params().pop_back();

		m_nr.setLayers(v);

		m_layers->setCurrentCell(0, 0);
		m_layers->layerSelected(1);

		generatePreviewLayers();
		});

	m_layers->addLayersFrom(1);
	m_layers->setCurrentCell(0, 0);

	///
	connect(this, &NoiseReductionDialog::previewRemoved, this, [this]() { m_curent_source = nullptr; });

	addDetailLayer();
	addNoiseReduction();
	this->show();
}

void NoiseReductionDialog::addDetailLayer() {

	m_detail_layer_cw = new CollapsableWidget("Detail Layer", true, drawArea());
	m_detail_layer_cw->move(5, 390);
	
	m_detail_layer_cw->setWidth(drawArea()->width() - 10);
	m_detail_layer_cw->setSectionHeight(50);
	connectCollapsableWidget(m_detail_layer_cw);
	connect(m_detail_layer_cw, &CollapsableWidget::clicked, this, [this](bool v) { m_nr.includeLayer(currentLayer(), v); m_layers->includeLayer(currentLayer(), v); applytoPreview(); });

	m_bias = new DoubleInput("Bias:  ", 0.0, new DoubleValidator(-1.0, 15.0, 3), m_detail_layer_cw->drawArea(), 10);
	m_bias->move(85, 10);
	m_bias->setSliderWidth(200);
	auto b = [this]() { m_nr.setBias(currentLayer(), m_bias->valuef()); updateParameter(); };
	connect(m_bias, &DoubleInput::actionTriggered, this, [this, b]() { b(); startTimer(); });
	connect(m_bias, &DoubleInput::editingFinished, this, [this, b]() { b(); applytoPreview(); });
}

void NoiseReductionDialog::addNoiseReduction() {

	m_noise_red_cw = new CollapsableWidget("Noise Reduction", true, drawArea());
	m_noise_red_cw->move(5, 480);
	m_noise_red_cw->setWidth(drawArea()->width() - 10);
	m_noise_red_cw->setSectionHeight(130);
	connectCollapsableWidget(m_noise_red_cw);
	connect(m_detail_layer_cw, &CollapsableWidget::toggled, m_noise_red_cw, &CollapsableWidget::enableItems);
	connect(m_noise_red_cw, &CollapsableWidget::toggled, this, [this](bool v) { m_nr.enableNoiseReduction(currentLayer(), v); updateParameter(); applytoPreview(); });

	auto da = m_noise_red_cw->drawArea();
	m_nr_threshold = new DoubleInput("Threshold:  ", 3.0, new DoubleValidator(0, 30.0, 2), da, 2);
	m_nr_threshold->move(85, 10);
	m_nr_threshold->setSliderWidth(200);
	auto t = [this]() { m_nr.setThreshold(currentLayer(), m_nr_threshold->valuef()); updateParameter(); };
	connect(m_nr_threshold, &DoubleInput::actionTriggered, this, [this, t]() { t(); startTimer(); });
	connect(m_nr_threshold, &DoubleInput::editingFinished, this, [this, t]() { t(); applytoPreview(); });

	m_nr_amount = new DoubleInput("Amount:  ", 1.0, new DoubleValidator(0, 1.0, 2), da, 100);
	m_nr_amount->move(85, 50);
	m_nr_amount->setSliderWidth(200);
	auto a = [this]() { m_nr.setAmount(currentLayer(), m_nr_amount->valuef()); updateParameter(); };
	connect(m_nr_amount, &DoubleInput::actionTriggered, this, [this, a]() { a(); startTimer(); });
	connect(m_nr_amount, &DoubleInput::editingFinished, this, [this, a]() { a(); applytoPreview(); });

	m_nr_iterations = new SpinBox(1, 1, 10, da);
	m_nr_iterations->move(185, 90);
	m_nr_iterations->addLabel(new QLabel("Iterations:  ", da));
	m_nr_iterations->setFixedWidth(60);
	connect(m_nr_iterations, &SpinBox::valueChanged, this, [this](int i) { m_nr.setIterations(currentLayer(), i); updateParameter(); startTimer(); });

	m_noise_red_cw->setChecked(false);
}

void NoiseReductionDialog::generatePreviewLayers() {

	if (m_curent_source == nullptr)
		return;

	drawArea()->setDisabled(true);

	switch (m_curent_source->type()) {

	case ImageType::UBYTE:
		m_thread = QThread::create(&NoiseReductionPreview::generateWaveletLayers<uint8_t>, m_nrp.get(), *m_curent_source);
		break;

	case ImageType::USHORT:
		m_thread = QThread::create(&NoiseReductionPreview::generateWaveletLayers<uint16_t>, m_nrp.get(), *reinterpret_cast<const Image16*>(m_curent_source));
		break;

	case ImageType::FLOAT:		
		m_thread = QThread::create(&NoiseReductionPreview::generateWaveletLayers<float>, m_nrp.get(), * reinterpret_cast<const Image32*>(m_curent_source));
		break;
	}

	connect(m_thread, &QThread::finished, this, [this]() { drawArea()->setEnabled(true); onAction(); });

	m_thread->start();
}

void NoiseReductionDialog::onPreviewClose() {
	if (m_thread && !m_thread->isFinished())
		return QTimer::singleShot(100, this, &NoiseReductionDialog::onPreviewClose);
	m_nrp.reset();
	m_curent_source = nullptr;
}

void NoiseReductionDialog::onAction() {

	generate_image = false;
	applytoPreview();
	generate_image = true;
}

void NoiseReductionDialog::connectZoomWindow() {

	auto ptr = imageRecast<>(workspace()->currentSubWindow()->widget());
	if (ptr->preview())
		if (ptr->preview()->processType() == name())
			if (ptr->zoomWindow())
				ptr->zoomWindow()->connectZoomWindow(this, reinterpret_cast<void(ProcessDialog::*)()>(&NoiseReductionDialog::onAction));
}

void NoiseReductionDialog::onZoomWindowCreated() {
	NoiseReductionDialog::connectZoomWindow();
	onAction();
}

void NoiseReductionDialog::onZoomWindowClosed() {
	onAction();
}

void NoiseReductionDialog::resetDialog() {

	m_nr = NoiseReduction();
	m_detail_layer_cw->setChecked(true);
	m_bias->reset();
	m_layers->setCurrentCell(0,0);

	m_noise_red_cw->setChecked(false);
	m_nr_threshold->reset();
	m_nr_amount->reset();
	m_current_layer = 1;
	m_nr_iterations->setValue(m_nr.iterations(m_current_layer));

	m_algo_combo->setCurrentIndex(m_algo_combo->findData(QVariant::fromValue(m_nr.scaleTransform())));
	m_layers_combo->setCurrentIndex(m_layers_combo->findData(m_nr.layers()));
	m_scaling_combo->findFunction(m_nr.scalingFuntion());
	m_scale_bg->button(1)->setChecked(true);
	for (int i = 0; i < m_layers->rowCount(); ++i)
		m_layers->includeLayer(i + 1, true);
}

void NoiseReductionDialog::showPreview() {

	if (!workspace()->hasSubWindows())
		return;

	if (m_nrp == nullptr)
		m_nrp = std::make_unique<NoiseReductionPreview>(m_nr);

	if (&currentImageWindow()->source() == m_curent_source)
		return;

	m_curent_source = &currentImageWindow()->source();

	generatePreviewLayers();
	connect(m_thread, &QThread::finished, this, [this]() {
		ProcessDialog::showPreview();
		connect(preview(), &PreviewWindowBase::windowClosed, this, &NoiseReductionDialog::onPreviewClose);
		});
}

void NoiseReductionDialog::apply() {

	if (!workspace()->hasSubWindows())
		return;

	switch (currentImageType()) {
	case ImageType::UBYTE:
		currentImageWindow()->applyToSource(m_nr, &NoiseReduction::apply);
		break;

	case ImageType::USHORT:
		currentImageWindow<uint16_t>()->applyToSource(m_nr, &NoiseReduction::apply);
		break;

	case ImageType::FLOAT: 
		currentImageWindow<float>()->applyToSource(m_nr, &NoiseReduction::apply);
		break;
	}
}

void NoiseReductionDialog::applyPreview() {

	if (!isPreviewValid())
		return;

	auto func = [this]() {

		switch (preview()->type()) {
		case ImageType::UBYTE:
			return preview()->updatePreview(*m_nrp.get());

		case ImageType::USHORT:
			return preview<uint16_t>()->updatePreview(*m_nrp.get());

		case ImageType::FLOAT:
			return preview<float>()->updatePreview(*m_nrp.get());
		}
		};

	if (generate_image || !m_nrp->resultImage().exists()) {
		m_thread = QThread::create(&NoiseReductionPreview::generateImage, m_nrp.get());
		connect(m_thread, &QThread::finished, this, func);
		m_thread->start();
	}
	else
		func();

}