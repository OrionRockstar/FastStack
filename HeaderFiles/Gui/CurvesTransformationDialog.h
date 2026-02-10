#pragma once

#include "CurvesTransformation.h"
#include "ImageWindow.h"
#include "CustomWidgets.h"
#include "ProcessDialog.h"



class CurveTransformScene : public CurveScene {
	CurveTransform* m_ctp;

	std::array<QColor, 10> m_color = { QColor{255,000,000}, {000,255,000}, {000,000,255}, {255,255,255}, {255,255,255},
										 {255,127,000}, {000,255,127}, {255,000,128}, {255,255,0}, {178,102,255} };

	ColorComponent m_comp = ColorComponent::rgb_k;
	std::array<CurveItem*, 10> m_curve_items;


	CurveItem* curve()const override { return m_curve_items[int(m_comp)]; }
public:
	CurveTransformScene(CurveTransform* ctp, QRect rect, QWidget* parent);

	CurveTransformScene() = default;

	void onCurveTypeChange(int id);

	QColor color(ColorComponent comp) { return m_color[int(comp)]; }

	CurveItem* curveItem()const {
		return m_curve_items[int(m_comp)];
	}

	ColorComponent currentComponent()const { return m_comp; }

	void changeComponent(int id);

	void resetScene();
};





class CurveGraphicsView : public QGraphicsView {

	struct Axis {
		QImage x_axis = QImage(0, 0, QImage::Format::Format_ARGB32);
		QImage y_axis = QImage(0, 0, QImage::Format::Format_ARGB32);
	};

	std::array<Axis, 10> m_color_axis;

public:
	CurveGraphicsView(CurveTransformScene* scene, QWidget* parent);

	void loadAxis();

	void drawBackground(QPainter* painter, const QRectF& rect)override;
};





class CurvesTransformationDialog : public ProcessDialog {
	Q_OBJECT

private:
	CurveTransform m_ct;

	CurveTransformScene* m_curve_scene;
	CurveGraphicsView* m_gv;

	QButtonGroup* m_component_bg;
	CurveTypeButtonGroup* m_curve_type_bg;


	DoubleLineEdit* m_input_le;
	DoubleLineEdit* m_output_le;

	QLabel* m_current_point;

public:
	CurvesTransformationDialog(Workspace* parent = nullptr);

private:
	void addComponentSelection();

	void addPointLineEdits();

	void addPointSelection();

	void resetDialog();

	void apply();

	void applyPreview();
};