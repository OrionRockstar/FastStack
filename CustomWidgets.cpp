#include "pch.h"
#include "CustomWidgets.h"
#include "Maths.h"
#include "ImageWindow.h"

DigitalClock::DigitalClock(QWidget* parent) : QLCDNumber(parent) {

	QTimer* timer = new QTimer(this);
	connect(timer, &QTimer::timeout, this, &DigitalClock::displayTime);

	timer->start(500);
	displayTime();

	this->setAutoFillBackground(true);

	QPalette p(this->palette());
	p.setColor(QPalette::Button, Qt::black);
	p.setColor(QPalette::ButtonText, QColor(0,199,0));
	p.setColor(QPalette::Light, QColor(0, 99, 0));
	p.setColor(QPalette::Dark, QColor(0, 99, 0));

	this->setPalette(p);
}

void DigitalClock::displayTime() {

	auto time = QTime::currentTime().toString("hh:mm");

	this->display(time);
}



Frame::Frame(const QRect& rect, int frame_width) : m_frame_width(frame_width) {

	this->resize(rect);
}

bool Frame::isOnFrame(const QPoint& p)const {

	if (m_inner_region.contains(p))
		return false;

	if (m_left.contains(p))
		return true;
	else if (m_right.contains(p))
		return true;
	else if (m_top.contains(p))
		return true;
	else if (m_bottom.contains(p))
		return true;

	return false;
}

RectBorder Frame::rectBorder(const QPoint& p)const {

	bool l = m_left.contains(p);
	bool r = m_right.contains(p);
	bool t = m_top.contains(p);
	bool b = m_bottom.contains(p);

	if (l && t)
		return RectBorder::TopLeftCorner;

	if (l && b)
		return RectBorder::BottomLeftCorner;

	if (r && t)
		return RectBorder::TopRightCorner;

	if (r && b)
		return RectBorder::BottomRightCorner;

	if (t)
		return RectBorder::TopEdge;

	if (l)
		return RectBorder::LeftEdge;

	if (r)
		return RectBorder::RightEdge;

	if (b)
		return RectBorder::BottomEdge;

	return RectBorder::None;
}

void Frame::resize(const QRect& rect) {

	m_left = QRect(rect.topLeft(), QSize(frameWidth(), rect.height()));
	m_right = QRect(QPoint(rect.right() - frameWidth() + 1, rect.y()), QSize(frameWidth(), rect.height()));
	m_top = QRect(rect.topLeft(), QSize(rect.width(), frameWidth()));
	m_bottom = QRect(QPoint(rect.x(), rect.bottom() - frameWidth() + 1), QSize(rect.width(), frameWidth()));
	m_inner_region = QRect(QPoint(m_left.right(), m_top.bottom()), QPoint(m_right.left(), m_bottom.top()));
}

QCursor Frame::cursorAt(const QPoint& p, QCursor default_return_cursor) {

	if (m_inner_region.contains(p))
		return default_return_cursor;

	bool l = m_left.contains(p);
	bool r = m_right.contains(p);
	bool t = m_top.contains(p);
	bool b = m_bottom.contains(p);

	if ((l && t) || (r && b))
		return Qt::SizeFDiagCursor;

	else if ((l && b) || (r && t))
		return Qt::SizeBDiagCursor;

	else if (l || r)
		return Qt::SizeHorCursor;

	else if (t || b)
		return Qt::SizeVerCursor;

	else
		return default_return_cursor;
}




PushButton::PushButton(const QString& text, QWidget* parent) : QPushButton(text, parent) {

	this->setAutoDefault(false);
	this->setStyleSheet("QToolTip {border : 0px solid dark gray; background: solid dark gray; color: white}");
}

PushButton::PushButton(const QIcon& icon, const QString& text, QWidget* parent) : PushButton(text, parent) {

	this->setIcon(icon);
}

void PushButton::mousePressEvent(QMouseEvent* e) {

	//setDown(true);
	m_pressed = true;
	QPushButton::mousePressEvent(e);
	//emit pressed();
	//e->accept();
}

void PushButton::mouseReleaseEvent(QMouseEvent* e) {

	setDown(false);
	if (hitButton(e->pos())) {
		if (isCheckable())
			click();
		emit released();
	}
	m_pressed = false;
	e->accept();
}

void PushButton::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	QStyleOptionButton opt;
	this->initStyleOption(&opt);
	p.setOpacity(m_opacity);

	if (hitButton(mapFromGlobal(QCursor::pos())) && isEnabled())
		opt.palette.setBrush(QPalette::Button, m_hover_color);

	//style()->drawPrimitive(QStyle::PE_PanelButtonCommand, &opt, &p);
	//style()->drawControl(QStyle::CE_PushButtonLabel, &opt, &p);
	style()->drawControl(QStyle::CE_PushButton, &opt, &p, this);
	e->accept();
}




FlatPushButton::FlatPushButton(const QString& text, QWidget* parent) : PushButton(text, parent) {

	this->setFlat(true);
}

FlatPushButton::FlatPushButton(const QIcon& icon, const QString& text, QWidget* parent) : FlatPushButton(text, parent) {

	this->setIcon(icon);
}

void FlatPushButton::enterEvent(QEnterEvent* e) {

	//if (isEnabled())
		//this->setFlat(false);
	m_mouse_over = true;

	QPushButton::enterEvent(e);
}

void FlatPushButton::leaveEvent(QEvent* e) {

	//if (isEnabled())
		//this->setFlat(true);
	m_mouse_over = false;
	QPushButton::leaveEvent(e);
}

void FlatPushButton::paintEvent(QPaintEvent* e) {

	//if (!isEnabled())
		//this->setFlat(true);
	QPainter p(this);
	p.setOpacity(m_opacity);

	QPen pen;
	pen.setColor(QColor(169, 169, 169));
	pen.setWidth(2);
	p.setPen(pen);

	if (m_mouse_over && isEnabled()) {
		if (isDown())
			p.fillRect(rect(), { 69,0,169,139 });
		else
			p.fillRect(rect(), { 169,69,255,169 });
		p.drawRect(rect());
	}
	//if (m_mouse_over) {
		//if (isDown())
			//p.setPen(QPen(QColor(69,169,255 ),4));
		//if (isEnabled())
			//p.drawRect(rect());
	//}

	icon().paint(&p, rect());

	//p.setPen(palette().color(QPalette::ButtonText));
	p.setPen(Qt::white);
	p.drawText(rect(), Qt::AlignCenter, text());
	//QPushButton::paintEvent(e);
}





LinkButton::LinkButton(QWidget* parent) : PushButton("", parent) {

	this->resize(30, 30);
	this->setCheckable(true);
	this->setAutoDefault(false);
	this->setFlat(true);
	this->setChecked(true);
}

void LinkButton::enterEvent(QEnterEvent* e) {
	m_mouse_over = true;
	PushButton::enterEvent(e);
}

void LinkButton::leaveEvent(QEvent* e) {
	m_mouse_over = false;
	PushButton::leaveEvent(e);
}

void LinkButton::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	QPen pen;
	pen.setWidth(3);
	pen.setColor(QColor(169, 169, 169));
	pen.setCapStyle(Qt::RoundCap);
	p.setPen(pen);
	p.setRenderHint(QPainter::Antialiasing);

	if (m_enable_hover_highlight && m_mouse_over && isEnabled())
		p.fillRect(rect(), m_hover_color);

	if (m_mouse_over) {
		if (isDown())
			p.setPen(QPen(QColor(69,169,255),3));
		if (isEnabled())
			p.drawRect(rect());
	}
	p.setPen(pen);

	switch (m_orientation) {
	case Orientation::diagonol:
		p.rotate(45);
		p.translate(width() / 4, -height() / 2);
		break;
	case Orientation::horizontal:
		p.rotate(90);
		p.translate(0, -height());
		break;
	default:
		0;
	}

	QPainterPath path;
	int x = 10, y = 8, w = 10, h = 14;
	int right = x + w, bottom = y + h;
	int r = 2, _2r = 2 * r;
	int mid_y = y + h / 2;
	QRect rect(right - _2r, y, _2r, _2r);

	path.moveTo(x + r, y);
	path.lineTo(right - r, y);
	path.arcTo(rect, 90, -90);

	if (isChecked())
		path.lineTo(right, bottom - r); 
	else {
		path.lineTo(right, mid_y - 3);
		path.moveTo(right, mid_y + 3);
		path.lineTo(right, bottom - r);
	}

	rect.moveTopLeft({ right - _2r, bottom - _2r });
	path.arcTo(rect, 0, -90);
	path.lineTo(x + r, bottom);
	rect.moveTopLeft({ x, bottom - _2r });
	path.arcTo(rect, 270, -90);


	if (isChecked())
		path.lineTo(x, y + r);
	else {
		path.lineTo(x, mid_y + 3);
		path.moveTo(x, mid_y - 3);
		path.lineTo(x, y + r);
	}

	rect.moveTopLeft({ x,y });
	path.arcTo(rect, 180, -90);

	p.scale(width() / 30.0, height() / 30.0);
	p.drawPath(path);

	//p.drawRoundedRect(10, 8, 10, 14, 2, 2);
	p.drawLine(15, 6, 15, 10);
	p.drawLine(15, 20, 15, 24);
}





DialogTitleBar::DialogTitleBar(QWidget* parent) : QWidget(parent) {

	this->setFixedHeight(m_titlebar_height);
	int w = (parent) ? parentWidget()->width() : 300;
	this->setGeometry(0, 0, w, m_titlebar_height);

	QPalette pal(palette());
	pal.setColor(QPalette::Window, QColor(69, 0, 128));
	pal.setColor(QPalette::Inactive,QPalette::Window, QColor(128, 128, 128));

	pal.setColor(QPalette::Button, QColor(39, 39, 39));
	pal.setColor(QPalette::Inactive, QPalette::Button, QColor(128, 128, 128));

	pal.setColor(QPalette::Accent, QColor(0, 0, 69));
	pal.setColor(QPalette::Inactive, QPalette::Accent, QColor(128, 128, 128));
	this->setPalette(pal);

	m_gradient = QLinearGradient(0, 0, 0, height());
	m_gradient.setColorAt(0.0, QColor(0, 0, 69));
	m_gradient.setColorAt(0.5, QColor(69, 0, 128));
	m_gradient.setColorAt(1.0, QColor(0, 0, 69));

	m_bg = new QButtonGroup(this);
	m_bg->setExclusive(true);

	m_bg->addButton(new PushButton(QIcon("./Icons//close-button-32.png"), "", this), 1);
	connect(m_bg->button(1), &QPushButton::released, parent, &QWidget::close);

	m_bg->addButton(new PushButton(m_shade_icon, "", this), 2);
	auto onShade = [this]() {
		if (m_shaded == false) {
			m_shaded = true;
			m_bg->button(2)->setIcon(m_unshade_icon);
			emit shadeWindow();
		}
		else {
			m_shaded = false;
			m_bg->button(2)->setIcon(m_shade_icon);
			emit unshadeWindow();
		}
	};
	connect(m_bg->button(2), &QPushButton::released, this, onShade);

	for (auto button : m_bg->buttons()) {
		button->setPalette(palette());
		button->resize(m_button_dim, m_button_dim);
		button->setIconSize({ 18, 18 });
		button->move(width() - 4 - (m_bg->id(button) * m_button_dim), 4);
		button->setCursor(Qt::CursorShape::ArrowCursor);
	}

	this->setMouseTracking(true);
	this->show();
}

void DialogTitleBar::resize(int width) {
	QWidget::resize(width, m_titlebar_height);

	for (auto button : m_bg->buttons())
		button->move(width - 4 - (m_bg->id(button) * m_button_dim), 4);
}

void DialogTitleBar::setOpacity(float opacity) {

	m_opacity = opacity;
	for (auto b : m_bg->buttons())
		reinterpret_cast<PushButton*>(b)->setOpacity(opacity);
	update();
}

void DialogTitleBar::mousePressEvent(QMouseEvent* e) {

	if (pm.rect().contains(e->pos())) {
		emit iconPressed(e->buttons());
		e->accept();
	}
	else
		e->ignore();
}

void DialogTitleBar::mouseMoveEvent(QMouseEvent* e) {
	e->ignore();
}

void DialogTitleBar::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	p.setOpacity(m_opacity);

	QPen pen;
	pen.setWidth(2);
	pen.setColor(palette().color(palette().currentColorGroup(), QPalette::Accent));
	p.setPen(pen);

	if (this->isActiveWindow()) 
		p.fillRect(rect(), m_gradient);
	else
		p.fillRect(rect(), palette().color(QPalette::Window));

	p.drawRect(rect());

	p.drawPixmap(3, 3, pm);

	pen.setColor(Qt::white);
	p.setPen(pen);
	p.drawText(QRect(m_label_offset, 3, m_bg->button(2)->x() - m_label_offset - 5, 20), QTextOption::WordWrap,title());
}




Dialog::Dialog(QWidget* parent, bool resizable) : m_resizable(resizable), QDialog(parent) {

	this->setMinimumSize(50, DialogTitleBar::titleBarHeight());

	m_titlebar = new DialogTitleBar(this);
	m_titlebar->setGeometry(0, 0, width(), DialogTitleBar::titleBarHeight());

	auto sv = [this](bool v) {
		for (auto child : children()) {
			auto w = dynamic_cast<QWidget*>(child);
			if (w && w != titlebar())
				w->setVisible(v);
		}};

	auto shade = [this, sv]() {
		if (m_sg) 
			m_sg->setHidden(true); 
		m_pre_shade_size = size();
		m_min_size = minimumSize(); 
		sv(false);
		//QSize s = { math::min(m_shaded_width, width()),DialogTitleBar::titleBarHeight() };
		QSize s = { math::min(300,width()),DialogTitleBar::titleBarHeight()};
		this->setMinimumSize(s);
		this->resize(s);
	};

	auto unshade = [this, sv]() {
		if (m_sg)
			m_sg->setHidden(false);
		sv(true);
		this->setMinimumSize(m_min_size);
		this->resize(m_pre_shade_size);
	};

	connect(m_titlebar, &DialogTitleBar::shadeWindow, this, shade);
	connect(m_titlebar, &DialogTitleBar::unshadeWindow, this, unshade);

	m_draw_area = new QWidget(this);
	m_draw_area->setCursor(Qt::ArrowCursor);
	drawArea()->setGeometry(m_border_width, DialogTitleBar::titleBarHeight(), width() - m_border_width, height() - DialogTitleBar::titleBarHeight());

	this->setAttribute(Qt::WA_DeleteOnClose);
	this->setAttribute(Qt::WA_TranslucentBackground);
	this->setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);

	//get rid of
	if (resizable) {
		//m_sg = new QSizeGrip(this);
		//m_sg->setFixedSize(12, 12);
		//m_sg->move(rect().bottomRight() - QPoint(m_sg->width(), m_sg->height()));
		//m_sg->setToolTip("Right-click to restore to default size.");
		//m_sg->installEventFilter(this);
	}

	m_action_timer = new QTimer(this);
	m_action_timer->setSingleShot(true);
	connect(m_action_timer, &QTimer::timeout, this, [this]() { this->setOpacity(m_event_opacity); });

	emit windowCreated();
}

void Dialog::setDefaultSize(const QSize& size) { 

	m_default_size = size + QSize(2 * m_border_width, DialogTitleBar::titleBarHeight() + m_border_width);
	this->resize(m_default_size);
}

void Dialog::resizeMethod(int w, int h) {

	this->resize(w + 2 * m_border_width, h + DialogTitleBar::titleBarHeight() + m_border_width);
	//m_titlebar->resize(width());
	//drawArea()->setGeometry(m_border_width, DialogTitleBar::titleBarHeight(), width() - 2 * m_border_width, height() - DialogTitleBar::titleBarHeight() - m_border_width);
}

bool Dialog::eventFilter(QObject* obj, QEvent* e) {

	if (obj == m_sg) {
		if (e->type() == QEvent::MouseButtonPress)
			if (reinterpret_cast<QMouseEvent*>(e)->buttons() == Qt::LeftButton) {
				this->setWindowOpacity(m_event_opacity);
				m_resizing = true;
			}
		if (e->type() == QEvent::MouseButtonRelease)
			if (reinterpret_cast<QMouseEvent*>(e)->button() == Qt::LeftButton) {
				this->setWindowOpacity(m_default_opacity);
				m_resizing = false;
			}

		if (e->type() == QEvent::Leave) {
			this->setWindowOpacity(m_default_opacity);
			m_resizing = false;
		}
	}

	return false;
}

void Dialog::closeEvent(QCloseEvent* e) {

	QWidget::closeEvent(e);
	emit windowClosed();
	e->accept();
}

void Dialog::resizeEvent(QResizeEvent* e) {

	QDialog::resizeEvent(e);

	//move into resize method
	m_titlebar->resize(width());
	drawArea()->setGeometry(m_border_width, DialogTitleBar::titleBarHeight(), width() - 2 * m_border_width, height() - DialogTitleBar::titleBarHeight() - m_border_width);

	//if (m_sg)
		//m_sg->move(rect().bottomRight() - QPoint(m_sg->width() + m_border_width, m_sg->height() + m_border_width));

	e->accept();
}

void Dialog::mousePressEvent(QMouseEvent* e) {

	if (e->buttons() == Qt::LeftButton && childAt(e->pos()) == m_titlebar) {
		m_action_timer->start(500);
		m_start_pos = e->pos();
		m_moving = true;
	}
}

void Dialog::mouseMoveEvent(QMouseEvent* e) {

	if (e->buttons() == Qt::LeftButton && m_moving) {

		if (m_action_timer->id() != Qt::TimerId::Invalid) {
			m_action_timer->stop();
			this->setOpacity(m_event_opacity);
		}
		this->move(geometry().topLeft() + (e->pos() - m_start_pos));		
	}
}

void Dialog::mouseReleaseEvent(QMouseEvent* e) {

	if (e->button() == Qt::RightButton && childAt(e->pos()) == m_sg) {
		m_resizing = true;
		this->resize(m_default_size);
		m_resizing = false;
	}

	if (e->button() == Qt::LeftButton) {

		if (m_action_timer->id() != Qt::TimerId::Invalid)
			m_action_timer->stop();

		if (m_moving)
			this->setOpacity(m_default_opacity);

		m_moving = false;
		m_resizing = false;
	}

}

void Dialog::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	p.setOpacity(m_opacity);

	QPen pen;

	pen.setColor(QColor(69, 69, 69));
	pen.setWidth(2 * m_border_width);
	p.setPen(pen);
	p.drawRect(this->rect());

	if (palette().currentColorGroup() == QPalette::Active)
		pen.setColor(QColor(69, 0, 128, 128));
	else
		pen.setColor(QColor(128, 128, 128));

	pen.setWidth(2);
	p.setPen(pen);
	p.drawRect(this->rect());
	p.fillRect(drawArea()->geometry(), palette().color(QPalette::Window));
}





CheckablePushButton::CheckablePushButton(const QString& text, QWidget* parent) : PushButton(text, parent) {

	this->setCheckable(true);
	this->setAutoDefault(false);
	QPalette pal(palette());
	pal.setBrush(QPalette::ButtonText, Qt::white);
	this->setPalette(pal);
}

CheckablePushButton::CheckablePushButton(const QIcon& icon, const QString& text, QWidget* parent) : CheckablePushButton(text, parent) {

	this->setIcon(icon);
}

void CheckablePushButton::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	p.setOpacity(m_opacity);
	QStyleOptionButton opt;
	initStyleOption(&opt);
	QPalette pal(this->palette());

	if (isChecked())
		pal.setColor(QPalette::Button, QColor(89, 89, 89));

	//if (isDown())
		//pal.setBrush(QPalette::Button, palette().brush(QPalette::Button));
		//std::cout<< this->backgroundRole() << '\n';
	/*if (opt.state & QStyle::State_Off) {
		//std::cout << "SSS\n";
		pal.setBrush(QPalette::Button, palette().brush(QPalette::Button));
		pal.setBrush(QPalette::ButtonText, Qt::red);
	}

	if (opt.state & QStyle::State_On) {
		pal.setBrush(QPalette::Button, QColor(69, 69, 69));
		pal.setBrush(QPalette::ButtonText, Qt::white);
	}*/


	//if (opt.state & QStyle::State_MouseOver)
	if (hitButton(mapFromGlobal(QCursor::pos())) && isEnabled())
		pal.setBrush(QPalette::Button, m_hover_color);

	//if (m_pressed)
	
	opt.palette = pal;

	//QStyle::PE_PanelButtonCommand
	//style()->drawControl(QStyle::CE_PushButton, &opt, &p);
	style()->drawPrimitive(QStyle::PE_PanelButtonCommand, &opt, &p);
	p.drawText(rect(), Qt::AlignCenter, text());	
	icon().paint(&p, rect());

	if (isChecked()) {
		p.setPen(QPen(QColor(169, 69, 255), 2));
		p.setRenderHint(QPainter::Antialiasing);
		p.drawRoundedRect(rect().adjusted(1,1,-1,-1), 1, 1);
	}
	//style()->drawControl(QStyle::CE_PushButtonLabel, &opt, &p);
	//style()->drawControl(QStyle::CE_PushButton, &opt, &p, this);
}




FlatCheckablePushButton::FlatCheckablePushButton(const QString& text, QWidget* parent) : CheckablePushButton(text, parent) {

	this->setFlat(true);
}

FlatCheckablePushButton::FlatCheckablePushButton(const QIcon& icon, const QString& text, QWidget* parent) : FlatCheckablePushButton(text, parent) {

	this->setIcon(icon);
}

void FlatCheckablePushButton::enterEvent(QEnterEvent* e) {

	if (isEnabled())
		this->setFlat(false);

	QPushButton::enterEvent(e);
}

void FlatCheckablePushButton::leaveEvent(QEvent* e) {

	if (isEnabled())
		this->setFlat(true);

	QPushButton::leaveEvent(e);
}





void IntValidator::fixup(QString& input) const {

	int val = input.toInt();

	if (val > top())
		val = top();
	else if (val < bottom())
		val = bottom();

	input = QString::number(val);
}

void DoubleValidator::fixup(QString& input) const {

	double val = input.toDouble();

	if (val > top())
		val = top();
	else if (val < bottom())
		val = bottom();

	input = QString::number(val, 'd', decimals());
}



void LineEdit::addLabel(QLabel* label) {

	int x = geometry().x();
	int y = geometry().y();
	int h = geometry().height();
	int fh = label->fontMetrics().height();
	int tw = label->fontMetrics().horizontalAdvance(label->text());

	label->move(x - tw, ((2 * y) + h - fh) / 2);
}

void LineEdit::addSlider(QSlider* slider) {

	int x = geometry().topRight().x();
	int y = geometry().topRight().y();
	int h = geometry().height();
	int sh = slider->style()->pixelMetric(QStyle::PM_SliderThickness);

	slider->move(x + 15, ((2 * y) + h - sh) / 2);
}




IntLineEdit::IntLineEdit(int default_value, IntValidator* validator, QWidget* parent) : m_default(default_value), LineEdit(parent) {

	this->setValidator(m_int_validator = validator);
	validator->setParent(this);
	this->setValue(default_value);
	this->resize(85, 30);
	this->setAlignment(Qt::AlignHCenter);
}

IntLineEdit::IntLineEdit(int default_value, int min, int max, QWidget* parent) : m_default(default_value), LineEdit(parent) {
	
	this->setValidator(m_int_validator = new IntValidator(min, max, this));
	this->setValue(default_value);
	this->resize(85, 30);
	this->setAlignment(Qt::AlignHCenter);
}

void IntLineEdit::setValue(int value) {

	auto txt = QString::number(value);
	m_int_validator->fixup(txt);
	this->setText(txt);
}

void IntLineEdit::reset() {
	setValue(m_default);
}

void IntLineEdit::paintEvent(QPaintEvent* e) {

	LineEdit::paintEvent(e);
	if (value() < intValidator()->bottom() || intValidator()->top() < value()) {
		QPainter p(this);
		p.setRenderHint(QPainter::Antialiasing);
		p.setPen(Qt::red);
		p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 2, 2);
	}
}



//have line edit adjust width based on precision?
DoubleLineEdit::DoubleLineEdit(DoubleValidator* validator, QWidget* parent) : LineEdit(parent) {
	this->setFocusPolicy(Qt::ClickFocus);
	this->setValidator(validator);
	validator->setParent(this);
	this->resize(85, 30);
	this->setAlignment(Qt::AlignHCenter);

	connect(this, &QLineEdit::editingFinished, this, &DoubleLineEdit::addTrailingZeros);
	connect(this, &QLineEdit::editingFinished, this, &DoubleLineEdit::removeEndDecimal);
}

DoubleLineEdit::DoubleLineEdit(double default_value, double min, double max, double precision, QWidget* parent) : m_default(default_value), LineEdit(parent) {

	//this->setFocusPolicy(Qt::ClickFocus);
	this->setValidator(m_double_validator = new DoubleValidator(min, max, precision, this));
	this->resize(85, 30);
	this->setAlignment(Qt::AlignHCenter);

	connect(this, &QLineEdit::editingFinished, this, &DoubleLineEdit::addTrailingZeros);
	connect(this, &QLineEdit::editingFinished, this, &DoubleLineEdit::removeEndDecimal);
}

DoubleLineEdit::DoubleLineEdit(double default_value, DoubleValidator* validator, QWidget* parent) : m_default(default_value), LineEdit(parent) {

	this->setFocusPolicy(Qt::ClickFocus);
	this->setValidator(validator);
	validator->setParent(this);
	this->setValue(default_value);
	this->resize(85, 30);
	this->setAlignment(Qt::AlignHCenter);

	connect(this, &QLineEdit::editingFinished, this, &DoubleLineEdit::addTrailingZeros);
	connect(this, &QLineEdit::editingFinished, this, &DoubleLineEdit::removeEndDecimal);
}

DoubleLineEdit::DoubleLineEdit(double default_value, DoubleValidator* validator, int max_length, QWidget* parent) : DoubleLineEdit(default_value, validator, parent) {

	this->setMaxLength(max_length);
}

void DoubleLineEdit::setValue(float value) {
	QString str = QString::number(value, 'f', maxLength());

	this->doubleValidator()->fixup(str);

	if (str.length() > maxLength())
		str = str.sliced(0, maxLength());


	if (str[str.length() - 1] == '.')
		str.removeLast();

	this->setText(str);
}

void DoubleLineEdit::setValue(double value) {

	QString str = QString::number(value, 'f', 6);
	this->doubleValidator()->fixup(str);

	if (str.length() > maxLength())
		str = str.sliced(0, maxLength());


	if (str[str.length() - 1] == '.')
		str.removeLast();

	this->setText(str);
}

void DoubleLineEdit::removeEndDecimal() {
	QString str = this->text();

	if (str[str.length() - 1] == '.')
		str.removeLast();

	this->setText(str);
}

void DoubleLineEdit::addTrailingZeros() {
	auto validator = reinterpret_cast<const DoubleValidator*>(this->validator());

	this->setText(QString::number(this->text().toDouble(), 'f', validator->decimals()));
}

void DoubleLineEdit::reset() {
	this->setValue(m_default);
}

void DoubleLineEdit::paintEvent(QPaintEvent* e) {

	LineEdit::paintEvent(e);

	if (value() < doubleValidator()->bottom() || doubleValidator()->top() < value()) {
		QPainter p(this);
		p.setRenderHint(QPainter::Antialiasing);
		p.setPen(Qt::red);
		p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 2, 2);
	}
}



ScrollBar::ScrollBar(QWidget* parent) : QScrollBar(parent) {
	this->setAttribute(Qt::WA_NoMousePropagation);

	QPalette pal;
	pal.setBrush(QPalette::Active, QPalette::Button, QColor(169, 169, 169));
	pal.setBrush(QPalette::Inactive, QPalette::Button, QColor(169, 169, 169));
	pal.setBrush(QPalette::Disabled, QPalette::Button, QColor(69, 69, 69));
	pal.setBrush(QPalette::Window, QColor(39, 39, 39));
	pal.setBrush(QPalette::WindowText, QColor(0, 0, 0));
	this->setPalette(pal);
}

ScrollBar::ScrollBar(Qt::Orientation orientation, QWidget* parent) : ScrollBar(parent) {
	this->setOrientation(orientation);
}

void ScrollBar::mousePressEvent(QMouseEvent* e) {

	if (e->buttons() == Qt::LeftButton) {
		QStyleOptionSlider opt;
		initStyleOption(&opt);
		m_current_sc = style()->hitTestComplexControl(QStyle::CC_ScrollBar, &opt, e->pos(), this);
	}

	QScrollBar::mousePressEvent(e);
}

void ScrollBar::mouseReleaseEvent(QMouseEvent* e) {
	
	m_current_sc = QStyle::SC_None;
	QScrollBar::mouseReleaseEvent(e);
}

void ScrollBar::paintEvent(QPaintEvent* event) {

	QPainter p(this);
	p.setOpacity(m_opacity);

	QStyleOptionSlider opt;
	initStyleOption(&opt);

	auto groove = style()->subControlRect(QStyle::CC_ScrollBar, &opt, QStyle::SC_ScrollBarGroove);
	p.fillRect(groove, QColor(69, 69, 69));

	const auto subcontrol = style()->hitTestComplexControl(QStyle::CC_ScrollBar, &opt, mapFromGlobal(QCursor::pos()));
	bool no_button = (QApplication::mouseButtons() == Qt::NoButton);

	//add-line
	opt.subControls = sc_sb_addline;
	if (subcontrol == QStyle::SC_ScrollBarAddLine && no_button)
		opt.palette.setBrush(QPalette::Button, hover_color);
	
	else if (currentSC() == QStyle::SC_ScrollBarAddLine)
		opt.palette.setBrush(QPalette::Button, action_color);

	style()->drawComplexControl(QStyle::CC_ScrollBar, &opt, &p, this);
	//

	//sub-line
	opt.palette = this->palette();
	opt.subControls = sc_sb_subline;
	if (subcontrol == QStyle::SC_ScrollBarSubLine && no_button) 
		opt.palette.setBrush(QPalette::Button, hover_color);
	
	else if (currentSC() == sc_sb_subline)
		opt.palette.setBrush(QPalette::Button, action_color);

	style()->drawComplexControl(QStyle::CC_ScrollBar, &opt, &p, this);
	//

	//handle
	opt.palette = this->palette();
	opt.subControls = sc_sb_slider;
	if (subcontrol == sc_sb_slider && no_button)
		opt.palette.setBrush(QPalette::Button, hover_color);

	else if (currentSC() == sc_sb_slider)
		opt.palette.setBrush(QPalette::Button, action_color);

	style()->drawComplexControl(QStyle::CC_ScrollBar, &opt, &p, this);
}




Slider::Slider(QWidget* parent, Qt::Orientation orientation) : QSlider(orientation, parent) {

	connect(this, &QSlider::actionTriggered, this, [this]() { 
		m_handle_rect = handleRect(); 
		mouse_over = isMouseOverHandle();
		});
	QPalette pal;
	pal.setBrush(QPalette::Button, QColor(129, 129, 129));
	pal.setBrush(QPalette::Disabled, QPalette::Button, QColor(96, 96, 96));
	pal.setBrush(QPalette::Active, QPalette::Highlight, QColor(123, 0, 216));
	pal.setBrush(QPalette::Inactive, QPalette::Highlight, QColor(39, 39, 39));
	pal.setBrush(QPalette::Disabled, QPalette::Highlight, QColor(69, 69, 69));
	this->setPalette(pal);

}

bool Slider::isMouseOverHandle() {
	return m_handle_rect.contains(mapFromGlobal(QCursor::pos()));
}

QRect Slider::handleRect()const {
	QStyleOptionSlider opt;
	initStyleOption(&opt);
	return style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle);
}

void Slider::drawHandle(QPainter& p, QStyleOptionSlider& opt) {

	m_handle_rect = style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle);
	auto pt = m_handle_rect.center().toPointF();

	pt.ry() += m_pen.widthF() - 0.5;

	pt.rx() += 0.5;
	qreal r = (m_handle_rect.height() - (2 * m_pen.widthF())) / 2;

	p.setPen((isEnabled()) ? m_pen : m_dpen);
	
	p.setBrush(m_brush);


	if (handle_active)
		p.setPen(m_pressed_pen);

	if (handle_active || mouse_over)
		p.setBrush(QColor(99, 0, 169));

	p.drawEllipse(pt, r, r);
}

bool Slider::event(QEvent* e) {

	if (e->type() == QEvent::ToolTip) {

		if (!toolTip().isEmpty()) {
			QStyleOptionSlider opt;
			initStyleOption(&opt);
			if (style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle).contains(mapFromGlobal(QCursor::pos())))
				QToolTip::showText(QCursor::pos(), toolTip(), this);
		}
		return true;
	}

	if (e->type() == QEvent::MouseButtonRelease)
		handle_active = false;

	if (e->type() == QEvent::HoverMove) {
		if (isEnabled()) {
			bool over = isMouseOverHandle();
			if (!mouse_over && over) {
				mouse_over = true;
				update();
			}
			else if (mouse_over && !over) {
				mouse_over = false;
				update();
			}
		}
	}

	if (e->type() == QEvent::Leave)
		mouse_over = false;

	return QSlider::event(e);
}

void Slider::mousePressEvent(QMouseEvent* e) {

	if (e->buttons() == Qt::LeftButton)
		handle_active = isMouseOverHandle();

	QSlider::mousePressEvent(e);
}

void Slider::paintEvent(QPaintEvent* event) {

	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	QStyleOptionSlider opt;
	initStyleOption(&opt);

	opt.subControls = QStyle::SC_SliderGroove;
	style()->drawComplexControl(QStyle::CC_Slider, &opt, &p, this);

	opt.subControls = QStyle::SC_SliderHandle;
	drawHandle(p, opt);
}




InputBase::InputBase(const QString& label_txt, QWidget* parent, float slider_multiplier) : m_slider_mult(slider_multiplier), QObject(parent) {

	m_label = new QLabel(label_txt, parent);
	m_slider = new Slider(parent);

	connect(m_slider, &QSlider::actionTriggered, this, &InputBase::actionTriggered);
}

void InputBase::setLineEditWidth(int w) {

	int dw = w - m_line_edit->width();

	m_line_edit->resize(w, m_line_edit->height());
	m_slider->move(m_slider->pos() + QPoint(dw, 0));
}

void InputBase::setSliderAttributes(int min, int max, int single_step, int page_step) {

	m_slider->setRange(min, max);
	m_slider->setSingleStep(single_step);
	m_slider->setPageStep(page_step);
}

void InputBase::move(int ax, int ay) {

	QPoint pos(ax, ay);
	QPoint dp = pos - m_line_edit->pos();

	m_label->move(m_label->pos() + dp);
	m_line_edit->move(pos);
	//gap between line edit and slider is 15
	m_slider->move(m_slider->pos() + dp);
}

void InputBase::move(QPoint pos) {
	move(pos.x(), pos.y());
}





IntegerInput::IntegerInput(const QString& label_txt, int default_value, IntValidator* validator, QWidget* parent, float slider_multiplier) : InputBase(label_txt, parent, slider_multiplier) {

	m_line_edit = m_ile = new IntLineEdit(default_value, validator, parent);
	connect(m_line_edit, &QLineEdit::editingFinished, this, &InputBase::editingFinished);

	m_line_edit->addLabel(m_label);
	m_line_edit->addSlider(m_slider);

	if (validator)
		m_slider->setRange(validator->bottom() * slider_multiplier, validator->top() * slider_multiplier);

	m_slider->setValue(default_value * slider_multiplier);

	setSliderToLineEdit(nullptr);
	setLineEditToSlider(nullptr);
}

void IntegerInput::setSliderToLineEdit(std::function<void(int)> func) {

	disconnect(m_slider_conn);
	if (func)
		m_slider_conn = connect(this, &InputBase::actionTriggered, this, func);
	else
		m_slider_conn = connect(this, &InputBase::actionTriggered, this, &IntegerInput::sliderActioned);
}

void IntegerInput::setLineEditToSlider(std::function<void()> func) {

	disconnect(m_le_conn);
	if (func) {
		m_le_to_slider = func;
		m_le_conn = connect(this, &InputBase::editingFinished, this, func);
	}
	else {
		m_le_to_slider = std::bind(&IntegerInput::lineEdited, this);
		m_le_conn = connect(this, &InputBase::editingFinished, this, &IntegerInput::lineEdited);
	}
}




DoubleInput::DoubleInput(const QString& label_txt, double default_value, DoubleValidator* validator, QWidget* parent, float slider_multiplier) : InputBase(label_txt, parent, slider_multiplier) {
	
	m_line_edit = m_dle = new DoubleLineEdit(default_value, validator, parent);
	connect(m_line_edit, &QLineEdit::editingFinished, this, &InputBase::editingFinished);

	m_line_edit->addLabel(m_label);
	m_line_edit->addSlider(m_slider);

	if (validator)
		m_slider->setRange(validator->bottom() * slider_multiplier, validator->top() * slider_multiplier);

	m_slider->setValue(default_value * slider_multiplier);

	setSliderToLineEdit(nullptr);
	setLineEditToSlider(nullptr);
}

void DoubleInput::setSliderToLineEdit(std::function<void(int)> func) {

	disconnect(m_slider_conn);
	if (func)
		m_slider_conn = connect(this, &InputBase::actionTriggered, this, func);
	else
		m_slider_conn = connect(this, &InputBase::actionTriggered, this, &DoubleInput::sliderActioned);
}

void DoubleInput::setLineEditToSlider(std::function<void()> func) {

	disconnect(m_le_conn);
	if (func) {
		m_le_to_slider = func;
		m_le_conn = connect(this, &InputBase::editingFinished, this, func);
	}
	else {
		m_le_to_slider = std::bind(&DoubleInput::lineEdited, this);
		m_le_conn = connect(this, &InputBase::editingFinished, this, &DoubleInput::lineEdited);
	}
}




CheckBox::CheckBox(QWidget* parent) : QCheckBox(parent) {


	QPalette pal(palette());
	pal.setBrush(QPalette::Text, QColor(169, 0, 255));
	//pal.setColor(QPalette::Text, QColor(0, 255, 0));
	pal.setColor(QPalette::Disabled, QPalette::Text, QColor(69, 69, 69));
	this->setPalette(pal);
	computeHighlightRect();
}

CheckBox::CheckBox(const QString& text, QWidget* parent) : CheckBox(parent) {
	this->setText(text);
}

void CheckBox::computeHighlightRect() {
	QStyleOptionButton opt;
	initStyleOption(&opt);
	int w = style()->pixelMetric(QStyle::PM_IndicatorWidth, &opt, this);
	int h = style()->pixelMetric(QStyle::PM_IndicatorHeight, &opt, this);
	m_highlight_rect = { 0, (height() - h) / 2, w, h };
}

void CheckBox::mouseMoveEvent(QMouseEvent* e) {

	if (m_highlight_rect.contains(e->pos())) {
		if (m_mouse_over_indicator == false) {
			m_mouse_over_indicator = true;
			update();
		}
		m_mouse_over_indicator = true;
	}
	else {
		if (m_mouse_over_indicator == true) {
			m_mouse_over_indicator = false;
			update();
		}
		m_mouse_over_indicator = false;
	}
}

bool CheckBox::event(QEvent* e) {

	if (e->type() == QEvent::Leave)
		m_mouse_over_indicator = false;
	if (e->type() == QEvent::Resize)
		computeHighlightRect();

	return QCheckBox::event(e);
}

void CheckBox::paintEvent(QPaintEvent* e) {

	QCheckBox::paintEvent(e);

	if (m_mouse_over_indicator) {
		QPainter p(this);
		p.fillRect(m_highlight_rect, { 128,169,255,128 });
	}
}




CheckCrossBox::CheckCrossBox(QWidget* parent) : CheckBox(parent) {

	this->setStyleSheet("QCheckBox {background-color: transparent;}");
	//m_pen.setColor(palette().text().color());
	m_pen.setColor(QColor(169, 0, 0));
	m_pen.setWidth(2);
	m_cross_rect = rect().adjusted(3, 3, -3, -3);
}

bool CheckCrossBox::event(QEvent* e) {

	if (e->type() == QEvent::Resize)
		m_cross_rect = rect().adjusted(3, 3, -3, -3);

	return CheckBox::event(e);
}

void CheckCrossBox::paintEvent(QPaintEvent* e) {

	if (!isChecked()) {
		QPainter p(this);
		p.setPen(m_pen);
		p.setRenderHint(QPainter::Antialiasing);
		p.drawLine(m_cross_rect.topLeft(), m_cross_rect.bottomRight());
		p.drawLine(m_cross_rect.topRight(), m_cross_rect.bottomLeft());
	}

	CheckBox::paintEvent(e);
}





ComboBox::ComboBox(QWidget* parent) : QComboBox(parent) {

	QPalette pal;
	pal.setColor(QPalette::Window, QColor(99, 99, 99));
	pal.setColor(QPalette::Text, Qt::white);
	pal.setColor(QPalette::Active,QPalette::Button, QColor(99, 99, 99));
	pal.setColor(QPalette::ButtonText, Qt::white);
	pal.setColor(QPalette::Highlight, QColor(69, 0, 169, 169));
	pal.setColor(QPalette::Inactive, QPalette::Window, QColor(109, 109, 109));
	this->setPalette(pal);
	this->view()->setPalette(pal);

	view()->parentWidget()->setStyleSheet("QWidget {border: 1px solid rgba(69,0,169,39);}");
}

void ComboBox::setWidth(int w) {

	this->resize(w, height());
}

void ComboBox::showPopup() {

	QComboBox::showPopup();
	view()->parentWidget()->move(mapToGlobal(QPoint(0, height())));
}

void ComboBox::paintEvent(QPaintEvent* e) {

	QComboBox::paintEvent(e);

	if (isEnabled()) {
		QPainter p(this);
		p.setPen(QColor(69, 0, 169));
		p.drawRect(rect().adjusted(0, 0, -1, -1));
	}
}




SpinBox::SpinBox(QWidget* parent) : QSpinBox(parent) {
	QPalette pal;
	pal.setBrush(QPalette::WindowText, Qt::black);
}

SpinBox::SpinBox(int value, int min, int max, QWidget* parent) : SpinBox(parent) {

	this->setRange(min, max);
	this->setValue(value);
}

void SpinBox::addLabel(QLabel* label)const {

	int x = geometry().x();
	int y = geometry().y();
	int h = geometry().height();
	int fh = label->fontMetrics().height();
	int tw = label->fontMetrics().horizontalAdvance(label->text());

	label->move(x - tw, ((2 * y) + h - fh) / 2);
}




DoubleSpinBox::DoubleSpinBox(QWidget* parent) : QDoubleSpinBox(parent) {
	
	QPalette pal;
	pal.setBrush(QPalette::WindowText, Qt::black);
	this->setPalette(pal);
}

DoubleSpinBox::DoubleSpinBox(double value, double min, double max, int precision, QWidget* parent) : DoubleSpinBox(parent) {

	this->setRange(min, max);
	this->setValue(value);
	this->setDecimals(precision);
}

void DoubleSpinBox::addLabel(QLabel* label)const {

	int x = geometry().x();
	int y = geometry().y();
	int h = geometry().height();
	int fh = label->fontMetrics().height();
	int tw = label->fontMetrics().horizontalAdvance(label->text());

	label->move(x - tw, ((2 * y) + h - fh) / 2);
}




ComponentPushButton::ComponentPushButton(const QString& text, QWidget* parent) : FlatCheckablePushButton(text, parent) {

	this->setAutoFillBackground(true);
	this->setBackgroundRole(QPalette::ColorRole::Dark);

	//this->setFlat(true);
	//this->setAutoDefault(false);
	//this->setCheckable(true);
	//this->setAutoExclusive(true);

	QPalette pal(palette());
	pal.setColor(QPalette::ButtonText, Qt::white);
	this->setPalette(pal);

	QFont font = this->font();
	font.setPointSize(8);
	this->setFont(font);
	//this->resize(this->fontMetrics().horizontalAdvance(text) + 10, this->size().height());
}

ComponentPushButton::ComponentPushButton(const QIcon& icon, const QString& text, QWidget* parent) : ComponentPushButton(text, parent) {

	this->setIcon(icon);
	//this->setAutoFillBackground(true);
	//this->setBackgroundRole(QPalette::ColorRole::Dark);

	//this->setFlat(true);
	//this->setAutoDefault(false);
	//this->setCheckable(true);
	//this->setAutoExclusive(true);

	//QFont font = this->font();
	//font.setPointSize(8);
	//this->setFont(font);
}



//pnly half size
CollapsableWidget::CollapsableWidget(const QString txt, bool checkable, QWidget* parent) : QWidget(parent) {

	this->setMinimumSize(100,m_titlebar_height);
	this->resize(400, m_section_height + m_titlebar_height);

	m_draw_area = new QWidget(this);
	m_draw_area->setGeometry(0, m_titlebar_height, width(), height() - m_titlebar_height);
	QPalette pal(m_draw_area->palette());
	pal.setBrush(QPalette::ColorRole::Window, QColor(54,54,54));
	m_draw_area->setPalette(pal);
	m_draw_area->setAutoFillBackground(true);

	if (checkable) {
		m_checkbox = new CheckBox("", this);
		m_checkbox->move(5, 7);
		m_checkbox->setChecked(true);
		connect(m_checkbox, &QCheckBox::toggled, this, &CollapsableWidget::toggled);
		connect(m_checkbox, &QCheckBox::toggled, m_draw_area, &QWidget::setEnabled);
		connect(m_checkbox, &QCheckBox::clicked, this, &CollapsableWidget::clicked);
		//connect(m_checkbox, &QCheckBox::clicked, m_draw_area, &QWidget::setEnabled);
	}

	m_label = new QLabel(txt, this);
	if (m_checkbox)
		m_label->move(30, 5);
	else
		m_label->move(5, 5);

	m_expand_icon = m_collapse_icon = style()->standardPixmap(QStyle::SP_ToolBarVerticalExtensionButton);
	m_collapse_icon = m_collapse_icon.transformed(QTransform().rotate(180));
	setArrowColor(Qt::green);

	m_collapse_pb = new FlatPushButton(m_collapse_icon, "", this);
	m_collapse_pb->setFixedSize(m_titlebar_height, m_titlebar_height);
	m_collapse_pb->move(width() - m_collapse_pb->width(), 0);
	connect(m_collapse_pb, &PushButton::released, this, [this]() { (m_collapsed) ? expand() : collapse(); });

	this->show();
}

void CollapsableWidget::setArrowColor(const QColor& color) {

	//opacity
	float o = color.alpha() / 255.0f;

	QPixmap pm = style()->standardPixmap(QStyle::SP_ToolBarVerticalExtensionButton);
	QImage img = pm.toImage();

	for (int y = 0; y < img.height(); ++y) {
		for (int x = 0; x < img.width(); ++x) {
			QColor pixelColor = img.pixelColor(x, y);
			if (pixelColor != Qt::transparent) {
				img.setPixelColor(x, y, { color.red(), color.green(), color.blue(), pixelColor.alpha() });
			}
		}
	}

	m_expand_icon = m_collapse_icon = QPixmap::fromImage(img);
	m_collapse_icon = m_collapse_icon.transformed(QTransform().rotate(180));
}

void CollapsableWidget::collapse() {

	m_collapsed = true;
	this->resize(width(), m_titlebar_height);
	m_draw_area->hide();
	m_collapse_pb->setIcon(m_expand_icon);

	emit heightChanged(-m_section_height);
	emit collapsed();
}

void CollapsableWidget::expand() {

	m_collapsed = false;
	this->resize(width(), m_section_height + m_titlebar_height);
	m_draw_area->show();
	m_collapse_pb->setIcon(m_collapse_icon);

	emit heightChanged(m_section_height);
	emit expanded();
}

void CollapsableWidget::mousePressEvent(QMouseEvent* e) {

	QWidget::mousePressEvent(e);
	if (m_titlebar_rect.contains(e->pos()))
		(m_collapsed) ? expand() : collapse();
}

void CollapsableWidget::resizeEvent(QResizeEvent* e) {

	QWidget::resizeEvent(e);
	m_titlebar_rect = QRect(0, 0, width(), m_titlebar_height);
	m_draw_area->setGeometry(0, m_titlebar_height, width(), (m_collapsed) ? 0 : m_section_height);
	m_collapse_pb->move(width() - m_collapse_pb->width(), 0);
}

void CollapsableWidget::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	p.fillRect(0, 0, width(), m_titlebar_height, QColor(69, 0, 128, 128));
	QWidget::paintEvent(e);
}





SwitchWidget::Handle::Handle(int radius, QWidget* parent) : QWidget(parent) {

	this->setAttribute(Qt::WA_TransparentForMouseEvents);
	this->resize(radius * 2, radius * 2);
}

void SwitchWidget::Handle::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);

	QPainterPath path;
	path.arcTo(rect(), 0, 360);
	p.fillPath(path, Qt::gray);
}

SwitchWidget::SwitchWidget(QWidget* parent) : QWidget(parent) {

	setFixedSize(90, 30);
	m_handle = new Handle(14,this);
	setState(State::OFF);
	//m_handle->move(height() / 2 - m_handle->width() / 2, height() / 2 - m_handle->width() / 2);

	m_animation = new QPropertyAnimation(m_handle, "pos", this);
	m_animation->setDuration(100);
	show();
}

void SwitchWidget::setState(State state) {

	m_state = state;

	QPoint p1 = QPoint(height() / 2 - m_handle->width() / 2, height() / 2 - m_handle->width() / 2);
	QPoint p2 = QPoint(width() - height() / 2 - m_handle->width() / 2, height() / 2 - m_handle->width() / 2);

	if (this->state() == State::OFF)
		m_handle->move(p1);
	else
		m_handle->move(p2);
}

void SwitchWidget::mouseReleaseEvent(QMouseEvent* e) {

	if (e->button() == Qt::LeftButton && rect().contains(e->pos())) {

		QPoint p1 = QPoint(height() / 2 - m_handle->width() / 2, height() / 2 - m_handle->width() / 2);
		QPoint p2 = QPoint(width() - height() / 2 - m_handle->width() / 2, height() / 2 - m_handle->width() / 2);

		if (state() == State::OFF) {
			m_state = State::ON;
			m_animation->setStartValue(p1);
			m_animation->setEndValue(p2);
		}
		else {
			m_state = State::OFF;
			m_animation->setStartValue(p2);
			m_animation->setEndValue(p1);
		}

		emit stateChanged(m_state);
		QWidget::mouseReleaseEvent(e);
		m_animation->start();
	}
	else
		QWidget::mouseReleaseEvent(e);
}

void SwitchWidget::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);

	QPainterPath path;
	QRect r = rect();
	int h = r.height();
	path.moveTo(h / 2, 0);
	path.arcTo(0, 0, h, h, 90, 180);
	path.lineTo(r.width() - h, h);
	path.arcTo(r.width() - h, 0, h, h, 270, 180);
	path.closeSubpath();

	p.setPen(Qt::white);

	if (m_state == State::OFF) {	
		p.fillPath(path, QColor(69, 69, 69));
		QFont f(font());
		f.setBold(false);
		this->setFont(f);
		p.drawText(width() - 3 * height() / 2, height() / 2 - fontMetrics().height() / 2, width() - 2 * height(), height() / 2 + fontMetrics().height(), 0, "OFF");
	}
	else {
		p.fillPath(path, QColor(99, 99, 99));
		QFont f(font());
		f.setBold(true);
		this->setFont(f);
		p.drawText(2 * height() / 3, height() / 2 - fontMetrics().height() / 2, width() - 2 * height(), height() / 2 + fontMetrics().height(), 0, "ON");
	}

	if (!isEnabled())
		p.fillPath(path, QColor(39, 39, 39, 99));

	p.setPen(QPen(QColor(69, 0, 169), 1));
	p.drawPath(path);

}





ScrollArea::ScrollArea(QWidget* parent) : QScrollArea(parent) {

	QPalette pal;
	pal.setBrush(QPalette::Window, QColor(128, 128, 128));
	this->setPalette(pal);
}

void ScrollArea::setOpacity(qreal opacity) {

	QPalette pal = palette();
	QColor c = pal.color(QPalette::Window);
	c.setAlpha(opacity * 255);
	pal.setBrush(QPalette::Window, c);

	c = pal.color(QPalette::Button);
	c.setAlpha(opacity * 255);
	pal.setBrush(QPalette::Button, c);

	this->setPalette(pal);
}


void GroupBox::paintEvent(QPaintEvent* event) {
	QStylePainter p(this);
	QStyleOptionGroupBox opt;
	initStyleOption(&opt);

	int text_width = QFontMetrics(font()).horizontalAdvance(title());
	int text_height = QFontMetrics(font()).height();
	int text_margin = QFontMetrics(font()).xHeight();
	int text_beginX = (opt.rect.width() / 2) - (text_width / 2);
	int text_endX = text_beginX + text_width;

	QPen pen;
	pen.setColor(QColor(95, 45, 145));
	pen.setWidthF(1.75);
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(pen);

	int radius = 5;

	int y_offset = (text_height / 2);
	const QRect draw_rect = { opt.rect.x() + 1, opt.rect.y() + 1 + y_offset, opt.rect.width() - 2, opt.rect.height() - 2 - y_offset };
	const QRect radius_rect = draw_rect.adjusted(radius, radius, -radius, -radius);

	if (title() != "") {
		QList<QPointF> points;
		double dtheta = (2 * std::numbers::pi * 15) / 360;

		QPoint point = draw_rect.topLeft();
		p.drawLine(QPoint(point.x() + radius + 1, point.y()), { text_beginX - text_margin, point.y() });

		point = draw_rect.topRight();
		p.drawLine(QPoint(point.x() - radius - 1, point.y()), { text_endX + text_margin, point.y() });

		point = radius_rect.topLeft();
		for (double theta = std::numbers::pi / 2; theta <= std::numbers::pi; theta += dtheta)
			points.push_back(QPointF(point.x() + radius * cos(theta), point.y() - radius * sin(theta)));

		point = radius_rect.bottomLeft();
		for (double theta = std::numbers::pi; theta <= 3 * std::numbers::pi / 2; theta += dtheta)
			points.push_back(QPointF(point.x() + radius * cos(theta), point.y() - radius * sin(theta)));

		point = radius_rect.bottomRight();
		for (double theta = 3 * std::numbers::pi / 2; theta <= 2 * std::numbers::pi; theta += dtheta)
			points.push_back(QPointF(point.x() + radius * cos(theta), point.y() - radius * sin(theta)));

		point = radius_rect.topRight();
		for (double theta = 0; theta <= std::numbers::pi / 2; theta += dtheta)
			points.push_back(QPointF(point.x() + radius * cos(theta), point.y() - radius * sin(theta)));

		p.drawPolyline(QPolygonF(points));
	}
	else
		p.drawRoundedRect(draw_rect, radius, radius);

	p.setPen(Qt::white);
	p.drawText((opt.rect.width() / 2) - (text_width / 2), opt.rect.y() + text_height / 2 + text_margin, title());
}



ListWidget::ListWidget(QWidget* parent) : QListWidget(parent) {

	this->setDragDropMode(QAbstractItemView::DragDropMode::InternalMove);

	QPalette p;
	p.setBrush(QPalette::ColorRole::AlternateBase, QColor(169, 69, 255));
	this->setPalette(p);

	this->setVerticalScrollBar(new ScrollBar(this));
	this->setHorizontalScrollBar(new ScrollBar(this));

	this->setAlternatingRowColors(true);
}




void TableWidget::RowDelegate::paint(QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index)const {

	QStyleOptionViewItem opt = option;
	initStyleOption(&opt, index);

	if (m_hover_index.row() == index.row() && !m_drag) {
		if (opt.state.testFlag(QStyle::State_Selected))
			opt.palette.setBrush(QPalette::Highlight, m_color);
		else
			opt.backgroundBrush = m_color;
	}

	//if (opt.state.testFlag(QStyle::State_HasFocus))
		//opt.state ^= QStyle::State_HasFocus;
	opt.state &= ~QStyle::State_HasFocus;

   ((option.widget) ? option.widget->style() : QApplication::style())->drawControl(QStyle::CE_ItemViewItem, &opt, p);
}

TableWidget::TableWidget(QWidget* parent) : QTableWidget(parent) {
	//m_delegate = new RowDelegate();
	this->setItemDelegate(m_delegate = new RowDelegate());
	

	viewport()->installEventFilter(this);
	viewport()->setAttribute(Qt::WA_Hover);

	QPalette palette = this->palette();
	palette.setBrush(QPalette::Base, QColor(69, 69, 69));
	palette.setBrush(QPalette::AlternateBase, QColor(99, 99, 99));
	palette.setBrush(QPalette::Highlight, QColor(69, 0, 128, 128));
	palette.setBrush(QPalette::Text, Qt::white);
	palette.setBrush(QPalette::HighlightedText, Qt::white);
	this->setPalette(palette);

	this->setShowGrid(false);
	this->setSelectionBehavior(QAbstractItemView::SelectRows);
	this->setSelectionMode(QAbstractItemView::SingleSelection);
	//this->setFocusPolicy(Qt::NoFocus);
	this->setEditTriggers(QAbstractItemView::NoEditTriggers);
	//this->grabKeyboard();

	this->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
	this->verticalHeader()->hide();
	this->horizontalHeader()->setMinimumSectionSize(25);
	this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	this->horizontalHeader()->setFont(QFont("Calibri"));
	this->horizontalHeader()->setHighlightSections(false);
}

bool TableWidget::eventFilter(QObject* obj, QEvent* e) {

	if (obj == viewport()) {
		switch (e->type()) {
		case QEvent::MouseButtonPress: {
			if (rowAt(reinterpret_cast<QMouseEvent*>(e)->pos().y()) == -1)
				clearSelection();
			break;
		}
		case QEvent::HoverMove: {
			auto index = indexAt(viewport()->mapFromGlobal(QCursor::pos()));
			if (index.row() != m_hover_index.row()) {
				m_delegate->onIndexChange(m_hover_index = index);
				viewport()->update();
			}

			break;
		}
		case QEvent::HoverLeave: {
			m_delegate->onIndexChange(m_hover_index = QModelIndex());
			viewport()->update();
		}
		}
	}

	return false;
}

void TableWidget::mousePressEvent(QMouseEvent* e) {

	if (e->buttons() == Qt::LeftButton) {
		if (dragEnabled()) {
			m_delegate->onIndexChange(m_hover_index = indexAt(viewport()->mapFromGlobal(QCursor::pos())));
			m_delegate->onDrag();
			viewport()->update();
		}
	}
	QTableWidget::mousePressEvent(e);
}

void TableWidget::mouseReleaseEvent(QMouseEvent* e) {

	if (dragEnabled()) {
		m_delegate->onDrop();
		viewport()->update();
	}
	QTableWidget::mousePressEvent(e);
}

void TableWidget::dropEvent(QDropEvent* e) {

	m_delegate->onDrop();
	viewport()->update();
	e->acceptProposedAction();
}



GraphicsScene::GraphicsScene(const QRectF& scene_rect, QObject* parent) : QGraphicsScene(scene_rect, parent) {
	
	m_cursor_pen.setColor({ 69,0,169 });
	m_cursor_pen.setWidth(2);
	this->setBackgroundBrush(QColor(19, 19, 19));

}

bool GraphicsScene::event(QEvent* e) {

	switch (e->type()) {
	case  QEvent::Enter: {
		m_cursor_pos = reinterpret_cast<QEnterEvent*>(e)->pos();
		break;
	}
	case QEvent::GraphicsSceneLeave: {
		m_cursor_pos = { -1,-1 };
		update();
		break;
	}
	case QEvent::GraphicsSceneWheel:
		return false;
	}

	return QGraphicsScene::event(e);
}

void GraphicsScene::deleteItem(QGraphicsItem* item) {
	removeItem(item);
	delete item;
	item = nullptr;
}

void GraphicsScene::drawForeground(QPainter* painter, const QRectF& rect) {

	if (rect.contains(m_cursor_pos)) {
		painter->setPen(m_cursor_pen);
		painter->drawLine(0, m_cursor_pos.y(), width(), m_cursor_pos.y());
		painter->drawLine(m_cursor_pos.x(), 0, m_cursor_pos.x(), height());
	}
}

void GraphicsScene::mouseMoveEvent(QGraphicsSceneMouseEvent* e) {

	m_cursor_pos = e->scenePos().toPoint();
	this->invalidate(this->sceneRect(), QGraphicsScene::ForegroundLayer);
	QGraphicsScene::mouseMoveEvent(e);
}