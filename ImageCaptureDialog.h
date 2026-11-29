#pragma once
#include "CustomWidgets.h"
#include "RawImage.h"
#include "Cursors.h"
#include "Camera.h"
#include "HistogramTransformation.h"
#include "HistogramView.h"


class RawImageLabel : public QLabel {

	const CrossCursor m_cross_cursor;
	const PanCursor m_pan_cursor;

	const QImage* m_image = nullptr;

public:
	RawImageLabel(const QImage& img, QWidget* parent = nullptr);

	void setCrossCursor() { this->setCursor(m_cross_cursor); }

private:
	void mousePressEvent(QMouseEvent* e)override;

	void mouseReleaseEvent(QMouseEvent* e)override;

	void paintEvent(QPaintEvent* e)override;
};



//make scroll area eventually??
class RawImageDisplay : public QWidget {

	RawImage m_source;
	QImage m_display;
	QSize m_display_size = QSize(960, 640);

	RawImageLabel* m_label = nullptr;

	ScrollArea* m_sa = nullptr;
	ScrollBar* m_sbX = nullptr;
	ScrollBar* m_sbY = nullptr;

	double m_min_zoom = 1.0;
	double m_old_zoom = 1.0;
	double m_zoom = 1.0;

	int m_drows = 0;
	int m_dcols = 0;
	int m_dchannels = 0;

	QPointF m_offset;
	QPoint m_mousePos;

	RawImageStatistics m_stats;
	bool m_enable_stf = true;

	int displayChannels()const { return (m_display.format() == QImage::Format_Grayscale8) ? 1 : 3; }

	static QImage::Format getFormat(int channels) { return (channels == 3) ? QImage::Format_RGB888 : QImage::Format_Grayscale8; }

	float clipOffsetX() {
		return m_offset.rx() = math::clipf(m_offset.x(), 0.0, math::max(0.0, m_source.width() - cols() / m_zoom));
	}

	float clipOffsetY() {
		return m_offset.ry() = math::clipf(m_offset.y(), 0.0, math::max(0.0, m_source.height() - rows() / m_zoom));
	}
public:
	RawImageDisplay(QWidget* parent = nullptr);

	int rows()const { return m_drows; }

	int cols()const { return m_dcols; }

	int channels()const { return m_dchannels; }

	RawImage& image() { return m_source; }

	//void setStatistics(RawImageStatistics)

	RawImageStatistics& statistics() { return m_stats; }

	void enableSTF(bool v) { m_enable_stf = v; displayImage(); }

	void resizeImageLabel();

	void displayImage();

	void zoom(int x, int y);

	void pan(int x, int y);

	void resample();

private:
	void mousePressEvent(QMouseEvent* e)override;

	void mouseMoveEvent(QMouseEvent* e)override;

	void wheelEvent(QWheelEvent* e)override;
};





class ExposureLineEdit : public IntLineEdit {

public:
	ExposureLineEdit(int default_value, int min, int max, QWidget* parent = nullptr);

private:
	void paintEvent(QPaintEvent* e)override;
};




class CapturePushbuttton : public PushButton {
	Q_OBJECT
public:
	enum class State : uint8_t {
		OFF,
		ON
	};
private:
	QIcon m_shutter = QIcon("./Icons\\camera_shutter_48dp.svg");
	QIcon m_cancel = QIcon("./Icons\\close_48dp.svg");
	State m_state = State::OFF;

	void setState(State state);

public:
	CapturePushbuttton(QWidget* parent = nullptr);

	State state()const { return m_state; }

	void turnOn() { setState(State::ON); }

	void turnOff() { setState(State::OFF); }

	bool isOn()const { return (state() == State::ON); }

	bool isOff()const { return (state() == State::OFF); }

private:
	void mouseReleaseEvent(QMouseEvent* e);
};



class ExposureTimer : public QObject {
	Q_OBJECT

private:
	uint32_t m_exposure_length_sec = 0;
	uint32_t m_counter = 0;
	QTimer m_timer;

public:
	ExposureTimer(QObject* parent = nullptr);

	void start(uint32_t exposure_length_sec);

	void stop();

signals:
	void timeElapsed(uint32_t sec);

	//move
	void exposureFinished();
};

class TimedProgressBar : public QProgressBar {

	QTimer m_timer;

	using QProgressBar::setValue;
	using QProgressBar::setRange;
	using QProgressBar::setMinimum;
	using QProgressBar::setMaximum;

public:
	TimedProgressBar(QWidget* parent = nullptr);

	void start(uint32_t length_sec);

	void stop();
};


class ImagingObject : public QObject {
	Q_OBJECT

	ExposureTimer* m_exp_timer = new ExposureTimer(this);
	CameraBase* m_camera = nullptr;
	FilterWheelBase* m_filter_wheel = nullptr;
	RawImage* m_image = nullptr;

public:
	ImagingObject(RawImage& image, QObject* parent = nullptr) : m_image(&image), QObject(parent) {

		connect(m_exp_timer, &ExposureTimer::exposureFinished, this, [this]() {
			if (!m_camera)
				return;

			emit exposureFinished();
			QThread::create([this]() {
				if (m_camera->getImageData(*m_image))
					emit getDataSuccess();
				})->start();
			});
		connect(m_exp_timer, &ExposureTimer::timeElapsed, this, &ImagingObject::timeElapsed);
	}

	CameraBase* camera()const { return m_camera; }

	void setCamera(CameraBase* camera) { m_camera = camera; }

	FilterWheelBase* filterWheel()const { return m_filter_wheel; }

	void setFilterWheel(FilterWheelBase* filter_wheel) { m_filter_wheel = filter_wheel; }

	bool startExposure();

	void stopExposure();

signals:
	void exposureStarted();

	void exposureStopped();

	void exposureFinished();

	void exposureFailedToStart();

	void getDataSuccess();

	void timeElapsed(uint32_t sec);

private:
	void onExposureFinished() {

		if (!m_camera)
			return;

		if (m_camera->isExposing())
			return QTimer::singleShot(100, this, &ImagingObject::onExposureFinished);

		emit exposureFinished();
		QThread::create([this]() {
			if (m_camera->getImageData(*m_image))
				emit getDataSuccess();
			})->start();
	}
};



//rename to CaptureWidget
class CaptureWidget : public QWidget {
	Q_OBJECT

private:
	CameraBase* m_camera = nullptr;
	FilterWheelBase* m_filter_wheel = nullptr;

	ExposureLineEdit* m_exposure_le = nullptr;
	IntLineEdit* m_gain_le = nullptr;
	ComboBox* m_filter_combo = nullptr;
	ComboBox* m_binning_combo = nullptr;
	SwitchWidget* m_loop_sw = nullptr;
	SwitchWidget* m_save_sw = nullptr;
	SwitchWidget* m_stf_sw = nullptr;
	CapturePushbuttton* m_capture = nullptr;

public:
	CaptureWidget(QWidget* parent = nullptr);

	bool isLoopEnabled()const { return m_loop_sw->isOn(); }

	void connectCamera(CameraBase* camera);

	void disconnectCamera();

	void connectFilterWheel(FilterWheelBase* filter_wheel);

	void disconnectFilterWheel();

	void onExposureFinish();

signals:
	void stfStateChanged(SwitchWidget::State);

	void startExposing();

	void stopExposing();

private:
	void enableCameraItems(bool enable) {}
};




class TemperatureSpinBox : public SpinBox {

	class LineEdit : public QLineEdit {

	public:
		LineEdit(QWidget* parent = nullptr);

	private:
		void paintEvent(QPaintEvent* e)override;
	};

public:
	TemperatureSpinBox(int value, int min, int max, QWidget* parent = nullptr);
};





class SettingsWidget : public QWidget {

	CameraBase* m_camera = nullptr;
	SpinBox* m_gain_sb = nullptr;
	SpinBox* m_offset_sb = nullptr;
	SpinBox* m_usb_limit = nullptr;
	ComboBox* m_camera_mode = nullptr;

public:
	SettingsWidget(CameraBase& camera, QWidget* parent = nullptr);
};



class CoolerWidget : public QWidget {

	CameraBase* m_camera = nullptr;
	QLabel* m_current_pwr = nullptr;
	QLabel* m_current_temp = nullptr;
	SpinBox* m_target_temp_sb = nullptr;
	FlatPushButton* m_cool_pb = nullptr;

public:
	CoolerWidget(CameraBase& camera, QWidget* parent = nullptr);
};



class CameraInfoWidget : public QWidget {

	QLabel* m_name = nullptr;
	QLabel* m_sensor_type = nullptr;
	QLabel* m_sensor_width = nullptr;
	QLabel* m_sensor_height = nullptr;
	QLabel* m_px_sizex_um = nullptr;
	QLabel* m_px_sizey_um = nullptr;
	QLabel* m_min_exp_s = nullptr;
	QLabel* m_max_exp_s = nullptr;
	QLabel* m_max_binx = nullptr;
	QLabel* m_max_biny = nullptr;

public:
	CameraInfoWidget(QWidget* parent = nullptr);

	void setCameraInfo(CameraBase* camera);
};




class CameraWidget : public QWidget {
	Q_OBJECT

private:
	FlatCheckablePushButton* m_info_pb = nullptr;
	FlatCheckablePushButton* m_settings_pb = nullptr;
	FlatCheckablePushButton* m_cooler_pb = nullptr;

	LinkButton* m_connect_pb = nullptr;
	ComboBox* m_camera_combo = nullptr;
	std::unique_ptr<CoolerWidget> m_cooler_w;
	std::unique_ptr<SettingsWidget> m_settings_w;

	std::vector<CameraID> m_camera_ids;
	std::unique_ptr<CameraBase> m_camera = nullptr;

	CameraInfoWidget* m_camera_info_w = nullptr;

public:
	CameraWidget(QWidget* parent = nullptr);

	CameraBase* camera()const { return m_camera.get(); }

signals:
	void cameraConnected(CameraBase* camera);

	void cameraDisconnected();

private:
	void onConnectClick(bool v);

	void scanForCameras();
};




class FilterWheelWidget : public QWidget {
	Q_OBJECT
private:
	LinkButton* m_connect_pb = nullptr;
	ComboBox* m_filter_wheel_combo = nullptr;

	std::vector<FilterWheelID> m_filter_wheel_ids;
	std::unique_ptr<FilterWheelBase> m_filter_wheel = nullptr;

public:
	FilterWheelWidget(QWidget* parent = nullptr);

	FilterWheelBase* filterWheel()const { return m_filter_wheel.get(); }

signals:
	void filterWheelConnected(FilterWheelBase* camera);

	void filterWheelDisconnected();

private:
	void onConnectClick(bool v);

	void scanForFilterWheels();
};




class StatsWidget : public QWidget {

	QLabel* m_width = nullptr;
	QLabel* m_height = nullptr;

	QLabel* m_mean = nullptr;
	QLabel* m_median = nullptr;
	QLabel* m_std_dev = nullptr;
	QLabel* m_mad = nullptr;
	QLabel* m_min = nullptr;
	QLabel* m_max = nullptr;

public:
	StatsWidget(QWidget* parent = nullptr);

	void setStatistics(const RawImageStatistics& stats);
};




class HistogramWidget : public QWidget {

	HistogramView* m_hist_view = nullptr;
	QLabel* m_hist_values = nullptr;

public:
	HistogramWidget(QWidget* parent = nullptr);

	void setHistogram(const HistogramVector& hist);

private:
	bool eventFilter(QObject* obj, QEvent* e);
};



enum class FrameType {
	light,
	dark,
	flat,
	bias,
};

enum class FilterColor {
	luminance,
	red,
	green,
	blue,
	h_alpha,
	s_2,
	o_3
};




class StackedWidget : public QStackedWidget {

	QLabel* m_label = nullptr;
	bool m_editing = false;

public:
	StackedWidget(QWidget* parent = nullptr) : QStackedWidget(parent) {

		this->addWidget(m_label = new QLabel(""));
		m_label->setAlignment(Qt::AlignCenter);
		QPalette p = palette();
		p.setColor(QPalette::Text, Qt::white);
		m_label->setPalette(p);
	}

	void enableEditing(bool v) { this->setCurrentIndex(m_editing = v); }

	QLabel* label()const { return m_label; }
};




//change palette?!
class StackedCombo : public StackedWidget {

	ComboBox* m_combo = nullptr;
public:
	StackedCombo(QWidget* parent = nullptr) : StackedWidget(parent) {
		this->addWidget(m_combo = new ComboBox(this));
		connect(m_combo, &ComboBox::currentIndexChanged, this, [this](int index) { label()->setText(m_combo->currentText()); });
	}

	ComboBox* combobox()const { return m_combo; }
};


//change palette?!
class StackedSpin : public StackedWidget {

	SpinBox* m_spin = nullptr;

	class LineEditStyle : public QCommonStyle {
	public:
		int pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget)const override {

			if (metric == QStyle::PM_TextCursorWidth)
				return 2;

			return QCommonStyle::pixelMetric(metric, option, widget);
		}
	};

public:
	StackedSpin(int value, int min, int max, QWidget* parent = nullptr) : StackedWidget(parent) {

		this->addWidget(m_spin = new SpinBox(value, min, max, this));

		QPalette p = palette();
		p.setBrush(QPalette::Base, QColor(109,109,109));
		p.setBrush(QPalette::Text, Qt::white);
		m_spin->setPalette(p);
		m_spin->setLineEditStyle(new LineEditStyle());

		connect(m_spin, &SpinBox::valueChanged, this, [this](int val) { 
			if (val == -1)
				label()->setText(m_spin->specialValueText());
			else
				label()->setText(QString::number(m_spin->value()) + m_spin->suffix()); 
			});
		m_spin->valueChanged(value);
	}

	SpinBox* spinbox()const { return m_spin; }
};


struct SequenceItem {

	struct Progress {
		int image_num = 0;
		int count = 1;
	};

	int slot_num = 0;
	int count = 1;
	int exposure_length = 1; //seconds
	FrameType frame_type = FrameType::light;
	BinMode bin = BinMode::_1x1;
	int dither_frequency = 0;//every other
	int gain = -1;
	int offset = -1;
};
typedef std::vector<SequenceItem> SequenceItems;


//wont need qobject
class Sequencer : public QObject {
	Q_OBJECT

	ImagingObject* m_img_obj = nullptr;
	std::atomic<bool> m_is_sequence_running = false;
	std::atomic<bool> m_stop = false;
	std::atomic<int> m_img_num = 0;

	SequenceItem m_sequence_item;
public:

	Sequencer(ImagingObject& img_obj);

	~Sequencer()override {
		m_stop = true;
		std::this_thread::sleep_for(std::chrono::seconds(1));
	}

	void startSequencer(SequenceItems&& sequence_items);

	void stopSequencer() { m_stop = true; }

	bool isSequenceRunning()const { return m_is_sequence_running; }

signals:
	void sequenceProgressed(int image_number);

	//void sequenceItemStarted(SequenceItem item);

	//const SequenceItem& currentItem()const { return m_sequence_item; }
//private:
	//void onDataSuccess();
};




class RowHighlightDelegate : public QStyledItemDelegate {
	
	QModelIndex m_hover_index;
	QColor m_color = QColor(69, 69, 229);

public:
	void onIndexChange(const QModelIndex& index) {

		m_hover_index = index;

	}

	void setColor(const QColor& color = QColor(69,69,229)) { m_color = color; }

	void paint(QPainter* p, const QStyleOptionViewItem& opt, const QModelIndex& index)const override {
	
		if (m_hover_index.row() == index.row())
			p->fillRect(opt.rect, m_color);
		else
			p->fillRect(opt.rect, opt.backgroundBrush);
	}
};




//need to update items as sequence progesses
class SequencingTable : public TableWidget {

	enum RowItem {
		slot_num = 0,
		count,
		exposure,
		frame_type,
		bin,
		gain,
		offset
	};

	QModelIndex m_hover_index;

	StackedWidget* m_active_widget = nullptr;
	SequenceItems m_items;

	CameraBase* m_camera = nullptr;
	FilterWheelBase* m_filter_wheel = nullptr;

	SequenceItem& currentSequenceItem() { return m_items[currentRow()]; }

	ComboBox* slotCombo(int row)const { return reinterpret_cast<StackedCombo*>(this->cellWidget(row, slot_num))->combobox(); }
	ComboBox* frameCombo(int row)const { return reinterpret_cast<StackedCombo*>(this->cellWidget(row, frame_type))->combobox(); }
	ComboBox* binCombo(int row)const { return reinterpret_cast<StackedCombo*>(this->cellWidget(row, bin))->combobox(); }
	SpinBox* gainSpin(int row)const { return reinterpret_cast<StackedSpin*>(this->cellWidget(row, gain))->spinbox(); }
	SpinBox* offsetSpin(int row)const { return reinterpret_cast<StackedSpin*>(this->cellWidget(row, offset))->spinbox(); }

public:
	SequencingTable(QWidget* parent = nullptr);

	void addRow();

	void removeCurrentRow();

	void insertSequenceItem(int row, SequenceItem item);

	SequenceItems seuenceItems()const { return m_items; }

	void connectCamera(CameraBase* camera);

	void disconnectCamera();

	void connectFilterWheel(FilterWheelBase* filter_wheel);

	void disconnectFilterWheel();

	void moveSelectedRowUp();

	void moveSelectedRowDown();

private:
	void setSlotCount(int row, int slot_count);

	void setMaxBin(int rowm, BinMode bin);
};



class AltMediaButton : public PushButton {

	QIcon m_base_icon;
	QIcon m_hover_icon;
	bool m_mouse_over = false;

	static QString mediaIcons() { return "./Icons//MediaIcons"; }

protected:
	bool isMouseOver()const { return m_mouse_over; }

	AltMediaButton(const QIcon& base, const QIcon& hover, QWidget* parent = nullptr);

public:
	static AltMediaButton* addButton(QWidget* parent = nullptr) {
		return new AltMediaButton(QIcon(mediaIcons() + "//add_48dp_white.svg"), QIcon(mediaIcons() + "//add_48dp_purple.svg"), parent);
	}

	static AltMediaButton* deleteButton(QWidget* parent = nullptr) {
		return new AltMediaButton(QIcon(mediaIcons() + "//delete_48dp_white.svg"), QIcon(mediaIcons() + "//delete_48dp_purple.svg"), parent);
	}

	static AltMediaButton* upArrowButton(QWidget* parent = nullptr) {
		return new AltMediaButton(QIcon(mediaIcons() + "//keyboard_arrow_up_48dp_white.svg"), QIcon(mediaIcons() + "//keyboard_arrow_up_48dp_purple.svg"), parent);
	}

	static AltMediaButton* downArrowButton(QWidget* parent = nullptr) {
		return new AltMediaButton(QIcon(mediaIcons() + "//keyboard_arrow_down_48dp_white.svg"), QIcon(mediaIcons() + "//keyboard_arrow_down_48dp_purple.svg"), parent);
	}

private:
	void enterEvent(QEnterEvent* e)override { m_mouse_over = true; PushButton::enterEvent(e); }

	void leaveEvent(QEvent* e)override { m_mouse_over = false; PushButton::leaveEvent(e); }

protected:
	virtual void paintEvent(QPaintEvent* e)override;
};


/*class CheckableAltMediaButton : public AltMediaButton {

	QIcon m_base_checked_icon;
	QIcon m_hover_checked_icon;

	CheckableMediaButton(const QIcon& base_unchecked, const QIcon& hover_unchecked, const QIcon& base_checked, const QIcon& hover_checked, QWidget* parent = nullptr) : m_base_checked_icon(base_checked), m_hover_checked_icon(hover_checked), MediaButton(base_unchecked, hover_unchecked, parent) {
		this->setCheckable(true);
	}

	//void paintEvent(QPaintEvent* e)override;
};*/


/*class SequencerButton : public MediaIconButton {
	
	SequencerButton(const QIcon& base, const QIcon& hover, QWidget* parent = nullptr);

public:
	static SequencerButton* addButton(QWidget* parent = nullptr) {
		auto p = new SequencerButton(QIcon(sequencerIcons() + "//add_48dp_white.svg"), QIcon(sequencerIcons() + "//add_48dp_purple.svg"), parent);
		p->setToolTip("Add New Row");
		return p;
	}

	static SequencerButton* removeButton(QWidget* parent = nullptr) {
		auto p = new SequencerButton(QIcon(sequencerIcons() + "//delete_48dp_white.svg"), QIcon(sequencerIcons() + "//delete_48dp_purple.svg"), parent);
		p->setToolTip("Remove Selected Row");
		return p;
	}

	static SequencerButton* moveUpButton(QWidget* parent = nullptr) {
		auto p = new SequencerButton(QIcon(sequencerIcons() + "//keyboard_arrow_up_48dp_white.svg"), QIcon(sequencerIcons() + "//keyboard_arrow_up_48dp_purple.svg"), parent);
		p->setToolTip("Move Row Up");
		return p;
	}

	static SequencerButton* moveDownButton(QWidget* parent = nullptr) {
		auto p = new SequencerButton(QIcon(sequencerIcons() + "//keyboard_arrow_down_48dp_white.svg"), QIcon(sequencerIcons() + "//keyboard_arrow_down_48dp_purple.svg"), parent);
		p->setToolTip("Move Row Down");
		return p;
	}
};*/



/*class CheckableSequencerButton : public SequencerButton {

	QIcon m_base_checked_icon;
	QIcon m_hover_checked_icon;

	CheckableSequencerButton(const QIcon& base_unchecked, const QIcon& hover_unchecked, const QIcon& base_checked, const QIcon& hover_checked,  QWidget* parent = nullptr) : m_base_checked_icon(base_checked), m_hover_checked_icon(hover_checked), SequencerButton(base_unchecked, hover_unchecked, parent) {

		this->setCheckable(true);
	}

public:
	static CheckableSequencerButton* startStop(QWidget* parent = nullptr) {
		auto p = new CheckableSequencerButton(QIcon(mediaIcons() + "//play_arrow_white.svg"), QIcon(mediaIcons() + "//play_arrow_purple.svg"), QIcon(mediaIcons() + "//stop_48dp_white.svg"), QIcon(mediaIcons() + "//stop_48dp_purple.svg"), parent);
		connect(p, &PushButton::toggled, p, [p](bool v) { (v) ? p->setToolTip("Stop Sequence") : p->setToolTip("Start Sequence"); });
		return p;
	}

private:
	void paintEvent(QPaintEvent* e)override;
};*/


class SequencerWidget : public QWidget {


	SequencingTable* m_table = nullptr;


public:
	SequencerWidget(QWidget* parent = nullptr);

};





class ImageCaptureDialog : public Dialog {
	Q_OBJECT

private:
	RawImageDisplay* m_image_display = nullptr;
	ImagingObject* m_img_obj = nullptr;
	//Sequencer* m_sequencer = nullptr;

	StatsWidget* m_stats_w = nullptr;
	CameraWidget* m_camera_w = nullptr;
	FilterWheelWidget* m_filter_w = nullptr;

	ComboBox* m_camera_combo = nullptr;
	HistogramWidget* m_hist_w = nullptr;
	HistogramView* m_hist_view = nullptr;

	CaptureWidget* m_capture_w = nullptr;
	QString m_exp_progrss_str;
	QLabel* m_exp_progrss_label = nullptr;
	TimedProgressBar* m_exp_prgress_bar = nullptr;

public:
	ImageCaptureDialog(QWidget* parent = nullptr);

private:
	void addExposureProgressItems();

	void showProgressInfo();

	void hideProgressInfo();

	void closeEvent(QCloseEvent* e)override;
};

