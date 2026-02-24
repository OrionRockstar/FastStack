#include "pch.h"
#include "HistogramView.h"

HistogramScene::HistogramScene(const QRectF& rect, QObject* parent) : GraphicsScene(rect, parent){

	this->setBackgroundBrush(QColor(19, 19, 19));
	this->setItemIndexMethod(QGraphicsScene::NoIndex);
	//this->installEventFilter(this);
	drawGrid();

	m_hist_rect = this->sceneRect().toRect();
	connect(this, &QGraphicsScene::sceneRectChanged, this, [this](const QRectF&) { clearScene(); m_hist_rect = this->sceneRect().toRect(); drawHistogram(); });
}

template<typename T>
void HistogramScene::setHistogram(const Image<T>& img, Histogram::Resolution resolution) {

	m_histograms.resize(img.channels());

	for (int ch = 0; ch < img.channels(); ++ch) {
		m_histograms[ch].constructHistogram(img, ch);
		m_histograms[ch].resample(resolution);
	}
	drawHistogram();
}
template void HistogramScene::setHistogram(const Image8&, Histogram::Resolution);
template void HistogramScene::setHistogram(const Image16&, Histogram::Resolution);
template void HistogramScene::setHistogram(const Image32&, Histogram::Resolution);

void HistogramScene::clearScene(bool draw_grid) {

	GraphicsScene::clearScene(draw_grid);
	m_hist_items.clear();
}

void HistogramScene::drawHistogram() {

	using GS = GraphStyle;

	clearHistogramGraphic();

	if (m_histograms.size() == 0)
		return;

	//dependent on scale and scene size
	//this->adjustHistogramRect();

	int channel_start = 0;
	int channel_end = m_histograms.size();

	if (component() == Component::red || component() == Component::green || component() == Component::blue) {

		if (channel_end == 1)
			return;

		channel_end = 1 + (channel_start = int(component()));
	}

	uint32_t peak = 0;
	for (int ch = channel_start; ch < channel_end; ++ch)
		peak = math::max(peak, m_histograms[ch].maxCount(m_clip));

	for (int ch = channel_start; ch < channel_end; ++ch) {
		auto& hist = m_histograms[ch];

		QPolygonF points;

		int r = m_histograms[ch].resolution() - 1;
		double k = double(m_hist_rect.width() - 1) / r;
		int start = math::max<int>((m_hist_rect.x() / k) - 1, 0);
		int scale = 1; //place holder for member var
		int end = math::min(r, start + int(m_hist_rect.topRight().x() / (scale * k)) + 1);


		for (int i = start, x0 = 0, y0 = 0; i <= end; ++i) {

			int x = int((i * k) + 0.5) - m_hist_rect.x();
			int y = math::max(-1, (int)round((1 - double(hist[i]) / peak) * (m_hist_rect.height() - 1)) - m_hist_rect.y());

			if (i == start || i == end || x != x0)
				points.push_back(QPointF(x0 = x, y0 = y));

			else if (y < y0)
				points.back().setY(y0 = y);
		}

		if (m_clip) {
			if (start == 0)
				points.pop_front();

			if (end == r)
				points.pop_back();
		}

		QPen pen = (m_histograms.size() == 3) ? m_colors[ch] : m_colors[3];
		auto c = pen.color();
		c.setAlpha(169);
		pen.setColor(c);

		QPainterPath path;
		qreal h = height() - 1;

		switch (m_graph_style) {
		case GS::line: {
			path.addPolygon(points);
			m_hist_items.push_back(addPath(path, pen));
			break;
		}
		case GS::area: {
			//slow with color brush
			points.push_back({ points.back().x(), h });
			points.push_back({ 0, h });
			path.addPolygon(points);
			m_hist_items.push_back(addPath(path, pen, pen.color()));
			break;
		}
		case GS::bars: {
			pen.setWidthF(math::max<float>(1, k / 2));
			m_hist_items.reserve(points.size());
			for (auto p : points)
				m_hist_items.push_back(addLine({ p, {p.x(), h} }, pen));
			break;
		}
		case GS::dots: {
			m_hist_items.reserve(points.size() / 4);
			for (auto p : points)
				m_hist_items.push_back(addLine({ p, p }, pen));
		}
		}

	}
}

void HistogramScene::clearHistogram() {

	clearHistogramGraphic();
	m_hist_items.clear();
	m_histograms.clear();
	m_histograms.shrink_to_fit();
}

void HistogramScene::scrollGridBy(int dx, int dy) {

	m_grid_offsetx = int(width() / 4.0) % (m_grid_offsetx + dx);
}

void HistogramScene::clearHistogramGraphic() {

	for (auto hi : m_hist_items) {
		for (auto item : items()) {
			if (hi == item) {
				removeItem(item);
				break;
			}
		}
	}
	m_hist_items.clear();
}

bool HistogramScene::event(QEvent* e) {
	
	if (e->type() == QEvent::Enter)
		emitHistogramValue(reinterpret_cast<QEnterEvent*>(e)->pos());

	return QGraphicsScene::event(e);
}

void HistogramScene::mouseMoveEvent(QGraphicsSceneMouseEvent* e) {

	emitHistogramValue(e->scenePos().toPoint());
	GraphicsScene::mouseMoveEvent(e);
}

void HistogramScene::drawGrid() {

	QPen pen = QColor(255, 255, 255);
	pen.setWidthF(0.5);

	//not updating when no histogram
	double y_gap = height() / 4.0;
	for (double y = height()  - m_grid_offsety; y > 0; y -= y_gap)
		if (y < height())
			addLine(0, y, width(), y, pen);

	double x_gap = width() / 4.0;
	//int m_offsetx = 0;
	for (double x = (x_gap - m_grid_offsetx % (int)x_gap); x < width(); x += x_gap)
		addLine(x, 0, x, height(), pen);

	//pen.setDashPattern({ 10,5 });
	pen.setStyle(Qt::DotLine);
	pen.setWidthF(0.25);
	for (double y = height() - m_grid_offsety - y_gap / 2; y > 0; y -= y_gap)
		if (y < height())
			addLine(0, y, width(), y, pen);

	for (double x = (x_gap - m_grid_offsetx % (int)x_gap) - x_gap / 2; x < width(); x += x_gap)
		addLine(x, 0, x, height(), pen);
}

void HistogramScene::emitHistogramValue(const QPoint& p)const {

	if (m_histograms.size() > 0) {
		int r = m_histograms[0].resolution() - 1;
		double k = double(m_hist_rect.width() - 1) / r;

		uint16_t low = (p.x() + m_hist_rect.x()) / k;
		uint16_t high = math::min<int>((p.x() + m_hist_rect.x() + 1) / k, r);

		if (m_clip) {

			if (low == 0)
				low++;
			if (high == r)
				high--;
		}

		if (k > 1)
			high = low;

		uint32_t pixel_count = 0;
		for (int ch = 0; ch < m_histograms.size(); ++ch) {

			const Histogram& hist = m_histograms[ch];
			uint32_t sum = 0;

			for (uint32_t i = low; i <= high; ++i)
				sum += hist[i];

			pixel_count = math::max(pixel_count, sum);
		}

		emit histogramValue(low, high, pixel_count);
	}
}





HistogramView::HistogramView(const QSize& size, QWidget* parent) : QGraphicsView(parent) {

	this->resize(size);
	this->setRenderHints(QPainter::Antialiasing);

	this->setViewportUpdateMode(QGraphicsView::ViewportUpdateMode::MinimalViewportUpdate);
	this->setMouseTracking(true);
	this->installEventFilter(this);
	addScrollBars();

	auto scene = new HistogramScene(rect().adjusted(0, 0, -2, -2));
	scene->installEventFilter(this);
	this->setScene(scene);
	connect(scene, &HistogramScene::histogramValue, this, &HistogramView::histogramValue);

	this->setCursor(Qt::BlankCursor);
	this->setAlignment(Qt::AlignLeft | Qt::AlignTop);

	this->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

	m_hist_rect = this->sceneRect().toRect();


	this->show();
}

void HistogramView::adjustHistogramRect() {

	QRect r0 = this->sceneRect().toRect();

	int x0 = r0.x() + m_offsetx;
	int y0 = r0.y() + m_offsety;
	int x1 = x0 + scene()->width() * scale();
	int y1 = y0 + scene()->height() * scale();

	m_hist_rect = QRect(QPoint(x0, y0), QPoint(x1, y1));

	if (scale() != 1)
		m_hist_rect.adjust(0, 0, -m_vsb->thickness(), -m_hsb->thickness());
}

QRect HistogramView::computeHistogramRect()const {

	QRect r0 = this->sceneRect().toRect();

	int x0 = r0.x() + m_offsetx;
	int y0 = r0.y() + m_offsety;
	int x1 = x0 + scene()->width() * scale();
	int y1 = y0 + scene()->height() * scale();

	r0 = QRect(QPoint(x0, y0), QPoint(x1, y1));

	//move up?
	if (scale() != 1)
		r0.adjust(0, 0, -m_vsb->thickness(), -m_hsb->thickness());

	return r0;
}

void HistogramView::addScrollBars() {

	m_vsb = new ScrollBar(Qt::Vertical, this);
	m_vsb->setCursor(Qt::ArrowCursor);

	auto verticalAction = [this](int) {
		m_offsety = m_vsb->sliderPosition();
		histogramScene()->drawHistogram();
	};

	connect(m_vsb, &QScrollBar::actionTriggered, this, verticalAction);

	m_hsb = new ScrollBar(Qt::Horizontal, this);
	m_hsb->setCursor(Qt::ArrowCursor);

	auto horizontalAction = [this](int) {
		m_offsetx = m_hsb->sliderPosition();
		histogramScene()->drawHistogram();
	};

	connect(m_hsb, &QScrollBar::actionTriggered, this, horizontalAction);

	m_corner = new QWidget(this);
	m_corner->setBackgroundRole(QPalette::Button);
	m_corner->setAutoFillBackground(true);
	m_corner->resize(m_vsb->thickness() - 1, m_hsb->thickness() - 1);
	m_corner->setCursor(Qt::ArrowCursor);
}

void HistogramView::showHorizontalScrollBar() {

	m_hsb->setVisible(true);
	int w = scene()->width();
	int m = (w * scale()) - w;
	m_hsb->setRange(0, m);
	m_hsb->setPageStep(w);
	m_hsb->setSliderPosition(math::clip(m_offsetx, 0, m));
}

void HistogramView::showVerticalScrollBar() {

	m_vsb->setVisible(true);
	int h = scene()->height();
	int m = (h * scale()) - h;
	m_vsb->setRange(0, m);
	m_vsb->setPageStep(h);
	m_vsb->setSliderPosition(math::clip(m_offsety, 0, m));
}

void HistogramView::showScrollBars() {

	m_corner->setVisible(m_scale != 1);
	//int t = m_vsb->thickness() ;

	if (m_scale > 1) {
		showVerticalScrollBar();
		showHorizontalScrollBar();
		//only adjust when scrollbars first appear
		//setSceneRect(rect().adjusted(0, 0, -t, -t));
	}
	else {
		m_vsb->setHidden(true);
		m_hsb->setHidden(true);
		//setSceneRect(rect().adjusted(0, 0, t, t));
	}
	
}

void HistogramView::mouseReleaseEvent(QMouseEvent* e) {

	if (e->button() == Qt::MiddleButton) {

		if (!sceneRect().contains(e->pos()))
			return;

		if (scale() != 1) {
			m_old_scale = m_scale = 1;
			m_offsetx = m_offsety = 0;
			this->showScrollBars();
			//this->drawHistogram();
			//this->emitHistogramValue(e->position().toPoint());
		}
	}
}

void HistogramView::resizeEvent(QResizeEvent* e) {

	scene()->setSceneRect(rect().adjusted(0, 0, -2, -2));
	//dynamic_cast<HistogramScene*>(scene())->clearScene();

	int dy = (scale() - 1) * (e->size().height() - e->oldSize().height());

	m_offsetx = math::clip(m_offsetx, 0, int((scene()->width() * scale()) - scene()->width()));
	m_offsety = math::clip(m_offsety += dy, 0, int((scene()->height() * scale()) - scene()->height()));

	m_hsb->resize(width() - m_hsb->thickness() + 1, m_hsb->thickness());
	m_hsb->move(0, height() - m_hsb->thickness());
	m_vsb->resize(m_vsb->thickness(), height() - m_vsb->thickness() + 1);
	m_vsb->move(width() - m_vsb->thickness(), 0);
	m_corner->move(rect().bottomRight() - QPoint(m_corner->width() - 1, m_corner->height() - 1));

	this->showScrollBars();
	//histogramScene()->drawHistogram();
}

void HistogramView::wheelEvent(QWheelEvent* e) {

	//clearScene();
	/*QGraphicsView::wheelEvent(e);

	int dy = e->angleDelta().y() / 120;

	//if (m_histograms.size() == 0)
		//return;

	if (scale() + dy > 100)
		return;

	else if (scale() + dy < 1)
		return;

	m_scale += dy;

	float x = e->scenePosition().x();
	float y = e->scenePosition().y();
	int w = scene()->width();
	int h = scene()->height();

	//int x_old = x * oldScale();
	//int x_new = x * scale();
	m_offsetx += (x / oldScale()) * scale() - w / 2;// (x_new - x_old);


	//int y_old = y * oldScale();
	//int y_new = y * scale();
	m_offsety += ((y / oldScale()) + 8) * scale() - h / 2;// (y_new - y_old);

	m_old_scale = scale();

	m_offsetx = math::clip(m_offsetx, 0, (w * scale()) - w);
	m_offsety = math::clip(m_offsety, 0, (h * scale()) - h);

	if (scale() == 1)
		m_offsetx = m_offsety = 0;

	this->showScrollBars();
	//clearScene();
	//this->drawHistogram();
	//this->drawCursor(e->position().toPoint());
	this->emitHistogramValue(e->position().toPoint());*/
	//QGraphicsView::wheelEvent(e);
}
