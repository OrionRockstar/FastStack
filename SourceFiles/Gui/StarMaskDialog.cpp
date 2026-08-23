#include "pch.h"
#include "FastStack.h"
#include "StarMaskDialog.h"
#include "ImageWindow.h"


StarMaskDialog::StarMaskDialog(Workspace* parent) : ProcessDialog("StarMask", QSize(500, 185), parent, false, true, false) {

    m_threshold_inp = new StarInputs::Threshold(m_sm.starDetector(), drawArea());
    m_threshold_inp->move(175, 15);

    m_roundness_inp = new StarInputs::Roundness(m_sm.starDetector(), drawArea());
    m_roundness_inp->move(175, 55);

    addGaussianBlurInputs();
    addPSFInputs();

    m_real_value_cb = new CheckBox("RPV", drawArea());
    m_real_value_cb->move(365, 142);
    m_real_value_cb->setToolTip("Real pixel value");
    connect(m_real_value_cb, &QCheckBox::clicked, this, [this](bool v) { m_sm.setRealValue(v); });

    auto onGenerate = [this]<typename T>(Image<T> img, QString name) {
        ImageWindow<T>* iw = new ImageWindow<T>(std::move(img), name, workspace());
        enableSiblings_Subwindows(true);
    };

    connect(this, &StarMaskDialog::image8, this, onGenerate);
    connect(this, &StarMaskDialog::image16, this, onGenerate);
    connect(this, &StarMaskDialog::imagef, this, onGenerate);

    this->show();
}


void StarMaskDialog::addGaussianBlurInputs() {

    m_gblur_sigma_input = new DoubleInput("Gaussian blur std-dev:   ", m_sm.gaussianBlurStdDev(), new DoubleValidator(0.1, 10.0, 2), drawArea(), 10);
    m_gblur_sigma_input->move(175, 95);
    m_gblur_sigma_input->setSliderWidth(200);

    auto func = [this]() { m_sm.setGaussianBlurStdDev(m_gblur_sigma_input->valuef()); };
    connect(m_gblur_sigma_input, &InputBase::actionTriggered, this, func);
    connect(m_gblur_sigma_input, &InputBase::editingFinished, this, func);
}

void StarMaskDialog::addPSFInputs() {

    m_psf_combo = new StarInputs::PSFCombo(m_sm.starDetector(), drawArea());
    m_psf_combo->move(135, 140);
    addLabel(m_psf_combo, new QLabel("PSF:"));

    m_beta_sb = new DoubleSpinBox(m_sm.starDetector().beta(), 0.0, 10.0, 1, drawArea());
    m_beta_sb->move(285, 140);
    addLabel(m_beta_sb, new QLabel("Beta:"));
    m_beta_sb->setSingleStep(0.1);

    auto activate = [this]() {
        if (m_psf_combo->currentPSF() == PSF::Type::moffat)
            m_beta_sb->setEnabled(true);
        else
            m_beta_sb->setDisabled(true);
    };

    connect(m_psf_combo, &QComboBox::activated, this, activate);
    activate();
    connect(m_beta_sb, &QDoubleSpinBox::valueChanged, this, [this](double val) { m_sm.starDetector().setBeta(val); });
}

void StarMaskDialog::resetDialog() {

    m_sm = StarMask();

    auto&  sd = m_sm.starDetector();

    m_threshold_inp->reset();
    m_roundness_inp->reset();

    m_gblur_sigma_input->reset();

    m_psf_combo->setCurrentIndex(int(sd.psf()));
    m_beta_sb->setValue(sd.beta());
    m_beta_sb->setEnabled(false);
    m_real_value_cb->setChecked(m_sm.realValue());
}

void StarMaskDialog::apply() {

    if (!workspace()->hasSubWindows())
        return;

    auto iwptr = imageRecast<>(workspace()->currentSubWindow()->widget());

    QString name = "StarMask";

    enableSiblings_Subwindows(false);

    int count = 0;
    for (auto sw : workspace()->subWindowList()) {
        auto ptr = imageRecast<>(sw->widget());
        if (ptr->name().contains(name))
            count++;
    }

    if (count != 0)
        name += QString::number(count);

    switch (iwptr->type()) {
    case ImageType::UBYTE: {
        QThread::create([this, iwptr, name]() {
            Image8 im = m_sm.generateStarMask(iwptr->source());
            emit image8(std::move(im), name);
            })->start();
        //Image8 sm = m_sm.generateStarMask(iwptr->source());
        //ImageWindow8* iw = new ImageWindow8(std::move(sm), name, workspace());
        break;
    }
    case ImageType::USHORT: {
        auto iw16 = imageRecast<uint16_t>(iwptr);
        QThread::create([this, iw16, name]() {
            Image16 im = m_sm.generateStarMask(iw16->source());
            emit image16(std::move(im), name);
            })->start();
        //Image16 sm = m_sm.generateStarMask(iw16->source());
        //ImageWindow16* iw = new ImageWindow16(std::move(sm), name, workspace());
        break;
    }
    case ImageType::FLOAT: {
        auto iw32 = imageRecast<float>(iwptr);
        QThread::create([this, iw32, name]() {
            Image32 im = m_sm.generateStarMask(iw32->source());
            emit imagef(std::move(im), name);
            })->start();
        //Image32 sm = m_sm.generateStarMask(iw32->source());
        //ImageWindow32* iw = new ImageWindow32(std::move(sm), name, workspace());
        break;
    }
    }

    //enableSiblings_Subwindows(true);
}