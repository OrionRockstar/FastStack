#pragma once
#include "Image.h"
#include "ImageWindow.h"
#include "StarDetector.h"
#include "SpecializedWidgets.h"
#include "ImageStackingDialog.h"
#include "Maths.h"



class StarAlignment {

public:
	struct ImageParams {
		bool include = true;
		bool reference = false;
		ImageWindow8* image_window = nullptr;
		ImageParams(ImageWindow8* iw) : image_window(iw) {}
	};

private:
	StarDetector m_sd;// = StarDetector(200);
	bool m_overwrite = false;
	uint16_t m_maxstars = 200;
	std::vector<ImageParams> m_params;
	HomographyTransformation m_ht;

public:
	StarAlignment() = default;

	void clear() { m_params.clear(); }

	StarDetector& starDetector() { return m_sd; }

	Interpolator& interpolator() { return m_ht.interpolator(); }

	void overwriteImages(bool overwrite) { m_overwrite = overwrite; }

	bool addImage(ImageWindow8* iw);

	void removeImage(ImageWindow8* iw);

	void setAsReference(ImageWindow8* iw);

	void includeImage(ImageWindow8* iw, bool include);

	//return status
	void apply();
};





class ImageSelectionDialog : public QDialog {
	Q_OBJECT

	QListWidget* m_img_list = nullptr;
public:
	ImageSelectionDialog(QMdiArea& workspace, QWidget* parent);

signals:
	void imageWindowSelected(ImageWindow8* iw);
};






class ImageTable : public QTableWidget {
	Q_OBJECT

private:
	StarAlignment* m_sa = nullptr;

	struct Label : QLabel {
		ImageWindow8* image_window = nullptr;
		Label(ImageWindow8* iw, QWidget* parent = nullptr) : image_window(iw), QLabel(iw->name(), parent) {}
	};

public:
	ImageTable(StarAlignment& sa, QWidget* parent = nullptr);

	CheckCrossBox* checkBox(int row)const;

	ImageWindow8* imageAt(int row)const;

	void addImage(ImageWindow8* iw);

	void removeImage(ImageWindow8* iw);

signals:
	void imageRemoved(ImageWindow8* iw);

private:
	bool event(QEvent* e);

	void rowRemoval(int row);
};





class StarAlignmentDialog : public ProcessDialog {

	StarAlignment m_sa;

	const int m_button_width = 115;

	//add reference indicator/selector
	ImageTable* m_img_table = nullptr;
	//change to checkcrossbox
	CheckBox* m_overite_cb = nullptr;

	PushButton* m_add_img_pb = nullptr;

	StarDetectionCollapsable* m_stardetection_cw = nullptr;
	InterpolationCollapsable* m_interpolation_cw = nullptr;

public:
	StarAlignmentDialog(Workspace* parent);

private:
	void addInputs();

	void addImages();

	void resetDialog();

	void showPreview() {}

	void apply();
};