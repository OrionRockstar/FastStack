#pragma once
#include "StarDetector.h"
#include "CustomWidgets.h"
#include "HistogramView.h"
#include <QtDataVisualization/Q3DSurface>
#include <QtDataVisualization/Q3DScatter>

class PSFTable : public QTableWidget {
	Q_OBJECT
private:
	static const int m_columns = 13;

	class TableWidgetItem : public QTableWidgetItem {

		float m_value = 0.0;

	public:
		TableWidgetItem(float value, int precision = 6, const QString& suffix = "") : m_value(value), QTableWidgetItem() {
			this->setText(QString::number(value, 'f', precision) + suffix);
		}

		bool operator<(const QTableWidgetItem& other)const override {
			return (m_value < reinterpret_cast<const TableWidgetItem*>(&other)->m_value);
		}
	};

	using QTableWidget::setItem;

public:
	PSFTable(QWidget* parent = nullptr);

signals:
	void psfSelected(const PSF* psf);

public:
	void selectPSF(const PSF* psf);

	void addRow(const PSF& psf);

	bool event(QEvent* e);

	void mousePressEvent(QMouseEvent* e);

	void mouseReleaseEvent(QMouseEvent* e);
};





class PSFUtilityDialog : public Dialog {
	Q_OBJECT

private:
	StarDetector m_sd;
	const Image8* m_img;

	const QString stars_txt = "Stars Detected: ";
	QLabel* m_stars_detected = nullptr;
	const QString fwhm_txt = "Average FWHM: ";
	QLabel* m_average_FWHM = nullptr;

	PSFVector m_psf_vector;
	PSFTable* m_psf_table = nullptr;
	const int columns = 13;

	DoubleInput* m_sigmaK_input = nullptr;
	DoubleInput* m_roundness_input = nullptr;
	ComboBox* m_psf_combo = nullptr;
	DoubleSpinBox* m_beta_sb = nullptr;

	PushButton* m_run_psf_pb = nullptr;
	PushButton* m_clear_pb = nullptr; //clears psf_list/table
	PushButton* m_reset_pb = nullptr; //resets star_detector and respective controls
	QThread* m_thread = nullptr;;

public:
	PSFUtilityDialog(QWidget* parent = nullptr);

	template<typename T>
	PSFUtilityDialog(const Image<T>& img, const QString& name, QWidget* parent = nullptr);

signals:
	void onDetection(PSFVector* psf_detector);

	void psfSelected(const PSF* psf);

	void psfCleared();

public:
	void selectPSF(const PSF* psf);

private:
	void addStarDetctionInputs();

	void addButtons();

	void runPSFDetection();

	void closeEvent(QCloseEvent* e);
};





class StatisticsDialog : public Dialog {
	Q_OBJECT

		struct Label : QLabel {

			Label(const QString& txt, QWidget* parent = nullptr) : QLabel(txt, parent) {
				this->setAlignment(Qt::AlignCenter);
			}
	};

	const StatsVector* m_stats_vector = nullptr;

	ComboBox* m_bit_depth_combo = nullptr;

	CheckBox* m_clip_cb;

	QTableWidget* m_stats_table;

	const QStringList m_stat_labels = { "Px Count","Mean","Median","StdDev","AvgDev","MAD","Minimum","Maximum","","" };

public:
	StatisticsDialog(const QString& img_name, const StatsVector& statsvector, QWidget* parent = nullptr);

	void updateStats(const StatsVector& statsvector);

	bool isChecked()const { return m_clip_cb->isChecked(); }
signals:
	void clipped(bool clip);

private:
	void addStatsTable();

	void addBitDepthCombo();
};





class HistogramDialog : public Dialog {
	Q_OBJECT

private:
	const Image8* m_img = nullptr;
	HistogramView* m_hist_view = nullptr;
	CheckBox* m_clip_cb = nullptr;
	ComboBox* m_resolution_combo = nullptr;
	ComboBox* m_gstyle_combo = nullptr;
	QLabel* m_hist_data = nullptr;

public:
	template<typename T>
	HistogramDialog(const QString& img_name, const Image<T>& img, QWidget* parent = nullptr);

	HistogramView* histogramView()const { return m_hist_view; }

private:
	void addResolutionCombo();

	void addGraphStyleCombo();

	void resizeEvent(QResizeEvent* e);
};





class SideWidget : public QWidget {
	Q_OBJECT

		enum class State : uint8_t {
		expanded,
		collapsed
	};

	//Dialog* m_dialog;
	State m_state = State::collapsed;
	const int m_collapsed_width = 25;
	const int m_expanded_width = 150;

	PushButton* m_resize_pb = nullptr;

public:
	SideWidget(QWidget* parent);

signals:
	void sizeChanged();

private:
	void onPress();
};





class Image3DDialog : public QWidget {
	Q_OBJECT

		Q3DSurface* m_graph = nullptr;
	QWidget* m_container = nullptr;

	QLinearGradient m_gradient = defaultGradient();
	QSurfaceDataProxy* m_img_proxy = nullptr;
	QSurface3DSeries* m_img_series = nullptr;
	int m_width = 0;

	SideWidget* m_side_widget = nullptr;

	const float darkRedPos = 1.0f;
	const float redPos = 0.8f;
	const float yellowPos = 0.6f;
	const float greenPos = 0.4f;
	const float darkGreenPos = 0.2f;

public:
	template<typename T>
	Image3DDialog(const QString& img_name, const Image<T>& img, QWidget* parent = nullptr);

signals:
	void windowClosed();

private:
	QLinearGradient defaultGradient();

	template<typename T>
	int computeBinFactor(const Image<T>& img);

	template<typename T>
	Image<T> binImage(const Image<T>& img);

	template<typename T>
	float lumValue(const Image<T>& img, int x, int y);

	template<typename T>
	void fillImageProxy(const Image<T>& img);

};