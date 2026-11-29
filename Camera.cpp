#include "pch.h"
#include "Camera.h"


bool CameraID::operator==(const CameraID& other) const {

    if (this->type != other.type)
        return false;

    switch (this->type) {
    case CameraType::zwo:
        return zwo::isSameID(std::any_cast<ASI_SN>(this->id), std::any_cast<ASI_SN>(other.id));
    
    case CameraType::qhy:
        return qhy::isSameID(std::any_cast<qhy::ID>(this->id), std::any_cast<qhy::ID >(other.id));
    default:
        return false;
    }

}

bool CameraID::isConnected()const {

    switch (this->type) {

    case CameraType::qhy:
        return qhy::isCameraConnected(std::any_cast<qhy::ID>(this->id));

    case CameraType::zwo: 
        return zwo::isCameraConnected(std::any_cast<ASI_SN>(this->id));

    default:
        return false;
    }
}




bool FilterWheelID::operator==(const FilterWheelID& other) const {

    switch (this->type) {
    case CFWType::zwo:
        return zwo::isSameID(std::any_cast<EFW_SN>(this->id), std::any_cast<EFW_SN>(other.id));
    case CFWType::qhy:
        return qhy::isSameID(std::any_cast<qhy::ID>(this->id), std::any_cast<qhy::ID>(other.id));
    default:
        return false;
    }
}

bool FilterWheelID::isConnected()const {

    switch (this->type) {
    case CFWType::qhy: 
        return qhy::isFilterWheelConnected(std::any_cast<qhy::ID>(this->id));

    case CFWType::zwo: 
        return zwo::isFilterWheelConnected(std::any_cast<EFW_SN>(this->id));
   
    default:
        return false;
    }
}


std::unique_ptr<CameraBase> CameraBase::openCamera(const CameraID& id) {

    switch (id.type) {
    case CameraType::qhy:
        return std::make_unique<qhy::Camera>(std::any_cast<qhy::ID>(id.id));
    case CameraType::zwo:
        return std::make_unique<zwo::Camera>(std::any_cast<ASI_SN>(id.id));
    default:
        return std::unique_ptr<CameraBase>(new CameraBase(CameraType::generic));
    }
}

int64_t CameraBase::controlValue(Control control)const {

    switch (control) {
    case Control::gain:
        return m_gain;
    case Control::offset:
        return m_offset;
    case Control::usb_limit:
        return m_usb_limit;
    case Control::exposure_length:
        return m_exp_length;
    case Control::cooler_temp:
        return 0;
    case Control::exposure_length_ms:
        return m_exp_length / 1'000;
    case Control::exposure_length_s:
        return m_exp_length / 1'000'000;
    default:
        return 0;
    }
}

void CameraBase::setControlValue(Control control, int64_t value) {

    switch (control) {
    case Control::gain:
        m_gain = value;
        return;
    case Control::offset:
        m_offset = value;
        return;
    case Control::usb_limit:
        m_usb_limit = value;
        return;
    case Control::exposure_length:
        m_exp_length = value;
        return;
    case Control::exposure_length_ms:
        m_exp_length = value * 1'000;
        return;
    case Control::exposure_length_s:
        m_exp_length = value * 1'000'000;
    }
}



std::unique_ptr<FilterWheelBase> FilterWheelBase::openFilterWheel(const FilterWheelID& id) {

    switch (id.type) {
    case CFWType::qhy:
        return std::make_unique<qhy::FilterWheel>(std::any_cast<qhy::ID>(id.id));
    case CFWType::zwo:
        return std::make_unique<zwo::FilterWheel>(std::any_cast<EFW_SN>(id.id));
    default:
        return std::unique_ptr<FilterWheelBase>(new FilterWheelBase(CFWType::generic));
    }
}




bool qhy::isSameID(const ID& a, const ID& b) {

    for (int i = 0; i < a.size(); ++i)
        if (a[i] != b[i]) {
            return false;
        }
    return true;
}

CameraID qhy::getCameraID(uint32_t index) {

    CameraID cid;
    cid.type = CameraType::qhy;
    ID id = { 0 };
    GetQHYCCDId(index, id.data());
    cid.id = id;
    auto str = std::string(id.data());
    cid.name = str.substr(0, str.find_first_of('-'));;
    return cid;
}

std::vector<FilterWheelID> qhy::getFilterWheelIDs() {
    
    std::vector<FilterWheelID> fwv;

    int n = ScanQHYCCD();
    for (int i = 0; i < n; ++i) {
        ID id = { 0 };
        GetQHYCCDId(i, id.data());
        qhyccd_handle* h = OpenQHYCCD(id.data());
        if (IsQHYCCDCFWPlugged(h) == QHYCCD_SUCCESS) {
            FilterWheelID fid;
            fid.type = CFWType::qhy;
            fid.id = id;
            auto str = std::string(id.data());
            fid.name = str.substr(0, 3) + " " + QString::number(int(GetQHYCCDParam(h, CONTROL_CFWSLOTSNUM))).toStdString() + " - slot";
            fwv.emplace_back(fid);
        }
    }

    return fwv;
}

bool qhy::isCameraConnected(ID id) {

    int n = ScanQHYCCD();
    for (int i = 0; i < n; ++i) {
        ID other_id = { 0 };
        GetQHYCCDId(i, other_id.data());
        if (isSameID(id, other_id))
            return true;
    }

    return false;
}

bool qhy::isFilterWheelConnected(ID id) {

    int n = ScanQHYCCD();
    for (int i = 0; i < n; ++i) {
        ID other_id = { 0 };
        GetQHYCCDId(i, id.data());
        if (isSameID(id, other_id))
            if (IsQHYCCDCFWPlugged(OpenQHYCCD(id.data())) == QHYCCD_SUCCESS)
                return true;
    }

    return false;
}




qhy::Camera::Camera(ID id) : m_id(id), CameraBase(CameraType::qhy) {

    m_camera = OpenQHYCCD(m_id.data());

    auto str = std::string(m_id.data());
    m_info.name = str.substr(0, str.find_first_of('-'));

    if (InitQHYCCD(m_camera) != QHYCCD_SUCCESS)
        return;

    SetQHYCCDStreamMode(m_camera, 0);
    SetQHYCCDReadMode(m_camera, 0);
    SetQHYCCDParam(m_camera, CONTROL_USBTRAFFIC, 30);
    SetQHYCCDParam(m_camera, CAM_IGNOREOVERSCAN_INTERFACE, 1.0);
    SetQHYCCDParam(m_camera, CONTROL_EXPOSURE, 1'000'000);

    if (IsQHYCCDControlAvailable(m_camera, CONTROL_COOLER) == QHYCCD_SUCCESS) {
        m_info.has_cooler = true;
        SetQHYCCDParam(m_camera, CONTROL_MANULPWM, 0.0);
    }

    if (IsQHYCCDControlAvailable(m_camera, CONTROL_ID::CAM_IS_COLOR) == QHYCCD_SUCCESS) {
        m_info.is_color = true;
        SetQHYCCDDebayerOnOff(m_camera, true);
    }

    auto& i = m_info;
    double cw = 0, ch = 0;
    GetQHYCCDChipInfo(m_camera, &cw, &ch, &i.width, &i.height, &i.pixel_width, &i.pixel_height, &i.bpp);

    GetQHYCCDNumberOfReadModes(m_camera, (uint32_t*)&i.readout_mode_count);

    double min = 0, max = 0, step = 0;
    GetQHYCCDParamMinMaxStep(m_camera, CONTROL_EXPOSURE, &min, &max, &step);
    m_info.exposure = Range(min, max);
    GetQHYCCDParamMinMaxStep(m_camera, CONTROL_GAIN, &min, &max, &step);
    m_info.gain = Range(min, max);
    GetQHYCCDParamMinMaxStep(m_camera, CONTROL_OFFSET, &min, &max, &step);
    m_info.offset = Range(min, max);

    for (int i = 3; i >= 0; --i) {
        if (IsQHYCCDControlAvailable(m_camera, CONTROL_ID(CAM_BIN1X1MODE + i)) == QHYCCD_SUCCESS) {
            m_info.max_bin = BinMode(i + 1);
            break;
        }
    }

    GetQHYCCDNumberOfReadModes(m_camera, (uint32_t*)&i.readout_mode_count);
}

bool qhy::Camera::isSame(const CameraID& cid)const {
    if (cid.type == m_type)
        return qhy::isSameID(m_id, std::any_cast<qhy::ID>(cid.id));
    return false;
}

int64_t qhy::Camera::controlValue(Control control)const {

    switch (control) {
    case Control::gain:
        return GetQHYCCDParam(m_camera, CONTROL_GAIN);
    case Control::offset:
        return GetQHYCCDParam(m_camera, CONTROL_OFFSET);
    case Control::usb_limit:
        return GetQHYCCDParam(m_camera, CONTROL_USBTRAFFIC);
    case Control::exposure_length:
        return GetQHYCCDParam(m_camera, CONTROL_EXPOSURE);
    case Control::cooler_temp:
        return (m_info.has_cooler) ? GetQHYCCDParam(m_camera, CONTROL_CURTEMP) * 10 : 0;
    case Control::current_pwr:
        return (m_info.has_cooler) ? (GetQHYCCDParam(m_camera, CONTROL_CURPWM) / 255.0) * 1'000 : 0;
    case Control::exposure_length_ms:
        return GetQHYCCDParam(m_camera, CONTROL_EXPOSURE) / 1'000;
    case Control::exposure_length_s:
        return GetQHYCCDParam(m_camera, CONTROL_EXPOSURE) / 1'000'000;
    default:
        return 0;
    }
}

void qhy::Camera::setControlValue(Control control, int64_t value) {

    switch (control) {
    case Control::gain:
        SetQHYCCDParam(m_camera, CONTROL_GAIN, value);
        return;
    case Control::offset:
        SetQHYCCDParam(m_camera, CONTROL_OFFSET, value);
        return;
    case Control::usb_limit:
        SetQHYCCDParam(m_camera, CONTROL_USBTRAFFIC, value);
        return;
    case Control::exposure_length:
        SetQHYCCDParam(m_camera, CONTROL_EXPOSURE, value);
        return;
    case Control::target_temp:
        SetQHYCCDParam(m_camera, CONTROL_COOLER, value);
        return;
    case Control::target_pwr:
        SetQHYCCDParam(m_camera, CONTROL_MANULPWM, (value / 100.0) * 255);
        return;
    case Control::exposure_length_ms:
        SetQHYCCDParam(m_camera, CONTROL_EXPOSURE, value * 1'000);
        return;
    case Control::exposure_length_s:
        SetQHYCCDParam(m_camera, CONTROL_EXPOSURE, value * 1'000'000);
        return;
    }
}

void qhy::Camera::setBinMode(BinMode bin_mode) {

    auto& i = m_info;
    uint32_t bin = uint32_t(bin_mode);
    SetQHYCCDBinMode(m_camera, bin, bin);
    SetQHYCCDResolution(m_camera, 0, 0, i.width / bin, i.height / bin);
}

bool qhy::Camera::getImageData(RawImage& img) {

    uint32_t ch = (m_info.is_color) ? 3 : 1;
    auto& i = m_info;

    uint32_t sx = 0, sy = 0, w = 0, h = 0;
    GetQHYCCDCurrentROI(m_camera, &sx, &sy, &w, &h);
    
    if (img.width() != w || img.height() != h || img.channels() != ch || uint32_t(img.bitdepth()) != i.bpp)
        img = RawImage(w, h, ch, RawImage::Bitdepth(i.bpp));

    return (GetQHYCCDSingleFrame(m_camera, &w, &h, &i.bpp, &ch, img.data()) == QHYCCD_SUCCESS);
}


qhy::FilterWheel::FilterWheel(ID id) : m_id(id), FilterWheelBase(CFWType::qhy) {

    m_camera = OpenQHYCCD(id.data());
    auto str = std::string(id.data());
    m_name = str.substr(0, 3) + " " + QString::number(int(GetQHYCCDParam(m_camera, CONTROL_CFWSLOTSNUM))).toStdString() + " - slot";
    m_slot_count = GetQHYCCDParam(m_camera, CONTROL_CFWSLOTSNUM);
    gotoSlot(0);
}

bool qhy::FilterWheel::isSame(const FilterWheelID& fid)const {
    if (fid.type == m_type)
        return qhy::isSameID(m_id, std::any_cast<qhy::ID>(fid.id));
    return false;
}

void qhy::FilterWheel::gotoSlot(int num) {

    char pos[1] = { '0' + num };
    SendOrder2QHYCCDCFW(m_camera, pos, 1);
}




bool zwo::isSameID(const ASI_SN& a, const ASI_SN& b) {

    for (int i = 0; i < 8; ++i)
        if (a.id[i] != b.id[i])
            return false;

    return true;
}

bool zwo::isSameID(const EFW_SN& a, const EFW_SN& b) {

    for (int i = 0; i < 8; ++i)
        if (a.id[i] != b.id[i])
            return false;

    return true;
}

CameraID zwo::getCameraID(uint32_t index) {
     
    CameraID cid;
    cid.type = CameraType::zwo;
    ASI_CAMERA_INFO info;
    ASIGetCameraProperty(&info, index);
    cid.name = info.Name;

    ASI_SN sn;
    ASIOpenCamera(info.CameraID);
    ASIGetSerialNumber(info.CameraID, &sn);
    cid.id = sn;
    return cid;
}

FilterWheelID zwo::getFilterWheelID(uint32_t index) {

    FilterWheelID fid;
    fid.type = CFWType::zwo;
    EFW_INFO info;
    EFWGetID(index, &info.ID);
    EFWGetProperty(info.ID, &info);
    fid.name = info.Name;

    EFW_SN sn;
    EFWGetSerialNumber(info.ID, &sn);
    fid.id = sn;

    return fid;
}

bool zwo::isCameraConnected(ASI_SN sn) {

    int n = ASIGetNumOfConnectedCameras();
    ASI_CAMERA_INFO info;
    ASI_SN other_sn;

    for (int i = 0; i < n; ++i) {
        ASIGetCameraProperty(&info, i);
        ASIOpenCamera(info.CameraID);
        ASIGetSerialNumber(info.CameraID, &other_sn);
        if (isSameID(sn, other_sn))
            return true;
    }

    return false;
}

bool zwo::isFilterWheelConnected(EFW_SN sn) {

    EFW_SN other_sn;
    int n = EFWGetNum();
    for (int i = 0; i < n; ++i) {
        int id = -1;
        EFWGetID(i, &id);
        EFWOpen(id);
        EFWGetSerialNumber(id, &other_sn);
        if (zwo::isSameID(sn, other_sn))
            return true;
    }

    return false;
}

zwo::Camera::Camera(ASI_SN id) : m_id(id), CameraBase(CameraType::zwo) {

    int n = ASIGetNumOfConnectedCameras();
    ASI_SN other_sn;
    ASI_CAMERA_INFO info;

    for (int i = 0; i < n; ++i) {
        ASIGetCameraProperty(&info, i);
        ASIOpenCamera(info.CameraID);
        ASIGetSerialNumber(info.CameraID, &other_sn);
        if (isSameID(id, other_sn)) {
            ASIInitCamera(m_camera = info.CameraID);
            break;
        }
    }
    setControlValue(Control::exposure_length_s, 1);
    m_info.name = info.Name;
    m_info.has_cooler = info.IsCoolerCam;
    m_info.is_color = info.IsColorCam;
    m_info.width = info.MaxWidth;
    m_info.height = info.MaxHeight;
    m_info.bpp = info.BitDepth;
    m_info.pixel_height = m_info.pixel_width = info.PixelSize;

    ASI_CONTROL_CAPS caps;
    n = 0;
    ASIGetNumOfControls(m_camera, &n);
    for (int i = 0; i < n; ++i) {
        ASIGetControlCaps(m_camera, i, &caps);
        switch (caps.ControlType) {
        case ASI_EXPOSURE:
            m_info.exposure = Range(caps.MinValue, caps.MaxValue);
            break;
        case ASI_GAIN:
            m_info.gain = Range(caps.MinValue, caps.MaxValue);
            break;
        case ASI_OFFSET:
            m_info.offset = Range(caps.MinValue, caps.MaxValue);
            break;
        default:
            0;
        }
    }
    
    for (int i = 0; i < 16; ++i)
        if (info.SupportedBins[i] == 0) {
            m_info.max_bin = BinMode(i);
            break;
        }
}

bool zwo::Camera::isSame(const CameraID& cid)const {
    if (cid.type == m_type)
        return zwo::isSameID(m_id, std::any_cast<ASI_SN>(cid.id));
    return false;
}

int64_t zwo::Camera::controlValue(Control control)const {

    long value = 0;
    auto b = ASI_BOOL::ASI_TRUE;
    switch (control) {
    case Control::gain:
        ASIGetControlValue(m_camera, ASI_GAIN, &value, &b);
        return value;
    case Control::offset:
        ASIGetControlValue(m_camera, ASI_OFFSET, &value, &b);
        return value;
    case Control::usb_limit:
        ASIGetControlValue(m_camera, ASI_BANDWIDTHOVERLOAD, &value, &b);
        return value;
    case Control::exposure_length:
        ASIGetControlValue(m_camera, ASI_EXPOSURE, &value, &b);
        return value;
    case Control::cooler_temp:
        if (m_info.has_cooler)
            ASIGetControlValue(m_camera, ASI_TEMPERATURE, &value, &b);
        return value;
    case Control::current_pwr:
        if (m_info.has_cooler)
            ASIGetControlValue(m_camera, ASI_COOLER_POWER_PERC, &value, &b);
        return value;
    case Control::exposure_length_ms:
        ASIGetControlValue(m_camera, ASI_EXPOSURE, &value, &b);
        return value / 1'000;
    case Control::exposure_length_s:
        ASIGetControlValue(m_camera, ASI_EXPOSURE, &value, &b);
        return value / 1'000'000;
    default:
        return 0;
    }
}

void zwo::Camera::setControlValue(Control control, int64_t value) {

    switch (control) {
    case Control::gain:
        ASISetControlValue(m_camera, ASI_GAIN, value, ASI_TRUE);
        return;
    case Control::offset:
        ASISetControlValue(m_camera, ASI_OFFSET, value, ASI_TRUE);
        return;
    case Control::usb_limit:
        ASISetControlValue(m_camera, ASI_BANDWIDTHOVERLOAD, value, ASI_TRUE);
        return;
    case Control::exposure_length:
        ASISetControlValue(m_camera, ASI_EXPOSURE, value, ASI_TRUE);
        return;
    case Control::target_temp:
        if (m_info.has_cooler)
            ASISetControlValue(m_camera, ASI_TARGET_TEMP, value, ASI_TRUE);
        return;
    case Control::exposure_length_ms:
        ASISetControlValue(m_camera, ASI_EXPOSURE, value * 1'000, ASI_TRUE);
        return;
    case Control::exposure_length_s:
        ASISetControlValue(m_camera, ASI_EXPOSURE, value * 1'000'000, ASI_TRUE);
        return;
    }
}

void zwo::Camera::setBinMode(BinMode bin_mode) {

    int w = 0, h = 0, b = 1;
    ASI_IMG_TYPE type;
    int bin = int(bin_mode);
    ASIGetROIFormat(m_camera, &w, &h, &b, &type);
    ASISetROIFormat(m_camera, m_info.width / bin, m_info.height / bin, bin, type);
}

bool zwo::Camera::getImageData(RawImage& img) {

    uint32_t ch = (m_info.is_color) ? 3 : 1;
    auto& i = m_info;

    int w = 0, h = 0, b = 1;
    ASI_IMG_TYPE type;
    ASIGetROIFormat(m_camera, &w, &h, &b, &type);

    auto bd = (type == ASI_IMG_RAW16) ? RawImage::Bitdepth::_16bit : RawImage::Bitdepth::_8bit;
    if (img.width() != w || img.height() != h || img.channels() != ch || img.bitdepth() != bd)
        img = RawImage(w, h, ch, bd);

    return (ASIGetDataAfterExp(m_camera, img.data(), img.memsize()) == ASI_ERROR_CODE::ASI_SUCCESS);
}


zwo::FilterWheel::FilterWheel(EFW_SN sn) : m_serial_num(sn), FilterWheelBase(CFWType::zwo) {

    int n = EFWGetNum();
    EFW_SN other_sn;

    for (int i = 0; i < n; ++i) {
        EFWGetID(i, &m_cfw_id);
        EFWOpen(m_cfw_id);
        EFWGetSerialNumber(m_cfw_id, &other_sn);

        if (zwo::isSameID(sn, other_sn)) {
            EFW_INFO info;
            EFWGetProperty(m_cfw_id, &info);
            m_name = info.Name;
            m_slot_count = info.slotNum;
            EFWSetPosition(m_cfw_id, 0);
            break;
        }
    }
}

bool zwo::FilterWheel::isSame(const FilterWheelID& fid)const {
    if (fid.type == m_type)
        return zwo::isSameID(m_serial_num, std::any_cast<EFW_SN>(fid.id));
    return false;
}

int zwo::FilterWheel::currentSlot()const { 

    int pos = 0;
    EFWGetPosition(m_cfw_id, &pos);
    return pos;
}

