#include "pch.h"
#include "StarAlignment.h"
#include "StarMatching.h"
#include "Homography.h"
#include "ImageGeometry.h"
#include "FastStack.h"

bool StarAlignment::addImage(ImageWindow8* iw) {

	if (!iw)
		return false;

	for (auto p : m_params)
		if (p.image_window == iw)
			return false;

	m_params.push_back(iw);
	if (m_params.size() == 1)
		m_params[0].reference = true;

	return true;
}

void StarAlignment::removeImage(ImageWindow8* iw) {

	if (!iw)
		return;

	for (auto it = m_params.begin(); it != m_params.end(); ++it)
		if (it->image_window == iw) {
			if (it->reference)
				m_params.begin()->reference = true;
			m_params.erase(it);
			break;
		}
}

void StarAlignment::setAsReference(ImageWindow8* iw) {

	if (!iw)
		return;

	for (auto& p : m_params) {
		if (p.image_window == iw)
			p.reference = p.include = true;
		else
			p.reference = false;
		//p.reference = (p.image_window == iw) ? true : false;
	}
}

void StarAlignment::includeImage(ImageWindow8* iw, bool include) {

	if (!iw)
		return;

	for (auto& p : m_params)
		if (p.image_window == iw) {
			p.include = include;
			break;
		}
}

void StarAlignment::apply() {

	StarMatching sm;

	auto stardetection = [this](const Image8* img) {

		StarVector stars;

		switch (img->type()) {
		case ImageType::UBYTE:
			stars = m_sd.DAOFIND(*img);
			break;
		case ImageType::USHORT:
			stars = m_sd.DAOFIND(*reinterpret_cast<const Image16*>(img));
			break;
		case ImageType::FLOAT:
			stars = m_sd.DAOFIND(*reinterpret_cast<const Image32*>(img));
			break;
		default:
			 m_sd.DAOFIND(*img);
			 break;
		}

		if (stars.size() > m_maxstars)
			stars.resize(m_maxstars);

		return stars;
	};

	StarVector ref_sv;
	const Image8* ref_img = nullptr;

	for (auto p : m_params) {
		if (p.reference) {
			auto img = &p.image_window->source();
			ref_sv = stardetection(img);
			ref_img = img;
		}
	}

	if (ref_img == nullptr)
		return;

	if (ref_sv.size() < 6)
		return;

	for (auto p : m_params) {
		auto img = &p.image_window->source();
		if (img != ref_img) {
			if (p.include) {

				StarVector tgt_sv = stardetection(img);
				StarPairVector spv = sm.matchStars(ref_sv, tgt_sv);
				HomographyMatrix h = Homography::computeHomography(spv);

				if (tgt_sv.size() < 6)
					continue; //insufficient target stars
				if (spv.size() < 6)
					continue; //insufficients stars matched

				//what to say if you couldn't aligned images
				if (isnan(h(0, 0)))
					continue; //use to pass over bad frame

				m_ht.setHomography(h);

				switch (img->type()) {

				case ImageType::UBYTE: {
					auto iw8 = p.image_window;
					if (m_overwrite)
						iw8->applyToSource_Geometry(m_ht, &HomographyTransformation::apply);
					else {
						Image8 copy(iw8->source());
						m_ht.apply(copy);
						ImageWindow8* iw = new ImageWindow8(std::move(copy), iw8->name() + "_aligned", iw8->workspace());
					}
					break;
				}
				case ImageType::USHORT: {
					auto iw16 = reinterpret_cast<ImageWindow16*>(p.image_window);
					if (m_overwrite)
						iw16->applyToSource_Geometry(m_ht, &HomographyTransformation::apply);
					else {
						Image16 copy(iw16->source());
						m_ht.apply(copy);
						ImageWindow16* iw = new ImageWindow16(std::move(copy), iw16->name() + "_aligned", iw16->workspace());
					}
					break;
				}
				case ImageType::FLOAT: {
					auto iw32 = reinterpret_cast<ImageWindow32*>(p.image_window);
					if (m_overwrite)
						iw32->applyToSource_Geometry(m_ht, &HomographyTransformation::apply);
					else {
						Image32 copy(iw32->source());
						m_ht.apply(copy);
						ImageWindow32* iw = new ImageWindow32(std::move(copy), iw32->name() + "_aligned", iw32->workspace());
					}
					break;
				}
				}

			}
		}
	}
}





ImageSelectionDialog::ImageSelectionDialog(QMdiArea& workspace, QWidget* parent) : QDialog(parent) {

	this->setAttribute(Qt::WA_DeleteOnClose);
	this->setWindowTitle("Image Selection");
	this->resize(210, 305);
	this->setModal(true);

	m_img_list = new QListWidget(this);
	m_img_list->resize(180, 250);
	m_img_list->move(15, 15);

	for (auto sw : workspace.subWindowList()) {
		auto iw = reinterpret_cast<ImageWindow8*>(sw->widget());
		auto item = new QListWidgetItem(iw->name());
		item->setCheckState(Qt::Checked);
		item->setData(Qt::UserRole, QVariant::fromValue(iw));
		m_img_list->addItem(item);
	}

	PushButton* ok = new PushButton("OK", this);
	ok->move(60, 270);
	auto on_ok = [this]() {
		
		for (int row = 0; row < m_img_list->count(); ++row)
			if (m_img_list->item(row)->checkState() == Qt::Checked)
				emit imageWindowSelected(m_img_list->item(row)->data(Qt::UserRole).value<ImageWindow8*>());

		this->close();
	};
	connect(ok, &PushButton::released, this, on_ok);

	this->show();
}





ImageTable::ImageTable(StarAlignment& sa, QWidget* parent) : m_sa(&sa), QTableWidget(0,3, parent) {

	QPalette pal(this->palette());
	pal.setBrush(QPalette::AlternateBase, QColor(69, 0, 128, 39));
	pal.setBrush(QPalette::Highlight, QColor(255, 0, 255, 69));
	this->setPalette(pal);

	this->setSelectionMode(QAbstractItemView::NoSelection);
	//this->setSelectionMode(QAbstractItemView::SingleSelection);
	//this->setSelectionBehavior(QAbstractItemView::SelectRows);
	this->setEditTriggers(QAbstractItemView::NoEditTriggers);
	this->setShowGrid(false);
	this->setStyleSheet("QTableView::item { border-right: 1px solid rgba(0,0,0,69); }");
	this->setFocusPolicy(Qt::NoFocus);
	this->horizontalHeader()->setHighlightSections(false);
	this->horizontalHeader()->hide();
	this->verticalHeader()->hide();

	for (int c = 0; c < this->columnCount() - 1; ++c)
		this->setColumnWidth(c, 50);

	this->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
	this->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
	this->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
	//this->horizontalHeader()->setStretchLastSection(true);
	this->verticalHeader()->setDefaultSectionSize(24);
	this->setAlternatingRowColors(true);

	connect(this, &QTableWidget::cellDoubleClicked, this, [this](int r, int) { 

		for (int row = 0; row < rowCount(); ++row) {
			checkBox(row)->setEnabled(true);
			dynamic_cast<QLabel*>(cellWidget(row, 1))->setText((r == row) ? "Ref" : "");
		}
		//include image if set as ref
		m_sa->setAsReference(dynamic_cast<Label*>(cellWidget(r,2))->image_window); 
		m_sa->includeImage(dynamic_cast<Label*>(cellWidget(r, 2))->image_window, true);
		checkBox(r)->setChecked(true);
		checkBox(r)->setDisabled(true);
		});
}

CheckCrossBox* ImageTable::checkBox(int row)const {
	return dynamic_cast<CheckCrossBox*>(cellWidget(row, 0)->layout()->itemAt(0)->widget());
}

ImageWindow8* ImageTable::imageAt(int row)const {
	return dynamic_cast<Label*>(cellWidget(row, 2))->image_window;
}

void ImageTable::addImage(ImageWindow8* iw) {

	if (!iw)
		return;

	int row = math::max(rowCount(), 0);
	this->setRowCount(rowCount() + 1);
	auto cb = new CheckCrossBox(this);
	cb->setChecked(true);

	this->setCellWidget(row, 0, new QWidget(this));
	this->setCellWidget(row, 1, new QLabel((row == 0) ? "Ref" : "", this));
	this->setCellWidget(row, 2, new Label(iw, this));
	
	auto layout = new QHBoxLayout();
	layout->addWidget(cb, 0, Qt::AlignCenter);
	layout->setContentsMargins(0, 0, 0, 0);
	cellWidget(row, 0)->setLayout(layout);
	if (row == 0)
		checkBox(0)->setDisabled(true);

	dynamic_cast<QLabel*>(cellWidget(row, 1))->setAlignment(Qt::AlignCenter);
	dynamic_cast<QLabel*>(cellWidget(row, 2))->setMargin(5);

	connect(cb, &QCheckBox::clicked, this, [this, iw](bool v) { m_sa->includeImage(iw, v); });
}

void ImageTable::removeImage(ImageWindow8* iw) {

	if (!iw)
		return;

	for (int row = 0; row < rowCount(); ++row) {
		if (iw == imageAt(row)) {
			rowRemoval(row);
			break;
		}
	}
}

bool ImageTable::event(QEvent* e) {

	if (e->type() == QEvent::ContextMenu) {
		QPoint p = reinterpret_cast<QContextMenuEvent*>(e)->pos();
		int row = rowAt(p.y());
		if (row != -1) {
			QMenu* m = new QMenu("", this);
			m->addAction("Remove Image", [this, row]() { 
				emit imageRemoved(dynamic_cast<Label*>(cellWidget(row,2))->image_window);  
				rowRemoval(row);
				});
			m->exec(mapToGlobal(p));
		}
	}

	return QTableWidget::event(e);
}

void ImageTable::rowRemoval(int row) {

	if (dynamic_cast<QLabel*>(cellWidget(row, 1))->text() == "Ref") {
		this->removeRow(row);
		if (cellWidget(0, 0)) {
			checkBox(0)->setChecked(true);
			dynamic_cast<QLabel*>(cellWidget(0, 1))->setText("Ref");
		}
	}
	else
		this->removeRow(row);
}




StarAlignmentDialog::StarAlignmentDialog(Workspace* parent) : ProcessDialog("StarAlignment", QSize(560, 385), parent, false, false) {


	m_img_table = new ImageTable(m_sa, drawArea());
	m_img_table->resize(415, m_img_table->sizeHint().height());
	m_img_table->move(10, 10);

	m_add_img_pb = new PushButton("Add Images", drawArea());
	m_add_img_pb->move(435, 15);
	//using fixed lengths affects widget when scaling
	//m_add_img_pb->setFixedWidth(m_button_width);
	m_add_img_pb->resize(m_button_width, m_add_img_pb->height());

	connect(m_add_img_pb, &QPushButton::released, this, &StarAlignmentDialog::addImages);
	connect(m_img_table, &ImageTable::imageRemoved, this, std::bind(&StarAlignment::removeImage, &m_sa, std::placeholders::_1));

	PushButton* clear = new PushButton("Clear List", drawArea());
	clear->move(435, 55);
	clear->setFixedWidth(m_button_width);
	connect(clear, &QPushButton::released, this, [this]() {	m_img_table->setRowCount(0); m_sa.clear(); });

	PushButton* include = new PushButton("Include All", drawArea());
	include->move(435, 95);
	include->setFixedWidth(m_button_width);
	auto inc = [this]() {
		for (int row = 0; row < m_img_table->rowCount(); ++row) {
			m_img_table->checkBox(row)->setChecked(true);
			m_sa.includeImage(m_img_table->imageAt(row), true);
		}
	};
	connect(include, &QPushButton::released, this, inc);


	m_overite_cb = new CheckBox("Overwite\n Images", drawArea());
	m_overite_cb->move(450, 135);
	connect(m_overite_cb, &QCheckBox::clicked, this, std::bind(&StarAlignment::overwriteImages, &m_sa, std::placeholders::_1));

	addInputs();

	this->show();
}

void StarAlignmentDialog::addInputs() {

	m_stardetection_cw = new StarDetectionCollapsable(m_sa.starDetector(), drawArea());
	m_stardetection_cw->move(10, 215);
	m_stardetection_cw->setWidth(drawArea()->width() - 20);
	connectCollapsableWidget(m_stardetection_cw);
	m_stardetection_cw->collapse();


	//m_interpolation_cw = new InterpolationCollapsable(m_sa.interpolator(), drawArea());
	//m_interpolation_cw->move(10, 255);
	//m_interpolation_cw->setWidth(drawArea()->width() - 20);
	//connectCollapsableWidget(m_interpolation_cw);
	//m_interpolation_cw->collapse();
	/*m_stardetection_cw->setWidth(drawArea()->width() - 20);

	m_stardetection_cw->setSectionHeight(130);
	connectCollapsableWidget(m_stardetection_cw);
	m_stardetection_cw->collapse();

	m_threshold_inp = new StarInputs::Threshold(*m_sa.starDetector(), m_stardetection_cw->drawArea());
	m_threshold_inp->move(170, 10);

	m_roundness_inp = new StarInputs::Roundness(*m_sa.starDetector(), m_stardetection_cw->drawArea());
	m_roundness_inp->move(170, 50);

	m_psf_combo = new StarInputs::PSFCombo(*m_sa.starDetector(), m_stardetection_cw->drawArea());
	m_psf_combo->move(120, 90);
	addLabel(m_psf_combo, new QLabel("PSF:"));*/
}

void StarAlignmentDialog::addImages() {

	ImageSelectionDialog* isd = new ImageSelectionDialog(*workspace(), this);

	auto additem = [this](ImageWindow8* iw) {
		if (m_sa.addImage(iw)) {
			m_img_table->addImage(iw);
			connect(iw, &ImageWindowBase::windowClosed, this, [this, iw]() { m_img_table->removeImage(iw); });
		}
		};
	connect(isd, &ImageSelectionDialog::imageWindowSelected, this, additem);
}

void StarAlignmentDialog::resetDialog() {

	m_sa = StarAlignment();
	m_stardetection_cw->reset();
	//m_threshold_inp->reset();
	//m_roundness_inp->reset();
	//m_psf_combo->setCurrentIndex(0);
	m_overite_cb->setChecked(false);
	m_img_table->clear();

}

void StarAlignmentDialog::apply() {

	if (!workspace()->hasSubWindows())
		return;

	if (m_img_table->rowCount() == -1)
		return; 
	//error only ref included
	// unable to align frames-give names
	//add warning when ref image is not included
	// first included image is used
	m_sa.apply();
}