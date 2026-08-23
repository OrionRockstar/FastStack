#include "pch.h"
#include "MaskedStretchDialog.h"

MaskedStretchDialog::MaskedStretchDialog(Workspace* parent) : ProcessDialog("MaskedStretch", QSize(525,220), parent, false) {

	m_tgt_bkgd_input = new DoubleInput("Target Background:   ", m_ms.targetBackground(), new DoubleValidator(0, 1, 6), drawArea(),200);
	m_tgt_bkgd_input->setSliderWidth(250);
	m_tgt_bkgd_input->move(155, 15);
	auto funca = [this]() { m_ms.setTargetbackGround(m_tgt_bkgd_input->valuef()); };
	connect(m_tgt_bkgd_input, &DoubleInput::actionTriggered, this, funca);
	connect(m_tgt_bkgd_input, &DoubleInput::editingFinished, this, funca);

	m_iter_sb = new SpinBox(m_ms.iterations(), 0, 1'000, drawArea());
	m_iter_sb->move(155, 55);
	m_iter_sb->resize(85,30);
	m_iter_sb->addLabel(new QLabel("Iterations:   ", drawArea()));
	m_iter_sb->setAlignment(Qt::AlignCenter);
	connect(m_iter_sb, &QSpinBox::valueChanged, this, [this](int v) { m_ms.setIterations(v); });

	m_color_mask_combo = new ComboBox(drawArea());
	m_color_mask_combo->move(155, 95);
	m_color_mask_combo->resize(160, m_color_mask_combo->height());
	addLabel(m_color_mask_combo, new QLabel("Color Mask:", drawArea()));
	m_color_mask_combo->addItem("HSI Intensity", QVariant::fromValue(MaskedStretch::ColorMask::HSI));
	m_color_mask_combo->addItem("HSV Value", QVariant::fromValue(MaskedStretch::ColorMask::HSV));
	m_color_mask_combo->addItem("CIELab Luminance", QVariant::fromValue(MaskedStretch::ColorMask::CIELab));
	connect(m_color_mask_combo, &ComboBox::currentIndexChanged, this, [this](int index) { m_ms.setColorMask(m_color_mask_combo->itemData(index).value<MaskedStretch::ColorMask>()); });

	m_low_clip_input = new DoubleInput("Low Clip:   ", m_ms.lowClipValue(), new DoubleValidator(0.0, 1.0, 6), drawArea(), 100);
	m_low_clip_input->move(155, 135);
	m_low_clip_input->setSliderWidth(250);
	auto funcb = [this]() { m_ms.setLowClipValue(m_low_clip_input->valuef()); };
	connect(m_low_clip_input, &DoubleInput::actionTriggered, this, funcb);
	connect(m_low_clip_input, &DoubleInput::editingFinished, this, funcb);

	m_high_clip_input = new DoubleInput("High Clip:   ", m_ms.highClipValue(), new DoubleValidator(0.0, 1.0, 6), drawArea(), 100);
	m_high_clip_input->move(155, 175);
	m_high_clip_input->setSliderWidth(250);
	auto funcc = [this]() { m_ms.setHighClipValue(m_high_clip_input->valuef()); };
	connect(m_high_clip_input, &DoubleInput::actionTriggered, this, funcc);
	connect(m_high_clip_input, &DoubleInput::editingFinished, this, funcc);

	this->show();
}

void MaskedStretchDialog::apply() {

	if (!workspace()->hasSubWindows())
		return;

	if (m_ms.lowClipValue() >= m_ms.highClipValue()) {
		QMessageBox::information(this, "FastStack", 
			"	Invalid Inputs!\n"
			"Low Clip must be less than High Clip!");
		return;
	}

	switch (currentImageType())
	case ImageType::UBYTE: {
		return currentImageWindow()->applyToSource(m_ms, &MaskedStretch::apply);

	case ImageType::USHORT:
		return currentImageWindow<uint16_t>()->applyToSource(m_ms, &MaskedStretch::apply);

	case ImageType::FLOAT:
		return currentImageWindow<float>()->applyToSource(m_ms, &MaskedStretch::apply);
	}
}