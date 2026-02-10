#pragma once
#include "LRGBCombination.h"
#include "ProcessDialog.h"



class LRGBCombinationDialog : public ProcessDialog {

	LRGBCombination m_lrgbc;

	GroupBox* m_image_selection_gb;
	QGridLayout* m_image_selection_layout;

	CheckBox* m_lum_cb;
	ImageComboBox* m_lum_combo;

	CheckBox* m_red_cb;
	ImageComboBox* m_red_combo;

	CheckBox* m_green_cb;
	ImageComboBox* m_green_combo;

	CheckBox* m_blue_cb;
	ImageComboBox* m_blue_combo;

	CollapsableWidget* m_image_weight_cw = nullptr;
	DoubleInput* m_lumw_inp = nullptr;
	DoubleInput* m_redw_inp = nullptr;
	DoubleInput* m_greenw_inp = nullptr;
	DoubleInput* m_bluew_inp = nullptr;

public:
	LRGBCombinationDialog(Workspace* workspace);
private:
	void onImageWindowCreated()override;

	void onImageWindowClosed()override;

	void addImageSelection();

	void addLumInputs();

	void addRedInputs();

	void addGreenInputs();

	void addBlueInputs();

	void addImageWeights();

	void addLWeightInputs();

	void addRWeightInputs();

	void addGWeightInputs();

	void addBWeightInputs();

	void addChrominaceNRInputs();

	void resetDialog();

	void showPreview() {}

	void apply();

	void applytoPreview() {}
};