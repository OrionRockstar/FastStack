#include "pch.h"
#include "CurvesTransformationDialog.h"
#include "FastStack.h"


CurveTransformScene::CurveTransformScene(CurveTransform* ctp, QRect rect, QWidget* parent) : m_ctp(ctp), CurveScene(rect, parent) {

	using CC = ColorComponent;

	for (ColorComponent cc = CC::red; cc <= CC::saturation; cc = CC(int(cc) + 1)) {
		int i = int(cc);
		m_curve_items[i] = new CurveItem(m_ctp->curve(cc), m_color[i], *this);
		m_curve_items[i]->setCurveVisibility(false);
	}

	curve()->setCurveVisibility(true);
	m_current = curve()->currentItem();
}

void CurveTransformScene::onCurveTypeChange(int id) {

	(*m_ctp).setInterpolation(m_comp, Curve::Type(id));
	curve()->render();
}

void CurveTransformScene::changeComponent(int id) {

	curve()->setCurveVisibility(false);
	m_comp = ColorComponent(id);
	curve()->setCurveVisibility(true);
	m_current = curve()->currentItem();

	emit itemSelected(currentValue());
	emit endItem(curve()->isEnd(currentItem()));
}

void CurveTransformScene::resetScene() {

	clear();

	using CC = ColorComponent;
	for (ColorComponent cc = CC::red; cc <= CC::saturation; cc = CC(int(cc) + 1)) {
		int i = int(cc);
		m_curve_items[i] = new CurveItem(m_ctp->curve(cc), m_color[i], *this);
		m_curve_items[i]->setCurveVisibility(false);
	}

	curve()->setCurveVisibility(true);
	m_current = curve()->currentItem();
	emit itemSelected(currentValue());
}




CurveGraphicsView::CurveGraphicsView(CurveTransformScene* scene, QWidget* parent) : QGraphicsView(scene, parent) {

	this->setCacheMode(QGraphicsView::CacheBackground);
	this->setRenderHints(QPainter::Antialiasing);
	this->scale(1, -1);
	this->setGeometry(9, 9, 382, 382);
	this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	this->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	this->setMouseTracking(true);
	this->setCursor(Qt::BlankCursor);
	loadAxis();
}

void CurveGraphicsView::loadAxis() {

	m_color_axis[0].x_axis.load("./Icons//horizontal_red.png");
	m_color_axis[0].y_axis.load("./Icons//vertical_red.png");

	m_color_axis[1].x_axis.load("./Icons//horizontal_green.png");
	m_color_axis[1].y_axis.load("./Icons//vertical_green.png");

	m_color_axis[2].x_axis.load("./Icons//horizontal_blue.png");
	m_color_axis[2].y_axis.load("./Icons//vertical_blue.png");

	m_color_axis[3].x_axis.load("./Icons//horizontal_K_L.png");
	m_color_axis[3].y_axis.load("./Icons//vertical_K_L.png");
	m_color_axis[4].x_axis.load("./Icons//horizontal_K_L.png");
	m_color_axis[4].y_axis.load("./Icons//vertical_K_L.png");

	m_color_axis[5].x_axis.load("./Icons//horizontal_a.png");
	m_color_axis[5].y_axis.load("./Icons//vertical_a.png");

	m_color_axis[6].x_axis.load("./Icons//horizontal_b.png");
	m_color_axis[6].y_axis.load("./Icons//vertical_b.png");

	m_color_axis[7].x_axis.load("./Icons//horizontal_c.png");
	m_color_axis[7].y_axis.load("./Icons//vertical_c.png");

	m_color_axis[8].x_axis.load("./Icons//horizontal_hue.png");
	m_color_axis[8].y_axis.load("./Icons//vertical_hue.png");

	m_color_axis[9].x_axis.load("./Icons//horizontal_saturation.png");
	m_color_axis[9].y_axis.load("./Icons//vertical_saturation.png");
}

void CurveGraphicsView::drawBackground(QPainter* painter, const QRectF& rect) {

	if (scene() == nullptr)
		return;

	QGraphicsView::drawBackground(painter, rect);

	int cc = int(static_cast<CurveTransformScene*>(scene())->currentComponent());
	painter->drawImage(0, 0, m_color_axis[cc].x_axis);// , QRect(150, 0, 50, 8));
	painter->drawImage(0, 0, m_color_axis[cc].y_axis);
}



using CTD = CurvesTransformationDialog;

CTD::CurvesTransformationDialog(Workspace* parent) : ProcessDialog("CurveTransform", QSize(400, 515), parent) {

	setTimerInterval(250);

	m_curve_scene = new CurveTransformScene(&m_ct, QRect(0, 0, 380, 380), drawArea());

	m_gv = new CurveGraphicsView(m_curve_scene, drawArea());


	addComponentSelection();
	addPointLineEdits();
	addPointSelection();

	m_curve_type_bg = new CurveTypeButtonGroup(drawArea());
	m_curve_type_bg->move(148, 470);
	connect(m_curve_type_bg, &CurveTypeButtonGroup::idClicked, m_curve_scene, &CurveTransformScene::onCurveTypeChange);

	this->show();
}

void CTD::addComponentSelection() {
	using CC = ColorComponent;

	m_component_bg = new QButtonGroup(this);

	QPixmap pm = QPixmap(15, 15);
	pm.fill(QColor(255, 0, 0));

	ComponentPushButton* pb = new ComponentPushButton(QIcon(pm), "R", drawArea());
	m_component_bg->addButton(pb, int(CC::red));

	pm.fill(QColor(0, 255, 0));
	pb = new ComponentPushButton(QIcon(pm), "G", drawArea());
	m_component_bg->addButton(pb, int(CC::green));


	pm.fill(QColor(0, 0, 255));
	pb = new ComponentPushButton(QIcon(pm), "B", drawArea());
	m_component_bg->addButton(pb, int(CC::blue));


	pm = QPixmap("C:\\Users\\Zack\\Desktop\\rgb.png");
	pb = new ComponentPushButton(QIcon(pm), "RGB/K", drawArea());
	m_component_bg->addButton(pb, int(CC::rgb_k));
	pb->setChecked(true);
	pb->resize(65, 25);

	pb = new ComponentPushButton("L", drawArea());
	m_component_bg->addButton(pb, int(CC::Lightness));

	pb = new ComponentPushButton("a", drawArea());
	m_component_bg->addButton(pb, int(CC::a));

	pb = new ComponentPushButton("b", drawArea());
	m_component_bg->addButton(pb, int(CC::b));

	pb = new ComponentPushButton("c", drawArea());
	m_component_bg->addButton(pb, int(CC::c));

	pb = new ComponentPushButton("H", drawArea());
	m_component_bg->addButton(pb, int(CC::hue));

	pb = new ComponentPushButton("S", drawArea());
	m_component_bg->addButton(pb, int(CC::saturation));

	int x = 10;
	for (auto button : m_component_bg->buttons()) {

		if (m_component_bg->id(button) != int(CC::rgb_k))
			button->resize({ 35,25 });

		button->move(x, 395);
		x += button->width();
	}

	connect(m_component_bg, &QButtonGroup::idClicked, m_curve_scene, &CurveTransformScene::changeComponent);

}

void CTD::addPointLineEdits() {

	m_input_le = new DoubleLineEdit(0.0, new DoubleValidator(0.0, 1.0, 6, this), drawArea());
	m_input_le->setFixedWidth(75);
	m_input_le->move(65, 430);
	addLabel(m_input_le, new QLabel("Input:", drawArea()));
	m_input_le->setDisabled(true);

	m_output_le = new DoubleLineEdit(0.0, new DoubleValidator(0.0, 1.0, 6, this), drawArea());
	m_output_le->setFixedWidth(75);
	m_output_le->move(215, 430);
	addLabel(m_output_le, new QLabel("Output:", drawArea()));

	auto edited = [this]() { m_curve_scene->updateCurrentValue({ m_input_le->valuef(),  m_output_le->valuef() }); applytoPreview(); };

	connect(m_input_le, &DoubleLineEdit::editingFinished, this, edited);
	connect(m_output_le, &DoubleLineEdit::editingFinished, this, edited);

	auto selected = [this](QPointF p) {
		m_input_le->setValue(p.x());
		m_output_le->setValue(p.y()); };

	auto moved = [this](QPointF p) {
		m_input_le->setValue(p.x());
		m_output_le->setValue(p.y());
		startTimer(); };

	connect(m_curve_scene, &CurveScene::itemSelected, this, selected);
	connect(m_curve_scene, &CurveScene::itemMoved, this, moved);

	connect(m_curve_scene, &CurveScene::endItem, this, [this](bool v) { m_input_le->setDisabled(v); });

}

void CTD::addPointSelection() {

	PushButton* pb = new PushButton(style()->standardIcon(QStyle::SP_MediaSeekForward), "", drawArea());
	pb->setAutoDefault(false);
	pb->move(350, 430);
	connect(pb, &QPushButton::released, m_curve_scene, &CurveScene::nextItem);

	pb = new PushButton(style()->standardIcon(QStyle::SP_MediaSeekBackward), "", drawArea());
	pb->setAutoDefault(false);
	pb->move(310, 430);
	connect(pb, &QPushButton::released, m_curve_scene, &CurveScene::previousItem);

	m_current_point = new QLabel("  1 / 2", drawArea());
	m_current_point->move(325, 460);
	m_current_point->resize(m_current_point->fontMetrics().horizontalAdvance("00 / 00"), m_current_point->size().height());
	connect(m_curve_scene, &CurveScene::itemSelected, this, [this]() { m_current_point->setText(m_curve_scene->currentItemText()); });
}

void CTD::resetDialog() {

	m_ct = CurveTransform();

	m_input_le->setValue(0.0);
	m_output_le->setValue(0.0);
	m_input_le->setDisabled(true);
	m_curve_type_bg->button(0)->setChecked(true);
	m_curve_scene->resetScene();

	applytoPreview();
}

void CTD::apply() {

	if (!workspace()->hasSubWindows())
		return;

	switch (currentImageType()) {
	case ImageType::UBYTE:
		return currentImageWindow()->applyToSource(m_ct, &CurveTransform::apply);
	
	case ImageType::USHORT: 
		return currentImageWindow<uint16_t>()->applyToSource(m_ct, &CurveTransform::apply);
	
	case ImageType::FLOAT: 
		return currentImageWindow<float>()->applyToSource(m_ct, &CurveTransform::apply);
	}
}

void CTD::applyPreview() {

	if (!isPreviewValid())
		return;

	switch (preview()->type()) {
	case ImageType::UBYTE: 
		return preview()->updatePreview(m_ct, &CurveTransform::apply);
	
	case ImageType::USHORT: 
		return preview<uint16_t>()->updatePreview(m_ct, &CurveTransform::apply);
	
	case ImageType::FLOAT: 
		return preview<float>()->updatePreview(m_ct, &CurveTransform::apply);	
	}
}