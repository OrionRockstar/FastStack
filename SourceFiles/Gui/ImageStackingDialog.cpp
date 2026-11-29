#include "pch.h"
#include "FastStack.h"
#include "ImageStackingDialog.h"
#include "ImageCalibration.h"
#include "FITS.h"
#include "TIFF.h"
#include "Homography.h"
#include "StarMatching.h"
#include "ImageStacking.h"
#include "ImageWindow.h"
#include "QtConcurrent/qtconcurrentrun.h"


FileLineEdit::FileLineEdit(QWidget* parent) : LineEdit(parent) {

	this->resize(390, 30);
	this->setReadOnly(true);
	this->setContextMenuPolicy(Qt::ContextMenuPolicy::CustomContextMenu);

	auto context = [this](const QPoint& p) {
		if (!this->text().isEmpty()) {
			QMenu* menu = new QMenu(this);
			menu->addAction("Delete", [this]() { this->clear(); });
			menu->exec(this->mapToGlobal(p));
		} };
	connect(this, &QLineEdit::customContextMenuRequested, this, context);
}


StackingDialogBase::StackingDialogBase(const QString& name, int height, Workspace* parent) : ProcessDialog(name, QSize(540,height), parent, false, false) {

	addFileSelection();
	addMasterFrameSelection();
	connect(this, &ImageStackingDialog::processFinished, this, &StackingDialogBase::onFinished, Qt::UniqueConnection);
}

void StackingDialogBase::onFinished(Status status) {

	if (!status)
		QMessageBox::about(this, "FastStack", status.message);

	else
		ImageWindow32* iw32 = new ImageWindow32(std::move(m_output), m_output_name, reinterpret_cast<Workspace*>(workspace()));

	if (m_output.exists())
		m_output = Image32();

	this->setEnabled(true);
}


void StackingDialogBase::addFileSelection() {

	m_file_list_view = new ListWidget(drawArea());
	m_file_list_view->move(10, 10);
	m_file_list_view->resize(390, 300);
	m_file_list_view->setDragEnabled(false);

	m_add_files_pb = new PushButton("Add Light Files", drawArea());
	m_add_files_pb->move(415, 10);
	m_add_files_pb->resize(bw, m_add_files_pb->height());

	auto remove_file_pb = new PushButton("Remove Item", drawArea());
	remove_file_pb->move(415, 50);
	remove_file_pb->resize(bw, remove_file_pb->height());

	auto clear_list_pb = new PushButton("Clear List", drawArea());
	clear_list_pb->move(415, 90);
	clear_list_pb->resize(bw, clear_list_pb->height());

	auto addlightfiles = [this]() {

		QStringList file_paths = QFileDialog::getOpenFileNames(this, tr("Open Light Files"), QStandardPaths::standardLocations(QStandardPaths::PicturesLocation)[0], m_typelist);

		for (auto file : file_paths)
			m_file_list_view->addItem(QFileInfo(file).fileName());

		for (int i = 0; i < file_paths.size(); ++i)
			m_imagefiles.data.push_back(file_paths[i].toStdString());
		};

	auto removefile = [this]() {

		if (m_file_list_view->count() == 0)
			return;

		int index = m_file_list_view->currentIndex().row();

		if (index == -1)
			index += m_imagefiles.data.size();

		m_file_list_view->takeItem(index);
		m_imagefiles.data.erase(m_imagefiles.data.begin() + index);
		};

	auto clearlist = [this]() {
		m_file_list_view->clear();
		m_imagefiles.data.clear();
		};

	connect(m_add_files_pb, &QPushButton::pressed, this, addlightfiles);
	connect(remove_file_pb, &QPushButton::pressed, this, removefile);
	connect(clear_list_pb, &QPushButton::pressed, this, clearlist);
}

void StackingDialogBase::addMasterFrameSelection() {

	m_dark_le = new FileLineEdit(drawArea());
	m_dark_le->move(10, 320);

	auto add_dark_pb = new PushButton("Master Dark", drawArea());
	add_dark_pb->move(415, 320);
	add_dark_pb->setFixedWidth(bw);

	auto dark = [this]() {
		QString file = QFileDialog::getOpenFileName(this, tr("Master Dark"), QString(), m_masterfile_typelist);
		if (!file.isEmpty()) {
			m_dark_le->setText(file);
			m_imagefiles.dark = m_dark_le->path();
		}

		};
	connect(add_dark_pb, &PushButton::released, this, dark);

	m_flat_le = new FileLineEdit(drawArea());
	m_flat_le->move(10, 360);

	auto add_flat_pb = new PushButton("Master Flat", drawArea());
	add_flat_pb->move(415, 360);
	add_flat_pb->setFixedWidth(bw);

	auto flat = [this]() {
		QString file = QFileDialog::getOpenFileName(this, tr("Master Flat"), QString(), m_masterfile_typelist);
		if (!file.isEmpty()) {
			m_flat_le->setText(file);
			m_imagefiles.flat = m_flat_le->path();
		}
		};
	connect(add_flat_pb, &PushButton::released, this, flat);
}

void StackingDialogBase::resetDialog() {

	m_imagefiles = ImageFiles();
	m_file_list_view->clear();

	m_dark_le->clear();
	m_flat_le->clear();
}



ImageStackingDialog::ImageStackingDialog(Workspace* parent): StackingDialogBase("ImageStacking", 480, parent) {

	m_stardetection_cw = new StarDetectionCollapsable(m_iip.starDetector(), drawArea());
	m_stardetection_cw->move(10, 400);
	m_stardetection_cw->setWidth(drawArea()->width() - 20);
	m_stardetection_cw->collapse();
	connectCollapsableWidget(m_stardetection_cw);

	m_stacking_cw = new StackingCollapsable(m_iip.imageStacker(), drawArea());
	m_stacking_cw->move(10, 440);
	m_stacking_cw->setWidth(drawArea()->width() - 20);
	m_stacking_cw->collapse();
	connectCollapsableWidget(m_stacking_cw);

	m_rejection_cb = new CheckBox("Generate\nRejection\nMaps", drawArea());
	m_rejection_cb->move(425, 140);
	m_rejection_cb->setStyle(new CenteredText(m_rejection_cb->style()));
	m_rejection_cb->setDisabled(true);
	connect(m_stacking_cw, &StackingCollapsable::rejectionEnabled, this, [this](bool v) { m_rejection_cb->setEnabled(v); });
	connect(m_rejection_cb, &QCheckBox::toggled, this, [this](bool v) { m_iip.imageStacker().createWeightMaps(v); });

	this->show();
}

void ImageStackingDialog::showTextDisplay() {

	if (m_text == nullptr) {
		m_text = new TextDisplay("Image Stacking Info", this);
		connect(m_text, &TextDisplay::onClose, this, [this]() { m_text = nullptr; });
		connect(m_iip.processSignals(), &ProcessSignals::text, m_text, &TextDisplay::displayText);
		connect(m_iip.processSignals(), &ProcessSignals::psfData, m_text, &TextDisplay::displayPSFData);
		connect(m_iip.processSignals(), &ProcessSignals::matrix, m_text, &TextDisplay::displayMatrix);
		connect(m_iip.imageStacker().processSignals(), &ProcessSignals::text, m_text, &TextDisplay::displayText);
		connect(m_iip.imageStacker().processSignals(), &ProcessSignals::progress, m_text, &TextDisplay::displayProgress);
	}
}

void ImageStackingDialog::resetDialog() {

	StackingDialogBase::resetDialog();

	m_iip.reset();
	m_stardetection_cw->reset();
	m_stacking_cw->reset();
	m_rejection_cb->setChecked(false);
}

void ImageStackingDialog::apply() {

	if (m_imagefiles.data.empty())
		return;

	this->setEnabled(false);

	showTextDisplay();

	QtConcurrent::run([this]() { emit processFinished(m_iip.integrateImages(m_imagefiles, m_output)); });
}



DrizzleIntegrationDialog::DrizzleIntegrationDialog(Workspace* parent) : StackingDialogBase("Drizzle Integration", 480, parent) {


	m_output_name = "DrizzledImage";
	//only take in alignment files
	m_typelist = QString::fromStdString(AlignmentFile::typelist);
	m_add_files_pb->setText("Add Files");

	m_dropsize_inp = new DoubleInput("Drop SIze:   ", m_dip.drizzle().dropSize(), new DoubleValidator(0.1, 1.0, 2), drawArea(), 100);
	m_dropsize_inp->setSliderWidth(150);
	m_dropsize_inp->move(270, 420);
	auto func = [this]() { m_dip.drizzle().setDropSize(m_dropsize_inp->valuef()); };
	connect(m_dropsize_inp, &InputBase::actionTriggered, this, func);
	connect(m_dropsize_inp, &InputBase::editingFinished, this, func);

	m_scale_factor_sb = new SpinBox(m_dip.drizzle().scaleFactor(), 1, 8, drawArea());
	m_scale_factor_sb->move(120, 420);
	m_scale_factor_sb->resize(50, m_scale_factor_sb->height());
	m_scale_factor_sb->addLabel(new QLabel("Scale Factor:   ", drawArea()));
	connect(m_scale_factor_sb, &QSpinBox::valueChanged, this, [this](int v) { m_dip.drizzle().setScaleFactor(v); });

	m_rejection_cb = new CheckBox("Include\nRejection\nMaps", drawArea());
	m_rejection_cb->move(425, 140);
	m_rejection_cb->setStyle(new CenteredText(m_rejection_cb->style()));
	m_rejection_cb->setChecked(true);
	connect(m_rejection_cb, &CheckBox::clicked, this, [this](bool v) { m_dip.includeRejectionMaps(v); });

	this->show();
}

void DrizzleIntegrationDialog::showTextDisplay() {

	if (m_text == nullptr) {
		m_text = new TextDisplay("Drizzle Info", this);
		connect(m_text, &TextDisplay::onClose, this, [this]() { m_text = nullptr; });
		connect(m_dip.processSignals(), &ProcessSignals::text, m_text, &TextDisplay::displayText);
		connect(m_dip.processSignals(), &ProcessSignals::progress, m_text, &TextDisplay::displayProgress);
	}
}

void DrizzleIntegrationDialog::resetDialog() {

	StackingDialogBase::resetDialog();

	m_dip = DrizzleIntegrationProcesss();
	m_rejection_cb->setChecked(true);
	m_dropsize_inp->reset();
	m_scale_factor_sb->setValue(m_dip.drizzle().scaleFactor());
}

void DrizzleIntegrationDialog::apply() {

	if (m_imagefiles.data.empty())
		return;

	this->setEnabled(false);

	showTextDisplay();

	QtConcurrent::run([this]() { emit processFinished(m_dip.drizzleImages(m_imagefiles, m_output)); });
}