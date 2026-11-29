#pragma once

#include "ProcessDialog.h"

#include "StarDetector.h"

#include "ImageStacking.h"
#include "Drizzle.h"
#include "ImageCalibration.h"
#include "SpecializedWidgets.h"
#include "ImageIntegrationProcess.h"


struct FileLineEdit : public LineEdit {

	FileLineEdit(QWidget* parent = nullptr);

	std::filesystem::path path()const { return this->text().toStdString(); }
};




class StackingDialogBase : public ProcessDialog {
	Q_OBJECT

private:
	const int bw = 115;
	const QString m_masterfile_typelist = "FITS file(*.fits *.fts *.fit);;";

protected:
	QString m_typelist = "FITS file(*.fits *.fts *.fit);;";

	std::vector<std::filesystem::path> m_paths;
	ImageFiles m_imagefiles;

	ListWidget* m_file_list_view = nullptr;
	PushButton* m_add_files_pb = nullptr;

	FileLineEdit* m_dark_le = nullptr;
	FileLineEdit* m_flat_le = nullptr;

	TextDisplay* m_text = nullptr;
	Image32 m_output;
	QString m_output_name = "StackedImage";

	StackingDialogBase(const QString& name, int height, Workspace* parent = nullptr);

	virtual void resetDialog() override;

signals:
	void processFinished(Status s);

private:
	void onFinished(Status status);

	void addFileSelection();

	void addMasterFrameSelection();

	void showPreview()override {}
};





class ImageStackingDialog : public StackingDialogBase {

	ImageIntegrationProcess m_iip;

	StarDetectionCollapsable* m_stardetection_cw = nullptr;
	StackingCollapsable* m_stacking_cw = nullptr;
	CheckBox* m_rejection_cb = nullptr;

public:
	ImageStackingDialog(Workspace* parent = nullptr);

private:
	void showTextDisplay();

	void resetDialog()override;

	void apply()override;
};





class DrizzleIntegrationDialog : public StackingDialogBase {

	DrizzleIntegrationProcesss m_dip;

	DoubleInput* m_dropsize_inp = nullptr;
	SpinBox* m_scale_factor_sb = nullptr;
	CheckBox* m_rejection_cb = nullptr;

public:
	DrizzleIntegrationDialog(Workspace* parent = nullptr);

private:
	void showTextDisplay();

	void resetDialog()override;

	void apply()override;
};