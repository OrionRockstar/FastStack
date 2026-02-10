#pragma once
#include <qobject.h>

class PSF;
class Matrix;

class ProcessSignals : public QObject {
	Q_OBJECT
public:
	ProcessSignals(QObject* parent = nullptr) : QObject(parent) {}

signals:
	void text(const QString& txt);

	void psfData(uint16_t num_stars, const PSF& psf);

	void matrix(const Matrix& m);

	void progress(int progress);

	void finished();
};