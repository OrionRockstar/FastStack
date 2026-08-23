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
    if (int(m_source.width() * zoom) != m_dcols || int(m_source.height() * zoom) != m_drows) {
        m_min_zoom = m_old_zoom = m_zoom = zoom;// math::min(1 / rx, 1 / ry);
        m_dcols = m_source.width() * m_zoom;
        m_drows = m_source.height() * m_zoom;
    }

    //only set when image size changes
    //m_zoom = math::min(1/rx, 1/ry);

    //m_dcols = m_source.width() * m_zoom;
    //m_drows = m_source.height() * m_zoom;
    //
    if (rows() != m_display.height() || cols() != m_display.width() || channels() != displayChannels())
        m_display = QImage(cols(), rows(), getFormat(channels()));
    //std::cout << (m_source.bitdepth() == RawImage::Bitdepth::_8bit) << "\n";
    for (uint32_t ch = 0; ch < m_source.channels(); ++ch) {
        for (int y = 0; y < m_display.height(); ++y) {
            double y_s = y / m_zoom + m_offset.y();
            for (int x = 0; x < m_display.width(); ++x) {
                double x_s = x / m_zoom + m_offset.x();

                uint16_t pix = m_source.pixelAt(x_s + 0.5, y_s + 0.5, ch);

                if (m_enable_stf)
                    pix = m_stats.stf_lut[pix];

                m_display.scanLine(0)[y * m_display.width() + x] = (m_source.bitdepth() == RawImage::Bitdepth::_8bit) ? pix : Pixel<uint8_t>::toType(pix);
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





ExposureLineEdit::ExposureLineEdit(int default_value, IntValidator* validator, QWidget* parent) : IntLineEdit(default_value, validator, parent) {
    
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




ImagingWidget::ImagingWidget(RawImage& img, QWidget* parent) : m_image(&img), QWidget(parent) {

    this->resize(300, 275);
    QPalette pal(palette());
    pal.setBrush(QPalette::Window, QColor(69, 69, 69));
    this->setPalette(pal);
    this->setAutoFillBackground(true);

    QGridLayout* l = new QGridLayout(this);
    this->setLayout(l);
    l->setAlignment(Qt::AlignTop);

    m_exposure_le = new ExposureLineEdit(1, new IntValidator(1, 3'600), this);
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

        if (m_capture->isOn() && m_camera->startExposure()) {
            //disable exposure/bin/filter widgets when exposing
            //disable on exposure started
            //enable on exposure stopped or finished(when not looping)
            m_exp_timer->start(m_camera->controlValue(Control::exposure_length_s));
            emit exposureStarted();
        }
        else {
            m_exp_timer->stop();
            emit exposureStopped();
            m_camera->stopExposure();
        }
        }); 

    l->addWidget(m_stf_sw = new SwitchWidget(this), 3, 1);
    m_stf_sw->turnOn();
    l->addWidget(new QLabel("Enable STF", this), 3, 0, Qt::AlignLeft);

    l->addWidget(m_loop_sw = new SwitchWidget(this), 4, 1);
    l->addWidget(new QLabel("Loop", this), 4, 0, Qt::AlignLeft);

    l->addWidget(m_save_sw = new SwitchWidget(this), 5, 1);
    l->addWidget(new QLabel("Save", this), 5, 0, Qt::AlignLeft);
    m_save_sw->setDisabled(true);

    connect(m_exposure_le, &IntLineEdit::editingFinished, this, [this]() { m_camera->setControlValue( Control::exposure_length_s, m_exposure_le->value()); });

    connect(m_filter_combo, &QComboBox::currentIndexChanged, this, [this](int index) { m_filter_wheel->moveToSlot(index + 1); });

    connect(m_exp_timer, &ExposureTimer::exposureFinished, this, [this]() {

        if (m_loop_sw->isOff())
            m_capture->turnOff();

        QThread::create([this]() {
            if (m_camera->getImageData(*m_image))
                emit getDataSuccess();
            })->start();
        });

    connect(this, &ImagingWidget::getDataSuccess, this, [this]() {

        if (m_loop_sw->isOn() && m_camera->startExposure()) {
            m_exp_timer->start(m_camera->controlValue(Control::exposure_length_s));
            emit exposureStarted();
        }
        });

    this->setDisabled(true);
}

void ImagingWidget::connectCamera(CameraBase* camera) {

    if (camera == nullptr)
        return;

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

void ImagingWidget::disconnectCamera() { 

    if (m_camera == nullptr)
        return;

    this->setDisabled(true);
    m_camera = nullptr; 
    for (int i = 1; i < m_binning_combo->count();)
        m_binning_combo->removeItem(1);   
}

void ImagingWidget::connectFilterWheel(FilterWheel* filter_wheel) {

    if (filter_wheel == nullptr)
        return;

    m_filter_wheel = filter_wheel;
    m_filter_combo->setEnabled(true);
    int c = m_filter_wheel->slotCount();
    for (int i = 0; i < c; ++i)
        m_filter_combo->addItem("Filter " + QString::number(i));

    //connect(m_filter_combo, &QComboBox::currentIndexChanged, this, [this](int index) { m_filter_wheel->moveToSlot(index + 1); });
}

void ImagingWidget::disconnectFilterWheel() {

    m_filter_wheel = nullptr;
    m_filter_combo->setDisabled(true);
    for (int i = 0; i < m_filter_combo->count(); ++i)
        m_filter_combo->removeItem(0);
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
            m_filter_wheel = std::make_unique<FilterWheel>(fid);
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




ImageCaptureDialog::ImageCaptureDialog(QWidget* parent) : Dialog(parent) {

    this->setTitle("Image Capture");
    this->resizeDialog(1640, 720);

    m_image_display = new RawImageDisplay(drawArea());
    auto p = palette();
    p.setColor(QPalette::Window, QColor(69, 69, 69));
    m_image_display->setPalette(p);
    m_image_display->setAutoFillBackground(true);
   
    QTabWidget* tw = new QTabWidget(drawArea());
    tw->setStyleSheet("QTabWidget {background : rgb(69,69,69);}");
    tw->resize(600, 350);
    tw->move(1'015, 325);
    tw->addTab(m_camera_w = new CameraWidget(), "Camera");
    tw->addTab(m_filter_w = new FilterWheelWidget(), "Filter Wheel");


    m_imaging_w = new ImagingWidget(m_image_display->image(), drawArea());
    connect(m_imaging_w->stfSwitchWidget(), &SwitchWidget::stateChanged, this, [this](SwitchWidget::State state) {
        m_image_display->enableSTF((state == SwitchWidget::State::ON));
        });
    m_imaging_w->move(1'000, 15);

    connect(m_camera_w, &CameraWidget::cameraConnected, this, [this](CameraBase* camera) { m_imaging_w->connectCamera(camera); });
    connect(m_camera_w, &CameraWidget::cameraDisconnected, this, [this]() { m_imaging_w->disconnectCamera(); });

    m_stats_w = new StatsWidget(drawArea());
    m_stats_w->move(1'310, 15);

    connect(m_imaging_w, &ImagingWidget::getDataSuccess, this, [this]() {

        m_image_display->statistics() = RawImageStatistics::computeStatistics(m_image_display->image());
        m_stats_w->setStatistics(m_image_display->statistics());
        m_image_display->displayImage();

        if (m_image_display->isHidden())
            m_image_display->show();
        });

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
    connect(m_imaging_w, &ImagingWidget::exposureStarted, this, [this]() { 
        auto l = m_camera_w->camera()->controlValue(Control::exposure_length_s);
        m_exp_prgress_bar->start(l);
        m_exp_progrss_label->setText(QString::number(0) + " / " + QString::number(l));
        m_exp_progrss_label->adjustSize();
        });
    connect(m_imaging_w->exposusreTimer(), &ExposureTimer::timeElapsed, this, [this](int s) {
        m_exp_progrss_label->setText(QString::number(s) + " / " + QString::number(m_camera_w->camera()->controlValue(Control::exposure_length_s)));
        m_exp_progrss_label->adjustSize();
        });
    connect(m_imaging_w, &ImagingWidget::exposureStopped, m_exp_prgress_bar, &TimedProgressBar::stop);
}

void ImageCaptureDialog::showProgressInfo() {

    //uint32_t l = m_camera->exposureLength_ms();
    m_exp_prgress_bar->show();

    //m_exp_prgress_bar->setMaximum((l > 1'000) ? l / 1'000 : l);
}

void ImageCaptureDialog::hideProgressInfo() {}
