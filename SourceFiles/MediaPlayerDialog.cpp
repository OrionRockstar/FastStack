#include "pch.h"
#include "MediaPlayerDialog.h"
#include "Maths.h"
#include "qbarcategoryaxis.h"

ToolTip::ToolTip(const QString& txt, QWidget* parent) : QLabel(txt, parent, Qt::ToolTip) {
	this->setContentsMargins(6, 4, 6, 4);
	this->setStyleSheet("QLabel {border : 1px solid dark gray; background: rgb(169,169,169); color: black}");
	m_timer.setSingleShot(true);
	m_timer.setInterval(4'000);
	//connect(&m_timer, &QTimer::timeout, this, &QLabel::hide);

	m_pa = new QPropertyAnimation(this, "windowOpacity");
	m_pa->setStartValue(1.0);
	m_pa->setEndValue(0.0);
	m_pa->setDuration(500);
	connect(&m_timer, &QTimer::timeout, this, [this]() { m_pa->start(); });
	connect(m_pa, &QPropertyAnimation::finished, this, [this]() { QLabel::hide(); setWindowOpacity(1.0); });
}

void ToolTip::setDuration(int msec) {
	m_timer.setInterval(msec);
}

void ToolTip::setText(const QString& txt) {
	QLabel::setText(txt);
	this->adjustSize();
	m_timer.start();
}

void ToolTip::show() {
	this->move(QCursor::pos() + QPoint(10, 20));
	QLabel::show();
	m_timer.start();
}

void ToolTip::show(const QPoint& pos) {
	this->move(pos);
	QLabel::show();
	m_timer.start();
}

void ToolTip::hide() {
	m_pa->start();
}





QString timePointFromSeconds(int secs) {

	int m = secs / 60;
	int s = secs % 60;

	auto minutes = ((m < 10) ? "" : "") + QString::number(m);
	auto seconds = ((s < 10) ? "0" : "") + QString::number(s);

	return minutes + ":" + seconds;
}





MediaSlider::MediaSlider(QWidget* parent) : QSlider(Qt::Horizontal, parent) {

	QPalette pal;
	pal.setColor(QPalette::Button, QColor(129, 129, 129));
	pal.setColor(QPalette::Disabled, QPalette::Button, QColor(96, 96, 96));
	pal.setColor(QPalette::Active, QPalette::Highlight, QColor(123, 0, 216));
	pal.setColor(QPalette::Inactive, QPalette::Highlight, QColor(39, 39, 39));
	pal.setColor(QPalette::Disabled, QPalette::Highlight, QColor(96, 96, 96));
	this->setPalette(pal);	

	m_tooltip = new ToolTip("00:00", this);
	m_tooltip->hide();

	setPageStep(0);
	setSingleStep(0);
	setRange(0, 0);
	this->setMouseTracking(true);
	//this->setFixedHeight(height() + 2);

	QStyleOptionSlider opt;
	initStyleOption(&opt);
	m_handle_width = style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle).width();
}

void MediaSlider::setValue(int val) {

	if (val != value()) {
		QSlider::setValue(val);
		emit timePoint(timePointFromSeconds(val));
	}
}

QString MediaSlider::timePointFromMouse(const QPoint& p)const {

	int hw = m_handle_width;
	int value = QStyle::sliderValueFromPosition(minimum(), maximum(), p.x() - hw / 2, width() - hw);

	return timePointFromSeconds(value);
}

void MediaSlider::leaveEvent(QEvent* e) {
	m_tooltip->hide();
}

void MediaSlider::mousePressEvent(QMouseEvent* e) {

	emit sliderPressed();

	if (style()->hitTestComplexControl(QStyle::CC_Slider, nullptr, e->pos()) != QStyle::SC_SliderHandle) {
		setValue(QStyle::sliderValueFromPosition(minimum(), maximum(), e->x() - handleWidth() / 2, width() - handleWidth()));
		emit sliderMoved(value());
	}
}

void MediaSlider::mouseMoveEvent(QMouseEvent* e) {

	if (e->buttons() == Qt::LeftButton) {
		setValue(QStyle::sliderValueFromPosition(minimum(), maximum(), int(e->position().x()) - handleWidth() / 2, width() - handleWidth()));
		emit sliderMoved(value());
	}

	if (maximum() != 0) {
		m_tooltip->setText(timePointFromMouse(e->pos()));
		m_tooltip->show();
	}
}

void MediaSlider::mouseReleaseEvent(QMouseEvent* e) {
	emit sliderReleased();
}

void MediaSlider::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	QStyleOptionSlider opt;
	initStyleOption(&opt);

	opt.subControls = QStyle::SC_SliderGroove;
	opt.rect.adjust(3, 0, -3, 0);
	style()->drawComplexControl(QStyle::CC_Slider, &opt, &p, this);

	opt.subControls = QStyle::SC_SliderHandle;
	//auto pt = style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle).center();
	//pt.ry() += 2;
	//pt.rx() += 1;

	auto rect = style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle);
	auto pt = rect.center().toPointF();
	pt.ry() += m_pen.widthF() / 2;
	int r = (rect.height() - (2 * m_pen.widthF())) / 2;

	p.setPen(m_pen);
	p.setBrush(m_brush);
	p.drawEllipse(pt, r + 3, r + 3);
}





MediaButton::MediaButton(QWidget* parent) : PushButton("", parent) {

	this->setAutoDefault(false);
	this->setFlat(true);

	this->resize(48, 48);
	this->setIcon(m_inactive);
	this->setIconSize(QSize(48, 48));
}

MediaButton* MediaButton::skipPrevious(QWidget* parent) {

	MediaButton* mb = new MediaButton(parent);
	mb->m_inactive = QIcon("./Icons\\MediaIcons\\skip_previous_white.svg");
	mb->m_active = QIcon("./Icons\\MediaIcons\\skip_previous_purple.svg");
	return mb;
}

MediaButton* MediaButton::skipNext(QWidget* parent) {

	MediaButton* mb = new MediaButton(parent);
	mb->m_inactive = QIcon("./Icons\\MediaIcons\\skip_next_white.svg");
	mb->m_active = QIcon("./Icons\\MediaIcons\\skip_next_purple.svg");
	//mb->setToolTip("Skip Next");
	return mb;
}

MediaButton* MediaButton::equalizer(QWidget* parent) {

	MediaButton* mb = new MediaButton(parent);
	mb->m_inactive = QIcon("./Icons\\equalizer_white.svg");
	mb->m_active = QIcon("./Icons\\equalizer.svg");
	mb->setToolTip("Equalizer");
	return mb;
}

void MediaButton::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	QStyleOptionButton opt;
	initStyleOption(&opt);

	if (opt.state & QStyle::State_MouseOver)
		opt.icon = m_active;
	else 
		opt.icon = m_inactive;
	
	if (opt.state & QStyle::State_Sunken)
		opt.state &= ~QStyle::State_Sunken;

	if (opt.state & QStyle::State_On) {
		opt.state &= ~QStyle::State_On;
		opt.state |= QStyle::State_Off;
	}

	style()->drawControl(QStyle::CE_PushButton, &opt, &p, this);
}





PlayPauseButton::PlayPauseButton(QWidget* parent) : QPushButton("", parent) {

	this->setCheckable(true);
	this->setAutoDefault(false);
	this->setFlat(true);
	this->setStyleSheet("QToolTip {border : 0px solid dark gray; background: solid dark gray; color: white}");

	this->resize(48, 48);
	this->setIcon(m_play_inactive);
	this->setIconSize(QSize(48,48));
	
	connect(this, &QPushButton::toggled, this, [this]() { update(); });
}

void PlayPauseButton::reset() {

	this->blockSignals(true);
	this->setIcon(m_play);
	this->setChecked(false);
	this->blockSignals(false);
}

void PlayPauseButton::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	QStyleOptionButton opt;
	initStyleOption(&opt);
	
	if (opt.state & QStyle::State_MouseOver) {
		if (opt.state & QStyle::State_On)
			opt.icon = m_pause_active;
		else
			opt.icon = m_play_active;
	}
	else {
		if (opt.state & QStyle::State_On)
			opt.icon = m_pause_inactive;
		else
			opt.icon = m_play_inactive;
	}


	if (opt.state & QStyle::State_Sunken)
		opt.state &= ~QStyle::State_Sunken;

	if (opt.state & QStyle::State_On) {
		opt.state &= ~QStyle::State_On;
		opt.state |= QStyle::State_Off;
	}

	style()->drawControl(QStyle::CE_PushButton, &opt, &p, this);
}





ScrollingLabel::ScrollingLabel(QWidget* parent) : QLabel(parent) {

	m_timer.setSingleShot(false);
	connect(&m_timer, &QTimer::timeout, this, [this]() {
		m_txt_posx -= 1;
		if (-m_txt_posx >= m_px_length)
			m_txt_posx = 0;
		update();
		});
}

void ScrollingLabel::setText(const QString& txt) {

	QLabel::setText(txt);
	m_txt_posx = 0;
	this->adjustSize();
	m_px_length = this->fontMetrics().horizontalAdvance(text());
	if (m_px_length > width()) {
		QLabel::setText(txt + "   :::   ");
		this->adjustSize();
		m_px_length = this->fontMetrics().horizontalAdvance(text());
		m_scroll_text = true;
		m_timer.start(42);
	}
	else {
		m_scroll_text = false;
		m_timer.stop();
	}
}

void ScrollingLabel::paintEvent(QPaintEvent* e) {

	QPainter p(this);
	p.setRenderHints(QPainter::TextAntialiasing);
	if (m_scroll_text) {
		p.drawText(QRect(m_txt_posx,0,m_px_length,rect().height()), text());
		p.drawText(QRect(m_txt_posx + m_px_length, 0, m_px_length, rect().height()), text());
	}
	else
		p.drawText(rect(), text());	
}





SongList::SongList(QWidget* parent) : QTableWidget(parent) {

	QPalette palette = this->palette();
	palette.setBrush(QPalette::Base, QColor(69, 69, 69));
	palette.setBrush(QPalette::AlternateBase, QColor(128, 128, 128));
	palette.setBrush(QPalette::Highlight, QColor(69,0,128,69));
	palette.setBrush(QPalette::Text, Qt::white);
	palette.setBrush(QPalette::HighlightedText, Qt::white);
	this->setPalette(palette);
	
	this->setShowGrid(false);
	this->setSelectionBehavior(QAbstractItemView::SelectRows);
	this->setSelectionMode(QAbstractItemView::SingleSelection);
	this->setAlternatingRowColors(true);
	this->setFocusPolicy(Qt::NoFocus);
	this->setEditTriggers(QAbstractItemView::NoEditTriggers);
	this->grabKeyboard();
	

	this->setDragEnabled(true);
	this->setAcceptDrops(true);
	//this->setDefaultDropAction(Qt::MoveAction);
	this->setDragDropMode(QAbstractItemView::DragDrop);
	this->setDropIndicatorShown(true);

	viewport()->installEventFilter(this);
	this->setStyle(new CustomDropIndicatorStyle(style()));

	for (int i = 0; i < 5; ++i)
		this->insertColumn(i);

	this->setColumnWidth(0, 20);
	this->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeMode::Fixed);
	this->setColumnWidth(1, 20);
	this->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeMode::Fixed);
	this->setColumnWidth(2, 270);
	this->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeMode::Fixed);
	this->setColumnWidth(3, 200);
	this->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeMode::Fixed);
	this->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeMode::Stretch);

	//std::cout << mimeTypes()[0].toStdString() << '\n';
	this->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
	this->verticalHeader()->hide();
	this->horizontalHeader()->setMinimumSectionSize(25);
	this->setHorizontalHeaderLabels({ "","#","Title","Artist","Time","" });
	this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	this->horizontalHeader()->setFont(QFont("Calibri"));
	this->horizontalHeader()->setHighlightSections(false);
	this->setContextMenuPolicy(Qt::ContextMenuPolicy::CustomContextMenu);

	m_remove_act = this->addAction("Remove", Qt::Key_Delete, this, [this]() {	
		auto items = selectedItems();
		if (!items.isEmpty())
			removeSong(items[0]->row()); });

	connect(this, &QTableWidget::cellPressed, this, [this](int r, int c) { m_old_row = r; });

	connect(this, &SongList::rowDoubleClicked, this, [this](int row) {
		item(m_current_row, 0)->setIcon(QIcon());
		m_current_row = row;
		onPlay();
		emit songSelected(songAt(m_current_row)); });
}

Song* SongList::songAt(int row) {

	if (0 <= row && row < rowCount())
		return dynamic_cast<SongLabel*>(item(row, 2))->song();

	return nullptr;
}

void SongList::addSong(const Song& song) {

	if (song.isValid())
		return;

	if (m_current_row == -1)
		m_current_row = 0;

	int r = this->rowCount();
	this->insertRow(r);
	this->setItem(r, 0, new QTableWidgetItem());
	this->setItem(r, 1, new QTableWidgetItem(QString::number(r + 1)));
	this->setItem(r, 2, new SongLabel(song));
	this->setItem(r, 3, new QTableWidgetItem(song.artist()));
	this->setItem(r, 4, new QTableWidgetItem(song.duration()));
}

void SongList::insertSong(const Song& song, int row) {

	if (m_current_row == -1)
		m_current_row = 0;

	row = math::min(row, rowCount());

	this->insertRow(row);
	this->setItem(row, 0, new QTableWidgetItem());
	this->setItem(row, 1, new QTableWidgetItem(QString::number(row + 1)));
	this->setItem(row, 2, new SongLabel(song));
	this->setItem(row, 3, new QTableWidgetItem(song.artist()));
	this->setItem(row, 4, new QTableWidgetItem(song.duration()));

	for (int r = row; r < rowCount(); ++r)
		this->item(r, 1)->setText(QString::number(r + 1));
}

//alter
void SongList::removeSong(int row) {

	if (row == -1)
		return;

	row = math::min(row, rowCount());
	removeRow(row);

	if (row <= m_current_row) {
		//only select song if playing
		if (row == m_current_row)
			emit songSelected(songAt(m_current_row));
		else
			m_current_row--;
	}
}

bool SongList::mimeHasAudio(const QMimeData* mime) {

	if (mime->hasUrls()) {
		for (auto url : mime->urls()) {
			std::filesystem::path path = url.toLocalFile().toStdString();
			if (path.has_extension()) {
				if (!isAudioFile(path))
					return false;
			}
			else
				for (auto fp : std::filesystem::directory_iterator(path))
					if (!isAudioFile(fp))
						return false;
		}
		return true;
	}

	return false;
}

void SongList::moveRow(int row, int new_row) {

	std::vector<QTableWidgetItem*> items;
	for (int c = 0; c < this->columnCount(); ++c)
		items.push_back(takeItem(row, c));

	this->insertRow(new_row);

	for (int c = 0; c < this->columnCount(); ++c)
		this->setItem(new_row, c, items[c]);

	if (new_row <= row)
		this->removeRow(row + 1);
	else
		this->removeRow(row);

	for (int r = math::min(row, new_row); r < rowCount(); ++r)
		this->item(r, 1)->setText(QString::number(r + 1));

	if (m_current_row == row) {
		if (new_row <= row)
			m_current_row = new_row;
		else
			m_current_row = new_row - 1;
	}
	else if (new_row <= m_current_row && m_current_row < row)
		m_current_row++;
	else if (row <m_current_row && m_current_row < new_row)
		m_current_row--;
}

void SongList::showContextMenu(const QPoint& pos) {

	int row = rowAt(pos.y());
	if (row == -1)
		return;

	QMenu menu;
	//causes bug where slider released event is not called when slider pressed after this action
	//menu.addAction(tr("Play Now"), this, [this, row]() { emit rowDoubleClicked(row); });
	
	menu.addAction(tr("Move Up"), this, [this, row]() {
		if (row > 0)
			moveRow(row,row - 1);
		});
	
	menu.addAction(tr("Move Down"), this, [this, row]() {
		if (row < rowCount() - 1)
			moveRow(row, row + 2);
		});

	menu.addAction(m_remove_act);

	menu.exec(mapToGlobal(pos));
}

void SongList::dragEnterEvent(QDragEnterEvent* e) {

	QTableWidget::dragEnterEvent(e);

	if (mimeHasAudio(e->mimeData()))
		e->acceptProposedAction();
	//if (e->mimeData()->hasUrls())
		//e->acceptProposedAction();
}

void SongList::dragMoveEvent(QDragMoveEvent* e) {

	QTableWidget::dragMoveEvent(e);
	e->acceptProposedAction();
}

void SongList::dropEvent(QDropEvent* e) {

	if (e->mimeData()->hasFormat(m_format)) {

		int new_row = this->rowAt(e->position().y());

		if (new_row == -1)
			new_row = this->rowCount();
		else if (new_row > m_old_row)
			new_row++;
		else if (new_row < m_old_row)
			new_row = math::max(new_row--, 0);

		moveRow(m_old_row, new_row);

	}

	if (e->mimeData()->hasUrls()) {
		for (auto url : e->mimeData()->urls()) {
			std::filesystem::path path = url.toLocalFile().toStdU16String();

			if (path.has_extension()) {
				if (isAudioFile(path))
					//drop  bewteen songs (and give indication)
					this->addSong(Song(path));
			}
			else
				for (auto fp : std::filesystem::directory_iterator(path))
					if (isAudioFile(fp))
						this->addSong(Song(fp));
		}
	}
	e->acceptProposedAction();
}

bool SongList::eventFilter(QObject* obj, QEvent* e) {

	if (obj == viewport() && e->type() == QEvent::MouseButtonPress)
		if (rowAt(reinterpret_cast<QMouseEvent*>(e)->pos().y()) == -1)
			clearSelection();

	return false;
}

void SongList::mousePressEvent(QMouseEvent* e) {
	
	if (e->buttons() == Qt::RightButton) {
		selectRow(rowAt(e->pos().y()));
		showContextMenu(e->pos());
	}
	else
		QTableWidget::mousePressEvent(e);
}

void SongList::mouseDoubleClickEvent(QMouseEvent* e) {

	if (e->buttons() == Qt::LeftButton) {
		int row = rowAt(e->pos().y());
		if (row != -1) 
			emit rowDoubleClicked(row);
	}
}





QPixmap adjustWaveOpacity(const QImage& img, float opacity) {

	int x_start = img.width() / 2;
	int y_mid = img.height() / 2;
	float r = (img.width() - x_start) * opacity;

	QImage other(img);

	for (int y = 0; y < img.height(); ++y) {
		for (int x = x_start; x < img.width(); ++x) {
			float d = math::distancef(x_start, y_mid, x, y);
			if (r < d) {
				auto c = img.pixelColor(x, y);
				c.setAlpha(c.alpha() * pow(r / d,4));
				other.setPixelColor(x, y, c);
			}
		}
	}

	return QPixmap::fromImage(other);
}

VolumeControl::VolumeControl(QWidget* parent) : QWidget(parent) {

	this->setFixedSize(155, 38);
	m_label = new QLabel(this);
	m_label->setScaledContents(true);
	m_volume = m_volume.convertedTo(QImage::Format_ARGB32);
	m_label->setPixmap(QPixmap::fromImage(m_volume));
	

	m_tooltip = std::make_unique<ToolTip>("100%");
	m_tooltip->hide();
	
	m_slider = new Slider(this);
	m_slider->installEventFilter(this);
	m_handle = new QWidget(m_slider);
	m_handle->installEventFilter(this);
	
	m_slider->move(50, 10);
	m_slider->setFixedWidth(100);
	m_slider->setRange(0, 100);
	m_slider->setValue(100);
	m_handle->setGeometry(m_slider->handleRect());

	connect(m_slider, &QSlider::actionTriggered, this, [this](int a) {

		if (a != QAbstractSlider::SliderNoAction) {
			int v = m_slider->sliderPosition();
			m_tooltip->setText(QString::number(v) + "%");
			m_label->setPixmap(adjustWaveOpacity(m_volume, v / 100.0));
			m_handle->move(m_slider->handleRect().topLeft());

			if (a == Slider::SliderPageStepAdd || 
				a == Slider::SliderPageStepSub)
				m_tooltip->show(tooltipPos());
		}
		});	
}

QPoint VolumeControl::tooltipPos()const {
	return { m_handle->mapToGlobal(m_handle->rect().topRight()).x(), mapToGlobal(QPoint(0, 0)).y() + 40};
}

bool VolumeControl::eventFilter(QObject* obj, QEvent* e) {

	if (obj == m_handle) {
		if (e->type() == QEvent::Enter)
			m_tooltip->show(tooltipPos());
		if (e->type() == QEvent::Leave)
			m_tooltip->hide();
		if (e->type() == QEvent::MouseButtonPress)
			e->ignore();
		if (e->type() == QEvent::MouseMove) {
			QRect r = rect();
			QPoint p = mapFromGlobal(QCursor::pos());
			if (r.left() <= p.x() && p.x() <= r.right())
				m_tooltip->show(tooltipPos());
		}
	}
	if (obj == m_slider && e->type() == QEvent::Wheel)
		m_tooltip->show(tooltipPos());

	return false;
}





DecibelSlider::DecibelSlider(QWidget* parent) : QSlider(Qt::Vertical, parent) {

	QPalette pal;
	pal.setBrush(QPalette::Highlight, Qt::transparent);
	this->setPalette(pal);

	m_tooltip = std::make_unique<ToolTip>("0.0 db");
	m_tooltip->hide();

	this->setSliderPosition(110);
	this->setValue(0);
	this->setRange(-50, 50);
	this->setFixedHeight(200);
	this->setFixedWidth(30);
	this->show();

	connect(this, &QSlider::actionTriggered, this, [this](int a) {

		if (a != QAbstractSlider::SliderNoAction) {
			if (a == Slider::SliderPageStepAdd ||
				a == Slider::SliderPageStepSub)
				showToolTip();
		}

		});
	//connect(this, &QSlider::actionTriggered, this, [this]() { std::cout << currentDecibal() << '\n'; });
}

void DecibelSlider::showToolTip() {

	QStyleOptionSlider opt;
	initStyleOption(&opt);
	auto rect = style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, this);
	rect.adjust(1, 3, 1, -2);

	QString sign = "";
	if (currentDecibel() > 0)
		sign = "+";
	else if (currentDecibel() < 0)
		sign = "-";
	m_tooltip->setText(sign + QString::number(fabsf(currentDecibel()), 'f', 1) + " dB");
	//QPoint pos = { mapToGlobal(QPoint(0, 0)).x() + 30, mapToGlobal(rect.topRight()).y() + 20 };
	m_tooltip->show(QCursor::pos() + QPoint(0,20));
}

bool DecibelSlider::event(QEvent* e) {

	if (e->type() == QEvent::ToolTip)
		showToolTip();

	if (e->type() == QEvent::Leave)
		m_tooltip->hide();

	return QSlider::event(e);
}

void DecibelSlider::mouseMoveEvent(QMouseEvent* e) {

	QSlider::mouseMoveEvent(e);

	if (e->buttons() == Qt::LeftButton) 
		showToolTip();
}

void DecibelSlider::paintEvent(QPaintEvent* e) {

	QPainter p(this);

	if (isMirrored()) {
		p.scale(-1, 1);
		p.translate(-width(), 0);
	}

	p.setRenderHint(QPainter::Antialiasing);
	QStyleOptionSlider opt;
	initStyleOption(&opt);

	opt.subControls = QStyle::SC_SliderGroove;
	style()->drawComplexControl(QStyle::CC_Slider, &opt, &p, this);

	opt.subControls = QStyle::SC_SliderHandle;
	QRect scr = style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, this);
	scr.adjust(1, 3, 1, -2);

	QPainterPath path;
	path.addPolygon({ QPoint(6, scr.center().y()), QPoint(12,scr.y()), QPoint(24,scr.y()), QPoint(24,scr.bottom()), QPoint(12,scr.bottom()), QPoint(6, scr.center().y()) });

	p.fillPath(path, QColor(169,0,255));
	p.setPen(QPen(QColor(229,229,229),1));

	int h = (scr.height() + 5);
	int h_2 = h / 2;
	float step = (height() - h) / 10.0f;

	int i = 0;
	for (float y = h_2; y <= height() - h_2; y += step, ++i)
		p.drawLine(QPoint(0, y + 0.5), QPoint((i == 0 || i == 5 || i == 10) ? 6 : 4, y + 0.5));
}

void DecibelSlider::wheelEvent(QWheelEvent* e) {

	QSlider::wheelEvent(e);
	showToolTip();
}





void Equalizer::BiquadFilter::computeCoefficients() {

	float w0 = 2 * std::numbers::pi * m_frequency / m_sample_rate;

	//m_Q = (m_db_gain > 1.0f) ? 1.25 * m_db_gain : 0.7071;

	m_Q = 2.8;

	float alpha = sin(w0) / (2 * m_Q);
	float A = pow(10, m_db_gain / 40);
	float a0 = 1 + alpha / A;

	m_a1 = (-2 * cos(w0)) / a0;
	m_a2 = (1 - alpha / A) / a0;
	m_b0 = (1 + alpha * A) / a0;
	m_b1 = (-2 * cos(w0)) / a0;
	m_b2 = (1 - alpha * A) / a0;

	v2 = v1 = 0;
}

Equalizer::BiquadFilter::BiquadFilter(float frequency, float db_gain, int sample_rate) : m_frequency(frequency), m_db_gain(db_gain), m_sample_rate(sample_rate) {
	computeCoefficients();
}

void Equalizer::BiquadFilter::setDBGain(float db_gain) {
	m_db_gain = db_gain;
	computeCoefficients();
}

float Equalizer::BiquadFilter::process(float sample) {

	float v = sample - m_a1 * v1 - m_a2 * v2;
	float output = m_b0 * v + m_b1 * v1 + m_b2 * v2;
	v2 = v1;
	v1 = v;
	return output;
}

void Equalizer::BiquadFilter::setSampleRate(int sample_rate) {

	if (sample_rate == sampleRate())
		return;

	m_sample_rate = sample_rate;
	computeCoefficients();
}

Equalizer::Equalizer() {

	float freq = 31.25f;
	for (int i = 0; i < filter_count; ++i) {
		m_left_filters[i] = std::make_unique<BiquadFilter>(freq, 0.0f);
		m_right_filters[i] = std::make_unique<BiquadFilter>(freq, 0.0f);
		freq *= 2;
	}
}

void Equalizer::processSamples(int16_t* samples, size_t size, int channel_count, int sample_rate) {

	int16_t min = std::numeric_limits<int16_t>::min();
	int16_t max = std::numeric_limits<int16_t>::max();

	if (sample_rate != m_sample_rate) {
		m_sample_rate = sample_rate;
		for (int f = 0; f < filter_count; ++f) {
			m_left_filters[f]->setSampleRate(m_sample_rate);
			m_right_filters[f]->setSampleRate(m_sample_rate);
		}
	}

	if (channel_count == 1) {

		for (int i = 0; i < size; ++i)
			for (int f = 0; f < filter_count; ++f)
				samples[i] = math::clipf(m_left_filters[f]->process(samples[i]), min, max);
	}

	else if (channel_count == 2) {

		for (int i = 0; i < size; i += 2) {
			samples[i] = math::clipf(samples[i] * m_pre_amp_multiplier, min, max);
			samples[i + 1] = math::clipf(samples[i + 1] * m_pre_amp_multiplier, min, max);
			for (int f = 0; f < filter_count; ++f) {
				samples[i] = math::clipf(m_left_filters[f]->process(samples[i]), min, max);
				samples[i + 1] = math::clipf(m_right_filters[f]->process(samples[i + 1]), min, max);
			}
		}
	}
}

void Equalizer::reset() {

	m_sample_rate = 44100;
	m_pre_amp_gain_dB = 0.0f;
	m_pre_amp_multiplier = 1.0;

	float freq = 31.25f;
	for (int i = 0; i < filter_count; ++i) {
		m_left_filters[i] = std::make_unique<BiquadFilter>(freq, 0.0f);
		m_right_filters[i] = std::make_unique<BiquadFilter>(freq, 0.0f);
		freq *= 2;
	}
}





void VericalLabel::paintEvent(QPaintEvent* e) {

	QPainter painter(this);

	painter.translate(rect().center());
	painter.rotate(270);
	painter.translate(-width() / 2, 0);

	painter.drawText(0,0, text());
}

EqualizerDialog::EqualizerDialog(MediaPlayer& player, QWidget* parent) : m_media_player(&player), m_equalizer(&player.equalizer()), Dialog(parent) {

	this->resizeDialog(680, 330);
	this->setTitle("Equalizer");

	m_enable_equalizer_cb = new CheckBox("Enable Equalizer", drawArea());
	m_enable_equalizer_cb->setChecked(m_media_player->isEqualizerEnabled());
	m_enable_equalizer_cb->move(25, 10);
	connect(m_enable_equalizer_cb, &QCheckBox::clicked, this, [this](bool v) { m_media_player->enableEqualizer(v); });

	m_eanable_mono_cb = new CheckBox("Enable Mono Playback", drawArea());
	m_eanable_mono_cb->setChecked(m_media_player->isPlaybackMono());
	m_eanable_mono_cb->move(25, 285);
	connect(m_eanable_mono_cb, &QCheckBox::clicked, this, [this](bool v) { m_media_player->enableMonoPlayback(v); });

	m_preamp = new DecibelSlider(drawArea());
	m_preamp->move(50, 50);
	m_preamp->setMirrored(true);
	m_preamp->setCurrentDecibel(m_media_player->equalizer().preampGain());
	connect(m_preamp, &QSlider::actionTriggered, this, [this](int) { m_media_player->equalizer().setPreAmpGain(m_preamp->currentDecibel()); });

	VericalLabel* vl = new VericalLabel("pre-amp", drawArea());
	vl->move(15, m_preamp->height() - vl->height() - 12);

	float freq = 31.25;
	for (int i = 0; i < m_frequencies.size(); ++i) {
		int dx = 180 + 50 * i;
		m_frequencies[i] = new DecibelSlider(drawArea());
		m_frequencies[i]->move(dx, 50);
		m_frequencies[i]->setCurrentDecibel(m_equalizer->decibelGain(Equalizer::Frequency(i)));
		connect(m_frequencies[i], &QSlider::actionTriggered, this, [this, i](int) { m_equalizer->setDecibelGain(Equalizer::Frequency(i), m_frequencies[i]->currentDecibel()); });
		int f = int(ceilf(freq));
		QLabel* l = new QLabel((f / 1'000 > 0) ? QString::number(f / 1'000) + "K" : QString::number(f), drawArea());
		if (i == m_frequencies.size() - 1)
			l->setText(l->text() + "Hz");
		l->move(dx + m_frequencies[i]->width() / 2 - QFontMetrics(font()).horizontalAdvance(l->text()) / 2, 230 + 25);
		freq *= 2;
	}

	QLabel* pos15 = new QLabel("+15 dB", drawArea());
	pos15->move(120, 47);

	QLabel* neg15 = new QLabel("-15 dB", drawArea());
	neg15->move(120, 231);

	PushButton* reset = new PushButton("Reset", drawArea());
	connect(reset, &PushButton::released, this, [this]() {
		m_equalizer->reset();
		m_preamp->setCurrentDecibel(m_equalizer->preampGain());
		for (int i = 0; i < m_frequencies.size(); ++i)
			m_frequencies[i]->setCurrentDecibel(m_equalizer->decibelGain(Equalizer::Frequency(i)));
		});

	reset->move(570, 285);
	this->show();
}





void MediaPlayer::playFadeIn(uint32_t duration_ms) {

	QObject::disconnect(m_connection);
	m_timer.stop();
	m_delta = duration_ms / 100.0f;
	sf::Music::setVolume(0.0f);
	this->play();
	m_connection = QObject::connect(&m_timer, &QTimer::timeout, std::bind(&MediaPlayer::fadeIn, this));
	m_timer.start(m_delta);
}

void MediaPlayer::pauseFadeOut(uint32_t duration_ms) {

	QObject::disconnect(m_connection);
	m_timer.stop();
	m_delta = duration_ms / 100.0f;
	m_connection = QObject::connect(&m_timer, &QTimer::timeout, std::bind(&MediaPlayer::fadeOut, this));
	m_timer.start(m_delta);
}

void MediaPlayer::fadeIn() {

	sf::Music::setVolume(sf::Music::getVolume() + m_volume / m_delta);
	if (sf::Music::getVolume() >= m_volume) {
		m_timer.stop();
		QObject::disconnect(m_connection);
	}
}

void MediaPlayer::fadeOut() {

	sf::Music::setVolume(sf::Music::getVolume() - m_volume / m_delta);
	if (sf::Music::getVolume() <= 0) {
		this->pause();
		m_timer.stop();
		QObject::disconnect(m_connection);
	}
}

bool MediaPlayer::onGetData(Chunk& data) {

	if (sf::Music::onGetData(data)) {

		m_samples.resize(data.sampleCount);
		memcpy(m_samples.data(), data.samples, data.sampleCount * sizeof(int16_t));

		//delete data.samples;
		//auto tp = getTimePoint();

		if(isEqualizerEnabled())
			m_eq.processSamples(m_samples.data(), m_samples.size(), getChannelCount(), getSampleRate());

		if (isPlaybackMono() && getChannelCount() == 2)
			for (int i = 0; i < m_samples.size(); i += 2)
				m_samples[i + 1] = m_samples[i] = int16_t((int(m_samples[i]) + m_samples[i + 1]) / 2);
		
		//displayTimeDuration(tp);
		data.samples = m_samples.data();
		m_chunk = data;
		return true;
	}

	return false;
}





SpectralBarChart::SpectralBarChart(QGraphicsItem* parent) : QChart(parent) {

	this->addSeries(m_bar_series = new QBarSeries());

	QLinearGradient gradient(0, 0, 0, 0.75);//last val originall 0.75
	gradient.setColorAt(0.0, QColor(0, 0, 255, 169));
	gradient.setColorAt(1.0, QColor(69, 0, 169,169));
	gradient.setCoordinateMode(QGradient::ObjectMode);

	for (int i = 0; i < 10; ++i)
		m_set << 0;
	
	m_set.setBrush(gradient);
	m_set.setBorderColor(Qt::transparent);
	m_bar_series->append(&m_set);
	m_bar_series->setBarWidth(0.9);

	this->setBackgroundVisible(false);
	this->setBackgroundBrush(Qt::red);
	this->setMargins({0,0,0,0});
	this->legend()->hide();
	this->setAnimationOptions(QChart::SeriesAnimations);

	auto axisX = new QBarCategoryAxis;
	addAxis(axisX, Qt::AlignBottom);
	m_bar_series->attachAxis(axisX);
	axisX->hide();

	auto axisY = new QValueAxis;
	axisY->setRange(0, 100.0);
	addAxis(axisY, Qt::AlignLeft);
	m_bar_series->attachAxis(axisY);
	axisY->hide();

	this->show();
}

void SpectralBarChart::drawChart(const sf::Music::Chunk& chunk, int offset, int channels) {

	if (chunk.sampleCount == 0)
		return resetChart();

	const int N = 1024;
	m_left_vec.resize(N);
	auto p = &chunk.samples[offset];

	if (channels == 1) {

		if (offset + N >= chunk.sampleCount)
			return resetChart();

		for (int s = 0; s < N; ++s)
			m_left_vec[s] = { float(p[s]),0.0f };

		math::fft(m_left_vec);
		setData(m_left_vec);
	}

	else if (channels == 2) {
		m_right_vec.resize(N);

		if (offset + 2 * N >= chunk.sampleCount)
			return resetChart();

		for (int s = 0, t = 0; s < N; ++s, t = 2 * s) {
			m_left_vec[s] = { float(p[t]),0.0f };
			m_right_vec[s] = { float(p[t + 1]),0.0f };
		}
		math::fft(m_left_vec);
		math::fft(m_right_vec);
		setData(m_left_vec, m_right_vec);
	}
}

void SpectralBarChart::resetChart() {

	for (int i = 0; i < m_bar_series->barSets()[0]->count(); ++i)
		m_bar_series->barSets()[0]->replace(i, 0.0);
	this->update();
}

static float findMaxAmplitude(const ComplexVectorf& fft, float low_freq, float high_freq, uint32_t sample_rate) {

	float c = float(sample_rate) / fft.size();
	int v = high_freq / c;

	float max_mag = 0.0f;
	for (int k = int(low_freq / c); k < v; ++k) {
		float mag = math::magnitude(fft[k]);
		if (mag > max_mag)
			max_mag = mag;
	}

	return 20 * log10(max_mag / fft.size());
}

void SpectralBarChart::setData(const ComplexVectorf& fft, uint32_t sample_rate) {

	if (fft.empty())
		return;

	float start_freq = 31.25;
	for (int j = 0; j < m_bar_series->barSets()[0]->count(); ++j) {
		float end_freq = 2 * start_freq;
		m_bar_series->barSets()[0]->replace(j, int(findMaxAmplitude(fft, start_freq, end_freq, sample_rate)));
		start_freq = end_freq;
	}
	this->update();
}

void SpectralBarChart::setData(const ComplexVectorf& left_fft, const ComplexVectorf& right_fft, uint32_t sample_rate) {

	if (left_fft.empty() || right_fft.empty())
		return;

	if (left_fft.size() != right_fft.size())
		return;

	float start_freq = 31.25;
	for (int j = 0; j < m_bar_series->barSets()[0]->count(); ++j) {
		float end_freq = 2 * start_freq;
		float l = findMaxAmplitude(left_fft, start_freq, end_freq, sample_rate);
		float r = findMaxAmplitude(right_fft, start_freq, end_freq, sample_rate);

		m_bar_series->barSets()[0]->replace(j, int((l + r) / 2));
		start_freq = end_freq;
	}
	this->update();
}





MediaPlayerDialog::MediaPlayerDialog(QWidget* parent) : Dialog(parent) {

	this->resizeDialog(630, 630);
	this->setTitle("Playlist Player");

	QChartView* cv = new QChartView(m_chart = new SpectralBarChart(), drawArea());
	cv->resize(600, 125);
	cv->move(15, 520);

	addMediaSlider();
	addMediaButtons();

	m_eq_pb = MediaButton::equalizer(drawArea());
	m_eq_pb->move(285, 577);
	connect(m_eq_pb, &PushButton::released, this, &MediaPlayerDialog::showEQDialog);

	m_volume_control = new VolumeControl(drawArea());
	m_volume_control->move(365, 580);
	connect(m_volume_control->slider(), &QSlider::actionTriggered, this, [this](int) { m_music_player.setVolume(m_volume_control->slider()->sliderPosition()); });

	m_current_song_label = new ScrollingLabel(drawArea());
	m_current_song_label->move(15, 525);
	m_current_song_label->setMaximumWidth(400);

	QFont font;
	font.setFamily("Calibri");
	font.setPointSizeF(12);
	font.setBold(true);
	m_current_song_label->setFont(font);

	m_song_list = new SongList(drawArea());
	m_song_list->move(15, 15);
	m_song_list->resize(600, 500);
	connect(m_song_list, &SongList::songSelected, this, &MediaPlayerDialog::songSelected);

	auto play = [this]() {
		int offset = m_music_player.getPlayingOffset().asMilliseconds();
		offset = offset - offset % update_interval;
		float seconds = offset / 1'000.0f;

		auto device = sf::PlaybackDevice::getAvailableDevices()[0];
		if (sf::PlaybackDevice::getDevice().value() != device)
			sf::PlaybackDevice::setDevice(device);

		if (offset % 1'000 == 0)
			m_progress_slider->setValue(int(seconds));
		
		int sample_offset = m_music_player.getChannelCount() * m_music_player.getSampleRate() * (seconds - int(seconds));
		//not displaying properly when switching to new song
		if (m_music_player.chunk().samples)
			m_chart->drawChart(m_music_player.chunk(), sample_offset, m_music_player.getChannelCount());
	};
	connect(this, &MediaPlayerDialog::playMethod, this, play, Qt::QueuedConnection);

	auto pause = [this]() {
		m_song_list->onPause();
		m_chart->resetChart();
		};
	connect(this, &MediaPlayerDialog::pauseMethod, this, pause, Qt::QueuedConnection);

	auto stop = [this]() {
		m_chart->resetChart();
		if (!m_song_list->nextSong()) {
			m_play_pause_pb->reset();
			m_progress_slider->setValue(0);
		} };
	connect(this, &MediaPlayerDialog::stopMethod, this, stop, Qt::QueuedConnection);

	connect(this, &Dialog::windowClosed, this, [this]() { m_thread_id = std::thread::id(); });

	this->show();
}

void MediaPlayerDialog::closeEvent(QCloseEvent* e) {

	m_music_player.stop();
	std::this_thread::sleep_for(std::chrono::milliseconds(update_interval + 10));
	Dialog::closeEvent(e);
}

void MediaPlayerDialog::showEQDialog() {

	if (m_eqd == nullptr) {
		m_eqd = std::make_unique<EqualizerDialog>(m_music_player, this);
		connect(m_eqd.get(), &Dialog::windowClosed, this, [this]() { m_eqd.release(); });
	}
}

void MediaPlayerDialog::songSelected(Song* song) {

	m_music_player.pause();
	m_current_song = song;

	if (m_current_song != nullptr && m_music_player.openFromFile(m_current_song->path())) {
		auto artist = m_current_song->artist().trimmed();
		if (!artist.isEmpty())
			artist += " - ";
		m_current_song_label->setText(artist + m_current_song->songTitle());
		m_progress_slider->timePoint("0:00");
		m_progress_slider->setRange(0, m_music_player.getDuration().asSeconds());
		if (!m_play_pause_pb->isChecked())
			m_play_pause_pb->setChecked(true);

		onPlay();
	}

	else {
		m_progress_slider->setRange(0, 0);
		m_play_pause_pb->reset();
		m_progress_slider->timePoint("0:00");
		m_current_song_label->setText("");
	}
}

void MediaPlayerDialog::addMediaSlider() {

	m_progress_slider = new MediaSlider(drawArea());
	m_progress_slider->move(15, 550);
	m_progress_slider->resize(600,m_progress_slider->height());

	m_time_point = new QLabel(drawArea());
	m_time_point->move(605, 528);
	m_time_point->adjustSize();

	connect(m_progress_slider, &MediaSlider::sliderPressed, this, [this]() { 
		m_slider_pressed = true;
		if (m_music_player.getStatus() == sf::Music::Status::Playing) {
			m_resume_playing = true;
			m_play_pause_pb->setChecked(false);
			m_music_player.pause();
		} });

	connect(m_progress_slider, &MediaSlider::sliderMoved, this, [this](int pos) {
		m_music_player.setPlayingOffset(sf::seconds(pos)); });

	connect(m_progress_slider, &MediaSlider::sliderReleased, this, [this]() {
		m_slider_pressed = false;
		//manualy pause/play here
		if (m_resume_playing) {
			m_play_pause_pb->setChecked(true);
			onPlay();
		}
		m_resume_playing = false; });		

	connect(m_progress_slider, &MediaSlider::timePoint, this, [this](const QString& txt) {
		auto duration = (m_current_song) ? m_current_song->duration() : "0:00";
		m_time_point->setText(txt + "/ " + duration); 
		int old_width = m_time_point->width();
		m_time_point->adjustSize();
		m_time_point->move(m_time_point->x() + old_width - m_time_point->width(), m_time_point->y());});

	m_progress_slider->timePoint("0:00");
}

void MediaPlayerDialog::addMediaButtons() {

	m_play_pause_pb = new PlayPauseButton(drawArea());
	m_play_pause_pb->move(165, 577);
	connect(m_play_pause_pb, &QPushButton::clicked, this, [this](bool v) {
		if (v)
			onPlay();
		else {
			m_music_player.pauseFadeOut();
			m_song_list->onPause();
		}});
	//toggled when pressing media bar
	//connect(m_play_pause_pb, &QPushButton::toggled, this, &MediaPlayerDialog::onPlay_Pause);

	m_previous_pb = MediaButton::skipPrevious(drawArea());
	m_previous_pb->move(115, 577);
	connect(m_previous_pb, &PushButton::released, this, [this]() {
		if (!m_song_list->previousSong()) {
			m_music_player.pause();
			m_music_player.setPlayingOffset(sf::seconds(0));
			m_play_pause_pb->reset();
			m_progress_slider->setValue(0);
		} });

	m_next_pb = MediaButton::skipNext(drawArea());
	m_next_pb->move(215, 577);
	connect(m_next_pb, &PushButton::released, this, [this]() { m_music_player.stop(); });
}

void MediaPlayerDialog::onPlay() {

	if (m_song_list->rowCount() == 0)
		return m_play_pause_pb->reset();

	if (m_current_song == nullptr)
		return m_song_list->rowDoubleClicked(0);

	m_music_player.playFadeIn();
	m_song_list->onPlay();

	auto thread = std::thread([this]() {

		while (m_music_player.getStatus() == sf::Music::Status::Playing) {

			emit playMethod();
			std::this_thread::sleep_for(std::chrono::milliseconds(update_interval));

			if (std::this_thread::get_id() != m_thread_id)
				return;
		}

		if (m_music_player.getStatus() == sf::Music::Status::Paused)
			emit pauseMethod();

		if (m_music_player.getStatus() == sf::Music::Status::Stopped)
			emit stopMethod();
		});
	
	m_thread_id = thread.get_id();
	thread.detach();
}
