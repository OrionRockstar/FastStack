#include "pch.h"
#include "MorphologicalTransformationDialog.h"
#include "FastStack.h"



MorphologicalKernelScene::MorphologicalKernelScene(MorphologicalTransformation& mt, QRect rect) {

	//this->setBackgroundBrush(QColor(19, 19, 19));
	this->setBackgroundBrush(QColor(96, 96, 96));
	this->setSceneRect(rect);

	m_mt = &mt;

	drawElements();
}

void MorphologicalKernelScene::drawElements() {
	this->clear();

	double el_dim = width() / m_mt->kernelDimension();

	int el = 0;
	for (double y = 0; y < height() - 1; y += el_dim) {
		for (double x = 0; x < width() - 1; x += el_dim, ++el) {
			bool val = m_mt->kernelMaskAt(el);
			addRect(x, y, el_dim, el_dim, m_pens[val], m_brushes[val])->setZValue(el);
		}
	}
	m_items = items(Qt::AscendingOrder);
}

void MorphologicalKernelScene::recolorElements() {

	for (int i = 0; i < m_mt->kernelSize(); ++i) {
		QGraphicsRectItem* rect = reinterpret_cast<QGraphicsRectItem*>(m_items[i]);
		bool val = m_mt->kernelMaskAt(i);
		rect->setBrush(m_brushes[val]);
		rect->setPen(m_pens[val]);
	}

}

void MorphologicalKernelScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {

	if (event->buttons() == Qt::LeftButton) {

		auto item = itemAt(event->scenePos(), QTransform());
		for (int i = 0; i < m_mt->kernelSize(); ++i) {
			if (item == m_items[i]) {
				if (m_mt->kernelMaskAt(i)) {
					m_mt->setKernelMaskAt(i, false);
					QGraphicsRectItem* rect = reinterpret_cast<QGraphicsRectItem*>(item);
					rect->setBrush(m_brushes[false]);
					rect->setPen(m_pens[false]);
				}
				else {
					m_mt->setKernelMaskAt(i, true);
					QGraphicsRectItem* rect = reinterpret_cast<QGraphicsRectItem*>(item);
					rect->setBrush(m_brushes[true]);
					rect->setPen(m_pens[true]);
				}
			}
		}
	}
}





using MT = MorphologicalTransformation;
using MTD = MorphologicalTransformationDialog;

MTD::MorphologicalTransformationDialog(Workspace* parent) : ProcessDialog("MorphologicalTransformation", QSize(310, 465), parent, false) {

	addKernelScene();
	addKernelSizeCombo();

	addKernelPB();
	addFilterSelectionCombo();
	addInputs();

	this->show();
}


void MTD::setMask_true() {
	m_mt.setMask_All(true);
	m_mks->recolorElements();
}

void MTD::setMask_false() {
	m_mt.setMask_All(false);
	m_mks->recolorElements();
}

void MTD::setMask_Circular() {
	m_mt.setMask_Circular();
	m_mks->recolorElements();
}

void MTD::setMask_Diamond() {
	m_mt.setMask_Diamond();
	m_mks->recolorElements();
}

void MTD::invertMask() {
	m_mt.invertMask();
	m_mks->recolorElements();
}

void MTD::rotateMask() {
	m_mt.rotateMask();
	m_mks->recolorElements();
}


void MTD::addKernelPB() {

	QSize size = QSize(25, 25);
	int x = 15, dx = 30, dy = 310;

	PushButton* all_true = new PushButton("1", drawArea());
	all_true->resize(size);
	all_true->move(x, dy);
	all_true->setToolTip("Set all elements to true");
	connect(all_true, &QPushButton::pressed, this, &MTD::setMask_true);

	PushButton* all_false = new PushButton("0", drawArea());
	all_false->resize(size);
	all_false->move(x += dx, dy);
	all_false->setToolTip("Set all elements to false");
	connect(all_false, &QPushButton::pressed, this, &MTD::setMask_false);


	PushButton* circular = new PushButton("C", drawArea());
	//circular->setIcon(Qt::SP_)
	circular->resize(size);
	circular->move(x += dx, dy);
	circular->setToolTip("Circular Kernel");
	connect(circular, &QPushButton::pressed, this, &MTD::setMask_Circular);


	x = 15;
	dy += 35;
	PushButton* diamond = new PushButton("D", drawArea());
	diamond->resize(size);
	diamond->move(x, dy);
	diamond->setToolTip("Diamond Kernel");
	connect(diamond, &QPushButton::pressed, this, &MTD::setMask_Diamond);


	PushButton* invert = new PushButton("I", drawArea());
	invert->resize(size);
	invert->move(x += dx, dy);
	invert->setToolTip("Invert all elements");
	connect(invert, &QPushButton::pressed, this, &MTD::invertMask);

	PushButton* rotate = new PushButton("R", drawArea());
	rotate->resize(size);
	rotate->move(x += dx, dy);
	rotate->setToolTip("Rotate kernel 90\u00B0 clock-wise");
	connect(rotate, &QPushButton::pressed, this, &MTD::rotateMask);
}

void MTD::addKernelScene() {

	m_mks = new MorphologicalKernelScene(m_mt, QRect(0, 0, 280, 280));

	m_gv = new QGraphicsView(m_mks, drawArea());
	m_gv->setRenderHints(QPainter::Antialiasing);
	m_gv->setGeometry(15, 15, 280, 280);
	m_gv->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	m_gv->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

}

void MTD::addKernelSizeCombo() {

	m_kerenl_size_combo = new ComboBox(drawArea());

	for (int i = 3; i <= 25; i += 2) {

		QString d = QString::number(i);
		QString t = QString::number(i * i);
		m_kerenl_size_combo->addItem(d + "x" + d + " (" + t + " elements)");
	}
	//kernel dim = 3 + index * 2
	m_kerenl_size_combo->resize(175, 25);
	m_kerenl_size_combo->move(120, 310);

	auto delta = [this](int index) {
		m_mt.resizeKernel(3 + 2 * index);
		m_mks->drawElements();
	};

	connect(m_kerenl_size_combo, &QComboBox::currentIndexChanged, this, delta);
}

void MTD::addFilterSelectionCombo() {

	m_filter_combo = new ComboBox(drawArea());
	using MTT = MorphologicalTransformation::Type;
	m_filter_combo->addItem("Erosion", QVariant::fromValue(MTT::erosion));
	m_filter_combo->addItem("Dialation", QVariant::fromValue(MTT::dialation));
	m_filter_combo->addItem("Opening", QVariant::fromValue(MTT::opening));
	m_filter_combo->addItem("Closing", QVariant::fromValue(MTT::closing));
	m_filter_combo->addItem("Selection", QVariant::fromValue(MTT::selection));
	m_filter_combo->addItem("Median", QVariant::fromValue(MTT::median));
	m_filter_combo->addItem("Midpoint", QVariant::fromValue(MTT::midpoint));

	m_filter_combo->resize(175, 25);
	m_filter_combo->move(120, 345);

	auto activate = [this](int index) {
		auto value = m_filter_combo->currentData().value<MTT>();
		m_selection_inp->setEnabled(value == MTT::selection);
		m_mt.setMorphologicalFilter(value);
	};

	connect(m_filter_combo, &QComboBox::activated, this, activate);
}

void MTD::addInputs() {

	m_selection_inp = new DoubleInput("Selection:  ", m_mt.selectionPoint(), new DoubleValidator(0.00, 1.00, 2, this), drawArea(), 100);
	m_selection_inp->setLineEditWidth(50);
	m_selection_inp->setSliderWidth(150);
	m_selection_inp->move(80, 385);
	m_selection_inp->setEnabled(false);
	auto sel = [this]() { m_mt.setSelectionPoint(m_selection_inp->valuef()); };
	connect(m_selection_inp, &InputBase::actionTriggered, this, sel);
	connect(m_selection_inp, &InputBase::editingFinished, this, sel);

	m_amount_inp = new DoubleInput("Amount:  ", m_mt.amount(), new DoubleValidator(0.00, 1.00, 2, this), drawArea(), 100);
	m_amount_inp->setLineEditWidth(50);
	m_amount_inp->setSliderWidth(150);
	m_amount_inp->move(80, 425);
	auto amount = [this]() { m_mt.setAmount(m_amount_inp->valuef()); };
	connect(m_amount_inp, &InputBase::actionTriggered, this, amount);
	connect(m_amount_inp, &InputBase::editingFinished, this, amount);
}

void MTD::resetDialog() {

	m_mt = MorphologicalTransformation();
	m_kerenl_size_combo->setCurrentIndex(0);
	m_mks->drawElements();


	m_selection_inp->reset();
	m_amount_inp->reset();
	//m_selection_le->setValue(m_mt.selectionPoint());
	//m_selection_slider->setSliderPosition(m_mt.selectionPoint() * m_selection_slider->maximum());

	//m_amount_le->setValue(m_mt.blendAmount());
	//m_amount_slider->setSliderPosition(m_mt.blendAmount() * m_selection_slider->maximum());
}

void MTD::apply() {

	if (!workspace()->hasSubWindows())
		return;

	auto iwptr = imageRecast(workspace()->currentSubWindow()->widget());

	std::unique_ptr<ProgressDialog> pd;
	if (m_mt.kernelDimension() >= 9 || m_mt.morphologicalFilter() == MT::Type::selection)
		pd = std::make_unique<ProgressDialog>(m_mt.progressSignals());

	switch (iwptr->type()) {
	case ImageType::UBYTE: {
		return iwptr->applyToSource(m_mt, &MT::apply);
	}
	case ImageType::USHORT: {
		auto iw16 = imageRecast<uint16_t>(iwptr);
		return iw16->applyToSource(m_mt, &MT::apply);
	}
	case ImageType::FLOAT: {
		auto iw32 = imageRecast<float>(iwptr);
		return iw32->applyToSource(m_mt, &MT::apply);
	}
	}
}
