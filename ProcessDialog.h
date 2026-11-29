#pragma once
#include <qwidget.h>
#include "Star.h"
#include "Workspace.h"
#include "CustomWidgets.h"
#include "ImageWindow.h"
#include "ProcessSignals.h"


class DialogToolbar : public QWidget {
	Q_OBJECT

public:
	static const int m_toolbarHeight = 24;
	QSize m_button_size = { 24,24 };

	bool m_apply_dd = true;
	FlatPushButton* m_apply_dd_pb = nullptr;
	QIcon m_apply_to_icon;

	bool m_apply = true;
	FlatPushButton* m_apply_pb = nullptr;
	QIcon m_apply_icon;

	bool m_preview = true;
	FlatPushButton* m_preview_pb = nullptr;
	QIcon m_preview_icon;

	FlatPushButton* m_reset_pb = nullptr;
	QIcon m_reset_icon;

public:
	DialogToolbar(QWidget* parent, bool preview = true, bool apply_dd = true, bool apply = true);

	template <typename Func>
	void connectFunctions(const QObject* receiver, Func&& apply_to_dd, Func&& apply, Func&& preview, Func&& reset) {

		connect(m_apply_dd_pb, &QPushButton::pressed, receiver, apply_to_dd);
		connect(m_apply_pb, &QPushButton::released, receiver, apply);
		connect(m_preview_pb, &QPushButton::released, receiver, preview);
		connect(m_reset_pb, &QPushButton::released, receiver, reset);
	}

	void setGeometry(int x, int y, int w);

	void resize(int width);

	static int toolbarHeight() { return m_toolbarHeight; }
private:
	void addApplyDDButton();

	void addApplyButton();

	void addPreviewButton();

	void resizeEvent(QResizeEvent* e);
};





class Timer : public QTimer {
	Q_OBJECT
private:
	uint32_t m_default_interval_msec = 100;

	void onTimout() { 
		if (this->interval() != m_default_interval_msec)
			this->setInterval(m_default_interval_msec); 
	}

public:
	Timer(int default_interval_msec, QWidget* parent = nullptr) : m_default_interval_msec(default_interval_msec), QTimer(parent) {
		this->setSingleShot(true);
		this->setInterval(default_interval_msec);
		connect(this, &QTimer::timeout, this, &Timer::onTimout);
	}

	Timer() = default;

	uint32_t defaultInterval()const { return m_default_interval_msec; }

	void setDefaultInterval(uint32_t msec) { this->setInterval(m_default_interval_msec = msec); }
};



//rename to ProgressBar
//not really needed if using new process signals
/*class ProgressSignals : public QObject {
	Q_OBJECT

public:
signals:
	void emitProgress(int val);

	void emitText(const QString& text);

	void finished();
};*/



class ProgressDialog : public QProgressDialog {
	Q_OBJECT

public:
	//ProgressDialog(QWidget* parent = nullptr);

	ProgressDialog(ProcessSignals* signal_object, QWidget* parent = nullptr);
};






class TextDisplay : public QDialog {

	Q_OBJECT

		QPlainTextEdit* m_pte;
public:
	TextDisplay(const QString& title, QWidget* parent = nullptr);

	//alignment
	void displayMatrix(const Matrix& m);

	//display filenames and other intergration data
	void displayText(const QString& txt);

	//stacking
	void displayProgress(int progress);

	//alignment
	void displayPSFData(uint16_t star_nums, const PSF& psf);

signals:
	void onClose();

private:
	void resizeEvent(QResizeEvent* e) {
		QDialog::resizeEvent(e);
		m_pte->resize(size());
	}

	void closeEvent(QCloseEvent* e) {
		QDialog::closeEvent(e);
		emit onClose();
		e->accept();
	}
};





static void MessageBox(const QString& message, QWidget* parent) {
	QMessageBox::information(parent, "FastStack", message);
}





class ProcessDialog : public Dialog {
	Q_OBJECT

private:
	DialogToolbar* m_toolbar = nullptr;

	QTimer m_timer;

	bool m_finished = true;
	QString m_name;
	Workspace* m_workspace;
	PreviewWindowBase* m_preview = nullptr;

protected:
	bool isPreviewProcessRunning()const { return !m_finished; }

	template<typename T = uint8_t>
	PreviewWindow<T>* preview()const { return previewRecast<T>(m_preview); }
	
	ImageType currentImageType()const { return imageRecast<>(m_workspace->currentSubWindow()->widget())->type(); }

	template<typename T = uint8_t>
	ImageWindow<T>* currentImageWindow()const { return imageRecast<T>(m_workspace->currentSubWindow()->widget()); }

public:
	ProcessDialog(const QString& name, const QSize& size, Workspace* parent_workspace, bool preview = true, bool apply_dd = true, bool apply = true);

	QString name()const { return m_name; }

	void enableSiblings_Subwindows(bool enable);

	//void resizeDialog(int w, int h) {}

	//void resizeDialog(const QSize& size);

	bool isPreviewValid()const;

	void changeHeightBy(int delta);

	void connectCollapsableWidget(CollapsableWidget* cw);

signals:
	void processDropped();

	void previewAdded();

	void previewRemoved();

private:
	void resizeMethod(int w, int h)override;

	void removePreview();

	void createDragInstance();

	void resizeEvent(QResizeEvent* e)override;

protected:
	virtual void connectZoomWindow();

	virtual void onZoomWindowCreated();

	virtual void onZoomWindowClosed();

	Workspace* workspace()const { return m_workspace; }

	void applytoPreview();

	void startTimer() { 
		if (isPreviewValid())
			m_timer.start(); 
	}

	void setTimerInterval(int msec) {
		m_timer.setInterval(msec);
	}

	void showPreviewWindow(bool ignore_zoomwindow = false, PreviewWindowBase* preview = nullptr);

	virtual void onImageWindowCreated() {}

	virtual void onImageWindowClosed() {}

	virtual void onImageWindowUpdated() { applytoPreview(); }

	virtual void closeEvent(QCloseEvent* close);

	virtual void resetDialog() {}

	virtual void showPreview() { showPreviewWindow(); }

	virtual void apply() {}

	virtual void applyPreview() {};
};

