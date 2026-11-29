#pragma once
#include "Histogram.h"
#include "CustomWidgets.h"
#include "qgraphicsscene.h"
#include "qgraphicsview.h"

struct HistogramValue{
	uint16_t pixel_low = 0;
	uint16_t pixel_high = 65535;
	uint32_t count = 0;
};


class HistogramScene : public GraphicsScene {
	Q_OBJECT

public:
	enum class GraphStyle : uint8_t {
		line,
		area,
		bars,
		dots
	};

private:
	int m_grid_offsetx = 0;
	int m_grid_offsety = 0;

	HistogramVector m_histograms;
	QRect m_hist_rect;
	bool m_clip = true;

	Component m_comp = Component::rgb_k;
	GraphStyle m_graph_style = GraphStyle::line;
	//QList<QGraphicsItem*> m_hist_items;
	using GraphicsScene::clear;

protected:
	const std::array<const QColor, 4> m_colors = { Qt::red, Qt::green, Qt::blue, Qt::white };

public:
	HistogramScene(const QRectF& rect, QObject* parent = nullptr);

	virtual void clearScene() { clear(); }

	Component component()const { return m_comp; }

	void setComponent(Component comp) { m_comp = comp; drawHistogram(); }

	GraphStyle graphStyle()const { return m_graph_style; }

	void setGraphStyle(GraphStyle style) { m_graph_style = style; drawHistogram(); }

	void clipHistogram(bool clip = true) { m_clip = clip; drawHistogram(); }

	bool isClippedHistogram()const { return m_clip; }

	void setHistogramRect(const QRect& rect) { m_hist_rect = rect; }

	template<typename T>
	void setHistogram(const Image<T>& img, Histogram::Resolution resolution);

	void setHistogram(const HistogramVector& histogram) {
		m_histograms = histogram;
		drawHistogram();
	}

	virtual void drawHistogram();

	void clearHistogram();

	void scrollGridBy(int dx, int dy);

signals:
	void histogramValue(uint16_t pixelValue_low, uint16_t pixelValue_high, uint32_t pixel_count)const;

protected:
	virtual bool event(QEvent* e)override;

	virtual void drawBackground(QPainter* painter, const QRectF& rect) override;

	virtual void mouseMoveEvent(QGraphicsSceneMouseEvent* e)override;

private:
	void emitHistogramValue(const QPoint& p)const;
};






//create custom histogram scene
class HistogramView : public QGraphicsView {
	Q_OBJECT

private:

	//HistogramVector m_histograms;

	int m_scale = 1;
	int m_old_scale = 1;
	bool m_clip = true;

	ScrollBar* m_vsb;
	ScrollBar* m_hsb;
	QWidget* m_corner;

	QRect m_hist_rect;
	int m_offsetx = 0;
	int m_offsety = 0;


public:
	HistogramView(const QSize& size, QWidget* parent = nullptr);

	HistogramScene* histogramScene()const { return dynamic_cast<HistogramScene*>(scene()); }

	//remove and just use scene
//signals:
	//void histogramValue(uint16_t pixelValue_low, uint16_t pixelValue_high, uint32_t pixel_count);

	//void leave();

private:
	void adjustHistogramRect();

	QRect computeHistogramRect()const;

	int scale()const { return m_scale; }

	int oldScale()const { return m_old_scale; }

	void addScrollBars();

	void showHorizontalScrollBar();

	void showVerticalScrollBar();

	void showScrollBars();

	void mouseReleaseEvent(QMouseEvent* e);

	void resizeEvent(QResizeEvent* e);

	void scrollContentsBy(int dx, int dy) {}

protected:
	virtual void wheelEvent(QWheelEvent* e);
};