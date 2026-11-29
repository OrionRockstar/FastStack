#pragma once
#include "Image.h"


/// <summary>
/// remove all fixed lengths(may be affecting size when scaling)
/// </summary>
class DigitalClock : public QLCDNumber {
	Q_OBJECT

public:
	DigitalClock(QWidget* parent = nullptr);

	void displayTime();
};




enum class RectBorder {
	None = 0,
	TopEdge,
	LeftEdge,
	RightEdge,
	BottomEdge,
	TopLeftCorner,
	TopRightCorner,
	BottomLeftCorner,
	BottomRightCorner
};



class Frame {

	int m_frame_width = 6;
	QRect m_inner_region;
	QRect m_left;
	QRect m_right;
	QRect m_top;
	QRect m_bottom;

public:
	Frame(const QRect& rect, int frame_width = 6);

	Frame() = default;

	int frameWidth()const { return m_frame_width; }

	void setFrameWidth(int frame_width) { m_frame_width = frame_width; }

	bool isOnFrame(const QPoint& p)const;

	RectBorder rectBorder(const QPoint& p)const;

	void resize(const QRect& rect);

	QCursor cursorAt(const QPoint& p, QCursor default_return_cursor = Qt::ArrowCursor);
};



class OpaqueStyle : public QProxyStyle {

	qreal m_opacity = 1.0;
public:
	OpaqueStyle(QStyle* style = nullptr) : QProxyStyle(style) {}

	OpaqueStyle(qreal opacity, QStyle* style = nullptr) : m_opacity(opacity), QProxyStyle(style) {}

	void setOpacity(qreal opacity) { m_opacity = opacity; }

	qreal opacity()const { return m_opacity; }
private:
	void drawComplexControl(QStyle::ComplexControl element, const QStyleOptionComplex* opt, QPainter* p, const QWidget* widget) const override {
		p->setOpacity(m_opacity);
		QProxyStyle::drawComplexControl(element, opt, p, widget);
	}

	void drawControl(QStyle::ControlElement element, const QStyleOption* opt, QPainter* p, const QWidget* widget = nullptr) const override {
		p->setOpacity(m_opacity);
		QProxyStyle::drawControl(element, opt, p, widget);
	}

	void drawItemPixmap(QPainter* p, const QRect& rect, int alignment, const QPixmap& pixmap) const override {
		p->setOpacity(m_opacity);
		QProxyStyle::drawItemPixmap(p, rect, alignment, pixmap);
	}

	void drawItemText(QPainter* p, const QRect& rect, int flags, const QPalette& pal, bool enabled, const QString& text, QPalette::ColorRole textRole = QPalette::ColorRole::Text) {
		p->setOpacity(m_opacity);
		QProxyStyle::drawItemText(p, rect, flags, pal, enabled, text, textRole);
	}

	void drawPrimitive(QStyle::PrimitiveElement element, const QStyleOption* opt, QPainter* p, const QWidget* widget) const override {
		p->setOpacity(m_opacity);
		QProxyStyle::drawPrimitive(element, opt, p, widget);
	}
};



class PushButton : public QPushButton {

protected:
	bool m_pressed = false;
	float m_opacity = 1.0f;
	QColor m_hover_color = Qt::blue;

public:
	PushButton(const QString& text, QWidget* parent = nullptr);

	PushButton(const QIcon& icon, const QString& text, QWidget* parent = nullptr);

	void setOpacity(double opacity) { m_opacity = opacity; update(); }

	void setMouseHoverColor(const QColor& color = Qt::blue) { m_hover_color = color; }

protected:
	virtual void mousePressEvent(QMouseEvent* e)override;

	virtual void mouseReleaseEvent(QMouseEvent* e)override;

	virtual void paintEvent(QPaintEvent* e)override;
};



class FlatPushButton : public PushButton {

	bool m_mouse_over = false;

public:
	FlatPushButton(const QString& text, QWidget* parent = nullptr);

	FlatPushButton(const QIcon& icon, const QString& text, QWidget* parent = nullptr);

private:
	void enterEvent(QEnterEvent* e);

	void leaveEvent(QEvent* e);

protected:
	virtual void paintEvent(QPaintEvent* e) override;
};



class LinkButton : public PushButton {

public:
	enum class Orientation {
		horizontal,
		vertical,
		diagonol
	};

	enum class State {
		linked,
		unlinked
	};

private:
	Orientation m_orientation = Orientation::vertical;
	bool m_mouse_over = false;
	bool m_enable_hover_highlight = false;
	QColor m_hover_color = { 169,69,255,169 };

public:
	LinkButton(QWidget* parent = nullptr);

	Orientation orientation()const { return m_orientation; }

	void setOrientation(Orientation orientation) { m_orientation = orientation; update(); }

	void enableHoverHighlight(bool enable) { m_enable_hover_highlight = enable; update(); }

private:
	void enterEvent(QEnterEvent* e)override;

	void leaveEvent(QEvent* e)override;

	void paintEvent(QPaintEvent* e) override;
};



class DialogTitleBar : public QWidget {
	Q_OBJECT

private:
	double m_opacity = 1.0;

	static const int m_titlebar_height = 28;
	const int m_button_dim = 20;

	QLinearGradient m_gradient;

	const QPixmap pm = QApplication::windowIcon().pixmap(22, 22);

	const QIcon m_shade_icon = QIcon("./Icons//shade-button-32.png");
	const QIcon m_unshade_icon = QIcon("./Icons//unshade-button-32.png");

	QButtonGroup* m_bg;
	bool m_shaded = false;

	QString m_title;
	const int m_label_offset = 30;

public:
	DialogTitleBar(QWidget* parent);

signals:
	void shadeWindow();

	void unshadeWindow();

	void iconPressed(Qt::MouseButtons button);

public:
	const QPixmap& pixmap()const { return pm; }

	QString title()const { return m_title; }

	void setTitle(const QString& text) { m_title = text; update(); }

	void resize(int width);

	static int titleBarHeight() { return m_titlebar_height; }

	void setOpacity(float opacity);

private:
	void mousePressEvent(QMouseEvent* e);

	void mouseMoveEvent(QMouseEvent* e);

	void paintEvent(QPaintEvent* e);
};



class Dialog : public QDialog {
	Q_OBJECT

private:
	QMenu* m_menu = nullptr;
	DialogTitleBar* m_titlebar = nullptr;

	QSize m_min_size;
	QSizeGrip* m_sg = nullptr;

//protected:
	QTimer* m_action_timer = nullptr;

protected:
	QSize m_default_size = QSize(100, 100);

	const double m_default_opacity = 0.975;
	const double m_event_opacity = 0.55;
	double m_opacity = m_default_opacity;

	const int m_shaded_width = 300;
	QSize m_pre_shade_size;
	const int m_border_width = 3;

	QPoint m_start_pos;
	bool m_moving = false;

	bool m_resizable = false;
	bool m_resizing = false;

private:
	QWidget* m_draw_area = nullptr;

public:
	Dialog(QWidget* parent, bool resizeable = false);

	QString title()const { return m_titlebar->title(); }

	void setTitle(const QString& text) { m_titlebar->setTitle(text); }

	void setOpacity(double opacity) { m_titlebar->setOpacity(m_opacity = opacity); setWindowOpacity(opacity); update(); }

	QWidget* drawArea()const { return m_draw_area; }

	void resizeDialog(int w, int h) { resizeMethod(w, h); }

	void resizeDialog(const QSize& size) { resizeMethod(size.width(), size.height()); }

signals:
	void windowClosed();

	void windowCreated();

protected:
	using QDialog::resize;

	void setDefaultSize(const QSize& size);

	virtual void resizeMethod(int w, int h);

	DialogTitleBar* titlebar()const { return m_titlebar; }

	virtual bool eventFilter(QObject* obj, QEvent* e)override;

	virtual void closeEvent(QCloseEvent* e)override;

	virtual void resizeEvent(QResizeEvent* e)override;

private:
	void mousePressEvent(QMouseEvent* e)override;

	void mouseMoveEvent(QMouseEvent* e)override;

	void mouseReleaseEvent(QMouseEvent* e)override;

protected:
	virtual void paintEvent(QPaintEvent* e)override;
};


/*class WindowSignals : public QWidget {
	Q_OBJECT

public:
	WindowSignals() {}

	~WindowSignals() {}

signals:
	void windowUpdated();

	void windowClosed();

	void windowCreated();
};*/
class CenteredText : public QProxyStyle {
public:
	CenteredText(QStyle* style = nullptr) : QProxyStyle(style) {}

private:
	void drawItemText(QPainter* painter, const QRect& rect, int flags, const QPalette& pal, bool enabled, const QString& text, QPalette::ColorRole textRole = QPalette::NoRole) const override {

		QProxyStyle::drawItemText(painter, rect, Qt::AlignCenter, pal, enabled, text);
	}
};



inline void addLabel(const QWidget* widget, QLabel* label, int spaces = 3) {

	label->setParent(widget->parentWidget());
	auto g = widget->geometry();
	int x = g.x();
	int y = g.y();
	int h = widget->sizeHint().height();
	int fh = label->fontMetrics().height();
	int tw = label->fontMetrics().horizontalAdvance(label->text() + QString(spaces, QChar(' ')));
	label->move(x - tw, ((2 * y) + h - fh) / 2);
}


class CheckablePushButton : public PushButton {

protected:
	QColor m_hover_color = Qt::blue;

public:
	CheckablePushButton(const QString& text, QWidget* parent = nullptr);

	CheckablePushButton(const QIcon& icon, const QString& text, QWidget* parent = nullptr);

	void setMouseHoverColor(const QColor& color = Qt::blue) { m_hover_color = color; }

	void paintEvent(QPaintEvent* event) override;
};



class FlatCheckablePushButton : public CheckablePushButton {

public:
	FlatCheckablePushButton(const QString& text, QWidget* parent = nullptr);

	FlatCheckablePushButton(const QIcon& icon, const QString& text, QWidget* parent = nullptr);

private:
	void enterEvent(QEnterEvent* e);

	void leaveEvent(QEvent* e);
};



struct IntValidator : QIntValidator {

	//IntValidator(int bottom, int top, QWidget* parent = nullptr) : QIntValidator(bottom, top, parent) {}
	using QIntValidator::QIntValidator;

	void fixup(QString& input) const;
};



struct DoubleValidator : QDoubleValidator {
	//DoubleValidator(double bottom, double top, int precision, QWidget* parent = nullptr) : QDoubleValidator(bottom, top, precision, parent) {}
	using QDoubleValidator::QDoubleValidator;

	void fixup(QString& input)const;
};



class LineEdit : public QLineEdit {

public:
	LineEdit(QWidget* parent = nullptr) : QLineEdit(parent) {}

	void addLabel(QLabel* label);

	void addSlider(QSlider* slider);
};



class IntLineEdit : public LineEdit {
	Q_OBJECT

private:
	int m_default = 0;
	QIntValidator* m_int_validator = nullptr;

	using LineEdit::setValidator;
	using LineEdit::validator;

public:
	IntLineEdit(int default_value, IntValidator* validator, QWidget* parent = nullptr);

	IntLineEdit(int default_value, int min, int max, QWidget* parent = nullptr);

	QIntValidator* intValidator()const { return m_int_validator; }

	int value()const { return this->text().toInt(); }

	void setValue(int value);

	void reset();

protected:
	virtual void paintEvent(QPaintEvent* e)override;
};



class DoubleLineEdit : public LineEdit {
	Q_OBJECT

private:
	double m_default = 0.0;
	QDoubleValidator* m_double_validator;

	using LineEdit::setValidator;
	using LineEdit::validator;
public:
	//make each line edit have it's own validator
	DoubleLineEdit(DoubleValidator* validator, QWidget* parent = nullptr);

	DoubleLineEdit(double default_value, DoubleValidator* validator, QWidget* parent = nullptr);

	DoubleLineEdit(double default_value, double min, double max, double precision, QWidget* parent = nullptr);

	DoubleLineEdit(double default_value, DoubleValidator* validator, int max_length, QWidget* parent = nullptr);

	const DoubleValidator* doubleValidator()const { return reinterpret_cast<const DoubleValidator*>(this->validator()); }

	float valuef()const { return this->text().toFloat(); }

	double value()const { return this->text().toDouble(); }

	void setValue(float value);

	void setValue(double value);

	///
	void removeEndDecimal();

	void addTrailingZeros();
	///
	void reset();

protected:
	virtual void paintEvent(QPaintEvent* e)override;
};



class ScrollBar : public QScrollBar {
	Q_OBJECT

	double m_opacity = 1.0;

	const int m_thickness = style()->pixelMetric(QStyle::PixelMetric::PM_ScrollBarExtent);

	const QColor hover_color = { 89,20,148 };
	const QColor action_color = { 69,0,128 };

	QStyle::SubControl m_current_sc = QStyle::SC_None;

	inline static const QStyle::SubControl sc_sb_addline = QStyle::SC_ScrollBarAddLine;
	inline static const QStyle::SubControl sc_sb_subline = QStyle::SC_ScrollBarSubLine;
	inline static const QStyle::SubControl sc_sb_slider = QStyle::SC_ScrollBarSlider;

public:
	ScrollBar(QWidget* parent = nullptr);

	ScrollBar(Qt::Orientation orientation, QWidget* parent = nullptr);

	int thickness()const { return m_thickness; }

	void setOpacity(double opacity) { m_opacity = opacity; }

private:
	QStyle::SubControl currentSC()const { return m_current_sc; }

	void mousePressEvent(QMouseEvent* e);

	void mouseReleaseEvent(QMouseEvent* e);

	void paintEvent(QPaintEvent* event);
};



class Slider : public QSlider {

	bool handle_active = false;
	bool mouse_over = false;
	QRect m_handle_rect;

	QPen m_pen = QPen(QColor(123, 0, 216), 1.5);
	QPen m_dpen = QPen(QColor(128, 128, 128), 1.5);
	QPen m_pressed_pen = QPen(QColor(0, 169, 216), 1.5);
	QBrush m_brush = QBrush({ 39,39,39 });

public:
	Slider(QWidget* parent = nullptr, Qt::Orientation orientation = Qt::Horizontal);

	int value()const { return sliderPosition(); }

	bool isMouseOverHandle();

	QRect handleRect()const;

private:
	void drawHandle(QPainter& p, QStyleOptionSlider& opt);

	bool event(QEvent* e);

	void mousePressEvent(QMouseEvent* e)override;

	void paintEvent(QPaintEvent* e)override;
};



class InputBase : public QObject {
	Q_OBJECT

protected:
	float m_slider_mult = 1.0;

	std::function<void()> m_le_to_slider;
	QMetaObject::Connection m_le_conn;
	QMetaObject::Connection m_slider_conn;

	QLabel* m_label = nullptr;
	LineEdit* m_line_edit = nullptr;
	Slider* m_slider = nullptr;

	virtual void lineEdited() = 0;
	virtual void sliderActioned(int) = 0;

	InputBase(const QString& label_txt, QWidget* parent = nullptr, float slider_multiplier = 1.0);
public:
signals:
	void actionTriggered(int);

	void editingFinished();

public:
	virtual void setSliderToLineEdit(std::function<void(int)> func = nullptr) = 0;

	virtual void setLineEditToSlider(std::function<void()> func = nullptr) = 0;

	QLabel* label()const { return m_label; }

	Slider* slider()const { return m_slider; }

	int sliderValue()const { return m_slider->value(); }

	void setSliderAttributes(int min, int max, int single_step = 1, int page_step = 10);

	void setSliderWidth(int w) { m_slider->resize(w, m_slider->style()->pixelMetric(QStyle::PM_SliderThickness)); }

	void setLineEditWidth(int w);

	//move by line_edit
	void move(int ax, int ay);

	void move(QPoint pos);

	QPoint pos()const { return m_line_edit->geometry().topLeft(); }

	void setEnabled(bool enable) {
		m_line_edit->setEnabled(enable);
		m_slider->setEnabled(enable);
	}

	virtual void reset() = 0;
};



class IntegerInput : public InputBase {

	IntLineEdit* m_ile = nullptr;

public:
	IntegerInput(const QString& label_txt, int default_value, IntValidator* validator, QWidget* parent = nullptr, float slider_multiplier = 1.0);

private:
	void lineEdited() {
		m_slider->setValue(m_ile->value() * m_slider_mult);
	}

	void sliderActioned(int) {
		m_ile->setValue(m_slider->value() / m_slider_mult);
	}

public:
	void setSliderToLineEdit(std::function<void(int)> func = nullptr);

	void setLineEditToSlider(std::function<void()> func = nullptr);

	IntLineEdit* lineEdit()const { return reinterpret_cast<IntLineEdit*>(m_line_edit); }

	int value()const { return m_ile->value(); }

	void reset() {
		m_ile->reset();
		m_le_to_slider();
	}
};



class DoubleInput : public InputBase {

	DoubleLineEdit* m_dle = nullptr;

public:
	DoubleInput(const QString& label_txt, double default_value, DoubleValidator* validator, QWidget* parent = nullptr, float slider_multiplier = 1.0);

private:
	void lineEdited() {
		m_slider->setValue(m_dle->value() * m_slider_mult);
	}

	void sliderActioned(int) {
		m_dle->setValue(m_slider->sliderPosition() / m_slider_mult);
	}

public:
	void setSliderToLineEdit(std::function<void(int)> func);

	void setLineEditToSlider(std::function<void()> func);

	DoubleLineEdit* lineEdit()const { return m_dle; }

	double value()const { return m_dle->value(); }

	float valuef()const { return m_dle->valuef(); }

	void setValue(double value) {
		m_dle->setValue(value);
		m_le_to_slider();
	}

	void setValue(float value) {
		m_dle->setValue(value);
		m_le_to_slider();
	}

	void reset() {
		m_dle->reset();
		m_le_to_slider();
	}
};



struct RadioButton : public QRadioButton {

	RadioButton(QWidget* parent = nullptr) : QRadioButton(parent) {
		QPalette pal(palette());
		pal.setBrush(QPalette::Text, QColor(123, 0, 216));
		pal.setBrush(QPalette::Active, QPalette::Base, QColor(196, 196, 196));
		setPalette(pal);
	}

	RadioButton(const QString& text, QWidget* parent = nullptr) : RadioButton(parent) {
		this->setText(text);

	}
};



class CheckBox : public QCheckBox {

	bool m_mouse_over_indicator = false;
	QRect m_highlight_rect;
public:
	CheckBox(QWidget* parent = nullptr);

	CheckBox(const QString& text, QWidget* parent = nullptr);

private:
	void computeHighlightRect();

	void mouseMoveEvent(QMouseEvent* e) override;

protected:
	virtual bool event(QEvent* e) override;

	virtual void paintEvent(QPaintEvent* e) override;
};



class CheckCrossBox : public CheckBox {

	QPen m_pen;
	QRect m_cross_rect;

public:
	CheckCrossBox(QWidget* parent = nullptr);

private:
	bool event(QEvent* e);

	void paintEvent(QPaintEvent* e);
};



class ComboBox : public QComboBox {
	Q_OBJECT

public:
	ComboBox(QWidget* parent = nullptr);

	void setWidth(int w);

	void showPopup()override;

protected:
	void paintEvent(QPaintEvent* e)override;
};



struct SpinBox : QSpinBox {

	SpinBox(QWidget* parent = nullptr);

	SpinBox(int value, int min, int max, QWidget* parent = nullptr);

	void addLabel(QLabel* label)const;

	void setLineEditStyle(QStyle* style) { this->lineEdit()->setStyle(style); }
};



class DoubleSpinBox : public QDoubleSpinBox {
	Q_OBJECT

public:
	DoubleSpinBox(QWidget* parent = nullptr);

	DoubleSpinBox(double value, double min, double max, int precision, QWidget* parent = nullptr);

	void addLabel(QLabel* label)const;

signals:
	void step(int steps);

private:
	void stepBy(int steps) {
		QDoubleSpinBox::stepBy(steps);
		emit step(steps);
	}
};



struct ComponentPushButton : public FlatCheckablePushButton {

	ComponentPushButton(const QString& text, QWidget* parent = nullptr);

	ComponentPushButton(const QIcon& icon, const QString& text, QWidget* parent = nullptr);
};



class CollapsableWidget : public QWidget {
	Q_OBJECT

private:
	const int m_titlebar_height = 30;
	QRect m_titlebar_rect;

	bool m_collapsed = false;
	CheckBox* m_checkbox = nullptr;
	QLabel* m_label = nullptr;
	FlatPushButton* m_collapse_pb = nullptr;
	QWidget* m_draw_area = nullptr;
	int m_section_height = 200;
	QPixmap m_collapse_icon;
	QPixmap m_expand_icon;

protected:
	using QWidget::resize;
	using QWidget::setGeometry;
	using QWidget::setMinimumSize;
	using QWidget::setMinimumHeight;
	using QWidget::setMinimumWidth;

public:
	CollapsableWidget(const QString txt, bool checkable, QWidget* parent = nullptr);

	void setSectionHeight(int h) { resize(width(), (m_section_height = h) + m_titlebar_height); }

	virtual void setWidth(int w) { resize(w, this->height()); }

	QWidget* drawArea()const { return m_draw_area; }

	void setArrowColor(const QColor& color);

	void setTitle(const QString& txt) { m_label->setText(txt); m_label->adjustSize(); }

	void setChecked(bool v) {

		if (m_checkbox) {
			m_checkbox->setChecked(v);
			m_draw_area->setEnabled(v);
		}
	}

	void enableItems(bool v) {

		if (m_checkbox) {
			m_checkbox->setEnabled(v);
			if (m_checkbox->isChecked())
				m_draw_area->setEnabled(v);
		}
		else
			m_draw_area->setEnabled(v);
	}

signals:
	void toggled(bool);

	void clicked(bool check);

	void heightChanged(int delta);

	void expanded();

	void collapsed();

public slots:
	void collapse();

	void expand();
private:
	void mousePressEvent(QMouseEvent* e);

	void resizeEvent(QResizeEvent* e);

	void paintEvent(QPaintEvent* e);
};



class SwitchWidget : public QWidget {
	Q_OBJECT

public:
	enum class State : uint8_t {
		OFF,
		ON
	};

private:
	class Handle : public QWidget {

	public:
		Handle(int radius, QWidget* parent = nullptr);

	private:
		void paintEvent(QPaintEvent* e);
	};

	State m_state = State::OFF;
	Handle* m_handle = nullptr;
	QPropertyAnimation* m_animation = nullptr;

	void setState(State state);

public:
	SwitchWidget(QWidget* parent = nullptr);

	State state()const { return m_state; }

	void turnOn() { setState(State::ON); }

	void turnOff() { setState(State::OFF); }

	bool isOn()const { return (state() == State::ON); }

	bool isOff()const { return (state() == State::OFF); }

signals:
	void stateChanged(State state);

private:
	void mouseReleaseEvent(QMouseEvent* e)override;

	void paintEvent(QPaintEvent* e)override;
};



class ScrollArea : public QScrollArea {

	const int m_scrollbar_thickness = style()->pixelMetric(QStyle::PixelMetric::PM_ScrollBarExtent);

public:
	ScrollArea(QWidget* parent = nullptr);

	void setOpacity(qreal opacity);

	int scrollbarThickness()const { return m_scrollbar_thickness; }

	QSize viewportSize()const {

		int dr = (isHorizontalScrollBarOn()) ? horizontalScrollBar()->height() : 0;
		int dc = (isVerticalScrollBarOn()) ? verticalScrollBar()->width() : 0;

		return QSize(width() - dc, height() - dr);
	}

	bool isHorizontalScrollBarOn()const { return (horizontalScrollBarPolicy() == Qt::ScrollBarAlwaysOn); }

	bool isVerticalScrollBarOn()const { return (verticalScrollBarPolicy() == Qt::ScrollBarAlwaysOn); }

	bool isHorizontalScrollBarOff()const { return (horizontalScrollBarPolicy() == Qt::ScrollBarAlwaysOff); }

	bool isVerticalScrollBarOff()const { return (verticalScrollBarPolicy() == Qt::ScrollBarAlwaysOff); }

	void showVerticalScrollBar() { setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn); }

	void hideVerticalScrollBar() { setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff); }

	void showHorizontalScrollBar() { setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn); }

	void hideHorizontalScrollBar() { setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); }

protected:
	virtual void wheelEvent(QWheelEvent* e)override { e->ignore(); }
};



class GroupBox : public QGroupBox {
	//CheckBox* m_cb;

public:
	GroupBox(QWidget* parent) : QGroupBox(parent) {}

	GroupBox(const QString& title, QWidget* parent) : QGroupBox(title, parent) {}

private:
	void paintEvent(QPaintEvent* event);
};



class ListWidget : public QListWidget {

public:
	ListWidget(QWidget* parent = nullptr);
};




class TableWidget : public QTableWidget {

	class RowDelegate : public QStyledItemDelegate {

		QModelIndex m_hover_index;
		bool m_drag = false;
		QColor m_color = QColor(69, 69, 255);

	public:
		void onIndexChange(const QModelIndex& index) { m_hover_index = index; }

		void onDrag() { m_drag = true; }

		void onDrop() { m_drag = false; }

		void setColor(const QColor& color = QColor(69, 69, 229)) { m_color = color; }

		void paint(QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index)const override;
	};

	RowDelegate* m_delegate = nullptr;
	QModelIndex m_hover_index;

public:
	TableWidget(QWidget* parent = nullptr);

protected:
	virtual bool eventFilter(QObject* obj, QEvent* e)override;

	virtual void mousePressEvent(QMouseEvent* e)override;

	virtual void mouseReleaseEvent(QMouseEvent* e)override;

	virtual void dropEvent(QDropEvent* e)override;
};



class GraphicsScene : public QGraphicsScene {

private:
	QPen m_cursor_pen;
	QColor m_cursor_color = { 150,69,255 };
	QPoint m_cursor_pos = {-1,-1};
	using QGraphicsScene::removeItem;
public:
	GraphicsScene(const QRectF& scene_rect, QObject* parent = nullptr);

	void setCursorColor(const QColor& color) { m_cursor_pen.setColor(color); }

	void setCursorThickness(int t) { m_cursor_pen.setWidth(t); }

	QPoint cursorPos()const { return m_cursor_pos; }

	void deleteItem(QGraphicsItem* item);

protected:
	virtual void drawForeground(QPainter* painter, const QRectF& rect) override;

	virtual void mouseMoveEvent(QGraphicsSceneMouseEvent* e) override;

	virtual bool event(QEvent* e)override;
};