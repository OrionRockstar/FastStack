#include "pch.h"
#include "CurveScene.h"

CurveTypeButtonGroup::CurveTypeButtonGroup(QWidget* parent) : QWidget(parent) {

	this->resize(108, 36);

	m_bg = new QButtonGroup(this);
	QIcon icon = QIcon("./Icons//akima.bmp");


	QSize s(32, 32);
	ComponentPushButton* pb = new ComponentPushButton(icon, "", this);
	pb->setIconSize(QSize(25, 25));
	pb->resize(s);
	pb->move(2, 2);
	pb->setToolTip("Akima Spline Interpolation");

	pb->setChecked(true);
	m_bg->addButton(pb, int(Curve::Type::akima_spline));

	icon = QIcon("./Icons//cubic.bmp");
	pb = new ComponentPushButton(icon, "", this);
	pb->setIconSize(QSize(25, 25));
	pb->resize(s);
	pb->move(38, 2);

	pb->setToolTip("Cubic Spline Interpolation");

	m_bg->addButton(pb, int(Curve::Type::cubic_spline));

	icon = QIcon("./Icons//linear.bmp");
	pb = new ComponentPushButton(icon, "", this);
	pb->setIconSize(QSize(25, 25));
	pb->resize(s);
	pb->move(2 + 72, 2);
	pb->setToolTip("Linear Interpolation");

	m_bg->addButton(pb, int(Curve::Type::linear));

	connect(m_bg, &QButtonGroup::idClicked, this, [this](int id) { idClicked(id); });

}






CurveItem::CurveItem(Curve& curve, const QColor& color, GraphicsScene& scene, float left_y, float right_y) : m_curve(curve), m_pen(color), m_brush(color), m_scene(&scene) {

	m_pen.setWidthF(1.01);

	m_left_default = { 0, left_y * m_scene->height() };
	m_right_default = { m_scene->width(), right_y * m_scene->height() };

	m_current = m_left = m_scene->addEllipse(m_left_default.x(), m_left_default.y(), 8, 8, m_pen, m_brush);
	m_left->moveBy(-4, -4);
	m_item_list.append(m_left);

	m_right = m_scene->addEllipse(m_right_default.x(), m_right_default.y(), 8, 8, m_pen, m_brush);
	m_right->setOpacity(0.5);
	m_right->moveBy(-4, -4);
	m_item_list.append(m_right);

	m_curve_line.resize(m_scene->width());

	float m = (m_right_default.y() - m_left_default.y()) / (m_right_default.x() - m_left_default.x());

	for (int i = 0; i < m_curve_line.size(); ++i)
		m_curve_line[i] = QPointF(i, (m * i) + m_left_default.y());

	QPainterPath path;
	path.addPolygon(m_curve_line);
	m_curve_path = m_scene->addPath(path, m_pen);
}

CurveItem::CurveItem(Curve& curve, const QColor& color, GraphicsScene& scene) : CurveItem(curve, color, scene, 0, 1) {}

void CurveItem::setColor(const QColor& color) {

	m_pen.setColor(color);
	m_brush.setColor(color);
	render();
}

QPointF CurveItem::itemCenter(const QGraphicsItem* item) {
	return item->sceneBoundingRect().center();
}

void CurveItem::setCurveVisibility(bool visible) {
	if (m_item_list.size() != 2 || itemCenter(m_left) != m_left_default || itemCenter(m_right) != m_right_default)
		m_curve_path->setVisible(true);
	else
		m_curve_path->setVisible(visible);

	for (auto item : m_item_list)
		item->setVisible(visible);
}

QGraphicsItem* CurveItem::addItem(const QPointF& pos) {

	auto new_item = m_scene->addEllipse(pos.x(), pos.y(), 5, 5, m_pen, m_brush);
	new_item->moveBy(-2.5, -2.5);
	for (auto item : m_item_list)
		item->setOpacity(0.5);

	for (auto item : m_item_list) {
		if (item->collidesWithItem(new_item)) {
			m_scene->deleteItem(new_item);
			item->setOpacity(1.0);
			return m_current = item;
		}
	}

	new_item->setOpacity(1.0);
	m_item_list.append(new_item);
	std::sort(m_item_list.begin(), m_item_list.end(), [this](QGraphicsItem* a, QGraphicsItem* b) { return itemCenter(a).x() < itemCenter(b).x(); });

	return m_current = new_item;
}

void CurveItem::moveItem(QGraphicsItem* item, QPointF pos) {

	pos.rx() = math::clipf(pos.x(), 1, m_scene->width() - 1);
	pos.ry() = math::clipf(pos.y(), 0, m_scene->height());
	auto dp = pos - CurveItem::itemCenter(m_current = item);

	if (isEnd(currentItem())) {

		currentItem()->moveBy(0, dp.y());
		if (isEndsLinked()) {
			if (currentItem() == left())
				right()->moveBy(0, dp.y());
			else if (currentItem() == right())
				left()->moveBy(0, dp.y());
		}
	}

	else
		currentItem()->moveBy(dp.x(), dp.y());

	std::sort(m_item_list.begin(), m_item_list.end(), [](QGraphicsItem* a, QGraphicsItem* b) { return itemCenter(a).x() < itemCenter(b).x(); });
}

//removes item sets current to previous item(lower x pos)
void CurveItem::removeItemAt(QPointF point) {
	
	auto other = m_scene->addRect(point.x()-5, point.y()-5, 10, 10);

	//auto other = m_scene->addEllipse(point.x(), point.y(), 5, 5);

	for (int i = 0; i < m_item_list.size(); ++i) {
		auto item = m_item_list[i];

		if (item == left() || item == right())
			continue;

		if (other->collidesWithItem(item)) {
			m_item_list.removeAt(i);
			m_scene->deleteItem(item);
			m_scene->deleteItem(other);
			if (item == currentItem()) {
				m_item_list[i - 1]->setOpacity(1.0);
				m_current = m_item_list[i - 1];
			}
			return;
		}
	}

	m_scene->deleteItem(other);
}

QGraphicsItem* CurveItem::nextItem() {

	for (int i = 0; i < m_item_list.size(); ++i) {
		if (m_item_list[i] == m_current) {
			if (m_item_list[i] == right())
				return m_item_list[i];
			else {
				m_current->setOpacity(0.5);
				m_current = m_item_list[i + 1];
				m_current->setOpacity(1.0);
				//emit appropriate siganls
				return m_current;
			}
		}
	}

	return m_current;
}

QGraphicsItem* CurveItem::previousItem() {
	for (int i = m_item_list.size() - 1; i >= 0; --i) {
		if (m_item_list[i] == m_current) {
			if (m_item_list[i] == left())
				return m_item_list[i];
			else {
				m_current->setOpacity(0.5);
				m_current = m_item_list[i - 1];
				m_current->setOpacity(1.0);
				return m_current;
			}
		}
	}

	return m_current;
}

bool CurveItem::xPosExists(QGraphicsItem* item)const {

	int x = CurveItem::itemCenter(item).x();
	for (auto it : m_item_list)
		if (it != item)
			if (CurveItem::itemCenter(it).x() == x)
				return true;

	return false;
}

void CurveItem::render() {

	std::vector<PointF> pts(m_item_list.size());

	for (int i = 0; i < pts.size(); ++i) {
		auto p = itemCenterNormalized(m_item_list[i]);
		pts[i] = { p.x(), p.y() };
	}

	m_curve.setDataPoints(pts);
	for (int i = 0; i < m_curve_line.size(); ++i) {
		double v = m_curve.interpolate(i / m_scene->width());
		m_curve_line[i] = QPointF(i, v * m_scene->height());
	}

	
	m_scene->deleteItem(m_curve_path);
	QPainterPath path;
	path.addPolygon(m_curve_line);
	m_curve_path = m_scene->addPath(path, m_pen);
}

QPointF CurveItem::itemCenterNormalized(const QGraphicsItem* item)const {

	QPointF p = item->sceneBoundingRect().center();
	return QPointF(p.x() / m_scene->width(), p.y() / m_scene->height());
}







QPointF CurveScene::currentValue()const {

	auto p = CurveItem::itemCenter(m_current);
	p.rx() /= width();
	p.ry() /= height();
	return p;
}

void CurveScene::updateCurrentValue(QPointF v) {

	v.rx() *= width();
	v.ry() *= height();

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

QString CurveScene::currentItemText()const {

	int current = curve()->itemIndex(curve()->currentItem()) + 1;
	int total = curve()->itemListSize();

	QString c = QString::number(current);
	QString t = QString::number(total);

	if (current < 10)
		c.insert(0, "  ");

	return c + " / " + t;
}

void CurveScene::nextItem() {

	m_current = curve()->nextItem();
	emit itemSelected(currentValue());
	emit endItem(curve()->isEnd(currentItem()));
}

void CurveScene::previousItem() {

	m_current = curve()->previousItem();
	emit itemSelected(currentValue());
	emit endItem(curve()->isEnd(currentItem()));
}

void CurveScene::drawBackground(QPainter* painter, const QRectF& rect) {

	GraphicsScene::drawBackground(painter, rect);

	int step_x = width() / 4;
	int step_y = height() / 4;

	painter->setPen(QPen(QColor(123, 123, 123), 0.75));

	for (int i = 1; i < 4; ++i) {
		QLineF line(step_x * i, 0, step_x * i, height());

		painter->drawLine(line);
		line = QLine(0, step_y * i, width(), step_y * i);
		painter->drawLine(line);
	}
}

void CurveScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {

	GraphicsScene::mousePressEvent(event);

	if (event->buttons() == Qt::RightButton) {
		curve()->removeItemAt(event->scenePos());
		m_current = curve()->currentItem();
	}

	if (event->buttons() == Qt::LeftButton)
		if (curve()->itemList().size() < 50)
			m_current = curve()->addItem(event->scenePos());

	emit itemSelected(currentValue());
	emit endItem(curve()->isEnd(currentItem()));
	//emit itemARC();

	if (event->buttons() != Qt::MiddleButton)
		curve()->render();
}

void CurveScene::mouseMoveEvent(QGraphicsSceneMouseEvent* event) {

	GraphicsScene::mouseMoveEvent(event);

	if (event->buttons() == Qt::LeftButton) {
		curve()->moveItem(m_current, event->scenePos());
		emit itemMoved(currentValue());
		curve()->render();
	}
}

void CurveScene::mouseReleaseEvent(QGraphicsSceneMouseEvent* event) {

	GraphicsScene::mouseReleaseEvent(event);


	if (curve()->xPosExists(m_current)) {
		int d = (curve()->collidesRight(m_current)) ? -1 : 1;

		curve()->moveItem(m_current, CurveItem::itemCenter(m_current) + QPointF(d, 0));
		emit itemSelected(currentValue());
		//emit itemARC();
		curve()->render();
	}
}





GradientImage::GradientImage(const QSize& size, Qt::Orientation orientation, int poly_degree) : m_direction(orientation), m_poly(poly_degree) {
	m_src = QImage(size, QImage::Format::Format_ARGB32);
}

double GradientImage::computePolynomial(const Matrix& coefficients, int x, int poly_degree) {
	std::vector<double> xv(poly_degree + 1);
	xv[0] = 1;

	for (int i = 1, j = 0; i <= poly_degree; ++i, ++j)
		xv[i] = xv[j] * x;

	double sum = 0;

	for (int i = 0; i <= poly_degree; ++i)
		sum += xv[i] * coefficients[i];

	return sum;
}

Matrix GradientImage::computeCoeficients(const std::vector<XRGB>& pts, ColorComponent cc, int poly_deg) {

	int n_pts = pts.size();

	Matrix var(poly_deg + 1, poly_deg + 1);
	Matrix r_sum(poly_deg + 1);

	for (int j = 0, h = 0; j < var.rows(); ++j, ++h) {
		for (int i = 0, f = 0; i < var.cols(); ++i, ++f) {

			if (i == 0 && j == 0)
				var(j, i) = n_pts;

			else {
				double sum = 0;
				for (int N = 0; N < n_pts; ++N)
					sum += pow(pts[N].x, f + h);
				var(j, i) = sum;
			}
		}

		double s = 0;

		for (int n = 0; n < n_pts; ++n)
			s += (pts[n](cc) / 255.0) * pow(pts[n].x, h);

		r_sum[j] = s;
	}

	return Matrix::leastSquares(var, r_sum);
}

Matrix GradientImage::computeCoeficients_RGB() {
	int n_pts = 9;
	int _1_n = ((m_direction == Qt::Horizontal) ? m_src.width() : m_src.height()) / n_pts;

	Matrix var(4, 4);
	Matrix r_sum(4);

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

		for (int n = 0; n < (n_pts / 3); ++n)
			s += v;

		r_sum[j] = s;
	}
	return Matrix::leastSquares(var, r_sum);
}

void GradientImage::setGradient(const std::vector<XRGB>& pts, float opacity) {
	uint8_t a = math::clip(opacity) * 255;

	Matrix m_rcoef = computeCoeficients(pts, ColorComponent::red, m_poly);
	Matrix m_gcoef = computeCoeficients(pts, ColorComponent::green, m_poly);
	Matrix m_bcoef = computeCoeficients(pts, ColorComponent::blue, m_poly);

	for (int y = 0; y < m_src.height(); ++y) {

		for (int x = 0; x < m_src.width(); ++x) {

			int p = (m_direction == Qt::Horizontal) ? x : y;

			m_src.scanLine(y)[4 * x + 0] = 255 * math::clip(computePolynomial(m_bcoef, p, m_poly));
			m_src.scanLine(y)[4 * x + 1] = 255 * math::clip(computePolynomial(m_gcoef, p, m_poly));
			m_src.scanLine(y)[4 * x + 2] = 255 * math::clip(computePolynomial(m_rcoef, p, m_poly));
			m_src.scanLine(y)[4 * x + 3] = a;

		}
	}
}

void GradientImage::setGradient(const std::vector<XRGB>& r, const std::vector<XRGB>& g, const std::vector<XRGB>& b, float opacity) {

	uint8_t a = math::clip(opacity) * 255;

	Matrix m_rcoef = computeCoeficients(r, ColorComponent::red, m_poly);
	Matrix m_gcoef = computeCoeficients(g, ColorComponent::green, m_poly);
	Matrix m_bcoef = computeCoeficients(b, ColorComponent::blue, m_poly);

	for (int y = 0; y < m_src.height(); ++y) {

		for (int x = 0; x < m_src.width(); ++x) {

			int p = (m_direction == Qt::Horizontal) ? x : y;

			m_src.scanLine(y)[4 * x + 0] = 255 * math::clip(computePolynomial(m_rcoef, p, m_poly));
			m_src.scanLine(y)[4 * x + 1] = 255 * math::clip(computePolynomial(m_gcoef, p, m_poly));
			m_src.scanLine(y)[4 * x + 2] = 255 * math::clip(computePolynomial(m_bcoef, p, m_poly));
			m_src.scanLine(y)[4 * x + 3] = a;

		}
	}
}

void GradientImage::setGradientRGB(float opacity) {

	m_poly = 3;

	uint8_t a = math::clip(opacity) * 255;

	Matrix m_rcoef = computeCoeficients_RGB();
	Matrix m_gcoef = computeCoeficients_RGB();
	Matrix m_bcoef = computeCoeficients_RGB();

	int v = ((m_direction == Qt::Horizontal) ? m_src.width() : m_src.height());
	int r_off = v / 9;
	int g_off = (2 * v) / 9;
	int b_off = (5 * v) / 9;

	for (int y = 0; y < m_src.height(); ++y) {

		for (int x = 0; x < m_src.width(); ++x) {

			int p = (m_direction == Qt::Horizontal) ? x : y;

			m_src.scanLine(y)[4 * x + 0] = 255 * math::clip(computePolynomial(m_gcoef, p - b_off, m_poly));
			m_src.scanLine(y)[4 * x + 1] = 255 * math::clip(computePolynomial(m_gcoef, p - g_off, m_poly));
			m_src.scanLine(y)[4 * x + 2] = 255 * math::clip(computePolynomial(m_rcoef, p + r_off, m_poly));

			m_src.scanLine(y)[4 * x + 3] = a;

		}
	}
}

void GradientImage::cutCorners(Corner_t corner_flags) {

	if (corner_flags == Corner::none)
		return;

	int min = math::min(m_src.width(), m_src.height());

	if (corner_flags & Corner::top_left) {
		int ex = min;

		for (int y = 0; y < min; ++y, --ex) {
			for (int x = 0; x < ex; ++x) {
				m_src.scanLine(y)[4 * x + 3] = 0;
			}
		}
	}

	if (corner_flags & Corner::top_right) {
		int sx = m_src.width() - min;
		for (int y = 0; y < min; ++y, ++sx) {
			for (int x = sx; x < m_src.width(); ++x) {
				m_src.scanLine(y)[4 * x + 3] = 0;
			}
		}
	}

	if (corner_flags & Corner::bot_left) {
		int sx = m_src.height() - min;
		int ex = 0;

		for (int y = sx; y < m_src.height(); ++y, ++ex) {
			for (int x = 0; x < ex; ++x) {
				m_src.scanLine(y)[4 * x + 3] = 0;
			}
		}
	}

	if (corner_flags & Corner::bot_right) {
		int sy = m_src.height() - min;
		int sx = m_src.width();

		for (int y = sy; y < m_src.height(); ++y, --sx) {
			for (int x = sx; x < m_src.width(); ++x) {
				m_src.scanLine(y)[4 * x + 3] = 0;
			}
		}
	}
}
