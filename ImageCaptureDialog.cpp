#include "pch.h"
#include "ImageCaptureDialog.h"


RawImageLabel::RawImageLabel(const QImage& img, QWidget* parent) : m_image(&img), QLabel(parent) {

    this->setAttribute(Qt::WA_Hover);
    this->setCrossCursor();
    this->show();
}

void RawImageLabel::mousePressEvent(QMouseEvent* e) {

    if (e->buttons() == Qt::LeftButton)
        this->setCursor(m_pan_cursor);

    QLabel::mousePressEvent(e);
}

void RawImageLabel::mouseReleaseEvent(QMouseEvent* e) {

    if (e->button() == Qt::LeftButton)
        this->setCrossCursor();

    QLabel::mouseReleaseEvent(e);
}

void RawImageLabel::paintEvent(QPaintEvent* e) {

    QPainter p(this);

    if (m_image != nullptr)
        p.drawImage(QPoint(0, 0), *m_image);
}




RawImageDisplay::RawImageDisplay(QWidget* parent) : QWidget(parent) {

    m_label = new RawImageLabel(m_display, this);
    m_label->resize(m_display_size);
    m_label->move(15, 15);

    this->show();
}

//only needed when zooming and resizing
void RawImageDisplay::resizeImageLabel() {

    //int dr = 0;// (m_sa->isHorizontalScrollBarOn()) ? m_sbX->thickness() : 0;
    //int dc = 0;// (m_sa->isVerticalScrollBarOn()) ? m_sbY->thickness() : 0;

    //int x = math::max<int>(0, (width()  - int(cols() + dc)) / 2);
    //int y = math::max<int>(0, (height() - int(rows() + dr)) / 2);

    //QRect label_rect = QRect(x, y, cols(), rows());

    //if (label_rect != m_label->geometry())
        //m_label->setGeometry(label_rect);

    //if (rows() != m_display.height() || cols() != m_display.height())
        //m_display = QImage(cols(), rows(), m_display.format());
}

void RawImageDisplay::displayImage() {

    if (m_source.empty())
        return;

    //if (m_factor > 1)
        //upsampleToWindow(factor());
    //else
        //binToWindow(1 / factor());

    this->resample();
    m_label->update();
    //m_image_label->draw();
}

void RawImageDisplay::zoom(int x, int y) {

    float x_old = x / m_old_zoom;
    float x_new = x / m_zoom;
    float y_old = y / m_old_zoom;
    float y_new = y / m_zoom;

    m_offset += {x_old - x_new, y_old - y_new};

    m_old_zoom = m_zoom;
    clipOffsetX();
    clipOffsetY();

    //m_old_factor = factor();

    //showScrollBars();
    //resizeImageLabel();
    displayImage();
}

void RawImageDisplay::pan(int x, int y) {

    if (m_zoom != m_min_zoom) {
    //if (m_sbX->isVisible() || m_sbY->isVisible()) {
        m_offset -= (QPointF(x - m_mousePos.x(), y - m_mousePos.y()) / m_zoom);
        m_mousePos = { x,y };

        clipOffsetX();
        clipOffsetY();

        //m_sbX->setValue(m_offset.x() * factor());
        //m_sbY->setValue(m_offset.y() * factor());

        displayImage();
    }
}

void RawImageDisplay::resample() {

    if (m_source.empty())
        return;

    //need to move out
    //only compute when source or display size changes 
    double ry = double(m_source.height()) / m_display_size.height();
    double rx = double(m_source.width()) / m_display_size.width();
    double zoom = math::min(1 / rx, 1 / ry);
    if (int(m_source.width() * zoom) != m_dcols || int(m_source.height() * zoom) != m_drows || m_source.channels() != m_dchannels) {
        m_min_zoom = m_old_zoom = m_zoom = zoom;// math::min(1 / rx, 1 / ry);
        m_dcols = m_source.width() * m_zoom;
        m_drows = m_source.height() * m_zoom;
        m_dchannels = m_source.channels();
    }

    //only set when image size changes
    //m_zoom = math::min(1/rx, 1/ry);

    //m_dcols = m_source.width() * m_zoom;
    //m_drows = m_source.height() * m_zoom;
    //
    if (rows() != m_display.height() || cols() != m_display.width() || channels() != displayChannels())
        m_display = QImage(cols(), rows(), getFormat(channels()));

    bool is8bit = (m_source.bitdepth() == RawImage::Bitdepth::_8bit);

    for (uint32_t ch = 0; ch < m_source.channels(); ++ch) {
        for (int y = 0; y < m_display.height(); ++y) {
            int y_s = y / m_zoom + m_offset.y() + 0.5;

            for (int x = 0; x < m_display.width(); ++x) {
                int x_s = x / m_zoom + m_offset.x() + 0.5;

                uint16_t pix = m_source.pixelAt(x_s, y_s, ch);

                if (m_enable_stf)
                    pix = m_stats.stf_lut[pix];

                m_display.scanLine(y)[channels() * x + ch] = (is8bit) ? pix : Pixel<uint8_t>::toType(pix);
            }
        }
    }
}

void RawImageDisplay::mousePressEvent(QMouseEvent* e) {

    if (e->buttons() == Qt::LeftButton)
        m_mousePos = m_label->mapFrom(this, e->pos());

    e->accept();
}

void RawImageDisplay::mouseMoveEvent(QMouseEvent* e) {

    if (e->buttons() == Qt::LeftButton) {
        QPoint p = m_label->mapFrom(this, e->pos());
        pan(p.x(), p.y());
    }

    e->accept();
}

void RawImageDisplay::wheelEvent(QWheelEvent* e) {

    int dy = e->angleDelta().y() / 120;

    if (dy == 1)
        m_zoom *= 1.25;
    else if (dy == -1)
        m_zoom *= 0.75;

    m_zoom = math::min(m_zoom, 1'000.0);
    m_zoom = math::max(m_zoom, m_min_zoom);

    auto p = m_label->mapFrom(this, e->position());
    zoom(p.x(), p.y());
    e->accept();
}





ExposureLineEdit::ExposureLineEdit(int default_value, int min, int max, QWidget* parent) : IntLineEdit(default_value, min, max, parent) {
    
    QFont f(font());
    f.setPointSize(10);
    this->setFont(f);
    setAlignment(Qt::AlignLeft | Qt::AlignHCenter);
}

void ExposureLineEdit::paintEvent(QPaintEvent* e) {

    IntLineEdit::paintEvent(e);

    QPainter p(this);
    p.drawText(QRect(fontMetrics().horizontalAdvance(text()) + 5, (height() - fontMetrics().height()) / 2, 10, height()), "s");
}




CapturePushbuttton::CapturePushbuttton(QWidget* parent) : PushButton("", parent) {

    this->setIcon(m_shutter);
    this->show();
}

void CapturePushbuttton::setState(State state) {

    m_state = state;
    if (isOn())
        this->setIcon(m_cancel);
    else
        this->setIcon(m_shutter);
}

void CapturePushbuttton::mouseReleaseEvent(QMouseEvent* e) {

    if (hitButton(e->pos())) {
        if (isOff()) {
            m_state = State::ON;
            this->setIcon(m_cancel);
        }
        else {
            m_state = State::OFF;
            this->setIcon(m_shutter);
        }
    }
    PushButton::mouseReleaseEvent(e);
}



ExposureTimer::ExposureTimer(QObject* parent) {

    connect(&m_timer, &QTimer::timeout, this, [this]() {
        if (m_counter >= m_exposure_length_sec) {
            stop();
            emit exposureFinished();
        }
        else {
            m_counter++;
            emit timeElapsed(m_counter);
        }
        });
}

void ExposureTimer::start(uint32_t exposure_length_sec) {
    m_exposure_length_sec = exposure_length_sec;
    m_timer.start(1'000);
}

void ExposureTimer::stop() {
    m_timer.stop();
    m_counter = m_exposure_length_sec = 0;
}





TimedProgressBar::TimedProgressBar(QWidget* parent) : QProgressBar(parent) {
    this->setRange(0, 100);
    this->show();
    connect(&m_timer, &QTimer::timeout, this, [this]() {
        if (this->value() + 1 > this->maximum())
            m_timer.stop();
        else
            this->setValue(this->value() + 1);
        });
}

void TimedProgressBar::start(uint32_t length_sec) {
    this->setValue(0);
    m_timer.start(length_sec * 10); //lenth * 1'000 / 100
}

void TimedProgressBar::stop() {
    m_timer.stop();
    this->setValue(0);
}




bool ImagingObject::startExposure() {

    if (m_camera) {
        if (m_camera->startExposure()) {
            m_exp_timer->start(m_camera->controlValue(Control::exposure_length_s));
            emit exposureStarted();
            return true;
        }
    }
    emit exposureFailedToStart();
    return false;
}

void ImagingObject::stopExposure() {

    if (m_camera) {
        m_camera->stopExposure();
        m_exp_timer->stop();
        emit exposureStopped();
    }
}


CaptureWidget::CaptureWidget(QWidget* parent) : QWidget(parent) {

    this->resize(300, 275);
    QPalette pal(palette());
    pal.setBrush(QPalette::Window, QColor(69, 69, 69));
    this->setPalette(pal);
    this->setAutoFillBackground(true);

    QGridLayout* l = new QGridLayout(this);
    this->setLayout(l);
    l->setAlignment(Qt::AlignTop);

    m_exposure_le = new ExposureLineEdit(1, 1, 3'600, this);
    //m_exposure_le->setValue(3700);
    //m_exposure_le = new ExposureLineEdit(1, new IntValidator(1, 3'600), this);
    l->addWidget(m_exposure_le, 0, 1);
    m_exposure_le->setFixedWidth(120);
    l->addWidget(new QLabel("Exposure Time", this), 0, 0, Qt::AlignLeft);

    l->addWidget(m_filter_combo = new ComboBox(this), 1, 1);
    l->addWidget(new QLabel("Filter", this), 1, 0);
    //m_filter_combo->setPlaceholderText("Current");

    l->addWidget(m_binning_combo = new ComboBox(this),2,1);
    l->addWidget(new QLabel("Bin Mode", this), 2, 0, Qt::AlignLeft);
    m_binning_combo->addItem("1x1", QVariant::fromValue(BinMode::_1x1));
    connect(m_binning_combo, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (m_camera)
            m_camera->setBinMode(m_binning_combo->itemData(index).value<BinMode>());
        });


    l->addWidget(m_capture = new CapturePushbuttton(this), 6, 1);
    m_capture->setFixedWidth(120);
    l->addWidget(new QLabel("Capture", this), 6, 0, Qt::AlignLeft);
    connect(m_capture, &PushButton::released, this, [this]() {

        if (m_camera == nullptr)
            return;

        if (m_capture->isOn())
            emit startExposing();
        else
            emit stopExposing();
        }); 

    l->addWidget(m_stf_sw = new SwitchWidget(this), 3, 1);
    m_stf_sw->turnOn();
    l->addWidget(new QLabel("Enable STF", this), 3, 0, Qt::AlignLeft);
    connect(m_stf_sw, &SwitchWidget::stateChanged, this, &CaptureWidget::stfStateChanged);

    l->addWidget(m_loop_sw = new SwitchWidget(this), 4, 1);
    l->addWidget(new QLabel("Loop", this), 4, 0, Qt::AlignLeft);

    l->addWidget(m_save_sw = new SwitchWidget(this), 5, 1);
    l->addWidget(new QLabel("Save", this), 5, 0, Qt::AlignLeft);
    m_save_sw->setDisabled(true);

    connect(m_exposure_le, &IntLineEdit::editingFinished, this, [this]() { m_camera->setControlValue( Control::exposure_length_s, m_exposure_le->value()); });

    connect(m_filter_combo, &QComboBox::currentIndexChanged, this, [this](int index) { m_filter_wheel->gotoSlot(index + 1); });

    this->setDisabled(true);
}

void CaptureWidget::connectCamera(CameraBase* camera) {

    if (camera == nullptr)
        return disconnectCamera();

    m_camera = camera;
    this->setEnabled(true);
    m_exposure_le->setValue(m_camera->controlValue(Control::exposure_length_s));
    
    switch (camera->info().max_bin) {
    case BinMode::_4x4:
        m_binning_combo->insertItem(1,"4x4", QVariant::fromValue(BinMode::_4x4));
    case BinMode::_3x3:
        m_binning_combo->insertItem(1,"3x3", QVariant::fromValue(BinMode::_3x3));
    case BinMode::_2x2:
        m_binning_combo->insertItem(1,"2x2", QVariant::fromValue(BinMode::_2x2));
    }
}

void CaptureWidget::disconnectCamera() {

    if (m_camera == nullptr)
        return;

    this->setDisabled(true);
    m_camera = nullptr; 
    for (int i = 1; i < m_binning_combo->count();)
        m_binning_combo->removeItem(1);   
}

void CaptureWidget::connectFilterWheel(FilterWheelBase* filter_wheel) {

    if (filter_wheel == nullptr)
        return disconnectFilterWheel();

    m_filter_wheel = filter_wheel;
    m_filter_combo->setEnabled(true);
    int c = m_filter_wheel->slotCount();
    for (int i = 0; i < c; ++i)
        m_filter_combo->addItem("Filter " + QString::number(i));

    //connect(m_filter_combo, &QComboBox::currentIndexChanged, this, [this](int index) { m_filter_wheel->moveToSlot(index + 1); });
}

void CaptureWidget::disconnectFilterWheel() {

    m_filter_wheel = nullptr;
    m_filter_combo->setDisabled(true);
    for (int i = 0; i < m_filter_combo->count(); ++i)
        m_filter_combo->removeItem(0);
}

void CaptureWidget::onExposureFinish() {
    if (m_loop_sw->isOff())
        m_capture->turnOff();
}


TemperatureSpinBox::LineEdit::LineEdit(QWidget* parent) : QLineEdit(parent) {
    this->setAlignment(Qt::AlignLeft);
}

void TemperatureSpinBox::LineEdit::paintEvent(QPaintEvent * e) {

    QLineEdit::paintEvent(e);
    QPainter p(this);

    p.drawText(QRect(fontMetrics().horizontalAdvance(text()) + 5, (height() - fontMetrics().height()) / 2, 30, height()), "\u00B0C");
}

TemperatureSpinBox::TemperatureSpinBox(int value, int min, int max, QWidget* parent) : SpinBox(value, min, max, parent) {
    this->setLineEdit(new TemperatureSpinBox::LineEdit(this));
}




SettingsWidget::SettingsWidget(CameraBase& camera, QWidget* parent) : m_camera(&camera), QWidget(parent) {

    this->resize(400, 120);

    QGridLayout* layout = new QGridLayout();
    this->setLayout(layout);

    auto to_string = [](Range r)->QString {
        return "(" + QString::number(r.min) + " - " + QString::number(r.max) + ")";
        };

    auto i = camera.info();
    Range r = i.gain;
    layout->addWidget(new QLabel("Gain " + to_string(r), this), 0, 0, Qt::AlignLeft);
    layout->addWidget(m_gain_sb = new SpinBox(camera.controlValue(Control::gain), r.min, r.max, this), 0, 1, Qt::AlignLeft);
    m_gain_sb->setFixedWidth(100);
    connect(m_gain_sb, &QSpinBox::valueChanged, this, [this](int val) { m_camera->setControlValue(Control::gain, val); });

    r = i.offset;
    layout->addWidget(new QLabel("Offset " + to_string(r), this), 1, 0, Qt::AlignLeft);
    layout->addWidget(m_offset_sb = new SpinBox(camera.controlValue(Control::offset), r.min, r.max, this), 1, 1, Qt::AlignLeft);
    m_offset_sb->setFixedWidth(100);
    connect(m_offset_sb, &QSpinBox::valueChanged, this, [this](int val) { m_camera->setControlValue(Control::offset, val); });

    layout->addWidget(new QLabel("USB Limit " + to_string(Range(1, 100)), this), 2, 0, Qt::AlignLeft);
    layout->addWidget(m_usb_limit = new SpinBox(camera.controlValue(Control::usb_limit), 1, 100, this), 2, 1, Qt::AlignLeft);
    m_usb_limit->setFixedWidth(100);
    connect(m_usb_limit, &SpinBox::valueChanged, this, [this](int val) { m_camera->setControlValue(Control::usb_limit, val); });
}




CoolerWidget::CoolerWidget(CameraBase& camera, QWidget* parent) : m_camera(&camera), QWidget(parent) {

    this->resize(450, 120);
    this->setFixedSize(450, 120);

    QGridLayout* layout = new QGridLayout();
    this->setLayout(layout);

    layout->addWidget(new QLabel("Cooler Power", this), 0, 0);
    layout->addWidget(m_current_pwr = new QLabel("", this), 0, 1, Qt::AlignLeft);

    layout->addWidget(new QLabel("Current Temperature", this), 1, 0);
    layout->addWidget(m_current_temp = new QLabel("", this), 1, 1, Qt::AlignLeft);

    QTimer* t1 = new QTimer(this);
    t1->setTimerType(Qt::TimerType::CoarseTimer);
    connect(t1, &QTimer::timeout, this, [this]() { 
        if (m_camera && m_camera->isConnected()) {
            m_current_temp->setText(QString::number(m_camera->controlValue(Control::cooler_temp) / 10.0, 'f', 1) + "\u00B0C");
            m_current_pwr->setText(QString::number(m_camera->controlValue(Control::current_pwr), 'f', 2) + "%");
        }
        });
    t1->start(1'000);

    layout->addWidget(new QLabel("Target Temperature", this), 2, 0);
    layout->addWidget(m_target_temp_sb = new TemperatureSpinBox(0, -50, 50, this), 2, 1, Qt::AlignLeft);
    m_target_temp_sb->setFixedSize(100, m_target_temp_sb->height());

    //give notification if target temperature is not reached after a certain period of time
    m_cool_pb = new FlatPushButton(QIcon("./Icons\\snowflake_48dp.svg"), "", this);
    m_cool_pb->move(385, 40);
    m_cool_pb->setFixedSize(40, 40);
    m_cool_pb->setToolTip("Start cooling.");
    connect(m_cool_pb, &PushButton::released, this, [this]() { m_camera->setControlValue(Control::target_temp, m_target_temp_sb->value() * 10); });

    this->show();
}




CameraInfoWidget::CameraInfoWidget(QWidget* parent) : QWidget(parent) {

    //this->resize(630, 250);
    this->setFixedSize(575, 240);

    QGridLayout* l = new QGridLayout(this);
    this->setLayout(l);
    l->addWidget(new QLabel("Name", this), 0, 0, Qt::AlignLeft);
    l->addWidget(m_name = new QLabel("", this), 0, 1, Qt::AlignLeft);

    l->addWidget(new QLabel("Sensor Type", this), 1, 0, Qt::AlignLeft);
    l->addWidget(m_sensor_type = new QLabel("", this), 1, 1, Qt::AlignLeft);

    l->addWidget(new QLabel("Sensor Width", this), 2, 0, Qt::AlignLeft);
    l->addWidget(m_sensor_width = new QLabel("", this), 2, 1, Qt::AlignLeft);
    l->addWidget(new QLabel("Sensor Height", this), 2, 2, Qt::AlignLeft);
    l->addWidget(m_sensor_height = new QLabel("", this), 2, 3, Qt::AlignLeft);

    l->addWidget(new QLabel("Pixel Size X", this), 3, 0, Qt::AlignLeft);
    l->addWidget(m_px_sizex_um = new QLabel("", this), 3, 1, Qt::AlignLeft);
    l->addWidget(new QLabel("Pixel Size Y", this), 3, 2, Qt::AlignLeft);
    l->addWidget(m_px_sizey_um = new QLabel("", this), 3, 3, Qt::AlignLeft);

    l->addWidget(new QLabel("Minimum Exposure", this), 4, 0, Qt::AlignLeft);
    l->addWidget(m_min_exp_s = new QLabel("", this), 4, 1, Qt::AlignLeft);
    l->addWidget(new QLabel("Maximum Exposure", this), 4, 2, Qt::AlignLeft);
    l->addWidget(m_max_exp_s = new QLabel("", this), 4, 3, Qt::AlignLeft);

    l->addWidget(new QLabel("Maximum Bin X", this), 5, 0, Qt::AlignLeft);
    l->addWidget(m_max_binx = new QLabel("", this), 5, 1, Qt::AlignLeft);
    l->addWidget(new QLabel("Maximum Bin Y", this), 5, 2, Qt::AlignLeft);
    l->addWidget(m_max_biny = new QLabel("", this), 5, 3, Qt::AlignLeft);
}

void CameraInfoWidget::setCameraInfo(CameraBase* camera) {

    if (camera) {
        auto i = camera->info();
        m_name->setText(QString::fromStdString(i.name));
        m_sensor_type->setText((i.is_color) ? "Color" : "Monochrome");
        m_sensor_width->setText(QString::number(i.width));
        m_sensor_height->setText(QString::number(i.height));
        m_px_sizex_um->setText(QString::number(i.pixel_width) + "\u00B5m");
        m_px_sizey_um->setText(QString::number(i.pixel_height) + "\u00B5m");
        m_min_exp_s->setText(QString::number(i.exposure.min / 1'000'000.0, 'f', 6) + "s");
        m_max_exp_s->setText(QString::number(i.exposure.max / 1'000'000.0, 'f', 1) + "s");
        auto str = QString::number(int(i.max_bin));
        m_max_binx->setText(str);
        m_max_biny->setText(str);
    }
    else {
        m_name->setText("");
        m_sensor_type->setText("");
        m_sensor_width->setText("");
        m_sensor_height->setText("");
        m_px_sizex_um->setText("");
        m_px_sizey_um->setText("");
        m_min_exp_s->setText("");
        m_max_exp_s->setText("");
        m_max_binx->setText("");
        m_max_biny->setText("");
    }
}





CameraWidget::CameraWidget(QWidget* parent) : QWidget(parent) {

    this->resize(600, 300);

    m_camera_combo = new ComboBox(this);
    m_camera_combo->move(15, 17);
    m_camera_combo->setFixedWidth(360);
    m_camera_combo->addItem("No Camera");
    connect(m_camera_combo, &QComboBox::currentIndexChanged, this, [this](int index) {
        (index == 0) ? m_connect_pb->setDisabled(true) : m_connect_pb->setEnabled(true); });

    m_connect_pb = new LinkButton(this);
    m_connect_pb->setOrientation(LinkButton::Orientation::diagonol);
    m_connect_pb->resize(40, 40);
    m_connect_pb->setChecked(false);
    m_connect_pb->move(390, 10);
    m_connect_pb->enableHoverHighlight(true);
    m_connect_pb->setDisabled(true);
    m_connect_pb->setToolTip("Connect Camera");
    connect(m_connect_pb, &QPushButton::clicked, this, &CameraWidget::onConnectClick);

    m_camera_info_w = new CameraInfoWidget(this);
    m_camera_info_w->move(10, 60);

    QButtonGroup* bg = new QButtonGroup(this);
    bg->setExclusive(true);

    m_info_pb = new FlatCheckablePushButton(QIcon("./Icons\\info_i_48dp.svg"), "", this);
    m_info_pb->setToolTip("Camera Info");
    m_info_pb->setChecked(true);
    bg->addButton(m_info_pb);
    m_info_pb->move(440, 10);
    m_info_pb->resize(40, 40);
    connect(m_info_pb, &FlatCheckablePushButton::toggled, m_camera_info_w, &CameraInfoWidget::setVisible);


    m_settings_pb = new FlatCheckablePushButton(QIcon("./Icons\\settings_48dp.svg"), "", this);
    m_settings_pb->setToolTip("Settings");
    bg->addButton(m_settings_pb);
    m_settings_pb->move(490, 10);
    m_settings_pb->resize(40, 40);
    connect(m_settings_pb, &FlatCheckablePushButton::toggled, this, [this](bool v) { m_settings_w->setVisible(v); });

    m_cooler_pb = new FlatCheckablePushButton(QIcon("./Icons\\snowflake_48dp.svg"), "", this);
    m_cooler_pb->setToolTip("Cooler");
    bg->addButton(m_cooler_pb);
    m_cooler_pb->move(540, 10);
    m_cooler_pb->resize(40, 40);
    connect(m_cooler_pb, &FlatCheckablePushButton::toggled, this, [this](bool v) { m_cooler_w->setVisible(v); });

    for (auto b : bg->buttons())
        b->hide();

    scanForCameras();

    QTimer* timer = new QTimer(this);
    timer->setTimerType(Qt::TimerType::VeryCoarseTimer);
    connect(timer, &Timer::timeout, this, &CameraWidget::scanForCameras);
    timer->start(5'000);

    this->show();
}

void CameraWidget::onConnectClick(bool v) {

    (v) ? m_connect_pb->setToolTip("Disconnect Camera") : m_connect_pb->setToolTip("Connect Camera");

    auto cid = m_camera_combo->currentData().value<CameraID>();

    if (v) {
        if (cid.isConnected()) {
            m_camera = CameraBase::openCamera(cid);//std::make_unique<Camera>(cid);
            m_settings_w = std::make_unique<SettingsWidget>(*m_camera, this);
            m_settings_w->move(10, 60);
            m_settings_w->hide();
            emit cameraConnected(m_camera.get());
            m_camera_combo->setDisabled(true);
        }
        else {
            m_camera_combo->setEnabled(true);
            m_connect_pb->setChecked(false);
        }
    }
    else {
        m_info_pb->hide();
        m_settings_pb->hide();
        m_cooler_pb->hide();


        m_camera_combo->setEnabled(true);
        m_camera.reset();
        m_info_pb->setChecked(true);
        m_settings_w.reset();
        m_cooler_w.reset();
        emit cameraDisconnected();
    }

    m_camera_info_w->setCameraInfo(m_camera.get());

    m_info_pb->setVisible(m_camera.get());
    m_settings_pb->setVisible(m_camera.get());

    if (m_camera && m_camera->info().has_cooler) {
        m_cooler_pb->show();
        m_cooler_w = std::make_unique<CoolerWidget>(*m_camera, this);
        m_cooler_w->move(10, 60);
        m_cooler_w->hide();
    }
}

void CameraWidget::scanForCameras() {

    for (auto it = m_camera_ids.begin(); it != m_camera_ids.end();) {
        if (!it->isConnected()) {
            if (m_camera && m_camera->isSame(*it)) {
                m_connect_pb->setChecked(false);
                onConnectClick(false);
            }
            m_camera_combo->removeItem(m_camera_combo->findData(QVariant::fromValue(*it)));
            it = m_camera_ids.erase(it);
        }
        else
            ++it;
    }

    auto camera_exists = [this](const CameraID& cid)->bool {
        for (const auto& camera : m_camera_ids) 
            if (camera == cid)
                return true;
        
        return false; };

    auto add_camera = [this](const CameraID& cid) {
        m_camera_ids.push_back(cid);
        m_camera_combo->addItem(QString::fromStdString(m_camera_ids.back().name), QVariant::fromValue(cid)); };

    int n = ASIGetNumOfConnectedCameras();
    for (int i = 0; i < n; ++i) {
        auto cid = zwo::getCameraID(i);
        if (!camera_exists(cid))
            add_camera(cid);
    }

    n = ScanQHYCCD();
    for (int i = 0; i < n; ++i) {
        auto cid = qhy::getCameraID(i);
        if (!camera_exists(cid)) 
            add_camera(cid);
    }
}




FilterWheelWidget::FilterWheelWidget(QWidget* parent) : QWidget(parent) {

    m_filter_wheel_combo = new ComboBox(this);
    m_filter_wheel_combo->move(15, 17);
    m_filter_wheel_combo->setFixedWidth(400);
    m_filter_wheel_combo->addItem("No Filter Wheel");
    connect(m_filter_wheel_combo, &QComboBox::currentIndexChanged, this, [this](int index) {
        (index == 0) ? m_connect_pb->setDisabled(true) : m_connect_pb->setEnabled(true); });

    m_connect_pb = new LinkButton(this);
    m_connect_pb->setOrientation(LinkButton::Orientation::diagonol);
    m_connect_pb->resize(40, 40);
    m_connect_pb->setChecked(false);
    m_connect_pb->move(430, 10);
    m_connect_pb->enableHoverHighlight(true);
    m_connect_pb->setDisabled(true);
    m_connect_pb->setToolTip("Connect Camera");
    //connect(m_connect_pb, &QPushButton::clicked, this, &CameraWidget::onConnectClick);


    scanForFilterWheels();

    QTimer* timer = new QTimer(this);
    timer->setTimerType(Qt::TimerType::VeryCoarseTimer);
    connect(timer, &Timer::timeout, this, &FilterWheelWidget::scanForFilterWheels);
    timer->start(5'000);
}

void FilterWheelWidget::onConnectClick(bool v) {

    (v) ? m_connect_pb->setToolTip("Disconnect Filter Wheel") : m_connect_pb->setToolTip("Connect Filter Wheel");

    auto fid = m_filter_wheel_combo->currentData().value<FilterWheelID>();

    if (v) {
        if (fid.isConnected()) {
            m_filter_wheel = FilterWheelBase::openFilterWheel(fid);
            emit filterWheelConnected(m_filter_wheel.get());
            m_filter_wheel_combo->setDisabled(true);
        }
        else {
            m_filter_wheel_combo->setEnabled(true);
            m_connect_pb->setChecked(false);
        }
    }
    else {
        m_filter_wheel_combo->setEnabled(true);
        m_filter_wheel.reset();
        //emit cameraDisconnected();
    }
}

void FilterWheelWidget::scanForFilterWheels() {

    for (auto it = m_filter_wheel_ids.begin(); it != m_filter_wheel_ids.end();) {
        if (!it->isConnected()) {
            if (m_filter_wheel && m_filter_wheel->isSame(*it))
                m_filter_wheel.reset();
            m_filter_wheel_combo->removeItem(m_filter_wheel_combo->findData(QVariant::fromValue(*it)));
            it = m_filter_wheel_ids.erase(it);
        }
        else
            ++it;
    }

    auto fw_exists = [this](const FilterWheelID& fid)->bool {
        for (const auto& fw : m_filter_wheel_ids)
            if (fw == fid)
                return true;

        return false; };

    auto add_fw = [this](const FilterWheelID& fid) {
        m_filter_wheel_ids.emplace_back(fid);
        m_filter_wheel_combo->addItem(QString::fromStdString(m_filter_wheel_ids.back().name), QVariant::fromValue(fid)); };

    int n = EFWGetNum();
    for (int i = 0; i < n; ++i) {
        auto fid = zwo::getFilterWheelID(i);
        if (!fw_exists(fid))
            add_fw(fid);
    }

    for (const auto& fid : qhy::getFilterWheelIDs())
        if (!fw_exists(fid))
            add_fw(fid);
}




StatsWidget::StatsWidget(QWidget* parent) : QWidget(parent) {

    this->resize(320, 275);
    QPalette pal(palette());
    pal.setBrush(QPalette::Window, QColor(69, 69, 69));
    this->setPalette(pal);
    this->setAutoFillBackground(true);

    QGridLayout* l = new QGridLayout();
    this->setLayout(l);

    l->addWidget(new QLabel("Width:", this), 0, 0, Qt::AlignLeft);
    l->addWidget(new QLabel("Mean:", this), 1, 0, Qt::AlignLeft);
    l->addWidget(new QLabel("Median:", this), 2, 0, Qt::AlignLeft);
    l->addWidget(new QLabel("Minimum:", this), 3, 0, Qt::AlignLeft);

    l->addWidget(m_width = new QLabel("", this), 0, 1, Qt::AlignLeft);
    l->addWidget(m_mean = new QLabel("", this), 1, 1, Qt::AlignLeft);
    l->addWidget(m_median = new QLabel("", this), 2, 1, Qt::AlignLeft);
    l->addWidget(m_min = new QLabel("", this), 3, 1, Qt::AlignLeft);

    l->addWidget(new QLabel("Height:", this), 0, 2, Qt::AlignLeft);
    l->addWidget(new QLabel("Std Dev:", this), 1, 2, Qt::AlignLeft);
    l->addWidget(new QLabel("MAD:", this), 2, 2, Qt::AlignLeft);
    l->addWidget(new QLabel("Maximum:", this), 3, 2, Qt::AlignLeft);

    l->addWidget(m_height = new QLabel("", this), 0, 3, Qt::AlignLeft);
    l->addWidget(m_std_dev = new QLabel("", this), 1, 3, Qt::AlignLeft);
    l->addWidget(m_mad = new QLabel("", this), 2, 3, Qt::AlignLeft);
    l->addWidget(m_max = new QLabel("", this), 3, 3, Qt::AlignLeft);
}

void StatsWidget::setStatistics(const RawImageStatistics& stats) {

    m_width->setText(QString::number(stats.width));
    m_height->setText(QString::number(stats.height));

    m_mean->setText(QString::number(stats.mean, 'f', 1));
    m_median->setText(QString::number(stats.median));
    m_std_dev->setText(QString::number(stats.std_dev, 'f', 1));
    m_mad->setText(QString::number(stats.MAD));
    m_min->setText(QString::number(stats.minimum));
    m_max->setText(QString::number(stats.maximum));
}




HistogramWidget::HistogramWidget(QWidget* parent) : QWidget(parent) {

    m_hist_view = new HistogramView({ 300, 200 }, this);
    m_hist_view->histogramScene()->installEventFilter(this);
    m_hist_values = new QLabel("", this);
    m_hist_values->setAlignment(Qt::AlignCenter);
    
    connect(m_hist_view->histogramScene(), &HistogramScene::histogramValue, this, [this](uint16_t pixelValue_low, uint16_t pixelValue_high, uint32_t pixel_count) {
        QString data = "Pixel Value Range : Count   " + QString::number(pixelValue_low) + "-" + QString::number(pixelValue_high) + " : ";
        data += QString::number(pixel_count);
        m_hist_values->setText(data); });

    auto l = new QVBoxLayout(this);
    this->setLayout(l);
    l->addWidget(m_hist_view);
    l->addWidget(m_hist_values);
}

void HistogramWidget::setHistogram(const HistogramVector& hist) {
    m_hist_view->histogramScene()->setHistogram(hist);
}

bool HistogramWidget::eventFilter(QObject* obj, QEvent* e) {

    if (obj == m_hist_view->histogramScene() && e->type() == QEvent::GraphicsSceneLeave)
        m_hist_values->setText("");

    return QWidget::eventFilter(obj, e);
}




Sequencer::Sequencer(ImagingObject& img_obj) : m_img_obj(&img_obj) {
    connect(m_img_obj, &ImagingObject::getDataSuccess, this, [this]() { emit sequenceProgressed(++m_img_num); });
}

void Sequencer::startSequencer(SequenceItems&& sequence_items) {

    if (!m_img_obj->camera() || m_is_sequence_running)
        return;

    Threads::runThread([this, items = std::move(sequence_items)]() {

        auto camera = m_img_obj->camera();
        auto cfw = m_img_obj->filterWheel();

        m_stop = false;
        m_is_sequence_running = true;

        for (const auto& item : items) {

            if (m_stop)
                goto here;

            //emit sequenceItemStarted(item);

            if (cfw)
                cfw->gotoSlot(item.slot_num);

            camera->setControlValue(Control::exposure_length_s, item.exposure_length);
            camera->setBinMode(item.bin);

            if (item.gain != -1)
                camera->setControlValue(Control::gain, item.gain);

            if (item.offset != -1)
                camera->setControlValue(Control::offset, item.offset);

            //m_img_num = 0;
            //if (!m_img_obj->startExposure())
                //goto here;

            m_img_num = 0;

            //int old_num = m_img_num;
            while (m_img_num <= item.count) {
                //std::this_thread::sleep_for(std::chrono::milliseconds(1'000));

                if (m_stop)
                    goto here;

                if (!m_img_obj->camera()->isExposing()) {
                    if (m_img_num >= item.count || !m_img_obj->startExposure())
                        goto here;
                    //m_img_num = ++img_num;
                }

                /*if (m_img_num != old_num) {
                    old_num = m_img_num;
                    if (!m_img_obj->startExposure())
                        goto here;
                }*/

                std::this_thread::sleep_for(std::chrono::milliseconds(1'000));
            }
        }
    here:
        m_stop = m_is_sequence_running = false;
        });
}




SequencingTable::SequencingTable(QWidget* parent) : TableWidget(parent) {

    for (int i = 0; i < 7; ++i) {
        this->insertColumn(i);
        //this->setColumnWidth(i, 100);
        this->horizontalHeader()->setSectionResizeMode(i, QHeaderView::ResizeMode::Stretch);
        //this->insertColumn(i);
    }

    this->setHorizontalHeaderLabels({ "Filter","Count","Exposure","Type","Bin","Gain","Offset"});

    connect(this, &QTableWidget::cellPressed, this, [this](int r, int c) {
        if (m_active_widget) {
            if (m_active_widget != cellWidget(r, c)) {
                m_active_widget->enableEditing(false);
                m_active_widget = nullptr;
            }
            //m_active_widget->setCurrentIndex(0);
            //m_active_widget = nullptr;
        }

        });

    connect(this, &QTableWidget::cellDoubleClicked, this, [this](int r, int c) {

        //dont need due to cell press cleaning up
        if (m_active_widget)
            m_active_widget->enableEditing(false);
        //
        m_active_widget = dynamic_cast<StackedWidget*>(cellWidget(r, c));
        m_active_widget->enableEditing(true);

        });
}

void SequencingTable::addRow() {

    insertSequenceItem(rowCount(), SequenceItem());
}

void SequencingTable::removeCurrentRow() {

    if (rowCount() == 0)
        return;

    if (currentRow() == -1) {
        m_items.pop_back();
        removeRow(rowCount() - 1);
    }
    else {
        m_items.erase(m_items.begin() + currentRow());
        removeRow(currentRow());
    }
}

void SequencingTable::insertSequenceItem(int row, SequenceItem item) {

    if (row < 0)
        return;

    this->insertRow(row);

    if (row >= m_items.size())
        m_items.push_back(item);
    else
        m_items.insert(m_items.begin() + row, item);

    row = math::min(row, rowCount());

    if (m_camera) {
        item.exposure_length = m_camera->controlValue(Control::exposure_length_s);
        item.gain = m_camera->controlValue(Control::gain);
        item.offset = m_camera->controlValue(Control::gain);
    }

    StackedCombo* sc;
    this->setCellWidget(row, slot_num, sc = new StackedCombo());
    setSlotCount(row, (m_filter_wheel) ? m_filter_wheel->slotCount() : 7);
    sc->combobox()->setCurrentIndex(item.slot_num);
    connect(sc->combobox(), &ComboBox::currentIndexChanged, this, [this](int index) { currentSequenceItem().slot_num = index; });

    StackedSpin* ssb;
    this->setCellWidget(row, count, ssb = new StackedSpin(item.count, 1, 10'000)); //count
    connect(ssb->spinbox(), &SpinBox::valueChanged, this, [this](int val) { currentSequenceItem().count = val; });


    this->setCellWidget(row, exposure, ssb = new StackedSpin(item.exposure_length, 1, 3'600)); //exposure
    ssb->spinbox()->setSuffix("s");
    ssb->spinbox()->valueChanged(item.exposure_length);
    connect(ssb->spinbox(), &SpinBox::valueChanged, this, [this](int val) { currentSequenceItem().exposure_length = val; });


    this->setCellWidget(row, frame_type, sc = new StackedCombo());

    int i = 0;
    for (auto txt : {"Light","Dark","Flat","Bias"})
        sc->combobox()->addItem(txt, QVariant::fromValue(FrameType(i++)));

    //sc->combobox()->addItem("Light", QVariant::fromValue(FrameType::light));
    //sc->combobox()->addItem("Dark", QVariant::fromValue(FrameType::dark));
    //sc->combobox()->addItem("Flat", QVariant::fromValue(FrameType::flat));
    //sc->combobox()->addItem("Bias", QVariant::fromValue(FrameType::bias));
    sc->combobox()->setCurrentIndex(sc->combobox()->findData(QVariant::fromValue(item.frame_type)));
    connect(sc->combobox(), &ComboBox::currentIndexChanged, this, [this, combo = sc->combobox()](int index) { currentSequenceItem().frame_type = combo->currentData().value<FrameType>(); });


    this->setCellWidget(row, bin, sc = new StackedCombo());
    setMaxBin(row, (m_camera) ? m_camera->info().max_bin : BinMode::_4x4);
    binCombo(row);
    sc->combobox()->setCurrentIndex(sc->combobox()->findData(QVariant::fromValue(item.bin)));
    connect(sc->combobox(), &ComboBox::currentIndexChanged, this, [this, combo = sc->combobox()](int index) { currentSequenceItem().bin = combo->currentData().value<BinMode>(); });


    this->setCellWidget(row, gain, ssb = new StackedSpin(item.gain, -1, 1'000)); //gain
    ssb->spinbox()->setSpecialValueText("Camera");
    ssb->spinbox()->valueChanged(item.gain);
    connect(ssb->spinbox(), &SpinBox::valueChanged, this, [this](int val) { currentSequenceItem().gain = val; });


    this->setCellWidget(row, offset, ssb = new StackedSpin(item.offset, -1, 100)); //offset
    ssb->spinbox()->setSpecialValueText("Camera");
    ssb->spinbox()->valueChanged(item.offset);
    connect(ssb->spinbox(), &SpinBox::valueChanged, this, [this](int val) { currentSequenceItem().offset = val; });
}

void SequencingTable::connectCamera(CameraBase* camera) {

    if (camera) {
        m_camera = camera;
        for (int r = 0; r < rowCount(); ++r) {

            setMaxBin(r, camera->info().max_bin);

            gainSpin(r)->setValue(camera->controlValue(Control::gain));
            auto range = camera->info().gain;
            gainSpin(r)->setRange(range.min, range.max);

            offsetSpin(r)->setValue(camera->controlValue(Control::offset));
            range = camera->info().offset;
            offsetSpin(r)->setRange(range.min, range.max);
        }
    }
    else
        disconnectCamera();
}

void SequencingTable::disconnectCamera() {

    m_camera = nullptr;
    for (int r = 0; r < rowCount(); ++r) {
        setMaxBin(r, BinMode::_4x4);
        gainSpin(r)->setValue(-1);
        gainSpin(r)->setRange(-1, 1'000);
        offsetSpin(r)->setValue(-1);
        offsetSpin(r)->setRange(-1, 100);
    }
}

void SequencingTable::connectFilterWheel(FilterWheelBase* filter_wheel) {

    if (filter_wheel) {
        m_filter_wheel = filter_wheel;
        int s = filter_wheel->slotCount();
        for (int r = 0; r < rowCount(); ++r)
            setSlotCount(r, s);
    }
    else
        disconnectCamera();
}

void SequencingTable::disconnectFilterWheel() {

    m_filter_wheel = nullptr;
    for (int r = 0; r < rowCount(); ++r)
        setSlotCount(r, 7);
}

void SequencingTable::moveSelectedRowUp() {
    
    if (this->currentRow() == 0)
        return;

    int row = currentRow();
    int new_row = row - 1;
    insertSequenceItem(new_row, currentSequenceItem());
    this->selectRow(new_row);
    this->removeRow(row + 1);
    m_items.erase(m_items.begin() + row + 1);
}

void SequencingTable::moveSelectedRowDown() {

    if (this->currentRow() == rowCount() - 1)
        return;

    int row = currentRow();
    int new_row = row + 1;
    insertSequenceItem(new_row, currentSequenceItem());
    this->selectRow(new_row);
    this->removeRow(row);
    m_items.erase(m_items.begin() + row);
}

void SequencingTable::setSlotCount(int row, int slot_count) {

    if (row < 0 || row >= rowCount())
        return;

    slotCombo(row)->clear();
    for (int i = 0; i < slot_count; ++i)
        slotCombo(row)->addItem("Slot " + QString::number(i));
}

void SequencingTable::setMaxBin(int row, BinMode bin) {

    if (row < 0 || row >= rowCount())
        return;

    binCombo(row)->clear();

    switch (bin) {
    case BinMode::_4x4:
        binCombo(row)->insertItem(0, "4x4", QVariant::fromValue(BinMode::_4x4));
    case BinMode::_3x3:
        binCombo(row)->insertItem(0, "3x3", QVariant::fromValue(BinMode::_3x3));
    case BinMode::_2x2:
        binCombo(row)->insertItem(0, "2x2", QVariant::fromValue(BinMode::_2x2));
    default:
        binCombo(row)->insertItem(0, "1x1", QVariant::fromValue(BinMode::_1x1));
    }
}




AltMediaButton::AltMediaButton(const QIcon& base, const QIcon& hover, QWidget* parent) : m_base_icon(base), m_hover_icon(hover), PushButton("", parent) {

    //leave to static methods to custom modify
    //this->setFlat(true);
    this->setAutoFillBackground(true);
    this->resize(48, 48);
}

void AltMediaButton::paintEvent(QPaintEvent* e) {

    QPainter p(this);
    QStyleOptionButton opt;
    initStyleOption(&opt);

    if (opt.state.testFlag(QStyle::State_Sunken)) //&& !isFlat()
        p.fillRect(rect(), QColor(129, 129, 129));

    if (isMouseOver())
        m_hover_icon.paint(&p, rect());
    else
        m_base_icon.paint(&p, rect());
}


/*SequencerButton::SequencerButton(const QIcon& base, const QIcon& hover, QWidget* parent) : HoverButton(base, hover, parent) {
    
    QPalette pal(palette());
    pal.setBrush(QPalette::Button, QColor(99, 99, 99));
    this->setPalette(pal);

}*/

/*void SequencerButton::paintEvent(QPaintEvent* e) {

    QPainter p(this);
    QStyleOptionButton opt;
    initStyleOption(&opt);

    if (opt.state.testFlag(QStyle::State_Sunken))
        p.fillRect(rect(), QColor(129, 129, 129));

    if (isMouseOver())
        m_hover_icon.paint(&p, rect());
    else
        m_base_icon.paint(&p, rect());
}*/



/*void CheckableMediaButton::paintEvent(QPaintEvent* e) {

    QPainter p(this);

    if (isChecked()) {
        if (isMouseOver())
            m_hover_checked_icon.paint(&p, rect());
        else
            m_base_checked_icon.paint(&p, rect());
    }
    else
        MediaButton::paintEvent(e);
}*/




SequencerWidget::SequencerWidget(QWidget* parent) : QWidget(parent) {

    this->resize(800, 600);

    m_table = new SequencingTable(this);
    m_table->setGeometry(15, 15, 770, 400);
}




ImageCaptureDialog::ImageCaptureDialog(QWidget* parent) : Dialog(parent) {

    this->setTitle("Image Capture");
    this->resizeDialog(1640, 720);

    InitQHYCCDResource();

    m_image_display = new RawImageDisplay(drawArea());
    auto p = palette();
    p.setColor(QPalette::Window, QColor(69, 69, 69));
    m_image_display->setPalette(p);
    m_image_display->setAutoFillBackground(true);
   
    m_img_obj = new ImagingObject(m_image_display->image(), this);
    //m_sequencer = new Sequencer(*m_img_obj);

    QTabWidget* tw = new QTabWidget(drawArea());
    tw->setStyleSheet("QTabWidget {background : rgb(69,69,69);}");
    tw->resize(600, 350);
    tw->move(1'015, 325);
    tw->addTab(m_camera_w = new CameraWidget(), "Camera");
    tw->addTab(m_filter_w = new FilterWheelWidget(), "Filter Wheel");
    tw->addTab(m_hist_w = new HistogramWidget(), "Histogram");


    //tw->addTab(new SequenceWidget(), "Sequencing");
    SequencingTable* st;
    tw->addTab(st = new SequencingTable(), "Sequencing");
    for (int i = 0; i < 15; ++i)
        st->addRow();


    //SequencerButton* sb = SequencerButton::moveUpButton(drawArea());
    //auto csb = CheckableSequencerButton::startStop(drawArea());
    //FlatPushButton* fpb = new FlatPushButton(QIcon("./Icons\\SequencerIcons\\delete_48dp_white.svg"), "", drawArea());
    //fpb->resize(48, 48);
    //connect(fpb, &PushButton::released, st, &SequencingTable::removeCurrentRow);

    //PushButton* pb = new PushButton("Move Up", drawArea());
    //connect(pb, &PushButton::released, st, &SequencingTable::moveSelectedRowUp);

    m_capture_w = new CaptureWidget(drawArea());
    m_capture_w->move(1'000, 15);
    connect(m_capture_w, &CaptureWidget::stfStateChanged, this, [this](SwitchWidget::State state) {
        m_image_display->enableSTF((state == SwitchWidget::State::ON)); });
    connect(m_capture_w, &CaptureWidget::startExposing, m_img_obj, &ImagingObject::startExposure);
    //connect(m_capture_w, &CaptureWidget::stopExposing, m_img_obj, &ImagingObject::stopExposure);
    connect(m_img_obj, &ImagingObject::exposureFinished, this, [this]() { /*if (!m_sequencer->isSequenceRunning())*/ m_capture_w->onExposureFinish(); });
    connect(m_camera_w, &CameraWidget::cameraConnected, this, [this](CameraBase* camera) { 
        m_img_obj->setCamera(camera);
        m_capture_w->connectCamera(camera); });
    connect(m_camera_w, &CameraWidget::cameraDisconnected, this, [this]() {
        m_img_obj->setCamera(nullptr);
        m_capture_w->disconnectCamera(); });

    connect(m_filter_w, &FilterWheelWidget::filterWheelConnected, this, [this](FilterWheelBase* filter_wheel) {
        m_img_obj->setFilterWheel(filter_wheel);
        m_capture_w->connectFilterWheel(filter_wheel); });
    connect(m_filter_w, &FilterWheelWidget::filterWheelDisconnected, this, [this]() {
        m_img_obj->setFilterWheel(nullptr);
        m_capture_w->disconnectFilterWheel(); });

    m_stats_w = new StatsWidget(drawArea());
    m_stats_w->move(1'310, 15);

    connect(m_img_obj, &ImagingObject::getDataSuccess, this, [this]() {
        m_image_display->statistics() = RawImageStatistics::computeStatistics(m_image_display->image());
        m_stats_w->setStatistics(m_image_display->statistics());
        m_image_display->displayImage();
        m_hist_w->setHistogram(m_image_display->image().createHistograms());
        if (m_image_display->isHidden())
            m_image_display->show();

        if (m_capture_w->isLoopEnabled())// && !m_sequencer->isSequenceRunning())
            m_img_obj->startExposure();
        });

    /*connect(m_imaging_w, &CaptureWidget::getDataSuccess, this, [this]() {
        m_image_display->statistics() = RawImageStatistics::computeStatistics(m_image_display->image());
        m_stats_w->setStatistics(m_image_display->statistics());
        m_image_display->displayImage();
        m_hist_w->setHistogram(m_image_display->image().createHistograms());
        if (m_image_display->isHidden())
            m_image_display->show();
        });*/

    addExposureProgressItems();

    this->show();
}

void ImageCaptureDialog::addExposureProgressItems() {

    QLabel* l = new QLabel("Exposure Progress:", drawArea());
    l->move(50, 684);

    m_exp_prgress_bar = new TimedProgressBar(drawArea());
    m_exp_prgress_bar->move(200, 682);
    m_exp_progrss_label = new QLabel(drawArea());
    m_exp_progrss_label->move(320, 684);

    connect(m_img_obj, &ImagingObject::exposureStarted, this, [this]() {
        auto l = m_camera_w->camera()->controlValue(Control::exposure_length_s);
        m_exp_prgress_bar->start(l);
        m_exp_progrss_label->setText(QString::number(0) + " / " + QString::number(l));
        m_exp_progrss_label->adjustSize();
        });

    connect(m_img_obj, &ImagingObject::timeElapsed, this, [this](uint32_t s) {
        m_exp_progrss_label->setText(QString::number(s) + " / " + QString::number(m_camera_w->camera()->controlValue(Control::exposure_length_s)));
        m_exp_progrss_label->adjustSize();
        });

    connect(m_img_obj, &ImagingObject::exposureStopped, this, [this]() {
        m_exp_prgress_bar->stop();
        m_exp_progrss_label->setText("");
        });

    //
    /*connect(m_imaging_w, &CaptureWidget::exposureStarted, this, [this]() {
        auto l = m_camera_w->camera()->controlValue(Control::exposure_length_s);
        m_exp_prgress_bar->start(l);
        m_exp_progrss_label->setText(QString::number(0) + " / " + QString::number(l));
        m_exp_progrss_label->adjustSize();
        });
    connect(m_imaging_w->exposusreTimer(), &ExposureTimer::timeElapsed, this, [this](int s) {
        m_exp_progrss_label->setText(QString::number(s) + " / " + QString::number(m_camera_w->camera()->controlValue(Control::exposure_length_s)));
        m_exp_progrss_label->adjustSize();
        });
    //
    connect(m_imaging_w, &CaptureWidget::exposureStopped, m_exp_prgress_bar, &TimedProgressBar::stop);*/
    //
}

void ImageCaptureDialog::showProgressInfo() {

    //uint32_t l = m_camera->exposureLength_ms();
    m_exp_prgress_bar->show();

    //m_exp_prgress_bar->setMaximum((l > 1'000) ? l / 1'000 : l);
}

void ImageCaptureDialog::hideProgressInfo() {}

void ImageCaptureDialog::closeEvent(QCloseEvent* e) {

    m_img_obj->stopExposure();
    Dialog::closeEvent(e);
}