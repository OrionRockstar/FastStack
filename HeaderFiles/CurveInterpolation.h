#pragma once
#include "pch.h"
#include "RGBColorSpace.h"
#include "Maths.h"


class Curve {
public:
	enum class Type : uint8_t {
		akima_spline,
		cubic_spline,
		linear
	};

private:
	template<typename T, int Offset>
	struct MyVector {
		std::unique_ptr<T[]> data;
		int m_offset = Offset;
		int m_size = 0;

		MyVector(int size) : m_size(size) {
			data = std::make_unique<T[]>(size);
		}
		MyVector() = default;
		~MyVector() {};

		T& operator[](int index) {
			return data[index + m_offset];
		}

		int size()const { return m_size; }
	};

	typedef std::vector < std::array<double, 4>> SplineCoefs;

	std::vector<QPointF> m_points = { QPointF(0,0), QPointF(1, 1) };
	SplineCoefs m_splc;
	Type m_type = Type::akima_spline;

	static bool comapare(const QPointF& a, const QPointF& b) { return (a.x() < b.x()); }

public:
	Curve() = default;

	Curve(const QPointF& a, const QPointF& b);

	void setInterpolation(Type type);

	void setDataPoints(const std::vector<QPointF>& pts);

	bool isIdentity()const;

private:
	bool validPoints()const;

	void computeCoeffecients();

	void cubicSplineCurve();

	void akimaSplineCurve();

	void linearCurve();

public:

	double interpolate(double pixel)const;

private:
	double akimaInterpolator(double pixel)const;

	double cubicInterpolator(double pixel)const;

	double linearInterpolator(double pixel)const;
};





class CurveTypeButtonGroup : public QWidget {
	Q_OBJECT

		QButtonGroup* m_bg;
public:
	CurveTypeButtonGroup(QWidget* parent);

	QAbstractButton* button(int id) {
		return m_bg->button(id);
	}
signals:
	void idClicked(int id);
};





//emit signal whenevever item(point) is activated/added/changed
class CurveItem : public QObject{
	Q_OBJECT

protected:

	Curve& m_curve;
	QGraphicsScene* m_scene = nullptr;

	QPen m_pen;
	QBrush m_brush;

	QGraphicsItem* m_current = nullptr;

	QPointF m_left_default = {0.0,0.0};
	QGraphicsItem* m_left = nullptr;
	QPointF m_right_default = { 1.0,0.0 };
	QGraphicsItem* m_right = nullptr;

	bool m_linked_ends = false;

	QGraphicsPathItem* m_curve_path = nullptr;
	QPolygonF m_curve_line;

	QList<QGraphicsItem*> m_item_list;

	QGraphicsItem* left()const { return m_left; }

	QGraphicsItem* right()const { return m_right; }

	CurveItem(Curve& curve, const QColor& color, QGraphicsScene& scene, float left_y, float right_y);
public:
	CurveItem(Curve& curve, const QColor& color, QGraphicsScene& scene);

	void setColor(const QColor& color);

	QList<QGraphicsItem*>& itemList() { return m_item_list; }

	int itemIndex(const QGraphicsItem* item)const { return m_item_list.indexOf(item); }

	int itemListSize()const { return m_item_list.size(); }

	static QPointF itemCenter(const QGraphicsItem* item);

	QGraphicsItem* currentItem()const { return m_current; }

	bool collidesRight(QGraphicsItem* item) { return item->collidesWithItem(right()); }

	bool isEnd(const QGraphicsItem* item)const { 
		if (item == left() || item == right())
			return true; 
		return false;
	}

	void setLinkEnds(bool enable) { m_linked_ends = enable; }

	bool isEndsLinked()const { return m_linked_ends; }

	QGraphicsItem* addItem(const QPointF& pos);

	void moveItem(QGraphicsItem* item, QPointF pos);

	void removeItem(QPointF point);

	void setCurveVisibility(bool visible);

	QGraphicsItem* nextItem();

	QGraphicsItem* previousItem();

	bool xPosExists(QGraphicsItem* item)const;

	virtual void render();

protected:
	QPointF itemCenterNormalized(const QGraphicsItem* item)const;
};






struct XRGB {
	int x = 0;
	uint8_t red = 0;
	uint8_t green = 0;
	uint8_t blue = 0;

	XRGB() = default;

	XRGB(int x, uint8_t r, uint8_t g, uint8_t b) : x(x), red(r), green(g), blue(b) {}

	XRGB(int x, const QColor& color) : x(x), red(color.red()), green(color.green()), blue(color.blue()) {}

	uint8_t& operator()(ColorComponent color) {
		using CC = ColorComponent;

		switch (color) {
		case CC::red:
			return red;

		case CC::green:
			return green;

		case CC::blue:
			return blue;
		}
		return red;
	}

	const uint8_t& operator()(ColorComponent color) const {
		using CC = ColorComponent;

		switch (color) {
		case CC::red:
			return red;

		case CC::green:
			return green;

		case CC::blue:
			return blue;
		}
		return red;

	}
};


class GradientImage {

	int m_poly = 1;

	Matrix m_coef;
	QImage m_src;

	Qt::Orientation m_direction = Qt::Horizontal;

public:
	enum Corner : uint8_t {
		none = 0x0000,
		top_left = 0x0001,
		top_right = 0x0002,
		bot_left = 0x0004,
		bot_right = 0x0008
	};

	typedef uint8_t Corner_t;

	const QImage& image()const { return m_src; }

	GradientImage(const QSize& size, Qt::Orientation orientation = Qt::Horizontal, int poly_degree = 1);

	GradientImage() = default;

private:
	double computePolynomial(const Matrix& coefficients, int x, int poly_degree);

	Matrix computeCoeficients(const std::vector<XRGB>& pts, ColorComponent cc, int poly_deg);

	Matrix computeCoeficients_RGB();

public:
	void setGradient(const std::vector<XRGB>& pts, float opacity = 1.0f);

	void setGradient(const std::vector<XRGB>& r, const std::vector<XRGB>& g, const std::vector<XRGB>& b, float opacity = 1.0f);

	void setGradientRGB(float opacity);

	void cutCorners(Corner_t corner_flags = Corner::none);
};





class CurveScene : public GraphicsScene {
	Q_OBJECT

protected:
	QGraphicsItem* m_current = nullptr;

	virtual CurveItem* curve()const = 0;

public:
	CurveScene(const QRect& rect, QObject* parent = nullptr) : GraphicsScene(rect, parent) {}

	QGraphicsItem* currentItem()const { return m_current; }

	virtual void updateCurrentValue(QPointF v);

	QString currentItemText()const;

signals:
	void itemSelected(QPointF value);

	void itemMoved(QPointF value);

	void endItem(bool);

public slots:
	void nextItem();

	void previousItem();

protected:
	virtual QPointF currentValue()const;

private:
	void drawBackground(QPainter* painter,const QRectF& rect) override;

	void mousePressEvent(QGraphicsSceneMouseEvent* event);

	void mouseMoveEvent(QGraphicsSceneMouseEvent* event);

	void mouseReleaseEvent(QGraphicsSceneMouseEvent* event);
};
