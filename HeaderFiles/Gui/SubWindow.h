#pragma once
#include "CustomWidgets.h"

class ImageWindowBase;
class SubWindow : public QMdiSubWindow {
	Q_OBJECT

private:
	QTimer* m_timer = nullptr;

public:
	SubWindow(QWidget* widget);

	void resizeToFit(int w, int h);

	ImageWindowBase* imageWindow()const { return reinterpret_cast<ImageWindowBase*>(this->widget()); }

signals:
	void actionTriggered();

	void actionFinished();

	void clearUndoHistory();

private:
	void action();

	OpaqueStyle* opaqueStyle()const { return dynamic_cast<OpaqueStyle*>(style()); }

	bool event(QEvent* e);

	void mousePressEvent(QMouseEvent* e);

	void mouseMoveEvent(QMouseEvent* e);

	void mouseReleaseEvent(QMouseEvent* e);

	void paintEvent(QPaintEvent* e);
};

