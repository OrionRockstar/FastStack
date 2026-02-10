#pragma once

#include "MorphologicalTransformation.h"
#include "ProcessDialog.h"

class MorphologicalKernelScene : public QGraphicsScene {

	MorphologicalTransformation* m_mt;
	QList<QGraphicsItem*> m_items;

	std::array<QPen, 2> m_pens = { QPen(QColor(169,169,169), 0.5), QPen(QColor(0, 0, 0), 0.5) };
	std::array<QBrush, 2> m_brushes = { Qt::transparent, QColor(255,255,255) };

public:
	MorphologicalKernelScene(MorphologicalTransformation& mt, QRect rect);

	void drawElements();

	void recolorElements();

	void mousePressEvent(QGraphicsSceneMouseEvent* event);
};




class MorphologicalTransformationDialog : public ProcessDialog {

	MorphologicalTransformation m_mt;

	QGraphicsView* m_gv;
	MorphologicalKernelScene* m_mks;

	DoubleInput* m_selection_inp = nullptr;

	DoubleInput* m_amount_inp = nullptr;

	ComboBox* m_filter_combo = nullptr;

	ComboBox* m_kerenl_size_combo = nullptr;

public:
	MorphologicalTransformationDialog(Workspace* parent = nullptr);

private slots:
	void setMask_true();

	void setMask_false();

	void setMask_Circular();

	void setMask_Diamond();

	void invertMask();

	void rotateMask();

private:
	void addKernelPB();

	void addKernelScene();

	void addKernelSizeCombo();

	void addFilterSelectionCombo();

	void addInputs();

	void resetDialog();

	void apply();
};