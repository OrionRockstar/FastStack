#pragma once
#include "ProcessDialog.h"
#include "Wavelet.h"
#include "SpecializedWidgets.h"

template<typename T>
class NoiseReductionPreviewWindow : public PreviewWindow<T> {
	Image32 m_result;

public:
	NoiseReductionPreviewWindow(ImageWindow<T>* iw) : PreviewWindow<T>(iw, false) {}

	void updatePreview(const NoiseReductionPreview& nrp) {

		this->resizeSource();

		nrp.generateImage(m_result);

		float _s = 1 / this->scaleFactor();
		if (_s > 1.0f) {
			int f = _s;
			int f2 = f * f;

			for (int ch = 0; ch < this->channels(); ++ch) {
				for (int y = 0; y < this->rows(); ++y) {
					float y_s = y * _s + this->m_zwtl.y();

					for (int x = 0; x < this->cols(); ++x) {
						float x_s = x * _s + this->m_zwtl.x();

						double pix = 0;

						for (int j = 0; j < f; ++j)
							for (int i = 0; i < f; ++i)
								pix += m_result(x_s + i, y_s + j, ch);

						this->source()(x, y, ch) = Pixel<T>::toType(pix / f2);
					}
				}
			}
		}

		else {
			for (int ch = 0; ch < this->channels(); ++ch) {
				for (int y = 0; y < this->rows(); ++y) {
					int y_s = y * _s + this->m_zwtl.y();
					for (int x = 0; x < this->cols(); ++x) {
						int x_s = x * _s + this->m_zwtl.x();
						this->source()(x, y, ch) = Pixel<T>::toType(m_result(x_s, y_s, ch));
					}
				}
			}
		}

		this->displayImage();
	}
};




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
	//bool m_starlet = true;

	NoiseReduction m_nr;
	ComboBox* m_layers_combo = nullptr;
	ScalingFunctionCombo* m_scaling_combo = nullptr;

	LayerTable* m_layers = nullptr;

	//CheckBox*
	CollapsableWidget* m_detail_layer_cw = nullptr;
	DoubleInput* m_bias = nullptr;

	CollapsableWidget* m_noise_red_cw = nullptr;
	DoubleInput* m_nr_threshold = nullptr;
	DoubleInput* m_nr_amount = nullptr;
	SpinBox* m_nr_iterations = nullptr;

	int m_current_layer = 1;

	std::unique_ptr<NoiseReductionPreview> m_nrp;
	const Image8* m_curent_source = nullptr;

public:
	NoiseReductionDialog(Workspace* parent = nullptr);

private:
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

	void generateLayers(const Image8* img);

	void onPreviewClose() { m_nrp.reset(); m_curent_source = nullptr; }

	void showPreview()override;

	void apply();

	void applyPreview();
};

