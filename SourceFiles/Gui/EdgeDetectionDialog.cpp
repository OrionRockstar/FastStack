#include "pch.h"
#include "EdgeDetectionDialog.h"

EdgeDetectionDialog::EdgeDetectionDialog(Workspace* parent) :ProcessDialog("Canny Edge Detection", QSize(250, 160), parent, false) {

	GroupBox* gb = new GroupBox("Operator", drawArea());
	gb->move(15, 10);
	gb->resize(220, 135);

	QVBoxLayout* layout = new QVBoxLayout;

	m_operator_bg = new QButtonGroup(this);

	using EDO = EdgeDetection::Operator;

	RadioButton* rb = new RadioButton("Sobel", this);
	rb->setChecked(true);
	m_operator_bg->addButton(rb, int(EDO::sobel));
	layout->addWidget(rb);

	rb = new RadioButton("Scharr", this);
	m_operator_bg->addButton(rb, int(EDO::scharr));
	layout->addWidget(rb);


	rb = new RadioButton("Roberts Cross", this);
	m_operator_bg->addButton(rb, int(EDO::roberts_cross));
	layout->addWidget(rb);


	rb = new RadioButton("Prewitt", this);
	m_operator_bg->addButton(rb, int(EDO::prewitt));
	layout->addWidget(rb);
	gb->setLayout(layout);

	connect(m_operator_bg, &QButtonGroup::idClicked, this, [this](int id) { m_ed.setOperator(EdgeDetection::Operator(id)); });

	show();
}

void EdgeDetectionDialog::apply() {
	using ED = EdgeDetection;

	if (workspace()->subWindowList().size() == 0)
		return;

	auto iwptr = imageRecast<>(workspace()->currentSubWindow()->widget());

	switch (iwptr->type()) {
	case ImageType::UBYTE: {
		Image32 img32 = m_ed.apply(iwptr->source());
		ImageWindow32* niw = new ImageWindow32(std::move(img32), m_ed.getOperator_qstring() + iwptr->name(), workspace());
		break;
	}
	case ImageType::USHORT: {
		auto iw16 = imageRecast<uint16_t>(iwptr);
		Image32 img32 = m_ed.apply(iw16->source());
		ImageWindow32* niw = new ImageWindow32(std::move(img32), m_ed.getOperator_qstring() + iw16->name(), workspace());
		break;
	}
	case ImageType::FLOAT: {
		auto iw32 = imageRecast<float>(iwptr);
		Image32 img32 = m_ed.apply(iw32->source());
		ImageWindow32* niw = new ImageWindow32(std::move(img32), m_ed.getOperator_qstring() + iw32->name(), workspace());
		break;
	}
	}
}