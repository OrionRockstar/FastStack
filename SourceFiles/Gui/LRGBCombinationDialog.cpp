#include "pch.h"
#include "LRGBCombinationDialog.h"
#include "FastStack.h"


using LRGBCD = LRGBCombinationDialog;

LRGBCD::LRGBCombinationDialog(Workspace* workspace) : ProcessDialog("LRGBCombination", { 400,400 }, workspace, false, false) {

    addImageSelection();
    addImageWeights();

    this->show();
}

void LRGBCD::onImageWindowCreated() {

    auto iw = imageRecast<>(workspace()->subWindowList().last()->widget());

    if (iw->channels() == 1) {
        m_lum_combo->addImage(iw);
        m_red_combo->addImage(iw);
        m_green_combo->addImage(iw);
        m_blue_combo->addImage(iw);
    }
}

void LRGBCD::onImageWindowClosed() {

    auto img = &imageRecast<>(workspace()->currentSubWindow()->widget())->source();

    int index = m_lum_combo->findImage(img);
    if (index == m_lum_combo->currentIndex()) {
        m_lrgbc.setLum(nullptr);
        m_lum_combo->setCurrentIndex(0);
    }
    m_lum_combo->removeItem(index);

    index = m_red_combo->findImage(img);
    if (index == m_red_combo->currentIndex()) {
        m_lrgbc.channelCombination().setRed(nullptr);
        m_red_combo->setCurrentIndex(0);
    }
    m_red_combo->removeItem(index);


    index = m_green_combo->findImage(img);
    if (index == m_green_combo->currentIndex()) {
        m_lrgbc.channelCombination().setGreen(nullptr);
        m_green_combo->setCurrentIndex(0);
    }
    m_green_combo->removeItem(index);


    index = m_blue_combo->findImage(img);
    if (index == m_blue_combo->currentIndex()) {
        m_lrgbc.channelCombination().setBlue(nullptr);
        m_blue_combo->setCurrentIndex(0);
    }
    m_blue_combo->removeItem(index);
}

void LRGBCD::addImageSelection() {

    m_image_selection_gb = new GroupBox(drawArea());
    m_image_selection_gb->move(10, m_image_selection_gb->y());
    m_image_selection_layout = new QGridLayout();
    m_image_selection_layout->setHorizontalSpacing(42);
    m_image_selection_layout->setVerticalSpacing(10);
    addLumInputs();
    addRedInputs();
    addGreenInputs();
    addBlueInputs();

    for (auto sw : workspace()->subWindowList()) {
        auto iw = imageRecast<>(sw->widget());
        if (iw->channels() == 1) {
            m_lum_combo->addImage(iw);
            m_red_combo->addImage(iw);
            m_green_combo->addImage(iw);
            m_blue_combo->addImage(iw);
        }
    }

    m_image_selection_gb->setLayout(m_image_selection_layout);
    m_image_selection_gb->layout()->setContentsMargins(10, 15, 5, 10);
}

void LRGBCD::addLumInputs() {

    m_lum_cb = new CheckBox("Lum", this);
    m_lum_cb->setChecked(true);
    m_image_selection_layout->addWidget(m_lum_cb, 0, 0);
    connect(m_lum_cb, &QCheckBox::clicked, this, [this](bool v) { m_lrgbc.enableLum(v); });

    m_lum_combo = new ImageComboBox(this);
    m_lum_combo->setFixedWidth(250);
    m_image_selection_layout->addWidget(m_lum_combo, 0, 1);

    connect(m_lum_combo, &QComboBox::activated, this, [this]() { m_lrgbc.setLum(m_lum_combo->currentImage()); });
}

void LRGBCD::addRedInputs() {

    m_red_cb = new CheckBox("Red", this);
    m_red_cb->setChecked(true);
    m_image_selection_layout->addWidget(m_red_cb, 1, 0);
    connect(m_red_cb, &QCheckBox::clicked, this, [this](bool v) { m_lrgbc.channelCombination().enableRed(v); });

    m_red_combo = new ImageComboBox(this);
    m_red_combo->setFixedWidth(250);
    m_image_selection_layout->addWidget(m_red_combo, 1, 1);

    connect(m_red_combo, &QComboBox::activated, this, [this]() { m_lrgbc.channelCombination().setRed(m_red_combo->currentImage()); });
}

void LRGBCD::addGreenInputs() {

    m_green_cb = new CheckBox("Green", this);

    m_green_cb->setChecked(true);
    m_image_selection_layout->addWidget(m_green_cb, 2, 0);
    connect(m_green_cb, &QCheckBox::clicked, this, [this](bool v) { m_lrgbc.channelCombination().enableGreen(v); });

    m_green_combo = new ImageComboBox(this);
    m_green_combo->setFixedWidth(250);
    m_image_selection_layout->addWidget(m_green_combo, 2, 1);

    connect(m_green_combo, &QComboBox::activated, this, [this]() { m_lrgbc.channelCombination().setGreen(m_green_combo->currentImage()); });
}

void LRGBCD::addBlueInputs() {

    m_blue_cb = new CheckBox("Blue", this);
    m_blue_cb->setChecked(true);
    m_image_selection_layout->addWidget(m_blue_cb, 3, 0);
    connect(m_blue_cb, &QCheckBox::clicked, this, [this](bool v) { m_lrgbc.channelCombination().enableBlue(v); });

    m_blue_combo = new ImageComboBox(this);
    m_blue_combo->setFixedWidth(250);
    m_image_selection_layout->addWidget(m_blue_combo, 3, 1);

    connect(m_blue_combo, &QComboBox::activated, this, [this]() { m_lrgbc.channelCombination().setBlue(m_blue_combo->currentImage()); });
}

void LRGBCD::addImageWeights() {

    m_image_weight_cw = new CollapsableWidget("Image Weights", false, drawArea());
    m_image_weight_cw->setWidth(drawArea()->width() - 20);
    m_image_weight_cw->setSectionHeight(170);
    m_image_weight_cw->move(10, 190);
    connectCollapsableWidget(m_image_weight_cw);

    auto da = m_image_weight_cw->drawArea();
    auto val = new DoubleValidator(0.0, 1.0, 2);
    m_lumw_inp = new DoubleInput("L:   ", 1.0, val, da, 100);
    m_lumw_inp->move(60, 10);
    m_lumw_inp->setSliderWidth(200);
    auto lum = [this]() { m_lrgbc.setLumWeight(m_lumw_inp->value()); };
    connect(m_lumw_inp, &InputBase::actionTriggered, this, lum);
    connect(m_lumw_inp, &InputBase::editingFinished, this, lum);

    m_redw_inp = new DoubleInput("R:   ", 1.0, val, da, 100);
    m_redw_inp->move(60, 50);
    m_redw_inp->setSliderWidth(200);
    auto red = [this]() { m_lrgbc.setRedWeight(m_redw_inp->value()); };
    connect(m_redw_inp, &InputBase::actionTriggered, this, red);
    connect(m_redw_inp, &InputBase::editingFinished, this, red);

    m_greenw_inp = new DoubleInput("G:   ", 1.0, val, da, 100);
    m_greenw_inp->move(60, 90);
    m_greenw_inp->setSliderWidth(200);
    auto green = [this]() { m_lrgbc.setGreenWeight(m_greenw_inp->value()); };
    connect(m_greenw_inp, &InputBase::actionTriggered, this, green);
    connect(m_greenw_inp, &InputBase::editingFinished, this, green);

    m_bluew_inp = new DoubleInput("B:   ", 1.0, val, da, 100);
    m_bluew_inp->move(60, 130);
    m_bluew_inp->setSliderWidth(200);
    auto blue = [this]() { m_lrgbc.setBlueWeight(m_bluew_inp->value()); };
    connect(m_bluew_inp, &InputBase::actionTriggered, this, blue);
    connect(m_bluew_inp, &InputBase::editingFinished, this, blue);

    m_image_weight_cw->collapse();
}

void LRGBCD::addChrominaceNRInputs() {

}

void LRGBCD::resetDialog() {

    m_lrgbc = LRGBCombination();

    auto cc = m_lrgbc.channelCombination();

    m_lum_cb->setChecked(true);
    m_lum_combo->setCurrentIndex(0);

    m_red_cb->setChecked(cc.isRedEnabled());
    m_red_combo->setCurrentIndex(0);

    m_green_cb->setChecked(cc.isGreenEnabled());
    m_green_combo->setCurrentIndex(0);

    m_blue_cb->setChecked(cc.isBlueEnabled());
    m_blue_combo->setCurrentIndex(0);

    m_lumw_inp->reset();
    m_redw_inp->reset();
    m_greenw_inp->reset();
    m_bluew_inp->reset();
}

void LRGBCD::apply() {

    Status status = m_lrgbc.isImagesSameSize();

    if (status) {
        Image32 lrgb = m_lrgbc.generateLRGBImage();
        ImageWindow32* iw = new ImageWindow32(std::move(lrgb), "LRGB Image", workspace());
    }

    else
        QMessageBox::information(this, "", status.m_message);
}