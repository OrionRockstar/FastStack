#include "pch.h"
#include "FastStack.h"
#include "ColorSaturationDialog.h"
#include "ImageWindow.h"


ColorSaturationCurveItem::ColorSaturationCurveItem(Curve& curve, GraphicsScene& scene) : CurveItem(curve,{ 178,102,255 }, scene, 0.5, 0.5) {
	this->setLinkEnds(true);
}

void ColorSaturationCurveItem::render() {

	CurveItem::render();

	std::vector<PointF> a(m_item_list.size());

	for (int i = 0; i < a.size(); ++i) {
		auto p = itemCenterNormalized(m_item_list[i]);
		a[i] = { p.x(), 2 * (p.y() - 0.5) };
	}
	
	m_curve.setDataPoints(a);
}





ColorSaturationScene::ColorSaturationScene(ColorSaturation* cs, const QRect& rect, QObject* parent) : CurveScene(rect, parent) {

	m_cs = cs;
	m_curve_item = new ColorSaturationCurveItem(m_cs->saturationCurve(), *this);
	m_current = curve()->currentItem();
}

void ColorSaturationScene::resetScene() {

	clear();
	m_curve_item = new ColorSaturationCurveItem(m_cs->saturationCurve(), *this);
	m_current = curve()->currentItem();
	emit itemSelected(currentValue());
}

void ColorSaturationScene::changeCurveType(int id) {

	m_cs->setInterpolation(Curve::Type(id));
	curve()->render();
}

void ColorSaturationScene::updateCurrentValue(QPointF v) {

	v.rx() *= width();
	v.ry() = ((v.y() / 2) + 0.5) * height();

	curve()->moveItem(m_current, v);

	if (curve()->xPosExists(m_current)) {
		int d = (curve()->collidesRight(m_current)) ? -1 : 1;
		curve()->moveItem(m_current, CurveItem::itemCenter(m_current) + QPointF(d, 0));
		emit itemSelected(currentValue());
	}

	//emit itemSelected(currentValue());
	//emit itemMoved(currentValue());
	curve()->render();
}

QPointF ColorSaturationScene::currentValue()const {

	auto p = CurveItem::itemCenter(m_current);
	p.rx() /= width();
	p.ry() = 2 * ((p.y() / height()) - 0.5);
	return p;
}





static double computePolynomial(const Matrix& coefficients, int x, int poly_degree = 3) {

	std::vector<double> xv(poly_degree + 1);
	xv[0] = 1;

	for (int i = 1, j = 0; i <= poly_degree; ++i, ++j)
		xv[i] = xv[j] * x;

	double sum = 0;

	for (int i = 0; i <= poly_degree; ++i)
		sum += xv[i] * coefficients[i];

	return sum;
}

RGBBar::RGBBar(const QSize& size, QWidget* parent) : QLabel(parent) {

	this->resize(size);

	m_src = QImage(size.width() * 2, size.height(), QImage::Format::Format_RGBA8888);
	m_dst = QImage(size, QImage::Format::Format_RGBA8888);

	m_coef = computeCoeficients(size.width());

	fillSource();
	updateBar_shift(0);

	this->setAttribute(Qt::WA_TransparentForMouseEvents);
}

void RGBBar::fillSource() {

	int r_off = (1 * m_dst.width()) / 9;
	int g_off = (2 * m_dst.width()) / 9;
	int b_off = (5 * m_dst.width()) / 9;

	for (int y = 0; y < m_dst.height(); ++y) {

		for (int x = 0; x < m_src.width(); ++x) {

			int s = (x >= m_dst.width()) ? x - m_dst.width() : x;

			m_src.scanLine(y)[4 * x + 0] = 255 * math::clip(computePolynomial(m_coef, s + r_off));
			m_src.scanLine(y)[4 * x + 1] = 255 * math::clip(computePolynomial(m_coef, s - g_off));
			m_src.scanLine(y)[4 * x + 2] = 255 * math::clip(computePolynomial(m_coef, s - b_off));
			m_src.scanLine(y)[4 * x + 3] = m_alpha;
		}
	}
}

void RGBBar::updateBar_shift(int shift) {

	int size = 4 * m_dst.width();
	for (int y = 0; y < m_dst.height(); ++y)
		memcpy(m_dst.scanLine(y), &m_src.scanLine(y)[4 * (m_dst.width() - shift)], size);

	//cuts top-left edge
	int min = math::min(m_dst.width(), m_dst.height());
	int ex = min;
	for (int y = 0; y < min; ++y, --ex)
		for (int x = 0; x < ex; ++x)
			m_dst.scanLine(y)[4 * x + 3] = 0;
	//

	update();
}

Matrix RGBBar::computeCoeficients(uint32_t width_size) {

	int poly_d = 3;
	int p_1 = poly_d + 1;

	int n_pts = 9;
	int _1_n = width_size / n_pts;

	Matrix var(p_1, p_1);
	Matrix r_sum(p_1);

	for (int j = 0, h = 0; j < var.rows(); ++j, ++h) {
		for (int i = 0, f = 0; i < var.cols(); ++i, ++f) {

			if (i == 0 && j == 0)
				var(j, i) = n_pts;

			else {
				double sum = 0;
				for (int N = 0; N < n_pts; ++N)
					sum += pow(N * _1_n, f + h);
				var(j, i) = sum;
			}
		}

		double s = 0;
		double v = pow(_1_n, h);

		for (int n = 0; n < p_1; ++n)
			s += v;

		r_sum[j] = s;
	}
	return Matrix::leastSquares(var, r_sum);
}

void RGBBar::paintEvent(QPaintEvent* e) {
	QPainter p(this);
	p.drawImage(0, 0, m_dst);
}





ColorGraphicsView::ColorGraphicsView(QGraphicsScene* scene, QWidget* parent) : QGraphicsView(scene, parent) {

	m_css = static_cast<ColorSaturationScene*>(scene);

	this->setRenderHints(QPainter::Antialiasing);
	this->scale(1, -1);
	this->setGeometry(9, 9, 482, 202);
	this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	this->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	this->setMouseTracking(true);
	this->setCursor(Qt::BlankCursor);

	m_rgb = new RGBBar(QSize(m_css->width(), 8), this);
	m_rgb->move(1, 193);

	m_sat.load("./Icons//color_sat_saturation.png");
}

void ColorGraphicsView::drawBackground(QPainter* painter, const QRectF& rect) {

	//painter->fillRect(rect, QColor(19, 19, 19));
	QGraphicsView::drawBackground(painter, rect);
	painter->drawImage(0, 0, m_sat);
}





ColorSaturationDialog::ColorSaturationDialog(Workspace* parent) : ProcessDialog("Color Saturation", QSize(500, 335), parent) {

	using CSD = ColorSaturationDialog;

	this->setStyleSheet("QDialog::title {background-color:blue;}");

	setTimerInterval(250);

	m_curve_scene = new ColorSaturationScene(&m_cs, QRect(0, 0, 480, 200), drawArea());

	m_gv = new ColorGraphicsView(m_curve_scene, drawArea());

	m_scale_sb = new SpinBox(drawArea());
	m_scale_sb->move(270, 255);
	addLabel(m_scale_sb, new QLabel("Scale:", drawArea()));
	m_scale_sb->setRange(1, 8);
	m_scale_sb->setValue(1);
	auto change = [this](int value) {
		m_cs.setScale(value);
		double v = (m_saturation_le->value() * value) / m_old_value;
		m_saturation_le->setValue(v);
		m_old_value = value;
		startTimer(); };
	connect(m_scale_sb, &QSpinBox::valueChanged, this, change);

	m_curve_type_bg = new CurveTypeButtonGroup(drawArea());
	m_curve_type_bg->move(365, 235);
	connect(m_curve_type_bg, &CurveTypeButtonGroup::idClicked, m_curve_scene, &ColorSaturationScene::changeCurveType);

	addHueSaturation();
	addHueShift();
	addPointSelection();

	this->show();
}

void ColorSaturationDialog::addHueSaturation() {

	m_hue_le = new DoubleLineEdit(0.0, new DoubleValidator(0.0, 1.0, 6, this), drawArea());
	m_hue_le->setFixedWidth(80);
	m_hue_le->move(95, 220);
	addLabel(m_hue_le, new QLabel("Hue:", drawArea()));
	m_hue_le->setDisabled(true);

	//double r = 1.0 * 8;
	m_saturation_le = new DoubleLineEdit(0.0, new DoubleValidator(-8.0, 8.0, 6, this), drawArea());
	m_saturation_le->setFixedWidth(80);
	m_saturation_le->move(95, 255);
	addLabel(m_saturation_le, new QLabel("Saturation:", drawArea()));


	auto edited = [this]() { m_curve_scene->updateCurrentValue({ m_hue_le->valuef(),  m_saturation_le->valuef() / m_cs.scale()}); applytoPreview(); };

	connect(m_hue_le, &DoubleLineEdit::editingFinished, this, edited);
	connect(m_saturation_le, &DoubleLineEdit::editingFinished, this, edited);

	auto selected = [this](QPointF p) {
		m_hue_le->setValue(p.x());
		m_saturation_le->setValue(m_cs.scale() * p.y()); };

	auto moved = [this](QPointF p) {
		m_hue_le->setValue(p.x());
		m_saturation_le->setValue(m_cs.scale() * p.y());
		//startTimer(); 
		};

	connect(m_curve_scene, &CurveScene::itemSelected, this, selected);
	connect(m_curve_scene, &CurveScene::itemMoved, this, moved);
	connect(m_curve_scene, &CurveScene::endItem, this, [this](bool v) { m_hue_le->setDisabled(v); });

}

void ColorSaturationDialog::addHueShift() {

	m_hue_shift_le = new DoubleLineEdit(new DoubleValidator(0.0, 1.0, 4), drawArea());
	m_hue_shift_le->setValue(0.0);
	m_hue_shift_le->setFixedWidth(80);
	m_hue_shift_le->move(95, 290);
	addLabel(m_hue_shift_le, new QLabel("Hue Shift:", drawArea()));

	m_hue_shift_slider = new Slider(drawArea());
	m_hue_shift_slider->setFixedWidth(280);
	m_hue_shift_slider->setRange(0, 480);
	m_hue_shift_slider->move(195, 297);

	auto action = [this](int) {
		int pos = m_hue_shift_slider->sliderPosition();
		m_gv->shiftRGB(pos);
		float hs = float(pos) / m_hue_shift_slider->maximum();
		m_hue_shift_le->setValue(hs);
		m_cs.setHueShift(hs);
		startTimer();
	};

	auto edited = [this]() {
		float hue_shift = m_hue_shift_le->valuef();
		m_cs.setHueShift(hue_shift);
		m_hue_shift_slider->setValue(hue_shift * m_hue_shift_slider->maximum());
		m_gv->shiftRGB(m_hue_shift_slider->sliderPosition());
		applytoPreview();
	};

	connect(m_hue_shift_slider, &QSlider::actionTriggered, this, action);
	connect(m_hue_shift_le, &DoubleLineEdit::editingFinished, this, edited);
}

void ColorSaturationDialog::addPointSelection() {

	PushButton* pb = new PushButton(style()->standardIcon(QStyle::SP_MediaSeekForward), "", drawArea());
	pb->setAutoDefault(false);
	pb->move(255, 220);
	connect(pb, &QPushButton::released, m_curve_scene, &CurveScene::nextItem);


	pb = new PushButton(style()->standardIcon(QStyle::SP_MediaSeekBackward), "", drawArea());
	pb->setAutoDefault(false);
	pb->move(205, 220);
	connect(pb, &QPushButton::released, m_curve_scene, &CurveScene::previousItem);

	m_current_point = new QLabel("  1 / 2", drawArea());
	m_current_point->move(300, 218);
	m_current_point->resize(m_current_point->fontMetrics().horizontalAdvance("00 / 00"), m_current_point->size().height());

	connect(m_curve_scene, &CurveScene::itemSelected, this, [this]() { m_current_point->setText(m_curve_scene->currentItemText()); });
}

void ColorSaturationDialog::resetDialog() {

	m_cs = ColorSaturation();

	m_scale_sb->setValue(1);
	m_hue_le->setValue(0.0);
	m_saturation_le->setValue(0.0);
	m_hue_le->setDisabled(true);
	m_hue_shift_slider->setSliderPosition(0);
	m_hue_shift_le->setValue(m_cs.hueShift());
	m_gv->shiftRGB(0);

	m_curve_type_bg->button(0)->setChecked(true);

	m_curve_scene->resetScene();

	applytoPreview();
}

void ColorSaturationDialog::apply() {

	if (!workspace()->hasSubWindows())
		return;

	switch (currentImageType()) {
	case ImageType::UBYTE: 
		return currentImageWindow()->applyToSource(m_cs, &ColorSaturation::apply);
	
	case ImageType::USHORT: 
		return currentImageWindow<uint16_t>()->applyToSource(m_cs, &ColorSaturation::apply);
	
	case ImageType::FLOAT: 
		return currentImageWindow<float>()->applyToSource(m_cs, &ColorSaturation::apply);
	}
}

void ColorSaturationDialog::applyPreview() {

	if (!isPreviewValid())
		return;

	switch (preview()->type()) {
	case ImageType::UBYTE: 
		return preview()->updatePreview(m_cs, &ColorSaturation::apply);

	case ImageType::USHORT:
		return preview<uint16_t>()->updatePreview(m_cs, &ColorSaturation::apply);
	
	case ImageType::FLOAT: 
		return preview<float>()->updatePreview(m_cs, &ColorSaturation::apply);
	}
}