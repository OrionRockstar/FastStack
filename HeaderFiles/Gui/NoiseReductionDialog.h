#pragma once
#include "ProcessDialog.h"
#include "Wavelet.h"
#include "SpecializedWidgets.h"


class LayerTable : public QTableWidget {
	Q_OBJECT
private:
	struct Label : QLabel {

		Label(const QString& txt, QWidget* parent = nullptr) : QLabel(txt, parent) {
			this->setAlignment(Qt::AlignRight);
			this->setIndent(5);
		}
	};

	class CheckLabel : public QWidget {
		CheckCrossBox* m_checkbox = nullptr;
		Label* m_label = nullptr;
	public:
		CheckLabel(const QString& txt, QWidget* parent = nullptr) : QWidget(parent) {
			m_label = new Label(txt, this);
			m_checkbox = new CheckCrossBox(this);
			m_checkbox->move(3, 3);
			m_checkbox->setChecked(true);
			//connect(m_checkbox, &CheckBox::clicked, this, &CheckLabel::clicked);
		}

		CheckCrossBox* checkCrossBox()const { return m_checkbox; }
	private:
		void resizeEvent(QResizeEvent* e) {
			QWidget::resizeEvent(e);
			m_label->resize(size());
		}
	};

	static QString paramaeterText(const NoiseReduction::LayerParams& params) {

		QString txt = " ";
		if (params.bias != 0.0f) {
			if (params.bias > 0.0f)
				txt += '+';
			txt += QString::number(params.bias, 'f', 3);
		}

		if (params.enable)
			txt += " NR(" + QString::number(params.threshold, 'f', 3) + ',' +
				QString::number(params.amount, 'f', 2) + ',' +
				QString::number(params.iterations) + ')';

		return txt;
	}
	const NoiseReduction* m_nr = nullptr;

public:
	LayerTable(int rows, int cols, const NoiseReduction& nr, QWidget* parent = nullptr);

	void addLayersFrom(int layer);

	void updateParameter(int layer);

	void includeLayer(int layer, bool include);

	void updateScale();

signals:
	void layerSelected(int layer);

	void layerIncluded(int layer, bool v);

private:
	int layerScale(int layer)const;
};





class NoiseReductionDialog : public ProcessDialog {

	QButtonGroup* m_scale_bg = nullptr;
	ComboBox* m_algo_combo = nullptr;

	NoiseReduction m_nr;
	ComboBox* m_layers_combo = nullptr;
	ScalingFunctionCombo* m_scaling_combo = nullptr;

	LayerTable* m_layers = nullptr;

	CollapsableWidget* m_detail_layer_cw = nullptr;
	DoubleInput* m_bias = nullptr;

	CollapsableWidget* m_noise_red_cw = nullptr;
	DoubleInput* m_nr_threshold = nullptr;
	DoubleInput* m_nr_amount = nullptr;
	SpinBox* m_nr_iterations = nullptr;

	int m_current_layer = 1;

	QThread* m_thread = nullptr;
	std::unique_ptr<NoiseReductionPreview> m_nrp;
	const Image8* m_curent_source = nullptr;

	bool generate_image = true;

public:
	NoiseReductionDialog(Workspace* parent = nullptr);

private:
	void closeEvent(QCloseEvent* e)override {

		if (m_thread && !m_thread->isFinished())
			return e->ignore();

		ProcessDialog::closeEvent(e);
	}

	void updateParameter() {
		m_layers->updateParameter(currentLayer());
	}

	void setCurrentLayer(int layer) { 
		m_current_layer = layer; 
		m_detail_layer_cw->setChecked(m_nr.params()[layer - 1].include);
	}

	int currentLayer()const { return m_current_layer; }

	void addDetailLayer();

	void addNoiseReduction();

	void generatePreviewLayers();

	void onPreviewClose();

	void onAction();

	void connectZoomWindow()override;

	void onZoomWindowCreated()override;

	void onZoomWindowClosed()override;

	void onImageWindowUpdated()override { generatePreviewLayers(); }

	void resetDialog()override;

	void showPreview()override;

	void apply()override;

	void applyPreview()override;

};

