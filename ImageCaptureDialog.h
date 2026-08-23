#pragma once
#include "CustomWidgets.h"
#include "RawImage.h"
#include "Cursors.h"
#include "Camera.h"
#include "HistogramTransformation.h"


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

	//const int m_min_factor_poll = -10;
	//const int m_max_factor_poll = 30;
	//int m_factor_poll = -4;

	//double m_factor = 1.0 / abs(m_factor_poll);//0.25;
	//double m_old_factor = m_factor;

	QPointF m_offset;
	QPoint m_mousePos;
	//std::vector<uint16_t> m_stf_lut;
	//std::array<uint16_t, 65536> m_stf_lut;
	//ScreenTransferFunction m_stf;
	RawImageStatistics m_stats;
	bool m_enable_stf = true;
	//bool m_compute_stf = true;
	//bool m_enable_stf = false;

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
	ExposureLineEdit(int default_value, IntValidator* validator, QWidget* parent = nullptr);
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


class ImagingWidget : public QWidget {
	Q_OBJECT

private:
	RawImage* m_image = nullptr;
	CameraBase* m_camera = nullptr;
	FilterWheel* m_filter_wheel = nullptr;

	ExposureLineEdit* m_exposure_le = nullptr;
	IntLineEdit* m_gain_le = nullptr;
	ComboBox* m_filter_combo = nullptr;
	ComboBox* m_binning_combo = nullptr;
	SwitchWidget* m_loop_sw = nullptr;
	SwitchWidget* m_save_sw = nullptr;
	SwitchWidget* m_stf_sw = nullptr;
	CapturePushbuttton* m_capture = nullptr;

	ExposureTimer* m_exp_timer = new ExposureTimer(this);

public:
	ImagingWidget(RawImage& img, QWidget* parent = nullptr);

	ExposureTimer* exposusreTimer()const { return m_exp_timer; }

	SwitchWidget* stfSwitchWidget()const { return m_stf_sw; }

	void connectCamera(CameraBase* camera);

	void disconnectCamera();

	void connectFilterWheel(FilterWheel* filter_wheel);

	void disconnectFilterWheel();

signals:
	void exposureStarted();

	void exposureStopped();

	void getDataSuccess();

	//void enableSTF(bool v);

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
	std::unique_ptr<FilterWheel> m_filter_wheel = nullptr;

public:
	FilterWheelWidget(QWidget* parent = nullptr);

	FilterWheel* filterWheel()const { return m_filter_wheel.get(); }

signals:
	void filterWheelConnected(FilterWheel* camera);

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




class ImageCaptureDialog : public Dialog {
	Q_OBJECT
private:
	RawImageDisplay* m_image_display = nullptr;

	StatsWidget* m_stats_w = nullptr;
	CameraWidget* m_camera_w = nullptr;
	FilterWheelWidget* m_filter_w = nullptr;

	LinkButton* m_connect_pb = nullptr;
	ComboBox* m_camera_combo = nullptr;

	ImagingWidget* m_imaging_w = nullptr;
	QString m_exp_progrss_str;
	QLabel* m_exp_progrss_label = nullptr;
	TimedProgressBar* m_exp_prgress_bar = nullptr;

signals:
	void getDataSuccess();

public:
	ImageCaptureDialog(QWidget* parent = nullptr);

private:
	void addExposureProgressItems();

	void showProgressInfo();

	void hideProgressInfo();
};

