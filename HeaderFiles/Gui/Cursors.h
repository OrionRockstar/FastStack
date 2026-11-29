#pragma once
#include <QCursor>

class CrossCursor : public QCursor {

	static QPixmap crossCursor(const QSize& size = { 32,32 }) {

		QPixmap pm(size);
		pm.fill(Qt::transparent);

		QPainter p(&pm);
		QPen pen({ 150,69,255 });
		pen.setWidth(2);
		p.setPen(pen);

		int ym = size.height() / 2;
		int xm = size.width() / 2;

		p.drawLine(0, ym, size.width(), ym);
		p.drawLine(xm, 0, xm, size.height());

		pen.setWidth(1);
		p.setPen(pen);
		p.drawRect(3 * xm / 4, 3 * ym / 4, (xm - 1) / 2, (ym - 1) / 2);

		return pm;
	}

public:
	CrossCursor() : QCursor(crossCursor()) {}
};





class PanCursor : public QCursor {

	static QPixmap panCursor(const QSize& size = { 24,24 }) {

		QPixmap pix("./Icons//sizeall-cursor.png");
		return pix.scaled(size, Qt::KeepAspectRatio, Qt::TransformationMode::SmoothTransformation);
	}

public:
	PanCursor() : QCursor(panCursor()) {}
};





class PencilCursor : public QCursor {

	static QPixmap pencilCursor(const QSize& size = { 24,24 }) {

		QPixmap pix("./Icons//pencil-cursor.png");
		return pix.scaled(size, Qt::KeepAspectRatio, Qt::TransformationMode::SmoothTransformation);
	}

public:
	PencilCursor() : QCursor(pencilCursor(), 0, 24) {}
};