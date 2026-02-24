#include "pch.h"
#include "SharpenDialog.h"

SharpenDialog::SharpenDialog(Workspace* parent) : ProcessDialog("Image Sharpening",{470,130}, parent) {


	m_radius_inp = new DoubleInput("Radius:   ", m_sharpen.sigma(), new DoubleValidator(0.0, 20.0, 3), drawArea(), 8);
	m_radius_inp->move(100, 10);
	m_radius_inp->setSliderWidth(250);
	connect(m_radius_inp, &DoubleInput::actionTriggered, this, [this]() { m_sharpen.setSigma(m_radius_inp->valuef()); startTimer(); });
	connect(m_radius_inp, &DoubleInput::editingFinished, this, [this]() { m_sharpen.setSigma(m_radius_inp->valuef()); applytoPreview(); });


	m_threhsold_inp = new DoubleInput("Threshold:   ", m_sharpen.threshold(), new DoubleValidator(0.0, 1.0, 3), drawArea(), 250);
	m_threhsold_inp->move(100, 50);
	m_threhsold_inp->setSliderWidth(250);
	connect(m_threhsold_inp, &DoubleInput::actionTriggered, this, [this]() { m_sharpen.setThreshold(m_threhsold_inp->valuef()); startTimer(); });
	connect(m_threhsold_inp, &DoubleInput::editingFinished, this, [this]() { m_sharpen.setThreshold(m_threhsold_inp->valuef()); applytoPreview(); });


	m_amount_inp = new DoubleInput("Amount:   ", m_sharpen.amount(), new DoubleValidator(0.0, 1.0, 3), drawArea(), 250);
	m_amount_inp->move(100, 90);
	m_amount_inp->setSliderWidth(250);
	connect(m_amount_inp, &DoubleInput::actionTriggered, this, [this]() { m_sharpen.setAmount(m_amount_inp->valuef()); startTimer(); });
	connect(m_amount_inp, &DoubleInput::editingFinished, this, [this]() { m_sharpen.setAmount(m_amount_inp->valuef()); applytoPreview(); });

	this->show();
}

void SharpenDialog::resetDialog() {

	m_radius_inp->reset();
	m_threhsold_inp->reset();
	m_amount_inp->reset();
}

void SharpenDialog::apply() {

	if (!workspace()->hasSubWindows())
		return;

	switch (currentImageType()) {
	case ImageType::UBYTE:
		return currentImageWindow()->applyToSource(m_sharpen, &Sharpen::apply);

	case ImageType::USHORT:
		return currentImageWindow<uint16_t>()->applyToSource(m_sharpen, &Sharpen::apply);

	case ImageType::FLOAT:
		return currentImageWindow<float>()->applyToSource(m_sharpen, &Sharpen::apply);
	}
}

void SharpenDialog::applyPreview() {

	if (!isPreviewValid())
		return;

	Sharpen sharpen = m_sharpen;
	//scale factor does not chaange until preview size changes which happens in update preview
	sharpen.setSigma(m_sharpen.sigma() * preview()->computeScaleFactor());

	switch (preview()->type()) {
	case ImageType::UBYTE:
		return preview()->updatePreview(sharpen, &Sharpen::apply);

	case ImageType::USHORT:
		return preview<uint16_t>()->updatePreview(sharpen, &Sharpen::apply);

	case ImageType::FLOAT:
		return preview<float>()->updatePreview(sharpen, &Sharpen::apply);
	}
}
